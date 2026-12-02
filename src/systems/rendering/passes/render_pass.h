#pragma once

#include <cstdint>

#include "systems/rendering/include/render_view.h"
#include "systems/rendering/rendering_system.h"
#include "systems/rendering/rhi/render_context.h"

namespace Primitive {

    class IRenderPass {
        public:
            virtual ~IRenderPass() = default;

            virtual void execute(RenderContext& context, const RenderView& view,  const std::vector<RenderInstance>& instances) = 0;
        };

}
