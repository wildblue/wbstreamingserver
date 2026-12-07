# WFB-NG integration design

**Research date:** 2026-12-07  
**Status:** Architecture recommendation; no WFB-NG code has been integrated and no radio interoperability is claimed.

## Executive decision

Integrate WFB-NG as an external transport service using its documented UDP/RTP interfaces. Do not copy its radio packet format, FEC, encryption, or raw 802.11 implementation into this project.

The FPV Streamer should own camera capture, pixel conversion, video encoding, RTP packetization, configuration, and stream health. WFB-NG should own monitor-mode Wi-Fi, radio packet injection/capture, FEC, encryption, and radio-link telemetry.

This keeps the project aligned with the upstream implementation and avoids creating a second, incompatible WFB-NG implementation.

## Verified upstream facts

1. WFB-NG maps RTP/UDP packets to IEEE 802.11 radio packets rather than treating the video as an unframed byte stream. Its README describes a 1:1 RTP-to-radio-packet mapping and supports video such as H.264/H.265 carried inside RTP. See the [upstream README](https://github.com/svpcom/wfb-ng).
2. The reference topology is an RTP/UDP sender feeding wfb_tx, across the radio link to wfb_rx, which forwards recovered UDP packets to a local receiver. The [wfb_tx/wfb_rx reference](https://github.com/svpcom/wfb-ng/wiki/wfb_tx-and-wfb_rx-reference) documents the UDP ports and radio-port selector.
3. WFB-NG adds Reed-Solomon FEC and libsodium encryption/authentication. The [2026 transport standard draft](https://github.com/svpcom/wfb-ng/blob/master/doc/wfb-ng-std-draft.md) describes the wire protocol, but is explicitly a draft; use the reference implementation as the interoperability authority.
4. The upstream README FAQ documents UDP input packets up to 3993 bytes, while upstream release notes recommend keeping production payloads at or below approximately 1448 bytes for broad compatibility. Treat the usable payload size as a version/configuration-dependent limit; never hard-code the largest experimental value.
5. The upstream project documents official support for RTL8812AU and RTL8812EU adapters, requiring patched drivers; the 24.08 release notes list RTL8812EU as stable and cite a specific tested module. Some RTL8812EU modules have only 5 GHz RF paths, so do not assume 2.4 GHz operation from the chipset name alone. See [Wi-Fi hardware](https://github.com/svpcom/wfb-ng/wiki/WiFi-hardware) and [release 24.08 notes](https://github.com/svpcom/wfb-ng/releases).
6. The upstream README lists amd64, arm32v7, arm64v8, and mips64le among tested build platforms; it does not list 32-bit MIPS 24K-class targets such as mips_24kc. Generic Linux support is not proof that a low-memory MIPS router can run the Python control plane and radio services. Do not claim GL-AR300M support without a separate build/runtime investigation.
7. WFB-NG is GPLv3-or-later. This repository currently declares MIT. The [upstream license page](https://github.com/svpcom/wfb-ng/wiki/License-and-Support) and distribution model must be reviewed before bundling binaries or linking code. A separate-process integration is the preferred initial design, but redistribution still requires GPL compliance review.

## Why the current UDP sender is not ready for WFB-NG

The current sender takes encoded elementary-stream bytes and splits them into arbitrary UDP chunks. That is not equivalent to RTP packetization.

WFB-NG expects each UDP datagram to be a meaningful packet boundary. For H.264, use RTP payloading (RFC 6184) with correct sequence numbers, timestamps, marker bits, NAL fragmentation, and periodic codec parameter sets. A receiver must be able to depayload RTP and decode the video.

Therefore:
- Do not point the current raw-chunk sender at wfb_tx and claim WFB-NG support.
- Build a reusable RTP packetization/output layer first.
- Keep ordinary UDP as a separate, explicitly named transport mode.
- Reuse the same RTP packets for ordinary UDP receiver tests and for the WFB-NG UDP input socket.

## Proposed data path

`V4L2 camera`
→ `pixel conversion to YUV420P`
→ `FFmpeg H.264/H.265 encoder`
→ `RTP packetizer`
→ `UDP localhost socket`
→ `wfb_tx`
→ `raw Wi-Fi radio`
→ `wfb_rx`
→ `UDP localhost socket`
→ `RTP depayloader`
→ `video decoder/display`

FPV Streamer should not need raw Wi-Fi privileges. The separately managed WFB-NG service can own monitor mode and radio capabilities.

## Proposed configuration contract

Add an explicit transport mode only after RTP packetization exists:

- `stream.protocol=udp`: RTP/UDP to a configured receiver address and port.
- `stream.protocol=wfb-ng`: RTP/UDP to a local `wfb_tx` input port.
- `stream.wfb.radio_port`: explicit unidirectional stream identifier, configured identically at TX/RX.
- `stream.wfb.tx_interface`: radio interface managed by WFB-NG, not by the video encoder.
- `stream.wfb.tx_key_path`: protected key-file path; never store key contents in the repository or logs.
- FEC `k/n`, bandwidth, MCS and channel settings should initially remain in WFB-NG's own config/service. Avoid duplicating radio tuning controls until a supported control API is defined.

Use explicit ports and radio-port values on both sides. Upstream versions/documentation have different defaults; relying on defaults invites silent mismatches.

## Integration strategy

### Phase 1 — RTP groundwork (no radio hardware required)
- Add H.264 RTP packetization using FFmpeg's supported RTP muxing/packetization facilities.
- Add a loopback RTP receiver test that depayloads and decodes at least one frame.
- Validate MTU boundaries and ensure one RTP packet fits the deployed WFB-NG payload budget.
- Preserve the existing synthetic server-to-receiver test as a regression gate.

### Phase 2 — External WFB-NG process adapter
- Detect required `wfb_tx` binary and supported version.
- Validate config, interface and protected key-file presence before starting.
- Start/stop/monitor the process with bounded shutdown and clear logs.
- Send RTP datagrams to the configured local UDP port.
- Do not generate keys automatically over existing keys; do not overwrite or log private key files.

### Phase 3 — Ground-station interoperability
- Configure a separate `wfb_rx` instance to forward recovered UDP packets to the RTP receiver.
- Verify matching link domain, radio port, keys, channel, bandwidth and FEC parameters.
- Decode actual received video and capture WFB-NG link statistics.

### Phase 4 — Hardware qualification
- Test the actual adapter, patched driver, kernel and radio band on both ends.
- Validate packet loss, FEC recovery, sustained throughput, latency, thermal/power behavior and reconnects.
- Record exact adapter/module and driver revision. A chipset label alone is insufficient evidence.

## Acceptance gates

| Gate | Required proof |
|---|---|
| RTP packetizer | Unit tests for sequence/timestamp/fragmentation and an FFmpeg RTP receiver decode |
| MTU safety | Tests prove configured datagrams remain within the deployed WFB-NG payload limit |
| Process adapter | Start/stop/restart, missing binary, bad config, dead process and socket error tests |
| WFB-NG interoperability | Real wfb_tx ↔ radio ↔ wfb_rx link passes video decode with the same keys and radio-port configuration |
| RF reliability | Measured FEC recovery, loss, throughput, latency and long-run stability on actual hardware |
| Release | GPLv3 distribution obligations and the project's MIT/WFB-NG packaging boundary reviewed |

## Known risks and blockers

- GPLv3 upstream component vs this repository's MIT license: legal/distribution review required before shipping WFB-NG binaries or linking its code.
- Patched driver requirement: generic kernel driver presence does not establish injection support.
- RTL8812EU product variants and bands differ; upstream lists supported modules and caveats. Validate the exact adapter rather than assuming every RTL8812EU board works.
- No radio hardware is available in hosted CI. CI can validate RTP and process orchestration, not RF interoperability.
- Current raw UDP chunking is not RTP and must not be used as the WFB-NG integration interface.

## References

- [WFB-NG upstream repository and README](https://github.com/svpcom/wfb-ng)
- [WFB-NG data transport standard draft](https://github.com/svpcom/wfb-ng/blob/master/doc/wfb-ng-std-draft.md)
- [wfb_tx / wfb_rx CLI reference](https://github.com/svpcom/wfb-ng/wiki/wfb_tx-and-wfb_rx-reference)
- [WFB-NG Wi-Fi hardware matrix](https://github.com/svpcom/wfb-ng/wiki/WiFi-hardware)
- [WFB-NG license and support](https://github.com/svpcom/wfb-ng/wiki/License-and-Support)
