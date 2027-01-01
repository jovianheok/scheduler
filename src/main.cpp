#include <iostream>
#include <algorithm>
#include <vector>

#include "job.hpp"
#include "worker.hpp"
#include "assignment.hpp"
#include "scheduler.hpp"
#include "manual_clock.hpp"
#include "executor.hpp"


int main() {
    Worker worker{.id = 1, .available_ms = 4};
    std::vector<Assignment> assignments;

    std::vector<Job> jobs{
        {.id = 1, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 12},
        {.id = 2, .arrival_ms = 8, .duration_ms = 3, .deadline_ms = 16},
        {.id = 3, .arrival_ms = 9, .duration_ms = 2, .deadline_ms = 16},
        {.id = 4, .arrival_ms = 10, .duration_ms = 1, .deadline_ms = 16},
        {.id = 5, .arrival_ms = 10, .duration_ms = -2, .deadline_ms = 20},
        {.id = 6, .arrival_ms = 10, .duration_ms = 1, .deadline_ms = 20}
    };

    ManualClock clock{};
    std::cout << "Simulation time: 0ms\n";

    for (Job& job : jobs) {
        try_assign(job, worker, assignments, clock.now_ms());
    }
    
    std::cout << "Accepted assignments: "
          << assignments.size() << '\n';
    
    std::cout << "Assignment history:\n";

    for (const Assignment& assignment : assignments) {
    std::cout << "Job " << assignment.job_id
              << " -> worker " << assignment.worker_id
              << ": [" << assignment.start_ms
              << ", " << assignment.finish_ms << ") ms\n";
    }

    std::vector<Event> events;

    if (!clock.advance_to(20)) {
        std::cout << "Cannot move time backward\n";
        return 1;
    }

    advance_jobs(jobs, assignments, clock.now_ms(), events);

    std::cout << "Simulation time: " << clock.now_ms() << " ms\n";
    std::cout << "Execution events: " << events.size() << '\n';

    for (const Event& event : events) {
        std::cout << "Time " << event.time_ms
                << " ms: job " << event.job_id;

        if (event.type == EventType::Started) {
            std::cout << " started";
        } else {
            std::cout << " completed";
        }

        std::cout << " on worker " << event.worker_id << '\n';
    }
    return 0;

}
