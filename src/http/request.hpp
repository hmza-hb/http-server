#pragma once

#include <string>
#include <unordered_map>

namespace osweb {

enum class Method {
    kGet,
    kHead,
    kOther,
};

inline const char* method_name(Method method) {
    switch (method) {
        case Method::kGet:
            return "GET";
        case Method::kHead:
            return "HEAD";
        case Method::kOther:
            return "";
    }
    return "";
}

struct Request {
    Method method = Method::kOther;
    std::string target_path;
    std::unordered_map<std::string, std::string> headers;
    bool keep_alive = false;
};

}  // namespace osweb