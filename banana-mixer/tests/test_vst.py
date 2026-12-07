import pathlib
import sys
import tempfile
import unittest

import numpy as np
import pedalboard

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer import vst  # noqa: E402
from mixer.dsp import Mixer  # noqa: E402
from mixer.server import apply_strip_vst, export_settings, import_settings  # noqa: E402

FS = 48000


class Broken:
    def __call__(self, *a, **k):
        raise RuntimeError("boom")


class VstTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.NamedTemporaryFile(suffix=".vst3", delete=False)
        self.tmp.close()
        self.path = self.tmp.name
        self.orig_loader = vst.loader
        # No real VST3 in the sandbox: a built-in effect stands in for the loaded plugin
        vst.loader = lambda p: pedalboard.Gain(gain_db=-6)

    def tearDown(self):
        vst.loader = self.orig_loader
        pathlib.Path(self.path).unlink()

    def test_rejects_wrong_suffix_and_missing_file(self):
        with self.assertRaises(ValueError):
            vst.add([], self.path.replace(".vst3", ".txt"))
        with self.assertRaises(ValueError):
            vst.add([], "/nope/missing.vst3")

    def test_enabled_slot_processes_audio(self):
        slots = vst.add([], self.path)
        x = np.ones(256)
        y = vst.run(slots, x, FS)
        self.assertAlmostEqual(float(y[-1]), 10 ** (-6 / 20), places=2)

    def test_disabled_slot_is_bypassed(self):
        slots = vst.add([], self.path)
        slots[0]["on"] = False
        np.testing.assert_allclose(vst.run(slots, np.ones(256), FS), np.ones(256))

    def test_broken_plugin_is_switched_off_and_audio_continues(self):
        slots = vst.add([], self.path)
        slots[0]["plugin"] = Broken()
        y = vst.run(slots, np.ones(256), FS)
        self.assertFalse(slots[0]["on"])
        self.assertIn("boom", slots[0]["error"])
        np.testing.assert_allclose(y, np.ones(256))

    def test_strip_runs_slot_and_state_reports_it(self):
        m = Mixer(FS, 1)
        apply_strip_vst(m, 0, {"action": "add", "path": self.path})
        m.strips[0].set_eq(0, 0.0)
        m.process(np.ones((256, 1), dtype=np.float32))
        st = m.state()["strips"][0]["vst"]
        self.assertEqual(len(st), 1)
        self.assertEqual(st[0]["name"], pathlib.Path(self.path).stem)

    def test_toggle_remove_and_bad_action(self):
        m = Mixer(FS, 1)
        apply_strip_vst(m, 0, {"action": "add", "path": self.path})
        apply_strip_vst(m, 0, {"action": "toggle", "slot": 0, "on": False})
        self.assertFalse(m.strips[0].vst[0]["on"])
        apply_strip_vst(m, 0, {"action": "remove", "slot": 0})
        self.assertEqual(m.strips[0].vst, [])
        with self.assertRaises(ValueError):
            apply_strip_vst(m, 0, {"action": "explode"})

    def test_preset_roundtrip_skips_missing_plugin(self):
        m = Mixer(FS, 1)
        apply_strip_vst(m, 0, {"action": "add", "path": self.path})
        d = export_settings(m)
        d["strips"][0]["vst"].append({"path": "/gone/x.vst3", "on": True, "params": []})
        n = Mixer(FS, 1)
        import_settings(n, d)
        self.assertEqual([s["path"] for s in n.strips[0].vst], [self.path])


if __name__ == "__main__":
    unittest.main()
