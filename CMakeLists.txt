cmake_minimum_required(VERSION 3.14)
project(moduo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Only supported on Linux (epoll)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "moduo requires Linux (epoll)")
endif()

add_compile_options(-Wall -Wextra -O2 -g)

find_package(Threads REQUIRED)

# ──────────────────────────────────────────────────────────────
# Core library
# ──────────────────────────────────────────────────────────────
include_directories(include)

add_library(moduo STATIC
    src/Logger.cpp
    src/Timestamp.cpp
    src/InetAddress.cpp
    src/Buffer.cpp
    src/Socket.cpp
    src/Channel.cpp
    src/Poller.cpp
    src/EpollPoller.cpp
    src/EventLoop.cpp
    src/EventLoopThread.cpp
    src/EventLoopThreadPool.cpp
    src/Acceptor.cpp
    src/Callbacks.cpp
    src/TcpConnection.cpp
    src/TcpServer.cpp
)
target_link_libraries(moduo Threads::Threads)

# ──────────────────────────────────────────────────────────────
# Examples
# ──────────────────────────────────────────────────────────────
add_executable(echo_server example/echo_server.cpp)
target_link_libraries(echo_server moduo)

add_executable(chat_server example/chat_server.cpp)
target_link_libraries(chat_server moduo)
