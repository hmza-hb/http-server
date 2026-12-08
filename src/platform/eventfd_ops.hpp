#pragma once

#include <cstdint>

#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class EventfdError {
    kSyscall,
};

using EventfdResult = Result<Fd, EventfdError>;
using EventfdIoResult = Result<void, EventfdError>;

EventfdResult create_eventfd();
EventfdIoResult write_eventfd(Fd& fd, std::uint64_t value);
EventfdIoResult read_eventfd(Fd& fd, std::uint64_t* out_value);

}  // namespace osweb