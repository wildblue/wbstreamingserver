# Build and validation status

**Updated:** 2026-12-07  
**Integration branch:** ci/bring-up-build  
**Pull request:** [#1 — reproducible x86_64 and ARM64 build checks](https://github.com/wildblue/wbstreamingserver/pull/1)

## Latest verified run

<https://github.com/wildblue/wbstreamingserver/actions/runs/47873120409>

- Workflow: **Build and test FPV Streamer**
- Run: **#50**
- Commit: `7f1f0a47574c0a99c292196f92823053b1f77353`
- Result: **success**
- x86_64: configure, compile, CLI help, actual server startup, sample-image fallback, FFmpeg H.264 encode, UDP transmission, receiver decode of at least one frame, clean shutdown — passed.
- aarch64: configure, compile, CLI help smoke test, artifact upload — passed.

The end-to-end job currently runs on x86_64 only. ARM64 is compile/smoke-tested; no ARM64 runtime stream claim is made. Logs and binaries are attached to the Actions run and expire according to workflow retention.

The documentation overhaul is now committed in the same integration branch. Its final archive/organization commit is f8755aa; it changes documentation only. A fresh workflow run is being triggered on the final documentation tree so the exact current branch head is covered.

## Validation ladder

| Level | Test | Current state |
|---|---|---|
| 1 | CMake configure | Passed x86_64 + aarch64 |
| 2 | Compile fpv-streamer | Passed x86_64 + aarch64 |
| 3 | CLI help smoke test | Passed x86_64 + aarch64 |
| 4 | Unit tests for capture/encoder/transport | Not yet established in CI |
| 5 | Synthetic source → encoder → UDP receiver decode | Passed on x86_64 CI | Actual server process, sample-image fallback, FFmpeg H.264 software encoding, loopback UDP, FFmpeg receiver decoded at least one frame; run #50. |
| 6 | Physical V4L2 camera → encoder → UDP receiver decode | Not yet verified |
| 7 | Long-run stability, packet loss, latency and resource tests | Not yet verified |
| 8 | WFB-ng interoperability with standard receiver | Not implemented / not verified |
| 9 | Board-specific hardware encoder validation | Not implemented / not verified |

## Build workflow

File: .github/workflows/build.yml

- Native x86_64 and aarch64 Ubuntu 24.04 jobs run in parallel.
- CMake + Ninja build with ccache.
- Build artifacts are uploaded on success.
- Pushes to main, ci/**, feature/**, fix/**, test/**, spike/**, and docs/** and pull requests targeting main trigger the workflow. Independent workstream branches therefore get their own CI runs.

## Build status ledger

| Date | Commit | Result | Meaning |
|---|---|---|---|
| 2026-12-07 | 2c4d784 | x86_64 + aarch64 passed | Initial compile and CLI smoke test only. |
| 2026-12-07 | 7f1f0a4 | x86_64 + aarch64 passed; x86_64 UDP decode passed | Actual server emitted H.264 over loopback UDP; FFmpeg decoded at least one frame. Physical camera and ARM64 runtime remain unverified. |

Append new entries; do not overwrite history. Record failed runs too, including the first failing step and corrective commit. Always link the run.

## Next CI improvements

1. Add FFmpeg CLI to test dependencies.
2. Add deterministic synthetic frame source test.
3. Add a loopback UDP receiver integration test that decodes at least one H.264 frame.
4. Upload concise test logs and receiver output as artifacts on failure.
5. Split quick compile, unit/integration, and hardware-specific workflows so a failure in one lane does not block unrelated work.
6. Keep hardware jobs opt-in or self-hosted; never pretend generic hosted runners emulate vendor media hardware.
