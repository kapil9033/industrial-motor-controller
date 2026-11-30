import csv
import hashlib
import io
import json
import pathlib
import sys
import tempfile
import unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"pc_tools"))
from inspect_evidence import inspect, SCENARIOS
from protocol_codec import encode_command, decode_command

class OfflineTests(unittest.TestCase):
    def test_command(self):
        c=dict(motor=1,controller=2,channel=3,source=10,epoch=1,sequence=1,issued=0,enable=1,duty_permille=400)
        b=encode_command(2,**c)
        self.assertEqual(len(b),40)
        self.assertEqual(decode_command(b,2)["duty_permille"],400)
        with self.assertRaises(ValueError):
            decode_command(b,1)
        c["enable"]=0
        with self.assertRaises(ValueError):
            encode_command(2,**c)
    def test_evidence(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp)
            fields=["schema_version","event_index","dropped_total","confirmed","stopped","stop_attempted"]
            stream=io.StringIO()
            writer=csv.DictWriter(stream,fieldnames=fields)
            writer.writeheader()
            writer.writerow(dict(schema_version=2,event_index=0,dropped_total=0,confirmed=0,stopped=0,stop_attempted=""))
            raw=stream.getvalue().encode()
            manifest={"schema_version":2,"source_commit":"fixture","scenarios":{}}
            for name in SCENARIOS:
                (root/(name+".csv")).write_bytes(raw)
                manifest["scenarios"][name]={"rows":1,"sha256":hashlib.sha256(raw).hexdigest()}
            (root/"manifest.json").write_text(json.dumps(manifest))
            self.assertEqual(inspect(root)["scenarios"]["nominal"]["events"],1)
            (root/"nominal.csv").write_bytes(raw+b"x")
            with self.assertRaises(ValueError):
                inspect(root)
if __name__=="__main__":
    unittest.main()
