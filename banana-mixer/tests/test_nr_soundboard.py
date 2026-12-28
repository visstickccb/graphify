import io
import math
import pathlib
import sys
import unittest
import wave

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.dsp import Mixer, Strip  # noqa: E402
from mixer.nr import NoiseReducer  # noqa: E402
from mixer.soundboard import Soundboard, decode  # noqa: E402

FS = 48000


def wav_bytes(seconds=0.5, freq=440.0):
    t = np.arange(int(FS * seconds)) / FS
    s = (0.5 * np.sin(2 * math.pi * freq * t) * 32767).astype("<i2")
    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(FS)
        w.writeframes(np.repeat(s[:, None], 2, axis=1).tobytes())
    return buf.getvalue()


class NoiseReducerTests(unittest.TestCase):
    def test_reduces_steady_noise_and_keeps_length(self):
        rng = np.random.default_rng(0)
        noise = (0.1 * rng.standard_normal(FS * 2)).astype(np.float32)
        nr = NoiseReducer(FS)
        out = np.concatenate([nr.process(noise[i:i + 256]) for i in range(0, len(noise), 256)])
        self.assertEqual(len(out), len(noise))
        tail_in = np.sqrt(np.mean(noise[FS:] ** 2))
        tail_out = np.sqrt(np.mean(out[FS:] ** 2))
        self.assertLess(tail_out, tail_in * 0.5)  # at least 6 dB less noise after warm-up

    def test_rejects_other_rates(self):
        with self.assertRaises(ValueError):
            NoiseReducer(44100)

    def test_strip_bypass_when_off(self):
        s = Strip(FS, "a")
        x = np.linspace(-0.2, 0.2, 256)
        np.testing.assert_allclose(s.process(x), x, atol=1e-9)
        self.assertIsNone(s._nr)  # never built while off


class SoundboardTests(unittest.TestCase):
    def test_decode_wav_to_stereo_48k(self):
        import tempfile, os
        with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
            f.write(wav_bytes(0.5))
        try:
            data = decode(f.name)
        finally:
            os.unlink(f.name)
        self.assertEqual(data.shape[1], 2)
        self.assertAlmostEqual(len(data) / FS, 0.5, places=2)

    def test_play_mixes_then_stops_at_end(self):
        sb = Soundboard()
        clip = np.full((1000, 2), 0.25, np.float32)
        cid = sb.add("beep", clip)
        sb.play(cid)
        first = sb.mix(600)
        second = sb.mix(600)  # 400 samples left, then silence
        self.assertTrue(np.allclose(first, 0.25))
        self.assertTrue(np.allclose(second[:400], 0.25))
        self.assertTrue(np.all(second[400:] == 0))
        self.assertEqual(sb.state()["playing"], [])

    def test_unknown_clip_raises(self):
        from mixer.soundboard import UnknownClip
        with self.assertRaises(UnknownClip):
            Soundboard().play("nope")

    def test_soundboard_goes_into_bus(self):
        m = Mixer(FS, 1)
        cid = m.soundboard.add("x", np.full((FS, 2), 0.3, np.float32))
        m.soundboard.play(cid)
        out = m.process(np.zeros((256, 1)))
        self.assertTrue(np.allclose(out, 0.3, atol=1e-6))


if __name__ == "__main__":
    unittest.main()
