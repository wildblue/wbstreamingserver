# WFB-NG integration design

**Research date:** 2026-12-07  
**Status:** Phase 1 H.264 RTP/UDP groundwork is implemented in PR #10 and passed hosted x86_64/aarch64 receiver decode in [run #47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536). PR #12 adds packet-level RTP/FU-A validation and passed on both architectures in [run #47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770). Dedicated packetizer edge-case tests and radio interoperability remain open. No WFB-NG process adapter or radio interoperability is implemented or claimed.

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

The legacy `stream.protocol=udp` sender takes encoded elementary-stream bytes and splits them into arbitrary UDP chunks. That is not equivalent to RTP packetization. PR #10 adds a separate `stream.protocol=rtp` mode for H.264 Annex-B input; that mode is the starting point for WFB-NG, but it does not start or configure WFB-NG.

WFB-NG expects each UDP datagram to be a meaningful packet boundary. For H.264, use RTP payloading (RFC 6184) with correct sequence numbers, timestamps, marker bits, NAL fragmentation, and periodic codec parameter sets. A receiver must be able to depayload RTP and decode the video.

Therefore:
- Do not point the legacy `stream.protocol=udp` raw-chunk sender at wfb_tx and claim WFB-NG support.
- Use `stream.protocol=rtp` for the current H.264 RTP/UDP path.
- Keep raw UDP and RTP/UDP as distinct, explicitly named modes.
- Reuse the same RTP packets for ordinary UDP receiver tests and, after adapter implementation, the WFB-NG UDP input socket.

## Proposed data path

`V4L2 camera`
→ `pixel conversion to YUV420P`
→ `FFmpeg H.264 encoder`
→ `RFC 6184 H.264 RTP packetizer`
→ `UDP localhost socket`
→ `wfb_tx`
→ `raw Wi-Fi radio`
→ `wfb_rx`
→ `UDP localhost socket`
→ `RTP depayloader`
→ `video decoder/display`

FPV Streamer should not need raw Wi-Fi privileges. The separately managed WFB-NG service can own monitor mode and radio capabilities.

## Proposed configuration contract

Current transport modes:

- `stream.protocol=udp`: legacy raw elementary-stream bytes over UDP; not WFB-NG compatible.
- `stream.protocol=rtp`: H.264 Annex-B packetized as RTP/UDP to the configured receiver address and port; implemented in PR #10.

Future integration mode:

- `stream.protocol=wfb-ng`: an explicitly configured RTP/UDP endpoint integrated with an already configured WFB-NG service/profile. The first implementation should not independently manage radios or launch `wfb_tx`; it should validate the external service contract and send RTP to its configured UDP input port. Any direct subprocess backend requires a separate design and opt-in setting.
- `stream.wfb.radio_port`: explicit unidirectional stream identifier, configured identically at TX/RX.
- `stream.wfb.tx_interface`: radio interface managed by WFB-NG, not by the video encoder.
- `stream.wfb.tx_key_path`: protected key-file path; never store key contents in the repository or logs.
- FEC `k/n`, bandwidth, MCS and channel settings should initially remain in WFB-NG's own config/service. Avoid duplicating radio tuning controls until a supported control API is defined.

Use explicit ports and radio-port values on both sides. Upstream versions/documentation have different defaults; relying on defaults invites silent mismatches.

## Integration strategy

### Phase 1 — RTP groundwork (initial implementation verified)
- Implement H.264 Annex-B RTP packetization using RFC 6184 single-NAL and FU-A payloads, payload type 96, 90 kHz timestamps and a 1200-byte packet ceiling. Done in PR #10.
- Pass loopback RTP receiver decode on x86_64 and aarch64. Done in [run #47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536).
- Add packet-level header/sequence/timestamp/marker/FU-A validation before forwarding to FFmpeg. Passed in PR #12 on x86_64 and aarch64 ([run #47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770)).
- Add dedicated packetizer edge-case tests for 3/4-byte Annex-B start codes and sequence wrap, and confirm the exact payload ceiling for the deployed WFB-NG release. Still open.
- Preserve the synthetic server-to-receiver test as a regression gate.

### Phase 2 — WFB-NG service integration (revised after upstream source audit)
- Integrate with the upstream-managed WFB-NG service/configuration model rather than independently spawning `wfb_tx` as the default path. The current upstream `wfb-server` control plane prepares interfaces, applies radio settings and starts the configured TX/RX services; its `udp_direct_tx` service owns the `wfb_tx` subprocess and its command-line arguments.
- The FPV Streamer should act as an RTP/UDP producer only: send to the explicitly configured local UDP listener port used by the WFB-NG `udp_direct_tx` service.
- Provide a documented, versioned configuration check for the matching WFB-NG profile/stream, including UDP listen port, transmit stream/radio port, link domain, keypair path, interface name, FEC and radio parameters.
- Prefer a read-only health/status integration with the existing service manager/API or a documented systemd dependency. Do not silently rewrite the user's `/etc/wifibroadcast.cfg`, change Wi-Fi channel/region/power, or take ownership of monitor-mode interfaces.
- If a direct `wfb_tx` mode is later required for constrained deployments, treat it as a separate opt-in backend with an explicit contract for interface preparation, key handling, FEC parameters, version detection and shutdown. It must not bypass WFB-NG's required radio initialization.
- Never generate keys over existing keys, overwrite private key files, or log key contents.

### Phase 3 — Ground-station interoperability
- Configure a separate `wfb_rx` instance to forward recovered UDP packets to the RTP receiver.
- Verify matching link domain, radio port, keys, channel, bandwidth and FEC parameters.
- Decode actual received video and capture WFB-NG link statistics.

### Upstream process ownership boundary

The current upstream implementation separates the control plane from the radio data plane. `wfb-server` reads profile/stream configuration, initializes Wi-Fi interfaces and starts service processes. For a `udp_direct_tx` stream, the service layer builds and supervises the `wfb_tx` command, including UDP listen port, stream/radio port, keypair, bandwidth, guard interval, STBC/LDPC/MCS, FEC and link ID. This is materially different from treating `wfb_tx` as a standalone generic child process. The integration must therefore target the WFB-NG service/configuration boundary and leave radio ownership with WFB-NG.

### Phase 4 — Hardware qualification
- Test the actual adapter, patched driver, kernel and radio band on both ends.
- Validate packet loss, FEC recovery, sustained throughput, latency, thermal/power behavior and reconnects.
- Record exact adapter/module and driver revision. A chipset label alone is insufficient evidence.

## Acceptance gates

| Gate | Required proof |
|---|---|
| RTP packetizer | Hosted H.264 RTP/UDP receiver decode and packet-level header/FU-A validator passed on both architectures; dedicated edge-case unit tests still required |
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
- Current raw UDP chunking (`stream.protocol=udp`) is not RTP and must not be used as the WFB-NG integration interface.
- Current RTP mode is H.264-only, requires Annex-B input and does not provide WFB-NG process supervision, radio configuration, FEC, encryption or telemetry.

## References

- [WFB-NG upstream repository and README](https://github.com/svpcom/wfb-ng)
- [WFB-NG data transport standard draft](https://github.com/svpcom/wfb-ng/blob/master/doc/wfb-ng-std-draft.md)
- [wfb_tx / wfb_rx CLI reference](https://github.com/svpcom/wfb-ng/wiki/wfb_tx-and-wfb_rx-reference)
- [WFB-NG Wi-Fi hardware matrix](https://github.com/svpcom/wfb-ng/wiki/WiFi-hardware)
- [WFB-NG license and support](https://github.com/svpcom/wfb-ng/wiki/License-and-Support)


## Upstream architecture correction — 2026-12-07

The original Phase 2 wording proposed directly starting/stopping `wfb_tx` as the default integration. An audit of current upstream `wfb_ng/services.py` and `wfb_ng/conf/master.cfg` shows that `wfb-server` is the control plane: it prepares radio interfaces and starts configured services; `udp_direct_tx` builds and supervises `wfb_tx` with the stream and radio parameters. The FPV Streamer should initially integrate at the external service/profile UDP endpoint, not independently take over the radio interface. This reduces duplicated radio lifecycle logic and avoids bypassing upstream configuration. Direct `wfb_tx` supervision remains a separately gated opt-in design, not the default.
