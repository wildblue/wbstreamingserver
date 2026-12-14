# Recording pipeline design and implementation status — Issue #32

**Status:** Partial implementation. Processed/encoded software H.264/H.265 recording is implemented and CI-tested; the full Issue #32 acceptance criteria remain open.  
**Updated:** 2026-12-14  
**Parent integration:** [Issue #29 low-light enhancement](https://github.com/wildblue/wbstreamingserver/issues/29)

## Verified current frame and recording path

The current single-camera path in `src/server/server.cpp` is:

1. `VideoCapture::capture_frame()` produces a `VideoFrame`.
2. Optional lens correction, motion/object detection and `CompressionEngine::process_frame()` operate on the mutable processing frame. The transforms still modify `frame.data` in place.
3. `VideoEncoder::encode_frame()` produces an `EncodedFrame`.
4. The live stream send is attempted when connected.
5. When recording is enabled, the same encoded packet is passed to `VideoRecorder::enqueue()`. The recorder's bounded queue and worker thread own muxing and disk I/O; the frame-processing thread does not write the file.

The recorder is initialized only when recording is enabled. Initialization/storage failure is reported but does not intentionally stop the live streaming path. On shutdown the frame producer is stopped before the recorder queue is drained and the active segment is finalized.

## Implemented milestone 1

PR #36 is merged as `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`.

- Dedicated asynchronous `VideoRecorder` worker and bounded queue.
- Queue is bounded by packet count and total queued bytes; drop counters expose rejected/dropped work. The queue's behavior under sustained slow/damaged storage still needs stress testing.
- Software-encoded H.264 and H.265 packets are muxed to MPEG-TS.
- `EncodedFrame` now carries codec ID, 90 kHz PTS/DTS/duration, keyframe flag and encoded bytes. The recorder validates timestamp ordering, including the first packet; the current no-B-frame software path requires PTS/DTS equality.
- Segments are written with a `.partial` suffix and renamed only after trailer/close succeeds. A segment without a valid muxer header is not promoted to a finalized `.ts` file.
- Recording is disabled by default. Current `RecordingConfig` defaults include:
  - output directory: `/var/lib/wbstreamer/recordings`;
  - container: `mpegts`;
  - max segment size: 500 MB;
  - max segment duration: 300 seconds;
  - queue limit: 30 packets and 64 MiB;
  - automatic retention deletion: disabled.
- MP4 is not implemented by this milestone. Do not select it as a supported container.
- Automatic retention deletion remains disabled and unimplemented.

## Exact validation evidence

- Exact PR head `532e05fa80223959a33927288fff81ac7826a68b` passed [Actions run #49248685610](https://github.com/wildblue/wbstreamingserver/actions/runs/49248685610) on x86_64 and aarch64.
- Both architecture jobs passed all eight CTests, including:
  - direct H.264/H.265 MPEG-TS muxing and independent FFmpeg decode;
  - invalid first-packet DTS/PTS rejection;
  - normal server recording lifecycle with FFprobe codec/dimensions/frame count and independent FFmpeg decode of the finalized recording.
- The same run passed package build/metadata, package install/config-preserving upgrade, CLI smoke test, H.264/H.265 RTP receiver decode, and RTP impairment/sustained receiver tests.
- Post-merge main head `3de312c3a5a1808f258463d4b66ccb42b34f9ef9` passed [Actions run #49249350451](https://github.com/wildblue/wbstreamingserver/actions/runs/49249350451) on both architectures.
- These are hosted Ubuntu 24.04 CI tests using deterministic sample-image fallback. They do not constitute physical-camera, target-board, RF/WFB-NG or hardware-encoder validation.

## Explicitly not implemented or not yet qualified

### Raw and processed frame semantics

The current transforms still mutate the captured `VideoFrame` in place. The recorder receives the encoded processed stream; there is no preserved immutable raw-frame snapshot, named `raw`/ `processed` recording source selector, or separate raw recording encoder. Do not expose a raw-recording configuration option until this path exists.

Recommended follow-up:
1. Preserve an immutable raw snapshot immediately after capture.
2. Keep the mutable processed frame for the live pipeline.
3. Add an explicit recording source selection.
4. Use a separate encoder context for raw recording; do not reuse the processed stream encoder after it has consumed transformed frames.
5. Coordinate the shared frame interface with Issue #29 before editing the processing pipeline.

### Storage, rotation and failure qualification

The code has segment size/duration thresholds and a bounded queue, but dedicated tests are still required for:
- size/time rotation at safe keyframe boundaries and packet duration/timestamp continuity across segments;
- queue saturation, memory bounds, drop counters and live-stream progress under deliberately slow storage;
- disk full, permission loss, short writes, muxer failure and recoverable partial-file behavior;
- shutdown while the filesystem is slow or wedged;
- service-user directory permissions, package defaults and long-running soak behavior.

Do not claim these behaviors are fully qualified merely because the normal lifecycle test passes. Do not add automatic deletion until an explicit safe retention policy and disposable-storage tests exist.

### Hardware encoders and target devices

Only the software-encoded H.264/H.265 path is currently covered by recorder tests. Each hardware backend must populate valid codec and timing metadata and be tested on its named target board before hardware recording is enabled. Cross-architecture hosted CI is not board qualification.

## Remaining implementation sequence

1. **Raw/processed fan-out:** preserve raw capture data and add a separate raw recording encoder.
2. **Rotation/timing:** test duration/size rotation, keyframe boundaries, frame rate, duration and monotonic packet timestamps across segment boundaries.
3. **Queue/backpressure:** add deterministic saturation and slow-storage tests; verify live streaming remains independent and drop/queue metrics are observable.
4. **Storage fault handling:** inject disk-full, permission, write and muxer failures; verify partial-file semantics and bounded shutdown.
5. **Service/storage contract:** verify service-user permissions, disabled-by-default behavior, storage quotas and explicit retention policy.
6. **Hardware qualification:** validate packet metadata and muxing for each supported hardware encoder on actual boards.

## Configuration and safety policy

Keep recording disabled by default. Keep automatic retention deletion disabled until explicitly designed, reviewed and tested. Keep unsupported containers and unqualified hardware backends rejected rather than silently falling back. Any recording failure must remain isolated from the live streaming path.

Issue #32 remains open until its raw/processed, rotation, failure, backpressure and service acceptance criteria have evidence.
