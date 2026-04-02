#pragma once

#include "noncopyable.h"

class InetAddress;

// RAII wrapper for a socket file descriptor.
class Socket : noncopyable {
public:
    explicit Socket(int sockfd) : sockfd_(sockfd) {}
    ~Socket();

    int fd() const { return sockfd_; }

    void bindAddress(const InetAddress& localaddr);
    void listen();
    int  accept(InetAddress* peeraddr);

    void shutdownWrite();
    void setTcpNoDelay(bool on);
    void setReuseAddr(bool on);
    void setReusePort(bool on);
    void setKeepAlive(bool on);

private:
    const int sockfd_;
};

namespace sockets {
    int createNonblockingOrDie();
    void setNonBlockAndCloseOnExec(int sockfd);
    int  getSocketError(int sockfd);
    bool isSelfConnect(int sockfd);
}
