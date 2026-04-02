#pragma once

#include "noncopyable.h"
#include <functional>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <string>

class EventLoop;

// Wraps one std::thread that runs exactly one EventLoop.
class EventLoopThread : noncopyable {
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;

    explicit EventLoopThread(const ThreadInitCallback& cb = {},
                             const std::string& name = {});
    ~EventLoopThread();

    EventLoop* startLoop();  // starts the thread, returns its EventLoop*

private:
    void threadFunc();

    EventLoop*             loop_;
    bool                   exiting_;
    std::thread            thread_;
    std::mutex             mutex_;
    std::condition_variable cond_;
    ThreadInitCallback     callback_;
};
