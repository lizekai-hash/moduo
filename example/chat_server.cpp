// Chat Server — broadcasts every message to all connected clients.
// Uses a length-prefix framing: 4-byte big-endian length + payload.
//
// Usage:  ./chat_server [port] [num_threads]

#include "TcpServer.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "TcpConnection.h"
#include "Buffer.h"
#include "Logger.h"
#include <set>
#include <mutex>
#include <cstdlib>
#include <cstdint>
#include <arpa/inet.h>

// ── codec helpers ──────────────────────────────────────────────
static constexpr size_t kHeaderLen = 4;

// Encode message with 4-byte big-endian length prefix.
static std::string encode(const std::string& msg) {
    uint32_t len = htonl(static_cast<uint32_t>(msg.size()));
    std::string frame(reinterpret_cast<char*>(&len), kHeaderLen);
    frame += msg;
    return frame;
}

// ── ChatServer ─────────────────────────────────────────────────
class ChatServer {
public:
    ChatServer(EventLoop* loop, const InetAddress& addr, int numThreads)
        : server_(loop, addr, "ChatServer", TcpServer::kReusePort)
    {
        server_.setConnectionCallback([this](const TcpConnectionPtr& conn) {
            onConnection(conn);
        });
        server_.setMessageCallback([this](const TcpConnectionPtr& conn,
                                          Buffer* buf,
                                          Timestamp ts) {
            onMessage(conn, buf, ts);
        });
        server_.setThreadNum(numThreads);
    }

    void start() { server_.start(); }

private:
    void onConnection(const TcpConnectionPtr& conn) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (conn->connected()) {
            connections_.insert(conn);
            LOG_INFO("Client connected: " + conn->peerAddress().toIpPort());
        } else {
            connections_.erase(conn);
            LOG_INFO("Client disconnected: " + conn->peerAddress().toIpPort());
        }
    }

    // Simple framing: accumulate until we have a full length-prefixed message.
    void onMessage(const TcpConnectionPtr& /*conn*/, Buffer* buf, Timestamp /*ts*/) {
        while (buf->readableBytes() >= kHeaderLen) {
            uint32_t netLen;
            std::memcpy(&netLen, buf->peek(), kHeaderLen);
            uint32_t msgLen = ntohl(netLen);

            if (buf->readableBytes() < kHeaderLen + msgLen) break;

            buf->retrieve(kHeaderLen);
            std::string msg = buf->retrieveAsString(msgLen);
            broadcast(msg);
        }
    }

    void broadcast(const std::string& msg) {
        std::string frame = encode(msg);
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& conn : connections_) {
            conn->send(frame);
        }
    }

    TcpServer                       server_;
    std::mutex                      mutex_;
    std::set<TcpConnectionPtr>      connections_;
};

// ── main ───────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    uint16_t port       = (argc > 1) ? static_cast<uint16_t>(std::atoi(argv[1])) : 8888;
    int      numThreads = (argc > 2) ? std::atoi(argv[2]) : 4;

    Logger::instance().setLevel(LogLevel::INFO);
    LOG_INFO("ChatServer listening on port " + std::to_string(port) +
             " with " + std::to_string(numThreads) + " I/O threads");

    EventLoop loop;
    InetAddress listenAddr(port);
    ChatServer server(&loop, listenAddr, numThreads);
    server.start();
    loop.loop();
}
