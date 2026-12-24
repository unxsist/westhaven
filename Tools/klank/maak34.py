# KLANK 18: the elephant's rumble, the dragon's purr and the growl of the stories were rows of bare needles, twenty-five a second, each with an edge of one sample (seen on the tape of build 10).
# The pulse of a big throat is a soft hump, and the chest rings on until the next one. Same makers, same envelopes, same loudness; only `purr` is new, and only these six files are written.
import sys, numpy as np
import maak10, maak28
from maak10 import *
ONLY = {"dier_olifant_brom", "dier_draak_spin", "wonder_grom"}
def purr(s, f0, seed, form=((95, 1.), (190, .8), (330, .5), (560, .3)), rough=.18, q=6.):
    y = np.zeros(int(s * SR)); g = rng(seed); t = .0; w = slow(s, .7, seed + "w")
    while t < s - .03:
        i = int(t * SR); wide = int(SR * .0034 * (1 + .12 * g.standard_normal())); h = np.hanning(max(9, wide)); a = 1 + rough * g.standard_normal(); j = min(len(y), i + len(h)); y[i:j] += a * h[:j - i]
        k = min(len(y) - 1, i + int(SR * g.uniform(.006, .011))); j = min(len(y), k + len(h)); y[k:j] -= .5 * a * h[:j - k]; t += (1 + .05 * g.standard_normal()) / (f0 * (1 + .1 * w[min(i, len(w) - 1)]))
    f = np.fft.rfftfreq(2 * len(y), 1 / SR); Y = np.fft.rfft(y, 2 * len(y)); H = sum(a * (c / 120) ** .5 / (1 + 1j * q * (f / c - c / np.maximum(f, 1))) for c, a in form); return peak(np.fft.irfft(Y * H * (1 / (1 + (f / 900) ** 4)), 2 * len(y))[:len(y)])
for M, names in ((maak10, ("dier_groot", "dier_draak")), (maak28, ())):
    M.purr = purr; real = M.give
    M.give = lambda key, sounds, *a, real=real, **k: real(key, sounds, *a, **k) if key in ONLY else []
for M in (maak10, maak28):
    for n, f in M.ALL.items():
        src = open(M.__file__).read().split("def " + n + "(")[1].split("\n@make")[0]
        if any(f'"{k}"' in src for k in ONLY): print(n, [k for k, _ in f()])
