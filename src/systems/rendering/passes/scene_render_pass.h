#pragma once

#include "render_pass.h"

#include "systems/rendering/include/render_view.h"
#include "systems/rendering/rendering_system.h"
#include "systems/rendering/rhi/render_pipeline_state.h"

#include <memory>
#include <vector>

namespace Primitive {

    class SceneRenderPass final : public IRenderPass {
    public:
        explicit SceneRenderPass(
            std::shared_ptr<IRenderPipelineState> pipeline
        );

        void execute(RenderContext& context,const RenderView& view, const std::vector<RenderInstance>& instances) override;

    private:
        std::shared_ptr<IRenderPipelineState> m_pipeline;
    };

}
