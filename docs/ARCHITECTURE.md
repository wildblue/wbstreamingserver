# Architecture and critical data path

## Intended runtime flow

~~~text
Camera (V4L2) or deterministic test source
        |
        v
Frame capture / pixel format conversion
        |
        v
Optional image processing, detection and (planned) low-light enhancement
        |
        v
Video encoder (software baseline; hardware backends later)
        |
        v
Transport (UDP baseline; WFB-ng adapter planned)
        |
        v
Receiver / decoder / display
~~~

The first release gate is to prove this complete path, not to maximize the number of feature modules.

## Current implementation boundaries

- **Capture:** V4L2 single-planar capture, stride-aware pixel conversion and sample-image fallback exist. Hosted tests cover synthetic formats and error paths; physical camera qualification is still open.
- **Encoding:** FFmpeg software H.264 and H.265 encoding are the verified baseline. Hardware encoder paths remain unqualified and must fail closed rather than report success without valid codec output.
- **Transport:** The mainline supports raw elementary-stream UDP plus H.264 Annex-B RTP/UDP (RFC 6184) and HEVC RTP/UDP (RFC 7798). Hosted x86_64/aarch64 tests demonstrate actual server-to-FFmpeg receiver decode for H.264 and H.265. Packetizer CTests and an eight-second deterministic impairment test cover packet structure, sequence accounting, loss, duplication, reordering and jitter. Long-run reliability, recovery, RF and upstream WFB-NG interoperability remain unverified.
- **WFB-ng:** Not implemented. The planned integration is an RTP/UDP endpoint connected to the upstream-managed WFB-NG service/profile. Upstream `wfb-server` owns radio/interface initialization and `wfb_tx` process supervision; do not duplicate that lifecycle or call ordinary RTP WFB-NG.
- **Web/API:** Treat management interface as a separate subsystem. It must not be required for the core video path to start and stream.
- **Detection/recording:** Optional modules. They must be isolated so disabled features do not add latency or prevent streaming.

## Interface principles

1. Capture emits timestamped frames with explicit pixel format, dimensions, and ownership/lifetime rules.
2. Encoder accepts a frame and returns encoded packets with codec metadata and timestamps; initialization must fail clearly when unavailable.
3. Transport accepts encoded packets, not arbitrary raw camera buffers.
4. Each transport declares MTU/packetization, ordering, reliability/FEC, and receiver expectations.
5. Metrics distinguish capture, encode, queue, send, and receiver/decode timing.
6. Optional processing is bypassable and measured independently.

## Planned seams for parallel implementation

- IVideoSource: physical V4L2 and deterministic synthetic/test source.
- IVideoEncoder: FFmpeg baseline and later hardware implementations.
- IStreamTransport: UDP baseline and WFB-ng adapter.
- A small test harness connecting these interfaces without web UI or optional detection.

Do not introduce a large abstraction framework before the end-to-end test establishes which contracts are actually needed. Propose interfaces first; keep initial contracts minimal.


## Planned low-light enhancement and recording fan-out

[Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29) defines an optional low-light frame transform before encoding. The intended design is:

```text
V4L2 capture
    |
    +----> original/raw frame queue --------------------> raw recording (when enabled)
    |
    v
optional low-light enhancement (CPU reference / A733 NPU backend)
    |
    +----> enhanced recording (when enabled)
    |
    v
encoder -> RTP/UDP stream
```

This is a target architecture, not current functionality. The current server does not yet have a complete FFmpeg recording/muxing component; RecordingConfig and status text are not proof that files are written. Implement that separately under [Issue #32](https://github.com/wildblue/wbstreamingserver/issues/32). Keep the raw path available so enhancement artifacts never destroy source evidence. The model backend must be optional and capability-detected; a missing or incompatible NPU runtime must fall back to CPU or bypass without preventing capture/streaming. Avoid copying proprietary NPU runtime binaries into the repository without explicit redistribution rights.

Acceptance must include paired raw/enhanced clips, reference-image quality scores where available, no-reference quality metrics, temporal flicker tests, end-to-end latency/FPS, memory and CPU/NPU utilization on a named A733 board. Hosted CI can test the CPU reference and mocked backend only.


## Planned low-light enhancement and recording fan-out

[Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29) defines an optional low-light frame transform before encoding. The intended design is:

```text
V4L2 capture
    |
    +----> original/raw frame queue --------------------> raw recording (when enabled)
    |
    v
optional low-light enhancement (CPU reference / A733 NPU backend)
    |
    +----> enhanced recording (when enabled)
    |
    v
encoder -> RTP/UDP stream
```

This is a target architecture, not current functionality. Keep the raw path available so enhancement artifacts never destroy source evidence. The model backend must be optional and capability-detected; a missing or incompatible NPU runtime must fall back to CPU or bypass without preventing capture/streaming. Avoid copying proprietary NPU runtime binaries into the repository without explicit redistribution rights.

Acceptance must include paired raw/enhanced clips, reference-image quality scores where available, no-reference quality metrics, temporal flicker tests, end-to-end latency/FPS, memory and CPU/NPU utilization on a named A733 board. Hosted CI can test the CPU reference and mocked backend only.


## Opt-in timestamp-based stereo capture

Timestamp pairing is an explicit opt-in path in `DualCameraManager`. The legacy sequential path remains the default and is used whenever `stereo.timestamp_pairing=false`. Enabling timestamp pairing requires both `stereo.enable=true` and an explicitly configured `stereo.max_pair_skew_us`; there is deliberately no inferred skew default. `stereo.pair_queue_capacity` bounds pending candidates per camera. The independent `stereo.pair_wait_timeout_ms` is the consumer wait limit and does not alter timestamp eligibility.

`VideoCaptureFrameSource` adapts the existing non-blocking V4L2 dequeue operation to `IVideoFrameSource`. The timestamp-pairing path refuses sample-image fallback because file-backed sample generation does not satisfy the live non-blocking camera-source contract. If a pair cannot be produced before the consumer timeout, the call reports no frame; it never falls back to sequential pairing. Timestamp metadata that is unknown, copied, or from incompatible capture points remains ineligible under the existing pairer/validator policy.

The coordinator owns neither camera devices nor a worker thread. `DualCameraManager` owns the camera adapters and coordinator, destroys them before the camera instances, and serializes capture calls against shutdown. The existing legacy frame-sync worker is not started in timestamp-pairing mode, avoiding two consumers racing to dequeue from the same camera. Pair selection and pixel conversion remain separate. A returned stereo frame retains the original per-camera timestamps, metadata and sequences. This software pairing policy does not synchronize sensor exposure; named-device hardware qualification is still required.


The caller-owned `StereoCaptureWaiter` applies a bounded consumer wait and cooperative stop token around the synchronous coordinator. Timeout and cancellation are separate from the pairer's maximum timestamp skew. The waiter creates no thread; it polls at a bounded interval and returns no pair on timeout or stop. Its fake-source tests cover delayed pair readiness, timeout and stop cancellation. `DualCameraManager` sets the stop token before stopping or destroying its capture graph, so shutdown does not have to wait for the full consumer timeout.
