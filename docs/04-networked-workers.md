# Stage 4: Connect clients and workers over TCP

## My goal

I want to learn networking by moving local work across process boundaries. Build a small TCP protocol that I can understand at the byte level.

Read the earlier stage briefs and inspect `learning_scheduler/`. Preserve local simulation and execution modes. Work on this stage only.

## What to build

Create three independently runnable C++ programs:

- `scheduler-server`: owns job state, accepts client requests, and assigns work.
- `scheduler-worker`: registers its identity and capacity, executes built-in tasks, and returns results.
- `scheduler-client`: submits a job and queries its status.

Start with one coordinator and multiple workers on localhost. A worker may use the bounded pool from stage 2. Reuse task definitions and scheduling rules instead of creating a separate policy implementation for network mode.

Begin with native blocking TCP sockets on the current development platform. Keep socket handling behind a small transport interface so it can later be replaced with asynchronous I/O. Document portability limits. An Asio rewrite is an optional follow-up, not a requirement for this stage.

## Protocol requirements

Write `learning_scheduler/docs/protocol.md` before wiring up the programs. Specify:

- A 4-byte unsigned payload length in network byte order followed by the payload.
- A fixed maximum payload length, validated before allocating the payload buffer.
- A documented payload format and protocol version. A small JSON library is acceptable; do not hand-build a general JSON parser.
- Request IDs and explicit error responses.
- Messages for submit, status, worker registration, assignment, assignment acceptance, heartbeat, completion, and failure.
- Job IDs and assignment attempt IDs, plus the distinction between acceptance and completion.
- Validation for missing fields, unsupported versions, invalid values, and unknown message types.

TCP is a byte stream. Implement and test reading and writing a complete frame across partial reads/writes, interrupted system calls, end-of-stream, and consecutive frames. A successful write does not prove that a job has been accepted or completed.

## Architecture and scope

- Keep network I/O from blocking the coordinator's state-management loop indefinitely.
- Use explicit connection ownership and RAII socket cleanup.
- Bound connection count, outbound buffering, and pending work.
- Define timeout behavior and graceful process shutdown.
- Bind to loopback by default; this stage is a local learning system.
- Execute only the project's built-in task types. Arbitrary shell execution is outside scope.
- On worker disconnection, show a clear unavailable/uncertain assignment state. Automatic recovery belongs to stage 5.
- Heartbeats measure recent communication; they do not prove a disconnected worker stopped executing.

## Acceptance criteria

- I can start a server, two workers, and a client in separate terminals.
- A submitted CPU task executes in a worker process and returns a verified result.
- The scheduler respects advertised capacity and does not overload a worker.
- Multiple clients can interact without corrupting scheduler state.
- Tests send a frame in fragments and multiple frames in one write.
- Tests cover malformed/oversized frames, early disconnects, slow peers, and duplicate worker identities.
- Normal shutdown closes connections and joins threads without hanging.

## Handoff

Document exact multi-terminal commands and draw the request/assignment/completion flow. Explain framing, byte order, backpressure, and where blocking occurs. Report integration checks and give me one protocol exercise. Do not start stage 5 automatically.
