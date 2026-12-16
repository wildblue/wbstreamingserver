# Development timeline and roadmap

**Planning snapshot:** 8 December 2026  
**Canonical source branch:** `main` (the repository's default branch; there is no `master` branch)  
**Status rule:** dates are planning windows, not delivery promises. A task changes to Done only when its acceptance evidence is linked from [Build status](BUILD_STATUS.md) and its issue/PR is closed or merged.

## At a glance

| Lane | Current status | Next proof point |
|---|---|---|
| Core x86_64/aarch64 build and synthetic RTP streaming | Verified baseline | Keep mainline CI green |
| H.264 and H.265 RTP packetization | Verified on hosted runners | Board/receiver interoperability beyond FFmpeg loopback |
| RTP impairment | Short deterministic loopback test integrated | Long soak, quantified receiver loss/recovery, RF test |
| Linux packages and first release | In progress on [release branch](https://github.com/wildblue/wbstreamingserver/tree/feature/release-packaging-roadmap) | Exact-head package build/install/upgrade CI, then first qualified tag |
| Low-light AI enhancement | Planned; [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29) | Model benchmark and CPU reference path |
| Video recording pipeline | Not implemented; [Issue #32](https://github.com/wildblue/wbstreamingserver/issues/32) | Timestamped file output, rotation, queue/backpressure and raw/enhanced fan-out |
| Low-light model benchmark | Parallel research; [Issue #30](https://github.com/wildblue/wbstreamingserver/issues/30) | Model/licence/dataset recommendation and CPU benchmark protocol |
| Allwinner A733 NPU | Research required | Exact board image + matching VIPLite/VIP driver + measured inference |
| Physical V4L2 cameras | Open: [#18](https://github.com/wildblue/wbstreamingserver/issues/18) | Capture/decode evidence on a named board and camera |
| WFB-NG interoperability | Open: [#17](https://github.com/wildblue/wbstreamingserver/issues/17) | Actual upstream wfb_tx/wfb_rx interoperability |
| Management API security | Open: [#19](https://github.com/wildblue/wbstreamingserver/issues/19) | Authentication, sessions, CSRF and deployment review |
| Hardware encoder contract | Open: [#20](https://github.com/wildblue/wbstreamingserver/issues/20) | Real backend qualification on a named board |

## Visual timeline

The Gantt chart is a planning view. "Verified baseline" tasks are historical evidence; future dates are target windows and move when hardware, licensing, or CI blockers demand it.

```mermaid
gantt
    title wildblue FPV Streamer — engineering roadmap
    dateFormat YYYY-MM-DD
    axisFormat %d %b
    section Verified baseline
    x86_64 + aarch64 build and CTest       :done, core, 2026-12-07, 2d
    H.264 / H.265 RTP receiver decode      :done, rtp, 2026-12-07, 2d
    Deterministic impairment CI            :done, impair, 2026-12-08, 1d
    section Release engineering
    DEB + RPM packaging workflow           :active, packages, 2026-12-08, 3d
    Package install / upgrade smoke tests  :pkgtest, after packages, 3d
    First v0.0.1 release qualification     :milestone, rel, 2026-12-14, 0d
    section AI low-light enhancement
    Model and dataset benchmark            :model, 2026-12-09, 6d
    CPU reference and frame-stage API      :cpuai, after model, 6d
    A733 VIPLite runtime compatibility    :npu, 2026-12-15, 8d
    A733 NPU inference / temporal tests    :npurun, after npu, 8d
    section Hardware and transport
    Physical V4L2 camera qualification     :camera, 2026-12-14, 8d
    WFB-NG interoperability                 :wfb, 2026-12-14, 10d
    Hardware encoder contract / board test:hwenc, 2026-12-16, 10d
    RTP long soak and RF validation        :soak, 2026-12-16, 10d
    section Security and product readiness
    Auth, sessions and CSRF                 :security, 2026-12-14, 10d
    Install / upgrade / rollback hardening :upgrade, 2026-12-17, 8d
    Release-readiness review                :milestone, ready, 2027-01-05, 0d
```

## Delivery sequence

### 8–14 December — release foundation

- [x] Establish multi-architecture mainline build and synthetic RTP decode gates.
- [x] Merge the short deterministic RTP impairment harness.
- [ ] Build DEB packages for Debian/Ubuntu and RPM packages for Fedora/RHEL on native amd64 and arm64 runners.
- [ ] Validate package metadata, runtime dependencies, service unit, configuration preservation and checksums.
- [ ] Run clean install, upgrade and uninstall tests in disposable containers/VMs.
- [ ] Publish `v0.0.1` only after the package workflow is green on the exact main commit and the release notes clearly state unsupported hardware/security features.

### 15–21 December — low-light and hardware discovery

- [ ] Compare candidate low-light models on a disclosed dataset; measure image quality, model size and CPU latency.
- [ ] Implement a real timestamped recording path and define raw/enhanced frame fan-out (#32).
- [ ] Define a frame-processing stage before encoding, with raw and enhanced recording choices.
- [ ] Identify the exact A733 board image, kernel NPU driver and VIPLite userspace runtime; verify their ABI match.
- [ ] Prepare physical-camera and hardware-encoder test procedures.
- [ ] Continue WFB-NG integration and licensing review separately from ordinary RTP/UDP.

### 22 December–4 January — hardware-backed proof

- [ ] Implement the optional A733 NPU adapter only after the runtime contract is verified.
- [ ] Measure inference latency, sustained FPS, memory, CPU/NPU load and temporal flicker on actual hardware.
- [ ] Complete physical V4L2 camera and hardware encoder qualification where hardware is available.
- [ ] Add long-duration transport tests and real RF interoperability evidence.
- [ ] Complete management API authentication, session expiry, CSRF and deployment review.

### 5–12 January — release-readiness review

- [ ] Re-run clean-install, upgrade, rollback and uninstall tests on both supported package architectures.
- [ ] Re-run mainline tests and inspect all release assets/checksums.
- [ ] Review open Critical/High blockers and decide whether the release scope must remain explicitly experimental.
- [ ] Publish only the capabilities supported by evidence; keep unqualified hardware and NPU features opt-in/experimental.

## Dependencies and stop conditions

- **A733 NPU:** hosted CI cannot prove NPU functionality. A named A733 board, compatible kernel driver, matching VIPLite runtime and vendor toolchain are required. Do not copy proprietary SDK binaries into this repository without redistribution permission.
- **Night enhancement:** an enhancement model can amplify noise, create halos or introduce temporal flicker. Keep raw frames available and make the transform opt-in until clip-level tests pass.
- **Packages:** compiling a binary is not the same as a successful package install. Dependencies, system user, service permissions, config preservation, upgrades and rollback need their own tests.
- **Security:** the management interface remains loopback-only until authentication and CSRF gates pass.
- **Transport:** RTP/UDP is not WFB-NG. Short synthetic impairment tests are not RF qualification or a long-duration soak.

## Related project records

- [Task queue: GitHub Issues #16–#21 and #29–#30, #32](https://github.com/wildblue/wbstreamingserver/issues)
- [Release workflow](../.github/workflows/release-packages.yml)
- [Release and package guide](RELEASING.md)
- [Architecture and data path](ARCHITECTURE.md)
- [Build/test evidence](BUILD_STATUS.md)
- [Blocking issue register](BLOCKING_ISSUES.md)
- [Multi-agent coordination](AGENT_COORDINATION.md)


## Status correction — 2026-12-09

The release packaging lane is no longer merely in progress: PR #31 merged into main and exact-head run #197 passed package build, metadata, clean install, configuration-preserving upgrade and uninstall checks on Ubuntu 24.04 x86_64/aarch64. Main exact-head run #205 repeated the package and streaming matrix successfully. The remaining release work is rollback/downgrade testing, native Fedora/RHEL RPM qualification or an explicit narrower support matrix, and exact-main/tag release workflow validation. No release tag or GitHub Release has been created.

The recording lane has advanced from design to a direct FFmpeg muxer implementation on PR #36, but is not complete. Exact-head run #204 passed direct H.264/H.265 recorder tests on both architectures. Source review found the server never constructs/initializes `video_recorder_`, so the production server path cannot record; explicit recorder shutdown is also missing. Keep recording marked blocked until the server integration and server-level playable-file test pass.

The AI lane remains research only. PR #33 documents source/weight/dataset licensing boundaries; no legally cleared benchmark input exists and no CPU model benchmark or A733 NPU support is claimed. Official Zero-DCE/Zero-DCE++ must not be bundled absent written permission.

## Status checkpoint — 2026-12-13

### CI/release and packaging
Main `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e` passed scheduled [Actions run #49001508661](https://github.com/wildblue/wbstreamingserver/actions/runs/49001508661) on x86_64 and aarch64, including regression tests, DEB/RPM build/metadata, install/upgrade, CLI, H.264/H.265 receiver decode, RTP impairment and artifact upload. PR #31 packaging and PR #38 release-tag safety are merged. Remaining packaging gate: downgrade/rollback and native RPM-host qualification under issue #35. Ubuntu-built RPMs are not RHEL-qualified.

### Recording
PR #36 remains draft at `0dc52bcaa884f5e8feda5437cac11c47eb3ef0c1`. Exact-head run [#48252166691](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691) failed both architectures in CTest step 7, `server-recording-e2e`; no active MPEG-TS segment was created. Compilation passed, later package/receiver/artifact steps were skipped. Do not merge until runtime detector path/config state is diagnosed and server-level output is finalized, FFprobe-verified and independently decoded on both architectures. Raw-frame fan-out, retention deletion and hardware encoder metadata qualification remain later milestones.

### AI enhancement
PR #33 is research documentation only. No executable benchmark input is cleared yet. Issue #29 remains unimplemented; CPU reference, temporal video stability and actual A733 NPU runtime validation are still required. Do not bundle official Zero-DCE/Zero-DCE++ implementations without written permission.


## 2026-12-14 investigation update

- Main remains at `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e`; scheduled [run #220](https://github.com/wildblue/wbstreamingserver/actions/runs/49133236810) passed x86_64/aarch64 with package, upgrade, CLI, RTP decode and impairment checks. Eight artifacts were uploaded.
- Documentation PR #39 exact head `da0d2b11e8775db582533170b62f101c8f2c3eb9` passed [run #219](https://github.com/wildblue/wbstreamingserver/actions/runs/49080023345). It remains open pending merge review.
- Recorder PR #36 remains blocked by [run #214](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691), failing `server-recording-e2e` on both architectures.
- New independent compression defect [Issue #40](https://github.com/wildblue/wbstreamingserver/issues/40): saliency threshold result is CV_32F but passed to `findContours`, which requires CV_8UC1. Fix and test on a separate branch/PR before treating recorder integration as validated.


## Status checkpoint — 2026-12-14 (post recorder milestone)

### Mainline and compression

Main is `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. PR #41 fixed the saliency contour mask conversion and merged as `75b041a3ea99c6c0a36b6631a8730afb22dbc66c`; Issue #40 is closed. Exact PR and post-merge main CI passed both x86_64 and aarch64.

### Recording milestone 1

PR #36 merged as `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. The software encoded-output path now has a bounded asynchronous MPEG-TS recorder for H.264/H.265, server startup/shutdown wiring, explicit codec/timing metadata, and tests for direct mux/decode plus the normal server lifecycle. Exact-head [run #49248685610](https://github.com/wildblue/wbstreamingserver/actions/runs/49248685610) and exact-main [run #49249350451](https://github.com/wildblue/wbstreamingserver/actions/runs/49249350451) passed both architectures.

**Issue #32 remains open.** Next recording work should be split into small independent tasks:
1. Preserve raw capture frames and implement explicit raw versus processed recording selection with a separate recording encoder path.
2. Add segment rotation tests for duration and size, keyframe boundaries and packet timing.
3. Stress bounded queue capacity/backpressure and prove live streaming remains independent under slow storage.
4. Inject disk-full, permission, write and muxer failures; verify recoverable partial-file behavior and clear status.
5. Verify service-user directory permissions, recording disabled by default, storage quotas and retention policy (automatic deletion remains disabled).
6. Run longer soak and target-board validation; qualify hardware encoder packet metadata separately.

### Packaging and AI

Issue #35 remains open for downgrade/rollback and native Fedora/RPM dependency resolution. Issues #29/#30 remain research/blocked: no cleared model/weight/data package, CPU reference benchmark, temporal video-stability results or A733 NPU runtime validation. No release tag or GitHub Release is authorized or created.

## Package qualification checkpoint — 2026-12-14

PR #42 exact head `7c59ba73c60111aee5edba1e9dc26dbf641fb1fd` passed [run #49256030543](https://github.com/wildblue/wbstreamingserver/actions/runs/49256030543) on x86_64, aarch64 and Fedora 45 native userland. Ubuntu DEB install/upgrade/rollback and configuration-preservation tests pass on both architectures. Fedora 45 DNF dependency resolution and RPM install/upgrade/downgrade/config/erase tests pass; the build uses FFmpeg 9 and OpenCV 4.13. The source now uses `AV_PROFILE_H264_HIGH` for FFmpeg 9 compatibility.

**Issue #35 remains open.** Fedora's `libavcodec-free` runtime is GPL-3.0-or-later, so the Fedora RPM is not distributed pending combined-binary licensing and runtime codec review. The release workflow publishes Ubuntu 24.04 DEBs plus Fedora build/dependency information only. aarch64 RPM and RHEL/other RPM distributions remain unqualified. The container unit test verifies systemd syntax but not service activation. No release tag or GitHub Release was created.


## Final package validation refresh — 2026-12-15

The final PR #42 head `8d2b4f3dea065067b22ac5aef5191b0b81f26244` passed exact-head [Actions run #49257302111](https://github.com/wildblue/wbstreamingserver/actions/runs/49257302111): x86_64, aarch64 and Fedora 45 x86_64 all green. Both architecture package bundles were downloaded and inspected; DEB metadata and payload file lists match amd64/arm64 Ubuntu 24.04 packages. Fedora RPM dependency/lifecycle tests pass in Fedora 45 but the RPM is not shipped pending GPL/runtime review; aarch64 RPM and RHEL remain unqualified. Issue #35 remains open. This supersedes the intermediate PR-head/run cited in the previous checkpoint. No release tag or GitHub Release was created.


## Package qualification checkpoint — 2026-12-15 (PR #42 current exact head)

PR #42 current head f2e1318c69c25071179a88b5923aef2fb488dfa5 passed exact-head [Actions run #49489443965](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965). x86_64 job #152352208905, aarch64 job #152352208399 and Fedora 45 x86_64 job #152353313679 all passed every step. Package bundles 16855116726 (x86_64) and 16854574203 (aarch64) were uploaded.

This completes CI test work for PR #42's package rollback/Fedora qualification change, subject to final review and exact-main validation after merge. Fedora RPM remains test-only pending GPL/runtime codec review; Ubuntu-generated RPMs remain mechanics-only; aarch64 RPM and RHEL remain unqualified. Issue #35 remains open for distribution clearance. No release tag or GitHub Release was created.

## Status checkpoint — 2026-12-15 (package qualification and recorder input validation)

### Package rollback / Fedora test qualification
PR #42 merged to main as `9fff8d2131a98d53c4de59e885a9de499658b3cc`. Final exact-head [run #49518223483](https://github.com/wildblue/wbstreamingserver/actions/runs/49518223483) and exact-main [run #49520078994](https://github.com/wildblue/wbstreamingserver/actions/runs/49520078994) passed x86_64, aarch64 and Fedora 45 x86_64. Issue #35 remains open because Fedora RPM distribution still needs GPL/runtime codec clearance; aarch64 RPM and RHEL are not qualified.

### Recorder test milestone
PR #43 merged as `d9e404847a2810b7d800d1c5935e25fe155b4f23`. Exact PR head `bdcf47845b0074df52866b4a5fe553537abac892` passed [run #49520266004](https://github.com/wildblue/wbstreamingserver/actions/runs/49520266004) across x86_64, aarch64 and Fedora 45 x86_64. Added tests cover wrong-codec, oversized and empty packet rejection, dropped-frame accounting and no output segment for rejected-only input. Exact-main [run #49521452589](https://github.com/wildblue/wbstreamingserver/actions/runs/49521452589) was still running when this checkpoint was written.

Issue #32 remains open. Next milestones: deterministic queue/backpressure and slow-storage isolation tests; mux/write/disk-full fault injection; segment rotation and timestamp continuity; partial-file recovery; raw/processed frame fan-out; and hardware encoder metadata qualification. No physical camera or target-board evidence is implied by hosted CI.

### AI enhancement
Issues #29/#30 remain research/blocked. Do not bundle Zero-DCE/Zero-DCE++ without written permission. Retinexformer source licence does not by itself clear checkpoint weights. CPU reference benchmarking requires separately cleared source, weights and input data; A733 NPU support requires runtime tests on the actual board.

No release tag or GitHub Release was created.


## Status checkpoint — 2026-12-15 (recording robustness and RTP measurement)

### Recorder robustness
- PR #45 merged `5771dad0c1bf4e15da40a05affa6793605b70054`, exact-head run #49522569692 passed x86_64/aarch64/Fedora 45. Added the worker-owned muxer boundary, deterministic slow-writer and write-failure tests, queue metrics and abort-preserves-partial behavior.
- PR #46 merged `dc075b8148c93b338c3008ff8459a661c2cbb436`, exact-head run #49523490471 passed all three jobs. Added duration rotation and timestamp monotonicity tests.
- PR #47 merged `891eced18039b77da3392a61cc5c83a6256c8d35`, exact-head run #49524354961 passed all three jobs. Added size rotation at keyframe coverage.
- PR #48 merged `56af2cc9a132d35ca849df9e44e49484138bfde7`, exact-head run #49525207888 passed all three jobs. Added byte-budget saturation test while the muxer is blocked.
- Issue #32 remains open for real filesystem failure/ENOSPC, crash recovery, raw/processed frame fan-out, slow-storage soak and hardware metadata/board qualification.

### RTP measurement
PR #49 merged `d1043b75c2ba8bd72beabe92b0ac1d166e6fb9d6`, exact-head run #49526511225 passed x86_64/aarch64/Fedora 45. CI impairment proxy reports measured residence latency, p95, RFC 3550 jitter, throughput, recovered late packets and incomplete access-unit rate. x86_64/aarch64 results are 3.154/3.188 ms mean proxy residence, 6.521/6.561 ms p95, 3.33/3.29 ms jitter and 0.449/0.448 Mbps. These are local injected-impairment measurements, not WFB-NG or RF latency. Issue #16 remains open for actual WFB-NG and target-device/network validation.

Post-PR-49 main run #49527208342 was still running when this checkpoint was prepared. No release tag or GitHub Release was created.


## Engineering checkpoint — 2026-12-16


### Completed since the prior checkpoint
- Release packaging PR #31 merged (`ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`); exact-head run [#48006909410](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) passed. This adds the experimental release path, not authorization to publish. No release/tag currently exists.
- Low-light model/license research PR #33 merged (`748ed6296da3dbf443628ca6fb4638366d555fac`); issue #29/#30 remain open pending legally cleared inputs, CPU reference and temporal video benchmark. No A733 NPU claim.
- Recorder design PR #34 and software encoded-output recorder PR #36 merged. Follow-up PRs #45–#48 added worker-owned muxer boundary, deterministic queue/backpressure, failure, rotation and timestamp tests. Issue #32 remains partial for real filesystem failures, crash recovery, raw/processed recorder sink integration, soak and hardware path.
- Immutable frame snapshot PR #58 merged (`a185058d14a3866da7cae67193825e94d2f5b0e0`); exact-head [run #49551234303](https://github.com/wildblue/wbstreamingserver/actions/runs/49551234303) passed x86_64/aarch64/Fedora 45. Snapshot owns a copy; this is not zero-copy.
- Stereo coordinator PR #90 merged as main `dbd8c76501bbe76028b5c66cd74bca8592ebc680`; exact-head [run #49607153885](https://github.com/wildblue/wbstreamingserver/actions/runs/49607153885) passed all three jobs.

### Current gate and next work
PR #92 adds opt-in timestamp pairing to the dual-camera manager. Its current head `18d6597ff8f5063ea864cfae2a5754ae6711e3b1` has no exact-head checks and is dirty against main; predecessor run #49616739568 passed only older head `2199d321173d5520d9f1d2a733dc1e38dbf04630`. Reconcile branch history, review conversion/config/lifecycle changes, and require fresh exact-head x86_64/aarch64/Fedora 45 validation before merge. Physical camera timing/synchronization remain unqualified.

Current main `dbd8c76501bbe76028b5c66cd74bca8592ebc680` passed push run #49616943652 and scheduled run #49656993326 on x86_64/aarch64/Fedora 45, including package lifecycle, H.264/H.265 RTP decode and impairment checks. These remain synthetic hosted validations. No physical camera, WFB-NG/RF, hardware encoder, A733 NPU or production security qualification is claimed.

No release tag or GitHub Release exists. Fedora RPM distribution remains pending GPL/runtime codec clearance; aarch64 RPM and RHEL are unqualified.


### Frame fan-out and CPU research update — 2026-12-16
- PR #53 merged the pluggable CPU benchmark harness; exact-head [run #49531528665](https://github.com/wildblue/wbstreamingserver/actions/runs/49531528665) passed x86_64/aarch64/Fedora 45. The synthetic identity adapter validates the harness only; no model is implemented or selected.
- PR #62 merged bounded immutable-frame queues; exact-head [run #49566556963](https://github.com/wildblue/wbstreamingserver/actions/runs/49566556963) passed all three jobs.
- PR #70 merged raw/processed frame fan-out and generic consumer worker; exact-head [run #49579129492](https://github.com/wildblue/wbstreamingserver/actions/runs/49579129492) passed all three jobs. The server snapshots raw frames before mutation and processed frames after transforms/before encoding, with independent per-consumer bounded queues. No sink-specific recorder/AI integration is provided yet.
- PR #72 benchmark correction passed [run #49581790892](https://github.com/wildblue/wbstreamingserver/actions/runs/49581790892); PR #84 muxer open/finalize failure tests passed [run #49602279534](https://github.com/wildblue/wbstreamingserver/actions/runs/49602279534).

Issue #32 remains partial for actual raw/processed recording sink integration, real storage faults, interrupted-process recovery, long slow-storage soak and hardware packet metadata. Issue #29 remains blocked on a legally cleared model/weight/data set, real CPU reference and temporal clip benchmarks; the harness alone does not meet that bar.
