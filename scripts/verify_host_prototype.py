#!/usr/bin/env python3
"""Build a fresh host-only prototype and collect deterministic scenario evidence."""
import csv
import hashlib
import io
import json
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCENARIOS = ("nominal", "timeout", "obstacle", "replay")

def run(args, capture=False):
    print("+", " ".join(map(str,args)), flush=True)
    return subprocess.run(list(map(str,args)),cwd=ROOT,check=True,
                          stdout=subprocess.PIPE if capture else None).stdout

def validate(data, scenario):
    rows = list(csv.DictReader(io.StringIO(data.decode("utf-8"))))
    if not rows or any(None in r or None in r.values() for r in rows):
        raise ValueError("Malformed CSV")
    for i,r in enumerate(rows):
        if r["schema_version"] != "2" or r["event_index"] != str(i) or r["dropped_total"] != "0":
            raise ValueError("Invalid trace metadata")
    confirmed = [r for r in rows if r["confirmed"] == "1"]
    if [r["motor"] for r in confirmed] != ["1","2","3","4"]:
        raise ValueError("Expected four motor confirmations")
    if any(r["pre_status"] != "0" or r["post_status"] != "0" or r["inhibit"] != "0" for r in confirmed):
        raise ValueError("Missing successful operation evidence")
    stops = [r for r in rows if r["stop_attempted"]]
    if scenario == "nominal":
        if stops or any(r["stopped"] != "0" for r in rows):
            raise ValueError("Unexpected nominal stop")
    else:
        expected = {"timeout":("3","10","11"),"obstacle":("2","1",""),"replay":("1","1","9")}
        kind,tick,result = expected[scenario]
        if len(stops) != 1:
            raise ValueError("Expected one stop transition")
        r=stops[0]
        if (r["kind"],r["tick"],r["scheduler"]) != (kind,tick,result) or r["stop_attempted"] != "4":
            raise ValueError("Wrong stop event")
        if any(r["stop_slot_"+str(i)] != "0" for i in range(4)):
            raise ValueError("Disable operation failed")
        if rows[-1]["scheduler"] != "6" or rows[-1]["stopped"] != "1":
            raise ValueError("Restart was not rejected")
    return len(rows)

def main():
    if run(["git","status","--porcelain","--untracked-files=no"],True).strip():
        raise RuntimeError("Tracked source must be clean")
    head=run(["git","rev-parse","HEAD"],True).decode().strip()
    base=ROOT/"build"
    base.mkdir(exist_ok=True)
    out=pathlib.Path(tempfile.mkdtemp(prefix="phase24-host-",dir=base))
    build=out/"compile"
    run(["cmake","-S",ROOT,"-B",build,"-DCMAKE_BUILD_TYPE=Debug","-DBUILD_TESTING=ON"])
    run(["cmake","--build",build,"--parallel"])
    run(["ctest","--test-dir",build,"--output-on-failure"])
    run(["python3","-m","unittest","discover","-s","tests","-p","test_motion_model.py"])
    manifest={"source_commit":head,"schema_version":2,"scenarios":{}}
    for scenario in SCENARIOS:
        first=run([build/"system_scenario_runner",scenario],True)
        second=run([build/"system_scenario_runner",scenario],True)
        if first != second:
            raise RuntimeError("Non-deterministic scenario: "+scenario)
        count=validate(first,scenario)
        (out/(scenario+".csv")).write_bytes(first)
        manifest["scenarios"][scenario]={"rows":count,"sha256":hashlib.sha256(first).hexdigest()}
    if run(["git","rev-parse","HEAD"],True).decode().strip()!=head or run(
            ["git","status","--porcelain","--untracked-files=no"],True).strip():
        raise RuntimeError("Source changed during verification")
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2,sort_keys=True)+"\n")
    print(json.dumps(manifest,indent=2,sort_keys=True))
    run(["python3",ROOT/"pc_tools/inspect_evidence.py",out])
    run(["python3",ROOT/"pc_tools/offline_report.py",out])
    print("HOST_EVIDENCE_PASS",out)

if __name__=="__main__":
    main()
