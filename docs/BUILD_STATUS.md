# Build and validation status

**Updated:** 2026-12-07  
**Integration branch:** ci/bring-up-build  
**Active capture workstream:** feature/v4l2-format-support  
**Active security workstream:** fix/web-security-baseline  
**Pull request:** [#1 — reproducible x86_64 and ARM64 build checks](https://github.com/wildblue/wbstreamingserver/pull/1)

## Latest verified run

<https://github.com/wildblue/wbstreamingserver/actions/runs/47873911275>

- Workflow: **Build and test FPV Streamer**
- Run: **#51**
- Commit: `009bf215dd74b1bd3cb7328acaf8245c8e44c922`
- Result: **success**
- x86_64: configure, compile, CLI help, actual server startup, sample-image fallback, FFmpeg H.264 encode, UDP transmission, receiver decode of at least one frame, clean shutdown — passed.
- aarch64: the same configure, compile, CLI, server, sample fallback, H.264, UDP, receiver-decode, and clean-shutdown checks — passed.

Both architectures ran the integration test natively on GitHub-hosted runners. This is not board-specific hardware validation. Logs and binaries are attached to the Actions run and expire according to workflow retention.

The current synthetic-stream baseline is in PR #2. V4L2 buffer lifecycle hardening is in PR #3. Pixel-format negotiation/conversion is in PR #4. Native aarch64 build, pixel-conversion tests, CLI smoke test and synthetic UDP decode passed in run [#47885800255](https://github.com/wildblue/wbstreamingserver/actions/runs/47885800255); x86_64 has not completed. Web containment is in PR #5; native aarch64 compile and synthetic UDP decode passed in run [#47886615772](https://github.com/wildblue/wbstreamingserver/actions/runs/47886615772); x86_64 has not completed.

## Validation ladder

| Level | Test | Current state |
|---|---|---|
| 1 | CMake configure | Passed x86_64 + aarch64 |
| 2 | Compile fpv-streamer | Passed x86_64 + aarch64 |
| 3 | CLI help smoke test | Passed x86_64 + aarch64 |
| 4 | V4L2 pixel conversion unit tests | Passed aarch64; x86_64 pending |
| 5 | Synthetic source → encoder → UDP receiver decode | Passed on x86_64 + aarch64 CI | Actual server process, sample-image fallback, FFmpeg H.264 software encoding, loopback UDP, FFmpeg receiver decoded at least one frame on both native runners; run #51. |
| 6 | Physical V4L2 camera → encoder → UDP receiver decode | Not yet verified; required after format tests |
| 7 | Long-run stability, packet loss, latency and resource tests | Not yet verified |
| 8 | WFB-ng interoperability with standard receiver | Not implemented / not verified |
| 9 | Board-specific hardware encoder validation | Not implemented / not verified |

## Build workflow

File: .github/workflows/build.yml

- Native x86_64 and aarch64 Ubuntu 24.04 jobs run in parallel.
- CMake + Ninja build with ccache.\n- Build the dedicated pixel-conversion test executable and run it with CTest.\n- Run the actual-server UDP receiver-decode integration test on both native architectures.
- Build artifacts are uploaded on success.
- Pushes to main, ci/**, feature/**, fix/**, test/**, spike/**, and docs/** and pull requests targeting main trigger the workflow. Independent workstream branches therefore get their own CI runs.

## Build status ledger

| Date | Commit | Result | Meaning |
|---|---|---|---|
| 2026-12-07 | 2c4d784 | x86_64 + aarch64 passed | Initial compile and CLI smoke test only. |
| 2026-12-07 | 7f1f0a4 | x86_64 + aarch64 passed; x86_64 UDP decode passed | First server-to-receiver proof on x86_64. |
| 2026-12-07 | 009bf21 | x86_64 + aarch64 passed; UDP decode passed on both | Actual server emitted H.264 over loopback UDP; FFmpeg decoded at least one frame on both native CI runners. Physical camera and named-board runtime remain unverified. |

Append new entries; do not overwrite history. Record failed runs too, including the first failing step and corrective commit. Always link the run.

## Next CI improvements

1. Add a physical V4L2 camera integration lane using a self-hosted runner or explicitly attached test hardware.
2. Complete CI validation for the new unit tests covering YUV420/YVU420 stride handling, YUYV/UYVY, NV12, RGB24, MJPEG, and malformed buffers.
3. Add physical V4L2 tests for negotiated modes, capture stability, and image correctness.\n4. Test UDP loss, jitter, MTU boundaries, and receiver recovery; define whether RTP or MPEG-TS should replace the raw elementary-stream transport.
4. Add board-specific runtime jobs only when the hardware is genuinely available.
5. Keep hardware jobs opt-in or self-hosted; never pretend generic hosted runners emulate vendor media hardware.
