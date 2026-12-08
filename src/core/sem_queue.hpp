#pragma once

#include <semaphore.h>

#include <cerrno>
#include <cstddef>

#include "common/bounded_queue.hpp"

namespace osweb {
namespace {

bool sem_wait_retry(sem_t* sem) {
    while (sem_wait(sem) != 0) {
        if (errno != EINTR) {
            return false;
        }
    }
    return true;
}

bool sem_post_retry(sem_t* sem) {
    while (sem_post(sem) != 0) {
        if (errno != EINTR) {
            return false;
        }
    }
    return true;
}

}  // namespace

template <class T>
class SemQueue {
public:
    SemQueue(std::size_t capacity, std::size_t initial_tokens)
        : queue_(capacity), capacity_(capacity) {
        sem_init(&tokens_, 0, static_cast<unsigned int>(initial_tokens));
        sem_init(&slots_, 0, static_cast<unsigned int>(capacity));
    }

    ~SemQueue() {
        sem_destroy(&tokens_);
        sem_destroy(&slots_);
    }

    SemQueue(const SemQueue&) = delete;
    SemQueue& operator=(const SemQueue&) = delete;

    Result<void, QueueError> push(T item) {
        if (!sem_wait_retry(&slots_)) {
            return Result<void, QueueError>::failure(QueueError::kClosed);
        }
        const Result<void, QueueError> pushed = queue_.push(std::move(item));
        if (!pushed.ok()) {
            sem_post_retry(&slots_);
            return pushed;
        }
        sem_post_retry(&tokens_);
        return Result<void, QueueError>::success();
    }

    Result<T, QueueError> pop() {
        if (!sem_wait_retry(&tokens_)) {
            return Result<T, QueueError>::failure(QueueError::kClosed);
        }
        const Result<T, QueueError> item = queue_.pop();
        if (!item.ok()) {
            sem_post_retry(&tokens_);
            return item;
        }
        sem_post_retry(&slots_);
        return item;
    }

    void close() {
        queue_.close();
    }

private:
    BoundedQueue<T> queue_;
    std::size_t capacity_;
    sem_t tokens_;
    sem_t slots_;
};

}  // namespace osweb