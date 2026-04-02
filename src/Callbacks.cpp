#include "Callbacks.h"
#include "TcpConnection.h"
#include "Buffer.h"
#include "Logger.h"

void defaultConnectionCallback(const TcpConnectionPtr& conn) {
    LOG_INFO(conn->localAddress().toIpPort() + " -> " +
             conn->peerAddress().toIpPort() + " is " +
             (conn->connected() ? "UP" : "DOWN"));
}

void defaultMessageCallback(const TcpConnectionPtr& /*conn*/,
                            Buffer* buf,
                            Timestamp /*ts*/) {
    buf->retrieveAll();  // discard
}
