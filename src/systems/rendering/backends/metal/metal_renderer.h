#pragma once

#include <QuartzCore/CAMetalLayer.hpp>
#include <memory>
#include <shared_mutex>


#include "core/guid.h"
#include "core/project/project_manager.h"
#include "drivers/metal/metal_device.h"
#include "imgui.h"
#include "scene/scene.h"
#include "systems/display/iwindow.h"
#include "systems/rendering/render_viewport.h"
#include "systems/rendering/rendering_system.h"
#include "systems/rendering/rhi/device.h"
#include "systems/rendering/rhi/texture_2d.h"

namespace MTL {
    class RenderCommandEncoder;
    class DepthStencilState;
    class RenderPassDescriptor;
}


namespace Primitive {

    class MetalRenderer : public RenderingSystem
    {
    public:
        MetalRenderer();
        ~MetalRenderer() override;

        void init(IWindow& window, std::shared_ptr<ProjectManager> project_manager) override;
        void shutdown() override;

        void begin_frame() override;
        void end_frame() override;

        void draw() override;

        void on_window_resize(int width, int height) override;

        void* get_overlay_render_pass_descriptor() const override;

        void render_overlay(
            const std::function<void(void*, void*)>& callback
        ) override;

        void set_overlay_callback(
            std::function<void(void*, void*)> callback
        ) override;

        void* get_native_device() const override;

        RenderInstanceID create_instance(std::shared_ptr<Mesh> mesh,
                                         const glm::mat4x4 &transform);

        RenderViewportID create_viewport(glm::ivec2 size, int samples) override;
        void destroy_viewport(RenderViewportID id) override;
        void viewport_set_size(RenderViewportID id, glm::ivec2 size) override;
        void viewport_set_view(RenderViewportID id, const RenderView& view) override;
        std::shared_ptr<Texture2D>
        viewport_get_texture(RenderViewportID id) override;
        void reload_shaders();
        void reload_scene(std::shared_ptr<ProjectManager> project_maanger);

    private:
        void init_device();
        void refresh_pipelines();
        void create_cube();

        void create_command_queue();
        void create_buffers();

        void render_viewport(RenderViewport& viewport);
        void update_sky_transforms(const RenderView& view);
        void update_scene_transforms(const RenderView& view);

        struct Impl;
        Impl* metal_backend = nullptr;

        std::shared_ptr<GPUMesh> get_or_upload_mesh(Mesh &mesh);

        std::shared_ptr<ProjectManager> project_manager;
        GUID m_opend_scene_guid;



    };
}
