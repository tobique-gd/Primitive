#include "core/layers/render_layer.h"
#include "core/events/ievent.h"
#include "core/events/rendering_events.h"
#include "systems/rendering/rendering_system.h"
#include "systems/rendering/rhi/texture_2d.h"
#include <iostream>
#include <memory>

namespace Primitive {
    RenderLayer::RenderLayer(std::shared_ptr<RenderingSystem> renderer,
                            std::shared_ptr<ProjectManager> project_manager
                            )
                            : m_project_manager(project_manager)
                            , m_renderer(renderer) {

    }

    void RenderLayer::on_attach() {
        m_root = std::make_unique<Window>();
        m_root->set_update_mode(Viewport::UpdateMode::Disabled);

        m_scene_view = static_cast<SubViewport*>(m_root->add_child(std::make_unique<SubViewport>()));
        m_scene_view->set_size({1280, 720});

        m_camera = static_cast<Camera3D*>(m_scene_view->add_child(std::make_unique<Camera3D>()));
        m_camera->position = glm::vec3(0.0f, 0.0f, 0.0f);

        m_root->start_tree();

    }

    void RenderLayer::on_detach() {
        if (m_root)
            m_root->stop_tree();

        m_camera = nullptr;
        m_scene_view = nullptr;
        m_root.reset();
    }

    void RenderLayer::on_update()
    {
        if (!m_root || !m_scene_view)
            return;

        update_viewports(*m_root, *m_renderer);
        m_renderer->draw();

        std::shared_ptr<Texture2D> texture =
            m_renderer->viewport_get_texture(m_scene_view->get_render_id());

        m_event_dispatcher->dispatch_event(
            std::make_shared<NewFrameRenderedEvent>(texture)
        );
    }

    void RenderLayer::on_event(std::shared_ptr<IEvent> event) {
        if (event->get_type() == EventType::VIEWPORT_CAMERA_INPUT) {
            auto e = std::static_pointer_cast<ViewportCameraInputEvent>(event);

            if (m_camera) {
                FlyCameraInput in;
                in.move = e->move;
                in.look = e->look;
                in.dt = e->dt;
                in.fast = e->fast;
                m_fly_camera.apply(*m_camera, in);
            }

            event->consume();
            return;
        }

        if (event->get_type() != EventType::VIEWPORT_SIZE_CHANGED) {
            return;
        }

        auto viewport_event = std::static_pointer_cast<ViewportSizeChangedEvent>(event);

        if (m_scene_view)
            m_scene_view->set_size({viewport_event->width, viewport_event->height});

        event->consume();
    }

}
