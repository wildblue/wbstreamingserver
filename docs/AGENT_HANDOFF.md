# AI agent handoff — read before changing code

**Project:** wildblue FPV Streamer / wbstreamingserver  
**Repository:** https://github.com/wildblue/wbstreamingserver  
**Current integration branch:** ci/bring-up-build  
**Current pull request:** https://github.com/wildblue/wbstreamingserver/pull/1  
**Last handoff update:** 2026-12-07

## 1. Mission

Turn the existing C++ codebase into a demonstrably working low-latency video streamer. The first product milestone is deliberately narrow: capture a real camera or deterministic test source, encode valid video, transmit it using a documented standard transport, and decode it at a receiver. Do not expand feature claims until end-to-end evidence exists.

## 2. First actions for every new agent/session

1. Read this file, INDEX.md, FACTS_AND_GAPS.md, BUILD_STATUS.md, BLOCKING_ISSUES.md, PARALLEL_WORKSTREAMS.md, and GOVERNANCE.md.
2. Inspect the latest GitHub Actions run for the branch/commit you intend to change. A successful old run does not validate new code.
3. Inspect the latest commit and working tree; do not assume the branch has no uncommitted changes.
4. Read only the source files relevant to your assigned task. Avoid broad speculative rewrites.
5. Create a dedicated branch from the current integration branch. Do not commit unrelated work into another agent's branch.
6. Before coding, state the problem, acceptance test, files/interfaces affected, and whether the work can be isolated.

## 3. Verified baseline as of 2026-12-07

- Integration branch commit verified: `c412b5d96ad46f78b499974e3cfc7a2f6640cae5`.
- Latest recorded Actions run: [#115](https://github.com/wildblue/wbstreamingserver/actions/runs/47906724972); both x86_64 and aarch64 completed successfully.
- Both jobs passed dependency installation, compiler-cache restore, CMake configure, compilation, CLI help smoke test, cache statistics and artifact upload.
- Artifacts were uploaded for both architectures; they are short-lived CI artifacts, not a versioned release.
- The increased APT installation budget has now been verified on both architectures.
- The active video loop was changed from a callback/wait arrangement that could deadlock into active capture polling.
- Sample-image fallback health reporting was corrected.
- Placeholder hardware encoder paths are disabled rather than advertised as functional; FFmpeg software encoding is the intended fallback.
- The current video send path is ordinary UDP carrying encoded elementary-stream bytes. This is not WFB-ng.
- A successful compile and CLI help check do not prove camera capture, UDP delivery, or receiver playback.

See BUILD_STATUS.md for the evidence ledger and validation ladder.

## 4. Non-negotiable engineering rules

- Never label a feature working because a class, API, UI control, config key, or placeholder exists.
- Never claim WFB-ng, FEC, adaptive bitrate, hardware encoding, model training, recording, or a platform is supported without a working implementation and a test proving it.
- Do not silently substitute a proprietary packet format for a standard protocol.
- Do not fake success in tests. Tests must fail when expected behavior is absent.
- Keep software fallback reliable before adding hardware-specific acceleration.
- Prefer small, reviewable commits and tests close to the code they validate.
- No credentials, private keys, passwords, or personal configuration data in source or documentation.
- Treat external code, firmware blobs, vendor SDKs, and uploaded images as licensing/security review items before redistribution.
- Keep compatibility and protocol changes behind explicit interfaces; document wire formats and configuration migration.
- Do not expose the management API beyond localhost until strict parsing, authentication and CSRF controls have passed tests.

## 5. Parallel work model

Use the six lanes in PARALLEL_WORKSTREAMS.md: integration/CI, V4L2 capture, transport/WFB-NG, hardware encoders/platforms, web management/security, and packaging/release docs.

- New independent PRs target `ci/bring-up-build` while PR #1 remains open.
- PR #2–#4 are intentionally stacked because their end-to-end and capture/format changes currently have source dependencies.
- PR #5 security and PR #6 WFB-NG design are logically independent but currently inherit capture-branch history. Do not retarget blindly; isolate their actual changes onto clean branches first.
- Create a draft PR at task start so pull-request CI validates the work. Direct pushes to development branches do not trigger this workflow; pushes to `main` do.
- Do not let independent branches repeatedly cancel each other's CI: concurrency is scoped by workflow/ref.
- Avoid redundant full builds while a relevant run is already compiling; continue source review, test design, documentation or isolated work meanwhile.
- The nightly integration heartbeat is scheduled in the workflow but will only run after that workflow is on the default branch.

## 6. Definition of done

A change is done only when:
- acceptance criteria are written and met;
- relevant tests pass on the affected architecture(s);
- failure paths and resource cleanup are considered;
- documentation describes actual behavior and limitations;
- CI result is recorded against the exact commit;
- a reviewer can understand the change from the PR description and diff.

For streaming, the product-level acceptance gate is an end-to-end receiver decoding frames from the server. A compile-only green check is not that gate.
