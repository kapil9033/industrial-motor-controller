import copy
import pathlib
import sys
import tempfile
import unittest
import json
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"pc_tools"))
from configuration import load,validate
from qualification import inspect_register
from offline_report import render
ROOT=pathlib.Path(__file__).resolve().parents[1]

class ReleaseTests(unittest.TestCase):
    def setUp(self):
        self.c=load(ROOT/"pc_tools/example_simulation.json")
    def test_config(self):
        self.assertEqual(len(self.c["motors"]),4)
        for key,value in (("motor",True),("source",65536),("epoch",0),("max_age",0)):
            c=copy.deepcopy(self.c);c["motors"][0][key]=value
            with self.assertRaises(ValueError):validate(c)
        c=copy.deepcopy(self.c);c["motors"][1]=c["motors"][0]
        with self.assertRaises(ValueError):validate(c)
        c=copy.deepcopy(self.c);c["sensors"][0]["minimum_clearance_m"]=float("nan")
        with self.assertRaises(ValueError):validate(c)
    def test_duplicate_json(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)/"config.json";p.write_text('{"scope":"simulation","scope":"hardware"}')
            with self.assertRaises(ValueError):load(p)
    def test_hold(self):
        q=inspect_register()
        self.assertFalse(q["hardware_authorized"])
        self.assertEqual(len(q["open_requirements"]),8)
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)/"register.json"
            data=json.loads((ROOT/"hardware/prototypes/v0_1/qualification_register.json").read_text())
            data["gate"]="PASS";p.write_text(json.dumps(data))
            with self.assertRaises(ValueError):inspect_register(p)
    def test_report(self):
        summary={"source_commit":"<script>","scenarios":{"nominal":{"events":7,"confirmed_commands":4,"stopped":False,"stop_attempts":[]}}}
        page=render(summary,self.c,inspect_register())
        self.assertIn("G1 HOLD",page)
        self.assertIn("&lt;script&gt;",page)
        self.assertNotIn("<script>",page)
        self.assertNotIn("<button",page)
if __name__=="__main__":
    unittest.main()
