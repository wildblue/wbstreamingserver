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
