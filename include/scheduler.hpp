#pragma once

#include <vector>
#include "job.hpp"
#include "worker.hpp"
#include "assignment.hpp"

bool can_finish(const Job& job, int start_ms);

void try_assign(Job& job, Worker& worker,
                std::vector<Assignment>& assignments, int now_ms);
