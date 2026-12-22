#include <iostream>
#include <algorithm>
#include <vector>
#include "job.hpp"
#include "worker.hpp"
#include "assignment.hpp"

bool can_finish(const Job& job, int start_ms) {
    return start_ms >= job.arrival_ms && start_ms + job.duration_ms <= job.deadline_ms;
}

void try_assign(const Job& job, Worker& worker, 
    std::vector<Assignment>& assignments) {
    if (job.duration_ms <= 0) {
        std::cout << "Job " << job.id
                << " rejected: duration must be positive\n";
        return;
    }

    const int start_ms = std::max(worker.available_ms, job.arrival_ms);

    if (can_finish(job, start_ms)) {
        const Assignment assignment{
            .job_id = job.id,
            .worker_id = worker.id,
            .start_ms = start_ms,
            .finish_ms = start_ms + job.duration_ms
        };
        assignments.push_back(assignment);
        worker.available_ms = assignment.finish_ms;

        std::cout << "Worker " << assignment.worker_id
                  << " assigned job " << assignment.job_id
                  << " from " << assignment.start_ms
                  << " to " << assignment.finish_ms << " ms\n";
    } else {
        std::cout << "Job " << job.id << " rejected\n";
    }
}

int main() {
    const std::vector<Job> jobs{
        {.id = 1, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 12},
        {.id = 2, .arrival_ms = 8, .duration_ms = 3, .deadline_ms = 16},
        {.id = 3, .arrival_ms = 9, .duration_ms = 2, .deadline_ms = 16},
        {.id = 4, .arrival_ms = 10, .duration_ms = 1, .deadline_ms = 16},
        {.id = 5, .arrival_ms = 10, .duration_ms = -2, .deadline_ms = 20},
        {.id = 6, .arrival_ms = 10, .duration_ms = 1, .deadline_ms = 20}
    };

    Worker worker{.id = 1, .available_ms = 4};

    std::vector<Assignment> assignments;

    std::cout << "Simulation time: 0ms\n";

    for (const Job& job : jobs) {
        try_assign(job, worker, assignments);
    }
    
    std::cout << "Accepted assignments: "
          << assignments.size() << '\n';
          
    return 0;

}
