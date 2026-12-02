#pragma once

#include "scene/3d/visual_instance_3d.h"
#include "scene/main/node.h"
#include "scene/resources/3d/mesh.h"

class GeometryInstance3D : public VisualInstance3D {
    public:
        PRIMITIVE_NODE(GeometryInstance3D, VisualInstance3D)
        GeometryInstance3D(const std::string& name = "GeometryInstance3D") : VisualInstance3D(name) {}

        Mesh mesh;

};
