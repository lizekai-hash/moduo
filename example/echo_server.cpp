// Echo Server — simplest moduo example.
// Every message received is sent back to the client unchanged.
//
// Usage:  ./echo_server [port] [num_threads]
//   e.g.  ./echo_server 9999 4

#include "TcpServer.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "TcpConnection.h"
#include "Buffer.h"
#include "Logger.h"
#include <cstdlib>
#include <string>

class EchoServer {
public:
    EchoServer(EventLoop* loop, const InetAddress& addr, int numThreads)
        : server_(loop, addr, "EchoServer", TcpServer::kReusePort)
    {
        server_.setConnectionCallback([](const TcpConnectionPtr& conn) {
            LOG_INFO(conn->peerAddress().toIpPort() + (conn->connected() ? " connected" : " disconnected"));
        });
        server_.setMessageCallback([](const TcpConnectionPtr& conn,
                                      Buffer* buf,
                                      Timestamp /*ts*/) {
            // Echo back everything received
            conn->send(buf);
        });
        server_.setThreadNum(numThreads);
    }

    void start() { server_.start(); }

private:
    TcpServer server_;
};

int main(int argc, char* argv[]) {
    uint16_t    port       = (argc > 1) ? static_cast<uint16_t>(std::atoi(argv[1])) : 9999;
    int         numThreads = (argc > 2) ? std::atoi(argv[2]) : 4;

    Logger::instance().setLevel(LogLevel::INFO);
    LOG_INFO("EchoServer listening on port " + std::to_string(port) +
             " with " + std::to_string(numThreads) + " I/O threads");

    EventLoop loop;
    InetAddress listenAddr(port);
    EchoServer server(&loop, listenAddr, numThreads);
    server.start();
    loop.loop();
}
