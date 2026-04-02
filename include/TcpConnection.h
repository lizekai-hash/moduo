#pragma once

#include "noncopyable.h"
#include "Callbacks.h"
#include "Buffer.h"
#include "InetAddress.h"
#include <memory>
#include <string>
#include <atomic>

class EventLoop;
class Channel;
class Socket;

// Represents one established TCP connection.
// Lifetime is managed by shared_ptr. The user must keep the TcpConnectionPtr alive.
class TcpConnection : noncopyable,
                      public std::enable_shared_from_this<TcpConnection> {
public:
    TcpConnection(EventLoop* loop,
                  const std::string& name,
                  int sockfd,
                  const InetAddress& localAddr,
                  const InetAddress& peerAddr);
    ~TcpConnection();

    EventLoop*         getLoop()      const { return loop_; }
    const std::string& name()         const { return name_; }
    const InetAddress& localAddress() const { return localAddr_; }
    const InetAddress& peerAddress()  const { return peerAddr_; }
    bool               connected()    const { return state_ == kConnected; }
    bool               disconnected() const { return state_ == kDisconnected; }

    // Thread-safe send
    void send(const std::string& data);
    void send(const char* data, size_t len);
    void send(Buffer* buf);

    void shutdown();

    void setConnectionCallback(const ConnectionCallback& cb)       { connectionCallback_    = cb; }
    void setMessageCallback(const MessageCallback& cb)             { messageCallback_       = cb; }
    void setWriteCompleteCallback(const WriteCompleteCallback& cb) { writeCompleteCallback_ = cb; }
    void setHighWaterMarkCallback(const HighWaterMarkCallback& cb,
                                  size_t highWaterMark)            {
        highWaterMarkCallback_ = cb; highWaterMark_ = highWaterMark;
    }
    void setCloseCallback(const CloseCallback& cb) { closeCallback_ = cb; }

    Buffer* inputBuffer()  { return &inputBuf_;  }
    Buffer* outputBuffer() { return &outputBuf_; }

    // Called by TcpServer when the connection is established.
    void connectEstablished();
    // Called by TcpServer before destroying the connection.
    void connectDestroyed();

private:
    enum StateE { kDisconnected, kConnecting, kConnected, kDisconnecting };

    void setState(StateE s) { state_ = s; }

    void handleRead(Timestamp receiveTime);
    void handleWrite();
    void handleClose();
    void handleError();

    void sendInLoop(const char* data, size_t len);
    void shutdownInLoop();

    EventLoop*              loop_;
    const std::string       name_;
    std::atomic<StateE>     state_;

    std::unique_ptr<Socket>  socket_;
    std::unique_ptr<Channel> channel_;

    const InetAddress localAddr_;
    const InetAddress peerAddr_;

    ConnectionCallback    connectionCallback_;
    MessageCallback       messageCallback_;
    WriteCompleteCallback writeCompleteCallback_;
    HighWaterMarkCallback highWaterMarkCallback_;
    CloseCallback         closeCallback_;
    size_t                highWaterMark_;

    Buffer inputBuf_;
    Buffer outputBuf_;
};
