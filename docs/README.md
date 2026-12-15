# Documentation

The authoritative documentation starts at [INDEX.md](INDEX.md).

## Current project truth

The project is in bring-up and validation. CI verifies x86_64 and aarch64 builds, the CTest regression suite, H.264/H.265 RTP/UDP receiver decoding, the deterministic RTP impairment harness, package install/upgrade/rollback checks, and native Fedora 45 x86_64 RPM lifecycle checks. These are hosted synthetic/integration tests, not physical camera, RF/WFB-NG, hardware encoder, Allwinner A733 NPU, production-security, or camera-to-display latency qualification. The current tested transport is ordinary RTP/UDP; WFB-NG interoperability remains unimplemented.

## Navigation

- [AI agent handoff](AGENT_HANDOFF.md)
- [Human user guide](USER_GUIDE.md)
- [Facts, gaps and feature claims](FACTS_AND_GAPS.md)
- [Architecture](ARCHITECTURE.md)
- [Build and validation status](BUILD_STATUS.md)
- [Recording recovery and partial files](RECORDING_RECOVERY.md)
- [Frame pipeline and raw/processed fan-out design](FRAME_PIPELINE_DESIGN.md)
- [Governance and AI authorization](GOVERNANCE.md)
- [Four-week development plan](DEVELOPMENT_PLAN.md)
- [Contribution workflow](CONTRIBUTING.md)

## Legacy reports

Older implementation summaries, test reports, and feature documents in this folder are historical records. They have not all been revalidated. Their completion labels must not override FACTS_AND_GAPS.md. See [the historical archive index](archive/README.md). Keep them available until their useful evidence has been reviewed and migrated.
