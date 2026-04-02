#pragma once

#include "Poller.h"
#include <vector>
#include <sys/epoll.h>

// epoll(7)-based I/O multiplexer.
class EpollPoller : public Poller {
public:
    explicit EpollPoller(EventLoop* loop);
    ~EpollPoller() override;

    Timestamp poll(int timeoutMs, ChannelList* activeChannels) override;
    void updateChannel(Channel* channel) override;
    void removeChannel(Channel* channel) override;

private:
    static const int kInitEventListSize = 16;

    // Channel index_ values (used to track epoll add/mod state)
    static const int kNew     = -1;  // not yet in epoll
    static const int kAdded   =  1;  // currently in epoll
    static const int kDeleted =  2;  // removed from epoll

    void fillActiveChannels(int numEvents, ChannelList* activeChannels) const;
    void update(int operation, Channel* channel);

    using EventList = std::vector<epoll_event>;
    int       epollfd_;
    EventList events_;
};
