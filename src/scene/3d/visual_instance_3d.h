#pragma once

#include "scene/3d/node_3d.h"
#include "scene/resources/3d/aabb.h"

class VisualInstance3D : public Node3D {
    public:
        PRIMITIVE_NODE(VisualInstance3D, Node3D)
        explicit VisualInstance3D(const std::string& name = "VisualInstance3D") : Node3D(name) {}
        AABB aabb;

};
