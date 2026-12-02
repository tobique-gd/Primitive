#include "sky_pass.h"

#include "systems/rendering/include/render_view.h"
#include "systems/rendering/rhi/buffer.h"
#include "systems/rendering/rhi/render_pipeline_state.h"

#include <cstdint>
#include <memory>

namespace Primitive {
    SkyPass::SkyPass(
        std::shared_ptr<IBuffer> vertex_buffer,
        std::shared_ptr<IBuffer> index_buffer,
        std::shared_ptr<IBuffer> transform_buffer,
        std::shared_ptr<IRenderPipelineState> pipeline
    )
        : m_vertex_buffer(std::move(vertex_buffer))
        , m_index_buffer(std::move(index_buffer))
        , m_transform_buffer(std::move(transform_buffer))
        , m_pipeline(std::move(pipeline))
    {
    }

    void SkyPass::execute(RenderContext& context, const RenderView& view, const std::vector<RenderInstance>& instances)
    {
        auto& command_list = context.get_command_list();

        command_list.set_pipeline_state(m_pipeline);
        command_list.set_vertex_buffer(m_vertex_buffer, 0);
        command_list.set_vertex_buffer(m_transform_buffer, 1);
        command_list.set_index_buffer(m_index_buffer);
        command_list.draw_indexed(36, 0);
    }



}
