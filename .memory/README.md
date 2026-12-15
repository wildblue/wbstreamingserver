# Persistent engineering memory

This directory preserves assistant-authored engineering knowledge across sessions: architecture, verified conclusions, evidence, technical decisions, constraints and next actions. It is not the user's personal history.

## Mandatory recovery
1. Read README.md, CURRENT_STATE.md, SESSION_HANDOFF.md and KNOWLEDGE.md.
2. Read the separate top-level `USER_HISTORY.md` only for user-designated history relevant to the task. Do not copy its entries into this engineering memory.
3. Query live GitHub: default branch SHA, open PRs/issues and labels, branch heads, recent commits and exact-head Actions runs.
4. Reconcile this dated memory with live GitHub. Live code and workflow state are authoritative.
5. Check whether another session has claimed overlapping work before editing shared interfaces.
6. Update engineering memory after material discoveries, decisions, PR/CI milestones, blockers and handoffs.

## User history boundary
- `USER_HISTORY.md` is the user's independent, append-only historical record and is intentionally outside `.memory/`.
- Archive there only when the user explicitly says `Preserve this in LTM` or gives an unmistakable equivalent instruction.
- Follow the rules in `USER_HISTORY.md`; preserve the user's meaning faithfully and keep assistant analysis separate.
- The repository is public. Never archive credentials, secrets, private personal data or sensitive information. If content is not safe for this public repository, explain that and ask for a private destination.
- If the intended content is ambiguous, ask one concise clarification. Normal discussion is not archival permission.

## Memory layers
- Long-term knowledge: architecture, invariants, verified discoveries, decisions and lessons.
- Working state: active task, branch/PR/head, CI state, blockers and next action.
- Evidence: exact commit/run references and scope; label facts, hypotheses and unknowns distinctly.
- Engineering history: preserve failed approaches and superseded technical decisions as history; do not silently erase them.

## Update protocol
Edit Markdown and canonical snapshot.json, then run `python3 tools/memory/build_snapshot.py`. Commit JSON, deterministic gzip and SHA-256 manifest together. Keep the memory concise and useful to a completely fresh session.

Never store secrets, credentials, personal data, hidden chain-of-thought or raw private chat transcripts.

## Recovery refs
- `recovery/pre-memory-2026-12-15` preserves main at `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`, before PR #58 merged and before this memory implementation.
- `recovery/pre-memory-implementation-2026-12-15` preserves main at `a185058d14a3866da7cae67193825e94d2f5b0e0`, after PR #58 and immediately before memory implementation.
