#include "common/result.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <utility>

TEST_CASE("success result exposes the value") {
    const osweb::Result<int, std::string> made = osweb::Result<int, std::string>::success(4);
    CHECK(made.ok());
    CHECK(made.value() == 4);
}

TEST_CASE("failure result exposes the error") {
    const osweb::Result<int, std::string> made =
        osweb::Result<int, std::string>::failure("missing");
    CHECK_FALSE(made.ok());
    CHECK(made.error() == "missing");
}

TEST_CASE("same stored type still distinguishes success from failure") {
    const osweb::Result<int, int> made = osweb::Result<int, int>::failure(1);
    CHECK_FALSE(made.ok());
    CHECK(made.error() == 1);
}

TEST_CASE("success can hold a move-only value") {
    osweb::Result<std::unique_ptr<int>, int> made =
        osweb::Result<std::unique_ptr<int>, int>::success(std::make_unique<int>(9));
    REQUIRE(made.ok());
    REQUIRE(made.value() != nullptr);
    CHECK(*made.value() == 9);
}
