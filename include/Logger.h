#pragma once

#include <string>

// Log levels
enum class LogLevel { TRACE, DEBUG, INFO, WARN, ERROR, FATAL };

class Logger {
public:
    static Logger& instance();
    void setLevel(LogLevel level) { level_ = level; }
    void log(LogLevel level, const std::string& msg);
private:
    Logger() : level_(LogLevel::INFO) {}
    LogLevel level_;
};

// Convenience macros
#define LOG_TRACE(msg) Logger::instance().log(LogLevel::TRACE, msg)
#define LOG_DEBUG(msg) Logger::instance().log(LogLevel::DEBUG, msg)
#define LOG_INFO(msg)  Logger::instance().log(LogLevel::INFO,  msg)
#define LOG_WARN(msg)  Logger::instance().log(LogLevel::WARN,  msg)
#define LOG_ERROR(msg) Logger::instance().log(LogLevel::ERROR, msg)
#define LOG_FATAL(msg) Logger::instance().log(LogLevel::FATAL, msg)
