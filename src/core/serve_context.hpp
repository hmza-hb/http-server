#pragma once

#include <atomic>
#include <cstddef>

#include "cache/lru_cache.hpp"
#include "common/clock.hpp"
#include "config.hpp"
#include "core/shutdown.hpp"
#include "fs/path_resolver.hpp"
#include "log/async_logger.hpp"

namespace osweb {

struct ServeContext {
    const Config& config;
    PathResolver& resolver;
    ShardedLruCache& cache;
    Clock& clock;
    AsyncLogger& logger;
    ShutdownSignal& shutdown;
    std::atomic<std::size_t>* active_connections = nullptr;
};

}  // namespace osweb