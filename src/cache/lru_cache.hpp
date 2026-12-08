#pragma once

#include <cstddef>
#include <ctime>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace osweb {

struct CacheEntry {
    std::string body;
    std::time_t last_modified = 0;
    std::string etag;
    std::time_t stored_at = 0;
};

class LruShard {
public:
    explicit LruShard(std::size_t capacity);

    std::optional<CacheEntry> get(const std::string& key);
    void put(const std::string& key, CacheEntry entry);

private:
    using KeyList = std::list<std::string>;

    std::size_t capacity_;
    std::mutex mutex_;
    KeyList order_;
    std::unordered_map<std::string, std::pair<CacheEntry, KeyList::iterator>> map_;
};

class ShardedLruCache {
public:
    ShardedLruCache(std::size_t shard_count, std::size_t entries_per_shard);

    std::optional<CacheEntry> get(const std::string& key);
    void put(const std::string& key, CacheEntry entry);

private:
    std::size_t pick_shard(const std::string& key) const;

    std::vector<std::unique_ptr<LruShard>> shards_;
};

}  // namespace osweb