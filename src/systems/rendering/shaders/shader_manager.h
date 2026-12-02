#pragma once

#include "systems/rendering/shaders/shader_compiler.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace MTL {
    class Device;
    class Library;
    class Function;
}

namespace Primitive {

class CompiledShader {
public:
    CompiledShader(MTL::Library* library, MTL::Function* function);
    ~CompiledShader();

    CompiledShader(const CompiledShader&) = delete;
    CompiledShader& operator=(const CompiledShader&) = delete;

    MTL::Function* function() const { return m_function; }

private:
    MTL::Library* m_library;
    MTL::Function* m_function;
};

class ShaderManager {
public:
    explicit ShaderManager(MTL::Device* device);
    std::shared_ptr<CompiledShader> get(const std::string& path, const ShaderDefines& defines = {});

    size_t precompile_directory(const std::string& directory);

    std::vector<std::string> reload_changed();

    uint64_t generation() const { return m_generation; }

    const std::string& last_error() const { return m_last_error; }

private:
    struct Entry {
        std::string path;
        ShaderDefines defines;
        std::shared_ptr<CompiledShader> shader;
        std::vector<std::pair<std::string, std::filesystem::file_time_type>> files;
    };

    static std::string make_key(const std::string& path, ShaderDefines defines);
    bool compile(Entry& entry);

    MTL::Device* m_device;
    ShaderCompiler m_compiler;
    std::unordered_map<std::string, Entry> m_cache;
    std::string m_last_error;
    uint64_t m_generation = 0;
};

}
