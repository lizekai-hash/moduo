#pragma once

#include "noncopyable.h"
#include <vector>
#include <memory>
#include <functional>
#include <string>

class EventLoop;
class EventLoopThread;

// A pool of threads, each running an EventLoop.
// Connections are dispatched round-robin to worker loops.
class EventLoopThreadPool : noncopyable {
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;

    EventLoopThreadPool(EventLoop* baseLoop, const std::string& name);
    ~EventLoopThreadPool() = default;

    void setThreadNum(int n) { numThreads_ = n; }
    void start(const ThreadInitCallback& cb = {});

    // Round-robin dispatch — call from the main loop.
    EventLoop* getNextLoop();

    // All loops (index 0 is base loop if numThreads_==0).
    std::vector<EventLoop*> getAllLoops();

    bool started() const { return started_; }
    const std::string& name() const { return name_; }

private:
    EventLoop*  baseLoop_;
    std::string name_;
    bool        started_;
    int         numThreads_;
    int         next_;  // round-robin index

    std::vector<std::unique_ptr<EventLoopThread>> threads_;
    std::vector<EventLoop*>                       loops_;
};
