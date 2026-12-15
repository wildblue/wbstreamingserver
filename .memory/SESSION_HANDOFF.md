# Session handoff — 2026-12-15

## Mission
Develop wildblue FPV Streamer as a low-latency, modular C++ streaming system. Work in independent, loosely coupled tasks with stable interfaces and explicit responsibilities, applying OOA&D / Head First design principles. Protect the live video path from slow or optional consumers.

## First actions
1. Read `.memory/README.md`, `CURRENT_STATE.md`, `KNOWLEDGE.md`.
2. Read top-level `USER_HISTORY.md` for explicitly user-designated history relevant to the current task. Keep it separate from assistant engineering memory.
3. Fetch live default-branch SHA, open PRs/issues (including labels), branch heads, recent commits and Actions runs.
4. Inspect active PR diffs and exact-head jobs; do not trust stale handoff status.
5. Check task claims and avoid concurrent edits to shared frame/encoder/recorder interfaces.
6. Continue from actual live state; never reset/force-push as routine recovery.

## Current task
Issue #32, frame ownership/fan-out. PR #58 merged as `a185058d14a3866da7cae67193825e94d2f5b0e0`; exact head `46d79805c75bc4fabe244bd7188a5cb632432652`; [run #49551234303](https://github.com/wildblue/wbstreamingserver/actions/runs/49551234303) passed x86_64, aarch64 and Fedora 45 x86_64.

`src/video/frame_snapshot.h` copies dimensions, pixel format, timestamp, sequence and pixel bytes from mutable VideoFrame into `shared_ptr<const FrameSnapshot>`. Test verifies metadata, const storage and isolation from source mutation. The workflow explicitly builds `fpv-frame-snapshot-test`.

**Limit:** this is a copying adapter. No zero-copy, DMA-BUF, V4L2 buffer retention, capture-boundary integration, fan-out, queueing or raw/processed recording was delivered by PR #58.

## Next steps
1. Inspect current `Server::frame_processing_thread()` and its call graph on live main.
2. Find the earliest point after capture ownership is established and before lens correction/motion/object detection/compression mutate the working frame.
3. Add snapshot capture there without changing legacy processor contracts.
4. Test raw snapshot immutability while working frame mutates.
5. Measure copy cost and memory pressure; do not invent performance claims.
6. Then design bounded per-consumer queues and explicit overflow/drop policy. Slow sinks must not block capture/encode/transmit.
7. Update Issue #32 and memory records with evidence.

## Discussions limitation
Discussions are enabled, but the connected GitHub integration currently exposes no Discussions create/post action. Do not claim a Discussion was posted. Use issue comments as a durable activity ticker until a Discussions-capable route is available; preserve accepted decisions in version-controlled docs.

## Rollback
`recovery/pre-memory-2026-12-15` points to `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`, main before PR #58 and this memory implementation. It is a return point, not the current development branch. Do not automatically reset main.
