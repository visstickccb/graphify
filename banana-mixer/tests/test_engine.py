import pathlib
import sys
import types
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))

# sounddevice needs PortAudio, which the sandbox lacks: a fake module is enough to test the device choice
DEVICES = [
    {"name": "Microphone (Yeti Stereo Microphone)", "hostapi": 0, "max_input_channels": 2, "max_output_channels": 0},
    {"name": "Microphone (Yeti Stereo Microphone)", "hostapi": 1, "max_input_channels": 2, "max_output_channels": 0},
    {"name": "Microphone (Yeti Stereo Microphone)", "hostapi": 2, "max_input_channels": 2, "max_output_channels": 0},
    {"name": "CABLE Input (VB-Audio Virtual Cable)", "hostapi": 0, "max_input_channels": 0, "max_output_channels": 2},
    {"name": "CABLE Input (VB-Audio Virtual Cable)", "hostapi": 2, "max_input_channels": 0, "max_output_channels": 2},
]
HOSTAPIS = [{"name": "MME"}, {"name": "Windows DirectSound"}, {"name": "Windows WASAPI"}]
fake = types.ModuleType("sounddevice")
fake.query_devices = lambda i=None: DEVICES if i is None else DEVICES[i]
fake.query_hostapis = lambda i: HOSTAPIS[i]
sys.modules["sounddevice"] = fake

from mixer.engine import resolve_device  # noqa: E402


class ResolveDeviceTests(unittest.TestCase):
    def test_name_with_several_drivers_picks_wasapi(self):
        self.assertEqual(resolve_device("Yeti", "input"), 2)

    def test_output_picks_wasapi_too(self):
        self.assertEqual(resolve_device("CABLE Input", "output"), 4)

    def test_index_is_kept(self):
        self.assertEqual(resolve_device("3", "input"), 3)

    def test_unknown_name_is_a_clear_error(self):
        with self.assertRaises(ValueError):
            resolve_device("Inconnu", "input")


if __name__ == "__main__":
    unittest.main()
