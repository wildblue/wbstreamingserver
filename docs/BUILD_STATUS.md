# Build and validation status

**Updated:** 2026-12-07  
**Integration branch:** ci/bring-up-build  
**Pull request:** [#1 — reproducible x86_64 and ARM64 build checks](https://github.com/wildblue/wbstreamingserver/pull/1)

## Latest verified run

<https://github.com/wildblue/wbstreamingserver/actions/runs/47758123723>

- Workflow: **Build and test FPV Streamer**
- Run: **#13**
- Commit: 2c4d7842fdc9463a0d3f34b83374cd78f10b101d
- Result: **success**
- x86_64: configure, compile, CLI help smoke test, artifact upload — passed.
- aarch64: configure, compile, CLI help smoke test, artifact upload — passed.

Artifacts are attached to the Actions run and expire according to workflow retention. This does not prove a video stream has been received or decoded.

The documentation overhaul is now committed in the same integration branch. Its final archive/organization commit is f8755aa; it changes documentation only. A fresh workflow run is being triggered on the final documentation tree so the exact current branch head is covered.

## Validation ladder

| Level | Test | Current state |
|---|---|---|
| 1 | CMake configure | Passed x86_64 + aarch64 |
| 2 | Compile fpv-streamer | Passed x86_64 + aarch64 |
| 3 | CLI help smoke test | Passed x86_64 + aarch64 |
| 4 | Unit tests for capture/encoder/transport | Not yet established in CI |
| 5 | Synthetic source → encoder → UDP receiver decode | Not yet verified |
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
| 2026-12-07 | 2c4d784 | x86_64 + aarch64 passed | Compile and CLI smoke test only; no streaming proof. |

Append new entries; do not overwrite history. Record failed runs too, including the first failing step and corrective commit. Always link the run.

## Next CI improvements

1. Add FFmpeg CLI to test dependencies.
2. Add deterministic synthetic frame source test.
3. Add a loopback UDP receiver integration test that decodes at least one H.264 frame.
4. Upload concise test logs and receiver output as artifacts on failure.
5. Split quick compile, unit/integration, and hardware-specific workflows so a failure in one lane does not block unrelated work.
6. Keep hardware jobs opt-in or self-hosted; never pretend generic hosted runners emulate vendor media hardware.
