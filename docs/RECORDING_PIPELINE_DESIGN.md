# Recording pipeline design — Issue #32

**Status:** Source inspection and design proposal; recorder implementation not yet present  
**Updated:** 2026-12-08  
**Parent integration:** [Issue #29 low-light enhancement](https://github.com/wildblue/wbstreamingserver/issues/29)

## Verified current source path

The current single-camera path in `src/server/server.cpp` is:

1. `VideoCapture::capture_frame()` returns a `VideoFrame`.
2. Optional lens correction, motion detection, object detection and `CompressionEngine::process_frame()` operate on the same mutable frame.
3. `VideoEncoder::encode_frame()` produces one `EncodedFrame`.
4. If the stream is connected, `StreamManager::send_frame()` transmits the encoded data.

There is no recorder object, muxer, output file lifecycle or recording queue in this path. The recording configuration fields in `src/config/config_manager.h` and `config_manager.cpp` are configuration/status only; they do not produce files.

### Relevant contracts observed

- `VideoFrame` owns its pixel data in a `std::vector<uint8_t>`, with width, height, pixel format, timestamp, sequence and keyframe flag.
- `CompressionEngine::process_frame(VideoFrame&)` modifies `frame.data` in place.
- `EncodedFrame` owns encoded packet bytes and exposes a 90 kHz RTP timestamp, sequence and keyframe flag. It currently does not expose a complete FFmpeg packet object or DTS/duration.
- The software encoder uses FFmpeg with time base `1/fps`, `max_b_frames=0`, and maps packet PTS into a 90 kHz timestamp. The low-latency no-B-frame setting makes PTS/DTS equality a plausible first MVP contract, but it must be made explicit and tested rather than assumed for every future hardware backend.
- RTP packetization consumes Annex-B H.264/H.265 bytes. This is separate from container muxing.

## Proposed MVP architecture

### A. Keep the live stream path independent

Add a `VideoRecorder` component that owns:
- a dedicated worker thread;
- a bounded queue of immutable encoded-packet jobs;
- one FFmpeg output context for the active segment;
- segment rotation and file finalization;
- atomic health/statistics counters.

The frame-processing thread must never perform disk writes or container muxing. It may make one bounded enqueue attempt. A full queue must drop the recording packet according to a documented policy and increment a counter; it must never block the live stream waiting for storage.

The enqueue operation should be non-blocking or bounded by a very short lock acquisition. Queue limits should be configurable by both packet count and total queued bytes so a single large IDR frame cannot defeat a count-only limit.

### B. Record encoded output first

The first implementation should record the same encoded packet bytes that are sent to the live stream. This avoids a second encoder and ensures that the recording codec/quality matches the stream. It should work even when streaming is disconnected, provided recording is enabled.

Initial container recommendation: MPEG-TS for H.264/H.265 Annex-B packet input. It is stream-friendly and does not require the MP4-style AVC/HEVC extradata conversion path. Start with H.264 and H.265 only; reject unsupported codec/container combinations explicitly. MJPEG support should be added only with a tested muxer/container combination.

The recorder needs a typed codec identifier, dimensions, frame rate, bitrate and pixel format from configuration. Do not overload `EncodedFrame::codec_type`, which currently stores `AVMEDIA_TYPE_VIDEO` rather than an `AVCodecID`.

### C. Make packet timing explicit

Before muxing, extend the packet contract to carry enough timing data for FFmpeg:
- codec ID and stream parameters;
- PTS and DTS in a documented time base (or a canonical 90 kHz PTS plus explicit no-B-frame guarantee);
- packet duration;
- keyframe flag.

For the current software path, verify that packet PTS is monotonic and that the encoder's no-B-frame configuration yields valid DTS ordering. Hardware backends must populate the same contract or be rejected by the recorder until qualified.

Rescale timestamps into the output stream time base with FFmpeg rational helpers. Do not infer frame timestamps from wall-clock write time. Handle non-monotonic timestamps as a visible recording error; never silently write invalid timing.

### D. File lifecycle and failure handling

- Create directories safely and validate the configured path before accepting recording jobs.
- Use predictable timestamped filenames with collision-safe suffixes.
- Write to a temporary segment name and rename only after trailer write, AVIO close and successful finalization.
- Rotate by configured duration and maximum file size, preferably at a keyframe boundary.
- On clean shutdown, stop accepting packets, drain the queue within a bounded timeout, write trailer and close resources.
- On disk full, permission loss, muxer error or queue saturation, stop or mark the recording unhealthy without stopping the stream.
- Leave a clearly named recoverable partial file only when trailer finalization is impossible; report it as incomplete.
- Do not silently delete existing recordings. Retention/cleanup is a separate, explicitly configured policy.

### E. Raw and enhanced frame semantics

Current transforms mutate the captured `VideoFrame` in place. To support raw and enhanced recording correctly:

1. Preserve an immutable raw-frame snapshot immediately after capture and before any pixel-changing transform.
2. Keep the current mutable processing frame for the live pipeline.
3. Expose a named frame-source selection for recording: `raw` or `processed`.
4. If raw frames must be encoded independently from processed live output, use a separate recorder encoder context; do not feed raw pixels into the stream encoder after it has already been used for processed frames.
5. The future low-light stage from issue #29 must be a named transform between raw capture and processed encode, and its exact output must feed both processed streaming and processed recording.

The initial encoded-output MVP can deliver processed recording when the stream encoder is also the processed encoder. Raw recording is a follow-on milestone requiring the raw snapshot and independent recording encoder. Configuration must not claim raw mode until that path exists.

**Important existing-config hazard:** `RecordingConfig` currently contains `format="mp4"`, `auto_delete_old=true` and `max_days_to_keep=7`, but those fields are not currently implemented. Do not activate automatic deletion based on that legacy default. Before any retention feature is implemented, change deletion to explicit opt-in (default false), define a safe retention policy, and test it in disposable storage. The recorder must never silently delete footage. The MPEG-TS MVP proposal is a change from the unused `mp4` placeholder and should be made explicit in configuration/docs rather than silently reinterpreting the field.

## Suggested configuration model

Keep recording disabled by default. Proposed keys (names are illustrative until implementation):

- `recording.enable=false`
- `recording.directory=/var/recordings`
- `recording.container=mpegts`
- `recording.codec=match_stream`
- `recording.source=processed`
- `recording.segment_duration_seconds=300`
- `recording.segment_max_bytes=0` (disabled)
- `recording.queue_max_frames=30`
- `recording.queue_max_bytes=67108864`
- `recording.queue_overflow=drop_newest`

Reject unknown values and invalid combinations at config validation. Do not create a service-writable directory or change filesystem permissions implicitly without documenting the package/service behavior.

## Implementation sequence

1. **Packet contract:** add codec ID, PTS/DTS/duration and stream parameters; tests prove monotonic timestamps and keyframe metadata for H.264/H.265.
2. **Muxer unit:** implement a single-segment MPEG-TS writer around FFmpeg; synthetic encoded access units produce a playable file verified by FFprobe and decoded by FFmpeg.
3. **Bounded worker:** add queue limits, queue byte accounting, drop metrics, deterministic drain and shutdown.
4. **Server integration:** enqueue encoded output without waiting for disk; recording works with streaming disconnected.
5. **Rotation and failure tests:** duration/size rotation, disk-full/write-error simulation, permission errors, clean shutdown, partial-file semantics.
6. **Raw/processed fan-out:** preserve pre-transform frames and add a separate raw recording encoder; coordinate interface with issue #29 before editing shared frame-processing code.
7. **Hardware qualification:** validate packet metadata and muxing for each hardware encoder only on the actual supported board.

## Required tests and acceptance evidence

- Synthetic source creates H.264 and H.265 recordings on x86_64 and aarch64.
- FFprobe verifies codec, dimensions, frame rate, duration and monotonic packet timestamps.
- FFmpeg decodes the complete output and reports no corrupt/truncated stream.
- Tests cover queue saturation, bounded memory, drop counters, stream progress during slow/failing disk writes, rotation, clean shutdown, and recoverable partial segments.
- A disconnected stream does not prevent local recording.
- Raw and processed recordings are pixel-differentiable and each corresponds to the declared source path once raw mode is implemented.
- Package/service tests verify the service user can write only to the configured recording directory and recording remains disabled by default.

## Open design questions

- Is MPEG-TS acceptable as the first default container, or is a different target format required by the intended receiver/editor workflow?
- Should raw recording be implemented in the first recorder PR or a second stacked PR after the encoded recorder and packet contract are stable?
- What retention and storage quota policy should be exposed? Do not invent automatic deletion behavior.

This document is a design proposal based on source inspection. It does not claim that recording currently works.
