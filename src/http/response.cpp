#include "http/response.hpp"

#include <iomanip>
#include <sstream>

#include "http/constants.hpp"
#include "http/date.hpp"
#include "http/mime.hpp"

namespace osweb {
namespace {

std::string connection_value(bool keep_alive) {
    if (keep_alive) {
        return kConnectionKeepAlive;
    }
    return kConnectionClose;
}

void append_header(std::ostringstream& out, const char* name, const std::string& value) {
    out << name << ": " << value << kCrLf;
}

}  // namespace

std::string build_status_line(StatusCode code) {
    std::ostringstream out;
    out << kHttpVersion11 << ' ' << static_cast<int>(code) << ' ' << status_phrase(code) << kCrLf;
    return out.str();
}

std::string build_error_body(StatusCode code) {
    std::ostringstream out;
    out << "<!DOCTYPE html><html><head><title>" << static_cast<int>(code) << ' '
        << status_phrase(code) << "</title></head><body><h1>" << static_cast<int>(code) << ' '
        << status_phrase(code) << "</h1></body></html>";
    return out.str();
}

std::string build_response_headers(StatusCode code, const std::string& content_type,
                                   std::uint64_t content_length, bool keep_alive,
                                   const FileMeta* file_meta) {
    std::ostringstream out;
    out << build_status_line(code);
    append_header(out, kHeaderServer, kServerName);
    append_header(out, kHeaderConnection, connection_value(keep_alive));
    append_header(out, kHeaderContentType, content_type);
    append_header(out, kHeaderContentLength, std::to_string(content_length));
    const std::time_t now = std::time(nullptr);
    append_header(out, kHeaderDate, http_date_from_time(now));
    if (file_meta != nullptr) {
        append_header(out, kHeaderLastModified, http_date_from_time(file_meta->last_modified));
        append_header(out, kHeaderEtag, file_meta->etag);
    }
    out << kCrLf;
    return out.str();
}

std::string build_not_modified_headers(bool keep_alive, const FileMeta& file_meta) {
    std::ostringstream out;
    out << build_status_line(StatusCode::kNotModified);
    append_header(out, kHeaderServer, kServerName);
    append_header(out, kHeaderConnection, connection_value(keep_alive));
    append_header(out, kHeaderDate, http_date_from_time(std::time(nullptr)));
    append_header(out, kHeaderLastModified, http_date_from_time(file_meta.last_modified));
    append_header(out, kHeaderEtag, file_meta.etag);
    out << kCrLf;
    return out.str();
}

bool client_cache_fresh(const Request& request, const FileMeta& file_meta) {
    const auto etag_it = request.headers.find(kHeaderEtag);
    if (etag_it != request.headers.end() && etag_it->second == file_meta.etag) {
        return true;
    }
    const auto ims_it = request.headers.find("if-modified-since");
    if (ims_it == request.headers.end()) {
        return false;
    }
    std::time_t client_time = 0;
    if (!parse_http_date(ims_it->second, &client_time)) {
        return false;
    }
    return file_meta.last_modified <= client_time;
}

}  // namespace osweb