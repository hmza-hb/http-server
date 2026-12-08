#pragma once

#include <string>

#include "common/result.hpp"
#include "http/request.hpp"
#include "http/status.hpp"

namespace osweb {

enum class ParseError {
    kIncomplete,
    kBadRequest,
    kMethodNotAllowed,
    kUriTooLong,
    kHeadersTooLarge,
    kHttpVersionNotSupported,
    kBodyNotAllowed,
};

inline StatusCode status_for_parse_error(ParseError err) {
    switch (err) {
        case ParseError::kBadRequest:
            return StatusCode::kBadRequest;
        case ParseError::kMethodNotAllowed:
            return StatusCode::kMethodNotAllowed;
        case ParseError::kUriTooLong:
            return StatusCode::kUriTooLong;
        case ParseError::kHeadersTooLarge:
            return StatusCode::kRequestHeaderFieldsTooLarge;
        case ParseError::kHttpVersionNotSupported:
            return StatusCode::kHttpVersionNotSupported;
        case ParseError::kBodyNotAllowed:
        case ParseError::kIncomplete:
            return StatusCode::kBadRequest;
    }
    return StatusCode::kBadRequest;
}

using ParseResult = Result<Request, ParseError>;

ParseResult parse_request(const std::string& raw);

bool percent_decode_path(std::string* path);

}  // namespace osweb