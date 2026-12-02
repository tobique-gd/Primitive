#include "scene/main/viewport.h"
#include "scene/3d/camera_3d.h"
#include "systems/rendering/rendering_system.h"

#include <algorithm>

namespace Primitive {

void Viewport::_enter_tree() {
    Node::_enter_tree();

    if (!needs_render_target())
        return;

    auto* renderer = RenderingSystem::get();
    if (!renderer) return;

    m_render_id = renderer->create_viewport(m_size, m_samples);
    m_update_requested = true;
}

void Viewport::_exit_tree() {
    if (m_render_id != 0) {
        if (auto* renderer = RenderingSystem::get())
            renderer->destroy_viewport(m_render_id);
        m_render_id = 0;
    }

    m_camera = nullptr;

    Node::_exit_tree();
}

void Viewport::set_size(glm::ivec2 size) {
    size.x = std::max(size.x, 1);
    size.y = std::max(size.y, 1);

    if (size == m_size) return;
    m_size = size;
    m_update_requested = true;

    if (m_render_id != 0) {
        if (auto* renderer = RenderingSystem::get())
            renderer->viewport_set_size(m_render_id, m_size);
    }
}

void Viewport::set_camera_3d(Camera3D* camera) {
    if (m_camera == camera) return;
    m_camera = camera;
    m_update_requested = true;
}

void Viewport::set_update_mode(UpdateMode mode) {
    m_update_mode = mode;
    if (mode == UpdateMode::Once)
        m_update_requested = true;
}

bool Viewport::needs_update() {
    switch (m_update_mode) {
        case UpdateMode::Disabled:
            return false;

        case UpdateMode::Once: {
            const bool requested = m_update_requested;
            m_update_requested = false;
            return requested;
        }

        case UpdateMode::WhenVisible:
            return true;

        case UpdateMode::Always:
            return true;
    }
    return false;
}

static void update_viewports_recursive(Node& node, RenderingSystem& renderer) {
    if (auto* vp = dynamic_cast<Viewport*>(&node)) {
        if (vp->get_render_id() != 0 && vp->needs_update()) {
            if (Camera3D* cam = vp->get_camera_3d())
                renderer.viewport_set_view(vp->get_render_id(), cam->make_view(vp->get_size()));
        }
    }

    for (const auto& child : node.get_children())
        update_viewports_recursive(*child, renderer);
}

void update_viewports(Node& root, RenderingSystem& renderer) {
    update_viewports_recursive(root, renderer);
}

}
