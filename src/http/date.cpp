#include "http/date.hpp"

#include <cstdio>

namespace osweb {

std::string http_date_from_time(std::time_t seconds) {
    std::tm tm_buffer{};
    gmtime_r(&seconds, &tm_buffer);
    char buf[64];
    std::strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", &tm_buffer);
    return std::string(buf);
}

bool parse_http_date(const std::string& value, std::time_t* out_seconds) {
    if (out_seconds == nullptr) {
        return false;
    }
    std::tm tm_value{};
    const char* end = strptime(value.c_str(), "%a, %d %b %Y %H:%M:%S GMT", &tm_value);
    if (end == nullptr || *end != '\0') {
        return false;
    }
    const std::time_t parsed = timegm(&tm_value);
    if (parsed == static_cast<std::time_t>(-1)) {
        return false;
    }
    *out_seconds = parsed;
    return true;
}

}  // namespace osweb