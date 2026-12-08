#include "core/shutdown.hpp"

#include <poll.h>

#include <csignal>

#include "common/limits.hpp"
#include "platform/eventfd_ops.hpp"

namespace osweb {

ShutdownSignal::ShutdownSignal() : wake_fd_(kInvalidFd) {}

ShutdownSignal::~ShutdownSignal() {
    join();
}

Result<void, ShutdownError> ShutdownSignal::start() {
    EventfdResult created = create_eventfd();
    if (!created.ok()) {
        return Result<void, ShutdownError>::failure(ShutdownError::kSyscall);
    }
    wake_fd_ = created.take_value();
    const int rc = pthread_create(&thread_, nullptr, signal_thread_main, this);
    if (rc != 0) {
        return Result<void, ShutdownError>::failure(ShutdownError::kSyscall);
    }
    thread_started_ = true;
    return Result<void, ShutdownError>::success();
}

void ShutdownSignal::request_stop() {
    stop_.store(true);
    write_eventfd(wake_fd_, 1);
}

bool ShutdownSignal::stop_requested() const {
    return stop_.load();
}

int ShutdownSignal::wake_fd() const {
    return wake_fd_.get();
}

void ShutdownSignal::join() {
    if (!thread_started_) {
        return;
    }
    pthread_join(thread_, nullptr);
    thread_started_ = false;
}

void* ShutdownSignal::signal_thread_main(void* self) {
    static_cast<ShutdownSignal*>(self)->run_signal_thread();
    return nullptr;
}

void ShutdownSignal::run_signal_thread() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &mask, nullptr);
    while (!stop_requested()) {
        int caught = 0;
        const int rc = sigwait(&mask, &caught);
        if (rc != 0) {
            continue;
        }
        if (caught == SIGINT || caught == SIGTERM) {
            request_stop();
            break;
        }
    }
}

}  // namespace osweb