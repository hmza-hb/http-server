#include "common/clock.hpp"

namespace osweb {

std::chrono::steady_clock::time_point SystemClock::now() const {
    return std::chrono::steady_clock::now();
}

FakeClock::FakeClock(std::chrono::steady_clock::time_point start) : now_(start) {}

std::chrono::steady_clock::time_point FakeClock::now() const {
    return now_;
}

void FakeClock::advance(std::chrono::milliseconds step) {
    now_ += step;
}

}  // namespace osweb
