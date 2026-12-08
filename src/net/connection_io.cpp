#include "net/connection_io.hpp"

#include "common/limits.hpp"
#include "platform/socket_ops.hpp"

namespace osweb {
namespace {

bool deadline_passed(Clock& clock, std::chrono::steady_clock::time_point deadline) {
    return clock.now() >= deadline;
}

IoVoidResult io_fail(IoError err) {
    return IoVoidResult::failure(err);
}

IoVoidResult recv_until_headers(Fd& client, Clock& clock,
                                std::chrono::steady_clock::time_point deadline,
                                std::string* buffer) {
    char chunk[kReadChunkBytes];
    while (!deadline_passed(clock, deadline)) {
        std::size_t nbytes = 0;
        const SocketResult got = recv_some(client, chunk, kReadChunkBytes, &nbytes);
        if (!got.ok()) {
            if (got.error() == SocketError::kClosed) {
                return io_fail(IoError::kClosed);
            }
            if (got.error() == SocketError::kTimeout) {
                continue;
            }
            return io_fail(IoError::kSyscall);
        }
        buffer->append(chunk, nbytes);
        if (buffer->size() > kMaxHeaderBytes) {
            return io_fail(IoError::kTooLarge);
        }
        if (buffer->find("\r\n\r\n") != std::string::npos) {
            return IoVoidResult::success();
        }
    }
    return io_fail(IoError::kTimeout);
}

IoVoidResult send_bytes(Fd& client, Clock& clock, std::chrono::steady_clock::time_point deadline,
                        const char* data, std::size_t length) {
    std::size_t offset = 0;
    while (offset < length) {
        if (deadline_passed(clock, deadline)) {
            return io_fail(IoError::kTimeout);
        }
        std::size_t sent = 0;
        const SocketResult pushed = send_some(client, data + offset, length - offset, &sent);
        if (!pushed.ok()) {
            if (pushed.error() == SocketError::kTimeout) {
                continue;
            }
            return io_fail(IoError::kSyscall);
        }
        offset += sent;
    }
    return IoVoidResult::success();
}

}  // namespace

IoVoidResult read_request(Fd& client, Clock& clock, std::chrono::milliseconds timeout,
                          std::string* out_request) {
    out_request->clear();
    const auto deadline = clock.now() + timeout;
    return recv_until_headers(client, clock, deadline, out_request);
}

IoVoidResult send_all(Fd& client, Clock& clock, std::chrono::milliseconds timeout, const char* data,
                      std::size_t length) {
    const auto deadline = clock.now() + timeout;
    return send_bytes(client, clock, deadline, data, length);
}

}  // namespace osweb