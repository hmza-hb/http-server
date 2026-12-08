#pragma once

#include "common/clock.hpp"
#include "common/result.hpp"
#include "config.hpp"
#include "core/shutdown.hpp"

namespace osweb {

enum class RunError {
    kBind,
    kEpoll,
    kSetup,
};

Result<void, RunError> run_server(const Config& config, Clock& clock, ShutdownSignal& shutdown);

}  // namespace osweb