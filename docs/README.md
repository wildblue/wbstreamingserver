# Documentation

The authoritative documentation starts at [INDEX.md](INDEX.md).

## Current project truth

The project is in bring-up and validation. CI currently verifies CMake configure, compilation, and CLI help on x86_64 and aarch64. It does not yet verify an end-to-end video stream. The current development transport is ordinary UDP; WFB-ng and production hardware encoder support are not verified.

## Navigation

- [AI agent handoff](AGENT_HANDOFF.md)
- [Human user guide](USER_GUIDE.md)
- [Facts, gaps and feature claims](FACTS_AND_GAPS.md)
- [Architecture](ARCHITECTURE.md)
- [Build and validation status](BUILD_STATUS.md)
- [Governance and AI authorization](GOVERNANCE.md)
- [Four-week development plan](DEVELOPMENT_PLAN.md)
- [Contribution workflow](CONTRIBUTING.md)

## Legacy reports

Older implementation summaries, test reports, and feature documents in this folder are historical records. They have not all been revalidated. Their completion labels must not override FACTS_AND_GAPS.md. See [the historical archive index](archive/README.md). Keep them available until their useful evidence has been reviewed and migrated.
