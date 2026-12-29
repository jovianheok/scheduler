#include "executor.hpp"

void advance_job(Job& job, const Assignment& assignment,
    int now_ms, std::vector<Event>& events) {
        if (job.state == JobState::Scheduled && now_ms >= assignment.start_ms) {
            job.state = JobState::Running;
            events.push_back(Event{
                .type = EventType::Started,
                .time_ms = assignment.start_ms,
                .job_id = job.id,
                .worker_id = assignment.worker_id
            });
        }

        if (job.state == JobState::Running && now_ms >= assignment.finish_ms) {
            job.state = JobState::Completed;
            events.push_back(Event{
                .type = EventType::Completed,
                .time_ms = assignment.finish_ms,
                .job_id = job.id,
                .worker_id = assignment.worker_id
            });
        }
    }
