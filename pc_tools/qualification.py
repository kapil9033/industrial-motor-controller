"""Read-only qualification summary. Never grants hardware authorization."""
import json
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
def inspect_register(path=ROOT/"hardware/prototypes/v0_1/qualification_register.json"):
    data=json.loads(Path(path).read_text())
    rows=data["requirements"]
    expected={"G1-%02d"%i for i in range(1,9)}
    if data["gate"]!="HOLD" or len(rows)!=8 or {r["id"] for r in rows}!=expected:
        raise ValueError("Unexpected qualification register")
    if any(r["status"]!="open" or not r["title"] for r in rows):
        raise ValueError("Register requires qualified review; no automatic closure")
    return {"gate":"HOLD","hardware_authorized":False,"open_requirements":rows}
