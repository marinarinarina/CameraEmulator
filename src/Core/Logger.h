#pragma once

#include <string>
#include <cstdint>
#include <memory>
#include <mutex>
#include <fstream>

namespace emu {

/// @brief 간단한 로거 (콘솔 + 파일)
class Logger {
public:
    enum class Level {
        Debug,
        Info,
        Warning,
        Error
    };

    static Logger& instance();

    void set_log_file(const std::string& path);
    void log(Level level, const std::string& message);

    void debug(const std::string& msg) { log(Level::Debug, msg); }
    void info(const std::string& msg) { log(Level::Info, msg); }
    void warning(const std::string& msg) { log(Level::Warning, msg); }
    void error(const std::string& msg) { log(Level::Error, msg); }

private:
    Logger() = default;
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::mutex mutex_;
    std::unique_ptr<std::ofstream> file_;
};

} // namespace emu
