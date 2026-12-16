# Build and validation status

**Updated:** 2026-12-07  
**Integration branch:** ci/bring-up-build  
**Pull request:** [#1 — reproducible x86_64 and ARM64 build checks](https://github.com/wildblue/wbstreamingserver/pull/1)

## Latest verified run

[GitHub Actions run #115](https://github.com/wildblue/wbstreamingserver/actions/runs/47906724972)

- Workflow: **Build and test FPV Streamer**
- Commit: `c412b5d96ad46f78b499974e3cfc7a2f6640cae5`
- Result: **success**
- x86_64: dependency installation, compiler-cache restore, CMake configure, compile, CLI help smoke test, cache statistics, artifact upload, and job summary — all passed.
- aarch64: the same steps — all passed.
- Artifacts: `fpv-streamer-x86_64` and `fpv-streamer-aarch64`, both uploaded and unexpired at verification time (14-day retention).

This run verifies the increased APT installation budget on both architectures. It does **not** prove a video stream has been received or decoded.

Previous verified run: [run #111](https://github.com/wildblue/wbstreamingserver/actions/runs/47906489160), both architecture jobs passed.

## Validation ladder

| Level | Test | Current state |
|---|---|---|
| 1 | CMake configure | Passed x86_64 + aarch64 |
| 2 | Compile fpv-streamer | Passed x86_64 + aarch64 |
| 3 | CLI help smoke test | Passed x86_64 + aarch64 |
| 4 | Unit tests for capture/encoder/transport | Not yet established as a complete CI suite |
| 5 | Synthetic source → encoder → UDP receiver decode | Not yet verified end-to-end on current integration head |
| 6 | Physical V4L2 camera → encoder → UDP receiver decode | Not yet verified |
| 7 | Long-run stability, packet loss, latency and resource tests | Not yet verified |
| 8 | WFB-ng interoperability with standard receiver | Not implemented / not verified |
| 9 | Board-specific hardware encoder validation | Not implemented / not verified |

## Build workflow

File: `.github/workflows/build.yml`

- Native x86_64 and aarch64 Ubuntu 24.04 jobs run in parallel.
- CMake + Ninja build with ccache.
- Build artifacts are uploaded on success.
- Pushes to `main` trigger the workflow.
- Pull requests targeting `main`, `ci/**`, `feature/**`, `fix/**`, `test/**`, `spike/**`, and `docs/**` trigger the workflow for source/build changes. Markdown-only and `docs/`-only PRs are skipped; mixed code+documentation PRs still run.
- Matrix concurrency is capped at two jobs; `fail-fast: false` allows both architectures to finish.
- A nightly run is scheduled for 02:23 UTC. GitHub only executes scheduled workflows from the default branch, so this heartbeat is **not active until the workflow is merged into `main`**.
- A manual `workflow_dispatch` trigger is defined in YAML; dispatch availability depends on GitHub permissions/UI or an external caller.

## Build status ledger

| Date | Run / commit | Result | Meaning |
|---|---|---|---|
| 2026-12-07 | [#115](https://github.com/wildblue/wbstreamingserver/actions/runs/47906724972) / `c412b5d` | x86_64 + aarch64 passed | Dependency installation, configure, compile, CLI smoke test and artifacts all passed. No end-to-end streaming proof. |
| 2026-12-07 | [#111](https://github.com/wildblue/wbstreamingserver/actions/runs/47906489160) | x86_64 + aarch64 passed | Verified the increased dependency-installation budget. |
| 2026-12-07 | [#13](https://github.com/wildblue/wbstreamingserver/actions/runs/47758123723) | x86_64 + aarch64 passed | Earlier compile and CLI smoke-test baseline. |

Append new entries; do not overwrite history. Record failed runs too, including the first failing step and corrective commit. Always link the run.

## Next CI improvements

1. Add FFmpeg CLI to test dependencies.
2. Add deterministic synthetic frame source test.
3. Add a loopback UDP receiver integration test that decodes at least one H.264 frame.
4. Upload concise test logs and receiver output as artifacts on failure.
5. Split quick compile, unit/integration, and hardware-specific workflows so a failure in one lane does not block unrelated work.
6. Keep hardware jobs opt-in or self-hosted; never pretend generic hosted runners emulate vendor media hardware.


## End-to-end and security verification — 2026-12-07

| Run | Branch / PR | Result | Verified scope |
|---|---|---|---|
| [#47922329211](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211) | `test/udp-e2e-current` / PR #7 | x86_64 + aarch64 passed | Actual server → H.264 software encode → raw UDP → FFmpeg receiver decode; clean shutdown; logs and build artifacts uploaded. |
| [#47923072257](https://github.com/wildblue/wbstreamingserver/actions/runs/47923072257) | `fix/web-security-current` / PR #8 | x86_64 + aarch64 passed | Web-management containment CTest, compile, CLI smoke test, raw UDP end-to-end decode and artifacts. |
| [#47925258356](https://github.com/wildblue/wbstreamingserver/actions/runs/47925258356) | `fix/http-parser-hardening` / PR #9 | Failed on both architectures | CTest failed at the first new negative case because the test strings contained escaped backslashes instead of actual CRLF. Product compilation passed. Corrected in commit `4270622613518979edfdc3ffed8abb72ee77b696`. |
| [#47926020805](https://github.com/wildblue/wbstreamingserver/actions/runs/47926020805) | `fix/http-parser-hardening` / PR #9 | x86_64 + aarch64 passed | Expanded strict HTTP parser/method tests, compile, CLI smoke test, raw UDP end-to-end decode, artifacts. |
| [#47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536) | `feature/rtp-udp-packetization` / PR #10 | x86_64 + aarch64 passed | Actual server → H.264 RTP/UDP packetization → FFmpeg SDP receiver decode; both logs explicitly report frame decode and clean shutdown. |

The initial PR #9 test failure is retained in the ledger rather than erased. It was a test-harness escaping defect, corrected by the commit above and verified by the successful rerun.

The V4L2 camera work is in [PR #11](https://github.com/wildblue/wbstreamingserver/pull/11). At the last status check, both architecture jobs were still in dependency installation; no result is claimed here until that run completes.


| [#47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) | `feature/v4l2-camera-current` / PR #11 | x86_64 + aarch64 passed | V4L2 pixel-conversion CTest, compile, CLI smoke test and raw UDP end-to-end decode. Synthetic fixtures only; no physical camera attached. |
| [#47927329967](https://github.com/wildblue/wbstreamingserver/actions/runs/47927329967) | `test/rtp-packet-validation` / PR #12 | In progress at last check | Adds RTP header/sequence/timestamp/marker/FU-A validation proxy before FFmpeg decode. Do not claim a result until all steps finish. |


| [#47927329967](https://github.com/wildblue/wbstreamingserver/actions/runs/47927329967) | `test/rtp-packet-validation` / PR #12 | Initial run failed on both architectures | Validator stopped after the first access unit before FFmpeg had decoded a frame; test harness timing/lifecycle issue. Corrected by keeping proxy active until receiver exits. |
| [#47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770) | `test/rtp-packet-validation` / PR #12 | x86_64 + aarch64 passed | RTP v2 header/payload/MTU, sequence continuity, SSRC, timestamp grouping, marker placement and FU-A fragmentation validated; FFmpeg decoded H.264; clean shutdown and artifacts. |

The initial PR #12 failure is retained for audit. The corrected run is the acceptance evidence.


## Latest continuation verification — 2026-12-07

The previous entries above describe the initial CI bring-up. The following newer PR-specific evidence supersedes any older statement that end-to-end video or RTP validation is still pending:

| PR / run | Result | Verified scope |
|---|---|---|
| [#7 / #47922329211](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211) | x86_64 + aarch64 passed | Actual server, sample-image fallback, H.264 software encode, raw UDP send, independent FFmpeg receiver decode, clean shutdown and artifacts. |
| [#8 / #47923072257](https://github.com/wildblue/wbstreamingserver/actions/runs/47923072257) | x86_64 + aarch64 passed | Web-management localhost containment/security CTest plus compile, CLI and end-to-end raw UDP decode. |
| [#9 / #47926020805](https://github.com/wildblue/wbstreamingserver/actions/runs/47926020805) | x86_64 + aarch64 passed | Strict HTTP parser/method regression tests, compile, CLI and end-to-end decode. Earlier failing harness run is retained above. |
| [#10 / #47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536) | x86_64 + aarch64 passed | H.264 RTP/UDP packetization with independent FFmpeg SDP receiver decode and clean shutdown. |
| [#11 / #47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) | x86_64 + aarch64 passed | V4L2 synthetic pixel-conversion tests, compile, CLI and existing end-to-end gate. No physical camera. |
| [#12 / #47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770), run 130 | x86_64 + aarch64 passed | RTP v2 header/payload/size/SSRC/sequence/timestamp/marker checks, FU-A fragmentation validation, FFmpeg receiver decode, clean shutdown and artifacts. |

For run #47927938770, both jobs' step summaries were inspected individually: setup, checkout, dependency installation, compiler cache, configure, compile, CLI smoke test, end-to-end RTP validation/decode, diagnostic logs, cache statistics, artifact upload, job summary and post-job cleanup all succeeded.

### Current interpretation
- Synthetic end-to-end video delivery is demonstrated for raw UDP and H.264 RTP/UDP on hosted x86_64 and aarch64 runners.
- RTP packet structure and FU-A fragmentation are validated on a synthetic test stream. Dedicated packetizer edge-case unit tests and long-run/loss/reordering tests remain open.
- V4L2 format conversion has synthetic tests; real camera capture remains unverified.
- No WFB-NG process adapter, wfb_tx/wfb_rx interoperability, FEC/radio telemetry, or RF test is implemented.
- Web management remains localhost-only; parser hardening has passing tests on its PR, but authentication/session/CSRF/TLS and final review remain open.
- All PRs remain open drafts; no merge to main or release has occurred.


| [#47939249156](https://github.com/wildblue/wbstreamingserver/actions/runs/47939249156) | PR #14 / `test/rtp-packetizer-unit-tests` | x86_64 + aarch64 passed | Standalone Annex-B/RFC 6184 packetizer CTest (start-code parsing, marker placement, FU-A reconstruction, MTU rejection, invalid NALs, RTP header fields and sequence wrap), compile, CLI smoke test, RTP/UDP receiver decode, logs and artifacts. |


| [#47939618393](https://github.com/wildblue/wbstreamingserver/actions/runs/47939618393) | PR #14 exact head 7558ed1594e8fc1979638b70763957147ad25f00 | x86_64 + aarch64 passed | RTP packetizer CTest, sequence-statistics wrap fix, CLI smoke test, RTP/UDP FFmpeg receiver decode, diagnostics and artifacts. |
| [#47939821008](https://github.com/wildblue/wbstreamingserver/actions/runs/47939821008) | PR #1 integration workflow 339bcef6041099bb78ab0ea05a906482f2bc2f33 | x86_64 + aarch64 passed | Documentation-only PR path filters plus normal configure, compile, CLI smoke test and build artifact upload. This foundation run does not include the feature PRs' CTest/RTP gates. |


## Legacy PR inventory note — 2026-12-07

The open PR audit confirms legacy PRs #2–#6 remain open but are superseded by clean PRs #7, #11, #8/#9 and #13 respectively. They are not merge candidates. They remain open for historical review until owner decision.


## HEVC RTP validation — 2026-12-08 (in progress at handoff)

PR [#15](https://github.com/wildblue/wbstreamingserver/pull/15), head `5df6d1166d1037cab920c4fa488a2365f41ce6f2`, adds RFC 7798 HEVC RTP/UDP packetization and a second independent FFmpeg receiver-decode gate.

Latest run: [#152](https://github.com/wildblue/wbstreamingserver/actions/runs/47941081006).

At the latest step-level inspection:
- x86_64: dependency install, compiler cache restore, configure, compile, RTP packetizer unit tests, CLI smoke test and H.264 RTP receiver decode all passed. H.265 RTP/UDP receiver decode was active; artifacts and job summary were pending.
- aarch64: checkout passed; dependency installation was active; all later steps were pending.

Run #151 for the preceding HEVC commit was cancelled after the branch head changed. It is not a failure and is not validation evidence for the latest head. Run #152 must be rechecked before reporting final status.

The H.265 path is software FFmpeg HEVC encoder + RFC 7798 RTP/UDP. It is not WFB-NG and does not qualify hardware encoding.


## RFC 7798 HEVC RTP end-to-end gate — 2026-12-08

[Actions run #152](https://github.com/wildblue/wbstreamingserver/actions/runs/47941081006) completed successfully for PR [#15](https://github.com/wildblue/wbstreamingserver/pull/15), head `5df6d1166d1037cab920c4fa488a2365f41ce6f2`.

- x86_64: dependency install, cache restore, CMake configure, compile, RTP packetizer CTests, CLI help smoke test, H.264 RTP/UDP receiver decode, H.265 RTP/UDP receiver decode, log upload, ccache stats, binary artifact upload and job summary all passed.
- aarch64: the same steps all passed.
- Both architecture jobs completed with conclusion `success`; test logs and `fpv-streamer` artifacts were uploaded (14-day retention).
- The workflow's `Write job summary` and post-job cache cleanup completed successfully.

This is the first verified synthetic loopback H.265 RTP/UDP receiver-decode gate in this project. It does not validate physical camera capture, packet-loss recovery, WFB-NG interoperability, or hardware HEVC encoding. The preceding run #151 was cancelled after the branch head changed and is not counted as a failure.


## Mainline merge ledger — 2026-12-08

The owner explicitly authorized merging completed, qualified work. The following PRs are now integrated into `main`:

| PR | Merge | Exact validation evidence |
|---|---|---|
| [#1 CI foundation](https://github.com/wildblue/wbstreamingserver/pull/1) | Merged | [Run #157](https://github.com/wildblue/wbstreamingserver/actions/runs/47941689465), exact head `110a232e6033c521a1f75c2549aafbfef5ccfb20`; x86_64 + aarch64 build/configure/CLI checks passed |
| [#7 end-to-end UDP baseline](https://github.com/wildblue/wbstreamingserver/pull/7) | Merged | [Run #118](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211); actual server H.264 encode → UDP → FFmpeg decode passed on both architectures |
| [#10 H.264 RTP](https://github.com/wildblue/wbstreamingserver/pull/10) | Merged | [Run #121](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536); actual server RTP/UDP → FFmpeg H.264 decode passed on both architectures |
| [#12 RTP wire validation](https://github.com/wildblue/wbstreamingserver/pull/12) | Merged | [Run #130](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770); RTP header, sequence, timestamp, marker and FU-A checks plus FFmpeg decode passed on both architectures |
| [#14 H.264 packetizer tests](https://github.com/wildblue/wbstreamingserver/pull/14) | Merged | [Run #147](https://github.com/wildblue/wbstreamingserver/actions/runs/47939618393), exact head `7558ed1594e8fc1979638b70763957147ad25f00`; packetizer CTest and receiver decode passed on both architectures |
| [#13 WFB-NG design update](https://github.com/wildblue/wbstreamingserver/pull/13) | Merged | [Run #143](https://github.com/wildblue/wbstreamingserver/actions/runs/47939157697); documentation and baseline matrix passed; no WFB-NG implementation claim |
| [#23 HEVC RTP mainline integration](https://github.com/wildblue/wbstreamingserver/pull/23) | Merged as `f502e814cb46f65007eaad7914826adf645a4cdf` | [Run #169](https://github.com/wildblue/wbstreamingserver/actions/runs/47947697776), exact head `2b358d614dead871801e5df7dab314ee8beed06e`; H.264/HEVC packetizer CTests and actual-server H.264/H.265 FFmpeg RTP decode passed on both architectures |

After PR #23, [main run #171](https://github.com/wildblue/wbstreamingserver/actions/runs/47948022036) also completed successfully on exact main commit `f502e814cb46f65007eaad7914826adf645a4cdf`.

PR #15 was closed as superseded by PR #23. The HEVC implementation is in main; its validation scope remains software HEVC over synthetic loopback RTP/UDP only.

### RTP impairment follow-up

The deterministic impairment test implementation passed [run #170](https://github.com/wildblue/wbstreamingserver/actions/runs/47947938826) on x86_64 and aarch64. Both jobs passed all three CTests, CLI smoke test, unimpeded H.264/H.265 receiver decode, the eight-second impaired H.264 receiver session, diagnostic artifact upload and binary artifact upload.

The first attempts are retained:
- [Run #159](https://github.com/wildblue/wbstreamingserver/actions/runs/47944969918) failed because sequence-gap accounting counted a late-arriving packet twice. Corrected before run #170.
- [Run #166](https://github.com/wildblue/wbstreamingserver/actions/runs/47946758164) failed because the stacked branch lacked the H.264 RTP validator file after PR #12 had been integrated elsewhere. Corrected before run #170.

The original stacked PR #22 conflicts with current mainline history. A clean integration-only [PR #24](https://github.com/wildblue/wbstreamingserver/pull/24) carries only the impairment harness additions. Its exact-head [run #172](https://github.com/wildblue/wbstreamingserver/actions/runs/47948555396) is in progress; do not merge PR #24 until both architecture jobs pass.

### Current validation interpretation

- Main now has a reproducible x86_64/aarch64 CI foundation.
- Synthetic actual-server H.264 and H.265 RTP/UDP receiver decode is verified.
- H.264 and HEVC packetizer unit tests are integrated and passing.
- An eight-second deterministic impairment test passed on its implementation branch; clean mainline integration is pending.
- Physical V4L2 cameras, multi-planar capture, long-duration soak, real RF, WFB-NG interoperability, authentication/CSRF/TLS and hardware encoders remain unverified or unimplemented.
- The nightly schedule is now eligible to run from the default branch because PR #1 is merged. Verify the first scheduled run before treating the heartbeat as operational.
- Older statements above saying no merge to main occurred or that HEVC validation was still running are historical snapshots; this section is the current ledger.


## Mainline update after security and V4L2 integration — 2026-12-08

**Current main commit:** `ffb558066b5f08c8b8d5672cf32af7d11ec57c97`.

The following additional qualified work is now merged:

| PR | Integrated scope | Exact-head evidence |
|---|---|---|
| [#24](https://github.com/wildblue/wbstreamingserver/pull/24) | Deterministic RTP loss/duplication/reordering/jitter proxy, sequence/AU diagnostics and eight-second impaired receiver test | [Run #172](https://github.com/wildblue/wbstreamingserver/actions/runs/47948555396), exact head `dc3d4ec0bd60896f3cbb65389d2c7e573f2d1678`; x86_64 + aarch64 passed |
| [#26](https://github.com/wildblue/wbstreamingserver/pull/26) | Loopback-only web-management containment, strict HTTP parsing/URL decoding, route-method checks and security CTest | [Run #176](https://github.com/wildblue/wbstreamingserver/actions/runs/47949283373), exact head `096795ef6b77c71905b0ef473a9c90840d0e4c76`; x86_64 + aarch64 passed |
| [#27](https://github.com/wildblue/wbstreamingserver/pull/27) | Single-planar V4L2 capture lifecycle hardening and stride-aware YUV420/YVU420, NV12/NV21, YUYV/UYVY, RGB/BGR and MJPEG/JPEG conversion | [Run #178](https://github.com/wildblue/wbstreamingserver/actions/runs/47949800233), exact head `51e2203aa9067db9fc2c5c66870ce99f884e43ee`; x86_64 + aarch64 passed |

Mainline run [#177](https://github.com/wildblue/wbstreamingserver/actions/runs/47949567048) passed after the security merge. Mainline run [#179](https://github.com/wildblue/wbstreamingserver/actions/runs/47950123804) is validating the V4L2 merge; at this update x86_64 is running the CTest suite and aarch64 is compiling. Do not claim #179 complete until its final conclusion is success.

### Current integrated test coverage

- H.264 and HEVC packetizer unit tests.
- Web-management security/parser regression tests.
- Synthetic V4L2 pixel-format conversion tests.
- Actual-server H.264 and H.265 RTP/UDP receiver decode.
- Eight-second deterministic impaired H.264 RTP/UDP receiver session.
- x86_64 and aarch64 builds, CLI smoke tests, diagnostics and binary artifacts.

### Remaining validation boundaries

- No physical camera/device qualification, multi-planar capture or compressed H.264 camera-input support.
- No long-duration soak, real RF, retransmission, FEC or production receiver recovery.
- No WFB-NG interoperability or radio telemetry.
- Authentication/session management, CSRF, TLS/reverse-proxy policy and independent threat-model review remain open; management stays localhost-only.
- Hardware encoder backends remain disabled/unvalidated. Hosted aarch64 is not board qualification.
- The first scheduled nightly execution from main has not yet been confirmed.


## Latest mainline evidence — 8 December 2026

**Main commit:** `69a1ad30721b346464c82087cf14e9bc7b0e2c87`  
**Actions:** [run #181](https://github.com/wildblue/wbstreamingserver/actions/runs/47950482675) — completed successfully.

Both native architecture jobs (x86_64 on Ubuntu 24.04 and aarch64 on Ubuntu 24.04 ARM) passed every step:

1. Dependency installation and compiler-cache restore.
2. CMake configure and full compile, including packetizer/security/pixel-converter test binaries.
3. All CTests.
4. CLI help smoke test.
5. Actual-server H.264 RTP/UDP receiver decode.
6. Actual-server H.265 RTP/UDP receiver decode.
7. Eight-second deterministic RTP impairment receiver session.
8. Test diagnostics, compiler-cache statistics, build artifacts and job summaries.

This is strong hosted Linux userspace evidence. It does not qualify physical camera capture, A733 NPU, hardware encoding, WFB-NG/RF, management API public exposure or long-duration reliability.

## Linux release/package workflow — development branch

The release/package implementation is being developed on [feature/release-packaging-roadmap](https://github.com/wildblue/wbstreamingserver/tree/feature/release-packaging-roadmap).

- Workflow: `.github/workflows/release-packages.yml`
- Initial version: `v0.0.1`
- Package targets: amd64 + arm64
- Package formats: DEB + RPM
- Build script: `packaging/build-linux-packages.sh`
- Service: `packaging/fpv-streamer.service`

The normal build workflow also runs package smoke builds on both architectures. This branch has not yet passed its exact-head CI. No release tag or public package release has been created. See [RELEASING.md](RELEASING.md).


## Latest mainline evidence — 8 December 2026

**Main commit:** `69a1ad30721b346464c82087cf14e9bc7b0e2c87`  
**Actions:** [run #181](https://github.com/wildblue/wbstreamingserver/actions/runs/47950482675) — completed successfully.

Both native architecture jobs (x86_64 on Ubuntu 24.04 and aarch64 on Ubuntu 24.04 ARM) passed every step:

1. Dependency installation and compiler-cache restore.
2. CMake configure and full compile, including packetizer/security/pixel-converter test binaries.
3. All CTests.
4. CLI help smoke test.
5. Actual-server H.264 RTP/UDP receiver decode.
6. Actual-server H.265 RTP/UDP receiver decode.
7. Eight-second deterministic RTP impairment receiver session.
8. Test diagnostics, compiler-cache statistics, build artifacts and job summaries.

This is strong hosted Linux userspace evidence. It does not qualify physical camera capture, A733 NPU, hardware encoding, WFB-NG/RF, management API public exposure or long-duration reliability.

## Linux release/package workflow — development branch

The release/package implementation is being developed on [feature/release-packaging-roadmap](https://github.com/wildblue/wbstreamingserver/tree/feature/release-packaging-roadmap).

- Workflow: `.github/workflows/release-packages.yml`
- Initial version: `v0.0.1`
- Package targets: amd64 + arm64
- Package formats: DEB + RPM
- Build script: `packaging/build-linux-packages.sh`
- Service: `packaging/fpv-streamer.service`

The normal build workflow also runs package smoke builds on both architectures. This branch has not yet passed its exact-head CI. No release tag or public package release has been created. See [RELEASING.md](RELEASING.md).


## Release packaging and end-to-end verification — 2026-12-08

- PR: [#31 release/package workflow](https://github.com/wildblue/wbstreamingserver/pull/31).
- Exact pre-correction head: `88fc197a038810cd19471eb6b816e73cc8616e57`.
- Exact-head CI: [run #191](https://github.com/wildblue/wbstreamingserver/actions/runs/47992736207), x86_64 and aarch64 both passed.
- Both jobs passed CMake configure/build, CTest, DEB/RPM build and metadata checks, clean install, upgrade/config preservation and uninstall checks, CLI smoke, H.264 RTP/UDP receiver decode, H.265 RTP/UDP receiver decode, deterministic RTP loss/duplication/reordering/jitter receiver session, and artifact upload.
- Package artifacts inspected: `wbstreamingserver_0.0.1_amd64.deb`, `wbstreamingserver-0.0.1-1.x86_64.rpm`, `wbstreamingserver_0.0.1_arm64.deb`, and `wbstreamingserver-0.0.1-1.aarch64.rpm`. DEB dependencies include glibc >= 2.38 and Ubuntu 24.04 FFmpeg/OpenCV runtime package names. RPM install/upgrade was exercised on Ubuntu 24.04 with RPM tooling; Fedora/RHEL host compatibility is not yet qualified.
- Artifacts are temporary CI artifacts, not published release assets. No tag or GitHub Release exists yet.
- A follow-up correction changes release workflow concurrency and manual-dispatch behavior. Run #191 does not validate that new workflow revision; verify the new PR head and run before merge.

Validation boundaries: hosted CI does not prove physical camera operation, WFB-NG/RF interoperability, board-specific hardware encoders, A733 NPU operation, production management security, or long-run soak reliability. Recording and low-light enhancement remain unimplemented; see issues #29 and #32.


## Current mainline and release/recording status — 2026-12-09

**Default branch:** `main`  
**Main head inspected:** `b493357cb6bc8abea5d48535b0a20d0d67766e29`  
**Exact-main CI:** [run #205](https://github.com/wildblue/wbstreamingserver/actions/runs/48070728603) completed successfully on both x86_64 and aarch64. Both jobs passed configure, compile, CTest, DEB/RPM package build and metadata inspection, clean install/config-preserving upgrade, CLI smoke test, H.264/H.265 RTP receiver decode, impairment test, artifact uploads and cleanup. This is Ubuntu 24.04 runner evidence, not native Fedora/RHEL qualification.

### Release packaging

- [PR #31](https://github.com/wildblue/wbstreamingserver/pull/31) merged 2026-12-08 as merge commit `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`; exact PR head `c961de576b3b96ccdd5379378d5ee7fc87ae13ed` passed [run #197](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) on both architectures.
- Both architecture jobs completed every step, including package build/metadata, clean install, configuration-preserving upgrade and uninstall. DEB/RPM package artifacts were uploaded for amd64 and aarch64. The x86_64 DEB metadata requires glibc >= 2.38 and FFmpeg 6/OpenCV 4.6 SONAME packages; RPM dependency inspection derives matching runtime SONAME requirements.
- RPM install/upgrade was exercised using RPM tooling on Ubuntu 24.04, not a native Fedora/RHEL host. Do not claim Fedora/RHEL compatibility. No downgrade/rollback test was evidenced.
- No tag or GitHub Release has been created. The experimental `v0.0.1` workflow must only be manually dispatched from current `main` after release authorization and a green exact-main/tag workflow.

### Recording implementation review

- [PR #36](https://github.com/wildblue/wbstreamingserver/pull/36), exact head `c54c228dc92f93e58d005fc4b73088dceb8d969c`, passed [run #204](https://github.com/wildblue/wbstreamingserver/actions/runs/48008953036) on x86_64 and aarch64. Both jobs compiled the recorder, ran CTest including the direct H.264/H.265 MPEG-TS mux/decode test, and completed the remaining synthetic streaming and artifact steps.
- Source review found a blocking server integration gap: `Server::initialize_components()` never constructs or initializes `video_recorder_`. The normal server frame loop therefore never enqueues packets, even though the direct recorder unit/integration test passes. `Server::stop()` also does not explicitly stop/finalize the recorder.
- A blocking finding was posted on PR #36. Do not merge or claim server recording works until recorder initialization, optional-failure behavior, explicit shutdown and a server-level recording test are implemented and pass on both architectures.

### Research/design PRs

- [PR #33](https://github.com/wildblue/wbstreamingserver/pull/33) contains model/license/dataset research for #30; no benchmark was run because cleared model weights and datasets are not available. Official Zero-DCE/Zero-DCE++ remain excluded absent written permission; Retinexformer checkpoint rights remain separate from MIT source licensing.
- [PR #34](https://github.com/wildblue/wbstreamingserver/pull/34) contains source-grounded recorder design. Both PRs are stale against main and currently report merge conflicts; rebase/port only after review rather than merging their old heads.

This section supersedes earlier snapshots that described packaging as unstarted or recording as design-only. It does not close hardware, WFB-NG, AI/NPU, security or production-readiness gates.

## Engineering evidence refresh — 2026-12-13

### Current mainline
- Default branch `main`; head `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e`.
- Latest scheduled run [#49001508661](https://github.com/wildblue/wbstreamingserver/actions/runs/49001508661), workflow run 218, exact head match; completed 2026-12-12 17:06 UTC.
- Both x86_64 and aarch64 completed all substantive steps successfully: configure, compile, CTest, DEB/RPM package build and metadata verification, install/config-preserving upgrade, CLI smoke test, H.264 and H.265 RTP/UDP receiver decode, RTP impairment/sustained receiver test, diagnostics and artifact upload.
- Eight unexpired artifacts: streamer binaries, package bundles, UDP E2E logs and RTP impairment diagnostics for both architectures. Package artifact digests: x86_64 `e03275bd4f962e514f5066e7a11e81ae90871ba1e1dd0c64e36b7609e1b84017`; aarch64 `187cfd4c3b80a4a51bd97504f55af285cc46acd1bc52d1ea67b83cb4825da35c`.
- Hosted Ubuntu 24.04 evidence only. Ubuntu RPM tooling does not qualify Fedora/RHEL. No physical camera, WFB-NG/RF, hardware encoder or A733 NPU test is implied.

### Recorder PR #36
- Current head `0dc52bcaa884f5e8feda5437cac11c47eb3ef0c1`; draft and unmerged.
- Exact-head run [#48252166691](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691) completed failure on both architectures. Compile passed; CTest step 7, **Run unit, capture and protocol regression tests**, failed in `server-recording-e2e` with no active MPEG-TS segment. Later package, install, CLI, receiver and artifact steps did not run; artifact endpoint was empty.
- Run and both job `head_sha` values match the PR head. Checkout log SHA `cbe6f8a0...` is the synthetic pull-request merge commit, not a wrong source head.
- Mainline CI does not validate the recorder because PR #36 is not merged. Require server-level playable file, FFprobe metadata/timestamp checks and independent decode on both architectures.

Append-only evidence; retain earlier run history.


## 2026-12-14 — recorder CI root-cause investigation

Main remains at `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e`; scheduled [run #220](https://github.com/wildblue/wbstreamingserver/actions/runs/49133236810) passed both x86_64 and aarch64. The run's artifact metadata identifies that exact main SHA and contains eight artifacts (binaries, DEB/RPM package bundles, RTP/UDP logs and impairment diagnostics). Package bundle digests: x86_64 `sha256:116c173e4105a1962e78d0d57766208fcf4a1d2ed7bb26039aabe3696611e0e8`; aarch64 `sha256:1d1486bf03f6bad31ad46ed64fb86c97b539b78c137665aea867b714e3af2c45`. PR #39 exact head `da0d2b11e8775db582533170b62f101c8f2c3eb9` passed [run #219](https://github.com/wildblue/wbstreamingserver/actions/runs/49080023345) on both architectures.

Recorder PR #36 remains blocked at head `0dc52bcaa884f5e8feda5437cac11c47eb3ef0c1`; exact-head [run #214](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691) failed both architectures at CTest step 7, `Run unit, capture and protocol regression tests`, test `server-recording-e2e`. Source/log investigation now identifies a likely independent root cause in `src/video/compression.cpp`: the saliency threshold output remains CV_32F before `findContours`, which requires CV_8UC1. Tracked separately as [Issue #40](https://github.com/wildblue/wbstreamingserver/issues/40). No recorder success is claimed.


## 2026-12-14 — merged compression fix and recorder milestone

### Mainline exact-head validation

**Main head:** `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`  
**Exact-main [Actions run #49249350451](https://github.com/wildblue/wbstreamingserver/actions/runs/49249350451):** completed successfully on x86_64 and aarch64. Both jobs passed configure, compile, all eight CTests, DEB/RPM package build and metadata inspection, package install/config-preserving upgrade, CLI smoke test, H.264/H.265 RTP receiver decode, RTP impairment/sustained receiver tests, and artifact upload.

Eight unexpired artifacts were uploaded. Package bundle SHA-256:
- x86_64: `b70040a8c91625e8e9e8980b80e01ce3a95109b64f574f44f87e51209c6fd5e0`
- aarch64: `b3a70a2620f59f119df808c04c6c295f067734dc4269cb46470e42b569d4407a`

Downloaded package metadata was inspected: DEB architectures are amd64 and arm64 respectively. Both package sets require glibc >= 2.38, FFmpeg 6 and OpenCV 4.6 runtime libraries. These are Ubuntu 24.04 runner artifacts; native Fedora/RHEL dependency resolution is not established.

### Compression saliency fix

PR #41 merged as `75b041a3ea99c6c0a36b6631a8730afb22dbc66c`; Issue #40 is closed. Exact PR-head [run #49245090333](https://github.com/wildblue/wbstreamingserver/actions/runs/49245090333) and post-merge main [run #49247109360](https://github.com/wildblue/wbstreamingserver/actions/runs/49247109360) passed both architectures. The regression asserts a CV_8UC1 contour mask and exercises adaptive compression with synthetic frames.

### Recorder milestone

PR #36 merged as `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. Exact PR head `532e05fa80223959a33927288fff81ac7826a68b` passed [run #49248685610](https://github.com/wildblue/wbstreamingserver/actions/runs/49248685610) on both architectures. All eight CTests passed, including:
- direct software H.264/H.265 MPEG-TS muxing and independent decode;
- rejection of invalid first-packet DTS/PTS;
- server recording lifecycle with FFprobe codec/dimensions/frame count and independent FFmpeg decode of finalized output.

The run also passed package build/install/upgrade, CLI, H.264/H.265 RTP receiver decode and impairment tests. Package artifact SHA-256: x86_64 `31b5ee33703c0018ca8ad4f2da2d67933c564a4ee01e6e0424f5dfe85016e86b`; aarch64 `afd521345a3af7ab1923a6e695e3c9ae9eb604e213ba46f3f488c00753cf4246`.

**Recording remains partial.** Issue #32 is open: raw-frame fan-out, rotation qualification, queue/backpressure fault injection, disk-full/write-failure recovery, service permissions and longer soak tests remain. Hardware encoder metadata is not qualified. The server E2E uses synthetic sample-image fallback, not a physical camera or target board. Automatic retention deletion remains disabled.

### Other open gates

- Issue #35: package downgrade/rollback and native Fedora/RPM qualification remain untested.
- Issues #29/#30: AI low-light enhancement remains research-only; no cleared model/weights/dataset, CPU reference benchmark, temporal-stability test or A733 NPU runtime validation is claimed.
- No v0.0.1 tag or GitHub Release exists.

## 2026-12-14 — package rollback and Fedora 45 qualification (PR #42)

**Main before PR #42:** `748ed6296da3dbf443628ca6fb4638366d555fac`; exact-main [run #49251686567](https://github.com/wildblue/wbstreamingserver/actions/runs/49251686567) passed both architectures.  
**PR #42 exact head:** `7c59ba73c60111aee5edba1e9dc26dbf641fb1fd`; exact-head [run #49256030543](https://github.com/wildblue/wbstreamingserver/actions/runs/49256030543) passed x86_64, aarch64 and the Fedora 45 native-userland job. The release workflow YAML validation step also passed.

### Package lifecycle

Both Ubuntu architecture jobs passed build, CTest, package metadata inspection, install, next-patch upgrade, explicit rollback to the original version, installed-version assertions, configuration preservation, systemd unit parsing, CLI, H.264/H.265 RTP receiver decode and impairment tests. The test scripts derive base and next-patch versions from package metadata and refuse to run unless `PACKAGE_TEST_DISPOSABLE=1` is set.

Downloaded package bundle artifact digests:
- x86_64: `sha256:8142b23ea7820d6579f9383f354d9e9188c0bdbc3e63190398bbd814cda13d38`
- aarch64: `sha256:eca30ff682817a3e3eb42746b792aef599af86ccbdf5fb88f9d76d1ccc22a498`

DEB metadata was inspected for both architectures. Both require glibc >= 2.38, FFmpeg 6 runtime libraries (`libavcodec60`, `libavformat60`, `libavutil58`, `libswscale7`) and OpenCV 4.6 runtime libraries. Ubuntu-generated RPMs remain in CI bundles for package-manager mechanics only; those Ubuntu RPM tests use `--nodeps` and do not qualify RPM dependency resolution.

### Fedora 45 native-userland test

The Fedora job passed build, RPM generation, DNF dependency resolution, install, next-patch upgrade, downgrade with RPM dependency checks enabled, configuration preservation, `systemd-analyze verify`, CLI smoke test and package erase. Exact environment and dependency snapshot:
- Fedora release 45 (Forty Five), x86_64.
- `ffmpeg-free-devel` 9.0.3-1.fc45; `opencv-devel` 4.13.0-11.fc45; `libv4l-devel` 1.32.0-4.fc45; `json-c-devel` 0.18-9.fc45.
- Runtime SONAME requirements include `libavcodec.so.63`, `libavformat.so.63`, `libavutil.so.61`, `libswscale.so.10`, OpenCV `.413` libraries and glibc 2.38.

The Fedora `libavcodec-free` runtime package declares GPL-3.0-or-later ([Fedora Packages](https://packages.fedoraproject.org/pkgs/ffmpeg/libavcodec-free/)). The native RPM is therefore test-only pending combined-binary licensing and runtime codec-feature review. The release workflow publishes Ubuntu 24.04 DEBs plus Fedora build/dependency information only; it does not publish an RPM. aarch64 RPM and RHEL/other RPM distributions remain unqualified. The container is not booted with systemd as PID 1: unit syntax is verified, but service start/stop and daemon reload are not claimed.

### Compatibility finding and first-attempt diagnostics

The first Fedora 45 compile attempt, [run #49253067541](https://github.com/wildblue/wbstreamingserver/actions/runs/49253067541), found that FFmpeg 9 removed `FF_PROFILE_H264_HIGH`; the source now uses `AV_PROFILE_H264_HIGH`. An earlier Fedora job attempt, [run #49252271101](https://github.com/wildblue/wbstreamingserver/actions/runs/49252271101), stopped before compile because it queried a non-installed `fedora-release` RPM name; the workflow now reads `/etc/fedora-release` and records installed release package names.

No release tag or GitHub Release was created.


## Verification correction — 2026-12-15 (latest PR #42 exact head)

The earlier 2026-12-14 checkpoint above records an intermediate PR head. The final PR #42 head is **`8d2b4f3dea065067b22ac5aef5191b0b81f26244`**, validated by exact-head [Actions run #49257302111](https://github.com/wildblue/wbstreamingserver/actions/runs/49257302111) (event `pull_request`, attempt 1). The run completed successfully on 2026-12-14 09:47 UTC.

All jobs and steps completed successfully:
- x86_64 job #151542177788: YAML validation, build, CTest, DEB/RPM metadata/build, disposable install/upgrade/rollback/config preservation, CLI, H.264/H.265 RTP receiver decode, impairment/sustained receiver, artifacts.
- aarch64 job #151542178383: the same full sequence passed.
- Fedora 45 x86_64 job #151543494539: native build, DNF dependency resolution, install, upgrade, downgrade, config preservation, `systemd-analyze verify`, CLI and erase passed.

Exact-run package bundle artifacts:
- x86_64 artifact [16735967112](https://github.com/wildblue/wbstreamingserver/actions/runs/49257302111/artifacts/16735967112), 315,831 bytes; contains `wbstreamingserver_0.0.1_amd64.deb` and `wbstreamingserver-0.0.1-1.x86_64.rpm`.
- aarch64 artifact [16736622361](https://github.com/wildblue/wbstreamingserver/actions/runs/49257302111/artifacts/16736622361), 292,288 bytes; contains `wbstreamingserver_0.0.1_arm64.deb` and `wbstreamingserver-0.0.1-1.aarch64.rpm`.

I downloaded and inspected both bundles. DEB metadata reports amd64 and arm64 respectively, version 0.0.1, with glibc >= 2.38, FFmpeg 6 SONAME packages and OpenCV 4.6 runtime packages. Package file lists contain the executable, config, systemd unit and documentation. Ubuntu-built RPMs are retained only for `--nodeps` package-manager mechanics and are not dependency-qualified or released. Fedora-native RPM requirements in the exact run include FFmpeg 9 SONAMEs, OpenCV 4.13 SONAMEs and glibc 2.38; the GPL-linked Fedora RPM remains test-only.

This exact-head run supersedes the intermediate-head reference above for PR #42 readiness. The run exercises synthetic/sample-image streaming, not a physical camera, WFB-NG/RF or hardware encoder. Fedora container systemd service activation is not qualified. No release tag or GitHub Release was created.


## Verification refresh — 2026-12-15 (PR #42 current exact head)

Current PR head: f2e1318c69c25071179a88b5923aef2fb488dfa5. Exact-head [Actions run #49489443965](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965) completed successfully (pull_request event).

All three jobs and every listed step passed:
- x86_64 job #152352208905: YAML validation; dependency install; configure/compile; unit, capture and protocol regression tests; DEB/RPM build and metadata; disposable install/upgrade/rollback/config preservation; CLI; H.264/H.265 RTP/UDP decode; impairment/sustained receiver; logs and build artifacts.
- aarch64 job #152352208399: same full sequence passed.
- Native Fedora 45 x86_64 job #152353313679: native package build, DNF dependency resolution, install, upgrade, downgrade, configuration preservation, systemd unit syntax verification and erase passed.

Run artifacts (unexpired at inspection): x86_64 package bundle [16855116726](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965/artifacts/16855116726), 315,789 bytes; aarch64 package bundle [16854574203](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965/artifacts/16854574203), 292,277 bytes. Executable artifacts [16855695515](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965/artifacts/16855695515) and [16855131865](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965/artifacts/16855131865) and E2E/impairment diagnostics were also uploaded.

Fedora lifecycle passed, but the container is not booted with systemd as PID 1; service activation is not qualified. Ubuntu-generated RPM install tests use --nodeps only for package-manager mechanics. Fedora-native RPM remains test-only pending GPL/runtime codec review; aarch64 RPM and RHEL remain unqualified. DEBs target Ubuntu 24.04-era userspace and require glibc 2.38 plus the recorded FFmpeg/OpenCV ABI. This supersedes older PR #42 head/run references above. PR #42 remains open/draft pending final review and merge. No release tag or GitHub Release was created.

## Verification refresh — 2026-12-15 (PR #42 merge and recorder input-boundary tests)

### Package rollback / Fedora qualification
PR [#42](https://github.com/wildblue/wbstreamingserver/pull/42) merged to `main` as `9fff8d2131a98d53c4de59e885a9de499658b3cc`. Final exact-head [run #49518223483](https://github.com/wildblue/wbstreamingserver/actions/runs/49518223483) passed x86_64, aarch64 and Fedora 45 x86_64. The post-merge exact-main [run #49520078994](https://github.com/wildblue/wbstreamingserver/actions/runs/49520078994) also passed all three jobs. This completes CI validation for the package rollback/Fedora test-only qualification change; distribution limitations in the earlier sections remain in force.

### Recorder input rejection
PR [#43](https://github.com/wildblue/wbstreamingserver/pull/43), exact head `bdcf47845b0074df52866b4a5fe553537abac892`, passed [run #49520266004](https://github.com/wildblue/wbstreamingserver/actions/runs/49520266004) on x86_64, aarch64 and Fedora 45 x86_64. The change adds deterministic public-API tests for wrong-codec, oversized and empty encoded packets, dropped-frame accounting, recorder health after caller-input rejection, and absence of output segments when every input is rejected. The x86_64 job compiled the test and passed all eight CTests, including video-recorder muxing and server-recording E2E.

PR #43 was merged to `main` as `d9e404847a2810b7d800d1c5935e25fe155b4f23`. Exact-main push run [#49521452589](https://github.com/wildblue/wbstreamingserver/actions/runs/49521452589) was still in progress at this documentation update; do not record it as passed until all jobs and steps complete.

Issue #32 remains open. This test adds input-boundary coverage only; it does not qualify queue saturation under a blocked worker, slow/damaged storage, disk-full/write failures, segment rotation, crash recovery, raw/processed frame fan-out, hardware encoder metadata or target-board behavior.

No release tag or GitHub Release was created. Fedora RPM remains test-only pending GPL/runtime codec review; aarch64 RPM and RHEL remain unqualified.


## Verification refresh — 2026-12-15 (recorder robustness and RTP measurements)

### Recorder robustness milestones
- PR [#45](https://github.com/wildblue/wbstreamingserver/pull/45), exact head `e6a217f764f475c90eeb89b66e2d8b9c6dc59ddc`, passed [run #49522569692](https://github.com/wildblue/wbstreamingserver/actions/runs/49522569692) on x86_64, aarch64 and Fedora 45. Merged as `5771dad0c1bf4e15da40a05affa6793605b70054`. Introduced the recording-internal `IRecordingMuxer` boundary, FFmpeg backend, deterministic blocked-writer/failure tests, queue depth/high-watermark metrics and explicit abort-without-promotion behavior.
- PR [#46](https://github.com/wildblue/wbstreamingserver/pull/46), exact head `a76f4ca800663fc1855cc1bf5ccf32030da20378`, passed [run #49523490471](https://github.com/wildblue/wbstreamingserver/actions/runs/49523490471) on x86_64, aarch64 and Fedora 45. Merged as `dc075b8148c93b338c3008ff8459a661c2cbb436`. Added duration-rotation-at-keyframe and non-monotonic timestamp rejection tests.
- PR [#47](https://github.com/wildblue/wbstreamingserver/pull/47), exact head `40b0effa14aa85302335d9be202a4c2d5db96e47`, passed [run #49524354961](https://github.com/wildblue/wbstreamingserver/actions/runs/49524354961) on x86_64, aarch64 and Fedora 45. Merged as `891eced18039b77da3392a61cc5c83a6256c8d35`. Added size-threshold rotation-at-keyframe coverage.
- PR [#48](https://github.com/wildblue/wbstreamingserver/pull/48), exact head `0cf99440405ee95372f9bbbcae256049497a817e`, passed [run #49525207888](https://github.com/wildblue/wbstreamingserver/actions/runs/49525207888) on x86_64, aarch64 and Fedora 45. Merged as `56af2cc9a132d35ca849df9e44e49484138bfde7`. Added deterministic byte-budget backpressure coverage, distinct from frame-count saturation.
- Post-merge main runs #49523317703, #49524262226, #49525076845 and #49526584834 all passed x86_64, aarch64 and Fedora 45.

Recorder coverage now includes codec/empty/oversized input rejection, bounded frame-count and byte-count queues under a blocked muxer, muxer failure and preservation of incomplete `.partial` output, duration and size rotation at keyframes, and monotonic timestamp enforcement. Issue #32 remains open: real disk-full/permission/write-failure behavior, process-crash recovery, raw/processed frame fan-out, longer storage soak, hardware-encoder metadata and target-device qualification are not complete.

### RTP transport measurement milestone
PR [#49](https://github.com/wildblue/wbstreamingserver/pull/49), exact head `0aa456001ceb157869a689915f985d0f65c6ba09`, passed [run #49526511225](https://github.com/wildblue/wbstreamingserver/actions/runs/49526511225) on x86_64, aarch64 and Fedora 45. Merged as `d1043b75c2ba8bd72beabe92b0ac1d166e6fb9d6`.

The local deterministic RTP impairment proxy now reports proxy residence mean/p95/max, RFC 3550 interarrival jitter, forwarded datagrams/s and Mbps, recovered late packets, sequence gaps and incomplete access-unit rate. CI observed 606 forwarded datagrams and 230 recovered late packets on both architectures. x86_64: mean 3.154 ms, p95 6.521 ms, max 26.987 ms, jitter 3.33 ms, 56.26 datagrams/s, 0.449 Mbps. aarch64: mean 3.188 ms, p95 6.561 ms, max 26.931 ms, jitter 3.29 ms, 56.20 datagrams/s, 0.448 Mbps. These are local proxy measurements under the injected impairment profile, not RF/WFB-NG or camera-to-display latency. Issue #16 remains open for real WFB-NG and target-network/device validation.

Post-PR-49 main run [#49527208342](https://github.com/wildblue/wbstreamingserver/actions/runs/49527208342) was still in progress when this update was prepared; verify its exact-main result before treating it as passed.

No release tag or GitHub Release was created.


## Live evidence refresh — 2026-12-16


### Current mainline
- Main is `dbd8c76501bbe76028b5c66cd74bca8592ebc680` (PR #90 merge). Exact post-merge push [run #49616943652](https://github.com/wildblue/wbstreamingserver/actions/runs/49616943652) passed x86_64, aarch64 and Fedora 45 native RPM qualification. The scheduled exact-main [run #49656993326](https://github.com/wildblue/wbstreamingserver/actions/runs/49656993326) also passed all three jobs and all steps: configure, compile, CTest, diagnostic frame-fanout benchmark, DEB/RPM build and metadata, install/upgrade/rollback/config preservation, CLI smoke test, H.264/H.265 RTP receiver decode, RTP impairment/sustained receiver, artifact upload and cleanup.
- Run #49656993326 uploaded x86_64/aarch64 executable, package, UDP E2E, RTP impairment and frame-fanout diagnostic artifacts. Artifact SHA-256 values are retained by Actions; artifacts are temporary CI outputs, not a published release.

### Recent merged milestones
- PR #31 merged as `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`; exact-head [run #48006909410](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) passed x86_64 and aarch64 package builds, lifecycle smoke tests, H.264/H.265 receiver decode and RTP impairment. The run uploaded executable and test-diagnostic artifacts, but not the final DEB/RPM package bundles. Later exact-main run #49656993326 uploaded both architecture package bundles and their metadata was inspected. Release list currently empty: no tag or GitHub Release has been published. Intended manual release remains from main with `v0.0.1`, only after explicit release authorization and green tag workflow.
- PR #33 merged as `748ed6296da3dbf443628ca6fb4638366d555fac`. Research only: official Zero-DCE/Zero-DCE++ remain non-commercial; Retinexformer source MIT does not clear checkpoints; third-party reimplementation weights/data need independent clearance. Issues #29/#30 remain open; no model/data bundle or CPU reference is accepted.
- PR #34 merged as `a17827abbd2886ff2b72c33b1842f205961f598f`; PR #36 recorder implementation merged as `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. Recorder is the bounded asynchronous software-encoded H.264/H.265 MPEG-TS path; queue, muxer, rotation and synthetic fault tests have since expanded in PRs #45–#48. Issue #32 remains partial for real filesystem faults, crash recovery, raw/processed recording sink integration, long storage soak and hardware metadata/board qualification.
- PR #58 immutable captured-frame snapshot adapter merged as `a185058d14a3866da7cae67193825e94d2f5b0e0`. Exact-head [run #49551234303](https://github.com/wildblue/wbstreamingserver/actions/runs/49551234303) passed x86_64, aarch64 and Fedora 45; includes snapshot CTest, package lifecycle, H.264/H.265 decode and RTP impairment. It copies pixels into immutable owned storage; no zero-copy or raw/processed recording claim. PRs #62 and #70 subsequently added bounded per-consumer queues and raw/processed server fan-out.
- PR #90 coordinator core merged as current main `dbd8c76501bbe76028b5c66cd74bca8592ebc680`. Exact-head [run #49607153885](https://github.com/wildblue/wbstreamingserver/actions/runs/49607153885) passed x86_64, aarch64 and Fedora 45.

### Current open integration PR
- [PR #92](https://github.com/wildblue/wbstreamingserver/pull/92), head `18d6597ff8f5063ea864cfae2a5754ae6711e3b1`, integrates opt-in timestamp pairing into the dual-camera manager. Its predecessor run [#49616739568](https://github.com/wildblue/wbstreamingserver/actions/runs/49616739568) passed all steps, but tested older head `2199d321173d5520d9f1d2a733dc1e38dbf04630`, not the current head. Current head has no check runs and is pending; GitHub reports `mergeable_state=dirty` because its branch diverges from main. It has no formal review submissions or inline review threads. Do not merge until the branch is reconciled, exact-head CI and all jobs pass, and diff review is complete. No physical camera qualification is implied.

RPM caveat remains: Fedora 45 native lifecycle is CI-tested, but RPM distribution remains test-only pending GPL/runtime codec review; aarch64 RPM and RHEL are not qualified. Ubuntu 24.04-built package ABI limitations remain. No release tag or GitHub Release was created.


### Frame fan-out and CPU benchmark follow-up — verified 2026-12-16
- PR #53 merged the pluggable CPU benchmark harness as `d5c2b74a58f4c51444ada6dd4c63888b32234bbd`; exact-head [run #49531528665](https://github.com/wildblue/wbstreamingserver/actions/runs/49531528665) passed x86_64, aarch64 and Fedora 45. It is an adapter/protocol harness with a synthetic identity adapter, not an actual low-light model or quality result.
- PR #62 merged the bounded immutable-frame queue as `ac31fb941bb812be80e36f781cee01e1d446785b`; exact-head [run #49566556963](https://github.com/wildblue/wbstreamingserver/actions/runs/49566556963) passed all three jobs.
- The combined raw/processed fan-out and consumer worker implementation is in main through PR #70, merge commit `51a36b78e0fb360c00f1c15ae6f1483a2535de97`; exact-head [run #49579129492](https://github.com/wildblue/wbstreamingserver/actions/runs/49579129492) passed x86_64, aarch64 and Fedora 45. Raw snapshots are published before mutation; processed snapshots after the transform chain and before encoding. Each active branch makes one immutable copy per source frame and shares it across that branch's bounded per-consumer queues. No subscribers means no copy. The generic worker isolates callbacks from the producer, but callback completion is not forcibly cancellable.
- PR #72 merged the fan-out benchmark metric correction; exact-head [run #49581790892](https://github.com/wildblue/wbstreamingserver/actions/runs/49581790892) passed all three jobs. Benchmark numbers remain hosted diagnostic data, not target hardware results.
- PR #84 added muxer open/finalize failure injection; exact-head [run #49602279534](https://github.com/wildblue/wbstreamingserver/actions/runs/49602279534) passed all three jobs.

Issue #32 is therefore further along than the previous summary: immutable snapshots, bounded per-consumer queues, raw/processed server fan-out and a generic sink worker are implemented and CI-tested. What remains is an actual recorder/AI consumer integration using those frame branches, plus real filesystem ENOSPC/permission/write failures, process interruption/recovery semantics, long slow-storage soak, and hardware-encoder metadata/target qualification. The existing recorder still records the processed software-encoded packet path, not raw-frame snapshots.


### Package artifact inspection — exact-main run #49656993326
The run's `wbstreamingserver-packages-x86_64` and `wbstreamingserver-packages-aarch64` ZIP artifacts were downloaded and inspected. Each contains one `wbstreamingserver` 0.0.1 DEB and one RPM. The x86_64 DEB declares `amd64`; the aarch64 DEB declares `arm64`. Both DEBs require glibc >=2.38, FFmpeg 6 runtime SONAME packages and OpenCV 4.6 runtime packages, confirming an Ubuntu 24.04-era baseline rather than generic Debian compatibility. The package payload contains `/usr/bin/fpv-streamer`, `/etc/wbstreamingserver.conf`, a systemd unit and documentation. Maintainer scripts create the `wbstreamer` system account and optionally add it to `video`; the service is installed but not enabled or started automatically. Recording defaults to disabled. The systemd unit uses the dedicated user/group and basic systemd hardening.

The same Actions job ran `dpkg-deb --info/--contents`, `rpm -qp --info`, `rpm -qp --requires` and the disposable install/upgrade/rollback/config-preservation test. Both architecture jobs passed. The separate Fedora 45 native RPM lifecycle job also passed. RPM files remain CI test artifacts only; licensing/runtime codec clearance is still a distribution blocker. The x86_64 and aarch64 artifact ZIP SHA-256 values are `c132289c3d4c94c0aa35c4ae03de181809954b08999eeeefe05ce83954240c69` and `e1a9b1ef04945ad4e96fce168a4a41507c946072a4fc730077c815bd2e424528` respectively.
