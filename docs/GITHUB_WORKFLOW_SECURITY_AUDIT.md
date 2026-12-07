# GitHub Actions workflow security audit

**Review date:** 2026-12-07  
**Workflow:** `.github/workflows/build.yml`  
**Reviewed branch:** `fix/http-parser-hardening`  
**Status:** Baseline reviewed; hardening recommendations remain open.

## Scope and current controls

The workflow was reviewed for token permissions, untrusted input handling, concurrency, dependency installation, third-party actions, artifacts, and execution triggers.

| Area | Current evidence | Assessment |
|---|---|---|
| Token permissions | Workflow declares `permissions: contents: read`. | Good least-privilege baseline for build/test jobs. |
| Pull request execution | PR events target main and development branch patterns. | Appropriate for validation; no write permission is granted. |
| Shell injection | Shell commands use fixed strings and GitHub-provided runner paths; no PR title/body/ref is interpolated into shell commands. | No obvious expression-to-shell injection found in this workflow. |
| Third-party actions | `actions/checkout@v4`, `actions/cache@v4`, `actions/upload-artifact@v4`. | Major-version tags are mutable; pin full verified commit SHAs. |
| Build dependencies | APT package names are installed from the runner's configured Ubuntu repositories. | Package versions are not locked; builds may change as repositories evolve. |
| Concurrency | Per-workflow/per-ref group; cancellation enabled. | Avoids wasting resources on superseded commits; unrelated PRs remain independent. |
| Runner | Ubuntu hosted x86_64 and ARM64 runners; 60-minute job timeout. | Hosted runner images are mutable; record image/toolchain versions in job summaries. |
| Artifacts | Binary and test logs retained for 14 days. | Appropriate short-lived CI artifacts; no release signing or publishing is performed. |
| Scheduled workflow | Nightly schedule is configured. | GitHub schedules execute only from the default branch; it is inactive until this workflow is merged to `main`. |
| Secrets/deployment | No secrets, deployment credentials, or publishing steps are referenced. | Good separation for an untrusted PR build. |

## Findings and recommended actions

| ID | Severity | Finding | Action |
|---|---|---|---|
| GHA-001 | High | Third-party actions are referenced by mutable major-version tags. | Pin each action to a reviewed full commit SHA and retain a readable version comment. |
| GHA-002 | Medium | APT dependencies are not version-pinned. | For reproducible release builds, use a pinned container/toolchain image or documented package snapshot; keep fast PR CI if desired. |
| GHA-003 | Medium | Runner image/toolchain versions are not fully captured. | Record OS image, compiler, CMake, FFmpeg and OpenCV versions in job summaries. |
| GHA-004 | Medium | No dedicated workflow-lint or dependency/action policy check exists. | Add actionlint and a policy check for permissions, SHA pinning and dangerous expression use. |
| GHA-005 | Low | Nightly heartbeat is not active until workflow reaches the default branch. | Activate after the CI foundation is merged; verify the first scheduled run. |

## Positive controls verified

- Explicit `contents: read` permissions.
- No repository secrets or deployment credentials are consumed by the build workflow.
- No untrusted PR metadata is inserted into shell command strings.
- Build jobs have bounded execution time and parallelism.
- Artifacts have explicit short retention.
- Concurrency cancellation is scoped to the same workflow and ref.

## Release requirements

1. Pin all third-party actions to immutable, reviewed commit SHAs.
2. Add workflow linting and a security policy check.
3. Record toolchain versions and establish a reproducible release-build environment.
4. Keep release signing, provenance and publishing in a separate trusted workflow that does not execute untrusted PR code.
5. Enable and verify the scheduled integration heartbeat after merging the CI foundation to the default branch.

This audit covers the checked-in workflow only. It does not inspect repository secrets, organization settings, branch protection, runner administration, or external dependency supply chains. Those require separate permissioned reviews.
