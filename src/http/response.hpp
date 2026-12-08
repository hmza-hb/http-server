#pragma once

#include <cstdint>
#include <ctime>
#include <string>

#include "http/request.hpp"
#include "http/status.hpp"

namespace osweb {

struct FileMeta {
    std::time_t last_modified = 0;
    std::uint64_t size = 0;
    std::string etag;
};

std::string build_status_line(StatusCode code);
std::string build_error_body(StatusCode code);
std::string build_response_headers(StatusCode code, const std::string& content_type,
                                   std::uint64_t content_length, bool keep_alive,
                                   const FileMeta* file_meta);
std::string build_not_modified_headers(bool keep_alive, const FileMeta& file_meta);

bool client_cache_fresh(const Request& request, const FileMeta& file_meta);

}  // namespace osweb