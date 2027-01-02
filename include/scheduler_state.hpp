#pragma once

#include "job.hpp"

#include <cstddef>
#include <unordered_map>
#include <vector>

class SchedulerState {
public:
    bool submit(Job job) {
        if (job_index_.contains(job.id)) {
            return false;
        }

        const std::size_t index = jobs_.size();
        jobs_.push_back(job);
        job_index_.emplace(job.id, index);
        return true;
    }

    Job* find_job(int id) {
        const auto it = job_index_.find(id);

        if (it == job_index_.end()) {
            return nullptr;
        }

        return &jobs_[it->second];
    }

private:
    std::vector<Job> jobs_;
    std::unordered_map<int, std::size_t> job_index_;
};
