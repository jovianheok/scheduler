# Stage 2: Execute jobs with a bounded local worker pool

## My goal

I want to learn C++ concurrency by building my own understandable worker pool. Extend stage 1 inside `learning_scheduler/` and preserve its deterministic simulation as a reference mode.

Read the stage 1 brief and implementation first. Finish missing prerequisites before adding concurrency. Work on this stage only, explaining ownership and synchronization as you go.

## What to build

Add a real execution mode with a fixed number of worker threads and a bounded task queue. Use ordinary standard-library synchronization before considering sophisticated concurrent structures.

Build these components:

- A bounded queue protected by `std::mutex` and `std::condition_variable`.
- A worker pool that owns and joins its threads.
- A completion/event queue through which workers report results.
- A coordinator loop that owns job lifecycle and scheduling state.
- A built-in deterministic CPU task, such as a checksum over generated data, with configurable input size and a verifiable result.

Keep scheduler state under one owner. Worker threads should receive task values and return completion values instead of mutating the scheduler's maps directly. If another design is materially simpler, explain its locking and ownership rules before implementing it.

The queue capacity limits waiting tasks separately from the number of tasks currently running. Provide a documented submission outcome when the queue is full, such as `queue_full`, rather than silently dropping work. Do not hold queue locks while executing tasks or invoking callbacks.

Use a monotonic clock for elapsed execution measurements. Estimated runtime is a planning hint: actual CPU work may exceed it, so real execution mode must report missed deadlines rather than claiming simulation guarantees.

## Lifecycle and shutdown

- Reject submissions after shutdown begins.
- Support a graceful drain that finishes accepted tasks and then joins workers.
- Support an explicit cancellation mode that cancels queued tasks and requests cooperative cancellation of running tasks.
- Wake every relevant waiter during shutdown and define whether repeated shutdown calls are safe.
- Catch task exceptions inside workers and report a failed result without terminating the process.
- Use RAII for thread cleanup; explain whether `std::jthread` or `std::thread` better fits the design.
- Do not use detached threads, busy-wait loops, forced thread termination, or a lock-free queue.

## C++ learning priorities

Explain condition-variable predicates, spurious wakeups, lock scope, move semantics across queues, and object lifetime during shutdown. Distinguish concurrency from CPU parallelism. Sleeping tasks may test lifecycle behavior but must not serve as the CPU performance benchmark.

## Acceptance criteria

- Jobs execute correctly with one worker and multiple workers.
- The queue never exceeds its configured waiting-task capacity.
- Accepted tasks receive one terminal outcome during a normal process lifetime.
- Tests exercise queue-full behavior, worker exceptions, cancellation, draining, and submission racing with shutdown.
- Use barriers, latches, or controlled tasks for synchronization tests instead of fragile timing assumptions.
- Run a race detector where the platform supports it; record any tooling limitations.
- Add a reproducible CPU benchmark for 1, 2, and 4 workers, bounded by available hardware. Report throughput and elapsed time without asserting guaranteed speedup.

## Handoff

Update the project README with execution commands, shutdown behavior, and a simple ownership diagram. Explain each shared object and its synchronization mechanism. Report checks and benchmark conditions, then give me one concurrency exercise. Do not start stage 3 automatically.
