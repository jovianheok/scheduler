# Stage 5: Recover from failures and persist job state

## My goal

I want to understand what happens when messages, processes, and machines fail. Extend the networked scheduler so accepted work survives coordinator restarts and failed assignments can be retried safely.

Read the earlier briefs and implementation first. Work inside `learning_scheduler/` and complete this stage before considering multiple coordinators.

## Define the guarantees first

Document these contracts before implementation:

- What a successful submission acknowledgement guarantees about durable storage.
- How duplicate submissions with the same ID and matching payload behave.
- How the same ID with a different payload is rejected.
- Which jobs may be retried, and the retry limit/backoff policy.
- Which results are accepted when old and new attempts overlap.
- What happens to active assignments after coordinator restart.

Target at-least-once task execution and idempotent acceptance of results. Do not claim exactly-once execution or exactly-once arbitrary external effects.

## What to build

Add durable job and assignment state, lease-based assignment expiry, worker reconnect behavior, and bounded retries.

For storage, implement a small append-only journal to learn recovery mechanics. Record versioned, length-delimited events with checksums. Keep this deliberately narrow: no general database engine, indexing framework, or journal compaction in this stage.

Serialize state transitions through the coordinator. Persist a transition and complete its required durable flush before acknowledging the durable outcome. On storage failure, return an explicit error and avoid reporting an unpersisted state as accepted.

Replay the journal to reconstruct state. Define recovery for an incomplete final record and fail clearly on unexpected corruption of an earlier record. Persist accepted terminal results before acknowledging them to workers. A worker should retry an unacknowledged result within a bounded policy.

## Leases and attempts

- Give every assignment a unique attempt ID that cannot be reused after restart.
- Track heartbeats and lease renewal separately from job completion.
- Use monotonic time for lease intervals within a running coordinator.
- Do not persist monotonic timestamps and reuse them as meaningful times after restart.
- A simple valid restart strategy is to invalidate prior active leases durably and create fresh attempts.
- Reject stale lease renewals and completions from superseded attempts.
- Retry with bounded exponential backoff and a maximum attempt count.
- Keep worker capacity accounting conservative when execution status is uncertain.

A lease expiry allows the scheduler to retry; it does not stop the old execution. Restrict demonstrations to deterministic tasks with idempotent result handling. Explain that attempt IDs only fence an external write if the destination also checks them.

## Failure experiments and acceptance criteria

- Kill a worker during execution and observe reassignment after lease expiry.
- Drop a completion acknowledgement and verify a retried result is handled idempotently.
- Delay an old completion until a newer attempt exists; the stale completion must not replace current state.
- Repeat the same client submission after a lost response; it must not create a second logical job.
- Restart the coordinator after a durable submission acknowledgement; the job remains known.
- Crash around journal append/flush boundaries using controlled failure injection.
- Recover a truncated final journal record without silently ignoring interior corruption.
- Show jobs reaching a terminal failure after exhausting retries.
- Test lease and backoff behavior with a controllable clock rather than long real sleeps.

## Handoff

Document event formats, flush semantics, recovery rules, failure guarantees, and manual crash-demo commands. Explain the difference between a job and an attempt. Report tests and known limits, then give me one recovery exercise. Do not start stage 6 automatically.
