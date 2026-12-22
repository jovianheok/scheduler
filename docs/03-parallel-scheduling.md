# Stage 3: Parallelise scheduling decisions

## My goal

I want to understand parallel algorithms and measure their overhead. This stage parallelises planning itself, separately from executing several jobs at once.

Read stages 1 and 2 and inspect the implementation. Extend `learning_scheduler/` without changing the meaning of its existing policies. Work on this stage only.

## What to build

Keep the sequential planner as a correctness reference. Add a parallel evaluator for the cost-aware policy:

1. Capture an immutable snapshot of jobs, worker reservations, and tariffs.
2. Generate a deterministic list of candidate worker/start-time placements.
3. Partition candidates into bounded batches.
4. Evaluate batches concurrently without modifying scheduler state.
5. Reduce batch results to one winning candidate.
6. Validate and commit that assignment through the coordinator.

Start with one planning request at a time. Independent candidate evaluations may run in parallel, but job admission and assignment commits remain serialized. Do not independently plan multiple jobs against the same free slot and commit them without conflict detection.

If scheduler state can change while planning is underway, attach a version to the snapshot. Reject or recompute a stale plan before committing it. Cancellation or shutdown must not leave evaluation tasks referring to destroyed snapshots.

## Determinism and numeric rules

- Define one comparison rule shared by sequential and parallel implementations.
- Break ties by cost, planned start time, then worker ID.
- Prefer fixed-point monetary units with documented rounding, or explain a deterministic alternative.
- Do not use an epsilon comparator that violates strict ordering in sorting or reduction.
- Validate inputs and handle infeasible candidates explicitly.
- Candidate iteration order and thread completion order must not change the selected result.

## Concurrency design

Use bounded evaluation concurrency. Avoid one new thread or future per candidate. A separate small evaluation pool is acceptable if it prevents a saturated execution pool from starving planning. Explain the choice and total thread budget.

Do not introduce nested blocking waits on the same exhausted pool. Keep results local to each batch where possible, then combine them centrally. Add a configurable sequential fallback threshold for small candidate sets, based on measurements rather than an assumed speedup.

## Acceptance criteria

- Sequential and parallel evaluators select identical assignments for the same snapshot.
- Tests include equal-cost candidates, invalid coverage, infeasible deadlines, multiple workers, and large candidate sets.
- Seeded generated workloads compare both implementations over many cases.
- Stale planning results cannot create overlapping reservations.
- Shutdown during planning terminates safely.
- Run applicable race checks after introducing the new concurrency.

## Benchmark requirements

Measure planning separately from task execution. Use several candidate counts and evaluation thread counts. Report median and tail planning latency, throughput, hardware, build mode, and repeated-run methodology. Check result equality during benchmarking.

Explain where the parallel planner becomes faster, where it is slower, and what limits speedup. Keep the sequential path even if the parallel version wins on large inputs.

## Handoff

Document snapshot ownership, commit validation, the comparison rule, and benchmark commands in the project README. Give me one exercise involving batch size or reduction strategy. Do not start stage 4 automatically.
