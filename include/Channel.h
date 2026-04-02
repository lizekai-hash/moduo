#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include <functional>
#include <memory>

class EventLoop;

// A selectable I/O channel.
// Each Channel is a coupling of one fd and its interested events plus
// the callbacks to invoke when the events happen.
// Channel is not responsible for closing the fd.
class Channel : noncopyable {
public:
    using EventCallback = std::function<void()>;
    using ReadEventCallback = std::function<void(Timestamp)>;

    Channel(EventLoop* loop, int fd);
    ~Channel();

    void handleEvent(Timestamp receiveTime);

    void setReadCallback(ReadEventCallback cb)  { readCallback_  = std::move(cb); }
    void setWriteCallback(EventCallback cb)     { writeCallback_ = std::move(cb); }
    void setCloseCallback(EventCallback cb)     { closeCallback_ = std::move(cb); }
    void setErrorCallback(EventCallback cb)     { errorCallback_ = std::move(cb); }

    // Tie the channel to owner object to prevent dangling.
    void tie(const std::shared_ptr<void>& obj);

    int fd()       const { return fd_; }
    int events()   const { return events_; }
    void setRevents(int revt) { revents_ = revt; }
    bool isNoneEvent() const  { return events_ == kNoneEvent; }
    bool isWriting()   const  { return events_ & kWriteEvent; }
    bool isReading()   const  { return events_ & kReadEvent; }

    void enableReading()  { events_ |=  kReadEvent;  update(); }
    void disableReading() { events_ &= ~kReadEvent;  update(); }
    void enableWriting()  { events_ |=  kWriteEvent; update(); }
    void disableWriting() { events_ &= ~kWriteEvent; update(); }
    void disableAll()     { events_  =  kNoneEvent;  update(); }

    // for Poller
    int  index() const      { return index_; }
    void setIndex(int idx)  { index_ = idx;  }

    EventLoop* ownerLoop() { return loop_; }
    void remove();

    static const int kNoneEvent;
    static const int kReadEvent;
    static const int kWriteEvent;

private:
    void update();
    void handleEventWithGuard(Timestamp receiveTime);

    EventLoop* loop_;
    const int  fd_;
    int        events_;   // interested events (EPOLLIN | EPOLLOUT …)
    int        revents_;  // events returned by epoll_wait
    int        index_;    // used by Poller to track epoll state

    std::weak_ptr<void> tie_;
    bool tied_;

    ReadEventCallback readCallback_;
    EventCallback     writeCallback_;
    EventCallback     closeCallback_;
    EventCallback     errorCallback_;
};
