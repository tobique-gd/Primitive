#pragma once

#include "scene/3d/node_3d.h"
#include "systems/rendering/include/render_view.h"

namespace Primitive {

class Viewport;

class Camera3D : public Node3D {
public:
    PRIMITIVE_NODE(Camera3D, Node3D)
    enum class Projection { Perspective, Orthogonal };

    Camera3D() : Node3D("Camera3D") {}

    Projection projection = Projection::Perspective;
    float fov_degrees = 80.0f;
    float near_z = 0.01f;
    float far_z = 100.0f;
    float ortho_size = 10.0f;

    RenderView make_view(glm::ivec2 viewport_size) const;

    void make_current();

protected:
    void _enter_tree() override;
    void _exit_tree() override;

private:
    Viewport* find_viewport() const;
};

}
