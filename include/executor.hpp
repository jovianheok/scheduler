#pragma once

#include "assignment.hpp"
#include "event.hpp"
#include "job.hpp"

#include <vector>

void advance_job(Job& job, const Assignment& assignment,
    int now_ms, std::vector<Event>& events);
