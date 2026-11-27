"""Host-only checks: no real motor communication."""
import unittest
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "commissioning_tool"))
from motion_model import MotionModel

class MotionTests(unittest.TestCase):
    def test_bounded_speed(self):
        m=MotionModel()
        self.assertFalse(m.command_speed(501))
        self.assertFalse(m.command_speed(-501))
        self.assertEqual(m.target_rpm,0)
    def test_ramp_and_stop(self):
        m=MotionModel()
        self.assertTrue(m.command_speed(100))
        m.step(0.1)
        self.assertAlmostEqual(m.actual_rpm,15)
        m.stop()
        m.step(0.1)
        self.assertAlmostEqual(m.actual_rpm,0)
        self.assertEqual(m.state,"STOPPED")
    def test_reverse_requires_stop(self):
        m=MotionModel()
        self.assertTrue(m.command_speed(100))
        m.step(0.1)
        self.assertFalse(m.command_speed(-100))
        m.stop()
        m.step(0.1)
        self.assertTrue(m.command_speed(-100))
    def test_fault_latched_until_stationary(self):
        m=MotionModel()
        m.command_speed(100)
        m.step(0.1)
        m.trip()
        self.assertFalse(m.clear_fault())
        self.assertFalse(m.command_speed(50))
        m.step(0.1)
        self.assertTrue(m.clear_fault())
        self.assertEqual(m.state,"STOPPED")
    def test_reject_invalid_timestep(self):
        with self.assertRaises(ValueError):
            MotionModel().step(0)

if __name__=="__main__":
    unittest.main()
