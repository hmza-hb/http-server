#pragma once

namespace osweb {

enum class StatusCode {
    kOk = 200,
    kNotModified = 304,
    kBadRequest = 400,
    kForbidden = 403,
    kNotFound = 404,
    kMethodNotAllowed = 405,
    kUriTooLong = 414,
    kRequestHeaderFieldsTooLarge = 431,
    kServiceUnavailable = 503,
    kInternalServerError = 500,
    kHttpVersionNotSupported = 505,
};

inline const char* status_phrase(StatusCode code) {
    switch (code) {
        case StatusCode::kOk:
            return "OK";
        case StatusCode::kNotModified:
            return "Not Modified";
        case StatusCode::kBadRequest:
            return "Bad Request";
        case StatusCode::kForbidden:
            return "Forbidden";
        case StatusCode::kNotFound:
            return "Not Found";
        case StatusCode::kMethodNotAllowed:
            return "Method Not Allowed";
        case StatusCode::kUriTooLong:
            return "URI Too Long";
        case StatusCode::kRequestHeaderFieldsTooLarge:
            return "Request Header Fields Too Large";
        case StatusCode::kServiceUnavailable:
            return "Service Unavailable";
        case StatusCode::kInternalServerError:
            return "Internal Server Error";
        case StatusCode::kHttpVersionNotSupported:
            return "HTTP Version Not Supported";
    }
    return "Unknown";
}

}  // namespace osweb