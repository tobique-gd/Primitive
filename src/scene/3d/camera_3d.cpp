#include "scene/3d/camera_3d.h"
#include "scene/main/viewport.h"
#include <glm/ext/matrix_clip_space.hpp>

namespace Primitive {

RenderView Camera3D::make_view(glm::ivec2 size) const {
    RenderView v;
    const glm::mat4 world = get_global_transform();

    v.view = glm::inverse(world);
    v.camera_pos = glm::vec3(world[3]);
    v.viewport = size;

    const float aspect = float(size.x) / float(glm::max(size.y, 1));

    if (projection == Projection::Perspective) {
        v.proj = glm::perspectiveRH_ZO(glm::radians(fov_degrees), aspect, near_z, far_z);
    } else {
        const float h = ortho_size * 0.5f;
        const float w = h * aspect;
        v.proj = glm::orthoRH_ZO(-w, w, -h, h, near_z, far_z);
    }

    v.view_proj = v.proj * v.view;
    return v;
}

Viewport* Camera3D::find_viewport() const {
    for (Node* n = get_parent(); n; n = n->get_parent())
        if (auto* vp = dynamic_cast<Viewport*>(n))
            return vp;
    return nullptr;
}

void Camera3D::make_current() {
    if (Viewport* vp = find_viewport())
        vp->set_camera_3d(this);
}

void Camera3D::_enter_tree() {
    Node3D::_enter_tree();

    if (Viewport* vp = find_viewport())
        if (!vp->get_camera_3d())
            vp->set_camera_3d(this);
}

void Camera3D::_exit_tree() {
    if (Viewport* vp = find_viewport())
        if (vp->get_camera_3d() == this)
            vp->set_camera_3d(nullptr);

    Node3D::_exit_tree();
}

void Camera3D::collect_properties(PropertyList& out) {
    Node3D::collect_properties(out);

}

}
