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

void advance_jobs(std::vector<Job>& jobs, const std::vector<Assignment>& assignments,
    int now_ms, std::vector<Event>& events) {
        for (const Assignment& assignment : assignments) {
            for (Job& job : jobs) {
                if (job.id == assignment.job_id) {
                    advance_job(job, assignment, now_ms, events);
                    break;
                }
            }
        }
    }
