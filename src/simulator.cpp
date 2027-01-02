#include "simulator.hpp"
#include "scheduler.hpp"

#include <algorithm>

namespace {

bool event_comes_before(const Event& left, const Event& right) {
    // Earlier events come first.
    if (left.time_ms != right.time_ms) {
        return left.time_ms < right.time_ms;
    }

    // At the same time, finish existing work before starting new work.
    if (left.type != right.type) {
        return left.type == EventType::Completed;
    }

    // Break remaining ties by worker ID, then job ID.
    if (left.worker_id != right.worker_id) {
        return left.worker_id < right.worker_id;
    }

    return left.job_id < right.job_id;
}

} // namespace

bool Simulator::advance_to(int target_ms, Scheduler& scheduler,
                           const std::vector<Assignment>& assignments) {
    if (!clock_.advance_to(target_ms)) {
        return false;
    }

    std::vector<Event> pending;
    for (const Assignment& assignment : assignments) {
        const Job* job = scheduler.find_job(assignment.job_id);
        if (job == nullptr) {
            continue;
        }

        if (job->state == JobState::Scheduled &&
            assignment.start_ms <= target_ms) {
            pending.push_back(Event{
                .type = EventType::Started,
                .time_ms = assignment.start_ms,
                .job_id = job->id,
                .worker_id = assignment.worker_id
            });
        }

        if ((job->state == JobState::Scheduled ||
             job->state == JobState::Running) &&
            assignment.finish_ms <= target_ms) {
            pending.push_back(Event{
                .type = EventType::Completed,
                .time_ms = assignment.finish_ms,
                .job_id = job->id,
                .worker_id = assignment.worker_id
            });
        }
    }

    std::sort(pending.begin(), pending.end(), event_comes_before);

    for (const Event& event : pending) {
        Job* job = scheduler.find_job(event.job_id);

        if (event.type == EventType::Started) {
            if (job->state == JobState::Scheduled) {
                job->state = JobState::Running;
                events_.push_back(event);
            }
        } else if (event.type == EventType::Completed) {
            if (job->state == JobState::Running) {
                job->state = JobState::Completed;
                events_.push_back(event);
            }
        }
    }

    return true;
}

int Simulator::now_ms() const {
    return clock_.now_ms();
}

const std::vector<Event>& Simulator::events() const {
    return events_;
}
