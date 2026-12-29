#pragma once

enum class EventType {
    Started, Completed
};

struct Event {
    EventType type;
    int time_ms;
    int job_id;
    int worker_id;
};
