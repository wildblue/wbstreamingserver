# Current repository state — 2026-12-15

Repository: https://github.com/wildblue/wbstreamingserver  
Default branch: `main`  
PR #70 merge: `51a36b78e0fb360c00f1c15ae6f1483a2535de97`  
Fetch the live `main` SHA at session start; subsequent memory-document commits may advance it.  
Latest exact-head feature validation: [PR #76 run #49584779414](https://github.com/wildblue/wbstreamingserver/actions/runs/49584779414), head `51ea0ef24fe48cc9a8381f7dc6ac7c78ee1e2362`, passed x86_64, aarch64 and Fedora 45. Post-merge main run #49585864010 was in progress at this checkpoint. Post-merge mainline checks were restarted after memory-document commits. Their exact run IDs/status are intentionally not pinned here; fetch live Actions state at session start. PR-head validation remains the acceptance evidence for the merged feature.

## Recent relevant merges
- PR #58 → `a185058d14a3866da7cae67193825e94d2f5b0e0`: immutable owned FrameSnapshot adapter.
- PR #60 → `e4b2aa92a7cb92c80a4d808ab465ebdc67889617`: persistent engineering-memory infrastructure.
- PR #61 → `41b02f20601058f446387fc33c7edc2da16758b0`: memory checkpoint refresh.
- PR #62 → `ac31fb941bb812be80e36f781cee01e1d446785b`: bounded per-consumer frame queue.
- PR #63 → `3d76f0e3da76b9b69530c6144c9cbec7f0bef3bb`: initial user-directed LTM archive mechanism.
- PR #64 → `f1fc581447ea56cc1b40bed917f951733d39e852`: moved user history to standalone top-level `USER_HISTORY.md`, outside `.memory/`.
- PR #70 → `51a36b78e0fb360c00f1c15ae6f1483a2535de97`: integrated raw/processed frame fan-out and generic consumer worker; exact-head run #49579129492 passed.
- PR #72 → `51b2e275f40babc676261514c95e7d2bffd3832a`: added fan-out microbenchmark with correctly separated publish-only and full-loop throughput; exact-head run #49581790892 passed.
- PR #76 → `5337e64f092de019bdb99d3f4aca2fbe2b9e563b`: preserved V4L2 timestamp kind/source through VideoFrame and FrameSnapshot; exact-head run #49584779414 passed.

## Current frame-pipeline implementation
Issue [#32](https://github.com/wildblue/wbstreamingserver/issues/32) remains open, but the first runtime fan-out and worker seams are now implemented:

- `FrameSnapshot` is an immutable owned pixel copy. It preserves dimensions, pixel format, capture timestamp, sequence, keyframe flag and const pixel bytes. This is not zero-copy.
- `FrameFanout` shares one snapshot across independent bounded queues for a branch. No subscribers means no pixel snapshot copy. Raw and processed branches have separate fan-out instances, budgets, overflow/drop accounting and consumers.
- `Server::subscribe_raw_frames(...)` publishes immediately after `capture_frame()` returns its owned frame and before legacy transforms mutate it.
- `Server::subscribe_processed_frames(...)` publishes after lens correction, motion detection, object detection and compression, before encoding.
- Server shutdown closes current consumer queues after the producer thread stops. Accepted frames remain drainable and blocked consumers wake; later server restart can register fresh queues.
- `FrameConsumerWorker` is a one-shot, sink-agnostic worker for one bounded queue. It runs callbacks off the producer thread, drains accepted frames on stop, counts callback failures and reports the source sequence plus original `std::exception_ptr` to an optional error observer.
- No actual raw recorder, AI inference sink, automatic worker registry or persistent frame-storage path is wired yet. Worker callbacks must return in bounded time; a blocking callback can delay orderly shutdown.

### Exact validation evidence
PR #70 head `b174efde053a1cc1c455b0b8e5cacdd3a7a13081`, [run #49579129492](https://github.com/wildblue/wbstreamingserver/actions/runs/49579129492):
- x86_64: streamer and new tests compiled; CTest 13/13 passed; package build and install/upgrade/rollback/config-preservation lifecycle passed; H.264 and H.265 RTP/UDP receiver decode passed; RTP impairment/sustained receiver passed.
- aarch64: same full set passed; CTest 13/13 passed.
- New `raw-frame-fanout` and `frame-consumer-worker` tests passed on both architectures.
- Native Fedora 45 x86_64 build and RPM dependency/lifecycle qualification passed.
- Post-merge main run #49580116090 had started on both architectures and was still in dependency installation at this checkpoint.

## Important limits and open work
- Snapshot copying and short queue mutex operations still occur on the frame-processing thread when subscribers are active. Measure on target hardware/resolutions/FPS before production sinks.
- No zero-copy/DMA-BUF claim; capture ownership is copied because driver-buffer retention is not reference-counted.
- No physical camera/board qualification, WFB-NG/RF interoperability, hardware encoder validation or A733 NPU deployment is established. Proven network path remains ordinary RTP/UDP.
- Raw/processed recorder sinks, AI sink integration, per-camera stereo timestamp retention/pairing, storage fault injection, long soak and crash-recovery work remain open.
- `DualCameraManager::capture_stereo_frames()` currently captures camera1 then camera2 sequentially and does not pair by timestamp/sequence. `frame_sync_worker()` also captures sequentially and stores the latest pair without matching. `sync_latency_ms_` measures operation duration, not inter-camera skew. Next stereo task: preserve each camera's timestamp/kind/source/sequence in `StereoFrame`, then add explicit pairing policy and skew metrics.
- Issue #29/#30 low-light AI work remains research-only; model/weights licensing and A733 runtime are not qualified.
- Issue #35 distro/release work remains open. Fedora 45 x86_64 RPM testing is scoped; aarch64 RPM and RHEL remain unqualified. No release tag or GitHub Release exists.
- Management listener remains localhost-only pending security work.

## User-directed history
Top-level `USER_HISTORY.md` is the user's independent history, separate from assistant engineering memory. It currently has no entries. Preserve only when the user explicitly says **“Preserve this in LTM”** or an unmistakable equivalent. Keep the public-repository privacy boundary; never archive secrets or sensitive/private data.

## Recovery refs
- `recovery/pre-memory-implementation-2026-12-15` → `a185058d14a3866da7cae67193825e94d2f5b0e0`: main immediately after PR #58 and before memory-system changes.
- `recovery/pre-memory-2026-12-15` → `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`: older main before PR #58.
These are recovery references, not current development branches. Never reset main to them as routine recovery.

Open issue snapshot: #16, #17, #18, #19, #20, #21, #29, #30, #32, #35. Refresh live state before acting. Follow `docs/GOVERNANCE.md`; `uncertain` issues remain owner-controlled.
