#pragma once

#include "render_pass.h"

#include "systems/rendering/include/render_view.h"
#include "systems/rendering/rhi/buffer.h"
#include "systems/rendering/rhi/render_pipeline_state.h"

#include <cstdint>
#include <memory>

namespace Primitive {

    class SkyPass final : public IRenderPass {
    public:
        SkyPass(
            std::shared_ptr<IBuffer> vertex_buffer,
            std::shared_ptr<IBuffer> index_buffer,
            std::shared_ptr<IBuffer> transform_buffer,
            std::shared_ptr<IRenderPipelineState> pipeline
        );

        void execute(RenderContext& context, const RenderView& view,  const std::vector<RenderInstance>& instances) override;

    private:
        std::shared_ptr<IBuffer> m_vertex_buffer;
        std::shared_ptr<IBuffer> m_index_buffer;
        std::shared_ptr<IBuffer> m_transform_buffer;
        std::shared_ptr<IRenderPipelineState> m_pipeline;

    };

}
