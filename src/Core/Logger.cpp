#include "Logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace emu {

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

Logger::~Logger() {
    if (file_ && file_->is_open()) {
        file_->close();
    }
}

void Logger::set_log_file(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_ = std::make_unique<std::ofstream>(path, std::ios::app);
}

void Logger::log(Level level, const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);

    // 타임스탬프
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::tm tm_now;
    localtime_s(&tm_now, &time_t_now);

    std::ostringstream oss;
    oss << std::put_time(&tm_now, "%Y-%m-%d %H:%M:%S") << " ";

    // 레벨
    switch (level) {
        case Level::Debug:   oss << "[DEBUG] "; break;
        case Level::Info:    oss << "[INFO]  "; break;
        case Level::Warning: oss << "[WARN]  "; break;
        case Level::Error:   oss << "[ERROR] "; break;
    }

    oss << message;
    std::string full_msg = oss.str();

    // 콘솔 출력
    std::cout << full_msg << std::endl;

    // 파일 출력
    if (file_ && file_->is_open()) {
        (*file_) << full_msg << std::endl;
    }
}

} // namespace emu
