#include "fs/path_resolver.hpp"

#include <doctest/doctest.h>

TEST_CASE("path resolver opens file under root") {
    const auto resolver = osweb::PathResolver::create("www");
    REQUIRE(resolver.ok());
    const osweb::OpenResult opened = resolver.value().open_path("/index.html");
    REQUIRE(opened.ok());
}