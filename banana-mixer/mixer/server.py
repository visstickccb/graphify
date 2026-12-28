"""Local HTTP server: serves the dashboard and a small JSON API. Binds to 127.0.0.1 only."""
import json
import mimetypes
import os
import pathlib
import tempfile
import urllib.parse
from http.server import BaseHTTPRequestHandler

from mixer.dsp import clamp
from mixer import autostart, vst
from mixer.effects import validate_fx
from mixer.soundboard import UnknownClip, decode

WEB = (pathlib.Path(__file__).resolve().parents[1] / "web").resolve()
MAX_UPLOAD = 200 * 1024 * 1024
FX_NAMES = ("autotune", "echo", "delay", "gate", "comp")


def apply_strip_update(mixer, index, data):
    s = mixer.strips[index]  # IndexError -> 400
    if "gain_db" in data:
        s.gain_db = clamp(float(data["gain_db"]), -60.0, 12.0)
    if "mute" in data:
        s.mute = bool(data["mute"])
    if "pan" in data:
        s.pan = clamp(float(data["pan"]), -1.0, 1.0)
    if "nr" in data:
        s.nr = bool(data["nr"])
    if "eq" in data:
        for band, db in enumerate(data["eq"][:6]):
            s.set_eq(band, clamp(float(db), -15.0, 15.0))
    if "sends" in data:
        for k, on in enumerate(data["sends"][: len(s.sends)]):
            s.sends[k] = bool(on)


def apply_bus(mixer, index, data):
    b = mixer.buses[index]  # IndexError -> 400
    if "gain_db" in data:
        b["gain_db"] = clamp(float(data["gain_db"]), -60.0, 6.0)
    if "mute" in data:
        b["mute"] = bool(data["mute"])


def apply_strip_fx(mixer, index, data):
    name = data.pop("name")
    mixer.strips[index].fx[name].update(validate_fx(name, data))


def apply_strip_vst(mixer, index, data):
    s = mixer.strips[index]  # IndexError -> 400
    action = data["action"]
    if action == "add":
        s.vst = vst.add(s.vst, data["path"])
    elif action == "remove":
        k = int(data["slot"])
        s.vst = s.vst[:k] + s.vst[k + 1:]
    elif action == "toggle":
        slot = s.vst[int(data["slot"])]
        slot["on"], slot["error"] = bool(data["on"]), None
    elif action == "param":
        vst.set_param(s.vst[int(data["slot"])], data["name"], data["value"])
    else:
        raise ValueError(f"action VST inconnue : {action}")


def export_settings(mixer):
    """Everything a preset needs: no meters, no clips."""
    return {
        "version": 1,
        "master_db": mixer.master_db,
        "limiter": mixer.limiter,
        "buses": [{"gain_db": b["gain_db"], "mute": b["mute"]} for b in mixer.buses],
        "strips": [{"name": s.name, "gain_db": s.gain_db, "mute": s.mute, "pan": s.pan, "nr": s.nr,
                    "eq": list(s.eq_db), "fx": s.fx, "vst": vst.describe(s.vst), "sends": s.sends} for s in mixer.strips],
    }


def import_settings(mixer, d):
    """Applies a preset. Unknown or invalid fields raise ValueError, so nothing half-applies silently."""
    if not isinstance(d, dict) or d.get("version") != 1:
        raise ValueError("fichier de preset invalide")
    mixer.master_db = clamp(float(d["master_db"]), -60.0, 6.0)
    mixer.limiter.update(validate_fx("limiter", d["limiter"]))
    for k, b in enumerate(d.get("buses", [])[: len(mixer.buses)]):
        apply_bus(mixer, k, b)
    for i, st in enumerate(d["strips"][: len(mixer.strips)]):
        apply_strip_update(mixer, i, {k: st[k] for k in ("gain_db", "mute", "pan", "nr", "eq", "sends") if k in st})
        for name in FX_NAMES:
            if name in st.get("fx", {}):
                mixer.strips[i].fx[name].update(validate_fx(name, dict(st["fx"][name])))
        if "vst" in st:
            mixer.strips[i].vst = vst.restore(st["vst"])


def make_handler(mixer):
    board = mixer.soundboard

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path == "/api/state":
                return self._json(mixer.state())
            if self.path == "/api/vst/scan":
                return self._json(vst.scan())
            if self.path == "/api/preset":
                body = json.dumps(export_settings(mixer), ensure_ascii=False, indent=2).encode()
                return self._send(200, body, "application/json",
                                  {"Content-Disposition": 'attachment; filename="visxeur-preset.json"'})
            name = "index.html" if self.path in ("/", "") else self.path.lstrip("/").split("?")[0]
            f = (WEB / name).resolve()
            if WEB not in f.parents or not f.is_file():
                return self._send(404, b"not found", "text/plain")
            self._send(200, f.read_bytes(), mimetypes.guess_type(f.name)[0] or "application/octet-stream")

        def do_POST(self):
            n = int(self.headers.get("Content-Length", 0))
            if n > MAX_UPLOAD:
                return self._send(413, b"fichier trop gros", "text/plain")
            raw = self.rfile.read(n)
            try:
                if self.path == "/api/clips":
                    return self._upload(raw)
                data = json.loads(raw or b"{}")
                path = self.path
                if path == "/api/master":
                    mixer.master_db = clamp(float(data["master_db"]), -60.0, 6.0)
                elif path == "/api/master/fx":
                    name = data.pop("name")
                    if name != "limiter":
                        raise ValueError(f"effet inconnu sur le master : {name}")
                    mixer.limiter.update(validate_fx("limiter", data))
                elif path == "/api/autostart":
                    autostart.set_enabled(bool(data["on"]))
                elif path == "/api/monitor":
                    mixer.monitor_on = bool(data["on"])
                elif path.startswith("/api/bus/"):
                    apply_bus(mixer, int(path.rsplit("/", 1)[1]), data)
                elif path == "/api/soundboard":
                    board.gain_db = clamp(float(data["gain_db"]), -60.0, 6.0)
                elif path == "/api/stop":
                    board.stop_all()
                elif path == "/api/record":
                    seconds = clamp(float(data.get("seconds", 5)), 1.0, 30.0)
                    if mixer._rec is None and not mixer.recording:
                        mixer.arm_record(seconds, strip=int(data.get("strip", 0)))
                elif path == "/api/preset":
                    import_settings(mixer, data)
                elif path.startswith("/api/strip/") and path.endswith("/fx"):
                    apply_strip_fx(mixer, int(path.split("/")[3]), data)
                elif path.startswith("/api/strip/") and path.endswith("/vst"):
                    apply_strip_vst(mixer, int(path.split("/")[3]), data)
                elif path.startswith("/api/strip/"):
                    apply_strip_update(mixer, int(path.rsplit("/", 1)[1]), data)
                elif path.startswith("/api/clips/"):
                    _, _, _, cid, action = path.split("/")
                    if action == "play":
                        board.play(cid)
                    elif action == "delete":
                        board.remove(cid)
                    else:
                        return self._send(404, b"not found", "text/plain")
                else:
                    return self._send(404, b"not found", "text/plain")
            except UnknownClip as e:
                return self._send(404, f"clip introuvable : {e}".encode(), "text/plain")
            except (KeyError, ValueError, IndexError, TypeError, json.JSONDecodeError) as e:
                return self._send(400, str(e).encode(), "text/plain")
            self._json(mixer.state())

        def _upload(self, raw):
            name = pathlib.Path(urllib.parse.unquote(self.headers.get("X-Filename", "clip"))).name or "clip"
            suffix = pathlib.Path(name).suffix[:10] or ".bin"
            fd, tmp = tempfile.mkstemp(suffix=suffix)
            try:
                with os.fdopen(fd, "wb") as f:
                    f.write(raw)
                try:
                    data = decode(tmp)
                except ValueError as e:
                    return self._send(400, str(e).encode(), "text/plain")
            finally:
                os.unlink(tmp)
            board.add(pathlib.Path(name).stem, data)
            self._json(mixer.state())

        def _json(self, obj):
            self._send(200, json.dumps(obj).encode(), "application/json")

        def _send(self, code, body, ctype, headers=None):
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            for k, v in (headers or {}).items():
                self.send_header(k, v)
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *args):
            pass

    return Handler
