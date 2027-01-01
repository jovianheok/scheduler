#include "scheduler.hpp"
#include "manual_clock.hpp"
#include "event.hpp"
#include "executor.hpp"

#include <cassert>
#include <iostream>

void test_can_finish() {
    const Job job{
        .id = 100,.arrival_ms = 3,.duration_ms = 5,.deadline_ms = 10
    };

    assert(!can_finish(job, 2));  // Starts before arrival
    assert(can_finish(job, 3));   // Finishes at 8
    assert(can_finish(job, 5));   // Finishes exactly at deadline
    assert(!can_finish(job, 6));  // Finishes too late
}

void test_rejection_preserves_worker() {
    Worker worker{.id = 1, .available_ms = 15};
    std::vector<Assignment> assignments;

    std::vector<Job> jobs {
        {.id = 100,.arrival_ms = 9,.duration_ms = 2,.deadline_ms = 16},
        {.id = 101,.arrival_ms = 9,.duration_ms = -2,.deadline_ms = 20},
        {.id = 102, .arrival_ms = 9,.duration_ms = 0,.deadline_ms = 20}
    };

    for (Job& job : jobs) {
        try_assign(job, worker, assignments, 0);
        assert(job.state == JobState::Rejected);
        assert(worker.available_ms == 15);
        assert(assignments.empty());
    }

}

void test_successful_assignment() {
    Worker worker{.id = 1, .available_ms = 4};
    std::vector<Assignment> assignments;

    Job job{
        .id = 200, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 12
    };

    try_assign(job, worker, assignments, 0);
    assert(job.state == JobState::Scheduled);

    assert(worker.available_ms == 12);
    assert(assignments.size() == 1);

    const Assignment& assignment = assignments.front();
    assert(assignment.job_id == 200);
    assert(assignment.worker_id == 1);
    assert(assignment.start_ms == 7);
    assert(assignment.finish_ms == 12);
}

void test_repeated_assignment() {
    Worker worker{.id = 1, .available_ms = 0};
    std::vector<Assignment> assignments;

    Job job{
        .id = 300,
        .arrival_ms = 0,
        .duration_ms = 5,
        .deadline_ms = 20
    };

    try_assign(job, worker, assignments, 0);
    assert(job.state == JobState::Scheduled);
    assert(assignments.size() == 1);
    assert(worker.available_ms == 5);

    try_assign(job, worker, assignments, 0);
    assert(job.state == JobState::Scheduled);
    assert(assignments.size() == 1);
    assert(worker.available_ms == 5);
}

void test_sequential_assignments() {
    Worker worker{.id = 1, .available_ms = 0};
    std::vector<Assignment> assignments;

    Job first{
        .id = 201,.arrival_ms = 0,.duration_ms = 5,.deadline_ms = 10
    };

    Job second{
        .id = 202,.arrival_ms = 2,.duration_ms = 3,.deadline_ms = 10
    };

    try_assign(first, worker, assignments, 0);
    try_assign(second, worker, assignments, 0);

    assert(first.state == JobState::Scheduled);
    assert(second.state == JobState::Scheduled);

    assert(assignments.size() == 2);

    assert(assignments[0].start_ms == 0);
    assert(assignments[0].finish_ms == 5);

    assert(assignments[1].start_ms == 5);
    assert(assignments[1].finish_ms == 8);

    assert(worker.available_ms == 8);
}

void test_manual_clock() {
    ManualClock clock {};
    assert(clock.now_ms() == 0);

    const bool advanced = clock.advance_to(7);
    assert(advanced);
    assert(clock.now_ms() == 7);

    const bool moved_backward = clock.advance_to(6);
    assert(!moved_backward);
    assert(clock.now_ms() == 7);

    const bool stayed = clock.advance_to(7);
    assert(stayed);
    assert(clock.now_ms() == 7);
}

void test_assignment_respects_current_time() {
    Worker worker{.id = 1, .available_ms = 4};
    std::vector<Assignment> assignments;

    Job first{
        .id = 400, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 14
    };
    try_assign(first, worker, assignments, 10);
    assert(assignments.empty());
    assert(worker.available_ms == 4);
    assert(first.state == JobState::Rejected);

    Job second{
        .id = 401, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 20
    };
    try_assign(second, worker, assignments, 10);
    assert(assignments.size() == 1);
    assert(assignments[0].start_ms == 10);
    assert(assignments[0].finish_ms == 15);
    assert(worker.available_ms == 15);
    assert(second.state == JobState::Scheduled);
}

void test_execution_lifecycle() {
    Worker worker{.id = 1, .available_ms = 0};
    std::vector<Assignment> assignments;
    std::vector<Event> events;

    Job job{
        .id = 500,
        .arrival_ms = 7,
        .duration_ms = 5,
        .deadline_ms = 12
    };

    try_assign(job, worker, assignments, 0);
    assert(assignments.size() == 1);

    const Assignment& assignment = assignments.front();

    advance_job(job, assignment, 6, events);
    assert(job.state == JobState::Scheduled);
    assert(events.empty());

    advance_job(job, assignment, 7, events);
    assert(job.state == JobState::Running);
    assert(events.size() == 1);
    assert(events[0].type == EventType::Started);
    assert(events[0].time_ms == 7);

    advance_job(job, assignment, 12, events);
    assert(job.state == JobState::Completed);
    assert(events.size() == 2);
    assert(events[1].type == EventType::Completed);
    assert(events[1].time_ms == 12);
}

void test_execution_time_jump() {
    Worker worker{.id = 1, .available_ms = 0};
    std::vector<Assignment> assignments;
    std::vector<Event> events;

    Job job{
        .id = 501,
        .arrival_ms = 7,
        .duration_ms = 5,
        .deadline_ms = 12
    };

    try_assign(job, worker, assignments, 0);
    assert(assignments.size() == 1);

    advance_job(job, assignments.front(), 20, events);

    assert(job.state == JobState::Completed);
    assert(events.size() == 2);

    assert(events[0].type == EventType::Started);
    assert(events[0].time_ms == 7);

    assert(events[1].type == EventType::Completed);
    assert(events[1].time_ms == 12);
}

int main() {
    test_can_finish();
    test_rejection_preserves_worker();
    test_successful_assignment();
    test_repeated_assignment();
    test_sequential_assignments();
    test_manual_clock();
    test_assignment_respects_current_time();
    test_execution_lifecycle();
    test_execution_time_jump();

    std::cout << "All tests passed\n";
    return 0;
}
