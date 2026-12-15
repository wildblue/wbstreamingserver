# Contribution workflow

**Authority:** Follow [GOVERNANCE.md](GOVERNANCE.md) for current permissions, autonomous issue resolution, merge gates and approval boundaries.

## Design baseline

Apply [object-oriented design principles](DESIGN_PRINCIPLES.md): explicit responsibilities, composition, narrow interfaces, dependency inversion, adapters around external systems, explicit ownership/lifecycle and deterministic test substitutes. Avoid speculative frameworks and shared mutable state.

## Branch naming

Use focused branches:
- `feature/<short-name>` — feature implementation
- `fix/<short-name>` — defect correction
- `test/<short-name>` — tests and test infrastructure
- `docs/<short-name>` — documentation
- `spike/<short-name>` — time-boxed research/prototype

Branch from the latest agreed integration branch. Do not use the default branch as a scratchpad.

## Parallel development

Use [independent feature work packages](FEATURE_WORK_PACKAGES.md) and its [template](FEATURE_WORK_PACKAGE_TEMPLATE.md).

Before starting:
1. Define one observable outcome and acceptance criteria.
2. Name the components, files and interfaces owned by the task.
3. Check live issues, labels, open PRs, branch heads and exact-head CI.
4. Check for overlapping file/interface ownership and real dependencies.
5. Claim the task and create a dedicated branch/draft PR.
6. Freeze shared contracts before parallel consumer implementation.

A running test does not block unrelated work. Continue independent implementation, contract tests, review, documentation or research while CI runs. Keep the affected task in “validation pending” until its own exact-head checks pass.

## Pull request checklist

- [ ] Problem and intended behavior described.
- [ ] Component responsibilities and interface contract are clear.
- [ ] Ownership, lifetime, threading, errors and shutdown are explicit.
- [ ] Acceptance criteria and regression tests included.
- [ ] No planned feature described as complete.
- [ ] Build/test evidence linked to exact head SHA.
- [ ] Hardware-specific claims backed by named-device testing.
- [ ] Configuration changes documented with defaults and migration notes.
- [ ] No secrets, credentials or unlicensed binary assets added.
- [ ] Known limitations and follow-up work recorded.

## Test expectations

Prefer tests that fail before the fix and pass after it. Use unit tests for local policies, contract tests for interface behavior, component tests for collaborator interactions and integration tests for end-to-end paths. A fake backend proves orchestration only. A smoke test must be named as such. A compile is not a runtime test. A synthetic source test is not a physical-camera test. Generic ARM64 CI is not board qualification.

## Commit style

Use concise conventional prefixes, e.g. `fix: prevent capture pipeline deadlock`, `test: verify bounded recorder backpressure`, `docs: define independent feature work packages`.
