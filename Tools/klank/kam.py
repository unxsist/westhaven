# How clearly the orders of an engine stand out above its noise, per band: real against built
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *
def comb(x, N=4096):
    k = max(1, (len(x) - N) // 2048); F = db(np.abs(np.fft.rfft(np.stack([x[i * 2048:i * 2048 + N] * np.hanning(N) for i in range(k)]), axis=1)) + 1e-9); lvl = F[:, 5:400].max(1); F = F[lvl > np.percentile(lvl, 40)]
    f = np.arange(N // 2 + 1) * SR / N; r = []
    for a, b in ((60, 400), (400, 900), (900, 1600), (1600, 2600), (2600, 4000)):
        q = F[:, (f >= a) & (f < b)]; r.append(np.mean(np.percentile(q, 95, axis=1) - np.percentile(q, 35, axis=1)))
    return r
show = lambda n, x: print(f"{n:22s}", " ".join(f"{v:5.1f}" for v in comb(x)), f" centre {centre(x):.0f}")
for n in ("339703", "162499", "339137", "205505", "119449", "181187", "156203", "156204", "119455", "202809"): show("real " + n, clip(n))
for n in ("v12", "v8", "f1", "zes", "cross", "vracht"): show("built " + n, read(OUT / f"motor_{n}.wav"))
