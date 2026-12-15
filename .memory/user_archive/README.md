# User-directed long-term memory

This archive is separate from assistant-authored engineering notes. It exists so the user can explicitly choose which of their statements, requirements, discoveries, preferences or decisions should survive future sessions.

## Trigger

When the user says **"Preserve this in LTM"**, **"save this to long-term memory"**, or an unmistakable equivalent, archive the information they just supplied or clearly referenced. Ordinary conversation is not an archival instruction.

## Procedure

1. Identify the exact user-provided information intended for preservation. If the referent is unclear, ask one short clarification.
2. Preserve the user's meaning and important wording. Do not embellish, infer additional facts or turn a tentative idea into a settled decision.
3. Create a new append-only Markdown entry at `entries/YYYY-MM-DD-NNN-short-topic.md`.
4. Include a stable ID, date, type, status (current, tentative, superseded, or corrected), source context, the preserved statement in faithful form, and any clarification needed for future sessions.
5. Add a row to `.memory/USER_ARCHIVE_INDEX.md` with a relative link.
6. Verify both files and the resulting commit. Report the entry ID, path and commit to the user.
7. Do not edit or delete old entries to hide history. Corrections and superseding decisions are new entries that link to the earlier entry.

## Public-repository safety

The repository is public. Archived content is visible to anyone. Never commit passwords, tokens, private keys, credentials, personal contact details, private personal data, or sensitive information. If the requested content is unsuitable for a public repository, explain the limitation and ask for a private destination. Do not assume that saying "LTM" overrides this protection.

## Classification

Use a small, explicit type vocabulary: `requirement`, `decision`, `discovery`, `preference`, `constraint`, `correction`, `idea`, or `other`.

Keep user-authored material clearly separate from assistant analysis. If analysis is useful, put it in a separately labelled section and never present it as the user's own statement.

## Session recovery

Every new session must read `.memory/USER_ARCHIVE_INDEX.md` and relevant linked entries before making decisions that may depend on user-designated long-term information. The archive index is an entry point, not a substitute for checking current repository state.
