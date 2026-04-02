#pragma once

#include <string>
#include <netinet/in.h>

// Wrapper around sockaddr_in (IPv4 address + port)
class InetAddress {
public:
    explicit InetAddress(uint16_t port = 0, const std::string& ip = "0.0.0.0");
    explicit InetAddress(const sockaddr_in& addr) : addr_(addr) {}

    std::string toIp()     const;
    std::string toIpPort() const;
    uint16_t    toPort()   const;

    const sockaddr* getSockAddr() const {
        return reinterpret_cast<const sockaddr*>(&addr_);
    }
    void setSockAddr(const sockaddr_in& addr) { addr_ = addr; }

private:
    sockaddr_in addr_;
};
