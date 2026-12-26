import math
import pathlib
import sys
import unittest

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.effects import Autotune, Delay, default_fx, detect_pitch, snap_midi, validate_fx  # noqa: E402

FS = 48000


def tone(freq, seconds, amp=0.4):
    t = np.arange(int(FS * seconds)) / FS
    return amp * np.sin(2 * math.pi * freq * t)


def dominant_freq(x, fs=FS):
    spec = np.abs(np.fft.rfft(x * np.hanning(len(x)), 8 * len(x)))
    return np.argmax(spec) * fs / (8 * len(x))


class PitchTests(unittest.TestCase):
    def test_detects_pitch(self):
        self.assertLess(abs(detect_pitch(tone(450, 0.05), FS) - 450), 3.0)

    def test_silence_and_noise_are_unvoiced(self):
        self.assertEqual(detect_pitch(np.zeros(2048), FS), 0.0)
        rng = np.random.default_rng(1)
        self.assertEqual(detect_pitch(rng.standard_normal(2048) * 0.3, FS), 0.0)

    def test_snap_to_scale(self):
        self.assertEqual(snap_midi(69.4, 0, "chromatic"), 69)      # A4
        self.assertEqual(snap_midi(70.2, 0, "major"), 71)          # B is in C major, A# is not
        self.assertEqual(snap_midi(70.2, 0, "chromatic"), 70)


class AutotuneTests(unittest.TestCase):
    def test_pulls_450hz_to_440hz(self):
        at = Autotune(FS)
        p = {"on": True, "key": 0, "scale": "chromatic", "strength": 1.0, "shift": 0.0}
        x = tone(450, 2.0)
        out = np.concatenate([at.process(x[i:i + 256], p) for i in range(0, len(x), 256)])
        tail = out[-FS // 2:]
        self.assertLess(abs(dominant_freq(tail) - 440.0), 4.0)

    def test_strength_zero_leaves_pitch(self):
        at = Autotune(FS)
        p = {"on": True, "key": 0, "scale": "chromatic", "strength": 0.0, "shift": 0.0}
        x = tone(450, 2.0)
        out = np.concatenate([at.process(x[i:i + 256], p) for i in range(0, len(x), 256)])
        self.assertLess(abs(dominant_freq(out[-FS // 2:]) - 450.0), 4.0)


class DelayTests(unittest.TestCase):
    def test_echo_timing_and_decay(self):
        d = Delay(FS)
        n = FS // 2
        x = np.zeros(n)
        x[0] = 1.0
        out = np.concatenate([d.process(x[i:i + 256], 100, 0.5, 1.0) for i in range(0, n, 256)])
        self.assertAlmostEqual(out[4800], 1.0, places=6)      # first repeat at 100 ms
        self.assertAlmostEqual(out[9600], 0.5, places=6)      # second at 200 ms, halved by feedback
        self.assertAlmostEqual(out[14400], 0.25, places=6)

    def test_dry_when_mix_zero(self):
        d = Delay(FS)
        x = np.random.default_rng(2).standard_normal(256)
        np.testing.assert_allclose(d.process(x, 100, 0.5, 0.0), x)


class ValidationTests(unittest.TestCase):
    def test_clamps_and_rejects(self):
        self.assertEqual(validate_fx("echo", {"feedback": 5})["feedback"], 0.9)
        self.assertEqual(validate_fx("autotune", {"key": 40})["key"], 11)
        self.assertTrue(validate_fx("delay", {"on": 1})["on"])
        with self.assertRaises(ValueError):
            validate_fx("autotune", {"scale": "dorian"})
        with self.assertRaises(KeyError):
            validate_fx("echo", {"nope": 1})

    def test_defaults_cover_all_effects(self):
        fx = default_fx()
        self.assertEqual(set(fx), {"autotune", "echo", "delay", "gate", "comp"})


if __name__ == "__main__":
    unittest.main()
