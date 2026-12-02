#include "systems/rendering/rendering_system.h"

namespace Primitive {
    RenderInstanceID RenderingSystem::create_instance(
        std::shared_ptr<Mesh> mesh,
        const glm::mat4x4& transform
    ) {
        RenderInstance instance;
        instance.id = static_cast<RenderInstanceID>(m_instances.size());
        instance.mesh = std::move(mesh);
        instance.transform = transform;
        instance.active = true;
        instance.visible = true;

        const RenderInstanceID id = instance.id;
        m_instances.push_back(std::move(instance));
        return id;
    }

    void RenderingSystem::update_instance(RenderInstanceID id, const glm::mat4x4& transform) {
        if (id >= m_instances.size() || !m_instances[id].active) {
            return;
        }

        m_instances[id].transform = transform;
    }

    void RenderingSystem::destroy_instance(RenderInstanceID id) {
        if (id >= m_instances.size() || !m_instances[id].active) {
            return;
        }

        m_instances[id].visible = false;
        m_instances[id].active = false;
        m_instances[id].mesh.reset();
    }
}
