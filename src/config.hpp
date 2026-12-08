#pragma once

#include <chrono>
#include <cstddef>
#include <string>

#include "common/limits.hpp"
#include "common/result.hpp"
#include "core/scheduler_policy.hpp"

namespace osweb {

enum class ServerMode {
    kSingle,
    kThreadPerConnection,
    kPool,
    kStaged,
    kEpoll,
};

enum class ConfigError {
    kUsage,
    kInvalid,
    kBindDenied,
};

class Config {
public:
    static Result<Config, ConfigError> parse(int argc, char** argv);

    const std::string& bind_address() const;
    int port() const;
    const std::string& root() const;
    ServerMode mode() const;
    std::size_t thread_count() const;
    std::size_t queue_capacity() const;
    std::size_t max_connections() const;
    SchedulerKind scheduler() const;
    std::size_t cache_shards() const;
    std::size_t cache_entries_per_shard() const;
    std::size_t cache_mb() const;
    std::size_t cache_max_file_kb() const;
    std::size_t cache_ttl_sec() const;
    bool cache_enabled() const;
    const std::string& log_path() const;
    std::chrono::milliseconds read_timeout() const;
    std::chrono::milliseconds write_timeout() const;
    std::chrono::milliseconds keep_alive_timeout() const;

private:
    Config() = default;

    bool apply_cli_flag(const std::string& arg, int argc, char** argv, int* index);

    std::string bind_ = "127.0.0.1";
    int port_ = 8080;
    std::string root_ = "www";
    ServerMode mode_ = ServerMode::kPool;
    std::size_t thread_count_ = 4;
    std::size_t queue_capacity_ = kDefaultQueueCapacity;
    std::size_t max_connections_ = kDefaultMaxConnections;
    SchedulerKind scheduler_ = SchedulerKind::kFcfs;
    std::size_t cache_shards_ = kDefaultCacheShards;
    std::size_t cache_entries_per_shard_ = kDefaultCacheEntriesPerShard;
    std::size_t cache_mb_ = kDefaultCacheMb;
    std::size_t cache_max_file_kb_ = kDefaultCacheMaxFileKb;
    std::size_t cache_ttl_sec_ = kDefaultCacheTtlSec;
    bool allow_public_ = false;
    std::string log_path_ = "-";
    std::chrono::milliseconds read_timeout_ = kDefaultReadTimeoutMs;
    std::chrono::milliseconds write_timeout_ = kDefaultWriteTimeoutMs;
    std::chrono::milliseconds keep_alive_timeout_ = kDefaultKeepAliveTimeoutMs;
};

std::size_t cache_entries_for_config(const Config& config);

}  // namespace osweb