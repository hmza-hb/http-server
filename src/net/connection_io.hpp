#pragma once

#include <chrono>
#include <string>

#include "common/clock.hpp"
#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class IoError {
    kTimeout,
    kClosed,
    kSyscall,
    kTooLarge,
};

using IoVoidResult = Result<void, IoError>;

IoVoidResult read_request(Fd& client, Clock& clock, std::chrono::milliseconds deadline,
                          std::string* out_request);
IoVoidResult send_all(Fd& client, Clock& clock, std::chrono::milliseconds deadline,
                      const char* data, std::size_t length);

}  // namespace osweb