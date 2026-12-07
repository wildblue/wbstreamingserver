# Architecture and critical data path

## Intended runtime flow

~~~text
Camera (V4L2) or deterministic test source
        |
        v
Frame capture / pixel format conversion
        |
        v
Optional image processing and detection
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

- **Capture:** V4L2 capture plus sample-image fallback exists. The processing loop now actively polls capture rather than waiting on a callback that capture itself would need to trigger.
- **Encoding:** FFmpeg software encoding is the safe baseline. The hardware abstraction must not report success until a backend produces valid codec output.
- **Transport:** Two explicit modes now exist in draft PRs: legacy raw elementary-stream bytes over UDP and H.264 Annex-B RTP/UDP (RFC 6184 single-NAL/FU-A). Hosted x86_64/aarch64 tests demonstrate actual server-to-FFmpeg receiver decode for both. RTP packet headers and FU-A edge cases also have dedicated CTest coverage. Loss/reordering, jitter and long-run reliability remain unverified.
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
