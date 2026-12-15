# Contribution workflow

**Authority:** Follow [GOVERNANCE.md](GOVERNANCE.md) for current agent permissions, autonomous issue resolution, merge gates, and actions that still require owner approval. The owner has delegated autonomous resolution of existing issues except those labeled `uncertain`, and qualified PRs may be merged after exact-head CI and review. Do not follow older approval-only merge rules elsewhere in historical docs.

## Branch naming

Use focused branches:
- feature/<short-name> — feature implementation
- fix/<short-name> — defect correction
- test/<short-name> — tests and test infrastructure
- docs/<short-name> — documentation
- spike/<short-name> — time-boxed research/prototype

Branch from the latest agreed integration branch. Do not use the default branch as a scratchpad.

## Parallel development

Before starting:
1. Name the task and acceptance test.
2. List files and interfaces to be changed.
3. Check for active branches touching those files.
4. Agree ownership or split the work at an interface boundary.
5. Keep research/prototype branches isolated until their design is accepted.

Avoid concurrent commits to the same branch. Push independent branches so CI runs independently. Use pull requests to integrate.

## Pull request checklist

- [ ] Problem and intended behavior described.
- [ ] Acceptance criteria and tests included.
- [ ] No planned feature described as complete.
- [ ] Build/test evidence linked to exact commit.
- [ ] Hardware-specific claims backed by target-board testing.
- [ ] Configuration changes documented with defaults and migration notes.
- [ ] No secrets, credentials, or unlicensed binary assets added.
- [ ] Known limitations and follow-up work recorded.

## Test expectations

Prefer tests that fail before the fix and pass after it. A smoke test must be named as a smoke test. A compile is not a runtime test. A synthetic source test is not a physical-camera test. A generic ARM64 runner is not a board compatibility test.

## Commit style

Use concise conventional prefixes, e.g. fix: prevent capture pipeline deadlock, test: decode loopback UDP stream, docs: distinguish verified and planned features.
