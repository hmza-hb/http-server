#include "cache/lru_cache.hpp"

#include <functional>

namespace osweb {

LruShard::LruShard(std::size_t capacity) : capacity_(capacity) {}

std::optional<CacheEntry> LruShard::get(const std::string& key) {
    std::scoped_lock<std::mutex> lock(mutex_);
    const auto it = map_.find(key);
    if (it == map_.end()) {
        return std::nullopt;
    }
    order_.splice(order_.begin(), order_, it->second.second);
    return it->second.first;
}

void LruShard::put(const std::string& key, CacheEntry entry) {
    std::scoped_lock<std::mutex> lock(mutex_);
    const auto it = map_.find(key);
    if (it != map_.end()) {
        it->second.first = std::move(entry);
        order_.splice(order_.begin(), order_, it->second.second);
        return;
    }
    while (map_.size() >= capacity_ && !order_.empty()) {
        const std::string& oldest = order_.back();
        map_.erase(oldest);
        order_.pop_back();
    }
    order_.push_front(key);
    map_.emplace(key, std::make_pair(std::move(entry), order_.begin()));
}

ShardedLruCache::ShardedLruCache(std::size_t shard_count, std::size_t entries_per_shard) {
    for (std::size_t shard_index = 0; shard_index < shard_count; ++shard_index) {
        shards_.emplace_back(std::make_unique<LruShard>(entries_per_shard));
    }
}

std::size_t ShardedLruCache::pick_shard(const std::string& key) const {
    const std::size_t hash = std::hash<std::string>{}(key);
    return hash % shards_.size();
}

std::optional<CacheEntry> ShardedLruCache::get(const std::string& key) {
    return shards_.at(pick_shard(key))->get(key);
}

void ShardedLruCache::put(const std::string& key, CacheEntry entry) {
    shards_.at(pick_shard(key))->put(key, std::move(entry));
}

}  // namespace osweb