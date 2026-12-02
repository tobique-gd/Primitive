
#include "scene/node_registry.h"

#include "editor/ui/IconsFontAwesome6.h"
#include "editor/ui/ui_theme.h"

#include "scene/main/node.h"
#include "scene/3d/node_3d.h"
#include "scene/3d/visual_instance_3d.h"
#include "scene/3d/camera_3d.h"
#include "scene/3d/geometry_instance_3d.h"

namespace Primitive {

void register_node_types() {
    auto& registry = NodeRegistry::get();

    registry.add<Node>(
        "Node",
        "",
        ICON_FA_CIRCLE_NODES,
        UIColors::text_disabled
    );

    registry.add<Node3D>(
        "Node3D",
        "Node",
        ICON_FA_CUBES,
        ImVec4(0.60f, 0.90f, 0.60f, 1.0f)
    );

    registry.add_abstract<VisualInstance3D>(
        "VisualInstance3D",
        "Node3D",
        ICON_FA_EYE,
        ImVec4(0.75f, 0.75f, 0.75f, 1.0f)
    );

    registry.add<GeometryInstance3D>(
        "GeometryInstance3D",
        "VisualInstance3D",
        ICON_FA_CUBE,
        ImVec4(1.00f, 0.65f, 0.40f, 1.0f)
    );

    registry.add<Camera3D>(
        "Camera3D",
        "Node3D",
        ICON_FA_VIDEO,
        ImVec4(0.55f, 0.80f, 1.00f, 1.0f)
    );
}

}
