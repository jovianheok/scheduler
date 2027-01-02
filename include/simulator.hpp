#pragma once

#include "assignment.hpp"
#include "event.hpp"
#include "manual_clock.hpp"

#include <vector>

class Scheduler;

class Simulator {
public:
    // All times are integer milliseconds. Backward advances return false.
    bool advance_to(int target_ms, Scheduler& scheduler,
                    const std::vector<Assignment>& assignments);

    int now_ms() const;
    const std::vector<Event>& events() const;

private:
    ManualClock clock_;
    std::vector<Event> events_;
};
