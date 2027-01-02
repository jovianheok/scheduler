#include <iostream>
#include <algorithm>
#include <vector>

#include "job.hpp"
#include "worker.hpp"
#include "assignment.hpp"
#include "scheduler.hpp"
#include "simulator.hpp"


int main() {
    Scheduler scheduler;
    Worker worker{.id = 1, .available_ms = 4};

    const std::vector<Job> jobs{
        {.id = 1, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 12},
        {.id = 2, .arrival_ms = 8, .duration_ms = 3, .deadline_ms = 16},
        {.id = 3, .arrival_ms = 9, .duration_ms = 2, .deadline_ms = 16},
        {.id = 4, .arrival_ms = 10, .duration_ms = 1, .deadline_ms = 16},
        {.id = 5, .arrival_ms = 10, .duration_ms = -2, .deadline_ms = 20},
        {.id = 6, .arrival_ms = 10, .duration_ms = 1, .deadline_ms = 20}
    };

    Simulator simulator;
    std::cout << "Simulation time: 0ms\n";

    for (const Job& job : jobs) {
        if (!scheduler.submit(job)) {
            std::cout << "Duplicate job ID: " << job.id << '\n';
            return 1;
        }
    }

    for (const Job& input : jobs) {
        Job* job = scheduler.find_job(input.id);
        scheduler.try_assign(*job, worker, simulator.now_ms());
    }

    std::vector<Assignment> assignments = scheduler.assignments();

    std::cout << "Accepted assignments: "
          << assignments.size() << '\n';
    
    std::cout << "Assignment history:\n";

    for (const Assignment& assignment : assignments) {
    std::cout << "Job " << assignment.job_id
              << " -> worker " << assignment.worker_id
              << ": [" << assignment.start_ms
              << ", " << assignment.finish_ms << ") ms\n";
    }

    if (!simulator.advance_to(20, scheduler, assignments)) {
        std::cout << "Cannot move time backward\n";
        return 1;
    }

    std::cout << "Simulation time: " << simulator.now_ms() << " ms\n";
    std::cout << "Execution events: " << simulator.events().size() << '\n';

    for (const Event& event : simulator.events()) {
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
