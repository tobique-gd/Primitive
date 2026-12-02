#include "metal_renderer.h"

#include "Foundation/NSError.hpp"
#include "GLFW/glfw3.h"

#include <CoreGraphics/CoreGraphics.h>
#include <Metal/Metal.hpp>
#include <QuartzCore/QuartzCore.hpp>

#include "Metal/MTLDepthStencil.hpp"
#include "Metal/MTLDevice.hpp"
#include "Metal/MTLHeaderBridge.hpp"
#include "Metal/MTLPixelFormat.hpp"
#include "Metal/MTLRenderCommandEncoder.hpp"
#include "Metal/MTLRenderPass.hpp"
#include "Metal/MTLRenderPipeline.hpp"
#include "Metal/MTLResource.hpp"

#include <filesystem>
#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/matrix.hpp>

#include "drivers/metal/metal_swapchain.h"
#include "drivers/metal/metal_device.h"
#include "drivers/metal/metal_command_list.h"

#include "editor/import/resource_importer_scene.h"
#include "meshoptimizer.h"
#include "systems/display/iwindow.h"
#include "systems/rendering/frame_graph/render_graph.h"
#include "systems/rendering/include/render_view.h"
#include "systems/rendering/passes/scene_render_pass.h"
#include "systems/rendering/pipeline_cache.h"
#include "systems/rendering/render_viewport.h"
#include "systems/rendering/passes/sky_pass.h"
#include "systems/rendering/rendering_system.h"
#include "scene/3d/geometry_instance_3d.h"


/* #include "editor/ui/ui_context.h" */

#include "systems/rendering/rhi/buffer.h"
#include "systems/rendering/rhi/device.h"
#include "systems/rendering/rhi/render_pipeline_state.h"
#include "systems/rendering/rhi/render_context.h"
#include "systems/rendering/rhi/swapchain.h"
#include "systems/rendering/rhi/texture_2d.h"
#include "systems/rendering/shaders/shader_compiler.h"
#include "systems/rendering/include/formats.h"
#include "systems/rendering/shaders/shader_manager.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <simd/simd.h>
#include <vector>

namespace Primitive {


    struct MetalRenderer::Impl {
        MTL::Device* raw_metal_device = nullptr;
        std::unique_ptr<IDevice> rhi_device;

        MTL::CommandQueue* metal_command_queue = nullptr;
        MTL::CommandBuffer* metal_command_buffer = nullptr;

        RenderInstanceID instance_id;

        std::shared_ptr<IBuffer> vertex_buffer;
        std::shared_ptr<IBuffer> index_buffer;
        std::shared_ptr<IBuffer> meshlet_buffer;
        std::shared_ptr<IBuffer> meshlet_vertices;
        std::shared_ptr<IBuffer> meshlet_indices;
        std::shared_ptr<IBuffer> meshlet_bounds;
        uint32_t meshlet_count;


        std::shared_ptr<IBuffer> cube_vertex_buffer;
        std::shared_ptr<IBuffer> cube_index_buffer;

        std::shared_ptr<IBuffer> transform_buffer;
        std::shared_ptr<IBuffer> sky_transform_buffer;
        std::shared_ptr<IRenderPipelineState> pipeline_state;
        std::shared_ptr<Texture2D> viewport_texture;


        std::unique_ptr<ShaderManager> shaders;
        std::shared_ptr<IRenderPipelineState> sky_pipeline_state;

        int sample_count = 4;

        std::unordered_map<RenderViewportID, std::unique_ptr<RenderViewport>> viewports;
        RenderViewportID next_viewport_id = 0;
        RenderViewportID legacy_viewport_id = 0;

        RenderViewport* find_viewport(RenderViewportID id) {
            auto it = viewports.find(id);
            return it != viewports.end() ? it->second.get() : nullptr;
        }

        std::unique_ptr<SceneRenderPass> m_scene_render_pass;
        std::unique_ptr<SkyPass> m_sky_pass;
        MTL::RenderPassDescriptor* ui_pass_descriptor;

        std::unique_ptr<ISwapchain> swapchain;
        NS::AutoreleasePool* frame_pool = nullptr;
        bool frame_active = false;

        std::function<void(void*, void*)> overlay_callback;
        std::unique_ptr<RenderGraph> render_graph;

        std::unique_ptr<PipelineCache> pipelines;
        PipelineHandle scene_pipeline = kInvalidPipeline;
        PipelineHandle sky_pipeline = kInvalidPipeline;
        double last_shader_check = 0.0;
        bool hot_reload = true;

    };

    MetalRenderer::MetalRenderer() : metal_backend( new Impl() ) {}

    MetalRenderer::~MetalRenderer() {
        shutdown();
        delete metal_backend;
    }

    void MetalRenderer::set_overlay_callback(
        std::function<void(void*, void*)> callback
    )
    {
        metal_backend->overlay_callback = std::move(callback);
    }

    std::shared_ptr<GPUMesh> MetalRenderer::get_or_upload_mesh(Mesh& mesh) {
        auto it = m_gpu_mesh_cache.find(&mesh);

        if (it != m_gpu_mesh_cache.end()) {
            return it->second;
        }

        auto gpu_mesh = std::make_shared<GPUMesh>();

        BufferDesc vertex_desc{};
        vertex_desc.size = mesh.vertices.size() * sizeof(VertexFormat);
        vertex_desc.buffer_usage = BufferUsage::Storage;
        vertex_desc.memory_usage = MemoryUsage::CPUToGPU;
        vertex_desc.debug_name = "MeshVertexBuffer";
        vertex_desc.initial_data = mesh.vertices.data();

        gpu_mesh->vertex_buffer = metal_backend->rhi_device->create_buffer(vertex_desc);

        BufferDesc index_desc{};
        index_desc.size = mesh.indices.size() * sizeof(uint32_t);
        index_desc.buffer_usage = BufferUsage::Index;
        index_desc.memory_usage = MemoryUsage::CPUToGPU;
        index_desc.debug_name = "MeshIndexBuffer";
        index_desc.initial_data = mesh.indices.data();

        gpu_mesh->index_buffer = metal_backend->rhi_device->create_buffer(index_desc);

        std::vector<GPUMeshlet> gpu_meshlets;
        gpu_meshlets.reserve(mesh.meshlets.size());

        for (const meshopt_Meshlet& meshlet : mesh.meshlets) {
            gpu_meshlets.push_back({
                static_cast<uint32_t>(meshlet.vertex_offset),
                static_cast<uint32_t>(meshlet.triangle_offset),
                static_cast<uint32_t>(meshlet.vertex_count),
                static_cast<uint32_t>(meshlet.triangle_count)
            });
        }

        BufferDesc meshlet_desc{};
        meshlet_desc.size = gpu_meshlets.size() * sizeof(GPUMeshlet);
        meshlet_desc.buffer_usage = BufferUsage::Storage;
        meshlet_desc.memory_usage = MemoryUsage::CPUToGPU;
        meshlet_desc.debug_name = "MeshletBuffer";
        meshlet_desc.initial_data = gpu_meshlets.data();

        gpu_mesh->meshlet_buffer = metal_backend->rhi_device->create_buffer(meshlet_desc);

        BufferDesc meshlet_vertices_desc{};
        meshlet_vertices_desc.size = mesh.meshlet_vertices.size() * sizeof(uint32_t);
        meshlet_vertices_desc.buffer_usage = BufferUsage::Storage;
        meshlet_vertices_desc.memory_usage = MemoryUsage::CPUToGPU;
        meshlet_vertices_desc.debug_name = "MeshletVertexBuffer";
        meshlet_vertices_desc.initial_data = mesh.meshlet_vertices.data();

        gpu_mesh->meshlet_vertices = metal_backend->rhi_device->create_buffer(meshlet_vertices_desc);

        std::vector<uint32_t> packed_triangles(
            (mesh.meshlet_triangles.size() + 3) / 4,
            0
        );

        if (!mesh.meshlet_triangles.empty()) {
            std::memcpy(
                packed_triangles.data(),
                mesh.meshlet_triangles.data(),
                mesh.meshlet_triangles.size()
            );
        }

        BufferDesc meshlet_triangles_desc{};
        meshlet_triangles_desc.size = packed_triangles.size() * sizeof(uint32_t);
        meshlet_triangles_desc.buffer_usage = BufferUsage::Storage;
        meshlet_triangles_desc.memory_usage = MemoryUsage::CPUToGPU;
        meshlet_triangles_desc.debug_name = "MeshletTriangleBuffer";
        meshlet_triangles_desc.initial_data = packed_triangles.data();

        gpu_mesh->meshlet_triangles = metal_backend->rhi_device->create_buffer(meshlet_triangles_desc);

        gpu_mesh->meshlet_count =
            static_cast<uint32_t>(mesh.meshlets.size());

        BufferDesc meshlet_bounds_desc{};
        meshlet_bounds_desc.size = mesh.meshlet_bounds.size() * sizeof(meshopt_Bounds);
        meshlet_bounds_desc.buffer_usage = BufferUsage::Storage;
        meshlet_bounds_desc.memory_usage = MemoryUsage::CPUToGPU;
        meshlet_bounds_desc.debug_name = "MeshletBoundsBuffer";
        meshlet_bounds_desc.initial_data = mesh.meshlet_bounds.data();

        gpu_mesh->meshlet_bounds = metal_backend->rhi_device->create_buffer(meshlet_bounds_desc);

        m_gpu_mesh_cache[&mesh] = gpu_mesh;

        return gpu_mesh;
    }

    RenderInstanceID MetalRenderer::create_instance(std::shared_ptr<Mesh> mesh, const glm::mat4x4& transform) {
        auto gpu_mesh = get_or_upload_mesh(*mesh);

        RenderInstanceID id = RenderingSystem::create_instance(mesh, transform);

        auto& instance = m_instances[id];
        instance.gpu_mesh = std::move(gpu_mesh);

        instance.transform_buffer = metal_backend->rhi_device->create_buffer(
            BufferDesc{
                .size = sizeof(TransformationData),
                .buffer_usage = BufferUsage::Storage
            }
        );

        return id;
    }

    void MetalRenderer::render_overlay(const std::function<void(void*, void*)>& callback) {
        auto& m = *metal_backend;

        if (!m.frame_active)
            return;

        auto* command_buffer =
            m.metal_command_queue->commandBuffer();

        auto* encoder = command_buffer->renderCommandEncoder(
            m.ui_pass_descriptor
        );

        callback(command_buffer, encoder);

        encoder->endEncoding();
        command_buffer->commit();
    }


    void* MetalRenderer::get_native_device() const
    {
        return metal_backend->raw_metal_device;
    }

    void* MetalRenderer::get_overlay_render_pass_descriptor() const
    {
        if (!metal_backend->frame_active)
            return nullptr;

        return metal_backend->ui_pass_descriptor;
    }

    void MetalRenderer::on_window_resize(int width, int height)
    {
        if (width <= 0 || height <= 0)
            return;

        metal_backend->swapchain->resize(width, height);
    }


    void MetalRenderer::init(IWindow& window, std::shared_ptr<ProjectManager> project_manager_s)
    {
        project_manager = project_manager_s;
        init_device();
        metal_backend->shaders = std::make_unique<ShaderManager>(metal_backend->raw_metal_device);
        glm::ivec2 size = window.get_frame_buffer_size();

        SwapchainDesc desc{};
        desc.native_window = window.get_native_window();
        desc.width = size.x;
        desc.height = size.y;
        desc.vsync = window.is_vsync();

        metal_backend->swapchain = std::make_unique<MetalSwapchain>( metal_backend->raw_metal_device, desc);

        create_buffers();
        reload_scene(project_manager);

        create_cube();
        create_command_queue();

        BufferDesc transform_desc{};
        transform_desc.size = sizeof(TransformationData);
        transform_desc.buffer_usage = BufferUsage::Uniform;
        transform_desc.memory_usage = MemoryUsage::CPUToGPU;
        transform_desc.debug_name = "CubeTransformBuffer";

        metal_backend->sky_transform_buffer = metal_backend->rhi_device->create_buffer(transform_desc);

        auto& m = *metal_backend;
        m.pipelines = std::make_unique<PipelineCache>(*m.rhi_device, *m.shaders);

        const std::string dir = "src/systems/rendering/shaders/";
        const auto color_format = static_cast<MTL::PixelFormat>(m.swapchain->get_color_format());

        PipelineKey scene;
        scene.state.pipeline_type = PipelineType::Mesh;
        scene.state.color_format = color_format;
        scene.state.depth_format = MTL::PixelFormatDepth32Float;
        scene.state.sample_count = m.sample_count;
        scene.state.depth_stencil.depth_write_enable = true;
        scene.state.rasterizer.cull_mode = CullMode::Back;
        scene.task = {dir + "forward_3d.task.glsl"};
        scene.mesh = {dir + "forward_3d.mesh.glsl"};
        scene.fragment = {dir + "forward_3d.frag.glsl"};
        m.scene_pipeline = m.pipelines->add(std::move(scene));

        PipelineKey sky;
        sky.state.pipeline_type = PipelineType::Standard;
        sky.state.color_format = color_format;
        sky.state.depth_format = MTL::PixelFormatDepth32Float;
        sky.state.sample_count = m.sample_count;
        sky.state.depth_stencil.depth_write_enable = false;
        sky.state.rasterizer.cull_mode = CullMode::Front;
        sky.vertex = {dir + "sky_3d.vert.glsl"};
        sky.fragment = {dir + "sky_3d.frag.glsl"};
        m.sky_pipeline = m.pipelines->add(std::move(sky));

        refresh_pipelines();
    }

    void MetalRenderer::reload_scene(std::shared_ptr<ProjectManager> project_manager)
    {
        auto& m = *metal_backend;

        auto scene_manager = project_manager->get_scene_manager();

        GUID current_guid = scene_manager->get_open_scene_guid();

        if (current_guid == m_opend_scene_guid)
            return;

        m_instances.clear();
        m_gpu_mesh_cache.clear();

        auto scene = scene_manager->get_open_scene();

        if (scene) {
            const auto& nodes = scene->get_root()->get_children();

            for (const auto& child_ptr : nodes) {
                Node* node = child_ptr.get();

                if (auto* geo_node = dynamic_cast<GeometryInstance3D*>(node)) {
                    auto mesh = std::make_shared<Mesh>(geo_node->mesh);

                    create_instance(mesh, geo_node->get_transform());
                }
            }
        }

        m_opend_scene_guid = current_guid;
    }

    void MetalRenderer::refresh_pipelines()
    {
        auto& m = *metal_backend;

        if (auto pso = m.pipelines->get(m.scene_pipeline); pso && pso != m.pipeline_state) {
            m.pipeline_state = pso;
            m.m_scene_render_pass = std::make_unique<SceneRenderPass>(pso);
        }

        if (auto pso = m.pipelines->get(m.sky_pipeline); pso && pso != m.sky_pipeline_state) {
            m.sky_pipeline_state = pso;
            m.m_sky_pass = std::make_unique<SkyPass>(
                m.cube_vertex_buffer,
                m.cube_index_buffer,
                m.sky_transform_buffer,
                pso
            );
        }
    }

    void MetalRenderer::reload_shaders()
    {
        metal_backend->shaders->reload_changed();
    }

    void MetalRenderer::init_device()
    {

        metal_backend->raw_metal_device = MTL::CreateSystemDefaultDevice();
        metal_backend->rhi_device = std::make_unique<MetalDevice>(metal_backend->raw_metal_device);
    }



    void MetalRenderer::create_cube() {
        VertexFormat cubeVertices[] = {
            {{-0.5, -0.5,  0.5, 1.0}, { 0.0,  0.0,  1.0}, {0.0, 0.0}},
            {{ 0.5, -0.5,  0.5, 1.0}, { 0.0,  0.0,  1.0}, {1.0, 0.0}},
            {{ 0.5,  0.5,  0.5, 1.0}, { 0.0,  0.0,  1.0}, {1.0, 1.0}},
            {{-0.5,  0.5,  0.5, 1.0}, { 0.0,  0.0,  1.0}, {0.0, 1.0}},

            {{ 0.5, -0.5, -0.5, 1.0}, { 0.0,  0.0, -1.0}, {0.0, 0.0}},
            {{-0.5, -0.5, -0.5, 1.0}, { 0.0,  0.0, -1.0}, {1.0, 0.0}},
            {{-0.5,  0.5, -0.5, 1.0}, { 0.0,  0.0, -1.0}, {1.0, 1.0}},
            {{ 0.5,  0.5, -0.5, 1.0}, { 0.0,  0.0, -1.0}, {0.0, 1.0}},

            {{-0.5,  0.5,  0.5, 1.0}, { 0.0,  1.0,  0.0}, {0.0, 0.0}},
            {{ 0.5,  0.5,  0.5, 1.0}, { 0.0,  1.0,  0.0}, {1.0, 0.0}},
            {{ 0.5,  0.5, -0.5, 1.0}, { 0.0,  1.0,  0.0}, {1.0, 1.0}},
            {{-0.5,  0.5, -0.5, 1.0}, { 0.0,  1.0,  0.0}, {0.0, 1.0}},

            {{-0.5, -0.5, -0.5, 1.0}, { 0.0, -1.0,  0.0}, {0.0, 0.0}},
            {{ 0.5, -0.5, -0.5, 1.0}, { 0.0, -1.0,  0.0}, {1.0, 0.0}},
            {{ 0.5, -0.5,  0.5, 1.0}, { 0.0, -1.0,  0.0}, {1.0, 1.0}},
            {{-0.5, -0.5,  0.5, 1.0}, { 0.0, -1.0,  0.0}, {0.0, 1.0}},

            {{ 0.5, -0.5,  0.5, 1.0}, { 1.0,  0.0,  0.0}, {0.0, 0.0}},
            {{ 0.5, -0.5, -0.5, 1.0}, { 1.0,  0.0,  0.0}, {1.0, 0.0}},
            {{ 0.5,  0.5, -0.5, 1.0}, { 1.0,  0.0,  0.0}, {1.0, 1.0}},
            {{ 0.5,  0.5,  0.5, 1.0}, { 1.0,  0.0,  0.0}, {0.0, 1.0}},

            {{-0.5, -0.5, -0.5, 1.0}, {-1.0,  0.0,  0.0}, {0.0, 0.0}},
            {{-0.5, -0.5,  0.5, 1.0}, {-1.0,  0.0,  0.0}, {1.0, 0.0}},
            {{-0.5,  0.5,  0.5, 1.0}, {-1.0,  0.0,  0.0}, {1.0, 1.0}},
            {{-0.5,  0.5, -0.5, 1.0}, {-1.0,  0.0,  0.0}, {0.0, 1.0}}
        };

        uint32_t cubeIndices[] = {
            0,  2,  1,    0,  3,  2,
            4,  6,  5,    4,  7,  6,
            8, 10,  9,    8, 11, 10,
            12, 14, 13,   12, 15, 14,
            16, 18, 17,   16, 19, 18,
            20, 22, 21,   20, 23, 22
        };

        BufferDesc v_description{};
        v_description.size = sizeof(cubeVertices);
        v_description.buffer_usage = BufferUsage::Vertex;
        v_description.memory_usage = MemoryUsage::CPUToGPU;
        v_description.debug_name = "VertexBuffer";
        v_description.initial_data = cubeVertices;

        metal_backend->cube_vertex_buffer = metal_backend->rhi_device->create_buffer(v_description);

        BufferDesc i_description{};
        i_description.size = sizeof(cubeIndices);
        i_description.buffer_usage = BufferUsage::Index;
        i_description.memory_usage = MemoryUsage::CPUToGPU;
        i_description.debug_name = "IndexBuffer";
        i_description.initial_data = cubeIndices;

        metal_backend->cube_index_buffer = metal_backend->rhi_device->create_buffer(i_description);

    }

    void MetalRenderer::create_buffers() {
        BufferDesc transform_desc{};
        transform_desc.size = sizeof(TransformationData);
        transform_desc.buffer_usage = BufferUsage::Uniform;
        transform_desc.memory_usage = MemoryUsage::CPUToGPU;
        transform_desc.debug_name = "TransformBuffer";

        metal_backend->transform_buffer = metal_backend->rhi_device->create_buffer(transform_desc);
    }


    void MetalRenderer::create_command_queue() {
        metal_backend->metal_command_queue = metal_backend->raw_metal_device->newCommandQueue();
    }

    void MetalRenderer::begin_frame()
    {
        auto& m = *metal_backend;

        m.frame_pool = NS::AutoreleasePool::alloc()->init();
        m.frame_active = m.swapchain->acquire_next_frame();

        if (!m.frame_active) {
            m.frame_pool->release();
            m.frame_pool = nullptr;
            return;
        }

        m.ui_pass_descriptor = static_cast<MTL::RenderPassDescriptor*>(m.swapchain->get_native_render_pass_descriptor(LoadOp::Clear));
    }

    void MetalRenderer::end_frame()
    {
        auto& m = *metal_backend;

        if (m.frame_active) {
            auto* command_buffer = m.metal_command_queue->commandBuffer();
            auto* encoder = command_buffer->renderCommandEncoder(
                m.ui_pass_descriptor
            );

            if (m.overlay_callback) {
                m.overlay_callback(command_buffer, encoder);
            }

            encoder->endEncoding();

            m.swapchain->present(command_buffer);
            command_buffer->commit();
        }

        m.overlay_callback = {};
        m.frame_active = false;
        m.ui_pass_descriptor = nullptr;

        if (m.frame_pool) {
            m.frame_pool->release();
            m.frame_pool = nullptr;
        }
    }

    void MetalRenderer::update_sky_transforms(const RenderView& view)
    {
        glm::mat4 model_matrix = glm::scale(glm::mat4(1.0f), glm::vec3(50.0f));

        TransformationData data{
            model_matrix,
            view.sky_view_proj(),
            glm::vec4(0.0f, 0.0f, 0.0f, 1.0f)
        };

        metal_backend->sky_transform_buffer->update_data(
            &data,
            sizeof(data),
            0
        );
    }

    void MetalRenderer::update_scene_transforms(const RenderView& view)
    {
        glm::mat4x4 transform_i = glm::mat4x4(1.0f);
        transform_i = glm::translate(transform_i, glm::vec3(0, -0.5, -0.5f));
        transform_i = glm::scale(transform_i, glm::vec3(0.01, 0.01, 0.01));

        float angle_in_radians = glm::radians(45.0f * float(glfwGetTime()) / 2.0f);
        transform_i = glm::rotate(transform_i, angle_in_radians, glm::vec3(0.0f, 1.0f, 0.0f));

        TransformationData transformation_data = {
            transform_i,
            view.view_proj,
            glm::vec4(view.camera_pos, 1.0f)
        };

        for (const auto& instance : m_instances) {
            RenderingSystem::update_instance(instance.id, transform_i);

            if (instance.transform_buffer) {
                instance.transform_buffer->update_data(&transformation_data, sizeof(transformation_data), 0);
            }
        }
    }




    void MetalRenderer::shutdown()
    {
        if (!metal_backend || !metal_backend->raw_metal_device)
            return;

        auto& m = *metal_backend;

        if (m.metal_command_queue) {
            if (auto* cmd = m.metal_command_queue->commandBuffer()) {
                cmd->commit();
                cmd->waitUntilCompleted();
            }
        }

        m.m_scene_render_pass.reset();
        m.m_sky_pass.reset();
        m.pipeline_state.reset();
        m.sky_pipeline_state.reset();
        m.pipelines.reset();
        m.shaders.reset();
        m.viewports.clear();

        /* m.ui.reset(); */
        m.swapchain.reset();

        m_instances.clear();
        m_gpu_mesh_cache.clear();
        m.rhi_device.reset();

        m.raw_metal_device->release();
        m.raw_metal_device = nullptr;
    }

    RenderViewportID MetalRenderer::create_viewport(glm::ivec2 size, int samples)
    {
        auto& m = *metal_backend;

        (void)samples;

        const RenderViewportID id = ++m.next_viewport_id;
        m.viewports[id] = std::make_unique<RenderViewport>(
            *m.rhi_device,
            size,
            m.sample_count,
            static_cast<uint32_t>(m.swapchain->get_color_format()),
            static_cast<uint32_t>(MTL::PixelFormatDepth32Float));

        return id;
    }

    void MetalRenderer::destroy_viewport(RenderViewportID id)
    {
        metal_backend->viewports.erase(id);
    }

    void MetalRenderer::viewport_set_size(RenderViewportID id, glm::ivec2 size)
    {
        if (size.x <= 0 || size.y <= 0)
            return;

        if (auto* vp = metal_backend->find_viewport(id))
            vp->set_size(size);
    }

    void MetalRenderer::viewport_set_view(RenderViewportID id, const RenderView& view)
    {
        if (auto* vp = metal_backend->find_viewport(id)) {
            vp->view = view;
            vp->has_view = true;
        }
    }

    std::shared_ptr<Texture2D> MetalRenderer::viewport_get_texture(RenderViewportID id)
    {
        auto* vp = metal_backend->find_viewport(id);
        return vp ? vp->texture() : nullptr;
    }

    void MetalRenderer::draw()
    {
        if (project_manager)
            reload_scene(project_manager);

        if (!metal_backend)
            return;

        auto& m = *metal_backend;

        if (m.hot_reload) {
            const double now = glfwGetTime();
            if (now - m.last_shader_check > 0.5) {
                m.last_shader_check = now;
                reload_shaders();
            }
        }

        refresh_pipelines();

        for (auto& [id, vp] : m.viewports) {
            if (!vp->has_view)
                continue;

            vp->has_view = false;
            render_viewport(*vp);
        }
    }

    void MetalRenderer::render_viewport(RenderViewport& viewport)
    {
        auto& m = *metal_backend;

        NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

        m.metal_command_buffer = m.metal_command_queue->commandBuffer();

        auto* pass_desc = static_cast<MTL::RenderPassDescriptor*>(
            viewport.target()->get_native_render_pass_descriptor()
        );

        auto* encoder = m.metal_command_buffer->renderCommandEncoder(pass_desc);

        const RenderView& view = viewport.view;

        update_sky_transforms(view);
        update_scene_transforms(view);

        MetalCommandList command_list(encoder);
        RenderContext context(command_list);

        if (m.m_sky_pass)
            m.m_sky_pass->execute(context, view, m_instances);
        if (m.m_scene_render_pass)
            m.m_scene_render_pass->execute(context, view, m_instances);

        m.metal_command_buffer->addCompletedHandler(
            [](MTL::CommandBuffer* command_buffer) {
                if (command_buffer->status() == MTL::CommandBufferStatusError) {
                    std::cerr << "Metal command buffer failed: ";

                    if (command_buffer->error()) {
                        std::cerr
                            << command_buffer->error()->localizedDescription()->utf8String();
                    }

                    std::cerr << '\n';
                }
            }
        );

        encoder->endEncoding();
        m.metal_command_buffer->commit();

        pool->release();
    }
}
