# Small pieces that land after a crash (23 December): a splinter of glass and a bit of tin, where the game played a whole window and a whole clang for each. Calculated, nothing bought.
from maak13 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def modes(fs, ds, gs, s, seed):
    "Something small that is struck: a few tones that belong together badly, each with its own ring."
    t = T(s); q = rng(seed); y = np.zeros(len(t))
    for f, d, g in zip(fs, ds, gs): y += g * np.sin(2 * np.pi * f * t + q.uniform(0, 6.28)) * np.exp(-t / d)
    n = int(.0012 * SR); y[:n] *= np.sin(np.linspace(0, np.pi / 2, n)) ** 2; return y
def falls(r, name, base, spread, ring, tick, hops, top, s):
    "It lands, hops two to four times, faster and softer each time, and lies still."
    L = []; at = .004; gap = r.uniform(*hops); g = 0.; f0 = base * 2 ** r.uniform(-.35, .35); k = r.integers(3, 6)
    ratio = np.array(spread) * (1 + .02 * r.standard_normal(len(spread)))
    for j in range(k):
        w = r.uniform(.35, 1., len(ratio)); y = modes(f0 * ratio * (1 + .012 * r.standard_normal()), np.array(ring) * (1 - .1 * j), w / np.arange(1, len(ratio) + 1) ** .5, .4, f"{name}{j}{f0:.0f}")
        n = peak(band(noise(.02, f"{name}n{j}{f0:.0f}"), *tick, 1) * np.exp(-T(.02) / .003)); L += [(peak(y), at, g), (n, at, g - 11)]
        at += gap; gap *= r.uniform(.52, .72); g -= r.uniform(3.5, 6.5)
    y = low(mix(*L), top, 1)[:int(s * SR)]; return near(tidy(y, .001, .08), .22, -19)
@make
def glas():
    return give("glas_tik", [falls(rng(f"glas{i}"), f"gt{i}", 2350, (1., 1.59, 2.31, 3.12), (.075, .055, .035, .02), (1800, 6500), (.07, .13), 5200, .62) for i in range(6)], -24)
@make
def blik():
    return give("blik_tik", [falls(rng(f"blik{i}"), f"bt{i}", 640, (1., 1.83, 2.67, 3.91, 5.3), (.06, .05, .035, .024, .015), (700, 3200), (.09, .16), 3600, .75) for i in range(6)], -24)
if __name__ == "__main__":
    for k in sys.argv[1:] or ALL: print(k, ALL[k]())
