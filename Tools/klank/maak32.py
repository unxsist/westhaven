# Ticks inside a sound, found on 24 December by tmp/tikken.py: a dry tone cut off before the room took over, a lone knock in a bed that came back every round. Calculated or made out of what is there; nothing bought.
from maak31 import *
import importlib.util, wave
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def ebb(y, part=.3):
    n = int(len(y) * part); y = y.copy(); y[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2; return y
@make
def dorpsspeelgoed():
    "The instruments on the squares (gevel made them, Tools/gevel/klanken.py): the dry tone dies out by itself now, and each is as loud as the stand-in its gain was chosen with (they were 2 to 11 dB louder)."
    q = importlib.util.spec_from_file_location("dorpklanken", OUT.parents[1] / "Tools/gevel/klanken.py"); m = importlib.util.module_from_spec(q); q.loader.exec_module(m); room = m.room; m.room = lambda y, *a, **k: room(ebb(y), *a, **k); r = []
    for f, n, lufs in ((m.trommel, 3, -17), (m.gong, 2, -19), (m.alphoorn, 3, -15), (m.schelp, 2, -15), (m.ijs, 2, -18), (m.plank, 2, -17), (m.kruik, 2, -18), (m.tulp, 2, -19), (m.molen, 2, -18), (m.pudding, 2, -18)):
        for k in range(n): r.append(save(f"dorp_{f.__name__}" + (f"_{k + 1}" if k else ""), resample(f(k), m.SR, SR), lufs, -3., 44100, ends=(.0007, .06)))
    return r
@make
def afgekapt():
    b = bird(clip(338824), 1500, 7000, 2.4); b = trim(b, -26, -32)
    return there("modderbel", [outside(pops(1.3, c, 240, 640, f"mp{c}", .05, 1.7), .5, -16, 1500, 2400) for c in (3, 5, 7, 4)], -26) + there("roofvogel", [hall(low(pitch(x, .8), 4000, 1), 2., -8, 2400, .08) for x in (b, again(b, .9))], -21)
@make
def miauw():
    f = KEPT / "cat_meow.wav"; x = read(f); c = int(1.2035 * SR); w = int(.012 * SR); s = low(x, 900, 2); k = np.zeros(len(x)); k[c - w:c + w] = np.hanning(2 * w) ** .3; y = x * (1 - k) + s * k
    return [save("cat_meow", y, loud(x)[0], None, rate_of(f), ends=(.0005, .01))]
def rate_of(f):
    with wave.open(str(f)) as h: return h.getframerate()
@make
def klappen():
    "No knock that he learns to wait for: what stands more than 9 dB over the bed for a few milliseconds keeps a third of what it had over that."
    r = []
    for k in ("bed_avond", "bed_haven", "bed_jachthaven", "bed_oever", "bed_winkelstraat", "bed_winterdorp", "bed_kolonie"):
        f = KEPT / f"{k}.wav"; x = read(f); n = len(x); w = int(.003 * SR); p = np.convolve(np.pad(x ** 2, w, mode="wrap"), np.ones(w) / w, "same")[w:-w]; e = 10 * np.log10(p + 1e-12); over = np.maximum(0, e - np.median(e) - 9.) * (2 / 3)
        g = int(.004 * SR); wide = np.pad(over, 2 * g, mode="wrap"); wide = np.max([np.roll(wide, s) for s in range(-g, g + 1, 24)], axis=0); h = np.hanning(2 * g + 1); y = x * lin(-np.convolve(wide, h / h.sum(), "same")[2 * g:-2 * g]); assert len(y) == n
        r.append(save(k, y, loud(x)[0], -3., rate_of(f), circle=True)); print(f"  {k}: loudest 3 ms {e.max() - np.median(e):.0f} dB over the bed, now {10 * np.log10(np.convolve(y ** 2, np.ones(w) / w, 'same').max() + 1e-12) - np.median(e):.0f}; touched {(over > .5).mean() * 100:.2f} % of the time")
    return r
@make
def ouderen():
    "Four older sounds that are still in use: the fire with needles just under its highest tone, a lone needle of a millisecond before the thunder, one clap right at the microphone in the cheering and in the applause."
    r = []
    for k, over_, hz, circle in (("fire_crackle", 11., 5200, True), ("crowd_cheer", 9., 0, False), ("applause_short", 9., 0, False), ("thunder_2", 0, 0, False)):
        f = OLD / f"{k}.wav"; x = read(f); l = loud(x)[0]
        if k == "thunder_2":
            c = int(1.6356 * SR); w = int(.003 * SR); s = low(x, 260, 2); q = np.zeros(len(x)); q[c - w:c + w] = np.hanning(2 * w) ** .25; y = x * (1 - q) + s * q
        else:
            y = dull(x, hz, 2) if hz else x; w = int(.003 * SR); m = "wrap" if circle else "edge"; e = 10 * np.log10(np.convolve(np.pad(y ** 2, w, mode=m), np.ones(w) / w, "same")[w:-w] + 1e-12); over = np.maximum(0, e - np.median(e[e > e.max() - 45]) - over_) * (2 / 3)
            g = int(.004 * SR); wide = np.pad(over, 2 * g, mode=m); wide = np.max([np.roll(wide, s_) for s_ in range(-g, g + 1, 24)], axis=0); h = np.hanning(2 * g + 1); y = y * lin(-np.convolve(wide, h / h.sum(), "same")[2 * g:-2 * g])
        y = y * lin(l - loud(y)[0]) if k != "thunder_2" else y; r.append(save(k, y, l, -1.5, rate_of(f), ends=(.0005, .01), circle=circle)); print(f"  {k}: {l:.1f} -> {loud(y)[0]:.1f} LUFS, highest {db(np.abs(x).max()):.1f} -> {db(np.abs(y).max()):.1f}")
    return r
KEPT = OUT.parents[1] / "bron/voor32"
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
