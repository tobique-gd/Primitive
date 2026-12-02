#pragma once

#include "systems/rendering/rhi/buffer.h"
#include "systems/rendering/rhi/render_pipeline_state.h"
#include <memory>
namespace Primitive {
    class ICommandList {
        public:
            virtual ~ICommandList() = default;
            virtual void set_pipeline_state(std::shared_ptr<IRenderPipelineState> state) = 0;
            virtual void set_vertex_buffer(std::shared_ptr<IBuffer> buffer, uint32_t index) = 0;
            virtual void set_mesh_buffer(std::shared_ptr<IBuffer> buffer, uint32_t index) = 0;
            virtual void set_object_buffer(std::shared_ptr<IBuffer> buffer, uint32_t index, size_t offset = 0) = 0;
            virtual void set_object_bytes(const void* data, size_t length, uint32_t index) = 0;
            virtual void set_index_buffer(std::shared_ptr<IBuffer> buffer) = 0;
            virtual void draw_indexed(uint32_t index_count, uint32_t first_index) = 0;
            virtual void draw(uint32_t vertex_count, uint32_t first_vertex) = 0;
            virtual void draw_mesh_threadgroups(MTL::Size threadgroups_per_grid, MTL::Size threads_per_threadgroup, MTL::Size object_threads_per_threadgroup) = 0;

            virtual void set_viewport(
                uint32_t x,
                uint32_t y,
                uint32_t width,
                uint32_t height
            ) = 0;


    };
}
