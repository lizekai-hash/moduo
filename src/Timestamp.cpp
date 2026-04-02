#include "Timestamp.h"
#include <cstdio>
#include <ctime>

std::string Timestamp::toString() const {
    char buf[32];
    time_t sec = static_cast<time_t>(us_ / 1000000);
    int    us  = static_cast<int>(us_ % 1000000);
    struct tm tm_buf;
    localtime_r(&sec, &tm_buf);
    snprintf(buf, sizeof(buf), "%04d%02d%02d %02d:%02d:%02d.%06d",
             tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday,
             tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec, us);
    return buf;
}
