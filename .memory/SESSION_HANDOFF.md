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

## Current mainline checkpoint
PR #70 merged as `51a36b78e0fb360c00f1c15ae6f1483a2535de97`. Exact PR head `b174efde053a1cc1c455b0b8e5cacdd3a7a13081`; [run #49579129492](https://github.com/wildblue/wbstreamingserver/actions/runs/49579129492) passed x86_64, aarch64 and Fedora 45 x86_64. Both architectures passed all 13 CTests, including `raw-frame-fanout` and `frame-consumer-worker`, plus package lifecycle and H.264/H.265 RTP/UDP receiver and impairment tests. Post-merge mainline checks were restarted after memory-document commits. Fetch live main SHA and Actions state at session start; do not rely on a pinned transient run ID.

## Implemented frame pipeline
- `FrameSnapshot`: immutable owned copy; metadata includes width, height, pixel format, timestamp kind/source, sequence and keyframe flag. Pixel copy is intentional; no zero-copy claim.
- `FrameFanout`: independent bounded queues per consumer; one immutable snapshot shared within each branch; no copy for branches without subscribers.
- Raw branch: `Server::subscribe_raw_frames(...)`, immediately after owned capture returns and before mutable processing.
- Processed branch: `Server::subscribe_processed_frames(...)`, after configured transforms and before encoding.
- Shutdown closes consumer queues after producer stop; queues drain accepted frames and wake waiters. New subscriptions can be created after restart.
- `FrameConsumerWorker`: one-shot worker per queue; sink callback runs away from producer, stop drains and joins, callback exceptions are counted and optionally reported with sequence + `std::exception_ptr`.
- `FrameTimestampKind` distinguishes Unknown, Monotonic and Copied; Copied means copied from the corresponding output buffer and does not identify the clock domain. `FrameTimestampSource` distinguishes Unknown, EndOfFrame and StartOfExposure. Timestamps remain microseconds; no clock conversion is implemented.
- `StereoFrame` now preserves left/right source timestamp values, timestamp kind/source and per-camera sequences. Its composite processing timestamp is post-capture/post-conversion `steady_clock`, not an exposure timestamp.
- No raw recorder, AI sink, worker registry, persistent frame storage or automatic sink wiring yet.

## Next steps
1. Verify post-merge main run #49580116090 and update the issue ticker/memory if it passes.
2. Build a reproducible fan-out microbenchmark for no-subscriber, one-consumer and multi-consumer paths at representative frame sizes; report p50/p95/p99 and copy/throughput cost, without presenting hosted CI as target-hardware performance.
3. Implement actual stereo pairing: `StereoFrame` now preserves per-camera timestamps/kind/source/sequence, but `DualCameraManager::capture_stereo_frames()` and `frame_sync_worker()` still capture sequentially and do not match by timestamp/sequence. `sync_latency_ms_` is capture-and-conversion operation duration, not inter-camera skew. Add an explicit pairing policy, skew metrics and tests in a separate task.
4. Design the first concrete sink as a separate task (recording or AI) only after its format, ownership, failure and queue policy are explicit. Existing `VideoRecorder` remains an encoded H.264/H.265 MPEG-TS packet sink; do not route raw frames through it.
5. Keep slow storage/inference away from capture and live encoding. Use the merged fan-out benchmark as a baseline only; measure on target hardware before enabling real sinks.
6. Update Issue #32 and persistent engineering memory with exact commits and evidence.

## Discussions limitation
Discussions are enabled, but the connected GitHub integration currently exposes no Discussions create/post action. Do not claim a Discussion was posted. Use issue comments as a durable activity ticker until a Discussions-capable route is available; preserve accepted decisions in version-controlled docs.

## User-directed history
The top-level `USER_HISTORY.md` is the user's independent history, outside `.memory/`. It currently has no explicitly designated entries. Archive only when the user says **“Preserve this in LTM”** or an unmistakable equivalent; preserve meaning faithfully and keep public-repository privacy constraints.

## Rollback
- `recovery/pre-memory-implementation-2026-12-15` → `a185058d14a3866da7cae67193825e94d2f5b0e0`
- `recovery/pre-memory-2026-12-15` → `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`
These are recovery references, not current development branches. Do not reset main automatically.


## Updated development handoff — 2026-12-15

Apply the canonical object-oriented and parallel work-package guidance in `docs/DESIGN_PRINCIPLES.md`, `docs/FEATURE_WORK_PACKAGES.md` and `docs/FEATURE_WORK_PACKAGE_TEMPLATE.md`.

Continue independent work while CI runs. A running or failed workflow blocks only its own task and real dependents. Keep shared interface ownership singular, use deterministic fakes/contract tests, and distinguish implementation complete from validation accepted.

### Active work
- PR #86 / Issue #85: standalone bounded timestamp stereo candidate pairer. Merged as `0e7f9d185b99c0d62dc9fdb373c17e228fdc06c2`; exact-head run #49603528724 passed x86_64, aarch64 and Fedora 45. Issue #85 is closed. Live capture integration remains separate.
- PR #5 in the internal project starter is a generic documentation follow-up and has merged; it is separate from this product repository.

### Next safe actions
1. Inspect the remaining Fedora 45 step for PR #86 and verify the exact head.
2. If green, review and merge PR #86; close Issue #85 only after acceptance.
3. Treat live capture integration as a separate work package. Do not silently choose a stereo skew threshold; the caller/configuration must supply an explicit policy.
4. Continue Issue #32's remaining storage fault, raw/processed recorder semantics and lifecycle qualification independently of stereo work.
