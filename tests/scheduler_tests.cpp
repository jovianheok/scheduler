#include "scheduler.hpp"
#include "manual_clock.hpp"
#include "event.hpp"
#include "simulator.hpp"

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
    Scheduler scheduler;
    Worker worker{.id = 1, .available_ms = 15};
    const auto& assignments = scheduler.assignments();

    std::vector<Job> jobs {
        {.id = 100,.arrival_ms = 9,.duration_ms = 2,.deadline_ms = 16},
        {.id = 101,.arrival_ms = 9,.duration_ms = -2,.deadline_ms = 20},
        {.id = 102, .arrival_ms = 9,.duration_ms = 0,.deadline_ms = 20}
    };

    for (Job& job : jobs) {
        scheduler.try_assign(job, worker, 0);
        assert(job.state == JobState::Rejected);
        assert(worker.available_ms == 15);
        assert(assignments.empty());
    }
}

void test_assignment_and_repeat() {
    Scheduler scheduler;
    Worker worker{.id = 1, .available_ms = 4};
    const auto& assignments = scheduler.assignments();

    Job job{
        .id = 200, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 20
    };

    scheduler.try_assign(job, worker, 0);
    assert(job.state == JobState::Scheduled);

    assert(worker.available_ms == 12);
    assert(assignments.size() == 1);

    const Assignment& assignment = assignments.front();
    assert(assignment.job_id == 200);
    assert(assignment.worker_id == 1);
    assert(assignment.start_ms == 7);
    assert(assignment.finish_ms == 12);

    scheduler.try_assign(job, worker, 0);
    assert(job.state == JobState::Scheduled);
    assert(assignments.size() == 1);
    assert(worker.available_ms == 12);
}

void test_sequential_assignments() {
    Scheduler scheduler;
    Worker worker{.id = 1, .available_ms = 0};
    const auto& assignments = scheduler.assignments();

    Job first{
        .id = 201,.arrival_ms = 0,.duration_ms = 5,.deadline_ms = 10
    };

    Job second{
        .id = 202,.arrival_ms = 2,.duration_ms = 3,.deadline_ms = 10
    };

    scheduler.try_assign(first, worker, 0);
    scheduler.try_assign(second, worker, 0);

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
    Scheduler scheduler;
    Worker worker{.id = 1, .available_ms = 4};
    const auto& assignments = scheduler.assignments();

    Job first{
        .id = 400, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 14
    };
    scheduler.try_assign(first, worker, 10);
    assert(assignments.empty());
    assert(worker.available_ms == 4);
    assert(first.state == JobState::Rejected);

    Job second{
        .id = 401, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 20
    };
    scheduler.try_assign(second, worker, 10);
    assert(assignments.size() == 1);
    assert(assignments[0].start_ms == 10);
    assert(assignments[0].finish_ms == 15);
    assert(worker.available_ms == 15);
    assert(second.state == JobState::Scheduled);
}

void test_execution_lifecycle() {
    Scheduler scheduler;
    Simulator simulator;
    Worker worker{.id = 1, .available_ms = 0};
    const auto& assignments = scheduler.assignments();
    const bool submitted = scheduler.submit(Job{
        .id = 500, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 12
    });
    assert(submitted);
    Job* job = scheduler.find_job(500);
    assert(job != nullptr);
    scheduler.try_assign(*job, worker, simulator.now_ms());
    assert(assignments.size() == 1);
    assert(simulator.now_ms() == 0);

    bool advanced = simulator.advance_to(6, scheduler, scheduler.assignments());
    assert(advanced);
    assert(job->state == JobState::Scheduled);
    assert(simulator.events().empty());

    advanced = simulator.advance_to(7, scheduler, scheduler.assignments());
    assert(advanced);
    assert(job->state == JobState::Running);
    assert(simulator.events().size() == 1);
    assert(simulator.events()[0].type == EventType::Started);
    assert(simulator.events()[0].time_ms == 7);
    assert(simulator.events()[0].job_id == 500);
    assert(simulator.events()[0].worker_id == 1);

    advanced = simulator.advance_to(8, scheduler, scheduler.assignments());
    assert(advanced);
    assert(job->state == JobState::Running);
    assert(simulator.events().size() == 1);

    advanced = simulator.advance_to(6, scheduler, scheduler.assignments());
    assert(!advanced);
    assert(simulator.now_ms() == 8);
    assert(job->state == JobState::Running);
    assert(simulator.events().size() == 1);

    advanced = simulator.advance_to(12, scheduler, scheduler.assignments());
    assert(advanced);
    assert(job->state == JobState::Completed);
    assert(simulator.events().size() == 2);
    assert(simulator.events()[1].type == EventType::Completed);
    assert(simulator.events()[1].time_ms == 12);

    advanced = simulator.advance_to(20, scheduler, scheduler.assignments());
    assert(advanced);
    advanced = simulator.advance_to(20, scheduler, scheduler.assignments());
    assert(advanced);
    assert(simulator.now_ms() == 20);
    assert(job->state == JobState::Completed);
    assert(simulator.events().size() == 2);
}

void test_execution_time_jump() {
    Scheduler scheduler;
    Simulator simulator;
    Worker worker{.id = 1, .available_ms = 0};
    const auto& assignments = scheduler.assignments();
    const bool submitted = scheduler.submit(Job{
        .id = 501, .arrival_ms = 7, .duration_ms = 5, .deadline_ms = 12
    });
    assert(submitted);
    Job* job = scheduler.find_job(501);
    assert(job != nullptr);
    scheduler.try_assign(*job, worker, simulator.now_ms());
    assert(assignments.size() == 1);

    const bool advanced = simulator.advance_to(20, scheduler, scheduler.assignments());
    assert(advanced);
    assert(job->state == JobState::Completed);
    assert(simulator.events().size() == 2);
    assert(simulator.events()[0].type == EventType::Started);
    assert(simulator.events()[0].time_ms == 7);
    assert(simulator.events()[1].type == EventType::Completed);
    assert(simulator.events()[1].time_ms == 12);
}

void test_submission_and_duplicates() {
    Scheduler state;

    const Job job{
        .id = 600,
        .arrival_ms = 0,
        .duration_ms = 5,
        .deadline_ms = 10
    };

    const bool submitted = state.submit(job);
    assert(submitted);

    Job* stored = state.find_job(600);
    assert(stored != nullptr);
    assert(stored->id == 600);
    assert(stored->duration_ms == 5);
    assert(stored->state == JobState::Queued);

    assert(state.find_job(999) == nullptr);

    const Job duplicate{
        .id = 600, .arrival_ms = 0, .duration_ms = 9, .deadline_ms = 20
    };
    const bool duplicate_submitted = state.submit(duplicate);
    assert(!duplicate_submitted);

    // Look up again rather than retaining a pointer across submission.
    stored = state.find_job(600);
    assert(stored != nullptr);
    assert(stored->duration_ms == 5);
    assert(stored->deadline_ms == 10);
}

void test_simulator_event_order() {
    Scheduler scheduler;
    Simulator simulator;
    Worker worker2{.id = 2, .available_ms = 0};
    Worker worker1{.id = 1, .available_ms = 0};
    Worker worker3{.id = 3, .available_ms = 0};

    const std::vector<Job> jobs{
        {.id = 701, .arrival_ms = 2, .duration_ms = 4, .deadline_ms = 10},
        {.id = 702, .arrival_ms = 0, .duration_ms = 2, .deadline_ms = 10},
        {.id = 703, .arrival_ms = 2, .duration_ms = 4, .deadline_ms = 10}
    };
    for (const Job& job : jobs) {
        const bool submitted = scheduler.submit(job);
        assert(submitted);
    }

    // Deliberately reserve in a different order from event time and worker ID.
    scheduler.try_assign(*scheduler.find_job(703), worker3, 0);
    scheduler.try_assign(*scheduler.find_job(701), worker2, 0);
    scheduler.try_assign(*scheduler.find_job(702), worker1, 0);
    const bool advanced = simulator.advance_to(10, scheduler, scheduler.assignments());
    assert(advanced);
    const auto& events = simulator.events();
    assert(events.size() == 6);
    assert(events[0].time_ms == 0 && events[0].job_id == 702);
    assert(events[0].type == EventType::Started);
    assert(events[1].time_ms == 2 && events[1].job_id == 702);
    assert(events[1].type == EventType::Completed);
    assert(events[2].time_ms == 2 && events[2].job_id == 701);
    assert(events[2].type == EventType::Started);
    assert(events[3].time_ms == 2 && events[3].job_id == 703);
    assert(events[3].type == EventType::Started);
    assert(events[4].time_ms == 6 && events[4].job_id == 701);
    assert(events[4].type == EventType::Completed);
    assert(events[5].time_ms == 6 && events[5].job_id == 703);
    assert(events[5].type == EventType::Completed);
}

int main() {
    test_can_finish();
    test_rejection_preserves_worker();
    test_assignment_and_repeat();
    test_sequential_assignments();
    test_manual_clock();
    test_assignment_respects_current_time();
    test_execution_lifecycle();
    test_execution_time_jump();
    test_submission_and_duplicates();
    test_simulator_event_order();

    std::cout << "All tests passed\n";
    return 0;
}
