#!/usr/bin/env python3
"""Read-only local CSV evidence inspection; never connects to hardware."""
import argparse
import csv
import hashlib
import io
import json
import pathlib

SCENARIOS=("nominal","timeout","obstacle","replay")
def inspect(directory):
    root=pathlib.Path(directory)
    manifest=json.loads((root/"manifest.json").read_text())
    if manifest["schema_version"]!=2 or set(manifest["scenarios"])!=set(SCENARIOS):
        raise ValueError("Unsupported evidence manifest")
    result={"source_commit":manifest["source_commit"],"scope":"simulation only","scenarios":{}}
    for name in SCENARIOS:
        raw=(root/(name+".csv")).read_bytes()
        meta=manifest["scenarios"][name]
        if hashlib.sha256(raw).hexdigest()!=meta["sha256"]:
            raise ValueError("Hash mismatch: "+name)
        rows=list(csv.DictReader(io.StringIO(raw.decode("utf-8"))))
        if not rows or len(rows)!=meta["rows"]:
            raise ValueError("Row count mismatch: "+name)
        for i,r in enumerate(rows):
            if None in r or None in r.values() or r["schema_version"]!="2" or r["event_index"]!=str(i) or r["dropped_total"]!="0":
                raise ValueError("Incomplete trace: "+name)
        stops=[r for r in rows if r["stop_attempted"]]
        result["scenarios"][name]={"events":len(rows),
            "confirmed_commands":sum(r["confirmed"]=="1" for r in rows),
            "stopped":rows[-1]["stopped"]=="1",
            "stop_attempts":[{"tick":int(r["tick"]),"attempted":int(r["stop_attempted"]),
                "results":[r["stop_slot_"+str(i)] for i in range(8)]} for r in stops]}
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("directory",type=pathlib.Path)
    args=p.parse_args()
    print(json.dumps(inspect(args.directory),indent=2,sort_keys=True))
if __name__=="__main__":
    main()
