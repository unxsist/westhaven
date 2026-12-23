# The weakest ones made better (23 December, morning): rain on cloth, the aquarium, thunder (three more), the buoy.
from maak15 import *
from maak13 import own
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def doek():
    s = 18.; x = high(clip(117625), 220, 1); y = high(clip(348024), 220, 1); g = rng("doek"); dr = np.zeros(int(s * SR))
    for t in g.uniform(0, s, 620): ring(dr, knock(g.uniform(150, 340), .05, f"dk{int(t * 7) % 24}", 900), t, -3 - 14 * g.random())
    b = .55 * peak(grains(low(x, 2600, 1), s, "dka", 1.4, 4)) + .5 * peak(grains(low(y, 2200, 1), s, "dkb", 1.1, 4)) + .75 * peak(dr)
    return [save("regen_doek", dull(b, 2200, 1), -20.5, circle=True)]
@make
def aqua():
    s = 12.; x = band(clip(139768), 260, 2600, 1); y = band(clip(139769), 200, 2000, 1); t = T(s)
    b = peak(grains(pitch(x, 1.15), s, "aqa", 1.6, 4)) + .35 * peak(grains(y, s, "aqb", .7, 3)) + .10 * peak(np.sin(2 * np.pi * 100 * t) + .4 * np.sin(2 * np.pi * 200 * t + 1) + .15 * np.sin(2 * np.pi * 300 * t))
    return [save("aquarium", dull(b, 1700, 1), -26, circle=True)]
@make
def donder():
    a = low(high(clip(194849), 28, 1), 1500, 1); b = low(high(clip(234736), 28, 1), 900, 1); n = lambda x, s, up, down: x[:int(s * SR)] * env(min(s, len(x) / SR), (0, -40), (up, 0), (min(s, len(x) / SR) - down, -2), (min(s, len(x) / SR), -48))[:len(x[:int(s * SR)])]
    near_ = n(part(a, 2.55, None, .002, .1), 9., .02, 4.5); mid = n(part(pitch(a, .88), 4.4, None, .02, .1), 8.5, .25, 4.5); far_ = n(pitch(b, .9), 10., 1., 4.)
    return [save("thunder_1_2", mix((peak(near_), 0, 0), (boom(58, 30, 1.6, .45), .02, -6)), -15.5, -3.5), save("thunder_3_2", peak(mid), -16.5, -3.5), save("thunder_2_2", peak(far_), -23), save("thunder_2_3", peak(low(n(part(pitch(a, .76), 6., None, .05, .1), 9., .9, 5.), 420, 1)), -23)]
@make
def boei_():
    r = []; wa = low(high(own("bed_oever"), 200, 1), 1500, 1)
    for i, (f, ts) in enumerate(((392, (0, 1.12, 1.55)), (415, (0, .72, 1.9)), (370, (0, 1.4)))):
        be = mix(*[(modes(3., f, [(1, 0, 2.2), (2.02, -7, 1.2), (2.76, -12, .8), (4.1, -19, .4), (.5, -13, 2.)], .004, f"bu{i}{j}"), t, -2.2 * j) for j, t in enumerate(ts)], *[(knock(210, .05, f"bv{i}{j}", 1100), t, -10) for j, t in enumerate(ts)])
        s = len(be) / SR; a = (3 + 5 * i) % max(1, len(wa) / SR - s - .1); w = peak(part(wa, a, a + s, .3, 1.)); r.append(hall(low(mix((peak(be), 0, 0), (w * env(s, (0, -40), (.5, 0), (s * .6, -4), (s, -44))[:len(w)], 0, -13)), 1700, 1), 1.6, -13, 1300, .07))
    return many("boei", r, -21)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
