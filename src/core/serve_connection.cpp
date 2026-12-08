#include "core/serve_connection.hpp"

#include <unistd.h>

#include <sstream>

#include "common/limits.hpp"
#include "http/mime.hpp"
#include "http/parser.hpp"
#include "http/response.hpp"
#include "net/connection_io.hpp"
#include "platform/sendfile_ops.hpp"
#include "platform/socket_ops.hpp"

namespace osweb {
namespace {

struct ActiveConnectionRelease {
    explicit ActiveConnectionRelease(ServeContext& ctx) : ctx_(ctx) {}
    ~ActiveConnectionRelease() {
        if (ctx_.active_connections != nullptr) {
            ctx_.active_connections->fetch_sub(1);
        }
    }

    ServeContext& ctx_;
};

std::string make_etag(std::uint64_t size, std::time_t mtime) {
    std::ostringstream out;
    out << '"' << size << '-' << mtime << '"';
    return out.str();
}

FileMeta meta_from_opened(const OpenedFile& file) {
    FileMeta meta{};
    meta.last_modified = file.last_modified;
    meta.size = file.size;
    meta.etag = make_etag(file.size, file.last_modified);
    return meta;
}

StatusCode map_path_error(PathError err) {
    if (err == PathError::kNotFound) {
        return StatusCode::kNotFound;
    }
    if (err == PathError::kForbidden) {
        return StatusCode::kForbidden;
    }
    return StatusCode::kInternalServerError;
}

bool cache_entry_fresh(const CacheEntry& entry, const FileMeta& meta, std::size_t ttl_sec) {
    if (entry.last_modified != meta.last_modified || entry.etag != meta.etag) {
        return false;
    }
    if (ttl_sec == 0) {
        return true;
    }
    const std::time_t now = std::time(nullptr);
    return now <= entry.stored_at + static_cast<std::time_t>(ttl_sec);
}

bool read_file_to_string(Fd& file_fd, std::uint64_t size, std::string* body) {
    body->assign(static_cast<std::size_t>(size), '\0');
    std::size_t offset = 0;
    const std::size_t total = static_cast<std::size_t>(size);
    while (offset < total) {
        const ssize_t nbytes = read(file_fd.get(), &(*body)[offset], total - offset);
        if (nbytes <= 0) {
            return false;
        }
        offset += static_cast<std::size_t>(nbytes);
    }
    return true;
}

}  // namespace

bool send_http_error(Fd& client, ServeContext& ctx, StatusCode code) {
    const std::string body = build_error_body(code);
    const std::string headers =
        build_response_headers(code, "text/html; charset=utf-8", body.size(), false, nullptr);
    if (!send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(), headers.size())
             .ok()) {
        return false;
    }
    return send_all(client, ctx.clock, ctx.config.write_timeout(), body.data(), body.size()).ok();
}

namespace {

bool send_error(Fd& client, ServeContext& ctx, StatusCode code, bool keep_alive) {
    const std::string body = build_error_body(code);
    const std::string headers =
        build_response_headers(code, "text/html; charset=utf-8", body.size(), keep_alive, nullptr);
    if (!send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(), headers.size())
             .ok()) {
        return false;
    }
    return send_all(client, ctx.clock, ctx.config.write_timeout(), body.data(), body.size()).ok();
}

bool send_file_body(Fd& client, Fd& file_fd, std::uint64_t size) {
    std::uint64_t sent_total = 0;
    while (sent_total < size) {
        const std::uint64_t chunk = std::min<std::uint64_t>(kSendfileChunkBytes, size - sent_total);
        const SendfileResult got = sendfile_chunk(client, file_fd, sent_total, chunk);
        if (!got.ok()) {
            return false;
        }
        sent_total += got.value();
    }
    return true;
}

bool send_bytes_body(Fd& client, ServeContext& ctx, const std::string& body) {
    return send_all(client, ctx.clock, ctx.config.write_timeout(), body.data(), body.size()).ok();
}

bool try_cache_hit(Fd& client, ServeContext& ctx, const std::string& cache_key,
                   const std::string& mime_type, const FileMeta& meta, bool keep_alive) {
    const std::optional<CacheEntry> found = ctx.cache.get(cache_key);
    if (!found.has_value()) {
        return false;
    }
    if (!cache_entry_fresh(found.value(), meta, ctx.config.cache_ttl_sec())) {
        return false;
    }
    const std::string headers =
        build_response_headers(StatusCode::kOk, mime_type, meta.size, keep_alive, &meta);
    if (!send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(), headers.size())
             .ok()) {
        return false;
    }
    return send_bytes_body(client, ctx, found.value().body);
}

bool send_get_body(Fd& client, ServeContext& ctx, const Request& request, OpenedFile& file,
                   const FileMeta& meta) {
    const std::string cache_key = file.rel_path;
    const std::size_t max_cache_bytes = ctx.config.cache_max_file_kb() * 1024;
    const std::string mime = mime_for_path(request.target_path);
    const bool cacheable = ctx.config.cache_enabled() && meta.size <= max_cache_bytes;
    if (cacheable && try_cache_hit(client, ctx, cache_key, mime, meta, request.keep_alive)) {
        return true;
    }
    if (cacheable) {
        std::string body;
        if (read_file_to_string(file.fd, meta.size, &body)) {
            CacheEntry entry{};
            entry.body = body;
            entry.last_modified = meta.last_modified;
            entry.etag = meta.etag;
            entry.stored_at = std::time(nullptr);
            ctx.cache.put(cache_key, std::move(entry));
            const std::string headers =
                build_response_headers(StatusCode::kOk, mime, meta.size, request.keep_alive, &meta);
            if (!send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(),
                          headers.size())
                     .ok()) {
                return false;
            }
            return send_bytes_body(client, ctx, body);
        }
    }
    const std::string headers = build_response_headers(
        StatusCode::kOk, mime_for_path(request.target_path), meta.size, request.keep_alive, &meta);
    if (!send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(), headers.size())
             .ok()) {
        return false;
    }
    return send_file_body(client, file.fd, meta.size);
}

bool handle_parsed(Fd& client, ServeContext& ctx, const Request& request) {
    OpenResult opened = ctx.resolver.open_path(request.target_path);
    if (!opened.ok()) {
        return send_error(client, ctx, map_path_error(opened.error()), false);
    }
    OpenedFile file = std::move(opened).take_value();
    const FileMeta meta = meta_from_opened(file);
    if (client_cache_fresh(request, meta)) {
        const std::string headers = build_not_modified_headers(request.keep_alive, meta);
        return send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(),
                        headers.size())
            .ok();
    }
    if (request.method == Method::kHead) {
        const std::string headers =
            build_response_headers(StatusCode::kOk, mime_for_path(request.target_path), meta.size,
                                   request.keep_alive, &meta);
        return send_all(client, ctx.clock, ctx.config.write_timeout(), headers.data(),
                        headers.size())
            .ok();
    }
    return send_get_body(client, ctx, request, file, meta);
}

}  // namespace

void serve_connection(Fd client, ServeContext& ctx) {
    ActiveConnectionRelease release(ctx);
    set_socket_timeouts(client, ctx.config.read_timeout(), ctx.config.write_timeout());
    bool keep_going = true;
    while (keep_going && !ctx.shutdown.stop_requested()) {
        std::string raw;
        const IoVoidResult read = read_request(client, ctx.clock, ctx.config.read_timeout(), &raw);
        if (!read.ok()) {
            break;
        }
        const ParseResult parsed = parse_request(raw);
        if (!parsed.ok()) {
            const StatusCode code = status_for_parse_error(parsed.error());
            send_error(client, ctx, code, false);
            break;
        }
        const Request& request = parsed.value();
        keep_going = request.keep_alive;
        if (!handle_parsed(client, ctx, request)) {
            break;
        }
    }
}

}  // namespace osweb