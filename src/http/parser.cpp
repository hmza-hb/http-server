#include "http/parser.hpp"

#include <algorithm>
#include <cctype>

#include "common/limits.hpp"
#include "http/constants.hpp"

namespace osweb {
namespace {

bool is_token_char(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '!' || ch == '#' || ch == '$' ||
           ch == '%' || ch == '&' || ch == '\'' || ch == '*' || ch == '+' || ch == '-' ||
           ch == '.' || ch == '^' || ch == '_' || ch == '`' || ch == '|' || ch == '~';
}

bool is_field_value_char(char ch) {
    return ch == '\t' || (ch >= 0x20 && ch <= 0x7E);
}

std::string trim_ows(std::string value) {
    while (!value.empty() && value.front() == ' ') {
        value.erase(value.begin());
    }
    while (!value.empty() && value.back() == ' ') {
        value.pop_back();
    }
    return value;
}

std::string header_key_lower(std::string key) {
    std::transform(key.begin(), key.end(), key.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return key;
}

bool decode_hex_nibble(char hi, char lo, unsigned char* out) {
    auto nibble = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') {
            return ch - '0';
        }
        if (ch >= 'A' && ch <= 'F') {
            return ch - 'A' + 10;
        }
        if (ch >= 'a' && ch <= 'f') {
            return ch - 'a' + 10;
        }
        return -1;
    };
    const int high = nibble(hi);
    const int low = nibble(lo);
    if (high < 0 || low < 0) {
        return false;
    }
    *out = static_cast<unsigned char>((high << 4) | low);
    return true;
}

ParseResult fail(ParseError err) {
    return ParseResult::failure(err);
}

}  // namespace

bool percent_decode_path(std::string* path) {
    std::string decoded;
    decoded.reserve(path->size());
    for (std::size_t i = 0; i < path->size(); ++i) {
        const char ch = (*path)[i];
        if (ch != '%') {
            decoded.push_back(ch);
            continue;
        }
        if (i + 2 >= path->size()) {
            return false;
        }
        unsigned char byte = 0;
        if (!decode_hex_nibble((*path)[i + 1], (*path)[i + 2], &byte)) {
            return false;
        }
        decoded.push_back(static_cast<char>(byte));
        i += 2;
    }
    *path = std::move(decoded);
    return true;
}

Method parse_method(const std::string& token) {
    if (token == "GET") {
        return Method::kGet;
    }
    if (token == "HEAD") {
        return Method::kHead;
    }
    return Method::kOther;
}

enum class RequestLineError {
    kOk,
    kBad,
    kVersion,
};

RequestLineError parse_request_line(const std::string& line, Method* method, std::string* target) {
    const std::size_t first_sp = line.find(' ');
    if (first_sp == std::string::npos) {
        return RequestLineError::kBad;
    }
    const std::size_t second_sp = line.find(' ', first_sp + 1);
    if (second_sp == std::string::npos) {
        return RequestLineError::kBad;
    }
    const std::string method_token = line.substr(0, first_sp);
    *target = line.substr(first_sp + 1, second_sp - first_sp - 1);
    const std::string version = line.substr(second_sp + 1);
    if (version != "HTTP/1.1" && version != "HTTP/1.0") {
        return RequestLineError::kVersion;
    }
    if (target->empty() || (*target)[0] != '/') {
        return RequestLineError::kBad;
    }
    if (target->size() > kMaxUriBytes) {
        return RequestLineError::kBad;
    }
    *method = parse_method(method_token);
    return RequestLineError::kOk;
}

bool parse_header_line(const std::string& line, std::string* key, std::string* value) {
    const std::size_t colon = line.find(':');
    if (colon == std::string::npos) {
        return false;
    }
    *key = line.substr(0, colon);
    *value = trim_ows(line.substr(colon + 1));
    if (key->empty()) {
        return false;
    }
    for (char ch : *key) {
        if (!is_token_char(ch)) {
            return false;
        }
    }
    for (char ch : *value) {
        if (!is_field_value_char(ch)) {
            return false;
        }
    }
    return true;
}

bool header_has_body(const std::unordered_map<std::string, std::string>& headers) {
    const auto found = headers.find("content-length");
    if (found == headers.end()) {
        return false;
    }
    return found->second != "0";
}

bool connection_keep_alive(const std::unordered_map<std::string, std::string>& headers) {
    const auto found = headers.find("connection");
    if (found == headers.end()) {
        return true;
    }
    const std::string value = header_key_lower(found->second);
    if (value.find("close") != std::string::npos) {
        return false;
    }
    return value.find("keep-alive") != std::string::npos;
}

ParseResult parse_request(const std::string& raw) {
    if (raw.size() > kMaxHeaderBytes) {
        return fail(ParseError::kHeadersTooLarge);
    }
    const std::size_t header_end = raw.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        return fail(ParseError::kIncomplete);
    }
    const std::string header_block = raw.substr(0, header_end);
    if (header_block.size() > kMaxHeaderBytes) {
        return fail(ParseError::kHeadersTooLarge);
    }
    const std::size_t first_line_end = header_block.find("\r\n");
    if (first_line_end == std::string::npos) {
        return fail(ParseError::kBadRequest);
    }
    const std::string request_line = header_block.substr(0, first_line_end);
    Method method = Method::kOther;
    std::string target;
    const RequestLineError line_error = parse_request_line(request_line, &method, &target);
    if (line_error == RequestLineError::kVersion) {
        return fail(ParseError::kHttpVersionNotSupported);
    }
    if (line_error != RequestLineError::kOk) {
        return fail(ParseError::kBadRequest);
    }
    if (method == Method::kOther) {
        return fail(ParseError::kMethodNotAllowed);
    }
    if (target.size() > kMaxUriBytes) {
        return fail(ParseError::kUriTooLong);
    }
    if (!percent_decode_path(&target)) {
        return fail(ParseError::kBadRequest);
    }
    Request request{};
    request.method = method;
    request.target_path = std::move(target);
    std::size_t pos = first_line_end + 2;
    std::size_t header_count = 0;
    bool has_host = false;
    while (pos < header_block.size()) {
        std::size_t line_end = header_block.find("\r\n", pos);
        std::string line;
        if (line_end == std::string::npos) {
            line = header_block.substr(pos);
            pos = header_block.size();
        } else {
            line = header_block.substr(pos, line_end - pos);
            pos = line_end + 2;
        }
        if (line.empty()) {
            break;
        }
        if (line.size() > kMaxHeaderLineBytes) {
            return fail(ParseError::kHeadersTooLarge);
        }
        std::string key;
        std::string value;
        if (!parse_header_line(line, &key, &value)) {
            return fail(ParseError::kBadRequest);
        }
        const std::string lower_key = header_key_lower(key);
        request.headers[lower_key] = std::move(value);
        if (lower_key == "host") {
            has_host = true;
        }
        header_count++;
        if (header_count > kMaxRequestHeaders) {
            return fail(ParseError::kHeadersTooLarge);
        }
    }
    if (!has_host) {
        return fail(ParseError::kBadRequest);
    }
    if (header_has_body(request.headers)) {
        return fail(ParseError::kBodyNotAllowed);
    }
    if (raw.size() > header_end + 4) {
        return fail(ParseError::kBodyNotAllowed);
    }
    request.keep_alive = connection_keep_alive(request.headers);
    return ParseResult::success(std::move(request));
}

}  // namespace osweb