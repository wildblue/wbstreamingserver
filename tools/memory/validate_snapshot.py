#!/usr/bin/env python3
"""Validate the canonical engineering-memory JSON and its deterministic gzip snapshot."""
import gzip
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / ".memory" / "snapshot.json"
ARCHIVE = ROOT / ".memory" / "snapshots" / "latest.json.gz"
MANIFEST = ROOT / ".memory" / "snapshots" / "latest.json.gz.sha256"
REQUIRED = {
    "schema_version", "project", "repository", "captured_at", "default_branch",
    "main_commit_before_memory_pr", "recovery_ref", "merged_work", "active_work",
    "open_issues", "invariants", "limitations", "recovery",
}

def main():
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    missing = REQUIRED - data.keys()
    if missing:
        raise SystemExit(f"Snapshot missing required keys: {sorted(missing)}")
    if data["schema_version"] != 1:
        raise SystemExit("Unsupported snapshot schema version")
    canonical = json.dumps(data, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    compressed = ARCHIVE.read_bytes()
    decoded = gzip.decompress(compressed)
    if decoded != canonical:
        raise SystemExit("Gzip payload does not match canonical snapshot.json")
    expected = hashlib.sha256(compressed).hexdigest()
    manifest = MANIFEST.read_text(encoding="ascii").strip().split()
    if len(manifest) != 2 or manifest[0] != expected or manifest[1] != ARCHIVE.name:
        raise SystemExit("Gzip SHA-256 manifest mismatch")
    deterministic = gzip.compress(canonical, compresslevel=9, mtime=0)
    if deterministic != compressed:
        raise SystemExit("Gzip archive is not the deterministic build of snapshot.json")
    print(f"Memory snapshot valid: {len(compressed)} bytes, sha256={expected}")

if __name__ == "__main__":
    main()
