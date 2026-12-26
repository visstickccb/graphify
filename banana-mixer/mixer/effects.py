"""Effects on one mono channel: autotune (pitch snap), echo, delay. Block-vectorised, state kept between blocks."""
import math

import numpy as np
from scipy.signal import lfilter

SCALES = {
    "chromatic": (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11),
    "major": (0, 2, 4, 5, 7, 9, 11),
    "minor": (0, 2, 3, 5, 7, 8, 10),
}


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def detect_pitch(x, fs, fmin=70.0, fmax=1000.0, min_clarity=0.5):
    """Autocorrelation pitch estimate in Hz for a mono frame. 0.0 when unvoiced or unclear."""
    x = np.asarray(x, np.float64) - np.mean(x)
    N = 2 * len(x)
    r = np.fft.irfft(np.abs(np.fft.rfft(x, N)) ** 2)[: len(x)]
    if r[0] < 1e-9:
        return 0.0
    lo, hi = int(fs / fmax), min(int(fs / fmin), len(x) - 2)
    k = int(np.argmax(r[lo:hi])) + lo
    if r[k] / r[0] < min_clarity:
        return 0.0
    # parabolic refinement around the peak
    a, b, c = r[k - 1], r[k], r[k + 1]
    shift = 0.5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) != 0 else 0.0
    return fs / (k + shift)


def snap_midi(midi, key, scale):
    """Nearest note of the scale (key = 0..11, C = 0) to a fractional MIDI note."""
    pcs = {(key + s) % 12 for s in SCALES[scale]}
    cands = [n for n in range(int(midi) - 12, int(midi) + 13) if n % 12 in pcs]
    return min(cands, key=lambda n: abs(n - midi))


class Dynamics:
    """Level detector and gain computers for gate, compressor and limiter. One-pole filters, vectorised."""

    def __init__(self, fs):
        self.fs = fs
        self._z = {}

    def _pole(self, x, ms, key):
        a = math.exp(-1.0 / (self.fs * ms / 1000.0))
        y, self._z[key] = lfilter([1 - a], [1, -a], x, zi=self._z.get(key, np.zeros(1)))
        return y

    def level_db(self, x, release_ms):
        """Peak envelope in dB: fast attack (2 ms), slow release."""
        rect = np.abs(x)
        env = np.maximum(self._pole(rect, 2.0, "fast"), self._pole(rect, release_ms, "slow"))
        return 20 * np.log10(env + 1e-9)

    def gate_gain(self, level_db, threshold):
        """1 while the level is above threshold, 0 below, smoothed over 5 ms so it never clicks."""
        return self._pole((level_db > threshold).astype(float), 5.0, "gate")

    def comp_gain(self, level_db, threshold, ratio, makeup):
        """Linear gain: reduces everything above threshold by the ratio, then adds makeup gain."""
        over = np.maximum(level_db - threshold, 0.0) * (1 - 1 / ratio)
        reduction = self._pole(over, 10.0, "reduction")
        return 10 ** ((makeup - reduction) / 20)


class Autotune:
    """Detects pitch every block, then shifts the voice toward the nearest scale note.
    Pitch shift is a two-tap sliding delay with crossfade. Latency about W/2 + WMIN samples.
    shortcut: the sliding-delay shifter is off by about 5-15 % on big intervals (measured x1.85 for +12 st),
    upgrade to a phase-vocoder shifter when someone needs accurate transposition."""

    W = 1024      # grain length (21 ms at 48 kHz)
    WMIN = 256
    RING = 8192
    ANALYSIS = 2048

    def __init__(self, fs):
        self.fs = fs
        self.hist = np.zeros(self.ANALYSIS)
        self.buf = np.zeros(self.RING)
        self.w = 0
        self.s = 0.0          # sliding delay phase in [0, W)
        self.shift = 0.0      # current correction in semitones (smoothed)
        self.f0 = 0.0         # last detected pitch, for the UI
        self._blocks = 0

    def _target_shift(self, p):
        if self.f0 <= 0:  # unvoiced: no shift, so consonants are not pitched
            return 0.0
        midi = 69 + 12 * np.log2(self.f0 / 440.0)
        snap = p["strength"] * (snap_midi(midi, p["key"], p["scale"]) - midi) if p["strength"] > 0 else 0.0
        return snap + p["shift"]  # shift: manual transpose in semitones, added to the snap correction

    def process(self, x, p):
        n = len(x)
        self.hist = np.concatenate([self.hist[n:], x]) if n < len(self.hist) else x[-len(self.hist):].copy()
        if self._blocks % 4 == 0:  # pitch changes slowly: analysing every 4th block is enough
            self.f0 = detect_pitch(self.hist, self.fs)
        self._blocks += 1
        target = self._target_shift(p)
        self.shift += (target - self.shift) * 0.3  # smoothing: no zipper jumps
        idx = (self.w + np.arange(n)) % self.RING
        self.buf[idx] = x
        out = None
        if abs(self.shift) < 0.02:
            # Bypass with the same latency so switching does not jump in time
            d = self.W // 2 + self.WMIN
            out = self.buf[(idx - d) % self.RING]
            self.s = 0.0
        else:
            r = 2 ** (self.shift / 12)
            t = (self.s + (1 - r) * np.arange(n)) % self.W + self.WMIN
            tb = (t - self.WMIN + self.W / 2) % self.W + self.WMIN
            wa = 1 - np.abs(2 * (t - self.WMIN) / self.W - 1)
            wb = 1 - np.abs(2 * (tb - self.WMIN) / self.W - 1)
            out = wa * self._read(idx, t) + wb * self._read(idx, tb)
            self.s = (self.s + (1 - r) * n) % self.W
        self.w = (self.w + n) % self.RING
        return out

    def _read(self, idx, delay):
        pos = idx - delay
        i0 = np.floor(pos).astype(int)
        frac = pos - i0
        a = self.buf[i0 % self.RING]
        b = self.buf[(i0 + 1) % self.RING]
        return a + (b - a) * frac


class Delay:
    """Feedback delay. Delay is at least one block, so the whole block reads already-written samples."""

    def __init__(self, fs, max_ms=2000):
        self.fs = fs
        self.size = int(fs * max_ms / 1000) + 4096
        self.buf = np.zeros(self.size)
        self.w = 0
        self.zi = np.zeros(1)

    def process(self, x, ms, feedback, mix, damp=0.0):
        n = len(x)
        D = int(clamp(ms * self.fs / 1000, n, self.size - n - 1))
        idx = (self.w + np.arange(n)) % self.size
        tap = self.buf[(idx - D) % self.size]          # delayed signal, what the listener hears
        if damp > 0:
            fb, self.zi = lfilter([1 - damp], [1, -damp], tap, zi=self.zi)  # darker repeats
        else:
            fb = tap
        self.buf[idx] = x + feedback * fb
        self.w = (self.w + n) % self.size
        return (1 - mix) * x + mix * tap


class Effects:
    """Per-strip effect instances. Parameters live in a dict owned by the strip (single source of truth)."""

    def __init__(self, fs):
        self.autotune = Autotune(fs)
        self.echo = Delay(fs)
        self.delay = Delay(fs)
        self.gate = Dynamics(fs)
        self.comp = Dynamics(fs)

    def dynamics(self, x, p):
        """Gate and compressor run before the pitch and time effects, like a channel strip."""
        if p["gate"]["on"]:
            g = p["gate"]
            x = x * self.gate.gate_gain(self.gate.level_db(x, g["release"]), g["threshold"])
        if p["comp"]["on"]:
            c = p["comp"]
            x = x * self.comp.comp_gain(self.comp.level_db(x, 120.0), c["threshold"], c["ratio"], c["makeup"])
        return x

    def process(self, x, p):
        x = self.dynamics(x, p)
        if p["autotune"]["on"]:
            x = self.autotune.process(x, p["autotune"])
        if p["echo"]["on"]:
            e = p["echo"]
            x = self.echo.process(x, e["ms"], e["feedback"], e["mix"], e["damp"])
        if p["delay"]["on"]:
            d = p["delay"]
            x = self.delay.process(x, d["ms"], d["feedback"], d["mix"])
        return x


# Parameter spec: name -> (kind, default, lo, hi). Validated by the server before it reaches the DSP.
FX_SPEC = {
    "autotune": {"on": ("bool", False), "key": ("int", 0, 0, 11), "scale": ("choice", "chromatic", tuple(SCALES)),
                 "strength": ("float", 1.0, 0.0, 1.0), "shift": ("float", 0.0, -12.0, 12.0)},
    "echo": {"on": ("bool", False), "ms": ("float", 320.0, 20.0, 1000.0), "feedback": ("float", 0.4, 0.0, 0.9),
             "mix": ("float", 0.35, 0.0, 1.0), "damp": ("float", 0.4, 0.0, 0.9)},
    "delay": {"on": ("bool", False), "ms": ("float", 500.0, 5.0, 2000.0), "feedback": ("float", 0.3, 0.0, 0.9),
              "mix": ("float", 0.25, 0.0, 1.0)},
    "gate": {"on": ("bool", False), "threshold": ("float", -45.0, -80.0, 0.0), "release": ("float", 120.0, 10.0, 1000.0)},
    "comp": {"on": ("bool", False), "threshold": ("float", -20.0, -60.0, 0.0), "ratio": ("float", 3.0, 1.0, 20.0),
             "makeup": ("float", 0.0, 0.0, 24.0)},
}

# Master limiter: not a strip effect, lives on the bus. Same validation path.
LIMITER_SPEC = {"on": ("bool", False), "ceiling": ("float", -1.0, -12.0, 0.0)}


def default_fx():
    return {name: {k: v[1] for k, v in spec.items()} for name, spec in FX_SPEC.items()}


def default_limiter():
    return {k: v[1] for k, v in LIMITER_SPEC.items()}


def validate_fx(name, params):
    """Returns the cleaned params for one effect. Raises KeyError / ValueError on bad input."""
    spec = LIMITER_SPEC if name == "limiter" else FX_SPEC[name]
    clean = {}
    for k, val in params.items():
        kind = spec[k]
        if kind[0] == "bool":
            clean[k] = bool(val)
        elif kind[0] == "int":
            clean[k] = int(clamp(int(val), kind[2], kind[3]))
        elif kind[0] == "float":
            clean[k] = float(clamp(float(val), kind[2], kind[3]))
        elif kind[0] == "choice":
            if val not in kind[2]:
                raise ValueError(f"{k} inconnu : {val}")
            clean[k] = val
    return clean
