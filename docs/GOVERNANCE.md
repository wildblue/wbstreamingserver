# Project governance, authority and AI-agent authorization

**Last updated:** 2026-12-15  
**Applies to:** this repository, its GitHub Issues/Projects, pull requests, and workflows acting on its behalf.

## Owner authority

This is a user-owned project. The repository owner remains the final authority on product direction, scope, priorities, releases, licensing choices, and acceptance of risk. The owner has explicitly expanded the operational authority of AI agents working in this repository as described below. These permissions supersede older, more restrictive agent-operation rules in this repository's handoff, contribution notes, issue templates, and historical records.

## Explicitly delegated capabilities

The owner has enabled and authorized the following capabilities:

1. **Repository write access from GitHub Actions workflows.** Agents may use supported workflow permissions to commit or update task-related repository content and artifacts, subject to normal branch protection, review, and workflow policy.
2. **Cross-repository workflow dispatch.** Agents may start relevant workflows in the owner's other repositories when that is a necessary part of a task for this project. This is permission to execute a relevant workflow, not blanket permission to modify unrelated repositories or their data.
3. **Autonomous issue resolution.** Agents may triage, investigate, implement, test, document, and resolve existing issues in this repository without asking for separate approval for each issue, except for issues marked with the `uncertain` label (case-insensitive).
4. **Pull-request integration.** Agents may create, update, review, and merge their own qualified pull requests when the acceptance criteria and merge gates below are met. The previous blanket prohibition on an agent merging its own PR no longer applies here. A green check alone is not sufficient: the exact head must be reviewed, tests and artifacts inspected, and the change must be mergeable and within delegated scope.
5. **GitHub Discussions.** Discussions are enabled for project proposals, design alternatives, questions, and cross-workstream coordination. Accepted decisions must be copied into version-controlled documentation. Use the connected Discussions interface when available; if the current tool integration cannot write Discussions, record the proposal in an issue or repository document and state that limitation honestly.\n6. **Parallel task execution.** Agents may split work into independent branches and PRs, and use the enabled workflow capabilities to keep independent tasks progressing without waiting unnecessarily for unrelated work.

## Special handling for issues marked `uncertain`

An issue carrying the `uncertain` label is the explicit exception to autonomous issue resolution.

- Do not automatically implement a resolution, close the issue, or remove the label.
- Research and prepare evidence, options, risks, and a proposed acceptance test if useful.
- Leave the decision with the owner and request clarification only when it is genuinely needed.
- The exception applies to the issue's unresolved scope; it does not prevent unrelated work elsewhere in the repository.

Issues without this label are within the owner's standing delegation for autonomous resolution, subject to the safety and approval boundaries in this document.

## Autonomous issue-to-merge workflow

For non-`uncertain` issues, an agent is expected to carry the work through rather than stop after proposing a plan:

1. Read the issue, linked discussions, current code, relevant docs, and current CI evidence.
2. Check for duplicate issues, existing branches/PRs, dependencies, and conflicting work.
3. Define observable acceptance criteria and choose the smallest independent implementation.
4. Create a dedicated branch; add regression tests and update relevant docs.
5. Run local checks where available and open/update a PR with issue linkage and exact validation scope.
6. Inspect the exact-head CI run, every relevant job/step, test output and artifacts; repair failures on the same workstream.
7. Review the diff for correctness, security, licensing, compatibility, maintainability, and unintended scope.
8. Merge only when the exact proposed head is green, reviewed, mergeable, and within delegated authority.
9. Verify the resulting default-branch commit and post-merge CI. Update the issue with evidence and close it only when its acceptance criteria are met.
10. Update the handoff/status documentation when the result materially changes the project state.

If a task is blocked by missing hardware, unavailable credentials, external legal permission, an ambiguous product decision, or an unsafe/unreversible action, document the blocker rather than manufacture evidence or silently change scope.

## Workflow and cross-repository execution safeguards

- Use workflow write permissions only for project-related branches, PRs, documentation, tests, and artifacts.
- Dispatch another repository's workflow only when its purpose and inputs are understood and directly support this project's task.
- Inspect workflow definitions and inputs before dispatch. Do not pass secrets or personal data into logs, artifacts, PRs, or issue comments.
- Never assume that enabling workflow write permission makes every workflow safe or that every external repository is in scope.
- Do not disable branch protections, bypass required checks, or weaken security controls to make a task pass.
- Report the workflow repository, run URL, commit/ref, conclusion, and relevant artifact evidence.

## Actions that still require explicit owner approval

The expanded agent permissions do **not** constitute blanket authorization for:
- publishing a GitHub Release, creating a release tag, or distributing packages/binaries publicly;
- production deployment or operating physical infrastructure;
- changing repository visibility, ownership, collaborator permissions, branch protection, secrets, or security settings;
- incurring paid-service costs or provisioning infrastructure;
- introducing a new license or redistributing proprietary/vendor assets without clear rights;
- irreversible deletion or destructive changes to historical project material or user data;
- major product-scope changes or permanently removing a user-requested feature.

The owner may explicitly authorize any of these separately. Until then, keep releases unpublished and do not create release tags.

## Quality and evidence gates

- A feature is not working merely because a class, API, UI control, config key, workflow, or placeholder exists.
- Tests must fail when expected behavior is absent; do not fake success or weaken assertions to obtain green CI.
- A green run for an earlier commit does not validate a later commit. Always validate the exact PR head.
- Inspect all relevant jobs and steps; do not infer a failure while a job is still running.
- Hardware, RF/WFB-NG, latency, distro, security, model, and production-readiness claims require evidence at the corresponding level.
- Record exact commit SHAs, run URLs, architectures, test scope, artifacts, and remaining limitations.
- Keep secrets out of source, logs, documentation, issue comments, and artifacts.
- Preserve modular boundaries, stable interfaces, bounded queues, and isolation of the live video path from slow storage or expensive processing.

## Disagreement and uncertainty

The owner decides product questions and risk acceptance. Engineering claims are settled by reproducible evidence, not confidence or historical documentation. If evidence is missing, label the item unknown or unverified and design a test. For an issue marked `uncertain`, ask the owner before resolving its substantive question.
