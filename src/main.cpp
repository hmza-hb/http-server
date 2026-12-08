#include <pthread.h>

#include <csignal>
#include <iostream>

#include "common/clock.hpp"
#include "config.hpp"
#include "core/server_modes.hpp"
#include "core/shutdown.hpp"

namespace osweb {
namespace {

int run_osweb(int argc, char** argv) {
    const Result<Config, ConfigError> parsed = Config::parse(argc, argv);
    if (!parsed.ok()) {
        if (parsed.error() == ConfigError::kUsage) {
            return 0;
        }
        return 2;
    }
    const Config& config = parsed.value();
    std::cerr << "listening http://" << config.bind_address() << ':' << config.port()
              << "  root=" << config.root() << '\n';
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &mask, nullptr);
    struct sigaction pipe_action{};
    pipe_action.sa_handler = SIG_IGN;
    sigemptyset(&pipe_action.sa_mask);
    sigaction(SIGPIPE, &pipe_action, nullptr);
    SystemClock clock;
    ShutdownSignal shutdown_signal;
    const Result<void, ShutdownError> started = shutdown_signal.start();
    if (!started.ok()) {
        return 1;
    }
    const Result<void, RunError> ran = run_server(config, clock, shutdown_signal);
    shutdown_signal.join();
    if (!ran.ok()) {
        return 1;
    }
    return 0;
}

}  // namespace
}  // namespace osweb

int main(int argc, char** argv) {
    try {
        return osweb::run_osweb(argc, argv);
    } catch (...) {
        return 1;
    }
}