# Persistent engineering memory

This directory preserves durable project knowledge across ChatGPT sessions. It stores engineering conclusions, evidence, decisions, constraints and next actions—not private chain-of-thought or raw chat transcripts.

## Mandatory recovery
1. Read README.md, CURRENT_STATE.md, SESSION_HANDOFF.md and KNOWLEDGE.md.
2. Query live GitHub: default branch SHA, open PRs/issues and labels, branch heads, recent commits and exact-head Actions runs.
3. Reconcile this dated memory with live GitHub. Live code and workflow state are authoritative.
4. Check whether another session has claimed overlapping work before editing shared interfaces.
5. Update memory after material discoveries, decisions, PR/CI milestones, blockers and handoffs.

## Memory layers
- Long-term knowledge: architecture, invariants, verified discoveries, decisions and lessons.
- Working state: active task, branch/PR/head, CI state, blockers and next action.
- Evidence: exact commit/run references and scope; label facts, hypotheses and unknowns distinctly.
- History: preserve failed approaches and superseded decisions as history; do not silently erase them.

## Update protocol
Edit Markdown and canonical snapshot.json, then run `python3 tools/memory/build_snapshot.py`. Commit JSON, deterministic gzip and SHA-256 manifest together. Keep the memory concise and useful to a completely fresh session.

Never store secrets, credentials, personal data, hidden chain-of-thought or raw private chat transcripts.
## Recovery ref
`recovery/pre-memory-2026-12-15` preserves main at `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`, before PR #58 merged and before this memory implementation.
