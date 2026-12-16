# Project documentation

This is the authoritative documentation hub for wildblue FPV Streamer.

## Start here

**Session recovery:** Start with [persistent engineering memory](../.memory/README.md), then verify live GitHub state.

| Audience | Read |
|---|---|
| New AI agent / developer | [Agent handoff](AGENT_HANDOFF.md) and [multi-agent coordination](AGENT_COORDINATION.md) |
| Object-oriented design and stable contracts | [Design principles](DESIGN_PRINCIPLES.md) |
| Parallel implementation and independent validation | [Feature work packages](FEATURE_WORK_PACKAGES.md) and [work package template](FEATURE_WORK_PACKAGE_TEMPLATE.md) |
| Human user / tester | [User guide](USER_GUIDE.md) |
| Project facts and feature claims | [Facts, gaps and claims](FACTS_AND_GAPS.md) |
| System design | [Architecture](ARCHITECTURE.md) |
| Current build and test evidence | [Build status](BUILD_STATUS.md) |
| Decisions and authority / expanded agent permissions | [Governance and decisions](GOVERNANCE.md) |
| Work planned for the next weeks | [Development plan](DEVELOPMENT_PLAN.md) and [visual roadmap timeline](ROADMAP_TIMELINE.md) |
| Linux installation and releases | [Release and package guide](RELEASING.md) |
| Parallel engineering lanes and progress policy | [Parallel workstreams](PARALLEL_WORKSTREAMS.md) |
| How to contribute safely | [Contribution workflow](CONTRIBUTING.md) |

## Documentation rules

1. Verified facts are not aspirations. Label each capability implemented and tested, implemented but unverified, partial, planned, or not implemented.
2. Build claims must link to a GitHub Actions run and identify its commit, architecture, and tests.
3. Hardware claims require tests on the named hardware. Cross-compilation is not hardware validation.
4. Keep this index short. Put details in the file whose purpose matches them.
5. Update BUILD_STATUS.md, FACTS_AND_GAPS.md, and AGENT_HANDOFF.md whenever implementation status materially changes.
6. Historical reports are evidence of what was claimed or attempted, not proof that a feature works.

## Persistent engineering memory

- [Persistent engineering memory](../.memory/README.md) — assistant-authored engineering knowledge, current state, recovery instructions and compressed machine snapshot.
- [User history](../USER_HISTORY.md) — the user's own explicitly designated, append-only historical record, independent of assistant memory.

## Historical documentation

Older reports in this folder predate the current verification policy. They are retained for context and catalogued in [the historical archive index](archive/README.md). Treat broad “complete”, “implemented”, and check-mark claims in those reports as unverified unless independently confirmed in the current status documents. Do not delete historical evidence merely to make the project look cleaner.

- [WFB-NG integration design](WFB_NG_INTEGRATION_DESIGN.md)
- [Web management security audit](SECURITY_AUDIT.md)
- [V4L2 format support](V4L2_FORMAT_SUPPORT.md)
- [Platform support research](PLATFORM_SUPPORT.md)
- [RTP/UDP transport](RTP_TRANSPORT.md)
- [Visual feature timeline and roadmap](ROADMAP_TIMELINE.md)
- [Linux packages and v0.0.1 release process](RELEASING.md)
- [Low-light AI/NPU work item](https://github.com/wildblue/wbstreamingserver/issues/29)

## Recording design

- [Recording pipeline design](RECORDING_PIPELINE_DESIGN.md) — asynchronous bounded FFmpeg muxer, encoded-output MVP and remaining raw/processed and hardware work (Issue #32).
- [Recording recovery and partial files](RECORDING_RECOVERY.md) — safe handling of unfinalized segments; no automatic recovery or promotion is implemented yet.
- [Frame pipeline and raw/processed fan-out design](FRAME_PIPELINE_DESIGN.md) — implemented immutable snapshots, bounded queues, raw/processed fan-out and generic consumer workers; remaining recorder sink integration and storage qualification (Issue #32).

## Transport design

- [RTP/UDP transport](RTP_TRANSPORT.md) — current tested network path and explicit WFB-NG limitations.

## AI / low-light research

- [Low-light model and dataset research](LOW_LIGHT_MODEL_RESEARCH.md) — source/weight licensing screening, benchmark candidates, temporal-stability protocol and A733 deployment constraints (Issue #30).
