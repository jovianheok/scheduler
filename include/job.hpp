#pragma once

enum class JobState {
    Queued,
    Scheduled,
    Running,
    Completed,
    Rejected
};

struct Job {
    int id;
    int arrival_ms;
    int duration_ms;
    int deadline_ms;
    JobState state = JobState::Queued;
};
