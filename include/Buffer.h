#pragma once

#include <vector>
#include <string>
#include <algorithm>
#include <cstring>
#include <cassert>

// Application-level buffer with two indices into a vector<char>.
//
//  +-------------------+------------------+------------------+
//  | prependable bytes |  readable bytes  |  writable bytes  |
//  |                   |     (CONTENT)    |                  |
//  +-------------------+------------------+------------------+
//  0      <=      readerIndex   <=   writerIndex    <=     size
//
class Buffer {
public:
    static constexpr size_t kCheapPrepend  = 8;
    static constexpr size_t kInitialSize   = 1024;

    explicit Buffer(size_t initial = kInitialSize)
        : buf_(kCheapPrepend + initial)
        , readerIdx_(kCheapPrepend)
        , writerIdx_(kCheapPrepend)
    {}

    size_t readableBytes()  const { return writerIdx_ - readerIdx_; }
    size_t writableBytes()  const { return buf_.size() - writerIdx_; }
    size_t prependableBytes() const { return readerIdx_; }

    const char* peek() const { return begin() + readerIdx_; }

    void retrieve(size_t len) {
        assert(len <= readableBytes());
        if (len < readableBytes()) {
            readerIdx_ += len;
        } else {
            retrieveAll();
        }
    }
    void retrieveAll() { readerIdx_ = writerIdx_ = kCheapPrepend; }

    std::string retrieveAllAsString() {
        std::string s(peek(), readableBytes());
        retrieveAll();
        return s;
    }
    std::string retrieveAsString(size_t len) {
        assert(len <= readableBytes());
        std::string s(peek(), len);
        retrieve(len);
        return s;
    }

    void append(const char* data, size_t len) {
        ensureWritable(len);
        std::copy(data, data + len, beginWrite());
        writerIdx_ += len;
    }
    void append(const std::string& s) { append(s.data(), s.size()); }

    char*       beginWrite()       { return begin() + writerIdx_; }
    const char* beginWrite() const { return begin() + writerIdx_; }
    void        hasWritten(size_t len) { writerIdx_ += len; }

    void ensureWritable(size_t len) {
        if (writableBytes() < len) makeSpace(len);
    }

    void prepend(const void* data, size_t len) {
        assert(len <= prependableBytes());
        readerIdx_ -= len;
        std::memcpy(begin() + readerIdx_, data, len);
    }

    // Read from fd, handle EAGAIN + large reads via readv into extra stack buf.
    ssize_t readFd(int fd, int* savedErrno);

private:
    char*       begin()       { return buf_.data(); }
    const char* begin() const { return buf_.data(); }

    void makeSpace(size_t len) {
        if (writableBytes() + prependableBytes() < len + kCheapPrepend) {
            buf_.resize(writerIdx_ + len);
        } else {
            // Move readable data to the front
            size_t readable = readableBytes();
            std::copy(begin() + readerIdx_, begin() + writerIdx_,
                      begin() + kCheapPrepend);
            readerIdx_ = kCheapPrepend;
            writerIdx_ = readerIdx_ + readable;
        }
    }

    std::vector<char> buf_;
    size_t readerIdx_;
    size_t writerIdx_;
};
