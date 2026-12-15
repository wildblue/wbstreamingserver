# Independent feature work packages

## Purpose

Deliver multiple features concurrently without making unrelated work wait for a build or test run. A test run is evidence for the exact commit it tests; it is not a global lock on engineering progress.

## Work package definition

Every substantial task starts with a short contract:

| Field | Required content |
|---|---|
| Goal | One observable behavior or engineering outcome |
| Owner | One agent/session responsible for this package |
| Branch / PR | Dedicated branch and PR; draft PR early |
| Scope | Files, components and interfaces this task owns |
| Exclusions | Files/interfaces it must not change |
| Contract | Inputs, outputs, ownership, errors, lifecycle and compatibility |
| Dependencies | Explicit prerequisites, or “none” |
| Acceptance | Deterministic tests and any hardware evidence required |
| Integration | Base branch and expected integration point |
| Status | Ready, claimed, implementing, validation-pending, blocked, review, done |

Use `docs/FEATURE_WORK_PACKAGE_TEMPLATE.md` for new tasks.

## Parallel execution rules

1. **Split by responsibility, not by arbitrary file count.** Each package owns a cohesive behavior and its tests.
2. **Freeze shared contracts first.** If two packages need the same interface, one contract task owns it. Consumers can proceed against a reviewed header/specification and test double.
3. **One owner per shared interface.** Never have concurrent branches independently redesign the same public header, frame type, queue policy or lifecycle.
4. **Separate files and seams.** Prefer independent branches targeting `main`. Stack branches only when there is a genuine code dependency.
5. **Use contract tests and fakes.** Downstream implementation and tests can progress while a real backend or another feature is still being built.
6. **Keep CI asynchronous.** Once a branch has a meaningful checkpoint, push/open its PR and let CI run. Continue coding, reviewing, writing tests or researching in other non-overlapping work packages.
7. **Do not wait to start unrelated work.** A red or running test blocks only the affected change or dependency, not independent work.
8. **Do not call a task done prematurely.** Code may be “implementation complete / validation pending”; it becomes done only after its own acceptance and exact-head CI pass.
9. **Integrate in small increments.** Rebase/merge current main only after checking branch ancestry and conflicts. Run integration tests after interface or dependency changes.
10. **Record evidence.** Every status update names branch, PR, head SHA, test scope, run URL/conclusion and remaining limitations.

## Validation states

- **Implementation complete:** code and local checks are ready; CI may still be running.
- **Validation pending:** exact-head workflow is running or hardware evidence is outstanding.
- **Validation failed:** record the failing job/step and repair that package; do not mark unrelated packages blocked.
- **Accepted:** acceptance criteria and exact-head checks pass.
- **Integrated:** accepted change is merged and post-merge state is verified.

A green result for an older SHA does not validate a newer commit. A successful compile is not a runtime test. Hosted ARM CI is not board qualification.

## Integration cadence

- Keep independent PRs small and reviewable.
- Prefer frequent merges of fully accepted, non-conflicting packages over one large integration branch.
- If a package depends on another PR, document the dependency and use a stacked branch only when the source/API truly requires it.
- After a shared interface changes, notify dependent packages and rerun their contract tests.
- Never bypass required checks to preserve parallel throughput.

## wbStreamingServer lanes

The live issue queue and PRs remain authoritative. Current areas naturally split into:
- stereo timing and frame pairing;
- recording sinks, storage fault handling and lifecycle;
- low-light model research and optional processing backend;
- transport robustness and upstream WFB-NG interoperability;
- camera capture and named-device qualification;
- hardware encoder adapters and platform qualification;
- management API security;
- packaging, upgrade/rollback and operator documentation;
- CI, integration and test infrastructure.

Do not infer that every lane is currently ready. Check active PRs, issue claims, labels (especially `uncertain`), shared-file ownership and exact dependencies before starting.

## Stop-and-split signals

Split a task or define a contract subtask when:
- one PR spans unrelated subsystems;
- multiple branches need to modify the same interface;
- tests require unavailable hardware but the software contract can be tested independently;
- a slow integration test is the only way to verify a local policy;
- one feature's optional failure can stall capture or encoding;
- a task cannot state an observable acceptance criterion.

## Completion report

Report the behavior implemented, contract changed, branch/PR/head SHA, exact tests and results, hardware limits, merged commit and next independent task. Avoid vague “feature complete” claims.


## Stereo capture integration work package

The coordinator core is delivered separately from live capture integration. The integration branch is stacked on the coordinator PR and owns the `VideoCapture` adapter, opt-in `DualCameraManager` wiring and configuration keys. Its compatibility contract is strict: pairing stays disabled by default; enabling it requires `stereo.enable=true` and an explicit `stereo.max_pair_skew_us`; queue capacity and consumer wait timeout remain independent; missing/incomparable pairs time out as no frame and never fall back to sequential capture. Sample-image fallback is not accepted as a live non-blocking source. The legacy sequential path and its existing synchronization worker remain selected when pairing is disabled. Hosted CI validates software behavior only; physical camera timestamp provenance and skew require a separate named-hardware qualification record.


The integration also owns a separate `StereoCaptureWaiter` policy component: it bounds the caller's wait independently of timestamp skew and checks a cooperative stop token between polls. This component is tested with delayed fake sources, timeout and stop cancellation. The manager sets cancellation before stopping or destroying the coordinator/source graph; it does not delegate device ownership or thread scheduling to the waiter.
