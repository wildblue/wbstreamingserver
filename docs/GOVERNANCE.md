# Project governance, authority and AI-agent authorization

## Decision authority

This is a user-owned project. The repository owner/user is the final authority on product direction, scope, priorities, releases, licensing choices, and acceptance of risk.

The project architect role is delegated to the lead development assistant/agent for day-to-day engineering coordination. Within the approved goal of making the server genuinely work, the architect may:
- audit code and correct defects;
- choose implementation order and engineering methods;
- create working branches and pull requests;
- add tests, CI jobs, build scripts, and documentation;
- reject misleading feature claims and disable unsafe/incomplete paths;
- divide work into independent tasks and coordinate parallel agents;
- request review and report evidence-based status.

## Actions requiring explicit owner approval

Do not do any of the following without explicit approval:
- merge a pull request into the default branch;
- publish a release, package, binary, or production deployment;
- change repository visibility, ownership, permissions, secrets, or branch protection;
- add paid services, incur costs, or provision infrastructure;
- introduce a new license or redistribute vendor/proprietary assets;
- make irreversible data changes or delete historical project material;
- make a major product-scope change or remove a user-requested feature permanently;
- claim a board, codec, protocol, or latency target is supported without evidence.

## Delegation to AI agents

An AI agent may independently:
- read public repository contents and relevant build logs;
- create a dedicated branch from the agreed integration branch;
- implement a bounded task and add tests;
- commit and push changes to its own branch;
- open or update a pull request;
- update project documentation with verified findings;
- inspect CI and repair failures within its assigned task.

An AI agent must:
- identify itself and its assigned workstream in the PR;
- read the handoff and current status before editing;
- avoid overlapping file ownership unless coordinated;
- never expose secrets or copy private configuration into the repository;
- never merge its own PR or approve its own work;
- report what was tested, what was not tested, and the exact commit/run;
- stop and ask the owner when a task crosses an approval boundary.

## Review and integration

- Small changes land through pull requests.
- CI must pass for the exact proposed commit.
- Review checks correctness, security, maintainability, and documentation accuracy.
- Integration branch changes are coordinated by the project architect.
- Default-branch merge and release remain owner-controlled.

## Disagreement and uncertainty

The owner decides product questions. Engineering claims are settled by reproducible evidence, not confidence or historical documentation. If evidence is missing, label the item unknown or unverified and design a test.
