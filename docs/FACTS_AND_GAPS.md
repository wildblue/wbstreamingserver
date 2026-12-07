# Facts, gaps, and feature-claim register

**Last audited:** 2026-12-07  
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
| CMake configure and compile | Verified in CI | x86_64 and aarch64 jobs passed on commit 2c4d784; see [run 47758123723](https://github.com/wildblue/wbstreamingserver/actions/runs/47758123723). |
| CLI help startup | Verified in CI | fpv-streamer --help passed on both runners. This is only a smoke test. |
| Active frame polling loop | Implemented, not end-to-end verified | Fix removes the circular wait dependency; needs synthetic-source and camera tests. |
| Sample-image fallback health | Implemented, not end-to-end verified | Health check now accepts the fallback source. Need runtime validation. |
| FFmpeg software encoder fallback | Implemented, not end-to-end verified | Intended operational encoder path; output validity and decode test still required. |
| Raw encoded elementary stream over UDP | Implemented, not end-to-end verified | Current send path uses datagrams; receiver decode test and loss/fragmentation behavior still required. |

## Known non-features / misleading legacy claims

| Claim found in older descriptions | Current truth |
|---|---|
| WFB / WFB-ng transport is implemented | **False.** Current video path is ordinary UDP. Legacy custom packet/FEC code is not proof of WFB-ng interoperability. |
| Forward error correction is working | **Not established.** No verified compatible end-to-end FEC transport. |
| Production hardware encoders are supported | **False at present.** MMAL, MPP, RGA, and V4L2 paths were incomplete/placeholders and have been disabled in the active hardware encoder initialization path. |
| RGA is a video encoder | **False.** RGA is an image processing/2D acceleration engine, not a video codec encoder. |
| <30 ms end-to-end latency | **Unverified target.** No instrumented camera-to-display measurement exists. |
| Raspberry Pi / Rockchip / SigmaStar / Allwinner production support | **Not established.** A generic aarch64 CI build is not proof for any specific board, kernel, camera, or vendor media stack. |
| Object detection is enabled by default and trainable | **Not established.** Presence of detection classes/UI is not proof of a functioning training/inference product. |
| Web UI offers complete recording/model management | **Not established.** API/UI presence needs route-level and end-to-end tests. |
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
