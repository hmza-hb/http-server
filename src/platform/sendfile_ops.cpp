#include "platform/sendfile_ops.hpp"

#include <sys/sendfile.h>
#include <unistd.h>

#include <cerrno>

namespace osweb {
namespace {

constexpr int kSyscallError = -1;

}  // namespace

SendfileResult sendfile_chunk(Fd& out_fd, Fd& in_fd, std::uint64_t offset, std::uint64_t count) {
    off_t kernel_offset = static_cast<off_t>(offset);
    const ssize_t sent =
        sendfile(out_fd.get(), in_fd.get(), &kernel_offset, static_cast<size_t>(count));
    if (sent == 0) {
        return SendfileResult::failure(SendfileError::kClosed);
    }
    if (sent == kSyscallError) {
        if (errno == EINTR) {
            return SendfileResult::success(0);
        }
        return SendfileResult::failure(SendfileError::kSyscall);
    }
    return SendfileResult::success(static_cast<std::uint64_t>(sent));
}

}  // namespace osweb