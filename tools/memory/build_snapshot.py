#!/usr/bin/env python3
"""Build deterministic gzip and SHA-256 manifest from .memory/snapshot.json."""
import gzip
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / ".memory" / "snapshot.json"
OUTPUT = ROOT / ".memory" / "snapshots" / "latest.json.gz"
MANIFEST = ROOT / ".memory" / "snapshots" / "latest.json.gz.sha256"

def main():
    data = json.loads(SOURCE.read_text(encoding="utf-8"))
    if data.get("schema_version") != 1:
        raise SystemExit("Unsupported memory snapshot schema_version")
    canonical = json.dumps(data, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    compressed = gzip.compress(canonical, compresslevel=9, mtime=0)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_bytes(compressed)
    digest = hashlib.sha256(compressed).hexdigest()
    MANIFEST.write_text(f"{digest}  {OUTPUT.name}\n", encoding="ascii")
    print(f"Wrote {OUTPUT.relative_to(ROOT)} ({len(compressed)} bytes), sha256={digest}")

if __name__ == "__main__":
    main()
