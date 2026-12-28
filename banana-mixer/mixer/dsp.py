"""Mixing DSP: noise reduction, effects, 6-band EQ, channel strips, soundboard, bus. No audio I/O, so it tests offline."""
import math

import numpy as np
from scipy.signal import sosfilt

from mixer.effects import Dynamics, Effects, default_fx, default_limiter
from mixer.nr import NoiseReducer
from mixer import autostart, vst
from mixer.soundboard import Soundboard

# Six bands: low shelf, four peaks, high shelf. Q is fixed for the peaks.
# shortcut: fixed Q and frequencies, add per-band Q/freq controls when someone asks for them.
BANDS = (("low", 80.0), ("peak", 250.0), ("peak", 800.0), ("peak", 2500.0), ("peak", 6000.0), ("high", 12000.0))
Q_PEAK = 1.0


def biquad(kind, f0, gain_db, fs, q=Q_PEAK):
    """RBJ cookbook biquad. Returns normalised (b, a); 0 dB gives identity."""
    A = 10 ** (gain_db / 40)
    w0 = 2 * math.pi * f0 / fs
    cw, sw = math.cos(w0), math.sin(w0)
    if kind == "peak":
        al = sw / (2 * q)
        b = [1 + al * A, -2 * cw, 1 - al * A]
        a = [1 + al / A, -2 * cw, 1 - al / A]
    else:
        al = sw / 2 * math.sqrt(2)  # shelf slope S = 1
        sa = 2 * math.sqrt(A) * al
        if kind == "low":
            b = [A * ((A + 1) - (A - 1) * cw + sa), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sa)]
            a = [(A + 1) + (A - 1) * cw + sa, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sa]
        else:
            b = [A * ((A + 1) + (A - 1) * cw + sa), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sa)]
            a = [(A + 1) - (A - 1) * cw + sa, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sa]
    return np.array(b) / a[0], np.array(a) / a[0]


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


class Strip:
    """One input channel: noise reduction, effects, 6-band EQ, gain, mute, pan. Keeps state between blocks."""

    def __init__(self, fs, name):
        self.fs = fs
        self.name = name
        self.gain_db = 0.0
        self.mute = False
        self.pan = 0.0  # -1 left, 0 centre, +1 right
        self.nr = False
        self.eq_db = [0.0] * len(BANDS)
        self.fx = default_fx()
        self.vst = []  # VST3 slots, see mixer/vst.py
        self.sends = []  # one bool per bus, set by the Mixer
        self._nr = None
        self._fx = Effects(fs)
        self._zi = np.zeros((len(BANDS), 2))  # one state row per biquad section
        self._update()

    def set_eq(self, band, db):
        self.eq_db[band] = float(db)
        self._update()

    def _update(self):
        # The six bands as one cascade of second-order sections: one sosfilt call per block, not six
        # rows are [b0, b1, b2, a0, a1, a2]; biquad() returns a normalised so that a0 = 1
        self._sos = np.array([[*b, 1.0, a[1], a[2]] for b, a in
                              (biquad(kind, f, self.eq_db[i], self.fs) for i, (kind, f) in enumerate(BANDS))])

    def process(self, x):
        """Mono block in, mono block out."""
        if self.mute:
            return np.zeros_like(x)
        if self.nr:
            if self._nr is None:
                self._nr = NoiseReducer(self.fs)
            x = self._nr.process(x)
        x = self._fx.process(x, self.fx)
        y, self._zi = sosfilt(self._sos, x, zi=self._zi)
        y = vst.run(self.vst, y, self.fs)
        return y * 10 ** (self.gain_db / 20)

    def stereo(self, mono):
        """Constant-power pan of a mono block into (n, 2)."""
        ang = (self.pan + 1) * math.pi / 4
        return np.stack([mono * math.cos(ang), mono * math.sin(ang)], axis=1)


class Mixer:
    FFT_N = 2048
    BANDS = 48

    def __init__(self, fs, n_strips, store=None, n_buses=0):
        self.fs = fs
        self.strips = [Strip(fs, f"Ch {i + 1}") for i in range(n_strips)]
        self.buses = [{"name": f"Bus {k + 1}", "gain_db": 0.0, "mute": False} for k in range(n_buses)]
        for s in self.strips:
            s.sends = [False] * n_buses
        self.soundboard = Soundboard(store)
        self.master_db = 0.0
        self.limiter = default_limiter()
        self._lim = Dynamics(fs)
        self.monitor_on = False
        self.peaks = [0.0] * n_strips
        self.master_peak = 0.0
        self._hist = np.zeros(self.FFT_N)   # recent master mono, for the analyser
        self._rec = None                    # armed recording: {"need", "have", "buf", "strip"}
        self.recording = False
        self.xruns = 0                      # audio dropouts reported by the engine
        self.latency_ms = 0.0

    @property
    def out_channels(self):
        """Master stereo, then one stereo pair per bus."""
        return 2 + 2 * len(self.buses)

    def arm_record(self, seconds, strip=0):
        """Records the post-effects signal of one channel for `seconds`, then adds it to the soundboard."""
        self._rec = {"need": int(seconds * self.fs), "have": 0, "buf": [], "strip": strip}
        self.recording = True

    def process(self, frames):
        """frames: (n, >= n_strips) input block. Returns (n, out_channels): master stereo, then each bus, clipped."""
        n = frames.shape[0]
        out = np.zeros((n, 2))
        bus = [np.zeros((n, 2)) for _ in self.buses]
        rec = self._rec
        for i, s in enumerate(self.strips):
            y = s.process(frames[:, i].astype(np.float64))
            self.peaks[i] = float(np.max(np.abs(y))) if y.size else 0.0
            if rec and rec["strip"] == i:
                rec["buf"].append(y.copy())
            st = s.stereo(y)
            out += st
            for k, on in enumerate(s.sends):  # sends are post-fader, post-pan
                if on:
                    bus[k] += st
        for k, b in enumerate(self.buses):
            bus[k] *= 0.0 if b["mute"] else 10 ** (b["gain_db"] / 20)
        out += self.soundboard.mix(n)
        out *= 10 ** (self.master_db / 20)
        if self.limiter["on"]:
            mono = np.max(np.abs(out), axis=1)
            out *= self._lim.comp_gain(self._lim.level_db(mono, 60.0), self.limiter["ceiling"], 20.0, 0.0)[:, None]
        self.master_peak = float(np.max(np.abs(out))) if out.size else 0.0
        mono = out.mean(axis=1)
        self._hist = np.concatenate([self._hist[n:], mono]) if n < self.FFT_N else mono[-self.FFT_N:].copy()
        if rec:
            rec["have"] += n
            if rec["have"] >= rec["need"]:
                data = np.concatenate(rec["buf"])[: rec["need"]]
                self._rec = None
                self.recording = False
                cid = self.soundboard.add("Test micro", np.repeat(data[:, None], 2, axis=1).astype(np.float32), persist=False)
                self.soundboard.play(cid)
        return np.clip(np.hstack([out, *bus]), -1.0, 1.0)

    def spectrum(self):
        """BANDS log-spaced levels in 0..1 from the recent master signal (-90 dB .. -10 dB)."""
        spec = np.abs(np.fft.rfft(self._hist * np.hanning(self.FFT_N)))
        freqs = np.fft.rfftfreq(self.FFT_N, 1 / self.fs)
        edges = np.geomspace(30, 18000, self.BANDS + 1)
        out = []
        for lo, hi in zip(edges[:-1], edges[1:]):
            m = (freqs >= lo) & (freqs < hi)
            v = spec[m].max() if m.any() else 0.0
            db = 20 * np.log10(v / self.FFT_N * 2 + 1e-9)
            out.append(round(float(np.clip((db + 90) / 80, 0, 1)), 3))
        return out

    def state(self):
        return {
            "master_db": self.master_db,
            "master_peak": self.master_peak,
            "monitor_on": self.monitor_on,
            "recording": self.recording,
            "limiter": self.limiter,
            "spectrum": self.spectrum(),
            "info": {"latency_ms": self.latency_ms, "xruns": self.xruns},
            "pitch": [round(s._fx.autotune.f0, 1) for s in self.strips],
            "strips": [
                {"name": s.name, "gain_db": s.gain_db, "mute": s.mute, "pan": s.pan, "nr": s.nr,
                 "eq": list(s.eq_db), "fx": s.fx, "peak": self.peaks[i], "vst": vst.describe(s.vst), "sends": s.sends}
                for i, s in enumerate(self.strips)
            ],
            "soundboard": self.soundboard.state(),
            "buses": self.buses,
            "autostart": autostart.enabled(),
        }
