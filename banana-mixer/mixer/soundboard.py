"""Soundboard: decoded clips (stereo float32, 48 kHz) played into the bus. Decoding uses a bundled ffmpeg.
Clips can be kept in a folder (store) so they survive a restart."""
import json
import pathlib
import subprocess
import threading
import uuid

import imageio_ffmpeg
import numpy as np

FS = 48000


class UnknownClip(Exception):
    pass


def decode(path):
    """Any audio or video file with audio (mp4, mp3, wav, ...) to stereo float32 at 48 kHz."""
    cmd = [imageio_ffmpeg.get_ffmpeg_exe(), "-v", "error", "-i", str(path), "-vn",
           "-f", "f32le", "-acodec", "pcm_f32le", "-ac", "2", "-ar", str(FS), "-"]
    proc = subprocess.run(cmd, capture_output=True)
    if proc.returncode != 0 or not proc.stdout:
        raise ValueError("pas de piste audio lisible")
    return np.frombuffer(proc.stdout, dtype="<f4").reshape(-1, 2).copy()


class Soundboard:
    def __init__(self, store=None):
        self._lock = threading.Lock()
        self.clips = {}     # id -> {"name": str, "data": (n, 2) float32, "persist": bool}
        self.playing = []   # [clip_id, position] pairs, one per active playback
        self.gain_db = 0.0
        self.store = pathlib.Path(store) if store else None
        if self.store:
            self.store.mkdir(parents=True, exist_ok=True)
            self._load()

    # ---- persistence: one .npy per clip, plus library.json with the names
    def _library_path(self):
        return self.store / "library.json"

    def _load(self):
        if not self._library_path().exists():
            return
        for cid, name in json.loads(self._library_path().read_text(encoding="utf-8")).items():
            f = self.store / f"{cid}.npy"
            if f.exists():
                self.clips[cid] = {"name": name, "data": np.load(f), "persist": True}

    def _save_library(self):
        if self.store:
            meta = {cid: c["name"] for cid, c in self.clips.items() if c["persist"]}
            self._library_path().write_text(json.dumps(meta, ensure_ascii=False), encoding="utf-8")

    def add(self, name, data, persist=True):
        cid = uuid.uuid4().hex[:8]
        with self._lock:
            self.clips[cid] = {"name": name, "data": data, "persist": persist}
            if persist and self.store:
                np.save(self.store / f"{cid}.npy", data)
                self._save_library()
        return cid

    def play(self, cid):
        with self._lock:
            if cid not in self.clips:
                raise UnknownClip(cid)
            self.playing.append([cid, 0])

    def stop_all(self):
        with self._lock:
            self.playing.clear()

    def remove(self, cid):
        with self._lock:
            clip = self.clips.pop(cid, None)
            if clip is None:
                raise UnknownClip(cid)
            self.playing = [p for p in self.playing if p[0] != cid]
            if clip["persist"] and self.store:
                (self.store / f"{cid}.npy").unlink(missing_ok=True)
                self._save_library()

    def mix(self, n):
        """Next n stereo samples of everything playing. Called from the audio thread."""
        out = np.zeros((n, 2), np.float32)
        with self._lock:
            keep = []
            for p in self.playing:
                data = self.clips[p[0]]["data"]
                pos = p[1]
                take = min(n, len(data) - pos)
                out[:take] += data[pos:pos + take]
                p[1] = pos + take
                if p[1] < len(data):
                    keep.append(p)
            self.playing = keep
        return out * 10 ** (self.gain_db / 20)

    def state(self):
        with self._lock:
            return {
                "gain_db": self.gain_db,
                "clips": [{"id": k, "name": v["name"], "seconds": round(len(v["data"]) / FS, 1), "temp": not v["persist"]}
                          for k, v in self.clips.items()],
                "playing": [p[0] for p in self.playing],
            }
