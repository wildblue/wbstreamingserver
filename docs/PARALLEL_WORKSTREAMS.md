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
