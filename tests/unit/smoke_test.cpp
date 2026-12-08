#include <doctest/doctest.h>

#include "common/limits.hpp"

TEST_CASE("invalid descriptor sentinel is negative") {
    CHECK(osweb::kInvalidFd < 0);
}
