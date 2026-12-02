#include "systems/rendering/passes/scene_render_pass.h"
#include "systems/rendering/rhi/render_context.h"
#include "systems/rendering/rhi/command_list.h"
#include <algorithm>
#include <iostream>

namespace Primitive {

    SceneRenderPass::SceneRenderPass(std::shared_ptr<IRenderPipelineState> pipeline)
        : m_pipeline(std::move(pipeline)) {}

    void SceneRenderPass::execute(RenderContext& context,
                                  const RenderView& view,
                                  const std::vector<RenderInstance>& instances) {
        auto& command_list = context.get_command_list();

        command_list.set_viewport(0, 0, view.viewport.x, view.viewport.y);
        command_list.set_pipeline_state(m_pipeline);

        constexpr uint32_t kObjectThreadsPerGroup = 32;
        constexpr uint32_t kMeshThreadsPerGroup = 32;

        for (const auto& instance : instances) {
            if (!instance.active || !instance.visible)
                continue;

            if (!instance.mesh || !instance.gpu_mesh || !instance.transform_buffer)
                continue;

            if (!instance.gpu_mesh->vertex_buffer ||
                !instance.gpu_mesh->meshlet_bounds ||
                !instance.gpu_mesh->meshlet_vertices ||
                !instance.gpu_mesh->meshlet_buffer ||
                !instance.gpu_mesh->meshlet_triangles)
                continue;

            uint32_t meshlet_count = instance.gpu_mesh->meshlet_count;
            if (meshlet_count == 0)
                continue;

            command_list.set_object_buffer(instance.gpu_mesh->meshlet_bounds, 1);
            command_list.set_object_buffer(instance.transform_buffer, 2);
            command_list.set_object_bytes(&meshlet_count, sizeof(uint32_t), 0);

            command_list.set_mesh_buffer(instance.gpu_mesh->meshlet_buffer, 0);
            command_list.set_mesh_buffer(instance.transform_buffer, 1);
            command_list.set_mesh_buffer(instance.gpu_mesh->meshlet_vertices, 2);
            command_list.set_mesh_buffer(instance.gpu_mesh->vertex_buffer, 3);
            command_list.set_mesh_buffer(instance.gpu_mesh->meshlet_triangles, 4);

            uint32_t object_threadgroups =
                (meshlet_count + kObjectThreadsPerGroup - 1) / kObjectThreadsPerGroup;

            MTL::Size threadgroups_per_grid(object_threadgroups, 1, 1);
            MTL::Size threads_per_object_threadgroup(kObjectThreadsPerGroup, 1, 1);
            MTL::Size threads_per_mesh_threadgroup(kMeshThreadsPerGroup, 1, 1);

            command_list.draw_mesh_threadgroups(
                threadgroups_per_grid,
                threads_per_object_threadgroup,
                threads_per_mesh_threadgroup
            );
        }
    }


}
