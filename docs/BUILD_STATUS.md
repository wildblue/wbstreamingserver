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
- Pull requests targeting `main`, `ci/**`, `feature/**`, `fix/**`, `test/**`, `spike/**`, and `docs/**` trigger the workflow.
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
