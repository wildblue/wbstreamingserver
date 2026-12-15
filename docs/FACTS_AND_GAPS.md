# Facts, gaps, and feature-claim register

**Last audited:** 2026-12-15  
**Policy:** This register overrides older optimistic feature lists in the README and legacy reports.

Status meanings:
- **Verified in CI** — automated evidence exists for the stated scope only.
- **Implemented, not end-to-end verified** — code exists, but real behavior has not yet been proven.
- **Partial / placeholder** — some scaffolding exists; do not present it as a working feature.
- **Planned** — accepted direction, not implemented.
- **Unknown** — not yet audited sufficiently.

## What is actually verified

| Capability | Status | Evidence / limit |
|---|---|---|
| CMake configure and compile | Verified in CI | x86_64 and aarch64 builds passed on the post-PR-50 main commit; see [run #49528216052](https://github.com/wildblue/wbstreamingserver/actions/runs/49528216052). |
| CTest regression suite | Verified in CI | Eight tests passed on x86_64 and aarch64, including V4L2 conversion, RTP packetizers, RTP impairment unit tests, recorder muxing and server recording E2E; same main run. |
| H.264/H.265 RTP/UDP receiver decode | Verified in CI | Server-to-independent-FFmpeg receiver tests passed on x86_64 and aarch64; same main run. This is the ordinary RTP/UDP path, not WFB-NG. |
| RTP impairment metrics | Verified in CI, local proxy scope | [PR #49 exact-head run #49526511225](https://github.com/wildblue/wbstreamingserver/actions/runs/49526511225) reports proxy residence latency, RFC 3550 jitter, throughput, recovered late packets and incomplete access-unit rate. This is not physical RF or camera-to-display latency. |
| Asynchronous FFmpeg recording MVP | Verified in CI, limited scope | Bounded worker queue, H.264/H.265 MPEG-TS muxing, partial-file finalization, queue backpressure, keyframe rotation and timestamp checks are covered by recorder CTests. Exact PR evidence: [#45 run #49522569692](https://github.com/wildblue/wbstreamingserver/actions/runs/49522569692), [#46 run #49523490471](https://github.com/wildblue/wbstreamingserver/actions/runs/49523490471), [#47 run #49524354961](https://github.com/wildblue/wbstreamingserver/actions/runs/49524354961), [#48 run #49525207888](https://github.com/wildblue/wbstreamingserver/actions/runs/49525207888). Real storage failure, crash recovery and hardware packet metadata remain unverified. |
| DEB/RPM package build and lifecycle | Verified in CI, scoped | x86_64 and aarch64 package builds/install/upgrade/rollback passed; native Fedora 45 x86_64 RPM lifecycle passed on the post-PR-50 main run. This does not qualify RHEL, Fedora aarch64 or every distro/runtime combination. |
| CLI help startup | Verified in CI | fpv-streamer --help passed on x86_64 and aarch64. This is only a smoke test. |

## Known non-features / misleading legacy claims

| Claim found in older descriptions | Current truth |
|---|---|
| WFB / WFB-ng transport is implemented | **False.** Current tested video path is ordinary RTP/UDP. Legacy custom packet/FEC code and local impairment tests do not prove WFB-ng interoperability. |
| Forward error correction is working | **Not established.** No verified compatible end-to-end FEC transport. |
| Production hardware encoders are supported | **False at present.** MMAL, MPP, RGA, and V4L2 paths were incomplete/placeholders and have been disabled in the active hardware encoder initialization path. |
| RGA is a video encoder | **False.** RGA is an image processing/2D acceleration engine, not a video codec encoder. |
| <30 ms end-to-end latency | **Unverified target.** Proxy residence and RTP jitter measurements are not instrumented camera-to-display measurements. |
| Raspberry Pi / Rockchip / SigmaStar / Allwinner production support | **Not established.** A generic aarch64 CI build is not proof for any specific board, kernel, camera, or vendor media stack. |
| Allwinner A733 NPU low-light enhancement is implemented | **False.** No validated A733 runtime/backend, legally cleared model bundle, or target-board result is established. |
| Object detection is enabled by default and trainable | **Not established.** Presence of detection classes/UI is not proof of a functioning training/inference product. |
| Web UI offers complete recording/model management | **Not established.** API/UI presence needs route-level, authentication/session and end-to-end tests. |
| Recording is production-ready and crash-recoverable | **False.** An asynchronous recording MVP exists, but actual disk-full/permission failures, interrupted-process recovery, raw/processed frame fan-out, long storage soak and hardware encoder metadata are still open. |
| 4K@30, 1080p@60, <1 MB binary | **Unverified claims.** Do not publish as achieved specifications without measurements. |

## Product direction (not a current feature list)

The project may ultimately provide:
- low-latency capture and H.264/H.265/MJPEG encoding;
- UDP for simple interoperability and WFB-ng for FPV radio links;
- board-specific hardware encoding where the vendor API is usable and maintained;
- camera selection, dual-camera capture, lens correction, optional motion/object detection;
- a web interface for configuration, metrics, and operational control.

These are goals, not commitments that every target board or codec will be supported.

## Rules for promoting a claim

A feature moves to verified only when there is:
1. a concrete acceptance test;
2. a reproducible test command or CI job;
3. evidence tied to a commit;
4. target-hardware validation where hardware-specific;
5. documentation of known limits.

Use planned when implementation has not started. Use prototype when code exists but is not integrated or validated.

## Evidence update — 2026-12-07

The following capabilities now have hosted synthetic evidence on x86_64 and aarch64 (all changes remain in open draft PRs):
- Actual server H.264 software encode to raw UDP and independent FFmpeg receiver decode: PR #7, run #47922329211.
- H.264 Annex-B RTP/UDP packetization and FFmpeg receiver decode: PR #10, run #47925492536.
- RTP v2 header/sequence/timestamp/marker/FU-A validation plus FFmpeg decode: PR #12, run #47927938770.
- Synthetic V4L2 single-planar pixel conversion: PR #11, run #47926281087.
- Strict HTTP parser/method regression suite: PR #9, run #47926020805.

These are hosted synthetic tests, not physical camera, RF/WFB-NG, named-board hardware-encoder, long-run packet-loss or production-security evidence. WFB-NG interoperability remains unimplemented; web management must remain localhost-only until authentication/session, CSRF and TLS deployment controls are complete.


## RTP packetizer unit-test evidence — 2026-12-07

PR #14 and [Actions run #47939249156](https://github.com/wildblue/wbstreamingserver/actions/runs/47939249156) passed on x86_64 and aarch64. The production packetizer now uses a socket-independent helper covered by CTest for Annex-B 3/4-byte start codes, multiple NAL units and marker placement, FU-A fragmentation/reconstruction, packet-size constraints, invalid NAL rejection, RTP header fields and sequence-number wrap. The existing actual-server → RTP/UDP → FFmpeg receiver decode test also passed. All changes remain in open draft PRs; no merge or release occurred.


## Allwinner A733 platform research — 2026-12-07

A733 silicon capability is distinct from usable Linux integration. Official specifications list H.264/H.265 hardware encoding up to 4K30 and MJPEG/JPEG up to 4K15. The identified Linux CedarC/VE2 CLI is H.264-only, tested on a specific Orange Pi Zero 3W image/kernel, uses /dev/cedar_dev_ve2 and /dev/dma_heap/system, and emits Annex-B from NV12 stdin. It is not a standard V4L2 M2M encoder. Vendor libraries/headers extracted from Radxa image have no written redistribution grant in that project. Do not package them. See docs/PLATFORM_SUPPORT.md and BLK-012. This is not current product support.
