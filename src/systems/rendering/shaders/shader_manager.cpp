#include "systems/rendering/shaders/shader_manager.h"
#include "core/log/log.h"

#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>

#include <algorithm>

namespace fs = std::filesystem;

namespace Primitive {

namespace {
    constexpr const char* kEntryPoint = "main0";

    bool is_entry_shader(const fs::path& path) {
        if (path.extension() != ".glsl")
            return false;

        const std::string stage = path.stem().extension().string();   // ".mesh"
        static const char* stages[] = {".vert", ".frag", ".comp", ".geom", ".tesc", ".tese", ".mesh", ".task"};
        for (const char* s : stages)
            if (stage == s)
                return true;
        return false;
    }

    fs::file_time_type file_time(const std::string& path) {
        std::error_code ec;
        auto t = fs::last_write_time(path, ec);
        return ec ? fs::file_time_type::min() : t;
    }
}

CompiledShader::CompiledShader(MTL::Library* library, MTL::Function* function)
    : m_library(library), m_function(function) {}

CompiledShader::~CompiledShader() {
    if (m_function) m_function->release();
    if (m_library) m_library->release();
}

ShaderManager::ShaderManager(MTL::Device* device) : m_device(device) {}

std::string ShaderManager::make_key(const std::string& path, ShaderDefines defines) {
    std::sort(defines.begin(), defines.end());       // same defines in any order = same key

    std::string key = fs::path(path).lexically_normal().string();
    for (const auto& [name, value] : defines)
        key += "|" + name + "=" + value;
    return key;
}

std::shared_ptr<CompiledShader> ShaderManager::get(const std::string& path, const ShaderDefines& defines) {
    const std::string key = make_key(path, defines);

    if (auto it = m_cache.find(key); it != m_cache.end())
        return it->second.shader;

    Entry entry;
    entry.path = path;
    entry.defines = defines;
    compile(entry);

    std::shared_ptr<CompiledShader> shader = entry.shader;
    m_cache.emplace(key, std::move(entry));
    return shader;
}

bool ShaderManager::compile(Entry& entry) {
    std::vector<std::string> dependencies;

    ShaderCompileOptions options;
    options.defines = entry.defines;
    options.dependencies = &dependencies;

    auto record_files = [&]() {
        entry.files.clear();
        entry.files.emplace_back(entry.path, file_time(entry.path));
        for (const auto& dep : dependencies)
            entry.files.emplace_back(dep, file_time(dep));
    };

    std::string msl;
    try {
        msl = m_compiler.compile_glsl_file_to_msl(entry.path, options);
    } catch (const std::exception& e) {
        record_files();
        m_last_error = e.what();
        LOG_ERROR("Shader", m_last_error);
        return false;
    }

    NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();

    NS::Error* error = nullptr;
    MTL::Library* library = m_device->newLibrary(
        NS::String::string(msl.c_str(), NS::UTF8StringEncoding),
        nullptr,
        &error
    );

    if (!library) {
        record_files();
        m_last_error = "Metal failed to compile " + entry.path;
        if (error)
            m_last_error += std::string(":\n") + error->localizedDescription()->utf8String();
        LOG_ERROR("Shader", m_last_error);
        pool->release();
        return false;
    }

    MTL::Function* function = library->newFunction(NS::String::string(kEntryPoint, NS::ASCIIStringEncoding));
    if (!function) {
        library->release();
        record_files();
        m_last_error = "Entry point '" + std::string(kEntryPoint) + "' not found in " + entry.path;
        LOG_ERROR("Shader", m_last_error);
        pool->release();
        return false;
    }

    pool->release();

    record_files();
    entry.shader = std::make_shared<CompiledShader>(library, function);
    return true;
}

size_t ShaderManager::precompile_directory(const std::string& directory) {
    size_t total = 0;
    size_t failed = 0;

    std::error_code ec;
    for (const auto& item : fs::recursive_directory_iterator(directory, ec)) {
        if (!item.is_regular_file() || !is_entry_shader(item.path()))
            continue;

        ++total;
        if (!get(item.path().string()))
            ++failed;
    }

    LOG_INFO("Shader", "precompiled ", total - failed, "/", total, " shaders from ", directory);
    return failed;
}

std::vector<std::string> ShaderManager::reload_changed() {
    std::vector<std::string> reloaded;

    for (auto& [key, entry] : m_cache) {
        bool changed = false;
        for (const auto& [file, recorded] : entry.files)
            if (file_time(file) != recorded)
                changed = true;

        if (!changed)
            continue;

        Entry fresh;
        fresh.path = entry.path;
        fresh.defines = entry.defines;

        if (compile(fresh)) {
            entry = std::move(fresh);
            reloaded.push_back(entry.path);
            ++m_generation;
            LOG_INFO("Shader", "reloaded ", entry.path);
        } else {
            entry.files = std::move(fresh.files);
        }
    }

    return reloaded;
}

}
