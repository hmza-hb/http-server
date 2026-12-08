#include "core/scheduler_policy.hpp"

#include <algorithm>

namespace osweb {
namespace {

constexpr std::uint64_t kAgingIntervalTicks = 100;

bool fcfs_order(const SchedWork& left, const SchedWork& right) {
    return left.arrival_tick < right.arrival_tick;
}

bool sjf_order(const SchedWork& left, const SchedWork& right) {
    if (left.job_size != right.job_size) {
        return left.job_size < right.job_size;
    }
    return left.arrival_tick < right.arrival_tick;
}

bool priority_order(const SchedWork& left, const SchedWork& right) {
    if (left.priority != right.priority) {
        return left.priority > right.priority;
    }
    return left.arrival_tick < right.arrival_tick;
}

}  // namespace

SchedulerPolicy::SchedulerPolicy(SchedulerKind kind) : kind_(kind) {}

void SchedulerPolicy::enqueue(SchedWork work) {
    pending_.push_back(work);
}

bool SchedulerPolicy::empty() const {
    return pending_.empty();
}

void SchedulerPolicy::apply_aging(std::uint64_t now_tick) {
    if (now_tick < last_aging_tick_ + kAgingIntervalTicks) {
        return;
    }
    last_aging_tick_ = now_tick;
    for (SchedWork& work : pending_) {
        work.priority += 1;
    }
}

SchedWork SchedulerPolicy::pop_next(std::uint64_t now_tick) {
    apply_aging(now_tick);
    if (kind_ == SchedulerKind::kFcfs) {
        const auto best = std::min_element(pending_.begin(), pending_.end(), fcfs_order);
        SchedWork picked = *best;
        pending_.erase(best);
        return picked;
    }
    if (kind_ == SchedulerKind::kSjf) {
        const auto best = std::min_element(pending_.begin(), pending_.end(), sjf_order);
        SchedWork picked = *best;
        pending_.erase(best);
        return picked;
    }
    const auto best = std::min_element(pending_.begin(), pending_.end(), priority_order);
    SchedWork picked = *best;
    pending_.erase(best);
    return picked;
}

}  // namespace osweb