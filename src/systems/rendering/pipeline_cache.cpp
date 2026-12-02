#include "systems/rendering/pipeline_cache.h"
#include "core/log/log.h"
#include "systems/rendering/rhi/device.h"

#include <filesystem>

namespace Primitive {

PipelineCache::PipelineCache(IDevice& device, ShaderManager& shaders)
    : m_device(device), m_shaders(shaders) {}

PipelineHandle PipelineCache::add(PipelineKey key) {
    Entry entry;
    entry.key = std::move(key);
    m_entries.push_back(std::move(entry));
    return static_cast<PipelineHandle>(m_entries.size());
}

std::shared_ptr<IRenderPipelineState> PipelineCache::get(PipelineHandle handle) {
    if (handle == kInvalidPipeline || handle > m_entries.size())
        return nullptr;

    Entry& entry = m_entries[handle - 1];

    if (entry.generation != m_shaders.generation()) {
        entry.generation = m_shaders.generation();
        build(entry);
    }

    return entry.pso;
}

bool PipelineCache::build(Entry& entry) {
    const ShaderRef& primary = entry.key.mesh.valid() ? entry.key.mesh : entry.key.vertex;
    const std::string name = std::filesystem::path(primary.path).filename().string();

    RenderPipelineDesc desc = entry.key.state;
    std::vector<std::shared_ptr<CompiledShader>> held;

    auto resolve = [&](const ShaderRef& ref, auto& slot) {
        if (!ref.valid())
            return true;

        auto shader = m_shaders.get(ref.path, ref.defines);
        if (!shader)
            return false;

        slot = shader->function();
        held.push_back(std::move(shader));
        return true;
    };

    if (!resolve(entry.key.task, desc.task_shader) ||
        !resolve(entry.key.mesh, desc.mesh_shader) ||
        !resolve(entry.key.vertex, desc.vertex_shader) ||
        !resolve(entry.key.fragment, desc.fragment_shader)) {
        LOG_ERROR("Pipeline", "'", name, "' not built: a shader failed to compile",
                  entry.pso ? " (keeping the previous version)" : "");
        return false;
    }

    std::shared_ptr<IRenderPipelineState> pso;
    try {
        pso = m_device.create_pipeline_state(desc);
    } catch (const std::exception& e) {
        LOG_ERROR("Pipeline", "'", name, "' creation failed: ", e.what());
        return false;
    }

    if (!pso) {
        LOG_ERROR("Pipeline", "'", name, "' creation failed");
        return false;
    }

    entry.pso = std::move(pso);
    entry.shaders = std::move(held);
    return true;
}

}
