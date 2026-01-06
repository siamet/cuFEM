#include "cuFEM/Logger.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>

namespace cuFEM {

// Initialize static members
LogLevel Logger::current_level_ = LogLevel::INFO;
bool Logger::show_timestamps_ = false;

void Logger::log(LogLevel level, const std::string& message) {
    if (level < current_level_) {
        return;
    }

    std::ostream& out = (level >= LogLevel::ERROR) ? std::cerr : std::cout;

    // Color codes for terminal output (optional, basic support)
    const char* color_reset = "\033[0m";
    const char* color = "";

    switch (level) {
        case LogLevel::DEBUG:
            color = "\033[36m";  // Cyan
            break;
        case LogLevel::INFO:
            color = "\033[32m";  // Green
            break;
        case LogLevel::WARN:
            color = "\033[33m";  // Yellow
            break;
        case LogLevel::ERROR:
            color = "\033[31m";  // Red
            break;
        default:
            break;
    }

    // Build log message
    out << color << "[" << levelToString(level) << "]" << color_reset;

    if (show_timestamps_) {
        out << " [" << getTimestamp() << "]";
    }

    out << " " << message << std::endl;
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::NONE:  return "NONE ";
        default: return "UNKNOWN";
    }
}

std::string Logger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::ostringstream oss;
    std::tm tm_buf;
    localtime_r(&time, &tm_buf);

    oss << std::put_time(&tm_buf, "%H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count();

    return oss.str();
}

} // namespace cuFEM
