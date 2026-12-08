#pragma once

#include <doctest/doctest.h>

#include "common/bounded_queue.hpp"

namespace osweb {
namespace queue_test {

template <typename T>
void expect_push_pop_round_trip(BoundedQueue<T>& queue, T sample) {
    const T expected = sample;
    const Result<void, QueueError> pushed = queue.push(std::move(sample));
    REQUIRE(pushed.ok());
    const Result<T, QueueError> popped = queue.pop();
    REQUIRE(popped.ok());
    CHECK(popped.value() == expected);
}

template <typename T>
void expect_try_push_fails_when_full(BoundedQueue<T>& queue, std::size_t capacity) {
    for (std::size_t i = 0; i < capacity; ++i) {
        const Result<void, QueueError> pushed = queue.push(T{});
        REQUIRE(pushed.ok());
    }
    T spare{};
    const Result<void, QueueError> blocked = queue.try_push(spare);
    REQUIRE(!blocked.ok());
    CHECK(blocked.error() == QueueError::kFull);
}

}  // namespace queue_test
}  // namespace osweb