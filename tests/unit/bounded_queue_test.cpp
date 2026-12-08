#include "common/bounded_queue.hpp"

#include <doctest/doctest.h>

#include "queue_test.hpp"

TEST_CASE("bounded queue push and pop") {
    osweb::BoundedQueue<int> queue(2);
    osweb::queue_test::expect_push_pop_round_trip(queue, 42);
}

TEST_CASE("bounded queue try_push rejects when full") {
    osweb::BoundedQueue<int> queue(1);
    osweb::queue_test::expect_try_push_fails_when_full(queue, 1);
}