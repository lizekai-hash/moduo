#pragma once

// All classes that should not be copied inherit from this.
class noncopyable {
public:
    noncopyable(const noncopyable&) = delete;
    noncopyable& operator=(const noncopyable&) = delete;
protected:
    noncopyable()  = default;
    ~noncopyable() = default;
};
