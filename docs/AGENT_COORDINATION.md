# Multi-agent coordination protocol

**Status:** Active working agreement  
**Last verified against GitHub:** 2026-12-08  
**Canonical task queue:** GitHub Issues  
**Implementation record:** Pull requests and GitHub Actions  
**Architecture record:** Discussions (with durable decisions copied into repository docs)

## Purpose

Allow multiple independent AI/developer sessions to make useful progress without duplicating work, conflicting over branches, losing decisions, or requiring the owner to assign every next step manually.

This protocol is designed for asynchronous agents. It does not assume agents share memory or can see another agent's private chat.

## Sources of truth

| Concern | Source of truth |
|---|---|
| Available work, priority, dependencies, owner/claim, blocked status | GitHub Issues |
| Active implementation and review state | Pull Requests |
| Exact build/test evidence | GitHub Actions run for the exact commit |
| Current architecture and durable decisions | `docs/ARCHITECTURE.md`, `docs/GOVERNANCE.md`, accepted ADRs |
| Current blockers and release risks | `docs/BLOCKING_ISSUES.md` |
| Session startup and handoff | `docs/AGENT_HANDOFF.md` |
| Workstream map and branch graph | `docs/PARALLEL_WORKSTREAMS.md` |
| Agent operating protocol | This file |
| Exploratory questions and proposals | GitHub Discussions |
| Human-friendly wiki pages | GitHub Wiki, mirrored from canonical docs where appropriate |

Repository files and linked GitHub records outrank chat summaries. A new agent must verify live GitHub state before making changes.

## Task lifecycle

Use these states in issue comments and labels where available:

1. **Ready** — acceptance criteria are clear, dependencies are satisfied, and no active agent has claimed it.
2. **Claimed** — agent posts a claim comment containing agent/session identifier, intended branch, scope, and timestamp.
3. **In progress** — dedicated branch and draft PR exist; PR links back to the issue.
4. **Blocked** — agent documents the exact blocking condition, evidence, attempted workaround, and what would unblock it. The agent should then pick another independent Ready task.
5. **Review** — implementation and tests are complete; PR is ready for independent review.
6. **Done** — acceptance criteria are met, exact-commit CI is green, docs/blockers are updated, and the PR is merged under the owner's approval policy.
7. **Architecture needed** — no Ready task remains, or current tasks expose an unresolved cross-lane design decision. Agent writes a concise proposal in Discussions and records accepted decisions in the repo.

Do not claim a task merely by starting to read it. Claim before modifying files. If work is abandoned or a session ends, post a handoff comment and release the claim so another agent can continue.

## Agent startup checklist

Every new session must:

1. Read `docs/INDEX.md`, `AGENT_HANDOFF.md`, `BUILD_STATUS.md`, `BLOCKING_ISSUES.md`, `PARALLEL_WORKSTREAMS.md`, `GOVERNANCE.md`, and this protocol.
2. Query GitHub for the current default branch, open issues, open PRs, branch heads/bases, and the latest Actions runs.
3. Inspect the exact head commit and base commit of the candidate PR/task.
4. Inspect the latest run's job and step states. Never infer failure while a step is still running.
5. Check whether another agent already claimed the issue or is working on overlapping files/interfaces.
6. Select the highest-priority unblocked task that is independent of active work.
7. If all tasks are claimed or blocked, do architecture/review work: inspect blockers, branch dependencies, test gaps, and propose the next task rather than duplicating active work.

A prior handoff is a map, not authority. Live GitHub state is authoritative.

## Claim comment template

```text
CLAIM: <agent/session identifier>
Issue: #<number>
Branch: <agent/type-short-task>
Scope: <files/interfaces and boundaries>
Acceptance: <tests/evidence expected>
Dependencies: <issues/PRs or none>
Started: <UTC timestamp>
```

## Handoff comment template

```text
HANDOFF: <agent/session identifier>
Status: <ready / blocked / review>
Branch and head SHA: <branch> / <sha>
PR: #<number or none>
Completed: <specific changes>
Validation: <run URL, commit SHA, job/step result>
Remaining: <exact next steps>
Blockers: <issue link and evidence, or none>
Safe next action: <one concrete action>
```

## Parallelism and conflict avoidance

- One task, one owner/agent, one dedicated branch, one draft PR.
- Prefer independent PRs targeting the integration base. Stack only for real API/source/test dependencies.
- Do not retarget stacked PRs without comparing commit ancestry and diff first.
- Agents must not edit the same file/interface concurrently unless they explicitly coordinate.
- Keep CI matrix capacity in mind. Avoid pushing repeated commits just to observe progress.
- Documentation-only work should not trigger expensive build matrices when workflow path filters allow it.
- An agent may review another PR without claiming its implementation task.
- Never merge, publish a release, change default branch, or make owner-only decisions without explicit owner approval.

## Issue queue policy

- Every task must state goal, dependencies, acceptance criteria, test expectations, risk, and agent protocol.
- Use existing GitHub labels conservatively: `enhancement`, `bug`, `documentation`, `question`, `help wanted`.
- Prefix titles with a lane, e.g. `[Transport]`, `[Camera]`, `[Security]`, `[Platform]`, `[Release]`.
- Link implementation PRs to issues using GitHub closing keywords only when merge should close the issue.
- Do not create duplicate issues for work already represented by an open PR.
- When a task completes, the agent should check the queue and claim the next Ready task in the same session if possible.
- When no task is Ready, create a well-scoped issue from the most important blocker/test gap or initiate an architecture review.

## Discussions and Wiki

Use Discussions for proposals, alternatives, design questions, and cross-lane coordination. Start architecture proposals with: context, constraints, options, trade-offs, recommendation, migration/compatibility impact, test plan, and unresolved questions. Accepted decisions must be copied into version-controlled architecture/decision documentation so they survive if Discussions are reorganized.

Use the Wiki for quick-start and human-facing navigation, but keep technical truth in version-controlled `docs/`. Wiki pages should link back to canonical docs and must not become a conflicting second source of truth.

## CI evidence standard

A green badge alone is insufficient. Record:
- exact commit SHA and branch/PR;
- workflow run URL and conclusion;
- architecture/job names;
- completed test steps and results;
- skipped, pending, cancelled or failed steps;
- artifact links/retention where relevant.

If a run is in progress, state the active step. If a run is cancelled, do not report it as failed or passed. A newer commit invalidates older CI as evidence for the new head.

## Current seeded queue (verified 2026-12-08)

- #16 RTP loss, reordering and long-run robustness tests.
- #17 Upstream WFB-NG interoperability and integration boundary.
- #18 Physical V4L2 camera qualification.
- #19 Management API authentication, CSRF and deployment threat model.
- #20 Hardware encoder backend contract and one target-board qualification.
- #21 Reproducible packaging, upgrade and rollback path.

Existing open PRs #1–#15 remain the implementation queue and must be considered before claiming a related issue. In particular, PR #15 is currently the HEVC RTP packetization implementation and its latest CI run must be checked before further HEVC changes.

## Capability limitations

GitHub Issues and repository files are available to connected agents through the current GitHub integration. Wiki and Discussions are enabled in repository settings, but not every agent integration exposes write operations for those surfaces. If an agent cannot create a Discussion or Wiki page, it must not pretend it did: record the proposal in a repository document or issue and clearly note the limitation for a human/agent with UI access.

## Owner authority

The repository owner retains approval over merges to the default branch, releases, licensing choices, public support claims, security exposure changes, and material architecture decisions. Agents can investigate, implement, test, document and recommend autonomously within those boundaries.


## Additional parallel AI work packages — 2026-12-08

The low-light enhancement initiative is tracked in [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29). It is split so separate agents can work without editing the same interfaces:

- **Integration/architecture owner — #29:** frame-pipeline contract, raw/enhanced recording semantics, optional backend interface and A733 runtime qualification plan.
- **Independent model research owner — #30:** compare low-light models and licences, datasets, benchmark protocol and a CPU reference recommendation. This lane must not edit capture/encoder interfaces or vendor NPU code.

A second agent should claim #30 using the normal claim protocol and open its own branch/PR. The current ChatGPT GitHub connection does not expose a command to spawn a separate ChatGPT/Copilot coding-agent instance, so creating the issue makes the task ready for another agent but does not itself launch one. Do not claim that a second agent is running until a real assignee/session has claimed it.

The release/package implementation is separately tracked by draft [PR #31](https://github.com/wildblue/wbstreamingserver/pull/31) and does not share source-file ownership with the AI model research lane.
