#include "TcpConnection.h"
#include "Channel.h"
#include "Socket.h"
#include "EventLoop.h"
#include "Logger.h"
#include <cerrno>
#include <unistd.h>
#include <cassert>

TcpConnection::TcpConnection(EventLoop* loop,
                             const std::string& name,
                             int sockfd,
                             const InetAddress& localAddr,
                             const InetAddress& peerAddr)
    : loop_(loop)
    , name_(name)
    , state_(kConnecting)
    , socket_(new Socket(sockfd))
    , channel_(new Channel(loop, sockfd))
    , localAddr_(localAddr)
    , peerAddr_(peerAddr)
    , highWaterMark_(64 * 1024 * 1024)  // 64 MB
{
    channel_->setReadCallback([this](Timestamp t)  { handleRead(t); });
    channel_->setWriteCallback([this]()            { handleWrite(); });
    channel_->setCloseCallback([this]()            { handleClose(); });
    channel_->setErrorCallback([this]()            { handleError(); });
    socket_->setKeepAlive(true);
}

TcpConnection::~TcpConnection() {}

void TcpConnection::send(const std::string& data) {
    send(data.data(), data.size());
}

void TcpConnection::send(const char* data, size_t len) {
    if (state_ != kConnected) return;
    if (loop_->isInLoopThread()) {
        sendInLoop(data, len);
    } else {
        std::string buf(data, len);
        loop_->runInLoop([this, buf = std::move(buf)]() {
            sendInLoop(buf.data(), buf.size());
        });
    }
}

void TcpConnection::send(Buffer* buf) {
    if (state_ != kConnected) return;
    if (loop_->isInLoopThread()) {
        sendInLoop(buf->peek(), buf->readableBytes());
        buf->retrieveAll();
    } else {
        std::string data = buf->retrieveAllAsString();
        loop_->runInLoop([this, data = std::move(data)]() {
            sendInLoop(data.data(), data.size());
        });
    }
}

void TcpConnection::sendInLoop(const char* data, size_t len) {
    loop_->assertInLoopThread();
    if (state_ == kDisconnected) return;

    ssize_t nwrote    = 0;
    size_t  remaining = len;
    bool    faultError = false;

    // Write directly if output buffer is empty
    if (!channel_->isWriting() && outputBuf_.readableBytes() == 0) {
        nwrote = ::write(channel_->fd(), data, len);
        if (nwrote >= 0) {
            remaining = len - static_cast<size_t>(nwrote);
            if (remaining == 0 && writeCompleteCallback_) {
                loop_->queueInLoop([this] {
                    writeCompleteCallback_(shared_from_this());
                });
            }
        } else {
            nwrote = 0;
            if (errno != EWOULDBLOCK) {
                if (errno == EPIPE || errno == ECONNRESET) {
                    faultError = true;
                }
            }
        }
    }

    if (!faultError && remaining > 0) {
        size_t oldLen = outputBuf_.readableBytes();
        if (oldLen + remaining >= highWaterMark_ &&
            oldLen < highWaterMark_ &&
            highWaterMarkCallback_) {
            loop_->queueInLoop([this, sz = oldLen + remaining] {
                highWaterMarkCallback_(shared_from_this(), sz);
            });
        }
        outputBuf_.append(data + nwrote, remaining);
        if (!channel_->isWriting()) {
            channel_->enableWriting();
        }
    }
}

void TcpConnection::shutdown() {
    if (state_ == kConnected) {
        setState(kDisconnecting);
        loop_->runInLoop([this] { shutdownInLoop(); });
    }
}

void TcpConnection::shutdownInLoop() {
    loop_->assertInLoopThread();
    if (!channel_->isWriting()) {
        socket_->shutdownWrite();
    }
}

void TcpConnection::connectEstablished() {
    loop_->assertInLoopThread();
    assert(state_ == kConnecting);
    setState(kConnected);
    channel_->tie(shared_from_this());
    channel_->enableReading();
    if (connectionCallback_) connectionCallback_(shared_from_this());
}

void TcpConnection::connectDestroyed() {
    loop_->assertInLoopThread();
    if (state_ == kConnected) {
        setState(kDisconnected);
        channel_->disableAll();
        if (connectionCallback_) connectionCallback_(shared_from_this());
    }
    channel_->remove();
}

void TcpConnection::handleRead(Timestamp receiveTime) {
    loop_->assertInLoopThread();
    int savedErrno = 0;
    ssize_t n = inputBuf_.readFd(channel_->fd(), &savedErrno);
    if (n > 0) {
        if (messageCallback_) messageCallback_(shared_from_this(), &inputBuf_, receiveTime);
    } else if (n == 0) {
        handleClose();
    } else {
        errno = savedErrno;
        handleError();
    }
}

void TcpConnection::handleWrite() {
    loop_->assertInLoopThread();
    if (channel_->isWriting()) {
        ssize_t n = ::write(channel_->fd(),
                            outputBuf_.peek(),
                            outputBuf_.readableBytes());
        if (n > 0) {
            outputBuf_.retrieve(static_cast<size_t>(n));
            if (outputBuf_.readableBytes() == 0) {
                channel_->disableWriting();
                if (writeCompleteCallback_) {
                    loop_->queueInLoop([this] {
                        writeCompleteCallback_(shared_from_this());
                    });
                }
                if (state_ == kDisconnecting) {
                    shutdownInLoop();
                }
            }
        } else {
            LOG_ERROR("TcpConnection::handleWrite error");
        }
    }
}

void TcpConnection::handleClose() {
    loop_->assertInLoopThread();
    setState(kDisconnected);
    channel_->disableAll();

    TcpConnectionPtr guardThis(shared_from_this());
    if (connectionCallback_) connectionCallback_(guardThis);
    if (closeCallback_)      closeCallback_(guardThis);
}

void TcpConnection::handleError() {
    int err = sockets::getSocketError(channel_->fd());
    LOG_ERROR("TcpConnection::handleError [" + name_ + "] SO_ERROR = " + std::to_string(err));
}
