#pragma once

#include <cstdint>
#include <string>
#include <chrono>

class Timestamp {
public:
    Timestamp() : us_(0) {}
    explicit Timestamp(int64_t us) : us_(us) {}

    static Timestamp now() {
        using namespace std::chrono;
        auto tp = high_resolution_clock::now();
        int64_t us = duration_cast<microseconds>(tp.time_since_epoch()).count();
        return Timestamp(us);
    }

    bool valid() const { return us_ > 0; }
    int64_t microSecondsSinceEpoch() const { return us_; }
    std::string toString() const;

    bool operator<(const Timestamp& rhs)  const { return us_ < rhs.us_; }
    bool operator==(const Timestamp& rhs) const { return us_ == rhs.us_; }

    static Timestamp invalid() { return Timestamp(); }

private:
    int64_t us_;
};

inline double timeDifference(Timestamp high, Timestamp low) {
    int64_t diff = high.microSecondsSinceEpoch() - low.microSecondsSinceEpoch();
    return static_cast<double>(diff) / 1e6;
}

inline Timestamp addTime(Timestamp ts, double seconds) {
    int64_t delta = static_cast<int64_t>(seconds * 1e6);
    return Timestamp(ts.microSecondsSinceEpoch() + delta);
}
