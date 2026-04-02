#include "InetAddress.h"
#include <cstring>
#include <arpa/inet.h>
#include <string>

InetAddress::InetAddress(uint16_t port, const std::string& ip) {
    std::memset(&addr_, 0, sizeof(addr_));
    addr_.sin_family = AF_INET;
    addr_.sin_port   = htons(port);
    if (ip.empty() || ip == "0.0.0.0") {
        addr_.sin_addr.s_addr = htonl(INADDR_ANY);
    } else {
        ::inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr);
    }
}

std::string InetAddress::toIp() const {
    char buf[64] = {};
    ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
    return buf;
}

uint16_t InetAddress::toPort() const {
    return ntohs(addr_.sin_port);
}

std::string InetAddress::toIpPort() const {
    return toIp() + ":" + std::to_string(toPort());
}
