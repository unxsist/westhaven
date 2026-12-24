"""The voices of the toys on the squares of the hamlets, made here out of sines and noise: no recordings, nobody's rights. Mono, 16 bit, 44.1 kHz, into Art/Sounds.
Each one is made at the lowest note of its toy; the game plays it faster for the higher ones (up to an octave and a half), so they are bright enough to bear that.
    python klanken.py <folder>"""
import sys, wave
import numpy as np
SR = 44100
rng = np.random.default_rng(12)


def t_(s): return np.arange(int(SR * s)) / SR
def env(t, attack, decay): return np.minimum(1, t / attack) * np.exp(-t / decay)
def noise(n, lo, hi):
    f = np.fft.rfft(rng.standard_normal(n)); q = np.fft.rfftfreq(n, 1 / SR)
    f *= (1 / (1 + (lo / np.maximum(q, 1)) ** 6)) * (1 / (1 + (q / hi) ** 6)); y = np.fft.irfft(f, n)
    return y / np.abs(y).max()
def room(y, tijd=.9, nat=.16, pre=.012, hoog=5200):
    """A little space round it: outdoors between houses, no hall. The dry tone dies away in its last third, or the edge where it stops is a tick."""
    n = int(len(y) * .3); y = y.copy(); y[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2
    n = int(SR * tijd); h = rng.standard_normal(n) * np.exp(-np.arange(n) / SR / (tijd * .22)); f = np.fft.rfft(h); q = np.fft.rfftfreq(n, 1 / SR); h = np.fft.irfft(f / (1 + (q / hoog) ** 2), n)
    h /= np.sqrt((h ** 2).sum()); m = len(y) + n; w = np.fft.irfft(np.fft.rfft(y, m) * np.fft.rfft(h, m), m); w = np.roll(w, int(SR * pre)); d = np.zeros(m); d[:len(y)] = y
    return d + nat * w
def klaar(y, top=.86, uit=.25):
    y = y - y.mean(); n = int(SR * uit); y[-n:] *= np.linspace(1, 0, n) ** 2; y[:32] *= np.linspace(0, 1, 32); return y / np.abs(y).max() * top


def trommel(k):
    """A big hide drum of about 98 Hz: the pitch falls as the skin comes to rest."""
    t = t_(1.6); f0 = 98.; f = f0 * (1 + .55 * np.exp(-t / .022) + .06 * np.exp(-t / .12)); ph = 2 * np.pi * np.cumsum(f) / SR
    y = np.sin(ph) * env(t, .0015, .34)
    for r, a, d in ((1.594, .42, .16), (2.136, .30, .12), (2.296, .20, .10), (2.653, .16, .08), (3.6, .10, .05)): y += a * np.sin(ph * r + k) * env(t, .001, d)
    y += .55 * noise(len(t), 250, 3200) * env(t, .0006, .013 + .004 * k) + .20 * noise(len(t), 90, 420) * env(t, .002, .07)
    return klaar(room(np.tanh(y * 1.25), .7, .14))


def gong(k):
    """A bronze disc of 70 cm: it swells after the stroke, and the high ones wander."""
    t = t_(5.2); y = np.zeros(len(t))
    for i, (f, a, d, na) in enumerate(((98, 1., 3.1, .004), (147.3, .55, 2.6, .01), (196.9, .75, 2.4, .02), (261, .45, 2.0, .05), (311, .5, 1.8, .09), (389, .42, 1.6, .13), (466, .36, 1.35, .17), (587, .34, 1.2, .20), (733, .26, 1.0, .22), (911, .22, .85, .24), (1174, .18, .7, .24), (1540, .13, .55, .22), (2110, .09, .42, .20), (2900, .05, .30, .18))):
        zw = .8 + i * .23; y += a * np.sin(2 * np.pi * f * (1 + .0006 * k) * t + .9 * np.sin(2 * np.pi * zw * t) * .5 + i) * (1 - np.exp(-t / na)) * np.exp(-t / d)
    y += .16 * noise(len(t), 1800, 7500) * (1 - np.exp(-t / .05)) * np.exp(-t / .55) + .35 * np.sin(2 * np.pi * 82 * t) * env(t, .002, .09)
    return klaar(room(np.tanh(y * .55), 1.4, .16), .84, .9)


def alphoorn(k):
    """Seven metres of wood, two notes of its natural row: it speaks slowly and swells."""
    t = t_(3.0 if k else 2.6); f0 = 174.6; f = np.full(len(t), f0)
    if k == 1: f = f0 * np.where(t > 1.05, 1.5, 1.); f = np.convolve(np.pad(f, 700, mode="edge"), np.ones(1401) / 1401, "valid")[:len(t)]
    if k == 2: f = f0 * np.where(t > 1.5, 1., np.where(t > .7, 1.2599, 1.)); f = np.convolve(np.pad(f, 700, mode="edge"), np.ones(1401) / 1401, "valid")[:len(t)]
    f = f * (1 + .0045 * np.sin(2 * np.pi * 4.6 * t) * np.clip((t - .5) / .6, 0, 1)) * (1 - .05 * np.exp(-t / .035)); ph = 2 * np.pi * np.cumsum(f) / SR
    L = np.clip(t / .16, 0, 1) ** 1.4 * np.clip((t[-1] - .12 - t) / .42, 0, 1) ** .8 * (.82 + .18 * np.sin(np.pi * t / t[-1])); y = np.zeros(len(t))
    for h in range(1, 15): y += np.sin(ph * h + h * .7) * (1. / h ** .75) * np.exp(-((h - 2.4) / 4.6) ** 2) * L ** (1 + .32 * (h - 1))
    y += .035 * noise(len(t), 500, 2600) * L
    return klaar(room(y, 1.6, .24, .03), .82, .4)


def schelp(k):
    """A shell as a horn: one round, a little hoarse note that bends up when he starts."""
    t = t_(2.2); f = 233.1 * (1 - .16 * np.exp(-t / .07)) * (1 + .007 * np.sin(2 * np.pi * 5.2 * t) * np.clip((t - .35) / .5, 0, 1)) * (1 - .10 * np.clip((t - 1.65) / .4, 0, 1) ** 2); ph = 2 * np.pi * np.cumsum(f) / SR
    L = np.clip(t / .09, 0, 1) * np.clip((t[-1] - .10 - t) / .36, 0, 1); y = np.sin(ph) * L + .46 * np.sin(2 * ph + .4) * L ** 1.3 + .24 * np.sin(3 * ph + 1) * L ** 1.7 + .08 * np.sin(4 * ph) * L ** 2 + .04 * np.sin(5 * ph) * L ** 2
    y *= 1 + .10 * np.sin(ph * .5 + k); y += .10 * noise(len(t), 300, 1900) * L
    return klaar(room(y, 1.2, .20, .02), .84, .3)


def ijs(k):
    """Ice that is tapped: glass, with a crack at the start and a long clear tail."""
    t = t_(2.6); y = np.zeros(len(t))
    for r, a, d in ((1, 1., .95), (1.003, .5, 1.1), (2.76, .42, .50), (5.40, .24, .26), (8.93, .12, .14), (.5, .16, .6)): y += a * np.sin(2 * np.pi * 523.25 * r * t + r) * env(t, .0012, d)
    y += .30 * noise(len(t), 3500, 11000) * env(t, .0004, .006 + .003 * k) + .05 * noise(len(t), 5000, 12000) * env(t, .02, .22)
    return klaar(room(y, 1.8, .26, .01, 9000), .80, .5)


def plank(k):
    """A key of a marimba as long as he is."""
    t = t_(1.5); y = np.zeros(len(t))
    for r, a, d in ((1, 1., .42), (3.93, .34, .11), (9.2, .13, .035), (2.0, .05, .20)): y += a * np.sin(2 * np.pi * 261.63 * r * t + r * k) * env(t, .0016, d)
    y += .22 * noise(len(t), 700, 5200) * env(t, .0005, .009)
    return klaar(room(y, .8, .14), .84)


def kruik(k):
    """A clay jar: the air in it says boop, the clay says tock."""
    t = t_(1.3); f = 146.8 * (1 + .30 * np.exp(-t / .045)); ph = 2 * np.pi * np.cumsum(f) / SR; y = np.sin(ph) * env(t, .006, .28) + .16 * np.sin(2 * ph) * env(t, .004, .12)
    for q, a, d in ((880, .20, .05), (1370, .14, .04), (2180, .08, .025)): y += a * np.sin(2 * np.pi * q * t + k) * env(t, .0006, d)
    y += .10 * noise(len(t), 900, 5000) * env(t, .0004, .008)
    return klaar(room(y, .7, .16), .84)


def tulp(k):
    """A flower that opens: a small celesta with a breath of air."""
    t = t_(1.9); y = np.zeros(len(t))
    for r, a, d in ((1, 1., .62), (2.0, .34, .40), (3.0, .22, .24), (4.17, .13, .16), (6.8, .07, .08)): y += a * np.sin(2 * np.pi * 523.25 * r * t + r) * env(t, .003, d)
    y += .07 * noise(len(t), 1800, 8000) * env(t, .05, .16)
    return klaar(room(y, 1.4, .26, .015, 8000), .78, .4)


def molen(k):
    """A prayer wheel: a soft bell over the rattle of the wood that goes round, slower and slower."""
    t = t_(2.8); y = np.zeros(len(t))
    for r, a, d in ((1, 1., 1.3), (2.32, .4, .8), (3.9, .24, .5), (5.6, .13, .3)): y += a * np.sin(2 * np.pi * 392 * r * t + r) * env(t, .002, d)
    a, s = .02, .075 + .01 * k
    while a < 2.3:
        i = int(a * SR); m = min(len(t) - i, 2600); e = np.arange(m) / SR; y[i:i + m] += .16 * (1 - a / 2.6) * (noise(m, 700, 3600) * np.exp(-e / .006) + .5 * np.sin(2 * np.pi * 620 * e) * np.exp(-e / .012)); a += s; s *= 1.075
    return klaar(room(y, 1.2, .18), .80, .4)


def pudding(k):
    """Jelly: boi-oi-oing, wet and round."""
    t = t_(1.2); w = 7.5 - .8 * k; f = 130.8 * (1 + .40 * np.exp(-t / .16) * np.sin(2 * np.pi * w * t + 1.2) + .20 * np.exp(-t / .05)); ph = 2 * np.pi * np.cumsum(f) / SR
    y = (np.sin(ph) + .35 * np.sin(2 * ph) + .22 * np.sin(3 * ph) + .10 * np.sin(4 * ph)) * env(t, .008, .36) * (1 + .5 * np.sin(2 * np.pi * w * t) * np.exp(-t / .3)) + .12 * noise(len(t), 300, 1500) * env(t, .01, .05)
    return klaar(room(y, .5, .10), .84)


if __name__ == "__main__":
    uit = sys.argv[1]
    for f, n in ((trommel, 3), (gong, 2), (alphoorn, 3), (schelp, 2), (ijs, 2), (plank, 2), (kruik, 2), (tulp, 2), (molen, 2), (pudding, 2)):
        for k in range(n):
            y = f(k); naam = f"{uit}/dorp_{f.__name__}{'' if not k else '_' + str(k + 1)}.wav"
            with wave.open(naam, "wb") as w: w.setnchannels(1), w.setsampwidth(2), w.setframerate(SR), w.writeframes((np.clip(y, -1, 1) * 32767).astype("<i2").tobytes())
            r = 20 * np.log10(np.sqrt((y ** 2).mean())); print(f"{naam.split('/')[-1]:24s} {len(y) / SR:5.2f} s  rms {r:6.1f} dB  top {np.abs(y).max():.2f}")
