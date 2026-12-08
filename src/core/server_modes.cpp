#include "core/server_modes.hpp"

#include <poll.h>
#include <unistd.h>

#include <atomic>
#include <thread>

#include "cache/lru_cache.hpp"
#include "config.hpp"
#include "core/scheduler_policy.hpp"
#include "core/serve_connection.hpp"
#include "core/serve_context.hpp"
#include "core/thread_pool.hpp"
#include "fs/path_resolver.hpp"
#include "http/status.hpp"
#include "log/async_logger.hpp"
#include "net/listener.hpp"

namespace osweb {
namespace {

Result<void, RunError> make_epoll_error() {
    return Result<void, RunError>::failure(RunError::kEpoll);
}

void drain_wake_fd(int wake_fd) {
    pollfd pfd{};
    pfd.fd = wake_fd;
    pfd.events = POLLIN;
    poll(&pfd, 1, 0);
    std::uint64_t value = 0;
    if (wake_fd >= 0) {
        const ssize_t nbytes = read(wake_fd, &value, sizeof(value));
        if (nbytes < 0) {
            return;
        }
    }
}

bool wait_for_accept(Listener& listener, ShutdownSignal& shutdown, int* listener_revents) {
    pollfd fds[2];
    fds[0].fd = listener.fd();
    fds[0].events = POLLIN;
    fds[1].fd = shutdown.wake_fd();
    fds[1].events = POLLIN;
    const int ready = poll(fds, 2, 500);
    if (ready < 0) {
        return false;
    }
    if (fds[1].revents & POLLIN) {
        drain_wake_fd(shutdown.wake_fd());
        return false;
    }
    *listener_revents = fds[0].revents;
    return true;
}

Result<PathResolver, RunError> open_resolver(const Config& config) {
    auto resolver = PathResolver::create(config.root());
    if (!resolver.ok()) {
        return Result<PathResolver, RunError>::failure(RunError::kSetup);
    }
    return Result<PathResolver, RunError>::success(std::move(resolver).take_value());
}

ShardedLruCache make_cache(const Config& config) {
    const std::size_t entries = cache_entries_for_config(config);
    return ShardedLruCache(config.cache_shards(), entries);
}

bool handoff_to_pool(Fd& client, ServeContext& ctx, ThreadPool& pool,
                     std::atomic<std::size_t>& active) {
    const std::size_t prev = active.fetch_add(1);
    if (prev >= ctx.config.max_connections()) {
        active.fetch_sub(1);
        send_http_error(client, ctx, StatusCode::kServiceUnavailable);
        return false;
    }
    if (!pool.try_submit(client)) {
        active.fetch_sub(1);
        send_http_error(client, ctx, StatusCode::kServiceUnavailable);
        return false;
    }
    return true;
}

void run_detached_connection(Config config, Clock& clock, ShutdownSignal& shutdown, Fd client) {
    auto resolver = open_resolver(config);
    if (!resolver.ok()) {
        return;
    }
    PathResolver path_resolver = std::move(resolver).take_value();
    ShardedLruCache cache = make_cache(config);
    AsyncLogger logger(config.log_path());
    ServeContext ctx{config, path_resolver, cache, clock, logger, shutdown};
    serve_connection(std::move(client), ctx);
    logger.shutdown();
}

}  // namespace

Result<void, RunError> run_single(const Config& config, Clock& clock, ShutdownSignal& shutdown,
                                  Listener& listener) {
    auto resolver = open_resolver(config);
    if (!resolver.ok()) {
        return Result<void, RunError>::failure(RunError::kSetup);
    }
    PathResolver path_resolver = std::move(resolver).take_value();
    ShardedLruCache cache = make_cache(config);
    AsyncLogger logger(config.log_path());
    ServeContext ctx{config, path_resolver, cache, clock, logger, shutdown};
    while (!shutdown.stop_requested()) {
        int revents = 0;
        if (!wait_for_accept(listener, shutdown, &revents)) {
            break;
        }
        if (revents & POLLIN) {
            Fd client = listener.accept_client();
            if (client) {
                serve_connection(std::move(client), ctx);
            }
        }
    }
    logger.shutdown();
    return Result<void, RunError>::success();
}

Result<void, RunError> run_pool(const Config& config, Clock& clock, ShutdownSignal& shutdown,
                                Listener& listener) {
    auto resolver = open_resolver(config);
    if (!resolver.ok()) {
        return Result<void, RunError>::failure(RunError::kSetup);
    }
    PathResolver path_resolver = std::move(resolver).take_value();
    ShardedLruCache cache = make_cache(config);
    AsyncLogger logger(config.log_path());
    std::atomic<std::size_t> active_connections{0};
    ServeContext ctx{config, path_resolver, cache, clock, logger, shutdown, &active_connections};
    ThreadPool pool(config.thread_count(), config.queue_capacity(), ctx);
    pool.start();
    while (!shutdown.stop_requested()) {
        int revents = 0;
        if (!wait_for_accept(listener, shutdown, &revents)) {
            break;
        }
        if (revents & POLLIN) {
            Fd client = listener.accept_client();
            if (client) {
                handoff_to_pool(client, ctx, pool, active_connections);
            }
        }
    }
    pool.shutdown();
    logger.shutdown();
    return Result<void, RunError>::success();
}

Result<void, RunError> run_thread_per_connection(const Config& config, Clock& clock,
                                                 ShutdownSignal& shutdown, Listener& listener) {
    while (!shutdown.stop_requested()) {
        int revents = 0;
        if (!wait_for_accept(listener, shutdown, &revents)) {
            break;
        }
        if (revents & POLLIN) {
            Fd client = listener.accept_client();
            if (!client) {
                continue;
            }
            std::thread worker(run_detached_connection, config, std::ref(clock), std::ref(shutdown),
                               std::move(client));
            worker.detach();
        }
    }
    return Result<void, RunError>::success();
}

Result<void, RunError> run_staged(const Config& config, Clock& clock, ShutdownSignal& shutdown,
                                  Listener& listener) {
    auto resolver = open_resolver(config);
    if (!resolver.ok()) {
        return Result<void, RunError>::failure(RunError::kSetup);
    }
    PathResolver path_resolver = std::move(resolver).take_value();
    ShardedLruCache cache = make_cache(config);
    AsyncLogger logger(config.log_path());
    ServeContext ctx{config, path_resolver, cache, clock, logger, shutdown};
    SchedulerPolicy policy(config.scheduler());
    std::uint64_t tick = 0;
    while (!shutdown.stop_requested()) {
        int revents = 0;
        if (!wait_for_accept(listener, shutdown, &revents)) {
            break;
        }
        if (revents & POLLIN) {
            Fd client = listener.accept_client();
            if (!client) {
                continue;
            }
            SchedWork work{};
            work.client_fd = client.release();
            work.job_size = 1;
            work.arrival_tick = tick++;
            policy.enqueue(work);
        }
        if (!policy.empty()) {
            const SchedWork next = policy.pop_next(tick);
            Fd client(next.client_fd);
            serve_connection(std::move(client), ctx);
        }
    }
    logger.shutdown();
    return Result<void, RunError>::success();
}

Result<void, RunError> run_server(const Config& config, Clock& clock, ShutdownSignal& shutdown) {
    if (config.mode() == ServerMode::kEpoll) {
        return make_epoll_error();
    }
    auto listener = Listener::bind_listen(config.bind_address(), config.port());
    if (!listener.ok()) {
        return Result<void, RunError>::failure(RunError::kBind);
    }
    Listener bound = std::move(listener).take_value();
    if (config.mode() == ServerMode::kStaged) {
        return run_staged(config, clock, shutdown, bound);
    }
    if (config.mode() == ServerMode::kPool) {
        return run_pool(config, clock, shutdown, bound);
    }
    if (config.mode() == ServerMode::kThreadPerConnection) {
        return run_thread_per_connection(config, clock, shutdown, bound);
    }
    return run_single(config, clock, shutdown, bound);
}

}  // namespace osweb