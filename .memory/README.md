# Persistent engineering memory

This directory preserves durable project knowledge across ChatGPT sessions. It stores engineering conclusions, evidence, decisions, constraints and next actions—not private chain-of-thought or raw chat transcripts.

## Mandatory recovery
1. Read README.md, CURRENT_STATE.md, SESSION_HANDOFF.md, KNOWLEDGE.md and USER_ARCHIVE_INDEX.md.
2. Query live GitHub: default branch SHA, open PRs/issues and labels, branch heads, recent commits and exact-head Actions runs.
3. Reconcile this dated memory with live GitHub. Live code and workflow state are authoritative.
4. Check whether another session has claimed overlapping work before editing shared interfaces.
5. Update memory after material discoveries, decisions, PR/CI milestones, blockers and handoffs.

## User-directed archival
- When the user says `Preserve this in LTM` (or an unmistakable equivalent), treat the immediately preceding user-provided information as an explicit archival request.
- Follow `.memory/user_archive/README.md`: create an append-only, dated entry, update the index, preserve the user's meaning, classify it and verify the commit. Do not silently rewrite an original entry; corrections and superseding notes are new entries linked to the earlier one.
- The repository is public. Never archive credentials, secrets, private personal data or sensitive information. If content is not safe for this public repository, explain that and ask for a private destination rather than committing it.
- If the intended content is ambiguous, ask one concise clarification before archiving. A normal conversation or discussion is not itself permission to archive.

## Memory layers
- Long-term knowledge: architecture, invariants, verified discoveries, decisions and lessons.
- Working state: active task, branch/PR/head, CI state, blockers and next action.
- Evidence: exact commit/run references and scope; label facts, hypotheses and unknowns distinctly.
- History: preserve failed approaches and superseded decisions as history; do not silently erase them.

## Update protocol
Edit Markdown and canonical snapshot.json, then run `python3 tools/memory/build_snapshot.py`. Commit JSON, deterministic gzip and SHA-256 manifest together. Keep the memory concise and useful to a completely fresh session.

Never store secrets, credentials, personal data, hidden chain-of-thought or raw private chat transcripts.
## Recovery refs
- `recovery/pre-memory-2026-12-15` preserves main at `b7ec5a7dc97613fe0e80fc2762b52ba6560b71d2`, before PR #58 merged and before this memory implementation.
- `recovery/pre-memory-implementation-2026-12-15` preserves main at `a185058d14a3866da7cae67193825e94d2f5b0e0`, after PR #58 and immediately before memory implementation.
