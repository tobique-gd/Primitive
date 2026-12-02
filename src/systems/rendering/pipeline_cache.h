#pragma once

#include "systems/rendering/rhi/render_pipeline_state.h"
#include "systems/rendering/shaders/shader_manager.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Primitive {

class IDevice;

using PipelineHandle = uint32_t;
constexpr PipelineHandle kInvalidPipeline = 0;

struct ShaderRef {
    std::string path;
    ShaderDefines defines;
    bool valid() const { return !path.empty(); }
};

struct PipelineKey {
    RenderPipelineDesc state;
    ShaderRef task, mesh, vertex, fragment;
};

class PipelineCache {
public:
    PipelineCache(IDevice& device, ShaderManager& shaders);

    PipelineHandle add(PipelineKey key);

    std::shared_ptr<IRenderPipelineState> get(PipelineHandle handle);

private:
    struct Entry {
        PipelineKey key;
        std::shared_ptr<IRenderPipelineState> pso;
        std::vector<std::shared_ptr<CompiledShader>> shaders;
        uint64_t generation = ~0ull;
    };

    bool build(Entry& entry);

    IDevice& m_device;
    ShaderManager& m_shaders;
    std::vector<Entry> m_entries;
};

}
