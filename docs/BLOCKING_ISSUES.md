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
| BLK-006 | Critical | Web management API is unauthenticated and exposed on all interfaces | Source audit confirmed no request-path authentication check; the listener binds to INADDR_ANY; CORS wildcard headers are emitted by default; default credentials are admin/admin but are not enforced. | Merge and test PR #5 containment (loopback-only, no wildcard CORS, fail closed when auth is requested), then implement real authentication, credential provisioning, CSRF protection and TLS before LAN exposure. | Open — containment in PR #5; remote management remains prohibited |
| BLK-007 | High | No named SBC runtime support matrix | Native generic ARM64 CI does not validate Allwinner, Rockchip, Raspberry Pi, SigmaStar/OpenIPC, or other vendor kernels/media stacks. | Define each supported board/kernel/image and run camera, encoder, transport, thermal and sustained-load tests on the actual device. | Open — target-specific |
| BLK-008 | Medium | V4L2 multi-planar capture is not implemented | Devices exposing only V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE are not currently supported by the capture implementation. | Add multi-planar enumeration/queue/dequeue and per-plane conversion tests, or document single-planar-only support. | Open |
| BLK-009 | High | HTTP request parsing was incomplete and unsafe | The original parser overwrote the HTTP method with the version token, stopped reading after headers even when Content-Length declared a body, had no body/header limits, no socket timeouts, and ignored partial writes. The current containment branch adds limits/timeouts/complete-body reads/partial-write handling, but still does not strictly validate request-line token count, method/target form, malformed header lines, percent escapes/control bytes, or per-endpoint method allowlists. | Validate PR #5 parser changes with automated request-line/token-count, method/target, malformed-header, invalid-percent-escape/control-byte, complete-body, conflicting-framing-header, body-limit, timeout, method-allowlist and partial-write tests. | Open — code containment in PR #5; dedicated tests pending |
| BLK-010 | High | WFB-NG GPLv3 distribution boundary requires review | This project declares MIT while upstream WFB-NG is GPLv3-or-later. The external-process design reduces coupling but does not remove obligations when redistributing WFB-NG binaries. | Review packaging/distribution model and GPLv3 compliance before bundling binaries or linking upstream code. | Open — documented in PR #6 |
| BLK-011 | Medium | x86_64 CI dependency installation exceeded its timeout | The full `libopencv-dev` dependency set is large; run #90 timed out after 20 minutes during APT installation, before CMake configure or compilation. The aarch64 job completed. | Verify the revised 45-minute dependency budget and 60-minute job on a fresh x86_64 + aarch64 run; if still slow, replace the OpenCV meta-package with explicitly required modules or introduce a validated dependency cache. | Open — timeout budget increased; fresh-run verification pending |

## Work in progress

| Workstream | Branch / PR | Current goal | Gate |
|---|---|---|---|
| Synthetic end-to-end video | [PR #2](https://github.com/wildblue/wbstreamingserver/pull/2) | Prove actual server → H.264 → UDP → receiver decode on x86_64 and aarch64. | Passed in Actions run [#51](https://github.com/wildblue/wbstreamingserver/actions/runs/47873911275). |
| V4L2 buffer safety | [PR #3](https://github.com/wildblue/wbstreamingserver/pull/3) | Bounds checks, safe cleanup, capability handling. | Build and synthetic integration checks passed on both architectures; no physical camera test. |
| V4L2 pixel-format conversion | [PR #4](https://github.com/wildblue/wbstreamingserver/pull/4) | Negotiate camera formats and convert MJPEG, YUYV, UYVY, NV12/NV21, YUV420/YVU420, RGB24/BGR24 to tightly packed YUV420P. | aarch64 passed compile, conversion tests and UDP E2E in run #47885800255; x86_64 validation remains pending. Physical camera validation remains open. |
| Web management containment | [PR #5](https://github.com/wildblue/wbstreamingserver/pull/5) | Restrict management to loopback and harden HTTP parsing until real authentication/TLS exist. | aarch64 compile and UDP E2E passed in run #47886615772; x86_64 pending. Security tests still required. |
| WFB-NG integration design | [PR #6](https://github.com/wildblue/wbstreamingserver/pull/6) | Define external wfb_tx/wfb_rx + RTP architecture and license gates. | Design only; no implementation or radio validation. |

## Escalation rules

1. Any newly discovered Critical issue must be reported to the project owner in the next development update, with concrete evidence and a mitigation plan.
2. Do not expose the web management interface to a public or untrusted network while BLK-006 remains open.
3. Do not describe standard UDP as WFB-ng, generic ARM64 as board support, or software encoding as hardware acceleration.
4. If a blocker cannot be resolved in the current cycle, record the exact dependency, owner/action needed, and safe workaround. Do not silently skip it.
5. Update this register after each meaningful audit or development cycle, including closure evidence and commit/run links.
