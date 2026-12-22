# Stage 1: Build a deterministic single-threaded scheduler

## My goal

I want to rebuild EcoDispatch from scratch to learn C++. In this stage, help me understand the data model, scheduling algorithms, ownership, and testing before introducing concurrency.

Read this brief and inspect the repository before making changes. Work on this stage only. Explain the important design choices in plain language, and keep the implementation small enough for me to read and modify.

## Project boundaries

- Put the new project in `learning_scheduler/`, with its own `CMakeLists.txt`, `include/`, `src/`, and `tests/`.
- Use C++20 and CMake. Keep it independently buildable from the repository root.
- Preserve the existing EcoDispatch application, configuration, data, and dashboard. Use them as references, not code to copy wholesale.
- Do not add a dashboard, networking, threads, persistence, or a dependency injection framework.
- Keep the following stage briefs as the long-term direction, without implementing them early.

## What to build

Build a CLI-driven, single-threaded simulation that accepts jobs and assigns them to simulated workers.

Define explicit types for jobs, workers, assignments, and job states. A job should have a stable ID, arrival time, estimated duration, deadline, and lifecycle state. A worker has an ID and one execution slot. An assignment records the worker and planned execution interval.

Separate these responsibilities:

- Scheduling policy chooses assignments from current state.
- Simulation executor produces start and completion events.
- Scheduler state owns jobs, workers, and reservations.
- Clock abstraction supplies time, including manually advanced time for tests.
- CLI parses commands and displays results.

Use integer time units, such as milliseconds, and document units at API boundaries. Make ordering and tie-breaking deterministic. Define valid state transitions, including queued, scheduled, running, completed, and rejected.

Implement policies in this order:

1. FIFO with earliest feasible placement on a worker.
2. Earliest-deadline-first selection among jobs currently pending.
3. Cost-aware placement using a small explicit time-varying electricity price input.

Keep accepted reservations fixed initially. Explain that sorting pending jobs by deadline cannot rearrange jobs already committed. Define when dispatch occurs so a batch of pending jobs can actually exercise the deadline policy.

For the cost policy, begin with execution energy only: duration × configured power × overlapping tariffs. Defer cooling, rack sleep/wake transitions, and global optimization. Require complete price coverage for any cost-aware assignment. State clearly that historical future prices are known simulation inputs.

## C++ learning priorities

- Value semantics, `const`, references, RAII, and explicit ownership.
- `std::vector`, queues, maps, and standard algorithms where appropriate.
- Clear error values for invalid input; exceptions only where justified.
- Small interfaces and source/header organization without unnecessary inheritance.

## Acceptance criteria

- I can submit jobs, dispatch pending jobs, advance simulated time, and inspect status.
- A job never starts before arrival, overlaps another assignment on its worker, or finishes after its deadline in the simulation.
- Invalid durations, duplicate IDs, impossible deadlines, and missing tariff coverage receive explicit outcomes.
- Multiple workers can have overlapping simulated execution intervals.
- Tests cover boundary-touching intervals, policy ordering, deterministic ties, lifecycle transitions, and tariff boundaries.
- All tests run without real sleeping. Repeat runs with identical input produce identical decisions.

## Handoff

Add a `learning_scheduler/README.md` with build commands, CLI examples, assumptions, and the difference between simulated and actual execution. Explain the main data ownership decisions and give me one small exercise to implement myself. Report the checks run and any limitations. Do not start stage 2 automatically.
