# Current repository state — 2026-12-15

Repository: https://github.com/wildblue/wbstreamingserver  
Default branch: `main`  
Main at memory-work start: `a185058d14a3866da7cae67193825e94d2f5b0e0`  
Memory branch: `feat/persistent-engineering-memory`  
Recovery branch: `recovery/pre-memory-2026-12-15` → `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`

## Recent merges
- PR #56 → `90c3fe02b06010cfe4c6f0ab67dfdcbef9a631c7`: expanded agent governance and workflow authority with explicit safety boundaries.
- PR #57 → `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`: recorder test now tolerates legitimate nonblocking try-lock drops while checking health/output.
- PR #58 → `a185058d14a3866da7cae67193825e94d2f5b0e0`: immutable owned frame snapshot adapter, regression test and CI build-target registration. Exact PR head `46d79805c75bc4fabe244bd7188a5cb632432652`; [run #49551234303](https://github.com/wildblue/wbstreamingserver/actions/runs/49551234303) passed x86_64, aarch64 and Fedora 45 x86_64.

## Active focus
Issue [#32](https://github.com/wildblue/wbstreamingserver/issues/32): timestamped recording and raw/enhanced frame fan-out. Next: inspect the live capture/processing thread and insert the immutable snapshot before mutable transforms; test that the snapshot stays unchanged while the working frame mutates. Then design bounded independent consumer branches. Recording, analytics and AI must never stall live transmission.

## Important limits
PR #58's FrameSnapshot copies pixels; it is not zero-copy and does not provide capture integration, fan-out, queueing or raw/processed recording. Current proven transport is ordinary RTP/UDP, not WFB-NG interoperability. No named physical camera/board qualification or A733 NPU deployment is established. Recorder storage fault injection, long soak, crash recovery and raw/processed fan-out remain incomplete. Management listener stays localhost-only pending security work. Fedora 45 x86_64 RPM qualification is scoped; aarch64 RPM and RHEL remain unqualified.

Open issue snapshot: #16, #17, #18, #19, #20, #21, #29, #30, #32, #35. Refresh live state before acting. Follow `docs/GOVERNANCE.md`; `uncertain` issues remain owner-controlled.
