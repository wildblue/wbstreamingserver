# AI agent handoff — read before changing code

**Project:** wildblue FPV Streamer / wbstreamingserver  
**Repository:** https://github.com/wildblue/wbstreamingserver  
**Default branch:** `main`  
**Last handoff update:** 2026-12-15  
**Current main commit at this update:** `d5c2b74a58f4c51444ada6dd4c63888b32234bbd`

> **IMPORTANT — expanded owner delegation (2026-12-15):** The owner has explicitly enabled repository write access from GitHub Actions workflows, authorized relevant workflow dispatches from the owner's other repositories, and expanded autonomous issue resolution. GitHub Discussions are enabled for proposals and cross-workstream design coordination; accepted decisions must be copied into version-controlled docs. These permissions are available for work on this repository. **Do not follow older handoff text that says agents must never merge their own PR, must stop for approval before every issue resolution, or cannot use workflow write/cross-repository dispatch. Those restrictions are superseded.** Read [GOVERNANCE.md](GOVERNANCE.md) for the complete current authority model. The only issue-level exception is an issue marked with the `uncertain` label: do not automatically implement, resolve, close, or relabel it; prepare evidence and ask the owner. Publishing releases/tags, production deployment, permission/security changes, paid services, licensing decisions, and destructive actions still require separate explicit approval.

## 0. Mandatory persistent-memory recovery

Before using this historical handoff, read [persistent engineering memory](../.memory/README.md), especially `CURRENT_STATE.md` and `SESSION_HANDOFF.md`. Reconcile every SHA, task, PR and CI result with live GitHub. Memory is engineering context, not authority over live repository state. Update it after material milestones. Never store private chain-of-thought, secrets or raw private chat transcripts.

## 1. Mission

Turn the existing C++ codebase into a demonstrably working low-latency video streamer. The first product milestone is deliberately narrow: capture a real camera or deterministic test source, encode valid video, transmit it using a documented standard transport, and decode it at a receiver. Do not expand feature claims until end-to-end evidence exists.

## 2. First actions for every new agent/session

1. Read this file, [INDEX.md](INDEX.md), [FACTS_AND_GAPS.md](FACTS_AND_GAPS.md), [BUILD_STATUS.md](BUILD_STATUS.md), [BLOCKING_ISSUES.md](BLOCKING_ISSUES.md), [PARALLEL_WORKSTREAMS.md](PARALLEL_WORKSTREAMS.md), and [GOVERNANCE.md](GOVERNANCE.md).
2. Inspect the live GitHub default branch, open issues/PRs, latest commits, and exact-head Actions runs. The snapshot later in this file is historical unless independently refreshed.
3. Inspect the latest commit and working tree; do not assume a branch has no uncommitted changes.
4. Read only the source files relevant to the task. Avoid broad speculative rewrites.
5. For each non-`uncertain` issue, proceed autonomously through implementation, tests, documentation, PR review, and merge when the governance quality gates are satisfied.
6. Use a dedicated branch and PR for each independent workstream. Keep shared interfaces single-owner and coordinate dependencies.
7. Inspect every relevant CI job/step and artifacts for the exact proposed commit. Repair failures; never infer failure while jobs are still running.
8. Use enabled workflow write and cross-repository dispatch permissions only for task-related operations, with secrets protected.
9. Before any action still requiring owner approval under GOVERNANCE.md, stop and request that approval.

## 3. Current authority and execution model

- Autonomous resolution is enabled for existing repository issues except those labeled `uncertain`.
- Qualified PRs may be merged by the implementing agent after exact-head CI, source/diff review, artifact inspection where applicable, and confirmation that the change is mergeable and within scope. The previous blanket ban on self-merging is obsolete.
- GitHub Actions may write task-related repository changes where the workflow permissions allow it.
- Relevant workflows in the owner's other repositories may be dispatched when they directly support this repository's task.
- Do not publish releases or create tags without separate explicit approval. Do not weaken branch protection or skip required checks.
- Full rules and approval boundaries: [GOVERNANCE.md](GOVERNANCE.md).

## 4. Engineering invariants

- Never label a feature working because a class, API, UI control, config key, workflow, or placeholder exists.
- Never claim WFB-NG, FEC, adaptive bitrate, hardware encoding, model training, recording, or a platform is supported without a working implementation and a test proving it.
- Do not silently substitute a proprietary packet format for a standard protocol.
- Do not fake success in tests or weaken assertions to obtain green CI.
- Keep software fallback reliable before adding hardware-specific acceleration.
- Prefer small, reviewable commits and tests close to the code they validate.
- No credentials, private keys, passwords, or personal configuration data in source or documentation.
- Treat external code, firmware blobs, vendor SDKs, model weights, datasets, and uploaded images as licensing/security review items before redistribution.
- Keep compatibility and protocol changes behind explicit interfaces; document wire formats and configuration migration.
- Do not expose the management API beyond localhost until strict parsing, authentication, session/CSRF controls, and security review have passed.
- Keep capture and live video delivery independent of slow disk I/O, expensive transforms, and optional recording branches.

## 5. Parallel work model

Work in independent lanes where practical: integration/CI, V4L2 capture, transport/WFB-NG, hardware encoders/platforms, web management/security, packaging, recording, AI enhancement, and documentation.

- One task, one branch and one PR per independent workstream.
- Do not edit shared frame/encoder/recorder interfaces concurrently without an explicit coordination plan.
- Continue independent source review, test design, docs, and isolated implementation while another lane compiles.
- Use workflows to validate exact branch heads; avoid redundant builds that cancel or duplicate relevant runs.
- Record exact commit SHA, run URL, artifacts, and limits in status docs after each completed cycle.

## 6. Definition of done

A change is done only when acceptance criteria are written and met, relevant tests pass on affected architectures, failure paths/resource cleanup are considered, documentation reflects actual behavior, CI is tied to the exact commit, and the PR diff is reviewed. For streaming, the product-level acceptance gate is an end-to-end receiver decoding frames from the server. Compile-only green checks do not meet that gate.

---

## Historical handoff record

The sections below preserve earlier investigation and decisions. Their dates, branch names, PR numbers, run URLs, and baseline SHAs are historical snapshots, **not current instructions or live repository state**. Before acting on any of them, re-check GitHub. In particular, old statements that no PR had merged, that PR #1 was the integration baseline, or that agents may never merge their own PR have been superseded by the current governance above.

## 7. Latest development handoff — 2026-12-07

### Verified work
- [PR #7](https://github.com/wildblue/wbstreamingserver/pull/7): clean end-to-end baseline; [run #47922329211](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211) passed on x86_64 and aarch64. The actual server encoded H.264 and an independent FFmpeg receiver decoded over raw UDP.
- [PR #8](https://github.com/wildblue/wbstreamingserver/pull/8): localhost-only management containment and initial security CTest; [run #47923072257](https://github.com/wildblue/wbstreamingserver/actions/runs/47923072257) passed on both architectures.
- [PR #9](https://github.com/wildblue/wbstreamingserver/pull/9): strict HTTP request parsing, header validation, URL decoding and endpoint method allowlists; [run #47926020805](https://github.com/wildblue/wbstreamingserver/actions/runs/47926020805) passed on both architectures. The earlier failed run was a test-string CRLF escaping error; the corrected test commit is `4270622`.
- [PR #10](https://github.com/wildblue/wbstreamingserver/pull/10): H.264 RTP/UDP packetization; [run #47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536) passed on both architectures. Job logs explicitly confirm FFmpeg RTP receiver decode and clean shutdown.
- [PR #11](https://github.com/wildblue/wbstreamingserver/pull/11): clean V4L2 capture lifecycle and pixel-format conversion branch; CI was active at the last handoff check. Do not claim it passed until inspected.

### Current branch topology
- PR #7 is the clean integration-test baseline targeting `ci/bring-up-build`.
- PR #8 (security containment) and PR #10 (RTP transport) are separate workstreams based on PR #7.
- PR #9 (strict HTTP parser hardening) is intentionally stacked on PR #8.
- PR #11 (V4L2 capture and pixel conversion) is separate from security and transport, based on PR #7. It adds CMake and workflow test integration; reconcile shared build-file changes with PR #8 during integration.
- Older PRs #2–#6 remain historical/stacked branches. Do not merge or retarget them blindly. PR #7 replaces the old end-to-end work; PR #11 is the clean port of the V4L2 capture/format stack; PR #8/#9 carry web security; PR #10 begins RTP transport groundwork.

### Next engineering actions
1. Inspect PR #11 run #47926281087 to completion, including every job step and CTest output.
2. Add focused RTP packetizer tests for Annex-B 3/4-byte start codes, FU-A fragmentation flags, sequence wrap, timestamp progression and marker placement.
3. Continue WFB-NG adapter work only after RTP packetization is stable; real `wfb_tx` ↔ `wfb_rx` interoperability and RF hardware tests remain mandatory.
4. Keep web management loopback-only. Authentication, TLS or a documented TLS proxy model, session/CSRF protection and security review remain open.
5. Keep physical camera validation and hardware encoder qualification as explicit device gates.

No PR has been merged to `main`, and no release has been published.


## 8. Camera and RTP packet-validation update — 2026-12-07

- [PR #11](https://github.com/wildblue/wbstreamingserver/pull/11), [run #47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087): x86_64 and aarch64 passed compile, synthetic V4L2 pixel conversion CTest, CLI smoke test and raw UDP end-to-end decode. No physical camera was attached.
- [PR #12](https://github.com/wildblue/wbstreamingserver/pull/12) adds an RTP validation proxy that checks RTP v2 headers, payload type, packet-size limit, SSRC stability, sequence continuity, 90 kHz timestamp grouping, marker placement and H.264 FU-A fragmentation while forwarding to FFmpeg. Run [#47927329967](https://github.com/wildblue/wbstreamingserver/actions/runs/47927329967) was active at the last check; inspect both jobs before reporting success.
- The old PR #3/#4 camera stack now has a clean port in PR #11. The old PR #2 end-to-end branch is replaced by PR #7. Do not merge both old and new copies of the same changes.


## 9. RTP packet validation completed — 2026-12-07

- [PR #12](https://github.com/wildblue/wbstreamingserver/pull/12) passed [run #47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770) on both x86_64 and aarch64.
- Both job logs explicitly confirm FFmpeg decoded H.264 and the RTP validator accepted packet headers, payload type, packet-size limit, sequence continuity, SSRC stability, timestamp grouping, marker placement and FU-A fragmentation; both servers shut down cleanly.
- The initial run #47927329967 failed because the proxy stopped after the first access unit before FFmpeg had decoded a frame. The corrected test keeps forwarding until the receiver exits. This was a test-harness lifecycle issue, not a packetizer regression.
- Remaining RTP work: dedicated tests for Annex-B 3/4-byte start-code parsing and sequence wrap, long-running receiver behavior, and real WFB-NG interoperability.
- PR #13 ports the updated WFB-NG architecture document onto the RTP branch. It remains documentation-only and does not claim WFB-NG support.


## 10. Authoritative continuation snapshot — 2026-12-07 23:50 CET

This section supersedes stale branch/PR descriptions in earlier handoff sections. Verify GitHub again before the next change.

### Repository and governance state
- Default branch: `main`, still at `fdef3043703757048e897adba8f2e43b8b5830ca`; no project PR has been merged and no release has been published.
- Integration foundation: PR #1 remains open against `main`, head `ci/bring-up-build` at `140fa653a079297e2a77feaad3162773d0a7543b`. It is not merged; the nightly schedule is therefore not active on the default branch.
- All active feature PRs below are open drafts. Preserve the dependency graph; do not retarget stacked PRs blindly.

### Current active PR graph and evidence
- PR #7 `test/udp-e2e-current` → `ci/bring-up-build`: synthetic server → H.264 software encode → raw UDP → FFmpeg decode. Run [#47922329211](https://github.com/wildblue/wbstreamingserver/actions/runs/47922329211) passed on x86_64 and aarch64.
- PR #8 `fix/web-security-current` → PR #7: localhost-only web-management containment and initial security tests. Run [#47923072257](https://github.com/wildblue/wbstreamingserver/actions/runs/47923072257) passed on both architectures. Authentication/TLS/CSRF are not implemented.
- PR #9 `fix/http-parser-hardening` → PR #8: strict HTTP parser, URL decoding and endpoint method validation. Corrected run [#47926020805](https://github.com/wildblue/wbstreamingserver/actions/runs/47926020805) passed on both architectures. Review/integration is still pending.
- PR #10 `feature/rtp-udp-packetization` → PR #7: H.264 Annex-B RTP/UDP packetization. Run [#47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536) passed with FFmpeg receiver decode on both architectures.
- PR #11 `feature/v4l2-camera-current` → PR #7: V4L2 lifecycle and single-planar pixel conversion. Run [#47926281087](https://github.com/wildblue/wbstreamingserver/actions/runs/47926281087) passed synthetic conversion tests and the existing end-to-end gate on both architectures. No physical camera was tested.
- PR #12 `test/rtp-packet-validation` → PR #10: RTP header/sequence/timestamp/marker/FU-A validator plus FFmpeg decode. Run [#47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770), run number 130, passed all steps on both architectures.
- PR #13 `docs/wfbng-plan-current` → PR #10: documentation-only update aligning WFB-NG design with the RTP foundation. No WFB-NG implementation or interoperability is claimed.

### Latest inspected run details
Run [#47927938770](https://github.com/wildblue/wbstreamingserver/actions/runs/47927938770) completed successfully. Both architecture jobs passed setup, checkout, dependency installation, compiler-cache restore, configure, compile, CLI smoke test, RTP packet validation plus end-to-end FFmpeg decode, diagnostic-log upload, cache statistics, build-artifact upload, job summary and post-job cleanup.

### Next engineering actions
1. Add isolated, deterministic C++ packetizer unit tests for Annex-B 3/4-byte start codes, single-NAL packetization, FU-A boundaries, sequence wrap, timestamps and marker placement. Current PR #12 validates a real synthetic stream but is not a substitute for focused edge-case tests.
2. Fix/update the parallel workstream map and build/blocker ledger before further feature claims; those files were stale relative to PRs #7–#13.
3. Begin a minimal external `wfb_tx`/`wfb_rx` interoperability spike only after documenting the exact upstream interface and licensing boundary. Keep this on its own branch/PR and never call RTP itself WFB-NG.
4. Continue security hardening/review while keeping the management listener loopback-only.
5. Keep physical camera and hardware encoder validation as explicit hardware gates.

No merge to `main`, release, package publication, or default-branch change is authorized.


## 11. RTP packetizer unit tests completed — 2026-12-07

- [PR #14](https://github.com/wildblue/wbstreamingserver/pull/14), head `96dc89c748247f41599d7436bddc777c7fda434e`, is an open draft stacked on PR #10.
- Run [#47939249156](https://github.com/wildblue/wbstreamingserver/actions/runs/47939249156), run number 145, passed on x86_64 and aarch64. Both jobs passed dependency installation, compiler-cache restore, configure, streamer compile, the new RTP packetizer CTest suite, CLI smoke test, RTP/UDP FFmpeg receiver decode, diagnostic-log upload, cache statistics, binary artifact upload, job summary and post-job cleanup.
- The new socket-independent H.264 Annex-B packetizer is now exercised for mixed 3-byte/4-byte start codes, multi-NAL marker placement, FU-A fragmentation/reconstruction, packet-size limit, invalid NAL rejection, RTP header serialization and 16-bit sequence wrap.
- Run #47938978028 (run 142) failed at CMake configure because the newly appended CMake comment used `//` instead of `#`. This was corrected, along with shell quoting in the workflow summary, before run 145. Run 144 was cancelled by the subsequent corrective commit; run 145 is the authoritative green result.
- Upstream WFB-NG source review corrected the integration boundary: use the WFB-NG-managed service/profile UDP endpoint; leave radio setup and `wfb_tx` lifecycle to upstream `wfb-server`. See PR #13 and the updated `docs/WFB_NG_INTEGRATION_DESIGN.md`.
- Next transport gates: packet loss/reordering, jitter, long-run stability and actual WFB-NG interoperability. This green run does not close those release blockers.


## 12. Latest transport and platform handoff — 2026-12-07

### Exact PR #14 head validated
- Current head: 7558ed1594e8fc1979638b70763957147ad25f00.
- [Run #47939618393](https://github.com/wildblue/wbstreamingserver/actions/runs/47939618393), run number 147, passed on x86_64 and aarch64. Both jobs passed dependency installation, compiler-cache restore, configure, streamer compile, RTP packetizer CTest, CLI smoke test, RTP/UDP → FFmpeg receiver decode, diagnostic log upload, cache statistics, binary artifact upload, job summary and post-job cleanup.
- Follow-up sequence-statistics fix keeps the exported RTP sequence value in the 16-bit range across wrap.
- PR #14 remains open and draft, stacked on PR #10.

### CI foundation
- [Run #47939821008](https://github.com/wildblue/wbstreamingserver/actions/runs/47939821008), run number 148, passed on x86_64 and aarch64 after adding pull-request path filters for documentation-only changes. Both jobs passed dependency install, cache restore, CMake configure, compilation, CLI smoke test, build artifact upload and cleanup.
- Documentation-only Markdown/docs PRs are now skipped by the workflow on the integration branch. Mixed source+docs changes still run. This policy is not active on main until PR #1 is owner-approved and merged.
- The nightly schedule is also not active on main until PR #1 is merged.

### A733 hardware encoder research
- New docs/PLATFORM_SUPPORT.md records the Allwinner A733 silicon specification and the current Linux CedarC/VE2 integration gap.
- The A733 silicon advertises H.264/H.265 hardware encode, but the identified Linux CLI prototype is H.264-only and not a standard V4L2 M2M encoder.
- Its upstream vendor-material notice says no written redistribution grant is included. Do not copy or ship the extracted runtime/header archive in our repo or release.
- This is a hardware research lead, not a supported backend. Validate on the named target board and kernel before advertising support.

### Immediate next actions
1. Keep PR #14 open for review; current head is green on both architectures.
2. Start a bounded A733 CedarC/VE2 adapter feasibility branch only after the external runtime boundary and frame/pipe contract are specified. Do not vendor proprietary runtime files.
3. Add transport loss/reordering/jitter and sustained-run tests.
4. Continue strict HTTP parser/authentication work; management stays loopback-only.
5. Preserve the owner approval boundary: no merge to main, no release.


## 13. Legacy PR inventory — 2026-12-07

The GitHub open-PR audit found that legacy PRs #2–#6 are still open in addition to the current clean workstream PRs. They must not be treated as the current implementation path or merged independently:

- PR #2 (old end-to-end validation branch) is superseded by clean PR #7.
- PR #3 (old V4L2 lifecycle branch) and PR #4 (old V4L2 format branch) are superseded by PR #11.
- PR #5 (old web security branch) is superseded by PR #8 for containment and PR #9 for strict parser/method validation.
- PR #6 (old WFB-NG design branch) is superseded by PR #13, which is based on the verified RTP transport branch and reflects the updated upstream service ownership model.

These legacy PRs remain open only to preserve history and review context. Do not merge or retarget them. Do not close them automatically; owner may decide whether to close after reviewing the successor PRs.


## 8. Multi-agent task queue — 2026-12-08

The repository now has an explicit asynchronous agent protocol in [AGENT_COORDINATION.md](AGENT_COORDINATION.md). GitHub Issues are the task queue; PRs are the implementation record; Actions runs are the evidence ledger; Discussions are for design proposals; Wiki is a navigation/onboarding mirror, while version-controlled docs remain authoritative.

### Newly seeded tasks
- [#16 RTP loss, reordering and long-run robustness](https://github.com/wildblue/wbstreamingserver/issues/16)
- [#17 WFB-NG interoperability and integration boundary](https://github.com/wildblue/wbstreamingserver/issues/17)
- [#18 Physical V4L2 camera qualification](https://github.com/wildblue/wbstreamingserver/issues/18)
- [#19 Management API authentication and CSRF](https://github.com/wildblue/wbstreamingserver/issues/19)
- [#20 Hardware encoder backend contract and target qualification](https://github.com/wildblue/wbstreamingserver/issues/20)
- [#21 Packaging, upgrade and rollback](https://github.com/wildblue/wbstreamingserver/issues/21)

Do not start these blindly if a related open PR already owns the work. Check all open PRs and active issue claims first. New agents must verify live GitHub state before making changes.


### Latest verification update — 2026-12-08

- [PR #15](https://github.com/wildblue/wbstreamingserver/pull/15) adds RFC 7798 HEVC RTP packetization on top of the shared RTP packet helper in PR #14.
- [Actions run #152](https://github.com/wildblue/wbstreamingserver/actions/runs/47941081006), exact PR head `5df6d1166d1037cab920c4fa488a2365f41ce6f2`, completed successfully on both x86_64 and aarch64.
- Both jobs passed compilation, H.264 and HEVC packetizer CTests, CLI smoke test, actual server H.264 RTP/UDP receiver decode and actual server H.265 RTP/UDP receiver decode. Logs and binaries were uploaded.
- This verifies software HEVC RTP/UDP loopback only. It does not close WFB-NG, loss/recovery, physical-camera, or hardware-encoder blockers.
- Multi-agent coordination is now documented in [AGENT_COORDINATION.md](AGENT_COORDINATION.md), with task issues #16–#21 seeded.


## Mainline handoff — 2026-12-08 (after owner-authorized merges)

### Current mainline

- Default branch remains `main`.
- Integrated PRs: #1 (CI foundation), #7 (synthetic UDP receiver baseline), #10 (H.264 RTP), #12 (RTP validator), #14 (H.264 packetizer tests), #13 (WFB-NG design documentation), and #23 (HEVC RTP).
- Latest integrated HEVC merge: PR #23, merge commit `f502e814cb46f65007eaad7914826adf645a4cdf`.
- Mainline exact-head [run #171](https://github.com/wildblue/wbstreamingserver/actions/runs/47948022036) passed both architecture jobs.
- The nightly workflow is now eligible to run from main; verify its first scheduled execution.

### Active work and next actions

1. **RTP impairment:** clean mainline [PR #24](https://github.com/wildblue/wbstreamingserver/pull/24), branch `integration/rtp-impairment-mainline`, exact head `dc3d4ec0bd60896f3cbb65389d2c7e573f2d1678`. [Run #172](https://github.com/wildblue/wbstreamingserver/actions/runs/47948555396) is in progress. At handoff both jobs are installing dependencies; no result is claimed yet. The same test implementation passed run #170 on both architectures.
2. **Web security:** PR #8 (loopback containment) and PR #9 (strict HTTP parser/method tests) passed run #137 on both architectures, but are not integrated. PR #8 is retargeted to main and has merge conflicts; PR #9 remains stacked on PR #8. Reconcile workflow/CMake changes on a fresh mainline branch before merge. Keep web management localhost-only.
3. **V4L2:** PR #11 synthetic pixel conversion and build passed run #136 on both architectures, but retargeting to main exposed shared-file conflicts. Integrate with a clean mainline branch; no physical camera test is claimed.
4. **Transport:** continue issue #16 after PR #24; eight-second loopback impairment is not a long-duration soak or RF validation.
5. **WFB-NG:** PR #13's architecture documentation is merged. Implement no adapter until upstream interface and GPL boundary are settled and real wfb_tx/wfb_rx interoperability can be tested.
6. Continue independent work on issues #17–#21 where it does not duplicate open PRs.

### Superseded branches and pull requests

- PR #15 is closed as superseded by merged PR #23.
- PR #22 is the old stacked impairment PR and conflicts after retargeting to main; PR #24 is its clean mainline-only replacement. Close #22 after PR #24 is integrated.
- PR #2 is superseded by #7; PRs #3/#4 by #11; PR #5 by #8/#9; PR #6 by #13. These older branches are not merge candidates.

### Merge authority

The owner explicitly authorized merging completed, qualified work. That authorization was used for the PRs listed above. Continue merging independently validated tasks when their exact-head CI and mergeability are sound. Do not publish a release or claim production readiness without passing the remaining critical security and transport gates.

### Evidence discipline

- Never call ordinary UDP or RTP WFB-NG.
- Hosted aarch64 CI is not board-specific hardware qualification.
- Software H.265 RTP decode does not prove hardware HEVC.
- Synthetic V4L2 conversion tests do not prove physical camera capture.
- Record exact commit, run, architecture, active step and failed/skipped/pending status in every handoff.


## Latest mainline handoff — 2026-12-08 (after PR #27)

### Integrated state

- Current main commit: `ffb558066b5f08c8b8d5672cf32af7d11ec57c97`.
- Merged implementation PRs: #1, #7, #10, #12, #14, #13, #23, #24, #26 and #27. Documentation ledger PR #25 is also merged.
- PR #24 integrates deterministic RTP impairment tests; exact-head run #172 passed both architectures.
- PR #26 integrates loopback web containment and strict HTTP parser/method tests; exact-head run #176 passed both architectures.
- PR #27 integrates single-planar V4L2 capture hardening and synthetic pixel conversion tests; exact-head run #178 passed both architectures.
- Mainline run #177 passed after the security merge. Mainline run #179 is validating PR #27; at handoff x86_64 is in CTest and aarch64 is compiling. Verify final result before reporting mainline post-merge success.

### Closed superseded PRs

- PR #2 → #7
- PR #3/#4/#11 → #27
- PR #5/#8/#9 → #26
- PR #6 → #13
- PR #15 → #23
- PR #22 → #24

The replacements are integrated; the old branches were closed with successor links.

### Remaining engineering queue

1. **Issue #16:** extend beyond the eight-second impairment test with long-duration soak, receiver behavior/recovery semantics and realistic RF tests.
2. **Issue #17:** implement and verify upstream WFB-NG interoperability only after interface and GPL boundary are settled.
3. **Issue #18:** qualify a real V4L2 camera on a named device/kernel; no physical camera has been tested.
4. **Issue #19:** implement authentication/session handling, CSRF and a safe deployment/TLS model; web management remains localhost-only.
5. **Issue #20:** define and qualify real hardware encoder backends on named boards. Placeholder paths remain disabled.
6. **Issue #21:** complete reproducible packaging, upgrade and rollback procedures.

### Current boundaries

- RTP/UDP is not WFB-NG.
- Eight-second synthetic packet impairment is not RF or long-run validation.
- Synthetic pixel conversion is not physical camera qualification.
- Software H.265 is not hardware HEVC.
- Web parser hardening is not authentication/CSRF.
- Do not publish a release or claim production readiness while Critical blockers remain open.


## Current continuation handoff — 8 December 2026

### Verified mainline state

- Default branch: `main`; exact current commit: `69a1ad30721b346464c82087cf14e9bc7b0e2c87`.
- Latest main CI: [run #181](https://github.com/wildblue/wbstreamingserver/actions/runs/47950482675), completed successfully on x86_64 and aarch64.
- Both jobs passed full CMake compilation, all CTests, CLI smoke, actual H.264 and H.265 RTP/UDP receiver decode, eight-second impairment test, diagnostics and artifacts.
- Existing mainline integration includes PR #24 RTP impairment, #26 web containment/parser hardening and #27 single-planar V4L2 hardening, in addition to the earlier RTP/HEVC baseline. See [BUILD_STATUS.md](BUILD_STATUS.md) for merge and run ledger.

### Current active branch in this session

- Branch: `feature/release-packaging-roadmap`
- Base: main commit `69a1ad30721b346464c82087cf14e9bc7b0e2c87`.
- Adds a distinct tag-driven `Release Linux packages` workflow, initial version `v0.0.1), native amd64/arm64 builds, DEB/RPM package creation, service/config packaging, checksum generation and GitHub Release publishing.
- Adds package smoke builds to the ordinary CI workflow.
- Adds [RELEASING.md](RELEASING.md) and [ROADMAP_TIMELINE.md](ROADMAP_TIMELINE.md).
- Exact-head CI is pending; do not merge or publish until the package smoke steps pass on both architectures and the package artifacts are inspected.

### New low-light AI work

- [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29) tracks optional low-light enhancement and A733 NPU backend work.
- Preserve raw capture and make enhancement opt-in; insert the transform before encoding so the selected processed frames can feed both stream and recording outputs.
- First deliverable should be a CPU reference and model/dataset benchmark. Do not implement vendor runtime code before identifying the exact A733 image, VIP driver and matching VIPLite runtime.
- Hardware NPU acceptance requires a physical board and clip-level performance/flicker tests.

### Next tasks

1. Inspect and run exact-head package CI; correct package metadata/build failures before merge.
2. Add disposable install/upgrade/uninstall tests for DEB/RPM and config preservation.
3. Keep the release workflow gated to tags that point into main; do not create the first public release until owner review of package and security limitations.
4. Continue issue #29 CPU model benchmark/pipeline design in a separate branch after release work is stable.
5. Keep issues #16–#21 active where relevant; no RF, physical camera, public management API or hardware encoder support claim without hardware/security evidence.

### Additional agent execution

The issue queue and handoff templates support parallel work, but this chat cannot create a separate ChatGPT session or launch an independent coding agent. A second agent can claim a non-overlapping issue (suggested: #17 WFB-NG research or #29 model benchmark) using the claim protocol in [AGENT_COORDINATION.md](AGENT_COORDINATION.md). Do not assign overlapping edits to the same files/interfaces.



## Current continuation handoff — 8 December 2026

### Verified mainline state

- Default branch: `main`; exact current commit: `69a1ad30721b346464c82087cf14e9bc7b0e2c87`.
- Latest main CI: [run #181](https://github.com/wildblue/wbstreamingserver/actions/runs/47950482675), completed successfully on x86_64 and aarch64.
- Both jobs passed full CMake compilation, all CTests, CLI smoke, actual H.264 and H.265 RTP/UDP receiver decode, eight-second impairment test, diagnostics and artifacts.
- Existing mainline integration includes PR #24 RTP impairment, #26 web containment/parser hardening and #27 single-planar V4L2 hardening, in addition to the earlier RTP/HEVC baseline. See [BUILD_STATUS.md](BUILD_STATUS.md) for merge and run ledger.

### Current active branch in this session

- Branch: `feature/release-packaging-roadmap`
- Base: main commit `69a1ad30721b346464c82087cf14e9bc7b0e2c87`.
- Adds a distinct tag-driven `Release Linux packages` workflow, initial version `v0.0.1`, native amd64/arm64 builds, DEB/RPM package creation, service/config packaging, checksum generation and GitHub Release publishing.
- Adds package smoke builds to the ordinary CI workflow.
- Adds [RELEASING.md](RELEASING.md) and [ROADMAP_TIMELINE.md](ROADMAP_TIMELINE.md).
- Exact-head CI is pending; do not merge or publish until the package smoke steps pass on both architectures and package artifacts are inspected.

### New low-light AI work

- [Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29) tracks optional low-light enhancement and A733 NPU backend work.
- Preserve raw capture and make enhancement opt-in; insert the transform before encoding so the selected processed frames can feed both stream and recording outputs.
- First deliverable should be a CPU reference and model/dataset benchmark. Do not implement vendor runtime code before identifying the exact A733 image, VIP driver and matching VIPLite runtime.
- Hardware NPU acceptance requires a physical board and clip-level performance/flicker tests.

### Next tasks

1. Inspect and run exact-head package CI; correct package metadata/build failures before merge.
2. Add disposable install/upgrade/uninstall tests for DEB/RPM and config preservation.
3. Keep the release workflow gated to tags that point into main; do not create the first public release until owner review of package and security limitations.
4. Continue issue #29 CPU model benchmark/pipeline design in a separate branch after release work is stable.
5. Keep issues #16–#21 active where relevant; no RF, physical camera, public management API or hardware encoder support claim without hardware/security evidence.

### Additional agent execution

This chat cannot create a separate ChatGPT session or launch an independent coding agent. A second agent can claim a non-overlapping issue (suggested: #17 WFB-NG research or #29 model benchmark) using the claim protocol in [AGENT_COORDINATION.md](AGENT_COORDINATION.md). Do not assign overlapping edits to the same files/interfaces.


## 11. Authoritative continuation handoff — 2026-12-08 07:55 CET

This section supersedes earlier branch, PR, build and release status in this file. Always re-check live GitHub state before the next change.

### Repository baseline
- Repository: https://github.com/wildblue/wbstreamingserver
- Default branch: `main`.
- Main baseline before the current packaging PR: `69a1ad30721b346464c82087cf14e9bc7b0e2c87`.
- Current release/package PR: [#31](https://github.com/wildblue/wbstreamingserver/pull/31), branch `feature/release-packaging-roadmap`, base `main`.
- PR head before the final workflow-race correction: `88fc197a038810cd19471eb6b816e73cc8616e57`. Re-query PR #31 for the new head and exact-head CI after this documentation/workflow update.

### Exact-head evidence before the latest correction
- [Actions run #191](https://github.com/wildblue/wbstreamingserver/actions/runs/47992736207) passed on both x86_64 and aarch64 for head `88fc197a038810cd19471eb6b816e73cc8616e57`.
- Both jobs passed dependency installation, ccache restore, configure, compile, CTest, DEB/RPM package build and metadata checks, package clean install and upgrade/config preservation, CLI smoke, H.264 RTP receiver decode, H.265 RTP receiver decode, deterministic eight-second RTP impairment receiver session, and artifact upload.
- Package artifacts were inspected: each architecture produced one DEB and one RPM. DEB package metadata and file lists were inspected. The DEB packages require Ubuntu 24.04-era runtime libraries (including glibc >= 2.38 and FFmpeg/OpenCV SONAME packages); do not imply compatibility with older distributions. RPM install/upgrade was exercised using the Ubuntu 24.04 runner's RPM tooling, not on a Fedora or RHEL host.
- CI impairment test injected loss, duplication, reordering and jitter and still completed an FFmpeg H.264 RTP decode. This is a deterministic loopback test, not RF/WFB-NG qualification.

### PR #31 current scope
- Adds `.github/workflows/release-packages.yml`, `packaging/build-linux-packages.sh`, `packaging/test-package-install.sh`, systemd service and sample config.
- Adds native amd64 and arm64 DEB/RPM packaging, dependency metadata, checksums, clean-install/upgrade/config-preservation/uninstall checks, and an experimental pre-release publishing workflow.
- Adds roadmap timeline and release guide with cross-links from README and docs index.
- The release workflow has been corrected to serialize all releases under one concurrency group and to avoid running two full builds when manual dispatch creates a tag: manual dispatch validates main and creates the tag; the tag-push event performs the build and publish. This workflow itself still requires a real post-merge run.
- Do not publish or claim a release exists until a tag-triggered workflow succeeds. First intended tag is `v0.0.1`, marked experimental/pre-release.

### Parallel engineering tasks
- [#29 low-light AI / A733 NPU](https://github.com/wildblue/wbstreamingserver/issues/29): parent design/integration issue. Feature is not implemented.
- [#30 model/license/dataset benchmark](https://github.com/wildblue/wbstreamingserver/issues/30): independent research work package for another agent. No second coding agent has been launched by this ChatGPT connection; do not claim one is active until an actual claim/PR exists.
- [#32 timestamped recorder and frame fan-out](https://github.com/wildblue/wbstreamingserver/issues/32): recorder is not implemented; this is a prerequisite for recording integration with low-light enhancement.
- Hosted CI cannot prove A733 VIP9000/VIPLite operation. A named A733 board, matching kernel driver and vendor userspace runtime are required.

### Immediate next actions
1. Re-query PR #31 head and exact-head workflow run after the latest correction. Inspect every job and step; do not rely on run #191 for a changed head.
2. If exact-head CI is green and PR is mergeable, mark ready and merge using the owner's standing authorization for qualified work.
3. Verify post-merge `main` CI and release workflow enabled state.
4. Start the release workflow from `main` with `v0.0.1`; manual dispatch only creates the tag. Follow the subsequent tag-push workflow through both architectures and release publication.
5. Continue independent work on #30 model research and #32 recorder design/implementation, keeping their branches isolated. Update BUILD_STATUS, BLOCKING_ISSUES, ROADMAP_TIMELINE and this handoff after each meaningful cycle.

### Release qualification boundaries
- Current CI proves hosted x86_64/aarch64 compilation and deterministic software-encode RTP/UDP decode only.
- Physical V4L2 camera, WFB-NG/RF interoperability, hardware encoders, A733 NPU, production management authentication/CSRF, long-run soak, and real recording remain unverified or unimplemented.
- Do not label the software production-ready. Keep v0.0.1 experimental until blockers are closed and target-hardware acceptance is recorded.


### Release workflow dispatch correction — 2026-12-08

A workflow-generated tag is pushed using `GITHUB_TOKEN`. GitHub suppresses follow-on workflow runs caused by events generated with that token (except explicit workflow/repository dispatch events). Therefore manual dispatch must continue through its own build and publish jobs; do not make those jobs conditional on a tag-push event. Directly pushed tags still run the same workflow normally. Release concurrency is serialized globally to avoid simultaneous release publication.


## Current handoff — 2026-12-09

**Default branch:** `main`; inspected head `b493357cb6bc8abea5d48535b0a20d0d67766e29`. The repository default branch is not `master`.

### Qualified mainline work
- PR #31 release packaging/roadmap merged as `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`; exact-head [run #197](https://github.com/wildblue/wbstreamingserver/actions/runs/48006909410) passed both x86_64 and aarch64. Main exact-head [run #205](https://github.com/wildblue/wbstreamingserver/actions/runs/48070728603) also passed the full package/streaming test matrix.
- Package artifacts cover amd64 and aarch64 DEB/RPM. Ubuntu 24.04 package install/upgrade/uninstall smoke tests passed. RPM was not tested on native Fedora/RHEL; no rollback/downgrade evidence exists. No release tag or GitHub Release exists.
- Existing mainline CI also passes synthetic H.264/H.265 RTP receiver decode and short impairment testing. This is not WFB-NG or RF qualification.

### Active review
- PR #36 exact head `c54c228dc92f93e58d005fc4b73088dceb8d969c`, [run #204](https://github.com/wildblue/wbstreamingserver/actions/runs/48008953036): both architecture jobs green, including the direct recorder test. A source review found no construction/initialization of `video_recorder_` in `Server::initialize_components()`; the production frame loop therefore never submits recording packets. Server shutdown also omits explicit recorder stop/finalization. Blocking feedback is on PR #36. Do not merge until fixed and covered by a server-level test.
- PR #33 (AI model/license research) and PR #34 (recording design) are stale against current main and not mergeable as-is. Their work remains useful but must be rebased/ported cleanly.

### Active constraints
- #29 remains a plan only: no CPU enhancement reference, legally cleared model/weights, clip-level temporal stability or A733 NPU validation.
- #30 research is documented but no executable benchmark can proceed until model/data inputs are legally cleared. Official Zero-DCE/Zero-DCE++ source is non-commercial; Retinexformer checkpoint rights require independent verification.
- #32 recording implementation is not complete despite the new direct muxer test; server integration is blocked as above. Preserve raw/processed semantics and bounded non-blocking enqueue.
- No physical camera, WFB-NG/RF, hardware encoder, A733 NPU, production management security or stable production readiness is claimed.

### Next work
1. Fix PR #36 server construction/start/stop wiring and add a normal-server-path recording test.
2. Add package downgrade/rollback tests and a native RPM host qualification lane, or scope supported distributions narrowly.
3. Rebase/port #33 and #34 documentation against main without mixing independent code interfaces.
4. Continue only legally cleared CPU AI benchmarks; keep A733 hardware as a separate board/runtime gate.

## Handoff refresh — 2026-12-13

### Repository topology and evidence
- Default branch `main`, current head `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e`.
- Latest scheduled mainline run [#49001508661](https://github.com/wildblue/wbstreamingserver/actions/runs/49001508661), run 218, completed successfully on x86_64 and aarch64. Both passed CTest, package build/metadata, install/config-preserving upgrade, CLI, H.264/H.265 RTP receiver decode, RTP impairment/sustained receiver tests and artifact upload.
- Open PRs: #36 recorder (draft), #34 recorder design, #33 AI licensing/benchmark research. PR #31 packaging and PR #38 release-tag safety are merged. Issue #35 remains open for downgrade/rollback and native RPM qualification.

### Recorder handoff
- PR #36 head `0dc52bcaa884f5e8feda5437cac11c47eb3ef0c1`; exact-head run [#48252166691](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691) failed both architectures at CTest step 7, `server-recording-e2e`: no active MPEG-TS segment. Compile passed; downstream package/receiver/artifact steps were skipped.
- Run and both job `head_sha` values equal the PR head. Checkout SHA `cbe6f8a0...` is the synthetic PR merge ref.
- Earlier comments correctly retract the mistaken theory that CI identity was wrong and the unsupported claim that the current branch lacks detection-key parsing.
- Next: assert effective detection flags immediately after config load; instrument MotionDetector/ObjectDetector entry points and both `findContours` sites; identify actual caller and intermediate matrix type. Preserve the failing lifecycle test; do not mask OpenCV errors.
- First milestone is processed encoded output, MPEG-TS and software encoder metadata only. Raw-frame fan-out, hardware encoder metadata, retention deletion and wedged-filesystem shutdown behavior remain unimplemented/unqualified.

### Governance
- Do not merge #36 until exact-head CI passes both architectures and FFprobe plus independent FFmpeg decode verify finalized recordings.
- No v0.0.1 tag or release publication is authorized by this handoff. Release gates must pass before tag/release creation.
- No independent coding agent is evidenced as having claimed a task.


## Handoff update — 2026-12-14

- Main exact SHA: `5b8ac6a0d133e6ec6c6cf240cd3c8d1870fa7f2e`; scheduled [run #220](https://github.com/wildblue/wbstreamingserver/actions/runs/49133236810) passed x86_64/aarch64 and produced eight artifacts. Package bundle SHA-256: x86_64 `116c173e4105a1962e78d0d57766208fcf4a1d2ed7bb26039aabe3696611e0e8`; aarch64 `1d1486bf03f6bad31ad46ed64fb86c97b539b78c137665aea867b714e3af2c45`.
- Documentation PR #39 head `da0d2b11e8775db582533170b62f101c8f2c3eb9` passed [run #219](https://github.com/wildblue/wbstreamingserver/actions/runs/49080023345). It is four commits ahead of main and changes only the four engineering status/roadmap files.
- Recorder PR #36 head `0dc52bcaa884f5e8feda5437cac11c47eb3ef0c1` still fails exact-head [run #214](https://github.com/wildblue/wbstreamingserver/actions/runs/48252166691), both architectures, CTest step 7 / `server-recording-e2e`. Do not merge.
- New finding: test disables motion/object detection but leaves region compression enabled (default true). `src/video/compression.cpp::detect_areas_of_interest()` thresholds a CV_32F saliency map with max=1.0 then passes the CV_32F result to `findContours`; OpenCV requires CV_8UC1. Independent fix/test scope is [Issue #40](https://github.com/wildblue/wbstreamingserver/issues/40). Implement on its own branch/PR; do not fold unrelated compression changes into recorder PR #36.


## Handoff update — 2026-12-14 (post recorder milestone)

- **Current main:** `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. The saliency-mask defect PR #41 merged as `75b041a3ea99c6c0a36b6631a8730afb22dbc66c`; Issue #40 is closed. Exact PR-head [run #49245090333](https://github.com/wildblue/wbstreamingserver/actions/runs/49245090333) passed both architectures, and post-merge main [run #49247109360](https://github.com/wildblue/wbstreamingserver/actions/runs/49247109360) passed the full matrix.
- **Recorder milestone:** PR #36 merged as `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. Exact PR head `532e05fa80223959a33927288fff81ac7826a68b` passed [run #49248685610](https://github.com/wildblue/wbstreamingserver/actions/runs/49248685610) on x86_64/aarch64. Both jobs passed all eight CTests, including H.264/H.265 recorder mux/decode, invalid first-packet timestamp rejection, and the server lifecycle test with FFprobe frame counting plus independent FFmpeg decode.
- **Exact post-merge main CI:** [run #49249350451](https://github.com/wildblue/wbstreamingserver/actions/runs/49249350451) passed on both architectures at `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`; package, install/upgrade, CLI, H.264/H.265 RTP decode, impairment and artifact steps all passed.
- **Recording is a first milestone, not complete:** Issue #32 remains open. Current implementation records processed/encoded software H.264/H.265 to MPEG-TS. Raw-frame fan-out, independent raw/processed selection, rotation qualification, queue saturation/backpressure tests, disk-full/write-failure handling, storage permissions/service behavior, and longer soak/fault injection remain outstanding. Hardware encoder packet metadata is not qualified. The server E2E uses synthetic sample-image fallback, not a physical camera or target board.
- **Packaging:** Issue #35 remains open for downgrade/rollback and native RPM distribution qualification. Ubuntu 24.04 RPM-tool tests do not establish Fedora/RHEL compatibility.
- **AI:** Issues #29/#30 remain research/blocked; no cleared model/weight/dataset bundle, CPU reference benchmark, temporal-stability evidence, or A733 NPU runtime qualification is claimed.
- PR #39 is the current documentation lane and must be rebased/tested against `3de312c3a5a1808f258463d4b66ccb42b34f9ef9`. PRs #33/#34 remain separate documentation workstreams and need refresh against current main; PR #34's previous statement that no recorder exists is now historical.
- No release tag or GitHub Release was created. No external coding agent is evidenced as having claimed a task.

## Handoff update — 2026-12-14 (package rollback / Fedora qualification)

- Main before PR #42: `748ed6296da3dbf443628ca6fb4638366d555fac`; exact-main [run #49251686567](https://github.com/wildblue/wbstreamingserver/actions/runs/49251686567) passed both architectures. PRs #39, #34 and #33 are merged documentation updates.
- PR #42 head `7c59ba73c60111aee5edba1e9dc26dbf641fb1fd` passed exact-head [run #49256030543](https://github.com/wildblue/wbstreamingserver/actions/runs/49256030543) on x86_64/aarch64 and Fedora 45. It remains a draft pending final review/merge.
- Package tests now derive versions from package metadata and prove install → next-patch upgrade → rollback, config retention, systemd unit syntax and package erase in explicitly disposable environments.
- Fedora 45 x86_64 DNF dependency resolution and package lifecycle pass. The Fedora RPM is not distributed because Fedora `libavcodec-free` is GPL-3.0-or-later and the combined-binary licence/runtime codec feature set is not cleared. Release workflow publishes DEBs and Fedora build-info text only; no RPM. aarch64 RPM and RHEL remain unqualified.
- FFmpeg 9 removed `FF_PROFILE_H264_HIGH`; PR #42 replaces it with `AV_PROFILE_H264_HIGH`. The first Fedora run exposed this compile error; exact latest run passes.
- No release tag or GitHub Release exists. Keep v0.0.1 experimental. Issue #35 remains open for RPM distribution clearance; Issue #32 remains partial; Issues #29/#30 remain research/blocked.


## Handoff correction — 2026-12-15

The intermediate PR #42 head/run cited immediately above was superseded by final exact head **`8d2b4f3dea065067b22ac5aef5191b0b81f26244`**, which passed [Actions run #49257302111](https://github.com/wildblue/wbstreamingserver/actions/runs/49257302111). Both Ubuntu architecture jobs and the Fedora 45 x86_64 native RPM job passed every step. Package bundle artifacts 16735967112 (x86_64) and 16736622361 (aarch64) were downloaded and inspected; DEB architecture, version, runtime dependencies and file lists match the intended Ubuntu 24.04 scope. Fedora RPM remains test-only due to GPL/runtime review; aarch64 RPM and RHEL remain unqualified. PR #42 is still a draft at this point; do not treat an earlier head's CI as validating any later commit. No release/tag was created.


## Handoff update — 2026-12-15 (PR #42 exact-head completion)

- Current main: 748ed6296da3dbf443628ca6fb4638366d555fac; PR #42 targets main.
- PR #42 head f2e1318c69c25071179a88b5923aef2fb488dfa5 passed exact-head [Actions run #49489443965](https://github.com/wildblue/wbstreamingserver/actions/runs/49489443965).
- x86_64 job #152352208905, aarch64 job #152352208399 and Fedora 45 x86_64 job #152353313679 passed every step.
- Package artifacts 16855116726 (x86_64) and 16854574203 (aarch64) were uploaded; executable and diagnostics artifacts also exist. Package bundle sizes: 315,789 and 292,277 bytes.
- Fedora DNF dependency resolution and install/upgrade/downgrade/config-preservation/erase tests passed. Systemd unit syntax passed; service activation is not tested because the container has no systemd PID 1.
- Fedora RPM remains test-only pending GPL/runtime codec review. Ubuntu RPM tests use --nodeps only for mechanics. Only Ubuntu 24.04 DEBs are intended for release; aarch64 RPM and RHEL remain unqualified.
- PR #42 still needs review, ready-for-review transition and merge; after merge, verify exact-main CI. Do not publish a release or create a release tag without separate explicit owner authorization.
- Issues #29/#30 remain research/blocked; Issue #32 remains partial. No external coding agent is evidenced as having claimed a task.

## Handoff update — 2026-12-15 (package and recorder test milestones)

- **Current main:** `d9e404847a2810b7d800d1c5935e25fe155b4f23`. PR #42 merged as `9fff8d2131a98d53c4de59e885a9de499658b3cc`; final exact-head [run #49518223483](https://github.com/wildblue/wbstreamingserver/actions/runs/49518223483) passed x86_64, aarch64 and Fedora 45 x86_64. Post-merge main [run #49520078994](https://github.com/wildblue/wbstreamingserver/actions/runs/49520078994) also passed all three jobs.
- **Recorder input validation:** PR #43 merged as `d9e404847a2810b7d800d1c5935e25fe155b4f23`. Exact PR head `bdcf47845b0074df52866b4a5fe553537abac892` passed [run #49520266004](https://github.com/wildblue/wbstreamingserver/actions/runs/49520266004) on x86_64, aarch64 and Fedora 45 x86_64. It covers wrong-codec, oversized and empty packet rejection and drop accounting. The x86_64 CTest suite passed all eight tests.
- **Post-merge verification:** exact-main [run #49521452589](https://github.com/wildblue/wbstreamingserver/actions/runs/49521452589) was in progress at this handoff update. Check its exact commit and all jobs/steps before treating mainline validation as complete.
- **Issue #32 remains partial:** next work is bounded-queue saturation under deterministic worker backpressure, storage/mux failure handling, segment rotation and timestamp continuity, crash/partial recovery, raw-versus-processed frame fan-out, and hardware packet metadata. Preserve the architectural rule that disk I/O and enhancement never block the live streaming path. Do not make a flaky timing-only queue test; introduce a narrow deterministic test seam if necessary.
- **Packaging:** Issue #35 remains open. Fedora 45 native RPM lifecycle is CI-qualified, but RPM distribution remains test-only pending GPL/runtime codec review; aarch64 RPM and RHEL remain unqualified. Ubuntu 24.04 DEBs are the intended release package scope.
- **AI:** Issues #29/#30 remain research/blocked. No model weights/data are cleared for bundling; CPU reference and temporal stability tests plus actual A733 NPU runtime validation are still required.
- No release tag or GitHub Release was created. No physical camera, WFB-NG/RF, hardware encoder, A733 NPU or production management-security qualification is claimed.


## Handoff update — 2026-12-15 (recorder and transport test milestones)

- **Current main merge:** PR #49 merged as `d1043b75c2ba8bd72beabe92b0ac1d166e6fb9d6`. Post-merge main run #49527208342 was in progress at this handoff update; verify all jobs before marking complete.
- **Recorder output boundary:** PR #45 merged as `5771dad0c1bf4e15da40a05affa6793605b70054`; exact-head [run #49522569692](https://github.com/wildblue/wbstreamingserver/actions/runs/49522569692) passed x86_64, aarch64 and Fedora 45. The default FFmpeg muxer now sits behind worker-owned `IRecordingMuxer`; fake muxers deterministically test blocked writes and failures. Abort cleanup preserves `.partial` files rather than promoting incomplete recordings.
- **Recorder rotation/timestamps:** PR #46 merged as `dc075b8148c93b338c3008ff8459a661c2cbb436`, exact-head [run #49523490471](https://github.com/wildblue/wbstreamingserver/actions/runs/49523490471) passed all three jobs. PR #47 merged as `891eced18039b77da3392a61cc5c83a6256c8d35`, exact-head [run #49524354961](https://github.com/wildblue/wbstreamingserver/actions/runs/49524354961) passed all three jobs. Tests cover duration and size rotation at keyframes and non-monotonic timestamp aborts.
- **Recorder byte queue:** PR #48 merged as `56af2cc9a132d35ca849df9e44e49484138bfde7`, exact-head [run #49525207888](https://github.com/wildblue/wbstreamingserver/actions/runs/49525207888) passed all three jobs. Queue frame-count and byte-count caps are tested separately while the fake muxer is blocked.
- **Transport metrics:** PR #49 merged as `d1043b75c2ba8bd72beabe92b0ac1d166e6fb9d6`, exact-head [run #49526511225](https://github.com/wildblue/wbstreamingserver/actions/runs/49526511225) passed x86_64, aarch64 and Fedora 45. The impairment harness measures proxy residence latency, RFC 3550 jitter, throughput, recovered late packets and incomplete access units. CI values are local proxy measurements only; no physical RF, WFB-NG or end-to-end latency claim.
- **Remaining Issue #32:** real filesystem-full/permission/write failures, process interruption/recovery, raw/processed frame fan-out, long storage soak, hardware packet metadata and target-board validation. Keep disk I/O and enhancement off the live stream path.
- **Remaining Issue #16:** actual WFB-NG transport integration and physical network/target-device measurements.
- Post-merge main runs #49523317703, #49524262226, #49525076845 and #49526584834 passed x86_64, aarch64 and Fedora 45. No release tag or GitHub Release was created.


## Current design and parallel-work references

For new work, read [DESIGN_PRINCIPLES.md](DESIGN_PRINCIPLES.md), [FEATURE_WORK_PACKAGES.md](FEATURE_WORK_PACKAGES.md) and [FEATURE_WORK_PACKAGE_TEMPLATE.md](FEATURE_WORK_PACKAGE_TEMPLATE.md). These are the current canonical guides for responsibilities, narrow interfaces, explicit ownership, independent task boundaries and asynchronous CI.

The historical workstream snapshots below must not override live GitHub state or the current feature work-package model. Continue unrelated work while a task's exact-head CI is running; do not mark that task accepted until its own gates pass.


## Live handoff — 2026-12-16


- **Repository truth:** default branch `main` is `dbd8c76501bbe76028b5c66cd74bca8592ebc680`. Exact-main push [run #49616943652](https://github.com/wildblue/wbstreamingserver/actions/runs/49616943652) and scheduled [run #49656993326](https://github.com/wildblue/wbstreamingserver/actions/runs/49656993326) both passed x86_64, aarch64 and Fedora 45. Latest run's full job-step lists were inspected; compile, CTest, package metadata/lifecycle, CLI, H.264/H.265 RTP decode, RTP impairment, artifact uploads and cleanup all passed.
- **Release:** PR #31 merged as `ac6b2c0653fa2a14372359ea6823b7aa4b7c68c7`; exact-head run #48006909410 passed both architectures. Current GitHub release list is empty. Do not tag/publish without separate explicit authorization and green manual-main `v0.0.1` workflow. Fedora RPM is not a distributable product yet; aarch64 RPM/RHEL are unqualified.
- **AI:** PR #33 research merged as `748ed6296da3dbf443628ca6fb4638366d555fac`; issues #29/#30 remain open. No cleared model weights/data or CPU reference implementation exists. Official Zero-DCE/Zero-DCE++ need written commercial permission; Retinexformer checkpoint rights remain separate from MIT source; no A733 NPU claim without matching runtime and physical board tests.
- **Recording/frame ownership:** PR #58 merged as `a185058d14a3866da7cae67193825e94d2f5b0e0`; exact-head [run #49551234303](https://github.com/wildblue/wbstreamingserver/actions/runs/49551234303) passed x86_64/aarch64/Fedora 45. Immutable snapshot adapter copies bytes; raw/processed server fan-out and independent bounded consumer queues are implemented by PR #70; actual recorder sink integration and production storage qualification remain distinct work. Issue #32 remains open for real storage faults, process crash recovery, fan-out integration, soak and hardware packet metadata.
- **Stereo integration:** PR #90 merged as current main; exact-head run #49607153885 passed. PR #92 current head `18d6597ff8f5063ea864cfae2a5754ae6711e3b1` is not validated: only predecessor `2199d321173d5520d9f1d2a733dc1e38dbf04630` passed run #49616739568. Current PR is dirty against main, has no exact-head checks, no formal reviews. Reconcile/rebase before any merge, then run full exact-head matrix and review every changed file. No physical camera or synchronized exposure claim.
- **No external agent:** no connected desktop device is currently available and no external coding-agent claim is evidenced. Do not report parallel agent work as active.
- **Next priorities:** keep PR #92 unmerged until conflict and exact-head validation are resolved; independently continue #32 storage-fault/recovery work without overlapping the live frame/encoder interface. Keep live streaming isolated from disk I/O/enhancement. Preserve hardware and RF qualification gates.


### Correction: raw/processed frame fan-out is already implemented
The live GitHub history includes more Issue #32 work than the earlier handoff section stated:
- PR #53 CPU benchmark harness merged as `d5c2b74a58f4c51444ada6dd4c63888b32234bbd`, exact-head run #49531528665 passed. Synthetic identity adapter only; no real low-light model is implemented or selected.
- PR #62 bounded frame queue merged as `ac31fb941bb812be80e36f781cee01e1d446785b`, exact-head run #49566556963 passed.
- PR #70 combined raw/processed fan-out and generic consumer worker merged as `51a36b78e0fb360c00f1c15ae6f1483a2535de97`, exact-head run #49579129492 passed. Server publishes raw snapshot before in-place transforms and processed snapshot after transforms/before encode; each branch owns independent bounded consumer queues and drop budgets. Copies are shared within a branch; no subscribers means no snapshot copy. Copy and queue operations still run on the producer thread, so measure before enabling sinks at target resolutions/FPS.
- PR #72 fan-out benchmark metrics passed run #49581790892. PR #84 muxer open/finalize failure tests passed run #49602279534.

Issue #32 remains open, but do not describe raw/processed fan-out as unimplemented. The remaining gap is sink integration and production-grade storage/recovery validation: no raw/processed recording sink consumes these queues yet; actual ENOSPC/permission/write faults, process-crash recovery, slow-storage soak, and hardware-encoder packet metadata remain outstanding. The existing VideoRecorder records processed software-encoded H.264/H.265 packets.
