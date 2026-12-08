#pragma once

#include <cstdint>

#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class SendfileError {
    kSyscall,
    kClosed,
};

using SendfileResult = Result<std::uint64_t, SendfileError>;

SendfileResult sendfile_chunk(Fd& out_fd, Fd& in_fd, std::uint64_t offset, std::uint64_t count);

}  // namespace osweb