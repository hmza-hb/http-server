#include <doctest/doctest.h>

#include "core/scheduler_policy.hpp"

TEST_CASE("scheduler fcfs prefers earlier tick") {
    osweb::SchedulerPolicy policy(osweb::SchedulerKind::kFcfs);
    osweb::SchedWork first{};
    first.arrival_tick = 1;
    first.client_fd = 1;
    osweb::SchedWork second{};
    second.arrival_tick = 2;
    second.client_fd = 2;
    policy.enqueue(second);
    policy.enqueue(first);
    const osweb::SchedWork picked = policy.pop_next(10);
    CHECK(picked.client_fd == 1);
}