#pragma once

#include <cstdint>
#include <vector>

namespace osweb {

enum class SchedulerKind {
    kFcfs,
    kSjf,
    kPriority,
};

struct SchedWork {
    int client_fd = -1;
    std::uint64_t job_size = 1;
    int priority = 0;
    std::uint64_t arrival_tick = 0;
};

class SchedulerPolicy {
public:
    explicit SchedulerPolicy(SchedulerKind kind);

    void enqueue(SchedWork work);
    bool empty() const;
    SchedWork pop_next(std::uint64_t now_tick);

private:
    void apply_aging(std::uint64_t now_tick);

    SchedulerKind kind_;
    std::vector<SchedWork> pending_;
    std::uint64_t last_aging_tick_ = 0;
};

}  // namespace osweb