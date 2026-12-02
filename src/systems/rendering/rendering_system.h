#pragma once

#include "core/project/project_manager.h"
#include "scene/resources/3d/mesh.h"
#include "systems/display/iwindow.h"
#include "systems/rendering/include/render_types.h"
#include "systems/rendering/include/render_view.h"
#include "systems/rendering/rhi/buffer.h"
#include "systems/rendering/rhi/texture_2d.h"

#include <functional>
#include <glm/glm.hpp>
#include <memory>
#include <unordered_map>
#include <vector>

namespace Primitive {
    using RenderInstanceID = uint32_t;

    struct GPUMesh {
        std::shared_ptr<IBuffer> vertex_buffer;
        std::shared_ptr<IBuffer> index_buffer;
        std::shared_ptr<IBuffer> meshlet_buffer;
        std::shared_ptr<IBuffer> meshlet_vertices;
        std::shared_ptr<IBuffer> meshlet_triangles;
        std::shared_ptr<IBuffer> meshlet_bounds;
        uint32_t meshlet_count = 0;
    };

    struct RenderInstance {
        RenderInstanceID id = 0;
        std::shared_ptr<GPUMesh> gpu_mesh;
        std::shared_ptr<Mesh> mesh;
        glm::mat4x4 transform{1.0f};
        std::shared_ptr<IBuffer> transform_buffer;
        bool active = true;
        bool visible = true;
    };

    class RenderingSystem
    {
    public:
        RenderingSystem() { s_instance = this; }
        virtual ~RenderingSystem() { if (s_instance == this) s_instance = nullptr; }

        static RenderingSystem* get() { return s_instance; }

        virtual void init(IWindow& window, std::shared_ptr<ProjectManager> project_manager) = 0;
        virtual void shutdown() = 0;

        virtual void begin_frame() = 0;
        virtual void end_frame() = 0;

        virtual void draw() = 0;


        virtual void on_window_resize(int width, int height) = 0;

        virtual void* get_native_device() const = 0;

        virtual void render_overlay(const std::function<void(void*, void*)>& callback) = 0;
        virtual void* get_overlay_render_pass_descriptor() const = 0;
        virtual void set_overlay_callback(
            std::function<void(void*, void*)> callback
        ) = 0;

        virtual RenderViewportID create_viewport(glm::ivec2 size, int samples) { return 0; }
        virtual void destroy_viewport(RenderViewportID id) {}
        virtual void viewport_set_size(RenderViewportID id, glm::ivec2 size) {}
        virtual void viewport_set_view(RenderViewportID id, const RenderView& view) {}
        virtual std::shared_ptr<Texture2D> viewport_get_texture(RenderViewportID id) { return nullptr; }

        RenderInstanceID create_instance(
            std::shared_ptr<Mesh> mesh,
            const glm::mat4x4& transform
        );

        void update_instance(
            RenderInstanceID id,
            const glm::mat4x4& transform
        );

        void destroy_instance(RenderInstanceID id);

    protected:
        std::vector<RenderInstance> m_instances;
        std::unordered_map<const Mesh*, std::shared_ptr<GPUMesh>> m_gpu_mesh_cache;

    private:
        static inline RenderingSystem* s_instance = nullptr;
    };
}
