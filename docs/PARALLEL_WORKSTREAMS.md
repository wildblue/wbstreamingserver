# Parallel development workstreams

> **Current canonical process (2026-12-15):** Use [DESIGN_PRINCIPLES.md](DESIGN_PRINCIPLES.md), [FEATURE_WORK_PACKAGES.md](FEATURE_WORK_PACKAGES.md) and [FEATURE_WORK_PACKAGE_TEMPLATE.md](FEATURE_WORK_PACKAGE_TEMPLATE.md). Historical snapshots in this file are context only. Live issues, PRs, branch heads and exact-head CI are authoritative. Independent work continues while unrelated CI runs; acceptance remains task-specific.


> **Current governance notice (2026-12-15):** Owner delegation has been expanded. Agents may autonomously resolve non-`uncertain` issues, use task-related GitHub Actions write permissions, dispatch relevant workflows in the owner's other repositories, and merge qualified PRs after exact-head CI and review. The previous owner-approval-only merge rule below is obsolete. Issues labeled `uncertain` remain owner-controlled; releases/tags and other approval-boundary actions remain restricted. See [GOVERNANCE.md](GOVERNANCE.md).


**Historical snapshot date:** 2026-12-07 23:50 CET  
**Snapshot only:** The branch graph and issue/PR numbers in this document are historical. Re-query GitHub before using them.  
**Default branch:** `main` (verify live state)

## Operating principle

Keep independent engineering work moving in separate branches and PRs. Stack only when there is a real code or test dependency. CI evidence belongs to the exact PR head commit. Qualified PRs may be merged autonomously under current [GOVERNANCE.md](GOVERNANCE.md); releases/tags still require separate owner approval.

## Current live PR graph (verified against GitHub)

| PR | Branch → base | Work and current evidence |
|---|---|---|
| #1 | `ci/bring-up-build` → `main` | CI foundation, build matrix, caching, timeout/trigger policy and project handoff docs. Open, non-draft, not merged. Nightly schedule is not active until this workflow reaches the default branch. |
| #7 | `test/udp-e2e-current` → `ci/bring-up-build` | Clean integration baseline: actual server → H.264 software encode → raw UDP → FFmpeg receiver decode. Run #47922329211 passed x86_64 + aarch64. |
| #8 | `fix/web-security-current` → PR #7 | Loopback-only management containment and security CTest. Run #47923072257 passed both architectures. |
| #9 | `fix/http-parser-hardening` → PR #8 | Strict HTTP parsing, URL decoding and method allowlists/405. Corrected run #47926020805 passed both architectures. |
| #10 | `feature/rtp-udp-packetization` → PR #7 | H.264 Annex-B RTP/UDP packetizer. Run #47925492536 passed receiver decode on both architectures. |
| #11 | `feature/v4l2-camera-current` → PR #7 | V4L2 lifecycle and single-planar format conversion. Run #47926281087 passed synthetic conversion and end-to-end tests on both architectures; no physical camera. |
| #12 | `test/rtp-packet-validation` → PR #10 | RTP packet validator, FU-A checks and FFmpeg decode. Run #47927938770 (run 130) passed all steps on both architectures. |
| #13 | `docs/wfbng-plan-current` → PR #10 | Documentation-only WFB-NG plan update aligned with the RTP work. No implementation/interoperability claim. |

The PR state above is historical. Do not infer that any of those PRs remain open. Check live PR state. Do not retarget stacked PRs casually; each inherits changes from its base.

## Six workstream lanes

### Lane 0 — CI, integration and release engineering
- Keep x86_64 and aarch64 build/test jobs independent with `fail-fast: false`, compiler caching, bounded dependency installation, diagnostics and artifacts.
- Current CI foundation is PR #1. Run #148 validates the documentation-only path filter and baseline matrix; it is not active on main until owner-approved merge. Latest meaningful streaming gate is PR #14 run #47939618393, green on both architectures.
- Next: add focused packetizer unit tests and expand loss/long-run test coverage. Keep the nightly workflow marked inactive until PR #1 is merged by the owner.

### Lane 1 — Camera capture and pixel formats
- PR #11 owns V4L2 capture lifecycle and supported single-planar conversion (YUV420/YVU420, NV12/NV21, YUYV/UYVY, RGB24/BGR24 and MJPEG/JPEG to YUV420P).
- Hosted synthetic tests pass; no physical camera, multi-planar capture or compressed H.264 camera-input support is proven.
- Next: audit buffer lifecycle and add multi-planar only behind test fixtures; prepare a real-camera validation procedure without claiming hardware support.

### Lane 2 — Transport and WFB-NG
- PR #10 supplies H.264 Annex-B RTP/UDP. PR #12 validates packet structure and FU-A fragmentation; both architecture jobs pass.
- PR #13 updates design docs only. RTP is not WFB-NG.
- PR #14's focused packetizer unit tests now pass on both architectures. Next: packet-loss/reordering, jitter and long-run tests, then integrate with the upstream-managed WFB-NG service/profile UDP endpoint and prove real `wfb_tx`/`wfb_rx` radio interoperability. Do not independently manage radios or spawn `wfb_tx` as the default path. Review GPLv3-or-later boundary before redistribution.

### Lane 3 — Hardware encoders and platform support
- Software FFmpeg encode is the verified baseline. Hardware backends remain unvalidated/disabled rather than advertised as functional.
- New A733 lead: CedarC/VE2 external H.264 CLI exists, but it is a non-V4L2 vendor-runtime path with a redistribution caveat; see docs/PLATFORM_SUPPORT.md and BLK-012. No A733 backend is implemented or qualified.
- Next: define a non-vendored runtime contract and test on the named A733 board before implementing an adapter. Generic aarch64 CI is not board qualification.

### Lane 4 — Web management and security
- PR #8 contains the loopback-only security baseline; PR #9 adds strict parser and method tests.
- Both have passing x86_64/aarch64 CI on their exact PR heads. Authentication, session handling, CSRF, TLS/proxy deployment model and full review remain release blockers.
- Keep listener loopback-only; do not enable LAN/Internet exposure.

### Lane 5 — Packaging, operator docs and release readiness
- Maintain supported-device matrix, service/install/upgrade/rollback docs, configuration migration and release checklist.
- No production release is justified until camera, transport loss/recovery, WFB-NG if required, security, and named-board validation gates pass.
- Keep blocker register synchronized with the exact evidence and do not overstate CI results.

## Historical branch/CI rules snapshot

The branch topology below describes the 2026-12-07 integration model only. The current default branch and branch heads must be queried before creating work.

1. Branch from the current default branch or the explicitly selected live integration base; do not assume the old `ci/bring-up-build` branch is still the integration base.
2. New independent PRs target the integration base directly. Stack only for real source/API/test dependencies.
3. Create a draft PR at task start because development-branch pushes alone do not trigger this workflow; PR events are the validation trigger.
4. x86_64 and aarch64 run in parallel, capped at two matrix jobs. Avoid needless commits while a relevant run is compiling.
5. A nightly workflow scheduled for 02:23 UTC only runs from the default branch. It is not active while PR #1 remains open.
6. No merge to `main`, release publication, repository permission change or licensing decision without owner approval.

## Progress reporting contract
For each active lane, record branch/PR/head SHA, exact latest CI run and steps, last acceptance criterion passed, next action, blocker and whether owner action is required. A branch without a concrete next task is queued, not active. Continue independent work when another lane is blocked.


## Legacy PRs retained for history

The following open PRs are superseded by the clean workstream branches above. They are **not** current merge candidates and must not be merged:

| Legacy PR | Superseded by | Reason |
|---|---|---|
| #2 | #7 | Old end-to-end validation branch replaced by clean integration baseline |
| #3 and #4 | #11 | Old stacked V4L2 lifecycle/format chain replaced by clean camera branch |
| #5 | #8 and #9 | Old web-security chain replaced by containment and parser-hardening PRs |
| #6 | #13 | Old WFB-NG design branch replaced by current RTP-aligned service-integration design |

Keep them open for history until the owner decides to close them. No automatic closure or retargeting.


## Current coordination update — 2026-12-08

GitHub settings now confirm Issues, Wiki and Discussions are enabled. Six initial standalone tasks have been seeded as Issues #16–#21; see [AGENT_COORDINATION.md](AGENT_COORDINATION.md) for the claim/handoff protocol and queue policy.

New open PRs after the prior snapshot:
- PR #14 adds focused H.264 RTP packetizer unit coverage; base is `feature/rtp-udp-packetization`.
- PR #15 adds RFC 7798 HEVC RTP packetization; head `feature/hevc-rtp-packetization`, base `test/rtp-packetizer-unit-tests`. This is intentionally stacked on PR #14 because it reuses the shared RTP header/payload helper.

As verified 2026-12-08, PR #15's latest head is `5df6d1166d1037cab920c4fa488a2365f41ce6f2`. Actions run #152 is still in progress: x86_64 has passed dependency installation, configure, compilation, RTP packetizer CTests, CLI smoke test and H.264 RTP receiver decode; H.265 RTP receiver decode is active. aarch64 has completed checkout and is still installing dependencies. Do not claim the HEVC change green until both jobs complete successfully.

The repository has 15 open PRs (#1–#15). Several are deliberately stacked; agents must inspect current base/head ancestry before retargeting. The six seeded issues are additional queue entries, not permission to duplicate work already represented by open PRs.


## HEVC RTP gate completed — 2026-12-08

PR #15's latest head `5df6d1166d1037cab920c4fa488a2365f41ce6f2` passed [Actions run #152](https://github.com/wildblue/wbstreamingserver/actions/runs/47941081006) on x86_64 and aarch64. Both architecture jobs passed all packetizer tests and the actual server-to-FFmpeg H.264 and H.265 RTP/UDP receiver-decode steps; logs and binaries were uploaded. This closes the hosted synthetic HEVC RTP/UDP decode gate only. It does not close the WFB-NG, packet-loss/recovery, physical-camera or hardware-encoding work.


## Mainline state after merge batch — 2026-12-08

**Default branch:** `main`  
**Latest main commit:** `f502e814cb46f65007eaad7914826adf645a4cdf`  
**Main exact-head CI:** [run #171](https://github.com/wildblue/wbstreamingserver/actions/runs/47948022036), x86_64 + aarch64 passed.

### Merged work

| PR | Integrated scope | Evidence |
|---|---|---|
| #1 | CI foundation and coordination docs | #157, exact PR head passed both architectures |
| #7 | Actual server → H.264 encode → raw UDP → FFmpeg decode baseline | #118, both architectures |
| #10 | H.264 RTP/UDP packetization | #121, both architectures |
| #12 | RTP header/sequence/timestamp/marker/FU-A validator | #130, both architectures |
| #14 | H.264 packetizer unit tests | #147, both architectures |
| #13 | WFB-NG integration design documentation | #143 |
| #23 | RFC 7798 HEVC RTP/UDP packetization and H.265 receiver gate | #169, exact head, both architectures |

### Current open workstreams

| PR | Branch → base | Status and next action |
|---|---|---|
| #24 | `integration/rtp-impairment-mainline` → `main` | Clean mainline-only impairment test. Run #172 active; both jobs installing dependencies at last inspection. Merge only after exact-head x86_64/aarch64 success. |
| #8 | `fix/web-security-current` → `main` | Containment CTest passed on its branch in run #137, but base retarget exposed merge conflicts. Reconcile on a fresh mainline branch. |
| #9 | `fix/http-parser-hardening` → PR #8 | Strict parser/method tests passed as part of run #137; remains stacked until PR #8 integration is reconciled. |
| #11 | `feature/v4l2-camera-current` → `main` | Synthetic pixel conversion CTest passed in run #136; base retarget exposed conflicts. Reconcile on a fresh mainline branch. |

### Lane status

- **CI/release engineering:** CI foundation is on main. Nightly schedule is now eligible to run from the default branch; verify first scheduled execution. Keep x86_64/aarch64 evidence exact-head.
- **Camera capture:** PR #11 has synthetic format-conversion evidence, but is not integrated and has no physical camera validation. Multi-planar capture remains open.
- **Transport:** H.264 and H.265 RTP/UDP are integrated. Eight-second deterministic impairment implementation passed run #170; clean mainline integration is PR #24/run #172. Issue #16 remains open for long soak and RF validation.
- **WFB-NG:** architecture plan is integrated by PR #13; no executable adapter, wfb_tx/wfb_rx interoperability, radio telemetry or RF recovery is implemented.
- **Web security:** feature-branch containment/parser tests passed, but not integrated. Keep listener loopback-only; authentication, CSRF and TLS remain Critical release gates.
- **Hardware/platform:** hardware encoder paths remain disabled/unvalidated. Generic aarch64 CI is not named-board qualification.
- **Packaging/release:** continue issue #21; no release candidate until critical blockers close.

### Legacy branch handling

PR #15 is closed as superseded by PR #23. PR #22 is superseded by clean PR #24 and should be closed after #24 merges. PRs #2–#6 are historical/superseded and are not merge candidates. Do not merge any branch whose diff includes already-integrated parent work without first checking its merge base and conflicts.


## Mainline workstream update — 2026-12-08 (after PR #27)

**Current main:** `ffb558066b5f08c8b8d5672cf32af7d11ec57c97`.

### Merged work and evidence

| PR | Integrated scope | Exact-head Actions |
|---|---|---|
| #1 | CI foundation | #157 |
| #7 | Synthetic server → raw UDP → FFmpeg baseline | #118 |
| #10 | H.264 RTP/UDP | #121 |
| #12 | RTP packet validation | #130 |
| #14 | H.264 packetizer CTests | #147 |
| #13 | WFB-NG architecture docs | #143 |
| #23 | HEVC RTP/UDP and H.265 receiver | #169 |
| #24 | Deterministic RTP impairment harness | #172 |
| #26 | Web containment and HTTP parser regression | #176 |
| #27 | V4L2 lifecycle and pixel conversion | #178 |

Docs ledger PR #25 is merged. Main run #177 passed after PR #26. Main run #179 is in progress after PR #27; at this update x86_64 is running CTest and aarch64 is compiling.

### Lane status

- **CI/release:** x86_64/aarch64 workflow is on main. Nightly schedule is eligible; confirm first scheduled execution.
- **Transport:** H.264/H.265 RTP/UDP and short deterministic impairment tests are integrated. Issue #16 remains open for long soak, receiver recovery and RF qualification.
- **Camera:** single-planar V4L2 capture lifecycle and format conversion are integrated and synthetically tested. Issue #18 remains open for physical camera qualification, multi-planar capture and compressed H.264.
- **Security:** loopback containment and strict parser/method tests are integrated. Issue #19 remains Critical for auth/session, CSRF, TLS/reverse-proxy model and independent review. Do not expose the listener.
- **WFB-NG:** design doc integrated; no executable adapter or radio interoperability.
- **Hardware:** software FFmpeg encode is the only validated baseline; hardware encoder paths remain disabled.
- **Packaging:** continue issue #21; no release candidate until all Critical blockers close.

### Active issue queue

Issues #16–#21 are the remaining tracked engineering queue. New agents must read AGENT_COORDINATION.md, verify live PR/issue state and claim one independent task before editing. The old stacked PRs #2–#6, #8/#9/#11, #15 and #22 are closed as superseded; do not reopen or duplicate their changes.
