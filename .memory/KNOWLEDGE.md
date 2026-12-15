# Long-term engineering knowledge

This file stores durable engineering conclusions, not private reasoning transcripts.

## Architecture and invariants
- Goal: low-latency FPV streaming with a reliable software baseline and optional board-specific acceleration.
- Prefer independent modules and stable contracts over cross-cutting rewrites. Separate capture, immutable ownership, transforms, encoders, transport and sinks.
- Slow storage, recording, analytics and AI must be isolated from the live path using bounded queues and explicit drop/backpressure policies.
- Generic aarch64 CI is not evidence for a specific board, kernel, camera, codec runtime or NPU.

## Frame ownership
- Legacy VideoFrame is mutable and processing stages may alter it.
- PR #58 introduced FrameSnapshot, an immutable owned copy with dimensions, pixel format, capture timestamp, sequence and const pixel storage.
- Copying is intentional because current capture/frame APIs do not establish retained V4L2 buffer lifetime. Any zero-copy design must prove driver-buffer lifetime across all consumers before requeue.
- Shared immutable references can reduce subsequent fan-out copies, but the initial snapshot still incurs a pixel copy and memory bandwidth cost.
- Current VideoFrame constructor verified from source: `VideoFrame(int w, int h, int fmt, uint64_t ts, uint32_t seq)`.

## Recording
- Current recorder is an asynchronous FFmpeg/MPEG-TS MVP with bounded packet/byte queues, finalization semantics and keyframe rotation tests.
- Input rejection and nonblocking enqueue can legitimately drop packets/frames; tests must distinguish overload drops from recorder health failure.
- Preserving an unfinalized .partial file is not recovery or playability. Do not claim crash recovery until independently tested.
- Raw/processed capture fan-out, storage failure injection and long-soak qualification remain open.

## Transport and evidence
- Current proven network transport is ordinary RTP/UDP with H.264/H.265 receiver decode and local deterministic impairment tests. RTP/UDP is not WFB-NG.
- Hosted test results must be tied to exact commit, architecture, test scope and run URL.
- Hardware, end-to-end latency, distro, security and model/NPU claims require evidence at that level.

## Governance
- Owner delegated autonomous issue-to-merge for issues not labeled `uncertain`, subject to exact-head CI and source review.
- Releases/tags, production deployment, security/permission changes, paid services, licensing decisions and destructive actions require separate owner approval.

## Decisions
- Preserve an immutable original frame before mutable transforms; first adapter copies because lifetime guarantees are absent.
- Live path isolation is non-negotiable; bounded queues and measurable overflow behavior required.
- Repository memory preserves conclusions, evidence, failed approaches, constraints and open questions—not private chain-of-thought, secrets or raw chat logs.

## Lessons and open questions
- New CTest targets must also be added to explicit CI build-target lists. PR #58 initially missed this; adding `fpv-frame-snapshot-test` fixed it, and exact-head run #49551234303 passed.
- Find the precise pre-transform snapshot insertion point in Server::frame_processing_thread().
- Measure copy cost at intended resolutions/FPS; do not assume it is negligible.
- Determine required metadata (colorimetry, stride, plane layout, source identity, transform provenance) before freezing a future FrameRef contract.
- Choose consumer-specific bounded queue policies; never block live producer for a slow sink.
- Correlate raw/processed frames by sequence/timestamp and provenance.
- Complete storage fault injection, crash-recovery tests and named hardware qualification.


## Raw/processed frame fan-out and consumer worker — 2026-12-15
- PR #70 merged as `51a36b78e0fb360c00f1c15ae6f1483a2535de97`; exact PR head `b174efde053a1cc1c455b0b8e5cacdd3a7a13081`; [run #49579129492](https://github.com/wildblue/wbstreamingserver/actions/runs/49579129492) passed x86_64, aarch64 and Fedora 45.
- Raw frames are published immediately after `VideoCapture::capture_frame()` returns its owned frame and before mutable transforms. Processed frames are published after lens correction/motion/object detection/compression and before encoding.
- Each branch owns an independent `FrameFanout` and bounded consumer queues. One immutable snapshot copy is shared within each active branch; no subscribers means no pixel copy. Raw/processed queues, limits and drop counters are independent.
- Snapshot metadata now preserves `is_keyframe` in addition to dimensions, pixel format, capture timestamp, sequence and const pixel bytes.
- Server shutdown closes active branch queues after the producer thread stops; queues drain accepted frames and wake waiting consumers. Fan-outs remain reusable for fresh subscriptions after restart.
- `FrameConsumerWorker` is one-shot and sink-agnostic. It runs one callback on a dedicated thread, drains on stop, counts callback exceptions and reports sequence plus `std::exception_ptr` to an optional error observer. Callbacks must return in bounded time; arbitrary C++ callbacks cannot be forcibly cancelled.
- CTest passed 13/13 on both x86_64 and aarch64, including `raw-frame-fanout` and `frame-consumer-worker`. Package build/lifecycle, H.264/H.265 RTP/UDP decode, impairment tests and Fedora 45 native RPM qualification also passed.
- Important limit: snapshot copying and short queue mutex operations remain on the frame-processing thread when subscribers are active. No zero-copy/DMA-BUF, actual raw recorder, AI sink, worker registry, target hardware performance or A733 NPU qualification is established.
- The initial worker header/test were accidentally committed directly to main before their CI registration due an omitted branch selector. PR #70 added the error-reporting contract, CMake/CI registration and validated the complete combined tree. No existing files were overwritten or deleted by those initial file creations.

## User-directed personal history separation — 2026-12-15
- PR #64 merged as `f1fc581447ea56cc1b40bed917f951733d39e852`, adding top-level `USER_HISTORY.md` outside `.memory/`.
- This file is reserved for user-designated personal/project history, not assistant-authored engineering notes. Trigger is the user's explicit phrase **“Preserve this in LTM”** or an unmistakable equivalent. No user entry has been designated yet.
- Preserve user meaning faithfully, append-only with stable IDs/date/type/status/source context; corrections are new linked entries. Public-repository secrets, credentials and sensitive/private personal information must never be archived.


## Fan-out benchmark and capture timestamp provenance — 2026-12-15
- PR #72 merged as `51b2e275f40babc676261514c95e7d2bffd3832a`; exact-head run #49581790892 passed x86_64, aarch64 and Fedora 45.
- `tools/benchmark_frame_fanout.cpp` compares no subscriber, one consumer and two consumers at 640x480, 1280x720, 1920x1080 and 3200x1200 YUV420. It reports mean/p50/p95/p99 publish latency, publish-only frames/s, full synchronous loop frames/s including queue drain, publish-only copied MiB/s, snapshot copies and accepted deliveries. CI uploads per-architecture diagnostics. Hosted-runner measurements varied significantly between runs; they are not target-board or end-to-end performance claims.
- PR #76 merged as `5337e64f092de019bdb99d3f4aca2fbe2b9e563b`; exact-head run #49584779414 passed x86_64, aarch64 and Fedora 45. Both architecture suites passed 14/14 CTests, including `frame-timestamp-metadata`.
- `VideoFrame::timestamp` remains in microseconds. `FrameTimestampKind` preserves Unknown, Monotonic or Copied. Copied means the driver copied the timestamp from the corresponding output buffer; it does not identify the underlying clock domain. `FrameTimestampSource` preserves Unknown, EndOfFrame or StartOfExposure. Sample-image fallback uses `steady_clock` and is marked Monotonic/Unknown-source. `FrameSnapshot` copies this metadata. No clock conversion, calibration or stereo sync is implemented.
- Stereo gap found: `DualCameraManager::capture_stereo_frames()` calls camera1 then camera2 sequentially and does not pair by timestamp/sequence. `frame_sync_worker()` also captures sequentially and stores the latest pair without matching. `sync_latency_ms_` measures operation duration, not inter-camera skew. Next task should preserve left/right timestamp kind/source/sequence in `StereoFrame`, then implement explicit pairing policy and skew metrics.


## Stereo per-camera timing retention — 2026-12-15
- PR #78 merged as `1bb61dd04e8918245508ca71b278f1de22e56017`; exact-head run #49586783036 passed x86_64, aarch64 and Fedora 45. Both architectures passed 15/15 CTests, including `stereo-frame-timing`.
- `StereoFrame` now retains left/right original capture timestamp values, `FrameTimestampMetadata` (timestamp kind and source), and per-camera sequence numbers. Single-camera mode clears absent right-camera timing fields.
- The composite `StereoFrame.timestamp` is generated after both source frames are captured and converted to `cv::Mat`; it is marked steady_clock/Monotonic and is a processing timestamp, not a sensor exposure timestamp.
- This is provenance retention only. `DualCameraManager::capture_stereo_frames()` still captures camera1 then camera2 sequentially; `frame_sync_worker()` still captures sequentially and stores the latest pair without timestamp/sequence matching. `sync_latency_ms_` measures capture-and-conversion operation duration, not inter-camera skew.
- Next stereo task: define and test explicit timestamp/sequence pairing policy, maximum skew thresholds, stale-frame handling and actual skew metrics. Do not claim synchronized stereo until this is implemented and hardware-tested.
