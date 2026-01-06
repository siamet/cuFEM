#pragma once

#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>

namespace cuFEM {

/**
 * @brief Log severity levels
 */
enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3,
    NONE = 4  // Disable all logging
};

/**
 * @brief Simple logging utility for structured output
 *
 * Provides formatted logging with different severity levels.
 * Thread-safe for basic usage (outputs are atomic per call).
 *
 * Usage:
 * @code
 * Logger::setLevel(LogLevel::INFO);
 * Logger::info("Starting computation...");
 * Logger::warn("Large mesh detected: {} nodes", mesh.numNodes());
 * Logger::error("Solver failed to converge");
 * @endcode
 */
class Logger {
public:
    /**
     * @brief Set the global log level
     *
     * Only messages at or above this level will be printed.
     * Default is INFO.
     *
     * @param level Minimum severity level to display
     */
    static void setLevel(LogLevel level) {
        current_level_ = level;
    }

    /**
     * @brief Get the current log level
     */
    static LogLevel getLevel() {
        return current_level_;
    }

    /**
     * @brief Enable/disable timestamps in log messages
     */
    static void setTimestamps(bool enable) {
        show_timestamps_ = enable;
    }

    /**
     * @brief Log a debug message (detailed diagnostic information)
     */
    static void debug(const std::string& message) {
        log(LogLevel::DEBUG, message);
    }

    /**
     * @brief Log an info message (general information)
     */
    static void info(const std::string& message) {
        log(LogLevel::INFO, message);
    }

    /**
     * @brief Log a warning message (potentially problematic situations)
     */
    static void warn(const std::string& message) {
        log(LogLevel::WARN, message);
    }

    /**
     * @brief Log an error message (error conditions)
     */
    static void error(const std::string& message) {
        log(LogLevel::ERROR, message);
    }

    /**
     * @brief Log a message at specified level
     */
    static void log(LogLevel level, const std::string& message);

    /**
     * @brief Format and log a message (printf-style, simplified)
     *
     * @param level Log level
     * @param format Format string (uses {} as placeholder)
     * @param args Arguments to substitute
     */
    template<typename... Args>
    static void logf(LogLevel level, const std::string& format, Args... args) {
        if (level < current_level_) {
            return;
        }
        std::string formatted = formatString(format, args...);
        log(level, formatted);
    }

    /**
     * @brief Convenience methods for formatted logging
     */
    template<typename... Args>
    static void debugf(const std::string& format, Args... args) {
        logf(LogLevel::DEBUG, format, args...);
    }

    template<typename... Args>
    static void infof(const std::string& format, Args... args) {
        logf(LogLevel::INFO, format, args...);
    }

    template<typename... Args>
    static void warnf(const std::string& format, Args... args) {
        logf(LogLevel::WARN, format, args...);
    }

    template<typename... Args>
    static void errorf(const std::string& format, Args... args) {
        logf(LogLevel::ERROR, format, args...);
    }

private:
    static LogLevel current_level_;
    static bool show_timestamps_;

    static std::string levelToString(LogLevel level);
    static std::string getTimestamp();

    // Simple format string implementation (replaces {} with args)
    template<typename T>
    static std::string formatString(const std::string& format, T value) {
        std::ostringstream oss;
        size_t pos = format.find("{}");
        if (pos != std::string::npos) {
            oss << format.substr(0, pos) << value << format.substr(pos + 2);
        } else {
            oss << format;
        }
        return oss.str();
    }

    template<typename T, typename... Args>
    static std::string formatString(const std::string& format, T value, Args... args) {
        size_t pos = format.find("{}");
        if (pos != std::string::npos) {
            std::string first_part = format.substr(0, pos);
            std::ostringstream oss;
            oss << value;
            std::string rest = format.substr(pos + 2);
            return first_part + oss.str() + formatString(rest, args...);
        }
        return format;
    }
};

} // namespace cuFEM
