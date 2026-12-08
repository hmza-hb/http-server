#pragma once

#include <pthread.h>

#include <atomic>

#include "common/fd.hpp"
#include "common/result.hpp"

namespace osweb {

enum class ShutdownError {
    kSyscall,
};

class ShutdownSignal {
public:
    ShutdownSignal();
    ~ShutdownSignal();

    ShutdownSignal(const ShutdownSignal&) = delete;
    ShutdownSignal& operator=(const ShutdownSignal&) = delete;

    Result<void, ShutdownError> start();
    void request_stop();
    bool stop_requested() const;
    int wake_fd() const;
    void join();

private:
    static void* signal_thread_main(void* self);

    void run_signal_thread();

    Fd wake_fd_;
    std::atomic<bool> stop_{false};
    pthread_t thread_{};
    bool thread_started_ = false;
};

}  // namespace osweb