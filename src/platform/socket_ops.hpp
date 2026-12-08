#pragma once

#include <chrono>
#include <cstddef>
#include <string>

#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class SocketError {
    kSyscall,
    kTimeout,
    kClosed,
};

using SocketResult = Result<void, SocketError>;
using FdResult = Result<Fd, SocketError>;

FdResult create_listener(const std::string& host, int port);
FdResult accept_connection(Fd& listener);
SocketResult set_socket_timeouts(Fd& fd, std::chrono::milliseconds recv_timeout,
                                 std::chrono::milliseconds send_timeout);
SocketResult recv_some(Fd& fd, char* buffer, std::size_t capacity, std::size_t* out_read);
SocketResult send_some(Fd& fd, const char* buffer, std::size_t length, std::size_t* out_sent);

}  // namespace osweb