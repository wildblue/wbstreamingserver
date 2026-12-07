# Parallel development workstreams

**Status date:** 2026-12-07  
**Integration branch:** `ci/bring-up-build` (temporary integration base while PR #1 is open)  
**Default branch:** `main`

## Operating principle

Keep independent engineering work moving in separate branches and pull requests. Integrate through one tested trunk; do not make unrelated workstreams depend on one another merely to share a branch. A workstream is active only when it has an owner, a concrete next change, an acceptance test, and a visible GitHub issue/PR or commit.

The assistant should report blockers and the next action without waiting for the project owner to discover stalled work. The owner retains final approval for merges and releases.

## Current reality: existing PRs are partly stacked

The current PR graph is not yet a clean parallel arrangement:

| PR | Work | Current base | Dependency / note |
|---|---|---|---|
| #1 | Reproducible x86_64 + ARM64 CI | `main` | Integration foundation |
| #2 | Actual server → UDP → receiver decode test | `ci/bring-up-build` | Stacked on #1 |
| #3 | V4L2 buffer lifecycle and capability checks | `feature/udp-e2e-validation` | Stacked on #2 |
| #4 | V4L2 format negotiation/conversion | `feature/v4l2-capture-hardening` | Stacked on #3 |
| #5 | Web management security containment/parser hardening | `feature/v4l2-capture-hardening` | Unnecessarily shares the capture base; source work is logically independent |
| #6 | WFB-NG architecture and acceptance gates | `feature/v4l2-capture-hardening` | Design work is logically independent, but PR is stacked |

This structure preserves incremental review, but it couples unrelated work and makes the PR graph harder to land. Do not blindly retarget the existing PRs: their head branches contain inherited commits, so retargeting can unexpectedly include another workstream's changes. First consolidate the integration foundation, then start fresh independent branches from the tested integration trunk.

A branch comparison against the current integration branch also found stale/diverged work: `spike/encoder-contract` and `spike/wfbng-transport` are behind with no unique commits; `fix/encoder-negotiated-dimensions` and `spike/wfbng-integration-design` are diverged and contain inherited integration changes. These are not clean parallel lanes yet. Before reusing them, isolate the actual feature commits or start clean branches from the integration base. Do not assume a branch name means its work is current or independently mergeable.

## Workstream lanes

### Lane 0 — Integration, CI and release engineering
- Maintain the build matrix, dependency setup, cache, test artifacts and workflow summaries.
- Keep x86_64 and aarch64 jobs independent with `fail-fast: false`; both are allowed to finish so one architecture's failure does not hide the other's result.
- Track dependency installation, configure, compile, unit tests, integration tests and artifact publication as separate stages.
- Acceptance: clean x86_64 + aarch64 build and test runs on the same candidate commit.
- Current immediate task: verify the increased APT installation budget. A fresh run is still required.

### Lane 1 — Camera capture and pixel formats
- Continue V4L2 buffer lifecycle, capability negotiation and supported single-planar pixel-format conversion.
- Keep camera-independent pixel conversion fixtures in CI.
- Add a hardware validation report for each real camera/kernel combination when hardware is available.
- Acceptance: CI tests plus a real V4L2 camera capture → encode → receiver decode test. Hosted synthetic input is not a substitute for camera validation.

### Lane 2 — Transport and WFB-NG
- Keep the WFB-NG design/prototype isolated from camera and web work.
- First deliver a documented transport adapter boundary and a minimal interoperability proof against a real WFB-NG receiver/transmitter.
- Then implement the adapter, configuration, packetization, telemetry and loss/recovery tests.
- Acceptance: interoperability with upstream WFB-NG tools and measured RF/packet-loss behaviour. Ordinary UDP must never be labelled WFB-NG.

### Lane 3 — Hardware encoder backends and platform support
- Work backend-by-backend: FFmpeg software baseline, then Rockchip MPP, Allwinner MPP/V4L2 M2M as applicable, Raspberry Pi stack, and other board-specific paths only where SDK/kernel evidence exists.
- Keep each backend behind a common encoder interface; unsupported hardware must fall back explicitly to software.
- Acceptance: compile against the actual target SDK plus a device test proving encoded output can be decoded. Generic ARM64 CI does not prove a specific board's hardware acceleration.

### Lane 4 — Web management, configuration and security
- Keep management API work independent of camera capture.
- Finish strict HTTP parsing, endpoint method allowlists, authentication/session and CSRF design, and security tests before enabling non-loopback access.
- Keep the current localhost-only containment.
- Acceptance: parser/security test suite, authentication tests and a documented exposure model. No LAN exposure before the gates pass.

### Lane 5 — Release integration, packaging and documentation
- Maintain a release checklist, supported-device matrix, configuration migration notes, service installation, upgrade/rollback and operator documentation.
- Integrate only completed work with evidence from its lane.
- Acceptance: reproducible release artifacts, checksums, installation/upgrade tests and a complete list of known limitations.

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
- Direct pushes to `main` trigger CI. Development work must open a draft PR at task start; this avoids duplicate push + PR matrix runs for the same commit while still validating every workstream commit.
- x86_64 and aarch64 execute in parallel, with a maximum of two matrix jobs per workflow run.
- A new commit on the same PR may cancel its older in-progress run; unrelated PRs have separate concurrency groups.
- A nightly integration build is scheduled for 02:23 UTC. GitHub only executes scheduled workflows from the repository's default branch, so this heartbeat becomes active after this workflow is merged into `main`.
- Do not run idle workers continuously. Event-driven checks plus one nightly integration heartbeat use compute when it produces useful evidence rather than burning minutes between changes.
- If a workflow cannot be dispatched or a runner is unavailable, record that fact and the next available trigger path; never report an unstarted run as running.

## Progress reporting contract

For every active lane, report:
- latest branch/PR and commit;
- latest CI run and exact active/completed step;
- last verified acceptance criterion;
- next concrete engineering action;
- blocker, owner/action needed, and whether work can continue elsewhere.

A lane is not "active" merely because a branch exists. If it has no runnable next task, mark it blocked or queued and continue another lane. The project owner should only be interrupted for decisions, hardware access, credentials, or other actions that genuinely require them.

## Current immediate queue

1. **CI lane:** get a fresh x86_64 + aarch64 run after the dependency-timeout correction and fix any actual failures.
2. **Capture lane:** finish PR #3/#4 review and preserve the camera-hardware validation gap.
3. **Transport lane:** turn PR #6's design into an isolated interoperability implementation plan and prototype.
4. **Encoder lane:** audit the existing encoder-contract and negotiated-dimensions branches; select the first backend that has an available SDK/target test path.
5. **Security lane:** keep localhost-only and close the HTTP parser/authentication test gaps.
6. **Release lane:** maintain one honest release gate list; do not call the project production-ready until transport, camera, security and target-board gates have evidence.
