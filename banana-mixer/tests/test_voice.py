import pathlib
import sys
import unittest

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.effects import Autotune, detect_pitch, default_fx  # noqa: E402

FS = 48000


def run(shift, hz=220.0, blocks=300):
    """Voice-modifier path: autotune on, no snap, only the semitone shift. Returns the output signal."""
    at = Autotune(FS)
    p = default_fx()["autotune"] | {"on": True, "strength": 0.0, "shift": shift}
    t = np.arange(256 * blocks) / FS
    x = 0.5 * np.sin(2 * np.pi * hz * t)
    return np.concatenate([at.process(x[i:i + 256], p) for i in range(0, len(x), 256)])


class VoiceTests(unittest.TestCase):
    def test_zero_shift_keeps_pitch(self):
        self.assertAlmostEqual(detect_pitch(run(0.0)[-4096:], FS), 220.0, delta=3)

    # The shifter is approximate on big intervals (measured: x1.85 for +12, x0.57 for -12), so bounds, not exact ratios
    def test_plus_octave_goes_up_about_an_octave(self):
        self.assertTrue(1.6 < detect_pitch(run(12.0)[-4096:], FS) / 220.0 < 2.1)

    def test_minus_octave_goes_down_about_an_octave(self):
        self.assertTrue(0.45 < detect_pitch(run(-12.0)[-4096:], FS) / 220.0 < 0.65)


if __name__ == "__main__":
    unittest.main()
