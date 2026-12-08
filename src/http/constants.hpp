#pragma once

namespace osweb {

constexpr const char kHttpVersion11[] = "HTTP/1.1";
constexpr const char kCrLf[] = "\r\n";
constexpr const char kHeaderConnection[] = "Connection";
constexpr const char kHeaderHost[] = "Host";
constexpr const char kHeaderContentLength[] = "Content-Length";
constexpr const char kHeaderContentType[] = "Content-Type";
constexpr const char kHeaderDate[] = "Date";
constexpr const char kHeaderLastModified[] = "Last-Modified";
constexpr const char kHeaderEtag[] = "ETag";
constexpr const char kHeaderIfModifiedSince[] = "If-Modified-Since";
constexpr const char kHeaderServer[] = "Server";

constexpr const char kConnectionClose[] = "close";
constexpr const char kConnectionKeepAlive[] = "keep-alive";

constexpr const char kServerName[] = "osweb";

}  // namespace osweb