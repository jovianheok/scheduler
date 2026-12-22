# Stage 6: Replicate the coordinator with Raft

## My goal

I want to learn distributed consensus by making coordinator state survive a coordinator failure. Treat this as a substantial learning project with several internal milestones, not a quick availability feature.

Read the previous stage briefs and implementation. First explain how the current single-coordinator durability model must change. Work on this stage only and keep the earlier modes runnable.

## Scope

Implement a fixed three-node Raft cluster in C++ using the existing transport where practical. Study the Raft paper and turn its rules into a short implementation checklist before coding. Do not substitute informal leader election for replicated consensus.

Exclude dynamic membership, log compaction, snapshots, cross-region deployment, and production security from the initial version. These may be documented as later work.

Build in this order:

1. A deterministic Raft core driven by messages and timer events.
2. Persistent term, vote, and log state plus restart recovery.
3. Election and log replication in an in-memory simulated network.
4. Commit/apply behavior and a deterministic scheduler state machine.
5. Three real coordinator processes with client redirection.
6. Worker dispatch, leader changes, and end-to-end failure demonstrations.

## Consensus requirements

- Implement follower, candidate, and leader roles with randomized election timeouts.
- Implement RequestVote and AppendEntries, including term handling, log matching, and conflict repair.
- Persist required state before sending replies that depend on it.
- Apply entries only after commitment, and apply them in log order.
- Follow Raft's current-term rule when advancing the leader commit index.
- Include request deduplication in the replicated state machine so retries across leader changes remain idempotent.
- Do not acknowledge a successful durable mutation until its entry is committed and applied.
- Serve authoritative status reads through a correctly implemented read protocol; initially, a committed read-barrier entry is acceptable. Label any local follower reads as potentially stale.

## Scheduler integration

Replicate authoritative commands and outcomes, including submission, assignment creation, lease expiry decisions, and accepted completions. State-machine application must not read local clocks, generate random IDs, or depend on unordered iteration to make decisions. Put chosen IDs and relevant decision inputs in committed commands.

Scheduling calculations can run on the leader, but their resulting assignments must be validated against committed state and committed before workers are instructed to execute them. Prevent multiple outstanding planning decisions from reserving the same capacity.

Only the leader initiates dispatch and renewal decisions. An isolated former leader may still send delayed messages, so include durable assignment identifiers and leadership terms where appropriate. Workers must handle repeated assignment messages idempotently and reject older terms once a newer term is known. Do not claim these checks instantly stop an isolated former leader or an already-running task.

On leadership change, reconcile or conservatively expire prior leases through committed state transitions. Preserve the stage 5 at-least-once execution contract. Coordinator replication does not make task side effects exactly once.

## Test strategy and acceptance criteria

Use the deterministic simulated network to inject dropped, duplicated, delayed, and reordered messages. Control time and random seeds so failures are reproducible.

Verify that:

- At most one leader is elected in a term, and divergent logs converge after communication is restored.
- Applied committed history remains consistent across nodes and restarts.
- A three-node cluster continues committing with one unavailable node.
- A minority partition cannot acknowledge new successful mutations.
- A submission acknowledged before leader failure remains present after failover.
- Retrying a client request after an ambiguous response creates one logical operation.
- Old assignment results cannot overwrite newer committed attempts.
- Reads follow the documented consistency contract.
- Restarts preserve term/vote/log state, and log conflict repair does not overwrite committed history.

Add an end-to-end demonstration with three coordinator processes and two workers: submit jobs, kill the leader, elect a replacement, finish work, and restart the old leader so it catches up.

## Handoff

Document the Raft-to-code mapping, durable formats, read guarantees, worker reconciliation rules, and exact failover commands. Report deterministic and process-level checks separately. Explain remaining limitations and give me one consensus exercise. Do not describe the result as production-ready.
