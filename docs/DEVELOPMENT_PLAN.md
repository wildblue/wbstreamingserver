# Development plan — coming four weeks

**Planning start:** 2026-12-07  
**Planning horizon:** four weeks; sequence is a working plan, not a promise of dates or feature completion.  
**North star:** a receiver demonstrably decodes live frames from this server.

## Workstream overview

| Workstream | Branch | Can run in parallel? | Output |
|---|---|---|---|
| A. End-to-end UDP proof | feature/udp-e2e-validation | Complete; PR #2 | Actual server → FFmpeg encode → UDP → receiver decode on x86_64 and aarch64 |
| B. Capture hardening | feature/v4l2-capture-hardening | PR #3 open | V4L2 buffer safety and capability handling |
| C. Transport research | spike/wfbng-transport | Yes; research/prototype isolated | WFB-ng compatibility report, receiver/transmitter requirements, licensing/dependency review |
| D. Encoder interface research | spike/encoder-contract | Yes; avoid edits to active encoder path until contract agreed | Minimal encoder contract and hardware backend feasibility matrix |
| E. Documentation and CI | docs/project-overhaul | Core docs complete; maintain continuously | Truthful user guide, agent handoff, status ledger, CI lanes, blocker register |

## Week 1 — 7–13 December: prove a video path

**Priority:** A, with B and documentation in parallel.

**Progress update (7 December):** The synthetic/sample-source path is verified on native x86_64 and aarch64 CI runners. PR #3 hardens V4L2 buffer handling. The active branch `feature/v4l2-format-support` now implements single-planar format negotiation and conversion for common camera formats, with camera-independent tests; CI and physical-camera validation are still pending.

- Add deterministic synthetic video source suitable for CI.
- Add an integration test that launches the server, receives UDP, and decodes at least one frame with FFmpeg.
- Ensure stream startup, encoder failure, send failure, and shutdown are observable.
- Verify UDP packetization/MTU assumptions. If current whole-frame splitting is not receiver-safe, fix the packet format or use a proper elementary stream over a tested transport.
- Update CI with FFmpeg CLI and a separate integration-test job.
- Continue V4L2 review in a separate branch; do not block synthetic-source test work.
- Deliverable: repeatable CI evidence that the server actually emits decodable video.

**Exit gate:** receiver decodes frames from a clean CI run. A successful compile alone does not pass.

## Week 2 — 14–20 December: make capture and UDP reliable

- Complete and pass the camera-independent V4L2 pixel-conversion tests.
- Validate real V4L2 capture on at least one Linux device.
- Add capture timeouts, clean shutdown, and reconnect behavior.
- Add packet-loss/receiver timeout tests and document practical UDP limitations.\n- Resolve the Critical web-management security blocker before any production deployment.
- Produce a simple human setup guide with known-good sender and receiver commands.
- Decide whether raw elementary-stream UDP is an acceptable interim transport or whether a framed/RTP-style transport is needed.

**Exit gate:** synthetic and physical-camera tests pass, with logs and measured frame rate.

## Week 3 — 21–27 December: protocol and encoder foundations

- WFB-ng work remains a separate spike until interoperability requirements are understood.
- Prototype a transport adapter only after a standard receiver/transmitter compatibility test is defined.
- Define a minimal encoder interface and FFmpeg software reference implementation.
- Build a hardware support matrix by SoC, kernel, vendor API, codec, pixel formats, and licensing.
- Research board-specific media stacks independently; do not add false auto-detected support.

**Exit gate:** documented protocol decision and encoder contract; any prototype clearly labelled experimental.

## Week 4 — 28 December–3 January: stability and first hardware target

- Run sustained streaming, CPU/memory, restart, and network impairment tests.
- Select one physical target board and camera for first supported-hardware validation.
- Implement only the first hardware backend whose API, SDK, and test hardware are actually available.
- Measure capture-to-encode and encode-to-send latency; do not publish end-to-end latency until receiver-side timing is available.
- Prepare release-readiness checklist and unresolved-risk list.

**Exit gate:** one board/camera configuration documented with repeatable setup and test evidence, or a clear blocker report.

## Parallel execution rules

- Each stream gets its own branch and file ownership.
- Merge small interface proposals before dependent implementation branches are created.
- Do not have two agents edit server.cpp, encoder interfaces, or transport packet formats concurrently.
- Let independent branch builds finish; avoid cancel/restart churn.
- Run quick compile checks for small changes and full integration CI for integration points.
- The integration branch is the only place where cross-workstream behavior is proven.
- If a CI run is active, other agents should work on isolated source review, test cases, documentation, or research rather than pushing unrelated commits to the same branch.

## Priority order

1. Decodable end-to-end video.
2. Reliable physical camera capture.
3. A documented, interoperable transport.
4. Measured performance and stability.
5. Hardware acceleration for one proven target.
6. Optional web/detection/recording features after the core is dependable.
