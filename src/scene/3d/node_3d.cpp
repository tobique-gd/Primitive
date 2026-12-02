#include "scene/3d/node_3d.h"
#include "glm/ext/matrix_transform.hpp"

glm::mat4x4 Node3D::get_transform() const {
    glm::mat4x4 t = glm::translate(glm::mat4x4(1.0f), position);
    t = glm::rotate(t, rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    t = glm::rotate(t, rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    t = glm::rotate(t, rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    t = glm::scale(t, scale);
    return t;
}

glm::mat4x4 Node3D::get_global_transform() const {
    for (const Node* p = get_parent(); p; p = p->get_parent()) {
        if (auto* parent3d = dynamic_cast<const Node3D*>(p))
            return parent3d->get_global_transform() * get_transform();
    }
    return get_transform();
}

void Node3D::collect_properties(PropertyList& out) {
    Node::collect_properties(out);

    out.add(
        "position",
        &position,
        PropertyList::Type::Vec3
    );

    out.add(
        "rotation",
        &rotation,
        PropertyList::Type::Vec3
    );

    out.add(
        "scale",
        &scale,
        PropertyList::Type::Vec3
    );
}
