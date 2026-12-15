# Multi-agent coordination protocol

> **Current delegation notice (2026-12-15):** The owner has enabled task-related GitHub Actions write access, relevant workflow dispatch from the owner's other repositories, and autonomous resolution of existing issues except those labeled `uncertain`. Qualified PRs may be merged by the implementing agent after exact-head CI and review gates pass. Older approval-only wording in this protocol is superseded by [GOVERNANCE.md](GOVERNANCE.md). Do not automatically resolve, close, or relabel an issue carrying the `uncertain` label. Releases/tags, production deployment, permission/security changes, paid services, licensing decisions, and destructive actions still need separate approval.


**Status:** Active working agreement  
**Last protocol review:** 2026-12-15  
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
| Session startup and handoff | `.memory/README.md`, `.memory/CURRENT_STATE.md`, `.memory/SESSION_HANDOFF.md`, and `docs/AGENT_HANDOFF.md` |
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
6. **Done** — acceptance criteria are met, exact-commit CI is green, docs/blockers are updated, and the PR is merged under the current [governance and quality gates](GOVERNANCE.md).
7. **Architecture needed** — no Ready task remains, or current tasks expose an unresolved cross-lane design decision. Agent writes a concise proposal in Discussions and records accepted decisions in the repo.

Do not claim a task merely by starting to read it. Claim before modifying files. If work is abandoned or a session ends, post a handoff comment and release the claim so another agent can continue.

## Agent startup checklist

Every new session must:

1. Read `.memory/README.md`, `.memory/CURRENT_STATE.md`, `.memory/SESSION_HANDOFF.md`, and relevant knowledge/decision files; then read `docs/INDEX.md`, `AGENT_HANDOFF.md`, `BUILD_STATUS.md`, `BLOCKING_ISSUES.md`, `PARALLEL_WORKSTREAMS.md`, `GOVERNANCE.md`, and this protocol.
2. Query GitHub for the current default branch, open issues, open PRs, branch heads/bases, and the latest Actions runs.
3. Inspect the exact head commit and base commit of the candidate PR/task.
4. Inspect the latest run's job and step states. Never infer failure while a step is still running.
5. Check whether another agent already claimed the issue or is working on overlapping files/interfaces.
6. Select the highest-priority unblocked task that is independent of active work.
7. If all tasks are claimed or blocked, do architecture/review work: inspect blockers, branch dependencies, test gaps, and propose the next task rather than duplicating active work.

A prior handoff is a map, not authority. Live GitHub state is authoritative. The `.memory/` directory preserves engineering knowledge across sessions; reconcile it with live GitHub on every startup and update it after material discoveries, decisions, PR/CI milestones and handoffs.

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
- Merge qualified PRs autonomously when the exact head is green, reviewed, mergeable, and within delegated scope. Do not bypass required checks.
- Do not publish a release or create a release tag without separate explicit owner approval.

## Issue queue policy

- Existing issues may be autonomously investigated, implemented, tested, and closed when their acceptance criteria are met, except issues labeled `uncertain`. For those, prepare evidence and leave the decision with the owner.

- Every task must state goal, dependencies, acceptance criteria, test expectations, risk, and agent protocol.
- Use existing GitHub labels conservatively: `enhancement`, `bug`, `documentation`, `question`, `help wanted`.
- Prefix titles with a lane, e.g. `[Transport]`, `[Camera]`, `[Security]`, `[Platform]`, `[Release]`.
- Link implementation PRs to issues using GitHub closing keywords only when merge should close the issue.
- Do not create duplicate issues for work already represented by an open PR.
- When a task completes, the agent should check the queue and claim the next Ready task in the same session if possible.
- When no task is Ready, create a well-scoped issue from the most important blocker/test gap or initiate an architecture review.

## Discussions and Wiki

Use Discussions for proposals, alternatives, design questions, and cross-lane coordination. For active task progress, prefer one task discussion as a live ticker with a claim, timestamped milestone/subtask updates, blockers, and a final evidence-backed completion/handoff note. A new task claim does not silently complete the previous task. If the connected agent cannot post Discussions, use linked issue comments as a durable ticker and state the limitation honestly. Start architecture proposals with: context, constraints, options, trade-offs, recommendation, migration/compatibility impact, test plan, and unresolved questions. Accepted decisions must be copied into version-controlled architecture/decision documentation so they survive if Discussions are reorganized.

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

## Historical seeded queue snapshot (2026-12-08)

The issue numbers and PR references below are a historical queue snapshot, not a current work list. Refresh live Issues and PRs before claiming work.

- #16 RTP loss, reordering and long-run robustness tests.
- #17 Upstream WFB-NG interoperability and integration boundary.
- #18 Physical V4L2 camera qualification.
- #19 Management API authentication, CSRF and deployment threat model.
- #20 Hardware encoder backend contract and one target-board qualification.
- #21 Reproducible packaging, upgrade and rollback path.

The old PR #1–#15 topology below is historical and must not be used to infer current branch bases or open work. Query GitHub for live state.

## Capability limitations

GitHub Issues and repository files are available to connected agents through the current GitHub integration. Wiki and Discussions are enabled in repository settings, but not every agent integration exposes write operations for those surfaces. If an agent cannot create a Discussion or Wiki page, it must not pretend it did: record the proposal in a repository document or issue and clearly note the limitation for a human/agent with UI access.

## Owner authority

The repository owner retains final authority over product direction, releases, licensing choices, public support claims, security exposure changes, material architecture decisions, and risk acceptance. The owner has delegated autonomous issue-to-merge execution for non-`uncertain` issues. See [GOVERNANCE.md](GOVERNANCE.md) for the full approval boundaries.


## Additional parallel AI work packages — 2026-12-08

The low-light enhancement initiative is tracked in [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29). It is split so separate agents can work without editing the same interfaces:

- **Integration/architecture owner — #29:** frame-pipeline contract, raw/enhanced recording semantics, optional backend interface and A733 runtime qualification plan.
- **Independent model research owner — #30:** compare low-light models and licences, datasets, benchmark protocol and a CPU reference recommendation. This lane must not edit capture/encoder interfaces or vendor NPU code.

A second agent should claim #30 using the normal claim protocol and open its own branch/PR. The current ChatGPT GitHub connection does not expose a command to spawn a separate ChatGPT/Copilot coding-agent instance, so creating the issue makes the task ready for another agent but does not itself launch one. Do not claim that a second agent is running until a real assignee/session has claimed it.

The release/package implementation is separately tracked by draft [PR #31](https://github.com/wildblue/wbstreamingserver/pull/31) and does not share source-file ownership with the AI model research lane.
