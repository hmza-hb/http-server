#include "http/parser.hpp"

#include <doctest/doctest.h>

#include <string>

#include "common/limits.hpp"

namespace {

std::string minimal_get(const std::string& path, const std::string& extra_headers = "") {
    return "GET " + path + " HTTP/1.1\r\nHost: localhost\r\n" + extra_headers + "\r\n";
}

}  // namespace

TEST_CASE("parse valid GET with Host") {
    const osweb::ParseResult parsed = osweb::parse_request(minimal_get("/index.html"));
    REQUIRE(parsed.ok());
    CHECK(parsed.value().method == osweb::Method::kGet);
    CHECK(parsed.value().target_path == "/index.html");
    CHECK(parsed.value().keep_alive);
}

TEST_CASE("parse HEAD request") {
    const std::string raw = "HEAD / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(parsed.ok());
    CHECK(parsed.value().method == osweb::Method::kHead);
}

TEST_CASE("parse rejects missing Host") {
    const std::string raw = "GET / HTTP/1.1\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kBadRequest);
}

TEST_CASE("parse rejects incomplete message") {
    const std::string raw = "GET / HTTP/1.1\r\nHost: localhost\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kIncomplete);
}

TEST_CASE("parse rejects unsupported method") {
    const std::string raw = "POST / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kMethodNotAllowed);
    CHECK(osweb::status_for_parse_error(parsed.error()) == osweb::StatusCode::kMethodNotAllowed);
}

TEST_CASE("parse rejects unsupported HTTP version") {
    const std::string raw = "GET / HTTP/2.0\r\nHost: localhost\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kHttpVersionNotSupported);
}

TEST_CASE("parse percent-encoded path") {
    const osweb::ParseResult parsed = osweb::parse_request(minimal_get("/hello%20world"));
    REQUIRE(parsed.ok());
    CHECK(parsed.value().target_path == "/hello world");
}

TEST_CASE("parse rejects bad percent encoding in path") {
    const osweb::ParseResult parsed = osweb::parse_request(minimal_get("/bad%2"));
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kBadRequest);
}

TEST_CASE("percent_decode_path") {
    std::string path = "/a%2Fb%20c";
    REQUIRE(osweb::percent_decode_path(&path));
    CHECK(path == "/a/b c");

    path = "/trunc%";
    CHECK(!osweb::percent_decode_path(&path));

    path = "/bad%GG";
    CHECK(!osweb::percent_decode_path(&path));
}

TEST_CASE("parse rejects request body via Content-Length") {
    const osweb::ParseResult parsed =
        osweb::parse_request(minimal_get("/", "Content-Length: 4\r\n"));
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kBodyNotAllowed);
}

TEST_CASE("parse rejects trailing bytes after header block") {
    const std::string raw = "GET / HTTP/1.1\r\nHost: localhost\r\n\r\nbody";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kBodyNotAllowed);
}

TEST_CASE("parse honors Connection close") {
    const osweb::ParseResult parsed =
        osweb::parse_request(minimal_get("/", "Connection: close\r\n"));
    REQUIRE(parsed.ok());
    CHECK(!parsed.value().keep_alive);
}

TEST_CASE("parse last header line without trailing CRLF in block") {
    const std::string raw = "GET / HTTP/1.1\r\nHost: localhost\r\nX-Trace: 1\r\n\r\n";
    const osweb::ParseResult parsed = osweb::parse_request(raw);
    REQUIRE(parsed.ok());
    CHECK(parsed.value().headers.at("x-trace") == "1");
}

TEST_CASE("parse accepts Accept-Encoding spaces from browsers") {
    const osweb::ParseResult parsed =
        osweb::parse_request(minimal_get("/app.js", "Accept-Encoding: gzip, deflate, br\r\n"));
    REQUIRE(parsed.ok());
    CHECK(parsed.value().headers.at("accept-encoding") == "gzip, deflate, br");
}

TEST_CASE("parse rejects URI longer than limit") {
    std::string path = "/";
    path.append(osweb::kMaxUriBytes, 'a');
    const osweb::ParseResult parsed = osweb::parse_request(minimal_get(path));
    REQUIRE(!parsed.ok());
    CHECK(parsed.error() == osweb::ParseError::kBadRequest);
}