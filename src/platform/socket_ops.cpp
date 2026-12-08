#include "platform/socket_ops.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

#include "common/limits.hpp"

namespace osweb {
namespace {

constexpr int kSyscallError = -1;

bool is_would_block(int err) {
    return err == EAGAIN || err == EWOULDBLOCK;
}

timeval ms_to_timeval(std::chrono::milliseconds ms) {
    timeval tv{};
    const auto total = std::chrono::duration_cast<std::chrono::microseconds>(ms);
    tv.tv_sec = static_cast<time_t>(total.count() / 1000000);
    tv.tv_usec = static_cast<suseconds_t>(total.count() % 1000000);
    return tv;
}

SocketResult set_timeouts(int fd, std::chrono::milliseconds recv_timeout,
                          std::chrono::milliseconds send_timeout) {
    const timeval recv_tv = ms_to_timeval(recv_timeout);
    const timeval send_tv = ms_to_timeval(send_timeout);
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &recv_tv, sizeof(recv_tv)) == kSyscallError) {
        return SocketResult::failure(SocketError::kSyscall);
    }
    if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &send_tv, sizeof(send_tv)) == kSyscallError) {
        return SocketResult::failure(SocketError::kSyscall);
    }
    return SocketResult::success();
}

}  // namespace

FdResult create_listener(const std::string& host, int port) {
    const int fd_raw = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd_raw == kSyscallError) {
        return FdResult::failure(SocketError::kSyscall);
    }
    Fd fd(fd_raw);
    const int yes = 1;
    setsockopt(fd.get(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    if (host.empty() || host == "0.0.0.0") {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    } else if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
        return FdResult::failure(SocketError::kSyscall);
    }
    if (bind(fd.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == kSyscallError) {
        return FdResult::failure(SocketError::kSyscall);
    }
    if (listen(fd.get(), kListenBacklog) == kSyscallError) {
        return FdResult::failure(SocketError::kSyscall);
    }
    return FdResult::success(std::move(fd));
}

FdResult accept_connection(Fd& listener) {
    const int client = accept4(listener.get(), nullptr, nullptr, SOCK_CLOEXEC);
    if (client == kSyscallError) {
        return FdResult::failure(SocketError::kSyscall);
    }
    return FdResult::success(Fd(client));
}

SocketResult set_socket_timeouts(Fd& fd, std::chrono::milliseconds recv_timeout,
                                 std::chrono::milliseconds send_timeout) {
    return set_timeouts(fd.get(), recv_timeout, send_timeout);
}

SocketResult recv_some(Fd& fd, char* buffer, std::size_t capacity, std::size_t* out_read) {
    const ssize_t nbytes = recv(fd.get(), buffer, capacity, 0);
    if (nbytes == 0) {
        return SocketResult::failure(SocketError::kClosed);
    }
    if (nbytes == kSyscallError) {
        const int err = errno;
        if (is_would_block(err)) {
            return SocketResult::failure(SocketError::kTimeout);
        }
        return SocketResult::failure(SocketError::kSyscall);
    }
    *out_read = static_cast<std::size_t>(nbytes);
    return SocketResult::success();
}

SocketResult send_some(Fd& fd, const char* buffer, std::size_t length, std::size_t* out_sent) {
    const ssize_t nbytes = send(fd.get(), buffer, length, MSG_NOSIGNAL);
    if (nbytes == kSyscallError) {
        const int err = errno;
        if (is_would_block(err)) {
            return SocketResult::failure(SocketError::kTimeout);
        }
        return SocketResult::failure(SocketError::kSyscall);
    }
    *out_sent = static_cast<std::size_t>(nbytes);
    return SocketResult::success();
}

}  // namespace osweb