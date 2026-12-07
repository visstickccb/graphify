import math
import sys
import pathlib
import unittest

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.dsp import Mixer, Strip  # noqa: E402

FS = 48000


def sine(freq, seconds=0.5, amp=0.5):
    t = np.arange(int(FS * seconds)) / FS
    return amp * np.sin(2 * math.pi * freq * t)


def rms_tail(x):
    tail = x[len(x) // 2:]  # skip the filter transient
    return float(np.sqrt(np.mean(tail ** 2)))


class StripTests(unittest.TestCase):
    def test_unity_is_transparent(self):
        s = Strip(FS, "a")
        x = sine(440)
        np.testing.assert_allclose(s.process(x), x, atol=1e-9)

    def test_mute_silences(self):
        s = Strip(FS, "a")
        s.mute = True
        self.assertTrue(np.all(s.process(sine(440)) == 0))

    def test_gain_minus_6db_halves_amplitude(self):
        s = Strip(FS, "a")
        s.gain_db = -6.0
        ratio = rms_tail(s.process(sine(440))) / rms_tail(sine(440))
        self.assertAlmostEqual(ratio, 10 ** (-6 / 20), places=3)

    def test_peak_eq_boosts_mid_and_leaves_low_alone(self):
        s = Strip(FS, "a")
        s.set_eq(3, 12.0)  # +12 dB peak at 2.5 kHz (band 3)
        boost = rms_tail(s.process(sine(2500))) / rms_tail(sine(2500))
        self.assertGreater(boost, 2.5)  # close to 4x for +12 dB, Q = 1 is wider
        s2 = Strip(FS, "b")
        s2.set_eq(3, 12.0)
        low = rms_tail(s2.process(sine(100))) / rms_tail(sine(100))
        self.assertLess(abs(low - 1.0), 0.05)

    def test_high_shelf_boosts_treble(self):
        s = Strip(FS, "a")
        s.set_eq(5, 9.0)  # high shelf corner at 12 kHz (band 5); 20 kHz is on the plateau
        ratio = rms_tail(s.process(sine(20000))) / rms_tail(sine(20000))
        self.assertGreater(ratio, 2.2)  # about 2.8x for +9 dB


class MixerTests(unittest.TestCase):
    def test_pan_hard_left_silences_right(self):
        m = Mixer(FS, 1)
        m.strips[0].pan = -1.0
        frames = sine(440).reshape(-1, 1)
        out = m.process(frames)
        self.assertGreater(np.max(np.abs(out[:, 0])), 0.1)
        self.assertLess(np.max(np.abs(out[:, 1])), 1e-9)

    def test_sums_strips_and_clips_master(self):
        m = Mixer(FS, 2)
        m.master_db = 12.0
        frames = np.ones((64, 2)) * 0.9
        out = m.process(frames)
        self.assertLessEqual(np.max(np.abs(out)), 1.0)

    def test_meters_report_peak(self):
        m = Mixer(FS, 1)
        m.process(np.full((128, 1), 0.25))
        self.assertAlmostEqual(m.peaks[0], 0.25, places=9)  # unity EQ, 0 dB gain: pre-pan peak
        self.assertAlmostEqual(m.master_peak, 0.25 * 0.7071, places=3)  # centre pan = -3 dB
        self.assertIn("strips", m.state())


if __name__ == "__main__":
    unittest.main()
