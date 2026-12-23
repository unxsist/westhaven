# The second round of wishes of 23 December: the rude cushion and the hay (spel), Zoef the little plane and the giraffe crane (werf), piglet, milk, hen and mill (dorp). Nothing bought.
from maak13 import *
from maak18 import cavern
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def lips(points, s, seed, flap=17., how=.55, tight=3., rough=.10):
    "Two lips of rubber with air between them: a row of puffs whose pitch wavers, and that flap open and shut."
    t = T(s); f = np.interp(t, [p[0] for p in points], [p[1] for p in points]) * (1 + rough * np.resize(slow(s + .1, 11., seed), len(t))) * (1 + .5 * rough * np.resize(slow(s + .1, 31., seed + "q"), len(t)))
    ph = np.cumsum(f) / SR; y = np.maximum(0, np.sin(2 * np.pi * ph)) ** tight; y = y - low(y, 25, 1)
    fl = np.cumsum(flap * (1 + .35 * np.resize(slow(s + .1, 5., seed + "f"), len(t)))) / SR; g = 1 - how * (.5 + .5 * np.sin(2 * np.pi * fl)) ** 2
    air_ = band(noise(s, seed + "a")[:len(t)], 300, 1500, 1) * np.maximum(0, np.sin(2 * np.pi * ph)); return peak(peak(y) + .16 * peak(air_)) * g
room = lambda x, s=.35, w=-17: near(low(high(x, 45, 1), 1700, 1), s, w)
@make
def scheet():
    A = [([(0, 96), (.25, 128), (.8, 88), (1.15, 62)], 1.15, ((.16, 105, 78), (.13, 92, 70)), 0), ([(0, 88), (.3, 122), (.9, 104), (1.3, 76), (1.62, 52)], 1.62, ((.14, 84, 66), (.2, 74, 50)), 0),
         ([(0, 128), (.2, 172), (.6, 118), (.95, 84)], .95, ((.1, 150, 118), (.1, 140, 108)), 0), ([(0, 92), (.35, 116), (.8, 90), (1.1, 118), (1.36, 300), (1.5, 430)], 1.5, ((.1, 330, 250), (.16, 96, 62)), 1)]; r = []
    for i, (pts, s, na, sq) in enumerate(A):
        e = env(s, (0, -20), (.035, 0), (s * .55, -2), (s - .09, -6 if not sq else -9), (s, -40)); at = s + .13; lay = [(boom(74 - 4 * i, 44, .4, .08), 0, -4), (peak(low(noise(.18, f"sk{i}"), 420, 1) * np.exp(-T(.18) / .05)), 0, -11), (lips(pts, s, f"sc{i}", 15 + 2.5 * i, .62) * e, .05, 0)]
        for j, (d, a, b) in enumerate(na): lay.append((lips([(0, a), (d, b)], d, f"sn{i}{j}", 24, .3) * env(d, (0, -24), (.02, 0), (d * .7, -4), (d, -40)), at, -3 - 2 * j)); at += d + (.17, .24, .1, .3)[i]
        r.append(room(mix(*lay)))
    return give("spel_scheet", r, -19)
@make
def hooi():
    st = high(own("straw_burst"), 260, 1); on = onsets(st, .05, 5)[:6] or [.02, .1, .2]; r = []
    for i in range(3):
        a = on[i % len(on)]; r.append(near(low(mix((boom(82 - 5 * i, 48, .36, .07), 0, -1), (peak(low(noise(.2, f"ho{i}"), 520, 1) * np.exp(-T(.2) / .05)), 0, -7), (peak(cap(pitch(part(st, max(0, a - .01), None, .004, .1), .82 + .07 * i), .55, .4)), .01, -3), (peak(cap(own(("kleren", "kleren_2", "kleren_3")[i]), .5, .35)), .2, -11), (peak(cap(pitch(own(("stap_blad", "stap_blad_3", "stap_blad_5")[i]), .85), .3, .2)), .42, -13)), 2800, 1), .25, -20))
    return give("spel_hooi", r, -21)
def prop(points, s, seed, tilt=.8, wow=6.):
    "A small friendly propeller that talks: harmonics of its beat through a mouth that opens and closes."
    t = T(s); f = np.exp(np.interp(t, [p[0] for p in points], np.log([p[1] for p in points]))) * (1 + .012 * np.resize(slow(s + .1, 9., seed), len(t))); m = np.interp(t, [p[0] for p in points], [p[2] for p in points]); ph = 2 * np.pi * np.cumsum(f) / SR; y = np.zeros(len(t))
    for k in range(1, 26): h = k * f; y += np.sin(k * ph + .7 * k) * k ** -tilt * (.25 + np.exp(-.5 * (np.log2(h / m) / .55) ** 2) * 1.6)
    return peak(y * (.72 + .28 * np.sin(ph / 2)) + .10 * peak(band(noise(s, seed + "n")[:len(t)], 300, 1400, 1)) * np.abs(y).mean() * 3)
@make
def zoef():
    Q = [([(0, 74, 420), (.22, 88, 620), (.42, 80, 500), (.7, 132, 1050)], .7), ([(0, 92, 700), (.15, 78, 480), (.36, 96, 640), (.66, 150, 1200)], .66), ([(0, 70, 380), (.12, 100, 760), (.24, 74, 420), (.36, 104, 800), (.74, 124, 980)], .74), ([(0, 100, 560), (.3, 118, 900), (.45, 104, 640), (.7, 160, 1150)], .7)]
    r = give("zoef_brabbel", [near(low(prop(p, s, f"zb{i}") * env(s, (0, -26), (.04, 0), (s - .12, -1), (s, -40)), 2300, 1), .25, -19) for i, (p, s) in enumerate(Q)], -21)
    J = [([(0, 90, 520), (.5, 190, 1100), (.8, 205, 1250), (1.6, 84, 480)], 1.6), ([(0, 80, 480), (.35, 150, 900), (.6, 178, 1000), (.85, 215, 1300), (1.7, 90, 460)], 1.7), ([(0, 104, 620), (.6, 222, 1350), (1., 180, 1000), (1.25, 150, 900), (1.6, 96, 520)], 1.6)]
    r += give("zoef_joepie", [near(low(prop(p, s, f"zj{i}") * env(s, (0, -26), (.06, -3), (s * .5, 0), (s - .3, -3), (s, -42)), 2500, 1), .4, -17) for i, (p, s) in enumerate(J)], -20)
    s = 2.; t = T(s); f = 45.; y = np.zeros(len(t)); q = rng("zm"); k5 = q.uniform(.75, 1.15, 5)                # five cylinders: every fifth puff is the same one again; 45 puffs a second... times two seconds goes round
    n = int(5 * round(f * s / 5)); u = T(.05)
    for i in range(n): ring(y, (np.sin(2 * np.pi * (142 + 9 * (i % 5)) * u) * np.exp(-u / .011) + .55 * np.sin(2 * np.pi * (345 + 14 * (i % 5)) * u) * np.exp(-u / .006)) * k5[i % 5], (i + .06 * q.normal()) * s / n, 0)
    blad = peak(steady(180, 900, s, "zm2", -4, 1)) * (.6 + .4 * np.sin(2 * np.pi * round(f * s) / s * t))
    return r + give("zoef_motor", dull(peak(y) + .36 * blad, 2200, 1), -20, circle=True)
@make
def giraf():
    x = [stem(300, "gi1", 2., ((0, 78), (.5, 92), (1.1, 84), (2., 74)), ((0, -30), (.2, 0), (1.5, -3), (2., -42)), .15), mix((stem(280, "gi2", 1.1, ((0, 82), (.4, 82), (1.1, 78)), ((0, -30), (.15, 0), (.8, -3), (1.1, -40)), .15), 0, 0), (stem(320, "gi3", 1.15, ((0, 104), (.5, 98), (1.15, 76)), ((0, -30), (.12, 0), (.8, -4), (1.15, -42)), .15), 1., -1))]
    return give("haven_giraf", [cavern(low(y, 900, 1), 1., -14, 700) for y in x], -21)
@make
def erf():
    r = []; va = high(raw("dier_varken"), 90, 1); on = [t for t in onsets(va, .16, 5) if t + .4 < len(va) / SR] or [.05, .6, 1.1, 1.6]; deep = lambda t: np.square(band(part(va, t, t + .3), 130, 900, 2)).sum() / (np.square(high(part(va, t, t + .3), 1500, 2)).sum() + 1e-3); on = sorted(sorted(on, key=lambda t: -deep(t))[:4])
    r += give("dorp_knor", [near(low(peak(cap(pitch(part(va, max(0, on[i % len(on)] - .012), on[i % len(on)] + .75, .004, .1), (1.28, 1.42, 1.2, 1.5)[i]), (.38, .3, .55, .34)[i], .14)), 3000, 1), .25, -20) for i in range(4)], -22)
    EMMER = [(1, 0, .35), (1.52, -5, .3), (2.24, -9, .22), (3.4, -15, .15)]; y = []
    for i, s in enumerate((.2, .24, .18, .22)):
        z = band(noise(s, f"me{i}"), 900, 3400, 1) * env(s, (0, -30), (.03, 0), (s * .7, -4), (s, -40)); y.append(near(low(mix((peak(z), 0, 0), (modes(.45, 640 + 35 * i, EMMER, .004, f"mf{i}"), .012, -11), (peak(pops(.16, 8, 600, 1500, f"mg{i}", .01)), .06, -12)), 3600, 1), .2, -21))
    r += give("dorp_melk", y, -25)
    x = low(high(own("hen_cluck"), 220, 1), 4000, 1); o = onsets(x, .1, 6)[:3] or [.01]; tok = [peak(cap(part(x, max(0, a - .008), a + .16, .003, .06), .14, .06)) for a in (o * 3)[:3]]; y = []
    def toook(a, b, c, s, k):                                    # the last word, long and proud
        t = T(s); f = np.interp(t, (0, .3 * s, .75 * s, s), (a, b, b * .97, c)) * (1 + .02 * np.sin(2 * np.pi * 27 * t)); ph = 2 * np.pi * np.cumsum(f) / SR
        return peak(sum(np.sin(n * ph + n) * n ** -.5 * (.2 + np.exp(-.5 * (np.log2(n * f / 1250) / .5) ** 2)) for n in range(1, 9)) * env(s, (0, -26), (.02, 0), (.7 * s, -2), (s, -40)) + .05 * noise(s, k))
    for i, v in enumerate((1., 1.13)): y.append(near(low(mix((pitch(tok[0], v), 0, -5), (pitch(tok[1], v), .2 + .02 * i, -4), (pitch(tok[2], v * 1.04), .4 + .05 * i, -3), (toook(330 * v, 520 * v, 400 * v, .42 + .06 * i, f"tk{i}"), .62 + .06 * i, -1)), 3400, 1), .3, -18))
    r += give("dorp_kip", y, -22)
    s = 8.; y = np.zeros(int(s * SR)); hk = [own("houtkraak"), own("houtkraak_2")]
    for i in range(2):
        z = band(noise(2.4, f"wk{i}"), 170, 1100, 1) * env(2.4, (0, -40), (1.1, 0), (1.5, -3), (2.4, -44)); ring(y, peak(z), 4. * i + .4, -1.5 * i); ring(y, peak(low(cap(pitch(hk[i], .72 + .08 * i), 1., .5), 1400, 1)), 4. * i + .1, -7 - 3 * i); ring(y, knock(92, .16, f"wl{i}", 420), 4. * i + 2.7, -10)
    return r + give("dorp_wieken", dull(y + .16 * peak(steady(90, 420, s, "wm", -4, 1)), 1900, 1), -23, circle=True)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
