#pragma once

#include <ctime>
#include <string>

namespace osweb {

std::string http_date_from_time(std::time_t seconds);
bool parse_http_date(const std::string& value, std::time_t* out_seconds);

}  // namespace osweb