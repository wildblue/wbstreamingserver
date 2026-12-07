# Facts, gaps, and feature-claim register

**Last audited:** 2026-12-07  
**Policy:** This register overrides older optimistic feature lists in the README and legacy reports.

Status meanings:
- **Verified in CI** — automated evidence exists for the stated scope only.
- **Implemented, not end-to-end verified** — code exists, but real behavior has not yet been proven.
- **Partial / placeholder** — some scaffolding exists; do not present it as a working feature.
- **Planned** — accepted direction, not implemented.
- **Unknown** — not yet audited sufficiently.

## Verified capabilities and active work

| Capability | Status | Evidence / limit |
|---|---|---|
| CMake configure and compile | Verified in CI | x86_64 and aarch64 jobs passed on commit 2c4d784; see [run 47758123723](https://github.com/wildblue/wbstreamingserver/actions/runs/47758123723). |
| CLI help startup | Verified in CI | fpv-streamer --help passed on both runners. This is only a smoke test. |
| Active frame polling loop | Verified in synthetic runtime tests | Actual server frame loop ran on x86_64 and aarch64 and delivered decodable frames; physical V4L2 capture remains unverified. |
| Sample-image fallback health | Verified in synthetic runtime tests | Actual server selected and used the fallback source on both native CI architectures. This does not validate physical camera capture. |
| FFmpeg H.264 software encoder fallback | Verified in synthetic runtime tests | Encoded H.264 was received and decoded by FFmpeg on x86_64 and aarch64 hosted runners; this does not establish hardware encoder support or performance. |
| H.264 software encode → UDP → receiver decode | Verified in x86_64 and aarch64 CI for synthetic input | Run #51 starts the actual server with its sample-image fallback on both native runners; FFmpeg receives UDP and decodes at least one H.264 frame on each. This does not prove physical camera support, RF/WFB-ng operation, packet-loss resilience, or named-board support. |
| V4L2 camera format negotiation and conversion | In progress; not yet verified | Branch `feature/v4l2-format-support` adds format enumeration and conversion for MJPEG/JPEG, YUYV/UYVY, NV12/NV21, YUV420/YVU420, RGB24/BGR24. Unit tests and hosted CI are pending; no physical camera evidence exists. |
| Compressed H.264 V4L2 input | Not supported | Explicitly rejected until a real decoder/parser stage is implemented. |
| V4L2 format negotiation and pixel conversion | In progress; aarch64 CI passed | The camera branch adds single-planar enumeration and conversion for MJPEG/JPEG, YUYV/UYVY, NV12/NV21, YUV420/YVU420, RGB24/BGR24. Native aarch64 build/tests passed in run #47885800255; x86_64 still pending. No physical camera test. |
| Web management security | Critical blocker confirmed; containment in progress | Source audit found unauthenticated API, INADDR_ANY bind and wildcard CORS. PR #5 restricts to loopback and hardens parsing; remote management is not safe or supported until real auth/TLS and tests exist. |
| Raw encoded elementary stream over UDP | Implemented; basic loopback decode verified | Current sender fragments encoded output into UDP datagrams. The x86_64 loopback receiver test passes; loss/fragmentation behavior under real networks still requires testing. |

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
