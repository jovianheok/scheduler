#pragma once

#include <cstddef>
#include <unordered_map>
#include <vector>
#include "job.hpp"
#include "worker.hpp"
#include "assignment.hpp"

bool can_finish(const Job& job, int start_ms);

class Scheduler {
public:
    void try_assign(Job& job, Worker& worker, int now_ms);

    bool submit(Job job);
    Job* find_job(int id);
    const std::vector<Assignment>& assignments() const;

private:
    std::vector<Job> jobs_;
    std::unordered_map<int, std::size_t> job_index_;
    std::vector<Assignment> assignments_;
};
