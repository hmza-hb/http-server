#pragma once

#include <chrono>

namespace osweb {

class Clock {
public:
    virtual ~Clock() = default;

    virtual std::chrono::steady_clock::time_point now() const = 0;

    Clock(const Clock&) = delete;
    Clock& operator=(const Clock&) = delete;
    Clock(Clock&&) = delete;
    Clock& operator=(Clock&&) = delete;

protected:
    Clock() = default;
};

class SystemClock final : public Clock {
public:
    std::chrono::steady_clock::time_point now() const override;
};

class FakeClock final : public Clock {
public:
    explicit FakeClock(std::chrono::steady_clock::time_point start);

    std::chrono::steady_clock::time_point now() const override;
    void advance(std::chrono::milliseconds step);

private:
    std::chrono::steady_clock::time_point now_;
};

}  // namespace osweb
