#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include "Callbacks.h"
#include <functional>
#include <vector>
#include <atomic>
#include <memory>
#include <mutex>

class Channel;
class Poller;

// The reactor core. One EventLoop per thread.
// "One loop per thread" — all I/O callbacks run in the loop thread.
class EventLoop : noncopyable {
public:
    using Functor = std::function<void()>;

    EventLoop();
    ~EventLoop();

    // Start the event loop. Must be called from the thread that owns this loop.
    void loop();

    // Exit the loop (thread-safe).
    void quit();

    Timestamp pollReturnTime() const { return pollReturnTime_; }

    // Run callback in the loop thread.
    // If called from the loop thread, runs immediately.
    // Otherwise, queues it (thread-safe).
    void runInLoop(Functor cb);

    // Always queues, never runs immediately (thread-safe).
    void queueInLoop(Functor cb);

    // Wakes the loop (writes to wakeup fd).
    void wakeup();

    // Called by Channel/Poller — internal use.
    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);
    bool hasChannel(Channel* channel);

    // Assertions — call from loop thread.
    void assertInLoopThread() const;
    bool isInLoopThread() const;

private:
    void handleRead();          // wakeup fd readable
    void doPendingFunctors();

    using ChannelList = std::vector<Channel*>;

    std::atomic<bool>    looping_;
    std::atomic<bool>    quit_;
    std::atomic<bool>    callingPendingFunctors_;

    const pid_t          threadId_;
    Timestamp            pollReturnTime_;

    std::unique_ptr<Poller> poller_;

    int                  wakeupFd_;
    std::unique_ptr<Channel> wakeupChannel_;

    ChannelList              activeChannels_;

    std::mutex               mutex_;
    std::vector<Functor>     pendingFunctors_;
};
