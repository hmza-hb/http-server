#include "config.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace osweb {
namespace {

void print_usage() {
    std::cerr << "Usage: osweb [options]\n"
              << "  --bind ADDR        Bind address (default 127.0.0.1)\n"
              << "  --port N           TCP port (default 8080)\n"
              << "  --root PATH        Document root (default www)\n"
              << "  --mode MODE        single|thread|pool|staged|epoll (default pool)\n"
              << "  --threads N        Worker threads for pool/staged\n"
              << "  --queue N          Bounded work queue capacity\n"
              << "  --allow-public     Allow binding outside loopback\n"
              << "  --cache-mb N       Total cache budget in MiB (0 disables)\n"
              << "  --cache-max-file-kb N  Max file size to cache\n"
              << "  --cache-ttl N      Cache entry TTL in seconds\n"
              << "  --help             Show help\n"
              << "  --version          Print version and exit\n";
}

bool parse_mode(const std::string& text, ServerMode* out) {
    if (text == "single") {
        *out = ServerMode::kSingle;
        return true;
    }
    if (text == "thread") {
        *out = ServerMode::kThreadPerConnection;
        return true;
    }
    if (text == "pool") {
        *out = ServerMode::kPool;
        return true;
    }
    if (text == "staged") {
        *out = ServerMode::kStaged;
        return true;
    }
    if (text == "epoll") {
        *out = ServerMode::kEpoll;
        return true;
    }
    return false;
}

bool is_loopback_bind(const std::string& bind) {
    return bind == "127.0.0.1" || bind == "localhost" || bind == "::1";
}

std::size_t parse_size(const char* text) {
    return static_cast<std::size_t>(std::strtoul(text, nullptr, 10));
}

int parse_int(const char* text) {
    return static_cast<int>(std::strtol(text, nullptr, 10));
}

}  // namespace

bool Config::apply_cli_flag(const std::string& arg, int argc, char** argv, int* index) {
    if (arg == "--allow-public") {
        allow_public_ = true;
        return true;
    }
    if (arg == "--bind" && *index + 1 < argc) {
        bind_ = argv[++*index];
        return true;
    }
    if (arg == "--port" && *index + 1 < argc) {
        port_ = parse_int(argv[++*index]);
        return true;
    }
    if (arg == "--root" && *index + 1 < argc) {
        root_ = argv[++*index];
        return true;
    }
    if (arg == "--mode" && *index + 1 < argc) {
        ServerMode mode = ServerMode::kPool;
        if (!parse_mode(argv[++*index], &mode)) {
            return false;
        }
        mode_ = mode;
        return true;
    }
    if (arg == "--threads" && *index + 1 < argc) {
        thread_count_ = parse_size(argv[++*index]);
        return true;
    }
    if ((arg == "--queue" || arg == "--queue-capacity") && *index + 1 < argc) {
        queue_capacity_ = parse_size(argv[++*index]);
        return true;
    }
    if (arg == "--cache-mb" && *index + 1 < argc) {
        cache_mb_ = parse_size(argv[++*index]);
        return true;
    }
    if (arg == "--cache-max-file-kb" && *index + 1 < argc) {
        cache_max_file_kb_ = parse_size(argv[++*index]);
        return true;
    }
    if (arg == "--cache-ttl" && *index + 1 < argc) {
        cache_ttl_sec_ = parse_size(argv[++*index]);
        return true;
    }
    if (arg == "--log" && *index + 1 < argc) {
        log_path_ = argv[++*index];
        return true;
    }
    return false;
}

std::size_t cache_entries_for_config(const Config& config) {
    if (!config.cache_enabled() || config.cache_shards() == 0) {
        return 0;
    }
    const std::size_t per_file_kb = std::max<std::size_t>(config.cache_max_file_kb(), 1);
    const std::size_t total_entries = (config.cache_mb() * 1024) / per_file_kb;
    const std::size_t per_shard = total_entries / config.cache_shards();
    if (per_shard == 0) {
        return 1;
    }
    return per_shard;
}

Result<Config, ConfigError> Config::parse(int argc, char** argv) {
    Config cfg;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help") {
            print_usage();
            return Result<Config, ConfigError>::failure(ConfigError::kUsage);
        }
        if (arg == "--version") {
            std::cerr << "osweb " OSWEB_VERSION "\n";
            return Result<Config, ConfigError>::failure(ConfigError::kUsage);
        }
        if (!cfg.apply_cli_flag(arg, argc, argv, &i)) {
            return Result<Config, ConfigError>::failure(ConfigError::kInvalid);
        }
    }
    if (!cfg.allow_public_ && !is_loopback_bind(cfg.bind_)) {
        std::cerr << "Refusing non-loopback bind without --allow-public\n";
        return Result<Config, ConfigError>::failure(ConfigError::kBindDenied);
    }
    return Result<Config, ConfigError>::success(cfg);
}

const std::string& Config::bind_address() const {
    return bind_;
}

int Config::port() const {
    return port_;
}

const std::string& Config::root() const {
    return root_;
}

ServerMode Config::mode() const {
    return mode_;
}

std::size_t Config::thread_count() const {
    return thread_count_;
}

std::size_t Config::queue_capacity() const {
    return queue_capacity_;
}

std::size_t Config::max_connections() const {
    return max_connections_;
}

SchedulerKind Config::scheduler() const {
    return scheduler_;
}

std::size_t Config::cache_shards() const {
    return cache_shards_;
}

std::size_t Config::cache_entries_per_shard() const {
    return cache_entries_per_shard_;
}

std::size_t Config::cache_mb() const {
    return cache_mb_;
}

std::size_t Config::cache_max_file_kb() const {
    return cache_max_file_kb_;
}

std::size_t Config::cache_ttl_sec() const {
    return cache_ttl_sec_;
}

bool Config::cache_enabled() const {
    return cache_mb_ > 0;
}

const std::string& Config::log_path() const {
    return log_path_;
}

std::chrono::milliseconds Config::read_timeout() const {
    return read_timeout_;
}

std::chrono::milliseconds Config::write_timeout() const {
    return write_timeout_;
}

std::chrono::milliseconds Config::keep_alive_timeout() const {
    return keep_alive_timeout_;
}

}  // namespace osweb