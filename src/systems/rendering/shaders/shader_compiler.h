#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace Primitive {

using ShaderDefines = std::vector<std::pair<std::string, std::string>>;

struct ShaderCompileOptions {
    ShaderDefines defines;
    std::string include_dir;
    std::vector<std::string>* dependencies = nullptr;
};

class ShaderCompiler {
public:
    ShaderCompiler();
    ~ShaderCompiler();

    std::vector<uint32_t> compile_glsl_to_spirv(
        const std::string& glsl_source,
        const std::string& stage,
        const ShaderCompileOptions& options = {}
    );

    std::vector<uint32_t> compile_glsl_file_to_spirv(
        const std::string& filepath,
        const ShaderCompileOptions& options = {}
    );

    std::string translate_spirv_to_msl(
        const std::vector<uint32_t>& spirv_code
    );

    std::string compile_glsl_to_msl(
        const std::string& glsl_source,
        const std::string& stage,
        const ShaderCompileOptions& options = {}
    );

    std::string compile_glsl_file_to_msl(
        const std::string& filepath,
        const ShaderCompileOptions& options = {}
    );

    std::string get_last_error() const { return last_error_; }

private:
    std::string last_error_;

    std::string detect_shader_stage(const std::string& filepath) const;
};

}
