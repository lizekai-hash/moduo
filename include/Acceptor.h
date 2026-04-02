#pragma once

#include "noncopyable.h"
#include "Socket.h"
#include "Channel.h"
#include "InetAddress.h"
#include <functional>

class EventLoop;

// Accepts new TCP connections and hands them to TcpServer.
class Acceptor : noncopyable {
public:
    using NewConnectionCallback = std::function<void(int sockfd, const InetAddress&)>;

    Acceptor(EventLoop* loop, const InetAddress& listenAddr, bool reuseport);
    ~Acceptor();

    void setNewConnectionCallback(NewConnectionCallback cb) {
        newConnectionCallback_ = std::move(cb);
    }

    void listen();
    bool listening() const { return listening_; }

private:
    void handleRead();

    EventLoop*             loop_;
    Socket                 acceptSocket_;
    Channel                acceptChannel_;
    NewConnectionCallback  newConnectionCallback_;
    bool                   listening_;
    int                    idleFd_;  // placeholder for "too many open files"
};
