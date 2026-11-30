"""Strict offline logical configuration reader. No hardware or command dispatch."""
import json
import math
from pathlib import Path

def integer(value, maximum):
    return type(value) is int and 1 <= value <= maximum

def keys(obj, expected):
    if not isinstance(obj, dict) or set(obj) != set(expected.split()):
        raise ValueError("Unexpected configuration fields")

def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("Duplicate JSON key: " + key)
        result[key] = value
    return result

def load(path):
    return validate(json.loads(Path(path).read_text(), object_pairs_hook=unique_object))

def validate(c):
    keys(c, "schema_version scope policy motors sensors")
    if type(c["schema_version"]) is not int or c["schema_version"] != 1 or c["scope"] != "simulation" or c["policy"] not in ("Group","Independent"):
        raise ValueError("Unsupported configuration")
    for group in ("motors","sensors"):
        if not isinstance(c[group],list) or not 1 <= len(c[group]) <= 8:
            raise ValueError("Invalid count")
    ids, resources, sources = set(), set(), set()
    for m in c["motors"]:
        keys(m,"motor controller channel source epoch max_age")
        if not all(integer(m[k],255) for k in ("motor","controller","channel")) or not integer(m["source"],65535) or not all(integer(m[k],2**64-1) for k in ("epoch","max_age")):
            raise ValueError("Invalid motor binding")
        resource=(m["controller"],m["channel"])
        if m["motor"] in ids or resource in resources:
            raise ValueError("Duplicate motor or channel")
        ids.add(m["motor"]);resources.add(resource)
    for s in c["sensors"]:
        keys(s,"source kind frame unit max_age minimum_clearance_m")
        if not all(integer(s[k],65535) for k in ("source","frame")) or not integer(s["max_age"],2**64-1):
            raise ValueError("Invalid sensor binding")
        if s["source"] in sources:
            raise ValueError("Duplicate sensor")
        sources.add(s["source"])
        v=s["minimum_clearance_m"]
        if type(v) not in (int,float) or not -3.4e38 <= v <= 3.4e38 or not math.isfinite(v):
            raise ValueError("Invalid sensor value")
        if not ((s["kind"] in ("Camera","Lidar") and s["unit"]=="Metres" and v>=1.17549435e-38) or (s["kind"]=="Legacy" and s["unit"]=="Boolean" and v==0)):
            raise ValueError("Invalid sensor metadata")
    return c
