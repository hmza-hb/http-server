#include "http/mime.hpp"

#include <doctest/doctest.h>

TEST_CASE("mime html") {
    CHECK(osweb::mime_for_path("/a.html") == "text/html; charset=utf-8");
}