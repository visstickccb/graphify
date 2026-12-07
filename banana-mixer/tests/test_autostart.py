import os
import pathlib
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer import autostart  # noqa: E402


class AutostartTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.old = os.environ.get("APPDATA")
        os.environ["APPDATA"] = self.tmp

    def tearDown(self):
        if self.old is None:
            os.environ.pop("APPDATA", None)
        else:
            os.environ["APPDATA"] = self.old

    def test_enable_writes_bat_that_starts_quietly_then_disable_removes_it(self):
        self.assertFalse(autostart.enabled())
        autostart.set_enabled(True)
        self.assertTrue(autostart.enabled())
        text = (autostart.folder() / autostart.NAME).read_text(encoding="utf-8")
        self.assertIn("--no-browser", text)
        self.assertIn("app.py", text)  # source run starts app.py
        autostart.set_enabled(False)
        self.assertFalse(autostart.enabled())
        autostart.set_enabled(False)  # disabling twice is harmless

    def test_refused_outside_windows(self):
        del os.environ["APPDATA"]
        with self.assertRaises(ValueError):
            autostart.set_enabled(True)
        self.assertFalse(autostart.enabled())


if __name__ == "__main__":
    unittest.main()
