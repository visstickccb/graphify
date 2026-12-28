"""Makes mots.bin, the network of "Mot magique" (Words.h): a word said becomes 96 numbers, near each other for the same word.

  g++ -O2 -shared -fPIC -o feat.so feat.cpp     with feat.cpp:
      #include "Words.h"
      extern "C" int mel(const float* x, int n, uint8_t* out) { static thread_local vx::words::Ear e; int f = 0; for (int i = 0; i + vx::words::kWin <= n; i += vx::words::kHop) e.of(x + i, out + vx::words::kMel * f++); return f; }
  python mots.py corpus fr        45 min: the French words of the Multilingual Spoken Words Corpus (CC BY 4.0), as the app sees them
  python mots.py train fr 45      45 min on 4 cores: net.pt
  python mots.py export mots.bin

Needs torch, numpy, scipy, soundfile. tests/words_test.h then checks the result on real voices; the words of that test are never learnt here.
"""
import collections, ctypes, io, json, math, multiprocessing as mp, os, struct, subprocess, sys, tarfile, time
import numpy as np

HERE = os.getcwd()
HELD_BACK = set("bed bird cat dog down eight five four go happy house left marvin nine no off on one right seven sheila six stop three tree two up wow yes zero "
                "marvine martin sheyla non oui nope gogo stops stoppe stopp apic hop trois deux un sis cette".split())


def picture(x):
    lib = ctypes.CDLL(HERE + "/feat.so"); lib.mel.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]
    x = np.ascontiguousarray(x[:16000] if len(x) >= 16000 else np.pad(x, (0, 16000 - len(x))), np.float32); o = np.zeros((98, 32), np.uint8)
    lib.mel(x.ctypes.data, 16000, o.ctypes.data); return o


def work(batch):
    import soundfile as sf
    from scipy.signal import resample_poly
    r = []
    for word, b in batch:
        try:
            x, f = sf.read(io.BytesIO(b), dtype="float32"); x = x[:, 0] if x.ndim > 1 else x
            r.append((word, picture(x if f == 16000 else resample_poly(x, 16000, f)).tobytes()))
        except Exception: pass  # a damaged recording among a million
    return r


def corpus(lang, most=100):
    """Read as it comes down: only the pictures of the sounds are kept"""
    p = subprocess.Popen(["curl", "-s", "--retry", "5", f"https://storage.googleapis.com/public-datasets-mswc/audio/{lang}.tar.gz"], stdout=subprocess.PIPE, bufsize=1 << 20)
    tar = tarfile.open(fileobj=p.stdout, mode="r|gz"); seen = collections.Counter(); index, words, labels = {}, [], []

    def batches():
        batch = []
        for m in tar:
            word = m.name.split("/")[-2] if m.name.endswith(".opus") else ""
            if not word or seen[word] >= most: continue
            seen[word] += 1; batch.append((word, tar.extractfile(m).read()))
            if len(batch) == 64: yield batch; batch = []
        yield batch
    with open(f"{HERE}/{lang}.u8", "wb") as out, mp.Pool(3) as pool:
        for r in pool.imap_unordered(work, batches()):
            for word, b in r:
                if word not in index: index[word] = len(words); words.append(word)
                labels.append(index[word]); out.write(b)
    np.save(f"{HERE}/{lang}.npy", np.array(labels, np.int32)); json.dump(words, open(f"{HERE}/{lang}.json", "w"), ensure_ascii=False); print(len(labels), "recordings,", len(words), "words")


def network():
    import torch.nn as nn, torch.nn.functional as F, torch

    class Net(nn.Module):
        def __init__(s, w=(24, 40, 64, 88)):
            super().__init__(); a, b, c, d = w
            plan = [(1, a, 5, 2), (a, a, 3, 1), (a, a, 3, 1), (a, b, 3, 2), (b, b, 3, 1), (b, b, 3, 1), (b, c, 3, 2), (c, c, 3, 1), (c, c, 3, 1), (c, c, 3, 1), (c, c, 3, 1), (c, d, 3, 2), (d, d, 3, 1), (d, d, 3, 1)]
            s.c = nn.ModuleList([nn.Conv2d(i, o, k, st, k // 2, bias=False) for i, o, k, st in plan] + [nn.Conv2d(d, 96, (2, 7), bias=False)]); s.b = nn.ModuleList([nn.BatchNorm2d(m.out_channels) for m in s.c])

        def forward(s, x):
            x = x.contiguous(memory_format=torch.channels_last); i = 0; f = lambda k, z: F.relu(s.b[k](s.c[k](z)))
            while i < len(s.c) - 1:
                m = s.c[i]
                if m.kernel_size[0] == 3 and m.in_channels == m.out_channels: x = x + f(i + 1, f(i, x)); i += 2
                else: x = f(i, x); i += 1
            return s.b[i](s.c[i](x))[:, :, 0, 0]
    return Net()


def seen_by_net(x):  # as Net::of does in Words.h
    import torch
    x = x.float(); x = torch.maximum(x, x.amax((1, 2), keepdim=True) - 110).clamp_min(0); return ((x - x.mean((1, 2), keepdim=True)) / 40).transpose(1, 2).unsqueeze(1)


def spoil(x):
    """Another speed, voice, microphone, loudness; a noise, someone else far away, a noise remover. 1 step = 0.4 dB"""
    import torch, torch.nn.functional as F
    n = len(x); x = x.float(); t = torch.linspace(-1, 1, 98); u = lambda a, b, *s: torch.empty(n, *s).uniform_(a, b); speed, shift, voice = u(.82, 1.22), u(-.14, .14), u(.93, 1.07)
    gx = (torch.linspace(-1, 1, 32)[None] + 1) * voice[:, None] - 1; gy = t[None] * speed[:, None] + shift[:, None]
    x = F.grid_sample(x[:, None], torch.stack([gx[:, None, :].expand(n, 98, 32), gy[:, :, None].expand(n, 98, 32)], -1), mode="bilinear", padding_mode="border", align_corners=True)[:, 0]
    x = x + u(-35, 35, 1, 1) + F.interpolate(torch.randn(n, 1, 5) * 7, size=32, mode="linear", align_corners=True)
    out = ((t[None] + shift[:, None]).abs() > u(.45, 1.05, 1)) & (torch.rand(n, 1) < .7); x = torch.where(out[:, :, None], x.amin(1, keepdim=True), x)  # the word alone, as Cutter gives it
    p = 10 ** (x / 25); top = p.mean((1, 2), keepdim=True); tilt = torch.exp(F.interpolate(torch.randn(n, 1, 4) * 1.2, size=32, mode="linear", align_corners=True)) * 10 ** u(-3.2, -.5, 1, 1)
    noise = top * tilt * torch.empty(n, 98, 32).exponential_(); other = p[torch.randperm(n)]; other = other / other.mean((1, 2), keepdim=True) * top * 10 ** u(-3.5, -1, 1, 1); which = torch.rand(n, 1, 1); none = torch.zeros(1)
    p = p + torch.where(which < .55, noise, none) + torch.where(which > .75, other, none); p = torch.where(torch.rand(n, 1, 1) < .4, (p - top * tilt * u(.3, 3, 1, 1)).clamp_min(0), p)
    return (25 * torch.log10(p + 1e-3)).clamp(0, 255)


def train(langs, minutes):
    """As it is used: three takes of a word make its print, a fourth has to find it among 95 other words. Plus telling all the words apart"""
    import torch, torch.nn as nn, torch.nn.functional as F
    xs, ys, base = [], [], 0
    for lang in langs:
        words = json.load(open(f"{HERE}/{lang}.json")); y = np.load(f"{HERE}/{lang}.npy"); x = np.memmap(f"{HERE}/{lang}.u8", np.uint8, "r").reshape(-1, 98, 32)[:len(y)]; n = np.bincount(y, minlength=len(words))
        good = np.array([n[i] >= 12 and len(w) >= 3 and w.lower() not in HELD_BACK for i, w in enumerate(words)]); new = np.cumsum(good) - 1; g = np.flatnonzero(good[y]); xs.append(np.array(x[g])); ys.append(new[y[g]] + base); base += int(good.sum())
    X = torch.from_numpy(np.concatenate(xs)); Y = np.concatenate(ys); order = torch.from_numpy(np.argsort(Y, kind="stable")); many = torch.from_numpy(np.bincount(Y, minlength=base)); first = torch.cumsum(many, 0) - many
    torch.manual_seed(2); net = network().to(memory_format=torch.channels_last); centres = nn.Parameter(torch.randn(base, 96) * .1); scale = nn.Parameter(torch.tensor(2.7)); print(len(X), "recordings,", base, "words", flush=True)
    opt = torch.optim.AdamW([{"params": net.parameters(), "weight_decay": 2e-3}, {"params": [centres], "weight_decay": 1e-4}, {"params": [scale], "weight_decay": 0}], lr=3e-3, fused=True)
    P, K, step, start, same = 96, 4, 0, time.time(), torch.arange(96)
    while (a := (time.time() - start) / (minutes * 60)) < 1:
        for g in opt.param_groups: g["lr"] = 4e-3 * min(1, (step + 1) / 300) * (.5 + .5 * math.cos(math.pi * a)) + 1e-5
        q = torch.randperm(base)[:P]; i = order[first[q][:, None] + (torch.rand(P, K) * many[q][:, None]).long()].T.reshape(-1); y = q.repeat(K)
        with torch.autocast("cpu", torch.bfloat16): e = net(seen_by_net(spoil(X[i])))
        e = F.normalize(e.float()); v = e.view(K, P, 96); loss = 0; hits = 0
        for k in range(K):
            s = v[k] @ F.normalize(v.sum(0) - v[k]).T; loss = loss + F.cross_entropy((s - .1 * min(1, a * 4) * torch.eye(P)) * scale.exp().clamp(max=40), same) / K; hits += (s.argmax(1) == same).float().mean().item() / K
        far = (e @ F.normalize(centres).T).scatter_add(1, y[:, None], torch.full((len(y), 1), -.15 * min(1, max(0, a * 4 - .4)))); loss = loss + .5 * F.cross_entropy(far * 22, y, label_smoothing=.05)
        opt.zero_grad(); loss.backward(); opt.step(); step += 1
        if step % 500 == 0: print(step, int(time.time() - start), "s", round(loss.item(), 2), f"{hits * 100:.0f} % found", flush=True)
    torch.save(net.state_dict(), HERE + "/net.pt")


def export(path):
    """8 bits a weight, in the order Net::load reads them"""
    import torch
    net = network(); net.load_state_dict(torch.load(HERE + "/net.pt")); net.eval(); o = b""
    for c, b in zip(net.c, net.b):
        g = b.weight / torch.sqrt(b.running_var + b.eps); w = (c.weight * g.view(-1, 1, 1, 1)).detach().numpy(); d = (b.bias - b.running_mean * g).detach().numpy(); o += struct.pack("<7i", c.in_channels, c.out_channels, *c.kernel_size, *c.stride, 1)
        for k in range(len(w)): s = max(float(np.abs(w[k]).max()) / 127, 1e-9); o += struct.pack("<2f", s, d[k]) + np.round(w[k] / s).astype(np.int8).tobytes()
    open(path, "wb").write(o); print(len(o), "bytes")


if __name__ == "__main__":
    what, *more = sys.argv[1:] or ["?"]
    if what == "corpus": corpus(more[0])
    elif what == "train": train(more[0].split(","), float(more[1]))
    elif what == "export": export(more[0])
    else: print(__doc__)
