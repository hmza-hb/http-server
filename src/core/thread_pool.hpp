#pragma once

#include <cstddef>
#include <functional>
#include <thread>
#include <vector>

#include "common/bounded_queue.hpp"
#include "common/result.hpp"
#include "core/serve_context.hpp"

namespace osweb {

enum class PoolError {
    kStart,
};

class ThreadPool {
public:
    ThreadPool(std::size_t workers, std::size_t queue_capacity, ServeContext& ctx);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    Result<void, PoolError> start();
    bool try_submit(Fd& client);
    void shutdown();

private:
    void worker_loop();

    std::size_t workers_;
    ServeContext& ctx_;
    BoundedQueue<Fd> jobs_;
    std::vector<std::thread> threads_;
    bool running_ = false;
};

}  // namespace osweb