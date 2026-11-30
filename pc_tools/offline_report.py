#!/usr/bin/env python3
"""Generate a static offline HTML report. No controls or network resources."""
import argparse
import html
import json
from pathlib import Path
from inspect_evidence import inspect
from configuration import load
from qualification import inspect_register

def render(summary, config, qualification):
    esc=lambda v:html.escape(str(v),quote=True)
    rows=[]
    for name,s in summary["scenarios"].items():
        outcomes="; ".join("tick %s: %s attempts, results %s"%(x["tick"],x["attempted"],", ".join(v for v in x["results"] if v)) for x in s["stop_attempts"])
        rows.append("<tr>"+"".join("<td>"+esc(v)+"</td>" for v in (name,s["events"],s["confirmed_commands"],s["stopped"],outcomes or "None"))+"</tr>")
    requirements="".join("<li>"+esc(r["id"]+": "+r["title"])+"</li>" for r in qualification["open_requirements"])
    return """<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Motor controller offline evidence</title><style>body{font:16px system-ui;max-width:1000px;margin:40px auto;padding:0 20px;color:#182433;background:#fafafa}table{border-collapse:collapse;width:100%}td,th{padding:10px;border-bottom:1px solid #ccc;text-align:left}h1{font-size:28px}.hold{color:#8b3600}code{overflow-wrap:anywhere}</style><h1>Industrial motor controller — offline evidence</h1><p class="hold"><strong>G1 HOLD — no hardware authorization</strong></p><p>Source: <code>"""+esc(summary["source_commit"])+"""</code></p><p>Simulation configuration: """+esc(len(config["motors"]))+" logical motors, "+esc(len(config["sensors"]))+""" required sensors. Configuration fixture is not proof of the recorded scenario topology.</p><h2>Recorded simulation outcomes</h2><table><thead><tr><th>Scenario</th><th>Events</th><th>Confirmed commands</th><th>Stopped</th><th>Disable attempts</th></tr></thead><tbody>"""+ "".join(rows)+"""</tbody></table><h2>Open hardware qualification requirements</h2><ul>"""+requirements+"""</ul><p>Mock results are not electrical measurements. Manifest hashes detect inconsistency, not authenticity.</p></html>"""

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("evidence",type=Path)
    p.add_argument("--config",type=Path,default=Path(__file__).with_name("example_simulation.json"))
    args=p.parse_args()
    output=args.evidence/"offline_report.html"
    output.write_text(render(inspect(args.evidence),load(args.config),inspect_register()),encoding="utf-8")
    print("OFFLINE_REPORT",output)
if __name__=="__main__":
    main()
