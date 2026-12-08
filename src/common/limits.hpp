#pragma once

#include <chrono>
#include <cstddef>

namespace osweb {

constexpr int kInvalidFd = -1;

constexpr int kListenBacklog = 512;

constexpr std::chrono::milliseconds kDefaultReadTimeoutMs{5000};
constexpr std::chrono::milliseconds kDefaultWriteTimeoutMs{5000};
constexpr std::chrono::milliseconds kDefaultKeepAliveTimeoutMs{15000};

constexpr std::size_t kDefaultQueueCapacity = 256;
constexpr std::size_t kDefaultMaxConnections = 1024;

constexpr std::size_t kMaxUriBytes = 8192;
constexpr std::size_t kMaxHeaderBytes = 16384;
constexpr std::size_t kMaxHeaderLineBytes = 8192;
constexpr std::size_t kMaxRequestHeaders = 64;

constexpr std::size_t kDefaultCacheEntriesPerShard = 256;
constexpr std::size_t kDefaultCacheShards = 8;
constexpr std::size_t kDefaultCacheMb = 64;
constexpr std::size_t kDefaultCacheMaxFileKb = 256;
constexpr std::size_t kDefaultCacheTtlSec = 60;

constexpr std::size_t kReadChunkBytes = 4096;
constexpr std::size_t kSendfileChunkBytes = 65536;

constexpr std::size_t kLogQueueCapacity = 4096;

}  // namespace osweb