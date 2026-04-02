#include "Logger.h"
#include <cstdio>
#include <ctime>
#include <unistd.h>
#include <sys/syscall.h>

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

static const char* levelStr(LogLevel l) {
    switch (l) {
        case LogLevel::TRACE: return "TRACE";
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::FATAL: return "FATAL";
    }
    return "?????";
}

void Logger::log(LogLevel level, const std::string& msg) {
    if (level < level_) return;

    time_t now = time(nullptr);
    struct tm tm_buf;
    localtime_r(&now, &tm_buf);
    char timebuf[32];
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", &tm_buf);

    pid_t tid = static_cast<pid_t>(syscall(SYS_gettid));
    fprintf(level >= LogLevel::ERROR ? stderr : stdout,
            "[%s][%s][%d] %s\n", timebuf, levelStr(level), tid, msg.c_str());

    if (level == LogLevel::FATAL) {
        fflush(stderr);
        abort();
    }
}
