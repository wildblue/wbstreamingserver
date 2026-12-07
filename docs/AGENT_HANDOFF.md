# AI agent handoff — read before changing code

**Project:** wildblue FPV Streamer / wbstreamingserver  
**Repository:** https://github.com/wildblue/wbstreamingserver  
**Current integration branch:** ci/bring-up-build  
**Current pull request:** https://github.com/wildblue/wbstreamingserver/pull/1  
**Active camera branch:** feature/v4l2-format-support  
**Active security branch:** fix/web-security-baseline  
**WFB-NG design:** spike/wfbng-integration-design  
**Last handoff update:** 2026-12-07  
**Latest CI correction:** `0c26fdc54545cb4edc0d86fe384a8eba10c4d231`

## 1. Mission

Turn the existing C++ codebase into a demonstrably working low-latency video streamer. The first product milestone is deliberately narrow: capture a real camera or deterministic test source, encode valid video, transmit it using a documented standard transport, and decode it at a receiver. Do not expand feature claims until end-to-end evidence exists.

## 2. First actions for every new agent/session

1. Read this file, INDEX.md, FACTS_AND_GAPS.md, BUILD_STATUS.md, BLOCKING_ISSUES.md, and GOVERNANCE.md.
2. Inspect the latest GitHub Actions run for the branch/commit you intend to change. A successful old run does not validate new code.
3. Run git status --short, git branch --show-current, and inspect the latest commit.
4. Read only the source files relevant to your assigned task. Avoid broad speculative rewrites.
5. Create a dedicated branch from the current integration branch. Do not commit unrelated work into another agent's branch.
6. Before coding, state the problem, acceptance test, files/interfaces affected, and whether the work can be isolated.

## 3. Verified baseline as of 2026-12-07

- The project configures and compiles on GitHub-hosted x86_64 and aarch64 Linux runners.
- Latest verified baseline: [Actions run #51](https://github.com/wildblue/wbstreamingserver/actions/runs/47873911275), commit `009bf215dd74b1bd3cb7328acaf8245c8e44c922`; both architecture jobs passed.
- Both x86_64 and aarch64 jobs launch the actual server with a deliberately unavailable camera path, exercise sample-image fallback, FFmpeg H.264 software encoding, standard UDP transmission, and an FFmpeg receiver that successfully decodes at least one frame. Both also check clean shutdown.
- The FFmpeg encoder now calls `av_frame_make_writable()` before reusing its frame buffer.
- Config parsing and serialization include output encoder, hardware-encoder selection, and region-compression enablement.
- The current video send path is ordinary UDP carrying encoded elementary-stream bytes. This is not WFB-ng.
- Physical V4L2 camera capture, real wireless/RF operation, packet-loss resilience, and board-specific hardware encoding remain unverified.
- Web management authentication is not implemented; PR #5 binds to loopback and fails closed if authentication is enabled. A follow-up audit found remaining HTTP parser validation gaps; keep BLK-006 and BLK-009 open and the service localhost-only.

See BUILD_STATUS.md for precise scope and evidence. See BLOCKING_ISSUES.md for current release blockers. The pre-hardening baseline had no effective authentication and bound to all interfaces. PR #5 changes the listener to loopback-only, refuses startup when authentication is requested (because authentication is not implemented), and removes wildcard CORS. This is containment, not full authentication; strict request-line/header/URL/method validation and dedicated parser tests remain open. Do not expose the management API to LAN or Internet.

## 4. Active camera-format work

Branch: `feature/v4l2-format-support`

- Enumerate single-planar V4L2 formats and negotiate a supported mode.
- Convert MJPEG/JPEG, YUYV, UYVY, NV12/NV21, YUV420/YVU420, RGB24 and BGR24 to tightly packed YUV420P.
- Respect negotiated row stride and planar chroma layout.
- Reject compressed H.264 input explicitly until a decoder stage exists.
- Add camera-independent pixel conversion tests and run them on x86_64 and aarch64.
- Latest run #90: aarch64 passed configure/build/conversion tests/CLI/UDP decode; x86_64 timed out in dependency installation while downloading OpenCV. No C++ compile failure was observed on x86_64 because compilation never began.
- The CI workflow now allows 45 minutes for dependency installation and 60 minutes for the whole job; this adjustment is awaiting a fresh run.
- The connected GitHub integration does not currently expose workflow dispatch, and no run was associated with the later timeout-fix commit at the time of handoff.
- Passing hosted tests does not close the physical-camera validation blocker.

## 5. Non-negotiable engineering rules

- Never label a feature working because a class, API, UI control, config key, or placeholder exists.
- Never claim WFB-ng, FEC, adaptive bitrate, hardware encoding, model training, recording, or a platform is supported without a working implementation and a test proving it.
- Do not silently substitute a proprietary packet format for a standard protocol.
- Do not fake success in tests. Tests must fail when expected behavior is absent.
- Keep software fallback reliable before adding hardware-specific acceleration.
- Prefer small, reviewable commits and tests close to the code they validate.
- No credentials, private keys, passwords, or personal configuration data in source or documentation.
- Treat external code, firmware blobs, vendor SDKs, and uploaded images as licensing/security review items before redistribution.
- Keep compatibility and protocol changes behind explicit interfaces; document wire formats and configuration migration.

## 6. Parallel work model

Use one branch per independent workstream, for example:
- feature/udp-e2e-validation
- feature/v4l2-capture-hardening
- feature/v4l2-format-support
- spike/wfbng-transport
- spike/encoder-contract
- feature/encoder-interface
- docs/user-guide-refresh

Agents may work in parallel only when interfaces and owned files do not overlap. If two tasks need the same interface, first create a short interface proposal and get it reviewed before parallel implementation. Merge completed work into the integration branch through pull requests; rebase/cherry-pick only when necessary and preserve commit history.

Do not let independent branches repeatedly cancel each other's CI: push each workstream to its own branch and let its run finish. Use a single integration branch for assembled end-to-end tests. Avoid starting redundant full builds while a relevant run is already compiling; continue source review, test design, documentation, or isolated work meanwhile.

## 7. Definition of done

A change is done only when:
- acceptance criteria are written and met;
- relevant tests pass on the affected architecture(s);
- failure paths and resource cleanup are considered;
- documentation describes actual behavior and limitations;
- CI result is recorded against the exact commit;
- a reviewer can understand the change from the PR description and diff.

For streaming, the product-level acceptance gate is an end-to-end receiver decoding frames from the server. A compile-only green check is not that gate.
