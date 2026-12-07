# Blocking issues and release gates

**Last reviewed:** 2026-12-07  
**Maintainer:** Project architect  
**Policy:** This is the authoritative register of issues that can block development, deployment, or a production release. Do not close an issue without linked evidence and an explicit verification result.

Severity:
- **Critical** — blocks safe production release or a core product claim.
- **High** — blocks a major capability or a target-specific acceptance gate.
- **Medium** — materially limits reliability or maintainability but does not prevent the current development cycle.

## Open issues

| ID | Severity | Issue | Impact / scope | Required evidence to close | Status |
|---|---|---|---|---|---|
| BLK-001 | High | No physical V4L2 camera validation in CI | Synthetic source tests do not prove camera driver behavior, supported modes, stable frame capture, or correct colors. | Run capture and receiver-decode tests with representative USB/UVC and target-board cameras; record device, kernel, negotiated mode, and logs. | Open — requires physical test hardware |
| BLK-002 | Critical | WFB-ng transport is not implemented | The current sender is ordinary UDP. It is not interoperable with WFB-ng and is not yet a validated FPV radio transport. | Implement against the actual WFB-ng protocol/API, then demonstrate interoperability with an independent WFB-ng receiver and RF test. | Open — planned workstream |
| BLK-003 | Critical | UDP transport framing and loss recovery are not production-validated | Encoded data is sent in UDP chunks; packet loss, reordering, truncation, MTU behavior, and decoder recovery are not adequately characterized. | Define a transport framing contract and test packet loss, reordering, MTU boundaries, keyframe recovery, and sustained streaming. | Open — next transport workstream |
| BLK-004 | High | Hardware encoder paths are not validated | MPP, MMAL, V4L2 and other hardware paths cannot be advertised as working based on current hosted builds. | Implement and run encode/decode tests on each explicitly supported board and media stack; retain software fallback tests. | Open — board-specific |
| BLK-005 | High | Compressed H.264 V4L2 camera input is unsupported | A camera that only exposes H.264 cannot currently be used as an input source; the new capture path rejects it rather than misinterpreting compressed bytes as pixels. | Add a parser/decoder path and test H.264 camera bitstreams, timestamps, and recovery, or clearly limit supported inputs to decoded pixel formats. | Open — deliberately rejected for safety |
| BLK-006 | Critical | Web management security defaults require audit | The configuration model currently defaults authentication off and includes the admin / admin credential pair. Exposing the management interface on an untrusted network is unsafe until defaults and authentication/session handling are reviewed. | Remove weak built-in credentials, require secure first-run credential setup or explicit protected local mode, audit authentication/session/CSRF behavior, and test that unauthenticated remote access is denied. | Open — release blocker |
| BLK-007 | High | No named SBC runtime support matrix | Native generic ARM64 CI does not validate Allwinner, Rockchip, Raspberry Pi, SigmaStar/OpenIPC, or other vendor kernels/media stacks. | Define each supported board/kernel/image and run camera, encoder, transport, thermal and sustained-load tests on the actual device. | Open — target-specific |
| BLK-008 | Medium | V4L2 multi-planar capture is not implemented | Devices exposing only V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE are not currently supported by the capture implementation. | Add multi-planar enumeration/queue/dequeue and per-plane conversion tests, or document single-planar-only support. | Open |

## Work in progress

| Workstream | Branch / PR | Current goal | Gate |
|---|---|---|---|
| Synthetic end-to-end video | [PR #2](https://github.com/wildblue/wbstreamingserver/pull/2) | Prove actual server → H.264 → UDP → receiver decode on x86_64 and aarch64. | Passed in Actions run [#51](https://github.com/wildblue/wbstreamingserver/actions/runs/47873911275). |
| V4L2 buffer safety | [PR #3](https://github.com/wildblue/wbstreamingserver/pull/3) | Bounds checks, safe cleanup, capability handling. | Build and synthetic integration checks passed on both architectures; no physical camera test. |
| V4L2 pixel-format conversion | feature/v4l2-format-support | Negotiate camera formats and convert MJPEG, YUYV, UYVY, NV12/NV21, YUV420/YVU420, RGB24/BGR24 to tightly packed YUV420P. | CI validation pending; even after passing, physical camera validation remains open. |

## Escalation rules

1. Any newly discovered Critical issue must be reported to the project owner in the next development update, with concrete evidence and a mitigation plan.
2. Do not expose the web management interface to a public or untrusted network while BLK-006 remains open.
3. Do not describe standard UDP as WFB-ng, generic ARM64 as board support, or software encoding as hardware acceleration.
4. If a blocker cannot be resolved in the current cycle, record the exact dependency, owner/action needed, and safe workaround. Do not silently skip it.
5. Update this register after each meaningful audit or development cycle, including closure evidence and commit/run links.
