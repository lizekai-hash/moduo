#include "EpollPoller.h"
#include "Channel.h"
#include "Logger.h"
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <cassert>

EpollPoller::EpollPoller(EventLoop* loop)
    : Poller(loop)
    , epollfd_(::epoll_create1(EPOLL_CLOEXEC))
    , events_(kInitEventListSize)
{
    if (epollfd_ < 0) {
        LOG_FATAL("EpollPoller: epoll_create1 failed");
    }
}

EpollPoller::~EpollPoller() {
    ::close(epollfd_);
}

Timestamp EpollPoller::poll(int timeoutMs, ChannelList* activeChannels) {
    int numEvents = ::epoll_wait(epollfd_,
                                 events_.data(),
                                 static_cast<int>(events_.size()),
                                 timeoutMs);
    int savedErrno = errno;
    Timestamp now = Timestamp::now();

    if (numEvents > 0) {
        fillActiveChannels(numEvents, activeChannels);
        // Double event list size if all slots used
        if (static_cast<size_t>(numEvents) == events_.size()) {
            events_.resize(events_.size() * 2);
        }
    } else if (numEvents == 0) {
        // timeout — nothing to do
    } else {
        if (savedErrno != EINTR) {
            errno = savedErrno;
            LOG_ERROR("EpollPoller::poll() error");
        }
    }
    return now;
}

void EpollPoller::fillActiveChannels(int numEvents,
                                      ChannelList* activeChannels) const {
    for (int i = 0; i < numEvents; ++i) {
        Channel* ch = static_cast<Channel*>(events_[i].data.ptr);
        ch->setRevents(static_cast<int>(events_[i].events));
        activeChannels->push_back(ch);
    }
}

void EpollPoller::updateChannel(Channel* channel) {
    const int index = channel->index();

    if (index == kNew || index == kDeleted) {
        if (index == kNew) {
            channels_[channel->fd()] = channel;
        }
        channel->setIndex(kAdded);
        update(EPOLL_CTL_ADD, channel);
    } else {
        // already kAdded
        if (channel->isNoneEvent()) {
            update(EPOLL_CTL_DEL, channel);
            channel->setIndex(kDeleted);
        } else {
            update(EPOLL_CTL_MOD, channel);
        }
    }
}

void EpollPoller::removeChannel(Channel* channel) {
    channels_.erase(channel->fd());
    if (channel->index() == kAdded) {
        update(EPOLL_CTL_DEL, channel);
    }
    channel->setIndex(kNew);
}

void EpollPoller::update(int operation, Channel* channel) {
    epoll_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.events   = static_cast<uint32_t>(channel->events());
    ev.data.ptr = channel;

    if (::epoll_ctl(epollfd_, operation, channel->fd(), &ev) < 0) {
        if (operation == EPOLL_CTL_DEL) {
            LOG_ERROR("epoll_ctl DEL failed for fd=" + std::to_string(channel->fd()));
        } else {
            LOG_FATAL("epoll_ctl ADD/MOD failed for fd=" + std::to_string(channel->fd()));
        }
    }
}
