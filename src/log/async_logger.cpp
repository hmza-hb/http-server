#include "log/async_logger.hpp"

#include <chrono>
#include <ctime>
#include <iostream>
#include <sstream>

#include "common/limits.hpp"

namespace osweb {

AsyncLogger::AsyncLogger(std::string path) : path_(std::move(path)) {
    if (path_ == "-") {
        stream_ = &std::cerr;
    } else {
        file_.open(path_, std::ios::app);
        stream_ = &file_;
    }
    running_ = true;
    writer_ = std::thread([this]() { run_writer(); });
}

AsyncLogger::~AsyncLogger() {
    shutdown();
}

void AsyncLogger::info(const std::string& message) {
    if (!running_) {
        return;
    }
    queue_.push(message);
}

void AsyncLogger::shutdown() {
    if (!running_) {
        return;
    }
    running_ = false;
    queue_.close();
    if (writer_.joinable()) {
        writer_.join();
    }
}

void AsyncLogger::run_writer() {
    while (true) {
        const Result<std::string, QueueError> line = queue_.pop();
        if (!line.ok()) {
            return;
        }
        write_line(line.value());
    }
}

void AsyncLogger::write_line(const std::string& line) {
    if (stream_ == nullptr) {
        return;
    }
    const std::time_t now = std::time(nullptr);
    (*stream_) << std::asctime(std::localtime(&now)) << ' ' << line << '\n';
}

}  // namespace osweb