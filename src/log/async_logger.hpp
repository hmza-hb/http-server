#pragma once

#include <fstream>
#include <string>
#include <thread>

#include "common/bounded_queue.hpp"
#include "common/limits.hpp"
#include "common/result.hpp"

namespace osweb {

enum class LogError {
    kIo,
};

class AsyncLogger {
public:
    explicit AsyncLogger(std::string path);
    ~AsyncLogger();

    AsyncLogger(const AsyncLogger&) = delete;
    AsyncLogger& operator=(const AsyncLogger&) = delete;

    void info(const std::string& message);
    void shutdown();

private:
    void run_writer();
    void write_line(const std::string& line);

    std::string path_;
    BoundedQueue<std::string> queue_{kLogQueueCapacity};
    std::thread writer_;
    bool running_ = false;
    std::ostream* stream_ = nullptr;
    std::ofstream file_;
};

}  // namespace osweb