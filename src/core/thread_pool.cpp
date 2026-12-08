#include "core/thread_pool.hpp"

#include "core/serve_connection.hpp"

namespace osweb {

ThreadPool::ThreadPool(std::size_t workers, std::size_t queue_capacity, ServeContext& ctx)
    : workers_(workers), ctx_(ctx), jobs_(queue_capacity) {}

ThreadPool::~ThreadPool() {
    shutdown();
}

Result<void, PoolError> ThreadPool::start() {
    running_ = true;
    threads_.reserve(workers_);
    for (std::size_t i = 0; i < workers_; ++i) {
        threads_.emplace_back([this]() { worker_loop(); });
    }
    return Result<void, PoolError>::success();
}

bool ThreadPool::try_submit(Fd& client) {
    if (!running_) {
        return false;
    }
    return jobs_.try_push(client).ok();
}

void ThreadPool::shutdown() {
    if (!running_) {
        return;
    }
    running_ = false;
    jobs_.close();
    for (std::thread& thread : threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    threads_.clear();
}

void ThreadPool::worker_loop() {
    while (true) {
        Result<Fd, QueueError> job = jobs_.pop();
        if (!job.ok()) {
            return;
        }
        serve_connection(std::move(job).take_value(), ctx_);
    }
}

}  // namespace osweb