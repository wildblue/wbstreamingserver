# Blocking issues and release risks

**Updated:** 2026-12-07  
**Integration branch:** `ci/bring-up-build`  
**Purpose:** Persistent register of issues that can block a reliable, secure, supportable production release. Update status only when evidence changes.

## Critical blockers

### BLK-002 — WFB-NG transport is not implemented or interoperable
- **Severity:** Critical
- **Status:** Open
- **Evidence:** Current sender uses ordinary UDP carrying encoded elementary-stream bytes. The existing `WFBStream` implementation is a private UDP/FEC-like format, not upstream WFB-NG.
- **Release impact:** Do not advertise WFB-NG compatibility or rely on WFB-NG link robustness.
- **Exit criteria:** Interoperate with upstream WFB-NG transmitter/receiver; verify packetization, telemetry, loss/recovery and realistic RF conditions. Review GPLv3-or-later distribution boundary before bundling or linking upstream code.

### BLK-003 — UDP framing, loss recovery and receiver behavior are not production-validated
- **Severity:** Critical
- **Status:** Open
- **Evidence:** Synthetic loopback receiver decode is now verified: PR #7 passed actual-server H.264 raw-UDP decode; PR #10 passed H.264 RTP/UDP decode; PR #15 passed H.264 and H.265 RTP/UDP decode on x86_64 and aarch64 in [run #152](https://github.com/wildblue/wbstreamingserver/actions/runs/47941081006). These are deterministic hosted tests, not real RF or loss/reordering tests. Raw UDP framing remains elementary-stream chunks and is not a robust production transport.
- **Release impact:** Video delivery is proven on a synthetic loopback path for selected modes, but packet loss, reordering, jitter, long-run stability, RF behavior, frame integrity under loss and recovery remain unproven.
- **Exit criteria:** Deterministic sender → receiver decode is met for current H.264/H.265 RTP/UDP paths; continue with documented packet framing, receiver behavior for incomplete access units, packet-loss/reordering/jitter tests, long-run tests and realistic RF validation. Track next work in [issue #16](https://github.com/wildblue/wbstreamingserver/issues/16).

### BLK-006 — Web management authentication and exposure controls incomplete
- **Severity:** Critical
- **Status:** Open; localhost-only containment required
- **Evidence:** Authentication and CSRF protections are not implemented; current security baseline refuses startup when authentication is requested and binds management listener to loopback. Strict HTTP parsing and route-method regression tests were added in PR #9 and passed both architectures in run #47926020805, but the complete security model still needs independent review.
- **Release impact:** Do not expose the management interface to LAN or Internet or treat localhost containment as a complete security implementation.
- **Exit criteria:** Strict HTTP parser, method/route allowlists and 405 behavior, bounded body parsing, robust URL decoding, authentication/session management, CSRF protections, security tests and documented threat model.

## High-priority blockers

### BLK-001 — No physical V4L2 camera validation
- **Severity:** High
- **Status:** Open; requires target camera/device
- **Exit criteria:** Capture from a real camera on a documented kernel/device, encode, transmit and decode at receiver; record format, stride, frame rate and cleanup behavior.

### BLK-004 — Hardware encoder backends are not validated
- **Severity:** High
- **Status:** Open
- **Evidence:** Placeholder hardware paths are disabled; FFmpeg software fallback is the intended baseline. Generic aarch64 CI only compiles on ARM64 and does not validate board-specific acceleration.
- **Exit criteria:** One backend at a time; build against target SDK, run on physical board, decode output, measure CPU/latency and prove fallback on unsupported devices.

### BLK-005 — Compressed H.264 V4L2 input unsupported
- **Severity:** High
- **Status:** Open
- **Evidence:** Current pixel conversion path explicitly rejects compressed H.264 input until parser/decoder stage exists.
- **Exit criteria:** Define compressed-input path and tests, or document supported raw formats as the only supported camera inputs.

### BLK-007 — No named SBC runtime support matrix
- **Severity:** High
- **Status:** Open
- **Exit criteria:** For each claimed board, record kernel, userspace, capture path, encoder backend, package/build method and real device test evidence.

### BLK-009 — HTTP parser/security regression tests incomplete
- **Severity:** High
- **Status:** Open
- **Exit criteria:** Tests cover malformed request lines/headers, invalid percent escapes and control bytes, duplicate/conflicting framing headers, body limits, incomplete bodies, endpoint method restrictions and partial writes.

### BLK-010 — WFB-NG GPLv3-or-later licensing boundary not reviewed
- **Severity:** High
- **Status:** Open
- **Evidence:** Repository declares MIT; upstream WFB-NG is GPLv3-or-later. No distribution/linking decision is documented.
- **Exit criteria:** Decide whether to use an external executable, optional integration, separate package or other compliant boundary; document obligations before redistribution.

## Medium-priority blockers

### BLK-008 — V4L2 multi-planar capture not implemented
- **Severity:** Medium
- **Status:** Open
- **Exit criteria:** Add capability negotiation and multi-planar buffer lifecycle tests, or explicitly limit supported camera devices/formats.

### BLK-011 — Dependency installation timeout
- **Severity:** Medium
- **Status:** Mitigated; monitor
- **Evidence:** APT retry/network timeout and 45-minute install budget were verified by [run #115](https://github.com/wildblue/wbstreamingserver/actions/runs/47906724972) on both x86_64 and aarch64.
- **Exit criteria:** Reopen only if a future run fails during dependency installation; record exact first failing step and runner architecture.

## Verified CI baseline

[Run #115](https://github.com/wildblue/wbstreamingserver/actions/runs/47906724972), commit `c412b5d96ad46f78b499974e3cfc7a2f6640cae5`: both x86_64 and aarch64 passed dependency installation, configure, compile, CLI help smoke test and artifact upload. This does not close any end-to-end streaming, hardware, WFB-NG or web security blocker.

## Owner action currently required

None for the next software-only tasks. Physical camera/board validation will require access to the relevant hardware when the CI and test harness are ready. No credentials or private configuration are requested.


## New evidence — 2026-12-07

- **BLK-003:** PR #7 raw UDP and PR #10 RTP/UDP receiver-decode gates both passed on x86_64 and aarch64. This closes only synthetic loopback decode. It does not prove packet-loss recovery, long-run reliability, RF performance or WFB-NG interoperability.
- **BLK-009:** PR #9 adds strict request-line parsing, header token/value validation, duplicate-header rejection, HTTP/1.1 Host enforcement, safe URL decoding, method allowlists/405 responses and negative tests. The corrected test suite passed on both architectures in run #47926020805. Keep the issue open until reviewed and integrated; BLK-006 remains critical because authentication/TLS/CSRF are not complete.
- **BLK-001:** PR #11 ports the V4L2 capture lifecycle and pixel conversion work to the clean PR #7 baseline. CI was still active at the time of this update; physical camera validation remains open regardless of hosted test outcome.
- **BLK-011:** Dependency installation has passed on both architectures in runs #47922329211, #47923072257, #47926020805 and #47925492536. Keep mitigated and monitor.


### BLK-001 verification update
- PR #11 and [run #47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) passed synthetic pixel conversion tests on x86_64 and aarch64, including negotiated stride/plane order and supported packed/semi-planar formats.
- This is not physical camera evidence. Keep BLK-001 open until a real camera and target kernel/driver have been tested through capture, encode, transport and receiver decode.


### BLK-003 transport verification update
- PR #12 and [run #47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770) now validate RTP v2 headers, 1200-byte packet ceiling, payload type, SSRC stability, contiguous sequence numbers, timestamp grouping, marker placement and H.264 FU-A fragmentation while FFmpeg decodes the forwarded stream on both architectures.
- This is still a synthetic loopback test. Packet loss/reordering, long-run stability, radio FEC/recovery, wfb_tx/wfb_rx interoperability and RF hardware qualification remain open.


## Updated evidence and remaining release gates — 2026-12-07

### BLK-003 — revised scope after synthetic transport tests
Synthetic end-to-end decode is now demonstrated, so the older evidence sentence above that says no end-to-end decode is established is superseded. PR #7 raw UDP run [#47922329211](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211) and PR #10 RTP/UDP run [#47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536) passed on x86_64 and aarch64. PR #12 run [#47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770) additionally validates RTP v2 headers, payload type, packet-size ceiling, SSRC, sequence continuity, timestamp grouping, marker placement and FU-A fragmentation while FFmpeg decodes the stream. **Remaining:** packet loss/reordering, jitter, long-duration operation, bounded queues/backpressure, recovery behavior and RF conditions. BLK-003 remains open until those are measured.

### BLK-001 — V4L2 hosted test evidence
PR #11 run [#47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) passed synthetic single-planar pixel-format conversion tests and the synthetic end-to-end gate on both architectures. This does not close the physical camera requirement; test a real device/driver/kernel through capture, encode, transport and receiver decode.

### BLK-009 — parser regression suite
PR #9 run [#47926020805](https://github.com/wildblue/wbstreamingserver/actions/runs/47926020805) passed the strict parser and method-validation regression suite on both architectures. Keep integration/review status separate from test status. BLK-006 remains critical because authentication/session security, CSRF, TLS or a supported TLS-proxy deployment model are still incomplete.

### WFB-NG and licensing
PR #13 updates the architecture document on top of the RTP branch; it is documentation only. No `wfb_tx`/`wfb_rx` interoperability or RF evidence exists. BLK-002 and BLK-010 remain critical/high and open respectively. Do not bundle or link GPLv3-or-later components until the distribution boundary is reviewed.

### Current owner action
No immediate owner action is required for the next software-only tests. Physical camera/board tests will require the hardware to be made available. No merges or releases have been performed.


### BLK-003 — RTP packetizer edge-case tests
- PR #14 and [run #47939249156](https://github.com/wildblue/wbstreamingserver/actions/runs/47939249156) passed the new packetizer unit suite on x86_64 and aarch64, in addition to the live synthetic RTP receiver-decode gate.
- This improves confidence in Annex-B parsing, marker placement, FU-A reconstruction, packet-size checks and RTP sequence wrap. It does not validate packet loss/reordering, jitter, long-run operation, FEC/radio recovery or real WFB-NG interoperability. BLK-003 remains open.


### BLK-012 — Allwinner A733 CedarC/VE2 hardware encoder integration (High)
- A733 silicon specifications list H.264/H.265 hardware encode up to 4K30 and MJPEG/JPEG up to 4K15, but the current wbStreamingServer hardware encoder backend remains disabled.
- A community CedarC/VE2 H.264 CLI prototype is documented for Orange Pi Zero 3W / Debian 12 / kernel 6.6.98. It uses /dev/cedar_dev_ve2 and /dev/dma_heap/system, consumes tightly packed NV12 on stdin and emits Annex-B H.264 on stdout. This is not a standard V4L2 M2M path and has not been validated on our target board.
- Its repository explicitly states that Allwinner/Radxa runtime libraries and headers were extracted from a vendor image and that no written redistribution grant is included. Do not vendor or redistribute these files without permission.
- H.265 and MJPEG are silicon capabilities only; no usable project integration has been validated.
- Release impact: software fallback remains available, so this is not a global release blocker, but A733 hardware acceleration must not be advertised until the board/kernel/runtime/legal gates in docs/PLATFORM_SUPPORT.md pass.


## Verification update — 2026-12-08

- BLK-003 is narrowed: synthetic loopback decode is now verified for raw H.264 UDP and H.264/H.265 RTP/UDP. Production transport robustness remains blocked by loss, reordering, jitter, long-run and RF validation; see issue #16.
- PR #15 / [run #152](https://github.com/wildblue/wbstreamingserver/actions/runs/47941081006) passed both x86_64 and aarch64, including actual-server H.265 RTP/UDP receiver decode. This does not close BLK-002, BLK-003, BLK-004, BLK-001 or BLK-006.
- PR #9 strict parser/method tests passed on both architectures in run #47926020805; BLK-009 remains open for remaining parser edge cases and security review. BLK-006 remains critical because authentication and CSRF are not implemented.
- New follow-up issues: #16 transport robustness, #17 WFB-NG interoperability, #18 physical camera qualification, #19 management authentication/CSRF, #20 hardware encoder qualification, #21 packaging/release readiness.


## Mainline evidence update — 2026-12-08

### BLK-003 — UDP/RTP transport loss, recovery and production validation

The current mainline now has H.264 and H.265 RTP packetization, packetizer unit tests, and synthetic independent FFmpeg receiver decode on x86_64 and aarch64. HEVC integration was merged in PR #23 after exact-head [run #169](https://github.com/wildblue/wbstreamingserver/actions/runs/47947697776) passed.

A deterministic eight-second impairment scenario also passed on both architectures in [run #170](https://github.com/wildblue/wbstreamingserver/actions/runs/47947938826), covering injected loss, duplication, reordering and jitter with RTP sequence/AU diagnostics. The clean mainline integration is pending in [PR #24](https://github.com/wildblue/wbstreamingserver/pull/24), exact-head run #172.

**Still open:** no retransmission or recovery implementation; no production receiver/reassembly path; no long-duration soak; no physical RF test; no WFB-NG radio interoperability. Keep BLK-003 Critical and open.

### BLK-006 — Web management authentication and exposure controls

The containment and strict HTTP parser/method suites passed both architectures on their feature branches ([run #137](https://github.com/wildblue/wbstreamingserver/actions/runs/47935541521)), but PRs #8/#9 have not been integrated into main. Retargeting the containment PR to main exposed merge conflicts with the later RTP/CMake/workflow changes. PR #8 is open against main but not mergeable; PR #9 remains stacked on PR #8.

**Still open:** mainline integration, real authentication/session management, CSRF, TLS or a documented authenticated reverse-proxy model, strict route policy and independent security review. Management must remain localhost-only; do not expose it to LAN or Internet.

### BLK-001 — Physical V4L2 camera validation

PR #11's synthetic pixel-conversion and build tests passed both architectures in [run #136](https://github.com/wildblue/wbstreamingserver/actions/runs/47929261052). PR #11 has not been integrated; retargeting it to main exposed merge conflicts in shared build files. No physical camera was attached to CI.

**Still open:** mainline integration, actual device capture/negotiation, real frame delivery, shutdown and unplug/replug behavior. Multi-planar V4L2 remains unsupported.

### BLK-009 — HTTP parser/security regression coverage

Strict parser, URL decoding and method/route regression tests passed on the feature branch in run #137. The tests and parser changes are not yet in main because PR #8/#9 require conflict resolution. Keep open until clean mainline integration and remaining malformed-input/security review are complete.

### Other release blockers unchanged

- BLK-002: WFB-NG process adapter and real upstream interoperability are not implemented. PR #13 merged design documentation only.
- BLK-004: hardware encoder backends remain disabled/unvalidated; software FFmpeg is the verified path.
- BLK-005: compressed H.264 V4L2 input remains unsupported.
- BLK-007: no named SBC runtime support matrix is qualified.
- BLK-008: V4L2 multi-planar capture is not implemented.
- BLK-010: GPLv3-or-later WFB-NG distribution boundary remains unreviewed.
- BLK-011: dependency timeout is mitigated by the current CI budget; continue monitoring.

Do not label the software production-ready while any Critical blocker remains open.


## Mainline integration update — 2026-12-08 (after PRs #26 and #27)

### BLK-001 — Physical V4L2 camera validation

PR #27 is merged. Its exact-head [run #178](https://github.com/wildblue/wbstreamingserver/actions/runs/47949800233) passed synthetic single-planar pixel-conversion tests on x86_64 and aarch64, alongside the full streaming matrix.

**Status remains Open / High:** no physical camera was attached. Real driver negotiation, stride reporting, sustained capture, shutdown, unplug/replug, multi-planar devices and target-board memory behavior remain unverified. Only the documented single-planar conversion path is integrated.

### BLK-003 — UDP/RTP transport loss, recovery and production validation

PR #24 is merged. Exact-head [run #172](https://github.com/wildblue/wbstreamingserver/actions/runs/47948555396) passed the eight-second deterministic impairment test on both architectures, with injected loss, duplication, reordering and jitter plus packet/AU diagnostics.

**Status remains Open / Critical:** no retransmission, FEC, production receiver/reassembly, long-duration soak, physical RF test or WFB-NG radio interoperability. Short loopback impairment is a test harness, not a recovery implementation.

### BLK-006 — Web management authentication and exposure controls

PR #26 is merged. Exact-head [run #176](https://github.com/wildblue/wbstreamingserver/actions/runs/47949283373) passed the security regression suite and full x86_64/aarch64 matrix. Main now includes loopback-only binding, fail-closed behavior when unsupported authentication is requested, removal of wildcard CORS and strict HTTP parser/route-method regression tests.

**Status remains Open / Critical:** authentication/session management, CSRF, TLS or a documented authenticated reverse-proxy model and independent threat-model review are not implemented. Keep the listener on loopback; never expose it to LAN or Internet.

### BLK-009 — HTTP parser/security regression coverage

The strict parser, URL decoding and route-method regression suite is now integrated in main through PR #26 and passed run #176. Keep the issue open for further malformed-input fuzzing, request-smuggling review, authentication/CSRF tests and independent security review.

### Other release blockers unchanged

- BLK-002: WFB-NG executable adapter and real upstream interoperability remain unimplemented; PR #13 is design documentation only.
- BLK-004: hardware encoder backends remain disabled/unvalidated.
- BLK-005: compressed H.264 V4L2 input remains unsupported.
- BLK-007: no named SBC runtime support matrix is qualified.
- BLK-008: V4L2 multi-planar capture is not implemented.
- BLK-010: GPLv3-or-later WFB-NG distribution boundary remains unreviewed.
- BLK-011: dependency timeout remains mitigated; monitor nightly runs.

Production readiness is not established while any Critical blocker remains open.


### BLK-012 — Linux package install/upgrade/rollback qualification

**Status: Open / High.** PR #31 is merged to `main` as `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`. Exact-head [Actions run #197](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) passed x86_64 and aarch64. DEB/RPM package build and metadata checks, clean install, upgrade/config preservation and uninstall passed.

**Remaining gaps:** downgrade/rollback is not tested. RPM install/upgrade was exercised on Ubuntu 24.04 with `rpm --nodeps`; native Fedora/RHEL dependency resolution is not qualified. The generated RPM requires glibc 2.38 and FFmpeg/OpenCV SONAMEs, so RHEL 9 compatibility must not be assumed. The DEB package targets Ubuntu 24.04-era libraries.

**Required before first public release:** implement downgrade/rollback tests, qualify a native Fedora host and aarch64 RPM environment or clearly scope them as unsupported, verify package/service behavior on native hosts, and publish an explicit supported-distro matrix. Tracked by [Issue #35](https://github.com/wildblue/wbstreamingserver/issues/35) under umbrella [Issue #21](https://github.com/wildblue/wbstreamingserver/issues/21). No release tag or GitHub Release exists yet.

### BLK-013 — Allwinner A733 NPU runtime and model compatibility

**Status: Open / High.** A733 silicon advertises a 3 TOPS NPU, and public board documentation describes a VIP9000/VIPLite model deployment path. This does not prove a specific board image has a working NPU driver or compatible userspace runtime.

**Required:** identify the exact A733 board, OS image, kernel NPU driver, VIPLite userspace version and model toolchain; verify ABI compatibility; benchmark an appropriately licensed low-light model on real hardware. Hosted CI cannot close this blocker.

### BLK-014 — Low-light AI enhancement quality and temporal stability

**Status: Planned / High.** No low-light enhancement model is integrated. Before enabling it for recordings, compare model quality on a disclosed dataset, retain original frames, measure latency/FPS/memory, and test temporal flicker and noise amplification on video clips. See [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29).



### BLK-015 — Video recording/muxing path not implemented

**Status: Open / High.** Source review confirms the current server frame loop captures, processes, encodes and streams, but there is no complete recording component that muxes and finalizes playable files. Existing RecordingConfig/status fields do not provide recording functionality.

**Required:** implement a bounded, timestamp-correct FFmpeg recorder; validate playable files with FFprobe; test rotation, clean shutdown, storage errors, queue backpressure and disk-full behavior. Preserve raw frames and make processed/enhanced recording an explicit option. Source audit also found legacy unused config defaults `format=mp4` and `auto_delete_old=true`; automatic deletion must remain disabled or become explicit opt-in before any recorder is shipped, to prevent unintended footage loss. The initial MPEG-TS MVP is a proposal, not a confirmed format requirement. Tracked by [Issue #32](https://github.com/wildblue/wbstreamingserver/issues/32), a prerequisite to the recording portion of low-light feature [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29).


## Verification update — 2026-12-09

### BLK-012 — Linux package install/upgrade/rollback qualification

PR #31 is merged as `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`. Exact-head [run #197](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) passed both x86_64 and aarch64. The workflow built DEB/RPM packages, inspected metadata/runtime dependencies, tested clean install, binary smoke, configuration-preserving upgrade and uninstall. Current exact-main [run #205](https://github.com/wildblue/wbstreamingserver/actions/runs/48070728603) repeated the package build/install-upgrade matrix successfully.

**Still open:** no downgrade/rollback test. RPM install/upgrade was tested with RPM tooling on Ubuntu 24.04, not a native Fedora/RHEL host. The generated Ubuntu 24.04 package dependencies (including glibc 2.38, FFmpeg 6 and OpenCV 4.6 SONAMEs) must not be assumed compatible with older distributions or RHEL 9. No release tag or GitHub Release exists. Keep release qualification open.

### BLK-015 — Video recording/muxing

PR #36 adds an asynchronous bounded-queue FFmpeg MPEG-TS H.264/H.265 recorder and a direct synthetic encoder→recorder→decode CTest. Exact-head [run #204](https://github.com/wildblue/wbstreamingserver/actions/runs/48008953036), head `c54c228dc92f93e58d005fc4b73088dceb8d969c`, passed on x86_64 and aarch64.

**Blocking source finding:** `Server::initialize_components()` never constructs or initializes `video_recorder_`; therefore the ordinary server path leaves it null and never enqueues packets. `Server::stop()` also omits explicit recorder shutdown/finalization. The direct class test does not exercise server wiring. PR #36 has a blocking review comment; keep BLK-015 open until startup wiring, non-fatal recorder initialization failure, explicit stop/drain/finalize and a server-level playable-file test pass on both architectures.

### AI low-light status

PR #33 documents licensing and benchmark constraints for #30, but no benchmark was executed. Do not bundle official Zero-DCE/Zero-DCE++ absent written permission; Retinexformer checkpoint rights remain unresolved; third-party reimplementation needs code audit and independent weight/data clearance. #29 remains unimplemented; no A733 NPU claim is supported.

### Current mainline CI

Main head `b493357cb6bc8abea5d48535b0a20d0d67766e29` passed [run #205](https://github.com/wildblue/wbstreamingserver/actions/runs/48070728603) on both architectures, including CTest, DEB/RPM build and install/upgrade, CLI, H.264/H.265 RTP receiver decode, impairment tests and artifact upload. This does not close BLK-001/002/004/006 or any physical hardware qualification.

## Evidence refresh — 2026-12-13

### Mainline hosted CI
Main head `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e` passed scheduled [run #49001508661](https://github.com/wildblue/wbstreamingserver/actions/runs/49001508661), run 218. Both architectures passed CTest, DEB/RPM build and metadata, install/config-preserving upgrade, CLI, H.264/H.265 RTP receiver decode, RTP impairment/sustained receiver tests and artifact upload. This does not qualify native Fedora/RHEL, physical camera, RF/WFB-NG, hardware encoders, A733 NPU or production management security.

### Recorder blocker remains open
PR #36 head `0dc52bcaa884f5e8feda5437cac11c47eb3ef0c1` remains draft. Exact-head run [#48252166691](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691) failed both architectures at CTest step 7, `Run unit, capture and protocol regression tests`, specifically `server-recording-e2e` (no active MPEG-TS segment). Compilation passed; downstream package/receiver/artifact steps were skipped and the run produced no artifacts. GitHub run and job head SHAs match the PR head; checkout log SHA is the synthetic PR merge commit. Keep blocked until runtime detector/config state is explained and finalized recordings pass FFprobe and independent decode.

### Packaging and AI
- PR #31 and #38 are merged. Issue #35 remains open: downgrade/rollback and native Fedora/RPM dependency resolution are not demonstrated. Ubuntu 24.04 RPM-tool tests do not establish RHEL/Fedora compatibility.
- PR #33 remains open; research documentation is not executable benchmark clearance. Official Zero-DCE/Zero-DCE++ non-commercial terms remain a redistribution blocker absent written permission. Retinexformer source MIT does not settle checkpoint rights. Third-party reimplementation requires code audit and independent weight/data clearance.
- Issue #29 remains unimplemented; no CPU reference, cleared model bundle, temporal-stability qualification or A733 NPU hardware/runtime support is claimed.


### BLK-016 — Region-compression saliency mask has invalid OpenCV contour type

**Status: Open / High.** During investigation of recorder PR #36 exact-head [run #214](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691), source review identified a likely source of the repeated `findContours` CV_8UC1 errors. `CompressionEngine::analyze_frame_regions()` converts saliency inputs to CV_32F; `detect_areas_of_interest()` thresholds with max value 1.0, preserving CV_32F, then passes that matrix to `cv::findContours`, which requires CV_8UC1 for RETR_EXTERNAL. The recorder fixture disables motion/object detection but leaves `video.enable_region_compression` enabled (default true), so this path remains active. Tracked independently in [Issue #40](https://github.com/wildblue/wbstreamingserver/issues/40). Required: produce a binary CV_8UC1 mask, add a regression test with region compression enabled, and pass x86_64/aarch64 CTest. This diagnosis is source-grounded and consistent with the log, but awaits the dedicated fix and validation. PR #36 remains blocked; no recorder functionality claim is made.


## Verification update — 2026-12-14 (post recorder milestone)

### BLK-016 — Region-compression saliency mask type — CLOSED

PR #41 merged as `75b041a3ea99c6c0a36b6631a8730afb22dbc66c`. Exact PR-head [run #49245090333](https://github.com/wildblue/wbstreamingserver/actions/runs/49245090333) passed x86_64 and aarch64, including the saliency-mask type/value regression and adaptive compression path. Post-merge main [run #49247109360](https://github.com/wildblue/wbstreamingserver/actions/runs/49247109360) also passed both architectures. Issue #40 is closed. This closes the CV_32F-to-findContours defect only; it does not close other compression or hardware qualification blockers.

### BLK-015 / Issue #32 — Recording — PARTIALLY IMPLEMENTED, STILL OPEN

PR #36 merged as `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. Exact PR-head `532e05fa80223959a33927288fff81ac7826a68b` passed [run #49248685610](https://github.com/wildblue/wbstreamingserver/actions/runs/49248685610) on x86_64 and aarch64. Both jobs passed all eight CTests, including direct H.264/H.265 MPEG-TS mux/decode, invalid first-packet DTS/PTS rejection, and server lifecycle recording with FFprobe frame counting plus independent FFmpeg decode. Package install/upgrade, CLI, RTP decode and impairment steps also passed. Post-merge main exact-head [run #49249350451](https://github.com/wildblue/wbstreamingserver/actions/runs/49249350451) passed both architectures.

The merged milestone records the processed/encoded software H.264/H.265 stream into MPEG-TS with a bounded asynchronous queue and clean shutdown finalization. **Issue #32 remains open** because its full acceptance criteria are not yet met:
- raw-frame snapshot and independent raw/processed recording fan-out;
- time/size segment-rotation tests and broader packet duration/monotonic-timestamp verification;
- queue saturation/backpressure and proof that slow storage never stalls live streaming;
- disk-full, permission loss, write/mux failure, partial-file recovery and wedged-filesystem tests;
- service-user directory permissions, storage quota/retention policy and longer soak/fault-injection qualification;
- hardware encoder packet metadata and target-board validation.

Automatic retention deletion remains disabled. The E2E test uses the deterministic synthetic sample-image fallback; it is not physical-camera or target-board evidence. Do not claim full recording completion.

### BLK-017 — RPM distribution licensing and target scope — PARTIALLY QUALIFIED / OPEN

**Related:** Issue #35, PR #42. Exact PR head `7c59ba73c60111aee5edba1e9dc26dbf641fb1fd` passed [run #49256030543](https://github.com/wildblue/wbstreamingserver/actions/runs/49256030543).

The package lifecycle acceptance tests now pass on Ubuntu 24.04 x86_64/aarch64: install, next-patch upgrade, rollback, version assertions, configuration preservation, systemd unit parsing and package removal. A Fedora 45 x86_64 native-userland RPM build also passes DNF dependency resolution, install, upgrade, downgrade with dependency checks enabled, configuration preservation, systemd unit parsing and erase.

**Distribution remains blocked:** Fedora's `libavcodec-free` runtime package declares GPL-3.0-or-later. Do not distribute the Fedora-linked binary until the combined-binary licence and runtime codec feature set are reviewed. The release workflow therefore publishes DEB packages only and attaches Fedora dependency/build information, not an RPM. Ubuntu-generated RPMs are mechanics-only and are not published.

aarch64 RPM and RHEL/other RPM distributions remain explicitly unqualified. The Fedora container is not booted with systemd as PID 1, so only unit syntax and package scriptlet tolerance are tested; real service activation is not qualified. Keep Issue #35 open until the Fedora binary distribution path is cleared or a non-GPL runtime build is validated, and keep the v0.0.1 release experimental.


### BLK-017 evidence refresh — 2026-12-15

The final PR #42 head is `8d2b4f3dea065067b22ac5aef5191b0b81f26244`; exact-head [run #49257302111](https://github.com/wildblue/wbstreamingserver/actions/runs/49257302111) passed x86_64, aarch64 and Fedora 45 x86_64. Downloaded package bundles 16735967112 and 16736622361 were inspected: the DEBs identify amd64/arm64 and version 0.0.1, and include the expected executable/config/systemd/docs paths. Ubuntu-generated RPMs remain mechanics-only; Fedora-native RPM remains test-only pending GPL-linked binary/runtime codec review. This refresh supersedes the intermediate PR-head/run reference in the preceding BLK-017 section. Issue #35 stays open for distribution clearance and any future additional RPM qualification; no release was published.


### BLK-017 evidence refresh — 2026-12-15 (current PR #42 head)

Current PR #42 head f2e1318c69c25071179a88b5923aef2fb488dfa5 passed exact-head [Actions run #49489443965](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965). x86_64 job #152352208905, aarch64 job #152352208399 and Fedora 45 x86_64 job #152353313679 all completed successfully with every step green. Package artifacts 16855116726 (x86_64) and 16854574203 (aarch64) were uploaded.

The run confirms DEB/RPM build and metadata checks, Ubuntu disposable package lifecycle tests, synthetic H.264/H.265 RTP receiver decode, RTP impairment/sustained receiver tests, and Fedora-native DNF dependency/lifecycle tests. Fedora service activation remains untested (container lacks systemd PID 1). Fedora RPM distribution remains blocked pending combined-binary licensing/runtime codec review; Ubuntu RPMs are mechanics-only; aarch64 RPM and RHEL remain unqualified. Issue #35 therefore remains open for distribution clearance and any additional target qualification. No release was published.

## Evidence refresh — 2026-12-15 (recorder input boundaries and package merge)

### BLK-015 / Issue #32 — Recording — PARTIALLY IMPLEMENTED, OPEN

PR #43 merged to main as `d9e404847a2810b7d800d1c5935e25fe155b4f23`. Its exact head `bdcf47845b0074df52866b4a5fe553537abac892` passed [Actions run #49520266004](https://github.com/wildblue/wbstreamingserver/actions/runs/49520266004) on x86_64, aarch64 and Fedora 45 x86_64. It adds regression coverage for codec mismatch, packet size exceeding the configured byte limit, empty payload, dropped-frame accounting, recorder health after rejected caller input and no segment creation when all packets are rejected. The eight-test CTest suite passed on x86_64.

This closes only those input-rejection test gaps. Issue #32 remains open for deterministic queue saturation/backpressure with a blocked worker, proof slow storage cannot stall live streaming, disk-full/permission/write/mux failure handling, segment rotation and timestamp continuity, interrupted-recording recovery, raw/processed frame fan-out, service-user storage behavior, longer soak tests and hardware-encoder metadata/target-board validation. Avoid timing-dependent assertions; design a narrow injectable worker/muxer seam if required for deterministic failure tests.

The post-merge main run [#49521452589](https://github.com/wildblue/wbstreamingserver/actions/runs/49521452589) was still in progress at this update. Do not claim mainline validation until its exact-head jobs finish.

### BLK-017 / Issue #35 — RPM distribution — PARTIALLY QUALIFIED, OPEN

PR #42 merged as `9fff8d2131a98d53c4de59e885a9de499658b3cc`. Final exact-head [run #49518223483](https://github.com/wildblue/wbstreamingserver/actions/runs/49518223483) and post-merge main [run #49520078994](https://github.com/wildblue/wbstreamingserver/actions/runs/49520078994) passed x86_64, aarch64 and Fedora 45 x86_64. Fedora lifecycle checks are CI-qualified; Fedora RPM distribution remains blocked pending combined-binary GPL/runtime codec review. aarch64 RPM and RHEL remain unqualified. Ubuntu 24.04 DEBs remain the intended release scope.


## Evidence refresh — 2026-12-15 (recorder and RTP measurement updates)

### BLK-015 / Issue #32 — Recording — PARTIALLY IMPLEMENTED, OPEN
PR #45 (exact-head [run #49522569692](https://github.com/wildblue/wbstreamingserver/actions/runs/49522569692)), PR #46 (run #49523490471), PR #47 (run #49524354961) and PR #48 (run #49525207888) merged to main. All four exact-head runs passed x86_64, aarch64 and Fedora 45.

Current automated coverage: wrong codec, empty and oversized packets; bounded queue frame-count and byte-count limits while the worker is blocked; muxer write failure and `.partial` preservation; duration and size rotation at keyframes; non-monotonic timestamp rejection. The FFmpeg implementation is isolated behind worker-owned `IRecordingMuxer`; the producer-facing queue remains bounded.

Still open: actual ENOSPC/disk-full and permission loss, physical storage I/O failure, interrupted process recovery, stale partial-file handling/recovery tooling, raw/processed frame fan-out, longer slow-storage soak, hardware-encoder packet metadata and target-board validation. Do not equate fake muxer failure injection with a real filesystem failure.

### BLK-016 / Issue #16 — RTP transport robustness — PARTIALLY IMPLEMENTED, OPEN
PR #49 merged as `d1043b75c2ba8bd72beabe92b0ac1d166e6fb9d6`; exact-head [run #49526511225](https://github.com/wildblue/wbstreamingserver/actions/runs/49526511225) passed x86_64, aarch64 and Fedora 45. The local impairment proxy measures mean/p95/max proxy residence, RFC 3550 interarrival jitter, forwarded datagrams/s and Mbps, recovered late packets, unresolved sequence gaps and incomplete access-unit rate. CI reported 606 forwarded datagrams and 230 recovered late packets on each architecture; mean proxy residence 3.154/3.188 ms, p95 6.521/6.561 ms, jitter 3.33/3.29 ms, throughput 0.449/0.448 Mbps (x86_64/aarch64).

These results are loopback impairment-harness measurements, not RF/WFB-NG or end-to-end camera-to-display performance. Real WFB-NG integration, physical network tests and target-device measurements remain open.

Post-PR-49 main run #49527208342 was in progress at this update. No release tag or GitHub Release was created.


## Evidence refresh — 2026-12-16


### Release/package status
PR #31 merged as `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`; exact-head run [#48006909410](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) passed x86_64/aarch64 package build, install/upgrade, CLI and synthetic RTP decode checks. Current exact-main scheduled [run #49656993326](https://github.com/wildblue/wbstreamingserver/actions/runs/49656993326) passed x86_64, aarch64 and Fedora 45. GitHub currently lists no releases. Do not create a tag or publish without explicit release authorization. Fedora RPM distribution remains blocked pending GPL/runtime codec review; aarch64 RPM and RHEL remain unqualified.

### AI / low-light
PR #33's research documentation is merged. Issue #29 and #30 remain open. No model or dataset is cleared for bundling; source-code licence is not checkpoint/weight/data clearance. CPU reference, golden tests, temporal video stability and benchmark execution with legally cleared inputs remain outstanding. A733 NPU validation requires the exact board image, kernel driver, VIPLite runtime and physical board.

### Recording / frame fan-out
PR #58 merged immutable copied frame snapshots; exact-head [run #49551234303](https://github.com/wildblue/wbstreamingserver/actions/runs/49551234303) passed x86_64, aarch64 and Fedora 45. This proves the snapshot value/test, not raw/processed fan-out or zero-copy. Issue #32 remains open for actual recorder sink integration using the existing capture-before-mutation fan-out and independently bounded consumer queues, real ENOSPC/permission/write failures, interrupted-process recovery, long slow-storage soak and hardware encoder metadata/target qualification. Preserve live-stream nonblocking behavior.

### Stereo dual-camera integration (additional active PR)
[PR #92](https://github.com/wildblue/wbstreamingserver/pull/92) head `18d6597ff8f5063ea864cfae2a5754ae6711e3b1` is open but not mergeable (`dirty`). The latest successful workflow [#49616739568](https://github.com/wildblue/wbstreamingserver/actions/runs/49616739568) tested older head `2199d321173d5520d9f1d2a733dc1e38dbf04630`; current head has no check runs. GitHub reports the branch diverged from current main, so rebase/conflict resolution and a fresh exact-head matrix are mandatory. No physical camera qualification.

### Current mainline validation
Main `dbd8c76501bbe76028b5c66cd74bca8592ebc680` passed exact push run #49616943652 and scheduled run #49656993326 on x86_64, aarch64 and Fedora 45. All jobs and steps completed successfully. These are hosted software/package/loopback tests, not physical camera, RF/WFB-NG, target hardware, A733 NPU or production security qualification.


### Issue #32 correction — frame fan-out implementation now exists
PR #62 merged bounded immutable-frame queues (`ac31fb941bb812be80e36f781cee01e1d446785b`), exact-head [run #49566556963](https://github.com/wildblue/wbstreamingserver/actions/runs/49566556963) passed x86_64/aarch64/Fedora 45. PR #70 merged the combined raw/processed fan-out and generic consumer worker (`51a36b78e0fb360c00f1c15ae6f1483a2535de97`), exact-head [run #49579129492](https://github.com/wildblue/wbstreamingserver/actions/runs/49579129492) passed all three jobs. Raw capture snapshots are published before in-place transforms; processed snapshots are published after transforms and before encode. Each active branch creates one immutable copy per source frame, shared across independent bounded consumer queues. No active subscribers means no copy. PR #72 benchmark correction passed run #49581790892; these hosted measurements are diagnostic only.

This means raw/processed frame fan-out and generic asynchronous sink-worker infrastructure are implemented, not outstanding. Issue #32 remains open for connecting an actual recording sink to raw and/or processed frame subscriptions (current recorder consumes encoded software packets only), real filesystem ENOSPC/permission/write failures, crash/restart recovery policy, long-duration slow-storage soak, and hardware-encoder metadata/target validation. The generic worker cannot forcibly cancel an arbitrary blocking callback, so shutdown behavior for real storage sinks still requires careful design and testing.

PR #53's CPU benchmark harness passed exact-head run #49531528665, but it contains only a synthetic identity adapter and does not implement/select a low-light model or prove image-quality/temporal stability. Keep Issue #29/#30 open.
