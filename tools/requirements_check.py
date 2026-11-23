#!/usr/bin/env python3
"""Small offline requirements hygiene check, not a full traceability system."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
text = (ROOT / "docs/requirements.md").read_text(encoding="utf-8")
ids = re.findall(r"\|\s*(SYS-REQ-\d+)\s*\|", text)
if not ids or len(ids) != len(set(ids)):
    raise SystemExit("Requirements IDs missing or duplicated")
print(f"Requirements hygiene PASS: {len(ids)} unique system IDs")
# TODO: Validate owner, verification method, linked design and test IDs in structured YAML.
