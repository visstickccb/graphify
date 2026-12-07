import pathlib
import sys
import unittest

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.dsp import Mixer  # noqa: E402
from mixer.server import apply_bus, apply_strip_update, export_settings, import_settings  # noqa: E402

FS = 48000
X = np.ones((256, 1), dtype=np.float32)
HALF = np.cos(np.pi / 4)  # constant-power centre pan of a unit signal


class BusTests(unittest.TestCase):
    def test_default_output_is_unchanged(self):
        m = Mixer(FS, 2)
        self.assertEqual(m.out_channels, 2)
        self.assertEqual(m.process(np.ones((256, 2), dtype=np.float32)).shape, (256, 2))

    def test_send_routes_to_its_bus_only(self):
        m = Mixer(FS, 1, n_buses=2)
        apply_strip_update(m, 0, {"sends": [False, True]})
        out = m.process(X)
        self.assertEqual(out.shape, (256, 6))
        np.testing.assert_allclose(out[-1, 2:4], 0.0, atol=1e-9)           # bus 1 silent
        np.testing.assert_allclose(out[-1, 4:6], HALF, atol=1e-6)          # bus 2 gets the strip
        np.testing.assert_allclose(out[-1, :2], HALF, atol=1e-6)           # master unchanged

    def test_bus_mute_and_gain(self):
        m = Mixer(FS, 1, n_buses=1)
        apply_strip_update(m, 0, {"sends": [True]})
        apply_bus(m, 0, {"gain_db": -6.0})
        self.assertAlmostEqual(m.process(X)[-1, 2], HALF * 10 ** (-6 / 20), places=5)
        apply_bus(m, 0, {"mute": True})
        np.testing.assert_allclose(m.process(X)[-1, 2:4], 0.0, atol=1e-9)

    def test_send_follows_mute_of_strip(self):
        m = Mixer(FS, 1, n_buses=1)
        apply_strip_update(m, 0, {"sends": [True], "mute": True})
        np.testing.assert_allclose(m.process(X)[:, 2:4], 0.0)

    def test_bad_bus_index_raises(self):
        with self.assertRaises(IndexError):
            apply_bus(Mixer(FS, 1), 0, {"mute": True})

    def test_preset_keeps_buses_and_sends(self):
        m = Mixer(FS, 2, n_buses=2)
        apply_strip_update(m, 1, {"sends": [False, True]})
        apply_bus(m, 1, {"gain_db": -3.0, "mute": True})
        d = export_settings(m)
        n = Mixer(FS, 2, n_buses=2)
        import_settings(n, d)
        self.assertEqual(n.strips[1].sends, [False, True])
        self.assertEqual(n.buses[1]["gain_db"], -3.0)
        self.assertTrue(n.buses[1]["mute"])

    def test_state_reports_buses(self):
        m = Mixer(FS, 1, n_buses=2)
        st = m.state()
        self.assertEqual([b["name"] for b in st["buses"]], ["Bus 1", "Bus 2"])
        self.assertEqual(st["strips"][0]["sends"], [False, False])


if __name__ == "__main__":
    unittest.main()
