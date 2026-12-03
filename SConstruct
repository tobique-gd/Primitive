env = Environment(
    tools=['default', 'compilation_db'],
    CC='clang',
    CXX='clang++'
)

env.Append(
    CCFLAGS=['-O2', '-Wall'],
    CXXFLAGS=['-std=c++20']
)

env.Append(CPPPATH=[
    Dir('.'),
    'src',
    'thirdparty/glm',
    'thirdparty/glfw/include',
    'thirdparty/imgui',
    'thirdparty/imgui/backends',
    'thirdparty/glslang',
    'thirdparty/glslang/glslang',
    'thirdparty/glslang/SPIRV',
    'thirdparty/spirv-cross',
    'thirdparty/assimp/include',
    'thirdparty/assimp/build/include',
    'thirdparty/meshoptimizer/src',
    'thirdparty/nfd/src/include'
])

env.Append(
    LIBPATH=[
        'thirdparty/glfw/build/src',
        'thirdparty/assimp/build/lib'
    ],
    LIBS=[
        'glfw3',
        'assimp',
        'z'
    ]
)

source_files = [
    'editor/editor_main.cpp',
    'editor/project/editor_meta.cpp',
    'editor/project/scene_session.cpp',


    'src/systems/display/display_system.cpp',
    'src/core/guid.cpp',
    'src/core/log/log.cpp',

    'src/core/project/project_manager.cpp',

    'src/core/layers/layer_stack.cpp',
    'editor/layers/editor_layer.cpp',
    'src/core/layers/render_layer.cpp',

    'src/scene/scene_manager.cpp',
    'src/scene/scene.cpp',
    'src/scene/main/node.cpp',
    'src/scene/3d/node_3d.cpp',
    'src/scene/3d/camera_3d.cpp',
    'src/scene/3d/visual_instance_3d.cpp',
    'src/scene/3d/geometry_instance_3d.cpp',
    'src/scene/main/viewport.cpp',


    'editor/panels/launcher_panel.cpp',
    'editor/panels/viewport_panel.cpp',
    'editor/panels/console_panel.cpp',
    'editor/panels/hierarchy_panel.cpp',
    'editor/panels/inspector_panel.cpp',



    'editor/ui/ui_context.cpp',
    'editor/ui/backend/metal_ui_backend.cpp',
    'editor/ui/backend/glfw_ui_backend.cpp',
    'editor/import/resource_importer_scene.cpp',

    'src/platform/macos/GLFWWindow.cpp',

    'src/systems/rendering/rendering_system.cpp',
    'src/systems/rendering/render_viewport.cpp',
    'src/systems/rendering/backends/metal/metal_renderer.cpp',
    'src/systems/rendering/passes/scene_render_pass.cpp',
    'src/systems/rendering/passes/sky_pass.cpp',
    'src/platform/macos/cocoa_bridge.mm',
    'src/drivers/metal/mtl_impl.cpp',

    'src/systems/rendering/frame_graph/render_graph.cpp',


    'src/drivers/metal/metal_device.cpp',
    'src/drivers/metal/metal_framebuffer.cpp',
    'src/drivers/metal/metal_swapchain.cpp',


    'src/systems/rendering/shaders/shader_compiler.cpp',
    'src/systems/rendering/shaders/shader_manager.cpp',
    'src/systems/rendering/pipeline_cache.cpp',


    'thirdparty/imgui/imgui.cpp',
    'thirdparty/imgui/imgui_draw.cpp',
    'thirdparty/imgui/imgui_tables.cpp',
    'thirdparty/imgui/imgui_widgets.cpp',
    'thirdparty/imgui/backends/imgui_impl_glfw.cpp',

    'thirdparty/glslang/glslang/OSDependent/Unix/ossource.cpp',

    'thirdparty/glslang/glslang/GenericCodeGen/CodeGen.cpp',
    'thirdparty/glslang/glslang/GenericCodeGen/Link.cpp',

    'thirdparty/glslang/glslang/MachineIndependent/ParseHelper.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/propagateNoContraction.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/Scan.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/Initialize.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/glslang_tab.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/limits.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/SpirvIntrinsics.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/parseConst.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/IntermTraverse.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/intermOut.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/iomapper.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/PoolAlloc.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/ShaderLang.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/InfoSink.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/Intermediate.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/SymbolTable.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/attribute.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/reflection.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/RemoveTree.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/Versions.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/Constant.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/linkValidate.cpp',

    'thirdparty/glslang/glslang/MachineIndependent/preprocessor/PpAtom.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/preprocessor/Pp.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/preprocessor/PpTokens.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/preprocessor/PpContext.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/preprocessor/PpScanner.cpp',
    'thirdparty/glslang/glslang/MachineIndependent/ParseContextBase.cpp',

    'thirdparty/glslang/glslang/ResourceLimits/ResourceLimits.cpp',

    'thirdparty/glslang/SPIRV/SpvPostProcess.cpp',
    'thirdparty/glslang/SPIRV/SpvTools.cpp',
    'thirdparty/glslang/SPIRV/InReadableOrder.cpp',
    'thirdparty/glslang/SPIRV/SpvBuilder.cpp',
    'thirdparty/glslang/SPIRV/GlslangToSpv.cpp',
    'thirdparty/glslang/SPIRV/Logger.cpp',

    'thirdparty/spirv-cross/spirv_cfg.cpp',
    'thirdparty/spirv-cross/spirv_cross.cpp',
    'thirdparty/spirv-cross/spirv_cross_parsed_ir.cpp',
    'thirdparty/spirv-cross/spirv_cross_util.cpp',
    'thirdparty/spirv-cross/spirv_glsl.cpp',
    'thirdparty/spirv-cross/spirv_msl.cpp',
    'thirdparty/spirv-cross/spirv_parser.cpp',

    'thirdparty/meshoptimizer/src/allocator.cpp',
    'thirdparty/meshoptimizer/src/clusterizer.cpp',
    'thirdparty/meshoptimizer/src/indexanalyzer.cpp',
    'thirdparty/meshoptimizer/src/indexcodec.cpp',
    'thirdparty/meshoptimizer/src/indexgenerator.cpp',
    'thirdparty/meshoptimizer/src/meshletcodec.cpp',
    'thirdparty/meshoptimizer/src/meshletutils.cpp',
    'thirdparty/meshoptimizer/src/opacitymap.cpp',
    'thirdparty/meshoptimizer/src/overdrawoptimizer.cpp',
    'thirdparty/meshoptimizer/src/partition.cpp',
    'thirdparty/meshoptimizer/src/quantization.cpp',
    'thirdparty/meshoptimizer/src/rasterizer.cpp',
    'thirdparty/meshoptimizer/src/remesher.cpp',
    'thirdparty/meshoptimizer/src/simplifier.cpp',
    'thirdparty/meshoptimizer/src/spatialorder.cpp',
    'thirdparty/meshoptimizer/src/stripifier.cpp',
    'thirdparty/meshoptimizer/src/tangentspace.cpp',
    'thirdparty/meshoptimizer/src/vcacheoptimizer.cpp',
    'thirdparty/meshoptimizer/src/vertexcodec.cpp',
    'thirdparty/meshoptimizer/src/vertexfilter.cpp',
    'thirdparty/meshoptimizer/src/vfetchoptimizer.cpp',

    'thirdparty/nfd/src/nfd_cocoa.m',
]

build_info = env.Command(
    'thirdparty/glslang/glslang/build_info.h',
    [
        'thirdparty/glslang/build_info.py',
        'thirdparty/glslang/build_info.h.tmpl'
    ],
    'python3 thirdparty/glslang/build_info.py '
    'thirdparty/glslang '
    '-i thirdparty/glslang/build_info.h.tmpl '
    '-o $TARGET'
)

env.Depends(source_files, build_info)

if env['PLATFORM'] == 'darwin':

    env.Append(
        CPPDEFINES=[
            'IMGUI_IMPL_METAL_CPP'
        ],
        CPPPATH=[
            'thirdparty/metal-cpp',
        ],
        FRAMEWORKS=[
            'Cocoa',
            'IOKit',
            'CoreVideo',
            'Metal',
            'QuartzCore',
            'UniformTypeIdentifiers'
        ]
    )

    source_files += [
        'thirdparty/imgui/backends/imgui_impl_metal.mm'
    ]

    source_files += Glob(
        'src/renderer/metal/*'
    )

else:
    source_files += [
        'thirdparty/imgui/backends/imgui_impl_vulkan.cpp'
    ]

    source_files += Glob(
        'src/renderer/vulkan/*'
    )

    if env['PLATFORM'] == 'win32':
        env.Append(
            LIBS=[
                'vulkan-1'
            ]
        )
    else:
        env.ParseConfig(
            'pkg-config --cflags --libs vulkan'
        )

compilation_db = env.CompilationDatabase(
    'compile_commands.json'
)

env.Program(
    target='Primitive',
    source=source_files
)
