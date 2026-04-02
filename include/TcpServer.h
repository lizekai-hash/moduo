#pragma once

#include "noncopyable.h"
#include "Callbacks.h"
#include "InetAddress.h"
#include "EventLoopThreadPool.h"
#include <string>
#include <memory>
#include <unordered_map>
#include <atomic>

class EventLoop;
class Acceptor;

// Main entry point for a TCP server.
// One TcpServer can own many TcpConnections across a thread pool.
class TcpServer : noncopyable {
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;

    enum Option { kNoReusePort, kReusePort };

    TcpServer(EventLoop* loop,
              const InetAddress& listenAddr,
              const std::string& name,
              Option option = kNoReusePort);
    ~TcpServer();

    const std::string& ipPort() const { return ipPort_; }
    const std::string& name()   const { return name_;   }
    EventLoop*         getLoop() const { return loop_;  }

    // Number of I/O threads (0 = single-threaded, share main loop)
    void setThreadNum(int n);
    void setThreadInitCallback(const ThreadInitCallback& cb) {
        threadInitCallback_ = cb;
    }
    std::shared_ptr<EventLoopThreadPool> threadPool() { return threadPool_; }

    // Starts listening. Can be called from any thread.
    void start();

    void setConnectionCallback(const ConnectionCallback& cb)       { connectionCallback_    = cb; }
    void setMessageCallback(const MessageCallback& cb)             { messageCallback_       = cb; }
    void setWriteCompleteCallback(const WriteCompleteCallback& cb) { writeCompleteCallback_ = cb; }

private:
    void newConnection(int sockfd, const InetAddress& peerAddr);
    void removeConnection(const TcpConnectionPtr& conn);
    void removeConnectionInLoop(const TcpConnectionPtr& conn);

    using ConnectionMap = std::unordered_map<std::string, TcpConnectionPtr>;

    EventLoop*                           loop_;  // main (accept) loop
    const std::string                    ipPort_;
    const std::string                    name_;
    std::unique_ptr<Acceptor>            acceptor_;
    std::shared_ptr<EventLoopThreadPool> threadPool_;

    ConnectionCallback    connectionCallback_;
    MessageCallback       messageCallback_;
    WriteCompleteCallback writeCompleteCallback_;
    ThreadInitCallback    threadInitCallback_;

    std::atomic<int> started_;
    int              nextConnId_;
    ConnectionMap    connections_;
};
