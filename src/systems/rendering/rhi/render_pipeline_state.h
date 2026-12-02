#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <Metal/Metal.hpp>

namespace Primitive
{
    enum class PipelineType {
        Standard,
        Mesh,

    };

    enum class PrimitiveTopology {
        TriangleList,
        TriangleStrip,
        LineList,
        PointList
    };

    enum class CullMode {
        None,
        Front,
        Back
    };

    enum class WindingOrder {
        CounterClockwise,
        Clockwise
    };

    enum class CompareFunc {
        Never,
        Less,
        Equal,
        LessEqual,
        Greater,
        NotEqual,
        GreaterEqual,
        Always
    };

    enum class BlendFactor {
        Zero,
        One,
        SrcColor,
        OneMinusSrcColor,
        SrcAlpha,
        OneMinusSrcAlpha,
        DstAlpha,
        OneMinusDstAlpha
    };

    enum class BlendOp {
        Add,
        Subtract,
        ReverseSubtract,
        Min,
        Max
    };

    struct BlendState {
        bool enable_blending = false;
        BlendFactor src_color_factor = BlendFactor::SrcAlpha;
        BlendFactor dst_color_factor = BlendFactor::OneMinusSrcAlpha;
        BlendOp color_op = BlendOp::Add;
        BlendFactor src_alpha_factor = BlendFactor::One;
        BlendFactor dst_alpha_factor = BlendFactor::Zero;
        BlendOp alpha_op = BlendOp::Add;
    };

    struct DepthStencilDesc {
        bool depth_test_enable = true;
        bool depth_write_enable = true;
        CompareFunc depth_compare_op = CompareFunc::LessEqual;
    };

    struct RasterizerDesc {
        CullMode cull_mode = CullMode::Back;
        WindingOrder winding_order = WindingOrder::Clockwise;
        bool wireframe = false;
    };

    struct RenderPipelineDesc {
        void* vertex_shader = nullptr;
        void* fragment_shader = nullptr;
        void* mesh_shader = nullptr;
        void* task_shader = nullptr;

        PipelineType pipeline_type;
        uint32_t threadgroups_per_grid;
        uint32_t threads_per_threadgroup;
        uint32_t task_threads_per_threadgroup;
        uint32_t max_object_threads_per_threadgroup = 32;
        uint32_t max_mesh_threads_per_threadgroup = 32;
        uint32_t payload_memory_length = 0;
        bool object_threadgroup_size_is_multiple_of_execution_width = true;
        bool mesh_threadgroup_size_is_multiple_of_execution_width = true;

        RasterizerDesc rasterizer;
        DepthStencilDesc depth_stencil;
        BlendState blend_state;
        PrimitiveTopology topology = PrimitiveTopology::TriangleList;

        uint32_t color_format = 0;
        uint32_t depth_format = 0;
        int sample_count = 1;
        std::string debug_name;
    };

    class IRenderPipelineState {
        public:
            virtual ~IRenderPipelineState() = default;

            virtual const std::string& get_debug_name() const = 0;
    };

}
