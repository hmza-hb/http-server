#include "platform/eventfd_ops.hpp"

#include <sys/eventfd.h>
#include <unistd.h>

#include <cerrno>

namespace osweb {
namespace {

constexpr int kSyscallError = -1;

}  // namespace

EventfdResult create_eventfd() {
    const int fd_raw = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (fd_raw == kSyscallError) {
        return EventfdResult::failure(EventfdError::kSyscall);
    }
    return EventfdResult::success(Fd(fd_raw));
}

EventfdIoResult write_eventfd(Fd& fd, std::uint64_t value) {
    const ssize_t nbytes = write(fd.get(), &value, sizeof(value));
    if (nbytes != static_cast<ssize_t>(sizeof(value))) {
        return EventfdIoResult::failure(EventfdError::kSyscall);
    }
    return EventfdIoResult::success();
}

EventfdIoResult read_eventfd(Fd& fd, std::uint64_t* out_value) {
    std::uint64_t value = 0;
    const ssize_t nbytes = read(fd.get(), &value, sizeof(value));
    if (nbytes != static_cast<ssize_t>(sizeof(value))) {
        return EventfdIoResult::failure(EventfdError::kSyscall);
    }
    *out_value = value;
    return EventfdIoResult::success();
}

}  // namespace osweb