#include "common/clock.hpp"

#include <doctest/doctest.h>

#include <chrono>

TEST_CASE("fake clock advances without sleeping") {
    const auto start = std::chrono::steady_clock::time_point{};
    osweb::FakeClock clock(start);
    CHECK(clock.now() == start);
    clock.advance(std::chrono::milliseconds(1500));
    CHECK(clock.now() == start + std::chrono::milliseconds(1500));
}

TEST_CASE("fake clock advance of zero leaves time unchanged") {
    const auto start = std::chrono::steady_clock::time_point{};
    osweb::FakeClock clock(start);
    clock.advance(std::chrono::milliseconds(0));
    CHECK(clock.now() == start);
}

TEST_CASE("fake clock advance can move backwards") {
    const auto start = std::chrono::steady_clock::time_point{} + std::chrono::seconds(5);
    osweb::FakeClock clock(start);
    clock.advance(std::chrono::milliseconds(-200));
    CHECK(clock.now() == start - std::chrono::milliseconds(200));
}

TEST_CASE("fake clocks do not share state") {
    const auto start = std::chrono::steady_clock::time_point{};
    osweb::FakeClock first(start);
    osweb::FakeClock second(start);
    first.advance(std::chrono::milliseconds(10));
    CHECK(second.now() == start);
}

TEST_CASE("fake clock is usable through the clock interface") {
    const auto start = std::chrono::steady_clock::time_point{};
    osweb::FakeClock fake(start);
    const osweb::Clock& clock = fake;
    CHECK(clock.now() == start);
}

TEST_CASE("system clock reads do not go backwards") {
    const osweb::SystemClock clock;
    const auto first = clock.now();
    const auto second = clock.now();
    CHECK(second >= first);
}
