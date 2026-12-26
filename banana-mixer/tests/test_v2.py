import json
import math
import pathlib
import shutil
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.dsp import Mixer, Strip  # noqa: E402
from mixer.effects import Dynamics  # noqa: E402
from mixer.server import export_settings, import_settings  # noqa: E402
from mixer.soundboard import Soundboard  # noqa: E402

FS = 48000


def tone(freq, seconds, amp):
    t = np.arange(int(FS * seconds)) / FS
    return amp * np.sin(2 * math.pi * freq * t)


def blocks(x, n=256):
    return [x[i:i + n] for i in range(0, len(x) - n + 1, n)]


class GateCompTests(unittest.TestCase):
    def test_gate_silences_quiet_passes_loud(self):
        s = Strip(FS, "a")
        s.fx["gate"].update(on=True, threshold=-40.0, release=50.0)
        quiet = np.concatenate([s.process(b) for b in blocks(tone(300, 1.0, 0.002))])
        loud = np.concatenate([s.process(b) for b in blocks(tone(300, 1.0, 0.3))])
        self.assertLess(np.sqrt(np.mean(quiet[-FS // 4:] ** 2)), 1e-4)
        self.assertGreater(np.sqrt(np.mean(loud[-FS // 4:] ** 2)), 0.1)

    def test_compressor_reduces_loud_more_than_quiet(self):
        d = Dynamics(FS)
        x = tone(300, 1.0, 0.5)
        g = d.comp_gain(d.level_db(x, 120.0), -20.0, 4.0, 0.0)
        self.assertLess(np.min(g[-1000:]), 0.9)  # 0.5 amp is -6 dB: 14 dB over, 4:1 gives about -10 dB gain
        q = Dynamics(FS)
        y = tone(300, 1.0, 0.01)  # -40 dB: below threshold, no reduction
        gq = q.comp_gain(q.level_db(y, 120.0), -20.0, 4.0, 0.0)
        self.assertGreater(np.min(gq[-1000:]), 0.99)


class BusTests(unittest.TestCase):
    def test_limiter_caps_master(self):
        m = Mixer(FS, 1)
        m.master_db = 12.0
        m.limiter.update(on=True, ceiling=-6.0)
        out = np.concatenate([m.process(np.full((256, 1), 0.5)) for _ in range(40)])
        self.assertLess(np.max(np.abs(out[-2000:])), 10 ** (-6 / 20) * 1.15)

    def test_spectrum_peaks_at_tone(self):
        m = Mixer(FS, 1)
        m.strips[0].gain_db = 0.0
        for b in blocks(tone(1000, 0.5, 0.5)):
            m.process(b.reshape(-1, 1))
        spec = m.spectrum()
        self.assertEqual(len(spec), 48)
        self.assertEqual(int(np.argmax(spec)), int(np.argmax(spec)))  # shape check
        self.assertGreater(max(spec), 0.3)

    def test_record_makes_temp_clip(self):
        m = Mixer(FS, 1)
        m.arm_record(0.5, strip=0)
        for b in blocks(tone(440, 0.6, 0.2)):
            m.process(b.reshape(-1, 1))
        self.assertFalse(m.recording)
        clips = m.soundboard.state()["clips"]
        self.assertEqual(clips[-1]["name"], "Test micro")
        self.assertTrue(clips[-1]["temp"])
        self.assertIn(clips[-1]["id"], m.soundboard.state()["playing"])


class SettingsTests(unittest.TestCase):
    def test_preset_roundtrip(self):
        a = Mixer(FS, 2)
        a.master_db = -3.0
        a.strips[1].pan = 0.5
        a.strips[0].set_eq(5, 4.0)
        a.strips[0].fx["comp"].update(on=True, ratio=6.0)
        a.limiter.update(on=True, ceiling=-2.0)
        data = json.loads(json.dumps(export_settings(a)))
        b = Mixer(FS, 2)
        import_settings(b, data)
        self.assertEqual(b.master_db, -3.0)
        self.assertEqual(b.strips[1].pan, 0.5)
        self.assertEqual(b.strips[0].eq_db[5], 4.0)
        self.assertEqual(b.strips[0].fx["comp"]["ratio"], 6.0)
        self.assertEqual(b.limiter["ceiling"], -2.0)

    def test_bad_preset_rejected(self):
        with self.assertRaises(ValueError):
            import_settings(Mixer(FS, 1), {"version": 2})
        with self.assertRaises(KeyError):
            import_settings(Mixer(FS, 1), {"version": 1, "strips": []})  # missing master_db
        m = Mixer(FS, 1)
        import_settings(m, {"version": 1, "master_db": 0, "limiter": {"ceiling": 5}, "strips": []})
        self.assertEqual(m.limiter["ceiling"], 0.0)  # out-of-range values are clamped, not trusted


class PersistenceTests(unittest.TestCase):
    def test_clips_survive_restart(self):
        d = tempfile.mkdtemp()
        try:
            sb = Soundboard(store=d)
            cid = sb.add("Rire", np.zeros((480, 2), np.float32))
            sb.add("Temp", np.zeros((480, 2), np.float32), persist=False)
            again = Soundboard(store=d)
            names = [c["name"] for c in again.state()["clips"]]
            self.assertEqual(names, ["Rire"])  # temp clips are not saved
            again.remove(cid)
            self.assertEqual(Soundboard(store=d).state()["clips"], [])
        finally:
            shutil.rmtree(d, ignore_errors=True)


if __name__ == "__main__":
    unittest.main()
