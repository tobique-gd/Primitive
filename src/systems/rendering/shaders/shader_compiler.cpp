#include "shader_compiler.h"

#include <glslang/Public/ShaderLang.h>
#include <glslang/Include/glslang_c_interface.h>
#include <SPIRV/GlslangToSpv.h>
#include <glslang/Public/ResourceLimits.h>
#include <spirv_msl.hpp>

#include <cstring>
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>

namespace Primitive {

    namespace {
        EShLanguage detect_glslang_stage(const std::string& stage) {
            if (stage == "vert" || stage == "vertex") return EShLangVertex;
            if (stage == "frag" || stage == "fragment") return EShLangFragment;
            if (stage == "comp" || stage == "compute") return EShLangCompute;
            if (stage == "geom" || stage == "geometry") return EShLangGeometry;
            if (stage == "tesc" || stage == "tesscontrol") return EShLangTessControl;
            if (stage == "tese" || stage == "tessevaluation") return EShLangTessEvaluation;
            if (stage == "mesh") return EShLangMesh;
            if (stage == "task") return EShLangTask;

            throw std::runtime_error("Unknown shader stage: " + stage);
        }

        class FileIncluder : public glslang::TShader::Includer {
        public:
            FileIncluder(std::filesystem::path base_dir, std::vector<std::string>* dependencies)
                : m_base_dir(std::move(base_dir)), m_dependencies(dependencies) {}

            IncludeResult* includeLocal(const char* header_name, const char* includer_name, size_t) override {
                return resolve(header_name, includer_name);
            }

            IncludeResult* includeSystem(const char* header_name, const char* includer_name, size_t) override {
                return resolve(header_name, includer_name);
            }

            void releaseInclude(IncludeResult* result) override {
                if (!result) return;
                delete[] static_cast<char*>(result->userData);
                delete result;
            }

        private:
            static IncludeResult* make_result(const std::string& name, const std::string& content) {
                char* data = new char[content.size() + 1];
                std::memcpy(data, content.c_str(), content.size() + 1);
                return new IncludeResult(name, data, content.size(), data);
            }

            IncludeResult* resolve(const char* header_name, const char* includer_name) {
                namespace fs = std::filesystem;

                std::vector<fs::path> candidates;
                if (includer_name && *includer_name)
                    candidates.push_back(fs::path(includer_name).parent_path() / header_name);
                candidates.push_back(m_base_dir / header_name);

                for (const auto& candidate : candidates) {
                    std::ifstream file(candidate, std::ios::binary);
                    if (!file.is_open())
                        continue;

                    std::stringstream buffer;
                    buffer << file.rdbuf();

                    const std::string full = candidate.lexically_normal().string();
                    if (m_dependencies)
                        m_dependencies->push_back(full);

                    return make_result(full, buffer.str());
                }

                return make_result("", std::string("cannot open include file: ") + header_name);
            }

            std::filesystem::path m_base_dir;
            std::vector<std::string>* m_dependencies;
        };
    }

ShaderCompiler::ShaderCompiler() {
    glslang::InitializeProcess();
}

ShaderCompiler::~ShaderCompiler() {
    glslang::FinalizeProcess();
}

std::string ShaderCompiler::detect_shader_stage(const std::string& filepath) const {
    std::filesystem::path path(filepath);
    std::string stem = path.stem().string();

    size_t last_dot = stem.rfind('.');
    if (last_dot != std::string::npos) {
        return stem.substr(last_dot + 1);
    }

    std::string ext = path.extension().string();
    if (ext == ".glsl") {
        std::string name_without_glsl = stem;
        size_t dot_pos = name_without_glsl.rfind('.');
        if (dot_pos != std::string::npos) {
            return name_without_glsl.substr(dot_pos + 1);
        }
    }

    throw std::runtime_error("Cannot detect shader stage from filename: " + filepath);
}

std::vector<uint32_t> ShaderCompiler::compile_glsl_to_spirv(
    const std::string& glsl_source,
    const std::string& stage,
    const ShaderCompileOptions& options
) {
    try {
        EShLanguage glslang_stage = detect_glslang_stage(stage);

        glslang::TShader shader(glslang_stage);
        const char* source = glsl_source.c_str();

        shader.setStrings(&source, 1);
        shader.setEnvInput(
            glslang::EShSourceGlsl,
            glslang_stage,
            glslang::EShClientVulkan,
            460
        );
        shader.setEnvClient(
            glslang::EShClientVulkan,
            glslang::EShTargetVulkan_1_3
        );
        shader.setEnvTarget(
            glslang::EShTargetSpv,
            glslang::EShTargetSpv_1_5
        );

        std::string preamble;
        for (const auto& [name, value] : options.defines)
            preamble += "#define " + name + " " + value + "\n";
        if (!preamble.empty())
            shader.setPreamble(preamble.c_str());

        FileIncluder includer(
            options.include_dir.empty() ? std::filesystem::path(".") : std::filesystem::path(options.include_dir),
            options.dependencies
        );

        const TBuiltInResource* resources = GetDefaultResources();

        if (!shader.parse(
            resources,
            460,
            false,
            static_cast<EShMessages>(
                EShMsgDefault | EShMsgSpvRules | EShMsgVulkanRules | EShMsgEnhanced
            ),
            includer
        )) {
            last_error_ =
                std::string(shader.getInfoLog()) + "\n" +
                shader.getInfoDebugLog();

            throw std::runtime_error("GLSL compilation failed:\n" + last_error_);
        }

        glslang::TProgram program;
        program.addShader(&shader);

        if (!program.link(EShMsgDefault)) {
            last_error_ = program.getInfoLog();
            throw std::runtime_error("GLSL linking failed: " + last_error_);
        }

        std::vector<uint32_t> spirv;
        spv::SpvBuildLogger logger;
        glslang::GlslangToSpv(*program.getIntermediate(glslang_stage), spirv, &logger);

        return spirv;
    } catch (const std::exception& e) {
        last_error_ = std::string("GLSL to SPIR-V compilation error: ") + e.what();
        throw;
    }
}

std::vector<uint32_t> ShaderCompiler::compile_glsl_file_to_spirv(
    const std::string& filepath,
    const ShaderCompileOptions& options
) {
    try {
        std::ifstream file(filepath);
        if (!file.is_open()) {
            last_error_ = "Cannot open shader file: " + filepath;
            throw std::runtime_error(last_error_);
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();

        ShaderCompileOptions file_options = options;
        if (file_options.include_dir.empty())
            file_options.include_dir = std::filesystem::path(filepath).parent_path().string();

        std::string stage = detect_shader_stage(filepath);
        return compile_glsl_to_spirv(source, stage, file_options);
    } catch (const std::exception& e) {
        last_error_ = std::string("Failed to compile shader file ") + filepath + ": " + e.what();
        throw;
    }
}

std::string ShaderCompiler::translate_spirv_to_msl(
    const std::vector<uint32_t>& spirv_code
) {
    try {
        spirv_cross::CompilerMSL compiler(spirv_code);

        spirv_cross::CompilerMSL::Options options;
        options.msl_version = spirv_cross::CompilerMSL::Options::make_msl_version(3, 0, 0);
        options.platform = spirv_cross::CompilerMSL::Options::macOS;
        compiler.set_msl_options(options);

        return compiler.compile();
    } catch (const std::exception& e) {
        last_error_ = std::string("SPIR-V to MSL translation error: ") + e.what();
        throw;
    }
}

std::string ShaderCompiler::compile_glsl_to_msl(
    const std::string& glsl_source,
    const std::string& stage,
    const ShaderCompileOptions& options
) {
    try {
        auto spirv = compile_glsl_to_spirv(glsl_source, stage, options);
        return translate_spirv_to_msl(spirv);
    } catch (const std::exception& e) {
        last_error_ = std::string("GLSL to MSL compilation error: ") + e.what();
        throw;
    }
}

std::string ShaderCompiler::compile_glsl_file_to_msl(
    const std::string& filepath,
    const ShaderCompileOptions& options
) {
    try {
        auto spirv = compile_glsl_file_to_spirv(filepath, options);
        return translate_spirv_to_msl(spirv);
    } catch (const std::exception& e) {
        last_error_ = std::string("Failed to compile shader file ") + filepath + " to MSL: " + e.what();
        throw;
    }
}

}
