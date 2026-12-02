#include "core/log/log.h"

#include <atomic>
#include <chrono>
#include <deque>
#include <fstream>
#include <iostream>
#include <mutex>

namespace Primitive {

namespace {
    constexpr size_t kMaxEntries = 10000;

    struct LogState {
        std::mutex mutex;
        std::deque<LogEntry> entries;
        std::ofstream file;
        uint64_t next_id = 1;
        std::atomic<uint64_t> version{0};
        LogLevel min_level = LogLevel::Trace;
    };

    LogState& state() {
        static LogState s;
        return s;
    }

    const char* level_name(LogLevel level) {
        switch (level) {
            case LogLevel::Trace: return "trace";
            case LogLevel::Info:  return "info";
            case LogLevel::Warn:  return "warn";
            case LogLevel::Error: return "error";
        }
        return "?";
    }
}

void Log::write(LogLevel level, const char* category, std::string message) {
    LogState& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);

    if (level < s.min_level)
        return;

    LogEntry entry;
    entry.id = s.next_id++;
    entry.level = level;
    entry.category = category ? category : "";
    entry.message = std::move(message);
    entry.wall_time = std::time(nullptr);

    char stamp[16];
    std::tm tm_local{};
    localtime_r(&entry.wall_time, &tm_local);
    std::strftime(stamp, sizeof(stamp), "%H:%M:%S", &tm_local);

    const std::string line = std::string(stamp) + " [" + entry.category + "] [" + level_name(level) + "] " + entry.message;

    (level >= LogLevel::Warn ? std::cerr : std::cout) << line << std::endl;
    if (s.file.is_open())
        s.file << line << std::endl;

    s.entries.push_back(std::move(entry));
    if (s.entries.size() > kMaxEntries)
        s.entries.pop_front();

    s.version.fetch_add(1, std::memory_order_release);
}

uint64_t Log::version() {
    return state().version.load(std::memory_order_acquire);
}

std::vector<LogEntry> Log::snapshot() {
    LogState& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    return std::vector<LogEntry>(s.entries.begin(), s.entries.end());
}

void Log::clear() {
    LogState& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    s.entries.clear();
    s.version.fetch_add(1, std::memory_order_release);
}

void Log::set_min_level(LogLevel level) {
    LogState& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    s.min_level = level;
}

bool Log::set_log_file(const std::string& path) {
    LogState& s = state();
    std::lock_guard<std::mutex> lock(s.mutex);
    s.file.open(path, std::ios::app);
    return s.file.is_open();
}

}
