# His own steps: six different ones for every ground, cut from recordings.
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *

def takes(i, seconds, hp, lp, denoise):
    x = clip(i); o = onsets(x, .2, 7.); y = high(x, hp, 3)
    e = db(level(y, .02)); q = np.percentile(e, 12)
    if denoise:
        n = int(.02 * SR); quiet = np.concatenate([y[k * n:(k + 1) * n] for k in np.flatnonzero(e < np.percentile(e, 25))])
        y = clean(y, quiet, denoise)
    y = low(y, lp, 2); out = []
    for k, t in enumerate(o):
        end = min(seconds, (o[k + 1] - t - .015) if k + 1 < len(o) else 9.)
        if t < .05 or end < .16 or t + end > len(x) / SR: continue
        s = y[int(t * SR):int((t + end) * SR)]; v = level(s, .005); v = np.convolve(v, np.ones(3) / 3, "same"); at = int(v.argmax()) * .005
        start = max(0., at - .035); s = tidy(s[int(start * SR):], .008, min(.09, (end - start) * .5)); at -= start
        early = (s[:int((at + .12) * SR)] ** 2).sum() / ((s ** 2).sum() + 1e-12)      # one footfall, not two
        if len(s) < .1 * SR: continue
        out.append((loud(s, .1)[0] - 6 * (1 - early), s, at))
    return out

def thump(hz, seconds, gain):
    t = np.arange(int(.22 * SR)) / SR; return lin(gain) * np.sin(2 * np.pi * (hz * t - hz * .9 * t * t)) * np.exp(-t / seconds) * np.minimum(1, t / .004)

def ground(name, ids, seconds=.34, hp=110, lp=9000, body=(88, .034, -15), denoise=1.5, count=6, lufs=-24., rate=1., ring=None):
    pool = []
    for i in ids:
        t = takes(i, seconds, hp, lp, denoise)
        if not t: continue
        mid = np.median([a for a, *_ in t]); pool += [(abs(a - mid), s, at) for a, s, at in t if a > mid - 4]
    pool.sort(key=lambda p: p[0]); ats = [p[2] for p in pool[:26]]; pool = [p[1] for p in pool[:26]]
    if not pool: print(name, "nothing"); return []
    # The ones that differ most from each other.
    maps = [even(p, -20) for p in pool]; chosen = [0]
    A = likeness(maps)
    while len(chosen) < min(count, len(pool)): chosen.append(min((k for k in range(len(pool)) if k not in chosen), key=lambda k: A[k, chosen].max()))
    out = []; rng = np.random.default_rng(len(name))
    for k, c in enumerate(chosen):
        s = even(pool[c], -20, -1.); s = resample(s, int(SR * rate), SR) if rate != 1 else s
        if body: b = np.concatenate([np.zeros(int(max(0., ats[c] / rate - .004) * SR)), thump(body[0] * rng.uniform(.92, 1.08), body[1], body[2])]); m = np.zeros(max(len(s), len(b))); m[:len(s)] += s; m[:len(b)] += b; s = m
        if ring:                                           # the plate under his foot sings along
            from klei import modes, IRON
            q = modes(.45, ring[0] * rng.uniform(.9, 1.12), [(a, d, z * 1.6) for a, d, z in IRON], .001, k); at = int(max(0., ats[c] / rate - .002) * SR); m = np.zeros(max(len(s), at + len(q))); m[:len(s)] += s; m[at:at + len(q)] += low(q, 2600, 1) / np.abs(q).max() * np.abs(s).max() * lin(ring[1]); s = m
        v = s / np.abs(s).max() * lin(7.); s = np.tanh(v)            # a soft tread: the tick on top of it rounded off
        s = tidy(even(s, lufs, -3.), .002, .05); f = f"stap_{name}" + (f"_{k + 1}" if k else ""); write(OUT / f"{f}.wav", s, 44100); out.append((f, s))
    top = max(A[a, b] for a in chosen for b in chosen if a != b)
    print(f"{name:8s} pool {len(pool):2d}  kept {len(out)}  most alike {top:.2f}  length {np.mean([len(s) for _, s in out]) / SR:.2f}  centre {np.mean([centre(s) for _, s in out]):.0f}  loud {np.mean([loud(s, .1)[0] for _, s in out]):.1f}")
    return out

JOBS = {
 "steen": dict(ids=[418545, 273104], seconds=.3, lp=4800, body=(95, .03, -14)),
 "gras": dict(ids=[48248, 127955, 411148], seconds=.34, hp=260, lp=5800, body=(80, .035, -14)),
 "grind": dict(ids=[364702, 267499], seconds=.36, hp=170, lp=6200, body=(85, .035, -16)),
 "hout": dict(ids=[234860, 119914, 148853], seconds=.32, hp=90, lp=4800, body=(105, .04, -13)),
 "sneeuw": dict(ids=[231852, 382275], seconds=.38, hp=180, lp=5200, body=(75, .035, -16)),
 "zand": dict(ids=[244591, 379207], seconds=.36, hp=260, lp=3400, body=(72, .035, -12)),
 "metaal": dict(ids=[273104, 418545], seconds=.36, hp=130, lp=4200, body=(130, .05, -13), ring=(187, -9)),
 "modder": dict(ids=[30934, 249911], seconds=.34, hp=120, lp=4200, body=(70, .04, -12)),
 "blad": dict(ids=[421791, 106115], seconds=.38, hp=220, lp=6000, body=(80, .035, -15)),
 "zacht": dict(ids=[234855, 147375], seconds=.26, hp=120, lp=1800, body=(85, .035, -9)),
}
if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    want = sys.argv[2:] or list(JOBS)
    with ProcessPoolExecutor(3) as pool: r = [f.result() for f in [pool.submit(ground, n, **JOBS[n]) for n in want]]
    picture([p for g in r for p in g], sys.argv[1], cols=6, w=300, h=130, seconds=.45)
