# Parallel development workstreams

**Status date:** 2026-12-07  
**Integration branch:** `ci/bring-up-build` (temporary integration base while PR #1 is open)  
**Default branch:** `main`

## Operating principle

Keep independent engineering work moving in separate branches and pull requests. Integrate through one tested trunk; do not make unrelated workstreams depend on one another merely to share a branch. A workstream is active only when it has an owner, a concrete next change, an acceptance test, and a visible GitHub issue/PR or commit.

The assistant should report blockers and the next action without waiting for the project owner to discover stalled work. The owner retains final approval for merges and releases.

## Current reality: existing PRs are partly stacked

| PR | Work | Current base | Dependency / note |
|---|---|---|---|
| #1 | Reproducible x86_64 + ARM64 CI | `main` | Integration foundation |
| #2 | Actual server → UDP → receiver decode test | `ci/bring-up-build` | Stacked on #1 |
| #3 | V4L2 buffer lifecycle and capability checks | `feature/udp-e2e-validation` | Stacked on #2 |
| #4 | V4L2 format negotiation/conversion | `feature/v4l2-capture-hardening` | Stacked on #3 |
| #5 | Web management security containment/parser hardening | `feature/v4l2-capture-hardening` | Logically independent; inherited capture history must be isolated |
| #6 | WFB-NG architecture and acceptance gates | `feature/v4l2-capture-hardening` | Design work logically independent; inherited capture history must be isolated |

This structure preserves incremental review, but it couples unrelated work and makes the PR graph harder to land. Do not blindly retarget the existing PRs: their head branches contain inherited commits, so retargeting can unexpectedly include another workstream's changes. Consolidate the integration foundation first, then start fresh independent branches from the tested integration trunk.

The old encoder/WFB branch audit found stale or diverged work: `spike/encoder-contract` and `spike/wfbng-transport` had no unique commits relative to the integration branch; `fix/encoder-negotiated-dimensions` and `spike/wfbng-integration-design` were diverged and contained inherited integration changes. Recompare before reuse; do not assume branch names mean their work is current or independently mergeable.

## Workstream lanes

### Lane 0 — Integration, CI and release engineering
- Maintain the build matrix, dependency setup, cache, test artifacts and workflow summaries.
- x86_64 and aarch64 jobs run independently with `fail-fast: false`; both are allowed to finish.
- Acceptance: clean x86_64 + aarch64 build and test runs on the same candidate commit.
- **Latest:** [run #115](https://github.com/wildblue/wbstreamingserver/actions/runs/47906724972) passed on both architectures, including dependency installation, configure, compile, CLI smoke test and artifact upload.
- **Next:** add deterministic unit/integration tests and a synthetic-source → UDP receiver decode gate. Compile-only is not streaming proof.

### Lane 1 — Camera capture and pixel formats
- Continue V4L2 buffer lifecycle, capability negotiation and supported single-planar pixel-format conversion.
- Keep camera-independent pixel conversion fixtures in CI.
- Acceptance: CI tests plus a real V4L2 camera capture → encode → receiver decode test.
- **Next:** review PR #3/#4 as a dependent stack; add multi-planar support only with fixtures and an explicit acceptance contract. Physical camera validation remains an external hardware gate.

### Lane 2 — Transport and WFB-NG
- Keep the WFB-NG design/prototype isolated from camera and web work.
- First deliver a documented transport adapter boundary and a minimal interoperability proof against a real WFB-NG receiver/transmitter.
- Acceptance: interoperability with upstream WFB-NG tools and measured RF/packet-loss behaviour. Ordinary UDP must never be labelled WFB-NG.
- **Next:** isolate the WFB-NG design changes onto a clean branch from the integration base, then implement a minimal upstream interoperability spike. Review GPLv3-or-later distribution boundary before bundling or linking upstream components.

### Lane 3 — Hardware encoder backends and platform support
- Work backend-by-backend: FFmpeg software baseline, then Rockchip MPP, Allwinner MPP/V4L2 M2M as applicable, Raspberry Pi stack, and other board-specific paths only where SDK/kernel evidence exists.
- Keep each backend behind a common encoder interface; unsupported hardware must fall back explicitly to software.
- Acceptance: compile against the actual target SDK plus a device test proving encoded output can be decoded.
- **Next:** isolate and audit encoder-contract/negotiated-dimensions changes; select one backend with a real SDK/device validation route. Generic ARM64 CI is not board-specific proof.

### Lane 4 — Web management, configuration and security
- Keep management API work independent of camera capture.
- Finish strict HTTP parsing, endpoint method allowlists, authentication/session and CSRF design, and security tests before enabling non-loopback access.
- Keep current localhost-only containment.
- Acceptance: parser/security test suite, authentication tests and documented exposure model. No LAN exposure before gates pass.
- **Next:** isolate PR #5's actual web files onto a clean branch from the integration base, then add parser tests for malformed request lines/headers, invalid escapes/control bytes, framing conflicts, body limits, incomplete bodies, method restrictions and partial writes.

### Lane 5 — Release integration, packaging and documentation
- Maintain a release checklist, supported-device matrix, configuration migration notes, service installation, upgrade/rollback and operator documentation.
- Integrate only completed work with evidence from its lane.
- Acceptance: reproducible release artifacts, checksums, installation/upgrade tests and a complete list of known limitations.
- **Next:** maintain blocker register and produce a release gate matrix; do not call the project production-ready until transport, camera, security and target-board gates have evidence.

## Branch and pull-request rules

1. Until PR #1 is merged, use `ci/bring-up-build` as the temporary shared integration base for new independent work. After PR #1 lands, use `main`.
2. Create one branch per lane/task, e.g. `feature/transport-wfbng-interop`, `feature/encoder-rockchip-mpp`, `fix/web-http-auth`, `test/v4l2-camera-e2e`.
3. New independent PRs target the integration base directly, not another feature branch.
4. Only use stacked PRs when a real source/API dependency exists. State the dependency explicitly in the PR body.
5. Keep PRs small enough to review and test. Do not combine unrelated camera, transport, encoder and web changes.
6. Do not merge to `main` or publish releases without the owner's explicit approval.
7. Update `BUILD_STATUS.md`, `AGENT_HANDOFF.md` and `BLOCKING_ISSUES.md` after each meaningful completed development cycle.

## CI resource policy

- Every pull request targeting a development/integration branch triggers CI on open, synchronize and reopen.
- Direct pushes to `main` trigger CI. Direct pushes to development branches do **not**; create a draft PR at task start so each workstream commit is validated without duplicate push + PR matrix runs.
- x86_64 and aarch64 execute in parallel, with a maximum of two matrix jobs per workflow run.
- A new commit on the same PR may cancel its older in-progress run; unrelated PRs have separate concurrency groups.
- A nightly integration build is scheduled for 02:23 UTC. GitHub only executes scheduled workflows from the repository's default branch, so this heartbeat becomes active after this workflow is merged into `main`.
- If a workflow cannot be dispatched or a runner is unavailable, record that fact and the next available trigger path; never report an unstarted run as running.

## Progress reporting contract

For every active lane, report:
- latest branch/PR and commit;
- latest CI run and exact active/completed step;
- last verified acceptance criterion;
- next concrete engineering action;
- blocker, owner/action needed, and whether work can continue elsewhere.

A lane is not "active" merely because a branch exists. If it has no runnable next task, mark it blocked or queued and continue another lane. The project owner should only be interrupted for decisions, hardware access, credentials, or other actions that genuinely require them.


## Authoritative workstream state — 2026-12-07

The branch table above describes the older PR stack and is historical. The clean replacement workstreams below are now authoritative:

| PR | Lane | Head branch | Base | Latest evidence |
|---|---|---|---|---|
| #7 | End-to-end integration baseline | `test/udp-e2e-current` | `ci/bring-up-build` | [#47922329211](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211) — both architectures passed actual server → H.264 → raw UDP → FFmpeg decode. |
| #8 | Web management containment | `fix/web-security-current` | PR #7 head | [#47923072257](https://github.com/wildblue/wbstreamingserver/actions/runs/47923072257) — both architectures passed security CTest and raw UDP E2E. |
| #9 | Strict HTTP parser/method hardening | `fix/http-parser-hardening` | PR #8 head | [#47926020805](https://github.com/wildblue/wbstreamingserver/actions/runs/47926020805) — both architectures passed expanded negative tests and E2E. |
| #10 | RTP transport groundwork | `feature/rtp-udp-packetization` | PR #7 head | [#47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536) — both architectures decoded H.264 through RTP/UDP. |
| #11 | V4L2 capture and pixel formats | `feature/v4l2-camera-current` | PR #7 head | [#47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) — active at last check; verify before updating status. |

### How to integrate the clean work
- PR #7 is the common integration baseline. Do not merge it to `main` without owner approval.
- PR #8 and PR #10 are independent source workstreams. PR #9 correctly stacks on PR #8 because it extends the same HTTP implementation/tests.
- PR #11 is independent source work, but like PR #8 it modifies CMake and the build workflow. Reconcile the test target names and CTest commands when combining these branches; do not overwrite one workflow with another.
- PR #2 is superseded by PR #7; PR #3/#4 by the clean PR #11 port; PR #5 by PR #8/#9; PR #6 remains design-only. Keep old PRs as references until the clean replacements are reviewed; then close them with explicit supersession notes rather than merging their inherited stacks.
- PR #10 is RTP over UDP only. It is not WFB-NG. The external WFB-NG adapter, radio service orchestration, real wfb_tx/wfb_rx interoperability, RF testing and GPL distribution review remain future gates.

### Current next actions
1. Verify PR #11 run #47926281087 and review any pixel-converter test failures.
2. Add dedicated RTP packetizer unit tests; current end-to-end test proves receiver decode but not every FU-A boundary/sequence edge case.
3. Continue strict HTTP parser work in PR #9; preserve loopback-only management until auth/session/CSRF/TLS gates pass.
4. Begin hardware encoder lane only with an available SDK and a named physical target. Do not add a generic “ARM supported” claim.


### Latest lane update — 2026-12-07

- **Lane 1 / V4L2:** PR #11 run [#47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) passed on both architectures. Synthetic pixel conversion and the baseline UDP E2E test passed. Physical camera validation remains open.
- **Lane 2 / transport:** PR #10 passed RTP/UDP decode on both architectures in run #47925492536. PR #12 now adds independent packet validation; run #47927329967 was still active at last check.
- **Lane 4 / security:** PR #9's corrected expanded HTTP parser suite passed both architectures in run #47926020805. Authentication/TLS/CSRF remain critical.
- **Lane 0 / CI:** build, raw UDP decode, RTP decode and synthetic V4L2 conversion have green evidence on both architectures. The job summary's shell backtick formatting still needs cleanup in a later CI maintenance commit.


### Transport lane — packet-level validation complete
- PR #12 run [#47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770) passed on both architectures. The independent proxy validated RTP headers, sequence/SSRC/timestamps, marker bits and FU-A fragmentation while forwarding to FFmpeg.
- The earlier run #47927329967 failed because the proxy stopped too early; the corrected lifecycle is in the passing run.
- Next: dedicated Annex-B start-code and sequence-wrap tests, then a real wfb_tx/wfb_rx link. No WFB-NG support claim until that interoperability gate passes.
