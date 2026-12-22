"""The ready-made sounds of Visxeur Audio, all synthesised here: nobody else's recording, free to stream.
python3 sons.py   (numpy + ffmpeg) writes assets/sons/*.ogg"""
import subprocess, sys
from pathlib import Path
import numpy as np

SR = 44100
rng = np.random.default_rng(7)
OUT = Path(__file__).parent / "sons"


def t(s): return np.arange(int(SR * s)) / SR
def phase(f): return 2 * np.pi * np.cumsum(f) / SR
def saw(f, n=24):
    p = phase(f)
    return sum(np.sin(p * k) / k * (f * k < SR / 2.2) for k in range(1, n)) * 0.6
def square(f, n=24):
    p = phase(f)
    return sum(np.sin(p * k) / k * (f * k < SR / 2.2) for k in range(1, n, 2))
def flat(f, s): return np.full(int(SR * s), float(f))
def noise(s): return rng.standard_normal(int(SR * s))
def decay(s, k): return np.exp(-t(s) * k)
def env(s, a=0.01, r=0.05):
    n = int(SR * s); e = np.ones(n); a, r = int(a * SR), int(r * SR)
    e[:a] = np.linspace(0, 1, a); e[n - r:] *= np.linspace(1, 0, r); return e
def band(x, lo, hi, soft=0.3):
    """Keeps lo..hi Hz, with soft edges."""
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR) + 1e-6
    g = 1 / (1 + (lo / f) ** (2 / soft)) if lo else 1
    return np.fft.irfft(X * g / (1 + (f / hi) ** (2 / soft)), len(x))
def moving(x, centre, q=2.0):
    """A band-pass whose centre moves (Hz per sample)."""
    out = np.zeros(len(x)); lo = bp = 0.0
    f = 2 * np.sin(np.pi * np.minimum(centre, SR / 6.5) / SR)
    for i, v in enumerate(x):
        lo += f[i] * bp; hi = v - lo - bp / q; bp += f[i] * hi; out[i] = bp
    return out
def at(parts, s):
    """parts: (seconds, sound) laid on a track of s seconds."""
    y = np.zeros(int(SR * s))
    for when, x in parts:
        i = int(when * SR); x = x[: max(0, len(y) - i)]; y[i:i + len(x)] += x
    return y
def room(x, s=0.5, wet=0.25, dark=5000):
    ir = band(noise(s), 200, dark) * decay(s, 6.0 / s); ir /= np.sqrt(np.sum(ir ** 2))
    n = len(x) + len(ir)
    return np.append(x, np.zeros(len(ir))) + wet * np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(ir, n), n)
def drive(x, k): return np.tanh(x / np.max(np.abs(x)) * k)
def bell(f, s, k=3.0, parts=((1, 1), (2.76, .5), (5.4, .25), (8.93, .12))):
    return sum(a * np.sin(2 * np.pi * f * r * t(s)) * decay(s, k * (0.6 + 0.4 * r)) for r, a in parts)
def note(n): return 440 * 2 ** ((n - 69) / 12)
def brass(f, s, a=0.03):
    n = int(SR * s); f = np.broadcast_to(f, n) * (1 + 0.004 * np.sin(2 * np.pi * 5.5 * t(s)) * np.clip(t(s) * 3 - 0.6, 0, 1))
    p = phase(f); bright = np.clip(t(s) / a, 0, 1) * (0.75 + 0.25 * decay(s, 3))
    return sum(np.sin(p * k) * np.exp(-k * (0.95 - 0.6 * bright)) for k in range(1, 16)) * env(s, a, 0.06)


def corne():
    one = lambda s: sum(saw(flat(f * d, s) * (1 + 0.03 * decay(s, 25)), 30) for f in (311, 392, 466) for d in (1, 1.006)) * env(s, .008, .06)
    return room(drive(at([(0, one(.16)), (.2, one(.16)), (.4, one(.16)), (.6, one(1.1))], 1.75), 2.6), .35, .15)
def faux():
    s = .8; return drive(square(flat(98, s)) + square(flat(103, s)) + .4 * saw(flat(196, s)), 1.6) * env(s, .004, .05)
def juste():
    return room(at([(0, bell(note(83), .5, 5)), (.13, bell(note(88), 1.3, 3.2))], 1.45), .5, .15)
def tada():
    chord = lambda ns, s: sum(brass(note(n), s) for n in ns)
    return room(at([(0, chord((55, 60, 64, 67), .17)), (.2, chord((55, 60, 64, 67), .1)), (.33, chord((60, 64, 67, 72, 76), 1.35) * 1.15),
                    (.33, band(noise(1.4), 3000, 14000) * decay(1.4, 3.2) * .5)], 1.8), .7, .25)
def triste():
    y = []
    for i, n in enumerate((62, 61, 60)): y.append((i * .42, brass(note(n - 5), .38) * np.clip(.65 + .35 * np.sin(2 * np.pi * 5 * t(.38)), 0, 1)))
    s = 1.5; f = note(54) * (1 - .05 * np.clip(t(s) - .4, 0, 1)) * (1 + .018 * np.sin(2 * np.pi * 6 * t(s)))
    y.append((1.26, brass(f, s) * (.7 + .3 * np.sin(2 * np.pi * 6 * t(s))) * np.minimum(1, 1.6 - t(s))))
    return room(at(y, 2.85), .5, .2)
def kick(f=52, s=.35): return np.sin(phase(f + 110 * decay(s, 40))) * decay(s, 11) + .2 * band(noise(s), 1500, 6000) * decay(s, 220)
def snare(s=.25): return .7 * np.sin(phase(190 + 60 * decay(s, 60))) * decay(s, 24) + band(noise(s), 900, 9000) * decay(s, 17) * .55
def crash(s=1.6): return (band(noise(s), 3500, 15000) + .5 * sum(np.sin(2 * np.pi * f * t(s)) for f in (3127, 4211, 5333, 6607, 7919)) * .25) * decay(s, 3.4) * .7
def badum(): return room(at([(0, snare() * .9), (.17, kick(70) * .9), (.38, kick()), (.38, snare() * .7), (.38, crash())], 1.9), .4, .12)
def applaudir():
    s = 3.6; y = np.zeros(int(SR * s))
    for _ in range(1500):
        when = rng.uniform(0, s - .05); amp = min(1, when / .25) * min(1, (s - when) / 1.6) ** 1.2 * rng.uniform(.25, 1)
        c = noise(.02) * decay(.02, rng.uniform(190, 420)); i = int(when * SR); f = rng.uniform(900, 2600)
        c = c * np.sin(2 * np.pi * f * t(.02) + rng.uniform(0, 6)) + .4 * c; y[i:i + len(c)] += amp * c
    return room(y, .6, .3)
def grillons():
    y = []
    for f, start, every in ((4350, 0, .62), (4720, .28, .71), (3980, .45, .93)):
        w = start
        while w < 3.4:
            for k in range(3): y.append((w + k * .055, np.sin(2 * np.pi * f * t(.04)) * np.hanning(int(SR * .04)) * (.9 if f == 4350 else .45)))
            w += every
    return at(y, 3.7) + .012 * band(noise(3.7), 300, 1200)
def boing():
    s = .85; f = 140 + 260 * (1 - np.exp(-t(s) * 6)) + 55 * np.sin(2 * np.pi * (15 - 6 * t(s)) * t(s)) * decay(s, 2.5)
    p = phase(f); return (np.sin(p + 2.2 * np.sin(p * 2.01) * decay(s, 3)) * decay(s, 4)) * env(s, .003, .1)
def prout():
    s = 1.05; walk = np.interp(t(s), np.linspace(0, s, 24), 74 + np.cumsum(rng.normal(0, 7, 24)) * .8 + np.linspace(18, -18, 24))
    f = np.clip(walk, 42, 130); flap = (np.sin(phase(f)) > .1 - .5 * t(s) / s).astype(float)
    x = flap * (.6 + .4 * band(noise(s), 0, 60)) + .25 * flap * noise(s)
    return drive(band(x - x.mean(), 70, 900) + .5 * band(x, 900, 2600), 1.8) * env(s, .01, .18) * np.interp(t(s), (0, .12, .7, s), (.7, 1, .8, .25))
def laser():
    y = []
    for i in range(3):
        s = .22; f = 380 + 2600 * decay(s, 17); y.append((i * .17, (np.sin(phase(f)) + .35 * square(f)) * decay(s, 13)))
    return room(at(y, .62), .25, .15)
def explosion():
    s = 2.6; n = noise(s); low = band(n, 25, 170) * 7 * decay(s, 1.9); mid = band(n, 170, 1300) * 2 * decay(s, 4.2); top = n * decay(s, 26) * .8
    return drive(low + mid + top + 2 * np.sin(phase(38 + 70 * decay(s, 14))) * decay(s, 3.5), 2.4) * env(s, .001, .6)
def sirene():
    s = 3.2; f = 980 - 330 * np.cos(2 * np.pi * t(s) / 1.6); p = phase(f)
    return room((np.sin(p) + .45 * np.sin(2 * p) + .3 * np.sin(3 * p)) * env(s, .05, .3), .4, .18)
def alarme():
    one = lambda: drive(saw(np.interp(t(.75), (0, .5, .75), (300, 620, 640))) + .5 * saw(np.interp(t(.75), (0, .5, .75), (302, 626, 644))), 1.7) * env(.75, .02, .05)
    return room(at([(i * .92, one()) for i in range(3)], 2.75), .8, .3, 3500)
def scratch():
    f = lambda pts, s: np.interp(t(s), np.linspace(0, s, len(pts)), pts); y = []
    for w, s, pts, a in ((0, .13, (300, 1900, 700), .9), (.15, .1, (900, 2300, 500), .8), (.27, .34, (500, 2900, 1300, 180), 1)):
        c = f(pts, s); y.append((w, a * (moving(noise(s), c, 5) * 1.3 + .45 * saw(c * .33, 14)) * env(s, .006, .03)))
    return at(y, .7)
def gameover():
    y = []; w = 0
    for n, s in ((72, .16), (67, .16), (64, .16), (69, .13), (71, .13), (70, .13), (65, .5)):
        y.append((w, square(flat(note(n), s) * (1 + (.012 * np.sin(2 * np.pi * 7 * t(s)) if s > .4 else 0))) * env(s, .003, .03) * (decay(s, 2.5)))); y.append((w, .5 * square(flat(note(n - 12), s)) * env(s, .003, .03))); w += s + .015
    return at(y, w + .05)
def piece():
    return at([(0, square(flat(note(81), .07)) * env(.07, .002, .01)), (.07, square(flat(note(86), .55)) * decay(.55, 6.5))], .62)
def niveau():
    y = []
    for i, n in enumerate((60, 64, 67, 72, 76, 79, 84)): s = .09 if i < 6 else .6; y.append((i * .075, (square(flat(note(n), s)) + .4 * square(flat(note(n + 7 if i == 6 else n + 12), s))) * env(s, .002, .02) * decay(s, 3)))
    return room(at(y, 1.1), .3, .12)
def telephone():
    s = 1.15; hammer = (np.sin(2 * np.pi * 22 * t(s)) > 0).astype(float); hits = np.clip(np.diff(hammer, prepend=0), 0, 1); i = np.flatnonzero(np.abs(np.diff(hammer, prepend=0)) > .5)
    ring = np.zeros(int(SR * (s + .5)))
    for k, j in enumerate(i): b = bell(1180 if k % 2 else 1480, .4, 9, ((1, 1), (2.31, .6), (3.9, .4), (5.2, .2))); ring[j:j + len(b)] += b[: len(ring) - j]
    return room(at([(0, ring), (1.75, ring)], 3.4), .3, .1)
def roulement():
    s = 2.3; y = []; w = 0; k = 0
    while w < s: a = .25 + .75 * (w / s) ** 1.6; y.append((w, snare(.12) * a * rng.uniform(.8, 1))); w += .047 + rng.normal(0, .002); k += 1
    return room(at(y + [(s, crash() * 1.6), (s, kick() * 1.8), (s, snare() * 1.4)], s + 1.4), .5, .15)
def bip(): return np.sin(2 * np.pi * 1000 * t(.9)) * env(.9, .004, .01)
def souffle():
    s = .75; c = 250 + 3600 * np.sin(np.pi * np.clip(t(s) / s, 0, 1)) ** 2; return moving(noise(s), c, 1.6) * np.sin(np.pi * t(s) / s) ** 1.5
def gong():
    s = 4.2; x = sum(a * np.sin(2 * np.pi * f * t(s) * (1 - .002 * t(s)) + i) * decay(s, k) * (1 - g * decay(s, 9)) for i, (f, a, k, g) in enumerate(((98, 1, .8, 0), (147, .7, 1, .3), (203, .6, 1.1, .5), (287, .5, 1.3, .7), (391, .4, 1.5, .8), (523, .3, 1.9, .9), (711, .25, 2.3, .9))))
    return (x + band(noise(s), 400, 3000) * decay(s, 3) * .18) * env(s, .004, .5)
def canard():
    def coin(s, f0):
        f = f0 * (1 + .12 * np.sin(np.pi * t(s) / s)); x = saw(f, 40) + .15 * noise(s)
        return (moving(x, np.interp(t(s), (0, s * .3, s), (900, 1350, 900)), 5) + .8 * moving(x, flat(2500, s), 6)) * env(s, .015, .05)
    return at([(0, coin(.2, 235)), (.27, coin(.17, 225)), (.5, coin(.24, 210))], .8)
def coeur():
    b = lambda a, f: a * np.sin(phase(f + 38 * decay(.3, 30))) * decay(.3, 13)
    return at([(i * .9 + d, b(a, f)) for i in range(4) for d, a, f in ((0, 1, 46), (.27, .7, 54))], 3.5)
def violon():
    y = []; w = 0
    for n, s in ((76, .55), (74, .3), (72, .55), (71, .3), (69, 1.5)):
        f = note(n) * (1 + .007 * np.sin(2 * np.pi * 5.8 * t(s)) * np.clip(t(s) * 5, 0, 1)); x = saw(f, 26); x = band(x, 250, 3600) + .35 * band(x, 900, 1500)
        y.append((w, x * env(s, .07, .09))); w += s - .03
    return room(at(y, w + .1), .9, .35)
def basse():
    s = 2.4; f = 33 + 90 * decay(s, 5.5) + 1.5 * np.sin(2 * np.pi * 2 * t(s)); p = phase(f)
    return drive(np.sin(p) + .35 * np.sin(2 * p) + .4 * band(noise(s), 1000, 7000) * decay(s, 60), 3.2) * env(s, .002, .9)


def suspense():  # three low brass stabs, the last one held
    chord = lambda ns, s: sum(brass(note(n), s, .02) for n in ns)
    parts = [(0, chord((48, 51, 54), .3)), (.42, chord((45, 48, 51), .3)), (.9, chord((42, 45, 48, 54), 1.9) * np.linspace(1.15, .8, int(SR * 1.9)))]
    return room(at(parts + [(w, kick(48) * 1.6) for w in (0, .42, .9)], 3.0), 1.1, .45, 3000)


SONS = [corne, faux, juste, tada, triste, badum, applaudir, grillons, suspense, boing, prout, laser, explosion, sirene, alarme, scratch,
        gameover, piece, niveau, telephone, roulement, bip, souffle, gong, canard, coeur, violon, basse]

if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    for f in SONS:
        x = np.asarray(f(), dtype=float); x -= x.mean()
        quiet = np.abs(x) < np.max(np.abs(x)) * .002; last = len(x) - np.argmax(~quiet[::-1]); x = x[: min(len(x), last + 400)]
        # The same loudness for all, measured on the loudest third of a second, then no peak above -1 dB
        w = int(SR * .3); p = np.convolve(x ** 2, np.ones(w) / w, "same") if len(x) > w else np.array([np.mean(x ** 2)])
        x = x / np.sqrt(p.max()) * .2
        x = np.tanh(x * 1.12) / 1.12 if np.max(np.abs(x)) > .89 else x
        x = np.append(x * min(1, .89 / np.max(np.abs(x))), np.zeros(200))
        raw = (x * 32767).astype("<i2").tobytes()
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "s16le", "-ar", str(SR), "-ac", "1", "-i", "-", "-c:a", "libvorbis", "-q:a", "3", str(OUT / f"{f.__name__}.ogg")], input=raw, check=True)
        print(f"{f.__name__:10} {len(x) / SR:5.2f} s  peak {np.max(np.abs(x)):.2f}")
