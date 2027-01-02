#include "scheduler.hpp"

#include <algorithm>
#include <iostream>

bool can_finish(const Job& job, int start_ms) {
    return start_ms >= job.arrival_ms && start_ms + job.duration_ms <= job.deadline_ms;
}

void Scheduler::try_assign(Job& job, Worker& worker, int now_ms) {
    if (job.state != JobState::Queued) {
        std::cout << "Job " << job.id
                << " skipped: job is not queued\n";
        return;
    }

    if (job.duration_ms <= 0) {
        job.state = JobState::Rejected;
        std::cout << "Job " << job.id
                << " rejected: duration must be positive\n";
        return;
    }

    const int start_ms = std::max({worker.available_ms, job.arrival_ms, now_ms});

    if (can_finish(job, start_ms)) {
        const Assignment assignment{
            .job_id = job.id,
            .worker_id = worker.id,
            .start_ms = start_ms,
            .finish_ms = start_ms + job.duration_ms
        };
        job.state = JobState::Scheduled;

        assignments_.push_back(assignment);
        worker.available_ms = assignment.finish_ms;

        std::cout << "Worker " << assignment.worker_id
                  << " assigned job " << assignment.job_id
                  << " from " << assignment.start_ms
                  << " to " << assignment.finish_ms << " ms\n";
    } else {
        job.state = JobState::Rejected;
        std::cout << "Job " << job.id << " rejected\n";
    }
}

bool Scheduler::submit(Job job) {
    if (job_index_.contains(job.id)) {
        return false;
    }

    const std::size_t index = jobs_.size();
    jobs_.push_back(job);
    job_index_.emplace(job.id, index);
    return true;
}

Job* Scheduler::find_job(int id) {
    const auto it = job_index_.find(id);

    if (it == job_index_.end()) {
        return nullptr;
    }

    return &jobs_[it->second];
}

const std::vector<Assignment>& Scheduler::assignments() const {
    return assignments_;
}
