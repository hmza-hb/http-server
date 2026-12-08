#include "common/fd.hpp"

#include <unistd.h>

#include <cerrno>

#include "common/limits.hpp"

namespace osweb {
namespace {

constexpr int kSyscallError = -1;

void close_retrying(int raw_fd) {
    int close_result = ::close(raw_fd);
    while (close_result == kSyscallError && errno == EINTR) {
        close_result = ::close(raw_fd);
    }
}

}  // namespace

Fd::Fd(int raw_fd) : fd_(raw_fd) {}

Fd::~Fd() {
    if (!is_open()) {
        return;
    }
    close_retrying(fd_);
    fd_ = kInvalidFd;
}

Fd::Fd(Fd&& other) noexcept : fd_(other.fd_) {
    other.fd_ = kInvalidFd;
}

Fd& Fd::operator=(Fd&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    reset(other.release());
    return *this;
}

int Fd::get() const {
    return fd_;
}

int Fd::release() {
    const int raw_fd = fd_;
    fd_ = kInvalidFd;
    return raw_fd;
}

void Fd::reset(int raw_fd) {
    if (raw_fd == fd_) {
        return;
    }
    if (is_open()) {
        close_retrying(fd_);
    }
    fd_ = raw_fd;
}

Fd::operator bool() const {
    return is_open();
}

bool Fd::is_open() const {
    return fd_ >= 0;
}

}  // namespace osweb
