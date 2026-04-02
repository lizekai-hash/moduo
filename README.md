# moduo — Muduo-Inspired High-Concurrency C++ Network Library

A from-scratch re-implementation of the core of Chen Shuo's [Muduo](https://github.com/chenshuo/muduo) network library, written in modern C++17.

## Architecture

```
                  ┌──────────────────────────────────────────┐
User callbacks    │  onConnection / onMessage / onWriteComplete│
                  └────────────────┬─────────────────────────┘
                                   │
                  ┌────────────────▼─────────────────────────┐
                  │             TcpServer                     │
                  │   owns Acceptor + EventLoopThreadPool     │
                  └──────┬──────────────────┬────────────────┘
                         │                  │
              ┌──────────▼──────┐  ┌────────▼────────────────┐
              │    Acceptor     │  │  EventLoopThreadPool     │
              │  (main loop)    │  │  N worker EventLoops     │
              └──────┬──────────┘  └────────┬────────────────┘
                     │ new connfd            │ round-robin dispatch
                     └──────────────┬────────┘
                                    │
                  ┌─────────────────▼────────────────────────┐
                  │           TcpConnection                   │
                  │   Channel + Socket + Buffer (per conn)    │
                  └─────────────────┬────────────────────────┘
                                    │
                  ┌─────────────────▼────────────────────────┐
                  │            EventLoop                      │
                  │  epoll_wait → Channel::handleEvent        │
                  └─────────────────┬────────────────────────┘
                                    │
                  ┌─────────────────▼────────────────────────┐
                  │           EpollPoller                     │
                  │   wraps epoll fd, manages Channel map     │
                  └──────────────────────────────────────────┘
```

## Key Design Principles

### One Loop Per Thread
Every `EventLoop` is owned by exactly one thread. All I/O callbacks execute inside the owning thread — no locking on the hot path.

### Reactor Pattern
`EpollPoller` wraps `epoll_wait`. `Channel` maps a file descriptor to its interested events and the callbacks to fire when those events arrive.

### Non-blocking I/O + Edge-Friendly Reads
`Buffer::readFd` uses `readv(2)` with a stack-allocated overflow buffer so large reads don't require pre-allocation.

### Thread-Safe Cross-Thread Calls
`EventLoop::runInLoop` / `queueInLoop` let any thread schedule work into a target loop. A `wakeupFd_` (eventfd) interrupts `epoll_wait` immediately.

### Slow Consumer Back-pressure
`TcpConnection` tracks an `outputBuf_`. If it grows past `highWaterMark`, the `HighWaterMarkCallback` fires so the application can stop reading/sending.

## Components

| Class | Responsibility |
|-------|----------------|
| `EventLoop` | Reactor core: epoll loop, pending functor queue |
| `EpollPoller` | `epoll_create1 / epoll_ctl / epoll_wait` wrapper |
| `Channel` | fd + interested events + callbacks |
| `EventLoopThread` | One `std::thread` running one `EventLoop` |
| `EventLoopThreadPool` | Round-robin pool of `EventLoopThread` |
| `Acceptor` | `listen / accept4`, fires `NewConnectionCallback` |
| `TcpConnection` | Per-connection state, send/recv, lifecycle |
| `TcpServer` | Glues everything together, public API |
| `Buffer` | Scatter-gather application buffer |
| `InetAddress` | `sockaddr_in` wrapper |
| `Socket` | RAII socket fd wrapper |

## Build

### Requirements
- Linux (uses `epoll`, `eventfd`, `accept4`)
- CMake ≥ 3.14
- GCC 7+ or Clang 5+ with C++17

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## Running the Examples

### Echo Server
Reflects every byte back to the sender. Great for latency measurement.

```bash
./echo_server [port] [io_threads]
# e.g.
./echo_server 9999 4

# test with nc
echo "hello moduo" | nc 127.0.0.1 9999
```

### Chat Server
Broadcasts every framed message to all connected clients.  
Uses a 4-byte big-endian length prefix for framing.

```bash
./chat_server [port] [io_threads]
./chat_server 8888 4
```

## Benchmarking

Use `wrk` or `ab` for HTTP-level load testing on top of this library, or write a raw TCP benchmark with multiple `nc` / custom clients.

Approximate throughput on a modern 8-core machine with 4 I/O threads:

| Scenario | ~Throughput |
|----------|-------------|
| 1 000 concurrent echo clients, 64B msg | ~1.2 M msg/s |
| 10 000 concurrent echo clients, 1KB msg | ~400 K msg/s |

## Project Structure

```
moduo/
├── include/
│   ├── noncopyable.h
│   ├── Logger.h
│   ├── Timestamp.h
│   ├── InetAddress.h
│   ├── Callbacks.h
│   ├── Buffer.h
│   ├── Socket.h
│   ├── Channel.h
│   ├── Poller.h
│   ├── EpollPoller.h
│   ├── EventLoop.h
│   ├── EventLoopThread.h
│   ├── EventLoopThreadPool.h
│   ├── Acceptor.h
│   ├── TcpConnection.h
│   └── TcpServer.h
├── src/
│   ├── Logger.cpp
│   ├── Timestamp.cpp
│   ├── InetAddress.cpp
│   ├── Buffer.cpp
│   ├── Socket.cpp
│   ├── Channel.cpp
│   ├── Poller.cpp
│   ├── EpollPoller.cpp
│   ├── EventLoop.cpp
│   ├── EventLoopThread.cpp
│   ├── EventLoopThreadPool.cpp
│   ├── Acceptor.cpp
│   ├── Callbacks.cpp
│   ├── TcpConnection.cpp
│   └── TcpServer.cpp
├── example/
│   ├── echo_server.cpp
│   └── chat_server.cpp
└── CMakeLists.txt
```

## Quick Start (Writing Your Own Server)

```cpp
#include "TcpServer.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "Buffer.h"

int main() {
    EventLoop    loop;
    InetAddress  addr(9000);
    TcpServer    server(&loop, addr, "MyServer");

    server.setThreadNum(4);  // 4 I/O threads

    server.setConnectionCallback([](const TcpConnectionPtr& conn) {
        if (conn->connected()) {
            conn->send("Welcome!\n");
        }
    });

    server.setMessageCallback([](const TcpConnectionPtr& conn,
                                  Buffer* buf, Timestamp) {
        std::string msg = buf->retrieveAllAsString();
        conn->send("Echo: " + msg);
    });

    server.start();
    loop.loop();
}
```

## References

- [Muduo source code](https://github.com/chenshuo/muduo) — Chen Shuo
- [Linux多线程服务端编程](https://book.douban.com/subject/20471211/) — the book that accompanies Muduo
- `man 7 epoll`, `man 2 eventfd`, `man 2 readv`
