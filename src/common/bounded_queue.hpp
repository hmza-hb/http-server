#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>

#include "common/result.hpp"

namespace osweb {

enum class QueueError {
    kClosed,
    kFull,
};

template <class T>
class BoundedQueue {
public:
    explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {}

    Result<void, QueueError> push(T item) {
        std::unique_lock<std::mutex> lock(mutex_);
        push_cv_.wait(lock, [this]() { return closed_ || queue_.size() < capacity_; });
        if (closed_) {
            return Result<void, QueueError>::failure(QueueError::kClosed);
        }
        queue_.push_back(std::move(item));
        pop_cv_.notify_one();
        return Result<void, QueueError>::success();
    }

    Result<void, QueueError> try_push(T& item) {
        std::scoped_lock<std::mutex> lock(mutex_);
        if (closed_) {
            return Result<void, QueueError>::failure(QueueError::kClosed);
        }
        if (queue_.size() >= capacity_) {
            return Result<void, QueueError>::failure(QueueError::kFull);
        }
        queue_.push_back(std::move(item));
        pop_cv_.notify_one();
        return Result<void, QueueError>::success();
    }

    Result<T, QueueError> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        pop_cv_.wait(lock, [this]() { return closed_ || !queue_.empty(); });
        if (queue_.empty()) {
            return Result<T, QueueError>::failure(QueueError::kClosed);
        }
        T item = std::move(queue_.front());
        queue_.pop_front();
        push_cv_.notify_one();
        return Result<T, QueueError>::success(std::move(item));
    }

    void close() {
        std::scoped_lock<std::mutex> lock(mutex_);
        closed_ = true;
        push_cv_.notify_all();
        pop_cv_.notify_all();
    }

private:
    std::size_t capacity_;
    std::deque<T> queue_;
    std::mutex mutex_;
    std::condition_variable push_cv_;
    std::condition_variable pop_cv_;
    bool closed_ = false;
};

}  // namespace osweb