#include "http/parser.hpp"

#include <doctest/doctest.h>

TEST_CASE("parse valid GET with Host") {
    const std::string raw = "GET /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(parsed.ok());
    CHECK(parsed.value().method == osweb::Method::kGet);
    CHECK(parsed.value().target_path == "/index.html");
}

TEST_CASE("parse rejects missing Host") {
    const std::string raw = "GET / HTTP/1.1\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(!parsed.ok());
}