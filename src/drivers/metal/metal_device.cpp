#include "drivers/metal/metal_device.h"
#include "Metal/MTLComputePipeline.hpp"
#include "Metal/MTLDepthStencil.hpp"
#include "Metal/MTLDevice.hpp"
#include "Metal/MTLRenderCommandEncoder.hpp"
#include "Metal/MTLRenderPipeline.hpp"
#include "systems/rendering/rhi/framebuffer.h"
#include "drivers/metal/metal_buffer.h"
#include "drivers/metal/metal_framebuffer.h"
#include "drivers/metal/metal_render_pipeline_state.h"
#include "drivers/metal/metal_compute_pipeline_state.h"
#include "systems/rendering/rhi/render_pipeline_state.h"
#include "systems/rendering/rhi/compute_pipeline_state.h"


#include <iostream>
#include <memory>
namespace Primitive {

    std::shared_ptr<IBuffer> MetalDevice::create_buffer(const BufferDesc& desc) {
        return std::make_shared<MetalBuffer>(metal_device_, desc);
    }

    MTL::CompareFunction MetalDevice::to_metal_compare_function(const CompareFunc& func) {
        switch (func) {
            case CompareFunc::Never:
                return MTL::CompareFunctionNever;
                break;
            case CompareFunc::Less:
                return MTL::CompareFunctionLess;
                break;
            case CompareFunc::Equal:
                return MTL::CompareFunctionEqual;
                break;
            case CompareFunc::LessEqual:
                return MTL::CompareFunctionLessEqual;
                break;
            case CompareFunc::Greater:
                return MTL::CompareFunctionGreater;
                break;
            case CompareFunc::GreaterEqual:
                return MTL::CompareFunctionGreaterEqual;
                break;

            case CompareFunc::NotEqual:
                return MTL::CompareFunctionNotEqual;
                break;

            case CompareFunc::Always:
                return MTL::CompareFunctionAlways;
                break;

            default:
                return MTL::CompareFunctionAlways;
                break;
        }
    }

    std::shared_ptr<IFramebuffer> MetalDevice::create_framebuffer(const FramebufferDesc& desc) {
        return std::make_shared<MetalFramebuffer>(metal_device_, desc);
    }

    std::shared_ptr<IRenderPipelineState> MetalDevice::create_pipeline_state(const RenderPipelineDesc& desc) {
        switch(desc.pipeline_type) {
            case PipelineType::Standard:
                return create_vertex_pipeline_state(desc);
            case PipelineType::Mesh:
                return create_mesh_pipeline_state(desc);
            /* case PipelineType::Compute:
                return create_compute_pipeline_state(desc); */
            default:
                return nullptr;
        }
    }

    std::shared_ptr<IComputePipelineState> MetalDevice::create_compute_pipeline_state(const ComputePipelineDesc& desc) {
        auto compute_function = static_cast<MTL::Function*>(desc.compute_shader);

        auto* pso_desc = MTL::ComputePipelineDescriptor::alloc()->init();
        pso_desc->setComputeFunction(compute_function);
        pso_desc->setThreadGroupSizeIsMultipleOfThreadExecutionWidth(true);
        pso_desc->setMaxTotalThreadsPerThreadgroup(desc.max_total_threads_per_threadgroup);


        NS::Error* error = nullptr;
        MTL::ComputePipelineState* pso = metal_device_->newComputePipelineState(pso_desc, MTL::PipelineOptionNone, nullptr, &error);


        if (!pso) {
            std::cerr << "Failed to create pipeline '"
                        << desc.debug_name << "': "
                        << (error ? error->localizedDescription()->utf8String() : "Unknown Metal error")
                        << '\n';

            if (error) {
                error->release();
            }

            pso_desc->release();
            return nullptr;
        }

        pso_desc->release();

        return std::make_shared<MetalComputePipelineState>(pso, desc.debug_name);
    }


    std::shared_ptr<IRenderPipelineState> MetalDevice::create_vertex_pipeline_state(const RenderPipelineDesc& desc) {


        auto vertex_function = static_cast<MTL::Function*>(desc.vertex_shader);
        auto fragment_function = static_cast<MTL::Function*>(desc.fragment_shader);

        auto* pso_desc = MTL::RenderPipelineDescriptor::alloc()->init();
        pso_desc->setVertexFunction(vertex_function);
        pso_desc->setFragmentFunction(fragment_function);
        pso_desc->colorAttachments()->object(0)->setPixelFormat(static_cast<MTL::PixelFormat>(desc.color_format));
        pso_desc->setSampleCount(desc.sample_count);
        pso_desc->setDepthAttachmentPixelFormat(static_cast<MTL::PixelFormat>(desc.depth_format));

        NS::Error* error = nullptr;
        MTL::RenderPipelineState* pso = metal_device_->newRenderPipelineState(pso_desc, &error);


        if (!pso) {
            std::cerr << "Failed to create pipeline '"
                        << desc.debug_name << "': "
                        << (error ? error->localizedDescription()->utf8String()
                                : "Unknown Metal error")
                        << '\n';

            pso_desc->release();
            return nullptr;
        }

        pso_desc->release();

        MTL::DepthStencilState* dss = nullptr;
        if (desc.depth_stencil.depth_test_enable) {
            auto* depth_stencil_descriptor = MTL::DepthStencilDescriptor::alloc()->init();
            depth_stencil_descriptor->setDepthCompareFunction(to_metal_compare_function(desc.depth_stencil.depth_compare_op));
            depth_stencil_descriptor->setDepthWriteEnabled(desc.depth_stencil.depth_write_enable);
            dss = metal_device_->newDepthStencilState(depth_stencil_descriptor);
            depth_stencil_descriptor->release();
        }

        MTL::Winding winding = (desc.rasterizer.winding_order == WindingOrder::Clockwise) ? MTL::WindingClockwise : MTL::WindingCounterClockwise;

        MTL::CullMode cull = (desc.rasterizer.cull_mode == CullMode::Back) ? MTL::CullModeBack : (desc.rasterizer.cull_mode == CullMode::Front ? MTL::CullModeFront : MTL::CullModeNone);
        //MTL::CullMode cull = MTL::CullModeNone;

        return std::make_shared<MetalRenderPipelineState>(pso, dss, winding, cull, desc.debug_name);

    }


    std::shared_ptr<IRenderPipelineState> MetalDevice::create_mesh_pipeline_state(const RenderPipelineDesc& desc) {
        auto task_function = static_cast<MTL::Function*>(desc.task_shader);
        auto mesh_function = static_cast<MTL::Function*>(desc.mesh_shader);
        auto fragment_function = static_cast<MTL::Function*>(desc.fragment_shader);

        auto* pso_desc = MTL::MeshRenderPipelineDescriptor::alloc()->init();
        pso_desc->setMeshFunction(mesh_function);
        pso_desc->setFragmentFunction(fragment_function);

        pso_desc->setMaxTotalThreadsPerMeshThreadgroup(desc.max_mesh_threads_per_threadgroup);
        pso_desc->setMeshThreadgroupSizeIsMultipleOfThreadExecutionWidth(
            desc.mesh_threadgroup_size_is_multiple_of_execution_width
        );

        if (task_function) {
            pso_desc->setObjectFunction(task_function);
            pso_desc->setMaxTotalThreadsPerObjectThreadgroup(desc.max_object_threads_per_threadgroup);
            pso_desc->setPayloadMemoryLength(desc.payload_memory_length);
            pso_desc->setObjectThreadgroupSizeIsMultipleOfThreadExecutionWidth(
                desc.object_threadgroup_size_is_multiple_of_execution_width
            );
        } else {
            pso_desc->setMaxTotalThreadsPerObjectThreadgroup(0);
        }

        pso_desc->colorAttachments()->object(0)->setPixelFormat(static_cast<MTL::PixelFormat>(desc.color_format));
        pso_desc->setRasterSampleCount(desc.sample_count);
        pso_desc->setDepthAttachmentPixelFormat(static_cast<MTL::PixelFormat>(desc.depth_format));

        NS::Error* error = nullptr;
        MTL::RenderPipelineState* pso = metal_device_->newRenderPipelineState(pso_desc, MTL::PipelineOptionNone, nullptr, &error);


        if (!pso) {
            std::cerr << "Failed to create pipeline '"
                        << desc.debug_name << "': "
                        << (error ? error->localizedDescription()->utf8String()
                                : "Unknown Metal error")
                        << '\n';

            pso_desc->release();
            return nullptr;
        }

        pso_desc->release();

        MTL::DepthStencilState* dss = nullptr;
        if (desc.depth_stencil.depth_test_enable) {
            auto* depth_stencil_descriptor = MTL::DepthStencilDescriptor::alloc()->init();
            depth_stencil_descriptor->setDepthCompareFunction(to_metal_compare_function(desc.depth_stencil.depth_compare_op));
            depth_stencil_descriptor->setDepthWriteEnabled(desc.depth_stencil.depth_write_enable);
            dss = metal_device_->newDepthStencilState(depth_stencil_descriptor);
            depth_stencil_descriptor->release();
        }

        MTL::Winding winding = (desc.rasterizer.winding_order == WindingOrder::Clockwise) ? MTL::WindingClockwise : MTL::WindingCounterClockwise;
        MTL::CullMode cull = (desc.rasterizer.cull_mode == CullMode::Back) ? MTL::CullModeBack : (desc.rasterizer.cull_mode == CullMode::Front ? MTL::CullModeFront : MTL::CullModeNone);
        //MTL::CullMode cull = MTL::CullModeNone;

        return std::make_shared<MetalRenderPipelineState>(pso, dss, winding, cull, desc.debug_name);
    };
}
