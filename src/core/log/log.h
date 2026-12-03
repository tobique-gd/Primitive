#pragma once

#include <cstdint>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace Primitive {

enum class LogLevel : uint8_t { Trace, Info, Warn, Error };

struct LogEntry {
    uint64_t id = 0;
    LogLevel level = LogLevel::Info;
    std::string category;
    std::string message;
    std::time_t wall_time = 0;
};

class Log {
public:
    static void write(LogLevel level, const char* category, std::string message);

    template <typename... Args>
    static void log(LogLevel level, const char* category, Args&&... args) {
        std::ostringstream stream;
        (stream << ... << std::forward<Args>(args));
        write(level, category, stream.str());
    }

    static uint64_t version();
    static std::vector<LogEntry> snapshot();
    static void clear();

    static void set_min_level(LogLevel level);
    static bool set_log_file(const std::string& path);
};

} // namespace Primitive

#define LOG_TRACE(category, ...) ::Primitive::Log::log(::Primitive::LogLevel::Trace, category, __VA_ARGS__)
#define LOG_INFO(category, ...)  ::Primitive::Log::log(::Primitive::LogLevel::Info,  category, __VA_ARGS__)
#define LOG_WARN(category, ...)  ::Primitive::Log::log(::Primitive::LogLevel::Warn,  category, __VA_ARGS__)
#define LOG_ERROR(category, ...) ::Primitive::Log::log(::Primitive::LogLevel::Error, category, __VA_ARGS__)
