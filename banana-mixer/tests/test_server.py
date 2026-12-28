import json
import pathlib
import sys
import threading
import unittest
import urllib.error
import urllib.request
from http.server import ThreadingHTTPServer

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mixer.dsp import Mixer  # noqa: E402
from mixer.server import make_handler  # noqa: E402


class ServerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mixer = Mixer(48000, 2)
        cls.httpd = ThreadingHTTPServer(("127.0.0.1", 0), make_handler(cls.mixer))
        cls.base = f"http://127.0.0.1:{cls.httpd.server_address[1]}"
        threading.Thread(target=cls.httpd.serve_forever, daemon=True).start()

    @classmethod
    def tearDownClass(cls):
        cls.httpd.shutdown()
        cls.httpd.server_close()

    def req(self, path, body=None):
        data = None if body is None else json.dumps(body).encode()
        r = urllib.request.Request(self.base + path, data=data, method="POST" if data is not None else "GET")
        try:
            with urllib.request.urlopen(r) as resp:
                return resp.status, resp.read()
        except urllib.error.HTTPError as e:
            return e.code, e.read()

    def test_index_served(self):
        code, body = self.req("/")
        self.assertEqual(code, 200)
        self.assertIn(b"<title>Visxeur Audio</title>", body)

    def test_path_traversal_blocked(self):
        code, _ = self.req("/../tests/test_server.py")
        self.assertEqual(code, 404)

    def test_strip_update_and_clamp(self):
        code, body = self.req("/api/strip/0", {"gain_db": 99, "mute": True, "pan": -5, "eq": [20, 0, -20]})
        self.assertEqual(code, 200)
        s = json.loads(body)["strips"][0]
        self.assertEqual(s["gain_db"], 12.0)
        self.assertTrue(s["mute"])
        self.assertEqual(s["pan"], -1.0)
        self.assertEqual(s["eq"][:3], [15.0, 0.0, -15.0])

    def test_bad_input_rejected(self):
        self.assertEqual(self.req("/api/strip/9", {"mute": True})[0], 400)   # no such strip
        self.assertEqual(self.req("/api/strip/0", {"gain_db": "loud"})[0], 400)
        self.assertEqual(self.req("/api/master", {})[0], 400)                # missing key

    def test_clip_upload_play_delete(self):
        import io, wave
        import numpy as np
        t = np.arange(4800) / 48000
        buf = io.BytesIO()
        with wave.open(buf, "wb") as w:
            w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000)
            w.writeframes((np.repeat((0.4 * np.sin(2*np.pi*440*t) * 32767).astype("<i2")[:, None], 2, 1)).tobytes())
        r = urllib.request.Request(self.base + "/api/clips", data=buf.getvalue(), method="POST",
                                   headers={"X-Filename": "bip%20test.wav"})
        with urllib.request.urlopen(r) as resp:
            state = json.loads(resp.read())
        clip = state["soundboard"]["clips"][-1]
        self.assertEqual(clip["name"], "bip test")
        code, body = self.req(f"/api/clips/{clip['id']}/play", {})
        self.assertEqual(code, 200)
        self.assertIn(clip["id"], json.loads(body)["soundboard"]["playing"])
        self.assertEqual(self.req(f"/api/clips/{clip['id']}/delete", {})[0], 200)
        self.assertEqual(self.req("/api/clips/nope/play", {})[0], 404)
        self.assertEqual(self.req("/api/stop", {})[0], 200)

    def test_bad_upload_rejected(self):
        r = urllib.request.Request(self.base + "/api/clips", data=b"pas un fichier audio", method="POST",
                                   headers={"X-Filename": "x.mp4"})
        with self.assertRaises(urllib.error.HTTPError) as cm:
            urllib.request.urlopen(r)
        self.assertEqual(cm.exception.code, 400)

    def test_nr_and_monitor_toggles(self):
        code, body = self.req("/api/strip/0", {"nr": True})
        self.assertTrue(json.loads(body)["strips"][0]["nr"])
        code, body = self.req("/api/monitor", {"on": True})
        self.assertTrue(json.loads(body)["monitor_on"])
        self.req("/api/monitor", {"on": False})

    def test_effects_route(self):
        code, body = self.req("/api/strip/1/fx", {"name": "echo", "on": True, "ms": 5000, "feedback": 0.99})
        self.assertEqual(code, 200)
        fx = json.loads(body)["strips"][1]["fx"]["echo"]
        self.assertTrue(fx["on"])
        self.assertEqual(fx["ms"], 1000.0)          # clamped to the range
        self.assertEqual(fx["feedback"], 0.9)
        self.assertEqual(self.req("/api/strip/1/fx", {"name": "reverb"})[0], 400)      # unknown effect
        self.assertEqual(self.req("/api/strip/1/fx", {"name": "autotune", "scale": "dorian"})[0], 400)
        self.req("/api/strip/1/fx", {"name": "echo", "on": False})

    def test_master_clamped(self):
        code, body = self.req("/api/master", {"master_db": 50})
        self.assertEqual(code, 200)
        self.assertEqual(json.loads(body)["master_db"], 6.0)


if __name__ == "__main__":
    unittest.main()
