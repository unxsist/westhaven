# The hidden director (wonder), the long adventure (tocht), his own room (thuis) and the reef (natuur-zuid), 23 December. Calculated or made out of what is there; nothing bought.
# Several of them are played faster or slower than they lie here, because the code was tuned with a stand-in: at(x, rate) makes the file so that it sounds as it was meant AT that rate.
from maak26 import *
from maak20 import blow
from maak23 import lips
from maak10 import purr
ALL = {}
def make(f): ALL[f.__name__] = f; return f
at = lambda x, rate: pitch(x, 1 / rate)
tooth = lambda s, a, b, seed, *pts: band(noise(s, seed), a, b, 1) * env(s, *pts)
EH = ((560, 170, 0), (1750, 300, -7), (2500, 400, -16)); OH = ((480, 150, 0), (860, 200, -6), (2300, 400, -26))
def creak(pts, s, seed, res=((520, 5), (980, 4), (1650, 3)), hz=2600):
    "Wood that sticks and slips: ticks that come faster and slower, through a board that sings along."
    q = rng(seed); y = np.zeros(int((s + .1) * SR)); t = 0.; X = [p[0] for p in pts]; F = [p[1] for p in pts]; tick = [peak(band(noise(.004, f"{seed}{k}"), 300, 3000, 1)) for k in range(4)]
    while t < s: ring(y, tick[int(q.integers(4))], t, -abs(q.normal(0, 2.5))); t += (1 + q.normal(0, .05)) / np.interp(t, X, F)
    for f, w in res: y = bell(peak(y), f, 14, .35 + .02 * w)
    return low(peak(y), hz, 1) * np.pad(env(s, (0, -30), (.05, -2), (s * .7, 0), (s, -40)), (0, max(0, len(y) - int(s * SR))), constant_values=0)[:len(y)]
def flaps(times, seed, a=250, b=1900, d=.07): return mix(*[(peak(band(noise(d * k, f"{seed}{i}"), a, b, 1) * env(d * k, (0, -24), (.012, 0), (d * k, -36))), t, g) for i, (t, k, g) in enumerate(times)])
def goose(k, d, seed):
    "One goose, close by (the recording is a whole flock): low, then the voice jumps up and honks through the nose."
    return peak(low(voice(((0, 285 * k), (.05, 300 * k), (.085, 455 * k), (d * .7, 440 * k), (d, 350 * k)), d, seed, ((900, 230, 0), (1550, 300, -4), (2600, 400, -12)), .15, .10, .012) * env(d, (0, -22), (.03, -7), (.09, 0), (d * .7, -2), (d, -42)), 2500, 1))
@make
def wonder():
    r = give("wonder_val", at(near(low(whistle(((0, 1450), (.5, 1420), (3.3, 330), (3.6, 300)), 3.6, "wv", .07) * env(3.6, (0, -40), (.5, -7), (2.8, 0), (3.6, -46)), 2600, 1), .9, -15), .62), -22)
    q_ = own("duck_quack_2"); d = .62; body = voice(((0, 150), (.08, 205), (.4, 165), (d, 120)), d, "rk", ((620, 130, 0), (1180, 200, -4), (2300, 350, -14)), .25, .10, .01) * env(d, (0, -26), (.03, 0), (.42, -2), (d, -42)); rasp = 1 + .45 * np.sign(np.sin(2 * np.pi * 46 * T(d))) * .6
    r += give("wonder_reuzenkwaak", hall(low(mix((peak(body * low(rasp, 400, 1)), 0, 0), (peak(cap(pitch(q_, .52), .5, .2)), .01, -4), (boom(110, 66, .3, .08), .01, -9)), 2300, 1), 1.0, -13, 1300, .04)[:int(1.5 * SR)], -19)
    r += give("wonder_kuiken", [near(low(mix(*[(whistle(((0, 1150 * k), (.05, 1720 * k), (.13, 1280 * k)), .14, f"ku{i}{j}", .12) * env(.14, (0, -26), (.02, 0), (.09, -3), (.14, -44)), a, g) for j, (a, g) in enumerate(P)]), 2800, 1), .25, -18) for i, (k, P) in enumerate(((1., ((0, 0), (.2, -2))), (1.09, ((0, 0),)), (.94, ((0, -3), (.17, 0), (.36, -4)))))], -23)
    s = 1.5; b = mix((peak(band(noise(s, "wb"), 190, 1500, 1) * env(s, (0, -26), (.05, 0), (.28, -3), (.9, -17), (s, -50))), 0, 0), (peak(bell(band(noise(s, "wb2"), 120, 700, 1), 230, 14, .4) * env(s, (0, -30), (.06, 0), (.35, -6), (.8, -40))), 0, -3), (peak(sprinkle([peak(drop(f, .012, 1.4)) for f in (700, 950, 1250, 1600)], 1.5, 60, lambda u: .25 + 1.1 * u ** 1.3, "wb3", (.8, 1.3), 7)), 0, -14)); r += give("wonder_blaas", hall(low(b, 2700, 1), 1.1, -16, 1500, .03)[:int(2.3 * SR)], -20)
    r += give("wonder_ster", near(low(mix((modes(.9, C(12), GLASS, .003, "ws"), 0, 0), (modes(.9, C(24), BAR, .005, "ws2"), .05, -9), (peak(whistle(((0, C(12)), (.09, C(19)), (.2, C(24))), .2, "ws3", 0) * env(.2, (0, -34), (.05, 0), (.2, -44))), 0, -13)), 3600, 1), .6, -16), -23)
    # A crooked little brass band that marches past: 8 bars of its own tune, tuba on one, horns on the after-beat, and one trumpet that is never quite with them.
    beat = .46; L = 16; s = L * beat * 2; y = np.zeros(int(s * SR)); q = rng("wf"); tune = ((0, 7, 1), (1, 9, .5), (1.5, 7, .5), (2, 4, 1), (3, 0, 1), (4, 5, 1), (5, 7, .5), (5.5, 5, .5), (6, 2, 2), (8, 7, 1), (9, 9, .5), (9.5, 11, .5), (10, 12, 1.5), (11.5, 9, .5), (12, 7, 1), (13, 11, 1), (14, 12, 1.6))
    chord = (0, 0, 5, 7, 0, 5, 7, 0)
    for i, (b_, n, l) in enumerate(tune + tuple((b_ + 16, n + (0 if k % 5 else 0), l) for k, (b_, n, l) in enumerate(tune))):
        for j, (det, late, g) in enumerate(((0, 0, -5), (.16, .035, -9))): ring(y, peak(blow(C(n + 12 * (b_ >= 16 and j == 1) - 0) * 2 ** (det / 12), l * beat * .86, f"wf{i}{j}", .8, .7)), b_ * beat + late + q.uniform(0, .02), g)
    for b_ in range(L * 2):
        c = chord[(b_ // 4) % 8]
        if b_ % 2 == 0: ring(y, peak(blow(C(c - 24 + (7 if b_ % 4 == 2 else 0)), beat * .7, f"wt{b_}", .5, .6)), b_ * beat, -4); ring(y, peak(boom(95, 58, .3, .07)), b_ * beat, -7)
        else:
            for n in (4, 7, 12 if c == 0 else 9): ring(y, peak(blow(C(c + n - 12 - 12 * (c > 4)), beat * .3, f"wh{b_}{n}", .6, .6)), b_ * beat + .01, -14)
            ring(y, peak(band(noise(.06, f"wq{b_ % 4}"), 900, 3200, 1) * np.exp(-T(.06) / .012)), b_ * beat, -17)
    r += give("wonder_fanfare", dull(low(y, 2600, 1), 3000, 1), -22, circle=True)
    s = 10.; t = T(s); y = sum(lin(g) * np.sin(2 * np.pi * round(f * s) / s * t + k) * (1 + .35 * np.sin(2 * np.pi * m / s * t + 2 * k)) for k, (f, g, m) in enumerate(((C(0), 0, 3), (C(0) + .7, -2, 2), (C(7), -5, 4), (C(12), -7, 5), (C(16), -11, 3), (C(24), -17, 7), (C(31), -22, 6), (C(-12), -6, 2)))); y = peak(y) + .10 * peak(steady(700, 2400, s, "wg", -4, 1) * np.clip(1 + .5 * slow(s, .8, "wg2"), .2, 2))
    return r + give("wonder_glans", dull(y, 2600, 1), -26, circle=True)
@make
def geheim():
    y = np.zeros(int(1.5 * SR)); q = rng("bel")
    for i in range(25):
        f = 1046.5 if i % 2 else 1318.5; ring(y, modes(.5, f * .75, ((1, 0, .4), (2.01, -7, .25), (2.74, -11, .16), (4.1, -20, .1)), .0012, f"bl{i % 2}"), .02 + i / 23. + q.uniform(-.002, .002), -abs(q.normal(0, 1)))
    r = give("wonder_bel", hall(low(bell(high(tidy(y, .001, .25), 260, 1), 900, 4, .8), 2600, 1), .5, -13, 1600, .012), -22)
    r += give("wonder_piep", near(creak(((0, 70), (.2, 118), (.45, 88), (.7, 165)), .7, "wp", ((760, 4), (1420, 4), (2100, 3)), 2500), .35, -16), -24)
    r += give("wonder_poets", near(low(mix((peak(tooth(.2, 600, 2300, "po", (0, -26), (.07, 0), (.2, -30))), 0, -1), (peak(tooth(.24, 700, 2600, "po2", (0, -26), (.1, 0), (.24, -32))), .22, 0), (whistle(((0, 980), (.1, 1240)), .12, "po3", 0) * env(.12, (0, -40), (.06, 0), (.12, -46)), .31, -13), (modes(.5, 640, BAR, .01, "po4"), .3, -16)), 2800, 1), .3, -18), -24)
    hoo = lambda f, d, sd: whistle(((0, f * .93), (d * .25, f), (d * .7, f * 1.01), (d, f * .9)), d, sd, .10) * env(d, (0, -34), (d * .25, 0), (d * .7, -2), (d, -44))
    r += give("wonder_oehoe", [hall(low(mix((hoo(330 * k, .3, f"oe{i}"), 0, -4), (hoo(300 * k, .52, f"of{i}"), .38, 0)), 1200, 1), 1.3, -13, 1000, .04)[:int(1.8 * SR)] for i, k in enumerate((1., .93))], -22)
    y = []
    for i, (P, d) in enumerate(((((0, 62), (.12, 96), (.3, 78)), .3), (((0, 55), (.2, 104), (.26, 90)), .26), (((0, 80), (.1, 70), (.34, 98)), .34))):
        z = np.zeros(int((d + .05) * SR)); t_ = 0.; k = 0
        while t_ < d: ring(z, peak(modes(.03, 520, ((1, 0, .02), (2.3, -4, .013), (4.1, -13, .008)), .001, f"kw{k % 3}")), t_, -3 * abs(np.sin(9 * t_))); t_ += 1 / np.interp(t_, [p[0] for p in P], [p[1] for p in P]); k += 1
        y.append(near(low(bell(z * env(d + .05, (0, -14), (.05, 0), (d * .8, -2), (d + .05, -40)), 900, 5, .8), 2300, 1), .35, -16))
    r += give("wonder_kwaak", y, -23)
    y = []; forms = (AH, UU, EE, OH, EH)
    for i in range(5):
        q = rng(f"br{i}"); a = 0.; Z = []
        for j in range(int(q.integers(4, 6))):
            d = q.uniform(.08, .16); f = 205 * 2 ** (q.normal(0, 3) / 12) * (1.18 if j == 2 else 1); lip = q.random() < .5
            Z.append((voice(((0, f), (d * .5, f * q.uniform(1., 1.18)), (d, f * .9)), d, f"br{i}{j}", forms[int(q.integers(5))], .4, .06) * env(d, (0, -22 if lip else -12), (.02, 0), (d * .6, -2), (d, -36)), a, -abs(q.normal(0, 2)))); a += d + q.uniform(.0, .035)
        y.append(near(low(mix(*Z), 2300, 1), .25, -19))
    r += give("wonder_brabbel", y, -23)
    y = []
    for i in range(3):
        d = (.16, .14, .18)[i]; z = noise(d, f"wsc{i}") * (1 + .6 * slow(d, 70., f"wsd{i}")[:int(d * SR)]); y.append(near(low(mix((peak(band(z, 500, 2600, 1) * env(d, (0, -20), (.04, 0), (d, -26))), 0, 0), (knock(170, .05, f"wse{i}", 800), .01, -9), (peak(sprinkle([peak(band(noise(.006, f"wsf{k}"), 700, 2600, 1) * np.hanning(int(.006 * SR))) for k in range(5)], .28, 90, None, f"wsg{i}")), .16, -11)), 1700, 1), .2, -21))
    r += give("wonder_schep", y, -24)
    r += give("wonder_klop", [near(low(mix((knock(210 * k, .1, f"wk{i}", 1200), 0, 0), (modes(.14, 430 * k, WOOD, .0012, f"wl{i}"), 0, -6)), 2000, 1), .4, -16) for i, k in enumerate((1., .93, 1.07))], -22)
    d = .85; z = voice(((0, 250), (.2, 262), (.34, 262), (.42, 372), (.7, 352), (d, 330)), d, "hal", OH, .45, .05, .006) * env(d, (0, -30), (.05, 0), (.3, -3), (.36, -9), (.44, 0), (.65, -3), (d, -42)); z = low(z, 2000, 1)
    r += give("wonder_hallo", hall(mix((z, 0, 0), (low(z, 1100, 1), .42, -9), (low(z, 750, 1), .84, -15)), 1.6, -12, 800, .05)[:int(2.6 * SR)], -21)
    y = []
    for i in range(3):
        d = (.48, .42, .55)[i]; am = np.clip(1 + .5 * np.sin(2 * np.pi * (13 + i) * T(d)) + .3 * slow(d, 22., f"wa{i}")[:int(d * SR)], .1, 2); y.append(near(low(mix((peak(band(noise(d, f"wb{i}"), 300, 1700, 1) * am * env(d, (0, -28), (.08, 0), (d * .7, -3), (d, -40))), 0, 0), (peak(sprinkle([peak(drop(f, .006, 1.6)) for f in (420, 560, 730)], d, 50, None, f"wc{i}")), 0, -10)), 2200, 1), .2, -20))
    r += give("wonder_kwast", y, -25)
    leaf = [peak(band(noise(.018, f"lf{k}"), 700 + 90 * k, 3200, 1) * np.hanning(int(.018 * SR))) for k in range(6)]
    r += give("wonder_blad", [near(low(mix((peak(sprinkle(leaf, .65, 130, lambda u: .62 * u ** p, f"lg{i}", (.7, 1.2), 7)), 0, 0), (peak(tooth(.6, 400, 1700, f"lh{i}", (0, -26), (.07, 0), (.25, -8), (.6, -44))), 0, -7), (creak(((0, 40), (.2, 60)), .2, f"li{i}", ((260, 4), (520, 4)), 1200), .02, -12)), 1700, 1), .3, -18) for i, p in enumerate((1.3, .9, 1.7))], -24)
    r += give("wonder_knijp", [near(low(at(mix((voice(((0, 700 * k), (.05, 1050 * k), (.14, 800 * k)), .15, f"kn{i}", ((900, 260, 0), (1900, 400, -6)), .5, .12) * env(.15, (0, -30), (.02, 0), (.1, -3), (.15, -44)), 0, 0), (voice(((0, 620 * k), (.09, 860 * k)), .1, f"ko{i}", ((900, 260, 0), (1900, 400, -9)), .5, .3) * env(.1, (0, -34), (.05, 0), (.1, -44)), .19, -8)), 1.6), 2600, 1), .2, -20) for i, k in enumerate((1., 1.08))], -23)
    d = .52; t = T(d); y = sum(lin(g + h) * np.sin(2 * np.pi * C(0) * 2 ** (c / 1200) * k * t + k + c) for c, h in ((0, 0), (-4, -3), (5, -4)) for k, g in ((1, 0), (2, -9), (3, -17), (4, -25))); y = peak(y) * env(d, (0, -36), (.06, -3), (.12, 0), (.32, -2), (d, -46)); r += give("wonder_koor", near(mix((y, 0, 0), (peak(tooth(d, 400, 1500, "kr", (0, -36), (.1, 0), (.32, -4), (d, -46))), 0, -27)), .6, -17), -22)
    return r
@make
def later():
    y = [near(mix((goose(k, d, f"gk{i}"), 0, 0), *([(goose(k * .95, .2, f"gl{i}"), d + .05, -5)] if i == 1 else [])), .5, -17) for i, (k, d) in enumerate(((1.12, .34), (1.05, .28), (1.24, .3)))]
    r = give("wonder_gak", y, -21)
    y = []
    for i in range(4):
        q = rng(f"sm{i}"); L = [(peak(lips(((0, 58), (.07, 92), (.16, 50)), .17, f"sm{i}", 26, .5, 2.2, .2) * env(.17, (0, -18), (.03, 0), (.17, -34))), 0, -3), (peak(drop(260 + 30 * i, .03, 2.2)), .05, -3), (knock(105 + 6 * i, .1, f"sn{i}", 600), .16, 0), (peak(drop(420 - 25 * i, .022, 2.)), .22, -7), (peak(tooth(.12, 300, 1500, f"so{i}", (0, -20), (.03, 0), (.12, -36))), .17, -9)]; y.append(near(low(mix(*L), 1900, 1), .3, -18))
    r += give("wonder_smak", y, -22)
    y = []
    for i in range(2):
        s = 1.15; pr = purr(s, 30, f"gr{i}", ((85, 1.), (170, .9), (330, .45), (520, .2)), .35)[:int(s * SR)]; f = np.interp(T(s), (0, .3, .55, .8, s), ((.7, 1.1, .8, 1.3, .7), (.9, .7, 1.2, .9, 1.25))[i]); idx = np.cumsum(f); idx = idx / idx[-1] * (len(pr) - 1); pr = np.interp(idx, np.arange(len(pr)), pr)
        y.append(near(low(mix((peak(pr * env(s, (0, -30), (.25, 0), (.7, -4), (.85, 0), (s, -44))), 0, 0), *[(peak(drop(f_, .05, 2.3)), a, g_) for f_, a, g_ in ((190, .3, -8), (240, .62, -10), (160, .93, -7))]), 900, 1), .4, -18))
    r += give("wonder_grom", y, -21, top=-3)
    P = ((0, 66), (.12, 104), (.35, 74), (.6, 98), (.85, 66), (1.15, 88), (1.5, 42)); d = 1.5; b = lips(P, d, "bo", 15, .5, 2.2, .18) * env(d, (0, -18), (.04, 0), (.9, -1), (d, -34)); tube = peak(b) + .7 * peak(bell(bell(b, 320, 13, .5), 720, 10, .5))
    r += give("wonder_boer", hall(low(mix((peak(tube), 0, 0), (knock(70, .3, "bo2", 400), .02, -8), (peak(drop(210, .05, 2.4)), d + .12, -8)), 1700, 1), 1.7, -12, 900, .05)[:int(3. * SR)], -18, top=-3)
    r += give("wonder_bellen", [near(low(mix(*[(peak(drop(f * q, .018, 1.9)), a, g) for q in (1. + .1 * i,) for f, a, g in ((620, 0, -2), (880, .11, -4), (740, .19, -3), (1150, .3, -6), (980, .42, -4), (1400, .55, -8), (820, .66, -5))], (peak(modes(.5, C(31), GLASS, .004, f"be{i}")), .5, -20)), 3200, 1), .4, -17) for i in range(2)], -24)
    BE = ((620, 180, 0), (1500, 260, -5), (2500, 380, -13)); y = []
    for i, (f, d) in enumerate(((300, .6), (270, .8), (330, .5))): t = T(d); trem = 1 - .42 * (.5 + .5 * np.sin(2 * np.pi * (8.5 + .4 * i) * t)); y.append(near(low(voice(((0, f * .9), (.08, f * 1.05), (d * .7, f), (d, f * .86)), d, f"me{i}", BE, .25, .09, .02)[:len(t)] * trem * env(d, (0, -26), (.05, 0), (d * .75, -2), (d, -42)), 2700, 1), .5, -17))
    r += give("wonder_mee", y, -22)
    return r + give("wonder_poef", at(near(low(mix((peak(tooth(.3, 250, 1300, "pf", (0, -26), (.04, 0), (.13, -5), (.3, -46))), 0, 0), (peak(tooth(.35, 120, 420, "pg", (0, -30), (.06, 0), (.35, -44))), .03, -6)), 1500, 1), .25, -19), 1.5), -24)
@make
def berg():
    # Grandmother Dragon is asleep. In: a slow deep purr that rises, a little whistle on top of it; out: a soft flutter and a long breath.
    a = 2.1; b = 2.5; inn = mix((purr(a, 27, "tsn", ((110, 1.), (240, .9), (480, .5), (820, .2)), .3)[:int(a * SR)] * env(a, (0, -40), (.5, -9), (1.6, 0), (a, -40)), 0, 0), (peak(tooth(a, 180, 900, "tsa", (0, -40), (1.5, 0), (a, -40))), 0, -11))
    out = mix((peak(lips(((0, 46), (.4, 62), (1.4, 50), (b, 38)), b, "tso", 13, .5, 2., .2) * env(b, (0, -40), (.35, 0), (1.3, -6), (b, -44))), 0, -3), (peak(tooth(b, 160, 800, "tsb", (0, -34), (.4, 0), (b, -46))), 0, -8), (whistle(((0, 520), (.5, 640), (1.3, 560), (1.9, 430)), 1.9, "tsw", .25) * env(1.9, (0, -44), (.6, 0), (1.3, -4), (1.9, -46)), .35, -12))
    r = give("tocht_snurk", at(cavern(low(mix((peak(inn), 0, -1), (peak(out), 2.35, 0)), 1500, 1), 1.8, -14, 900)[:int(5.6 * SR)], .82), -20, top=-3)
    d = 1.3; y = []
    for i, (lo, hi) in enumerate(((105, 235), (110, 285))):
        z = voice(((0, lo), (.45, lo * 1.25), (.55, lo * 1.2), (d, hi)), d, f"haa{i}", AH, .45, .30, .012) * env(d, (0, -34), (.25, -5), (.42, -2), (.5, -9), (d - .06, 0), (d, -34)); y.append(at(hall(low(mix((z, 0, 0), (peak(tooth(d, 350, 1700, f"hab{i}", (0, -34), (.4, -6), (.5, -12), (d - .05, 0), (d, -34))), 0, -10)), 2100, 1), 1.2, -15, 1100, .04)[:int(1.9 * SR)], .67))
    r += give("tocht_haa", y, -21)
    d1 = .22; ha = voice(((0, 240), (d1, 200)), d1, "hts", AH, .4, .15) * env(d1, (0, -20), (.02, 0), (d1, -20)); tj = peak(tooth(.2, 900, 2900, "htj", (0, -26), (.03, 0), (.12, -4), (.2, -40))); d2 = .6; oe = voice(((0, 250), (.08, 215), (d2, 96)), d2, "hto", OH, .35, .16) * env(d2, (0, -16), (.03, 0), (.3, -4), (d2, -44))
    wet = peak(sprinkle([peak(drop(f, .014, 1.5)) for f in (380, 520, 700, 940)], .9, 55, lambda u: .85 * u ** 1.6, "htw", (.8, 1.3), 7)); z = mix((ha, 0, -3), (tj, .2, -5), (oe, .36, 0), (boom(92, 44, .8, .2), .36, -3), (peak(tooth(.9, 200, 1400, "htb", (0, -20), (.05, 0), (.9, -44))), .36, -5), (wet, .5, -13)); z = low(z, 2300, 1)
    r += give("tocht_hatsjoe", at(hall(mix((z, 0, 0), (low(z, 800, 1), .62, -11), (low(z, 600, 1), 1.25, -17)), 2.6, -11, 800, .06)[:int(3.6 * SR)], .75), -17, top=-3)
    r += give("tocht_kristal", near(low(mix((tuned(2.3, C5, ((1, 0, 2.1, .004), (1.0007, -5, 1.9, .006), (2, -13, 1.2, .003), (3, -20, .7, .002), (4, -27, .4, .001)), .003, "tkr"), 0, 0), (peak(noise(.004, "tks")), 0, -30)), 3800, 1), .9, -15), -22)
    s = 4.; y = np.zeros(int(s * SR)); q = rng("tkar")
    for i in range(8):
        for j, (dt, g) in enumerate(((0, 0), (.13, -2))): ring(y, peak(mix((knock(125 + 12 * j, .12, f"tk{i % 3}{j}", 900), 0, 0), (modes(.16, (505, 560)[j], IRON, .0015, f"tl{i % 3}{j}"), 0, -9))), i * .5 + dt + q.uniform(-.006, .006), g - abs(q.normal(0, 1)))
    rat = [peak(modes(.06, f, IRON, .001, f"tr{f}")) for f in (760, 910, 1130)]
    for i in range(46): ring(y, rat[int(q.integers(3))], q.uniform(0, s), -15 - abs(q.normal(0, 4)))
    am = np.clip(1 + .25 * slow(s, 5., "tkm"), .4, 1.8); r += give("tocht_kar", dull(peak(y) + .5 * peak(steady(80, 420, s, "tkn", -3, 1) * am) + .22 * peak(steady(420, 1700, s, "tko", -5, 1) * am), 2200, 1), -22, circle=True)
    fire = lambda i, d: peak(sprinkle([peak(band(noise(.006, f"fi{k}"), 700, 2600, 1) * np.exp(-T(.006) / .0015)) for k in range(4)], d, 26, None, f"fj{i}"))
    r += give("tocht_giechel", [near(low(mix((peak(cap(tidy(high(pitch(own("samen_giechel" + k), v), 330, 2), .004, .1), 1.15, .15)), 0, 0), (fire(i, 1.), .02, -15)), 2700, 1), .5, -16) for i, (k, v) in enumerate((("_3", 1.02), ("_6", 1.06), ("_8", 1.), ("_2", 1.08)))], -23)
    s = 3.; q = rng("tpo"); g_ = band(noise(s, "tpg"), 60, 700, 1) * np.clip(1 + .9 * slow(s, 13., "tph")[:int(s * SR)], .05, 3) * env(s, (0, -30), (.2, 0), (2.3, -2), (s, -44)); yawn = voice(((0, 62), (.9, 118), (1.6, 104), (2.2, 58)), 2.2, "tpy", AH, .55, .14, .004) * env(2.2, (0, -44), (.8, 0), (1.5, -3), (2.2, -44))
    r += give("tocht_poort", at(hall(low(mix((peak(g_), 0, 0), (peak(creak(((0, 22), (1.4, 34), (2.6, 18)), 2.6, "tpc", ((150, 5), (310, 5), (560, 3)), 900)), .1, -4), (yawn, .5, -5), (boom(80, 42, .6, .14), 2.65, -3)), 1200, 1), 1.8, -13, 700, .05)[:int(4.2 * SR)], .87), -19, top=-3)
    s = 8.; y = peak(steady(38, 170, s, "tm", -3, 1) * np.clip(1 + .25 * slow(s, .5, "tm2"), .4, 1.8)); q = rng("tm3")
    for i in range(26): ring(y, peak(low(drop(q.uniform(85, 210), q.uniform(.05, .1), q.uniform(1.7, 2.6)), 700, 1)), q.uniform(0, s), -7 - abs(q.normal(0, 5)))
    t = T(s); y += .16 * sum(np.sin(2 * np.pi * round(f * s) / s * t + f) * (1 + .4 * np.sin(2 * np.pi * m / s * t)) for f, m in ((98, 2), (147, 3), (196.5, 1))) / 2; r += give("tocht_meer", dull(y, 1100, 1), -23, circle=True)
    toot = lambda d, k, sd: peak(mix(*[(whistle(((0, f * k * .94), (.04, f * k), (d - .05, f * k), (d, f * k * .95)), d, f"{sd}{i}", .35) * env(d, (0, -28), (.03, 0), (d - .05, -1), (d, -40)), 0, g) for i, (f, g) in enumerate(((587.33, 0), (739.99, -3), (880., -7)))]))
    r += give("tocht_fluit", at(hall(low(mix((toot(.2, 1., "tf"), 0, -2), (toot(.55, 1.122, "tg"), .3, 0)), 2600, 1), 1.2, -13, 1500, .05)[:int(1.8 * SR)], 1.1), -21)
    r += give("tocht_plop", near(low(mix((peak(drop(300, .045, 2.2)), 0, 0), (peak(drop(560, .025, 1.8)), .012, -9), (peak(tooth(.45, 700, 2500, "tpp", (0, -40), (.05, 0), (.15, -8), (.45, -46))), .06, -12)), 2100, 1), .5, -16), -23)
    y = []
    for i, k in enumerate((1., .86, 1.14)): y.append(near(low(mix((peak(whistle(((0, 105 * k), (.3, 215 * k)), .32, f"tb{i}", .05) * env(.32, (0, -44), (.26, 0), (.32, -26))), 0, -5), (peak(drop(175 * k, .06, 2.4)), .3, 0), (knock(95 * k, .12, f"tc{i}", 500), .31, -4), (peak(drop(330 * k, .025, 1.7)), .42, -11)), 1100, 1), .45, -16))
    return r + give("tocht_bel", y, -23, top=-3)
@make
def reis():
    s = 8.; q = rng("riv"); a_ = np.clip(1 + .30 * slow(s, .9, "rv1"), .4, 1.9); y = peak(steady(110, 700, s, "rv2", -3, 1) * a_) + .42 * peak(steady(700, 2900, s, "rv3", -4, 1) * np.clip(1 + .5 * slow(s, 1.7, "rv4"), .2, 2.2))
    for i in range(15): d = q.uniform(.14, .3); ring(y, peak(band(noise(d, f"rs{i}"), 200, 1300, 1) * env(d, (0, -26), (.03, 0), (d, -40))), q.uniform(0, s), -6 - abs(q.normal(0, 4)))      # it slaps against the raft
    for i in range(70): ring(y, peak(drop(q.uniform(330, 1100), .014, q.uniform(1.3, 2.))), q.uniform(0, s), -13 - abs(q.normal(0, 4)))
    r = give("tocht_rivier", dull(y, 2700, 1), -22, circle=True)
    kid = lambda k, v, m: peak(cap(tidy(low(high(pitch(own(k), v), 220, 1), 3000, 1), .005, .15), m, .3))
    r += give("tocht_lach", [near(mix((kid(a, u, 1.1), 0, -8), (kid(b, v, 1.5), t_, 0), (peak(tooth(.3, 400, 2200, f"tla{i}", (0, -30), (.04, 0), (.3, -44))), .02, -13)), .4, -18) for i, (a, u, b, v, t_) in enumerate((("kids_scream_2", 1.02, "samen_giechel_4", 1.05, .12), ("kids_yay_3", 1.08, "samen_giechel_7", 1.0, .2), ("kids_scream_4", .98, "samen_giechel_5", 1.1, .05), ("kids_scream_3", 1.05, "samen_giechel", 1.02, .16)))], -20)
    y = [hall(mix((goose(k, .24, f"tga{i}"), 0, -2), (goose(k * v, .3, f"tgb{i}"), .3, 0)), .9, -15, 1500, .04)[:int(1.4 * SR)] for i, (k, v) in enumerate(((1., 1.06), (.92, 1.1), (1.08, .95)))]
    r += give("tocht_gans", y, -21)
    d = 2.6; t = T(d); f = np.interp(t, (0, .35, 1.3, 1.9, d), (185, 247, 247, 220, 185)) * (1 + .006 * np.sin(2 * np.pi * 4.6 * t) * np.clip(t - .5, 0, 1)); ph = 2 * np.pi * np.cumsum(f) / SR; z = sum(np.sin(k * ph + .3 * k) * lin(g) for k, g in ((1, 0), (2, -6), (3, -9), (4, -17), (5, -20))) * env(d, (0, -40), (.4, 0), (1.5, -2), (d, -46)); z = mix((peak(z), 0, 0), (peak(tooth(d, 300, 1300, "tvo", (0, -40), (.4, 0), (1.5, -5), (d, -46))), 0, -17))
    r += give("tocht_vogel", at(hall(low(z, 1500, 1), 2.6, -10, 1000, .09)[:int(4.6 * SR)], 1.7), -21)
    d = 2.6; q = rng("tlo"); z = band(noise(d, "tlo1"), 800, 3300, 1) * np.clip(1 + .8 * slow(d, 30., "tlo2")[:int(d * SR)], .05, 3) * env(d, (0, -24), (.1, 0), (d - .1, 1), (d, -34)); L = [(peak(z), 0, 0)]; a = .1; gap = .30
    while a < d - .05: L.append((peak(modes(.05, 820, WOOD, .001, "tlt")), a, -4)); a += gap; gap = max(.045, gap * .87)
    r += give("tocht_lont", at(near(low(mix(*L), 2300, 1), .25, -20), 1.4), -25)
    paper = [peak(band(noise(.02, f"pp{k}"), 600 + 100 * k, 2800, 1) * np.hanning(int(.02 * SR))) for k in range(6)]
    r += give("tocht_plof", at(hall(low(mix((boom(125, 52, .5, .12), 0, 0), (peak(tooth(.35, 130, 900, "tpl", (0, -16), (.02, 0), (.35, -42))), 0, -4), (peak(drop(150, .06, 1.8)), .01, -5), (peak(sprinkle(paper, 1.4, 90, lambda u: .12 + 1.2 * u ** 1.2, "tpm", (.7, 1.2), 7)), 0, -20)), 2200, 1), .9, -15, 1000, .04)[:int(1.9 * SR)], .6), -18, top=-3)
    r += give("tocht_peddel", [near(low(mix((peak(band(noise(.5, f"tpe{i}"), 180, 1100, 1) * env(.5, (0, -26), (.1, 0), (.25, -5), (.5, -44))), 0, 0), (peak(drop(210 * k, .05, 2.)), .03, -3), *[(peak(drop(f * k, .014, 1.5)), a, -13) for f, a in ((720, .38), (930, .45), (810, .55))]), 1900, 1), .3, -18) for i, k in enumerate((1., .9, 1.1))], -24)
    otter = lambda f0, f1, d, sd: voice(((0, f0), (d * .5, f1), (d, f1 * .8)), d, sd, ((800, 260, 0), (1500, 320, -4), (2600, 420, -14)), .5, .08) * env(d, (0, -24), (.02, 0), (d * .6, -2), (d, -40))
    r += give("tocht_hup", [near(low(mix((otter(420 * k, 690 * k, .15, f"hu{i}"), 0, 0), (peak(tooth(.05, 300, 1300, f"hv{i}", (0, -20), (.01, 0), (.05, -34))), .15, -10)), 2600, 1), .3, -18) for i, k in enumerate((1., 1.1, .93))], -22)
    clap = lambda i: peak(tooth(.05, 350, 1700, f"oc{i}", (0, -12), (.006, 0), (.05, -36))); L = []
    for i, (a, f0, f1, d) in enumerate(((0, 620, 980, .12), (.18, 700, 1100, .11), (.36, 660, 1240, .2), (.66, 760, 1050, .1), (.8, 700, 1300, .26))): L.append((otter(f0, f1, d, f"ot{i}"), a, -abs(2 - i) * .8))
    for i in range(5): L.append((clap(i % 3), .3 + .17 * i, -7 - (i % 2)))
    r += give("tocht_otter", at(near(low(mix(*L), 3000, 1), .35, -17), 1.7), -22)
    d = 2.1; t = T(d); am = .55 + .45 * np.sin(2 * np.pi * np.cumsum(np.interp(t, (0, d), (1.1, 2.4))) / SR - 1.2); z = mix((peak(band(noise(d, "tko1"), 140, 900, 1) * am * env(d, (0, -34), (.5, 0), (1.5, -2), (d, -46))), 0, 0), (peak(band(noise(d, "tko2"), 700, 2200, 1) * am ** 2 * env(d, (0, -40), (.7, 0), (1.5, -3), (d, -46))), 0, -9), *[(peak(drop(f, .06, 2.3)), a, -8) for f, a in ((150, .5), (190, .95), (170, 1.3), (230, 1.6))])
    r += give("tocht_kolk", at(near(low(z, 1900, 1), .4, -18), .6), -22)
    r += give("tocht_sneeuw", [at(near(low(mix((peak(tooth(.22, 160, 1100, f"tsn{i}", (0, -14), (.012, 0), (.07, -7), (.22, -44))), 0, 0), (boom(120 * k, 70 * k, .16, .035), 0, -5), (peak(sprinkle([peak(band(noise(.008, f"tsp{j}"), 500, 2200, 1) * np.hanning(int(.008 * SR))) for j in range(4)], .3, 40, lambda u: .3 * u ** 1.5, f"tsq{i}")), .02, -11)), 1900, 1), .2, -20), .85) for i, k in enumerate((1., .92, 1.08))], -22)
    s = 5.; q = rng("trb"); y = .7 * peak(steady(50, 260, s, "trb1", -3, 1) * (1 + .45 * np.sin(2 * np.pi * 8 / s * T(s)))) ; cr = [peak(band(noise(.05, f"trc{k}"), 180, 1100, 1) * env(.05, (0, -24), (.015, 0), (.05, -34))) for k in range(6)]
    for i in range(150): a = q.uniform(0, s); ring(y, cr[int(q.integers(6))], a, -8 - 5 * (1 - np.sin(2 * np.pi * 8 / s * a)) - abs(q.normal(0, 3)))
    r += give("tocht_rolbal", dull(y, 1000, 1), -23, circle=True)
    r += give("tocht_scherm", at(near(low(mix((flaps(((0, 1., -6), (.1, 1.2, -3), (.2, 1.6, 0), (.36, 1.1, -8), (.47, 1., -12)), "tsc", 160, 1500, .1), 0, 0), (peak(tooth(1., 220, 1300, "tsd", (0, -30), (.2, 0), (.4, -9), (1., -46))), 0, -5), (boom(105, 66, .25, .06), .2, -6)), 1900, 1), .4, -18), .65), -21)
    s = 3.; t = T(s); y = np.zeros(int(s * SR)); q = rng("tro")
    for i in range(30): ring(y, peak(modes(.05, 610 if i % 3 else 560, IRON, .001, f"tr{i % 3}")), i / 10 + q.uniform(-.004, .004), -6 - 3 * (i % 3 > 0) - abs(q.normal(0, 1)))
    hm = sum(np.sin(2 * np.pi * 122 * k * t + k) * k ** -1.4 for k in range(1, 8)) * (1 + .22 * np.sin(2 * np.pi * 10 * t)); r += give("tocht_rol", dull(.45 * peak(y) + .5 * peak(hm) + .6 * peak(steady(250, 1200, s, "tr5", -3, 1) * (1 + .3 * np.sin(2 * np.pi * 10 * t + 1))), 1700, 1), -24, circle=True)
    r += give("tocht_piep", [near(creak(P, .75, f"tpi{i}", ((290, 5), (560, 5), (1010, 3)), 1700), .35, -17) for i, P in enumerate((((0, 38), (.35, 66), (.75, 44)), ((0, 58), (.4, 40), (.75, 62)), ((0, 46), (.25, 74), (.75, 36))))], -26)
    y = []
    for i in range(2): z = voice(((0, 120), (.07, 190), (.2, 105)), .21, f"tbl{i}", UU, .6, .02) * env(.21, (0, -26), (.03, 0), (.12, -4), (.21, -44)); y.append(low(near(low(mix((z, .42, 0), (peak(drop(210, .06, 2.6)), .5, -4), *[(peak(drop(f, .04, 2.2)), a, g) for f, a, g in ((250, 0, -5), (330, .09, -8), (290 + 40 * i, .17, -6), (410, .27, -10), (350, .72, -9), (460, .82, -13))]), 1200, 1), .4, -16), 1200, 1))
    r += give("tocht_blub", y, -23)
    coin = [mix((modes(.3, f, ((1, 0, .2), (1.51, -4, .14), (2.29, -9, .09)), .0008, f"tcu{f}"), 0, 0), (peak(noise(.003, f"tcv{f}")), 0, -18)) for f in (1650, 1880, 2100, 1480, 2350)]
    return r + give("tocht_munt", [near(low(mix((peak(sprinkle([peak(c) for c in coin], .55, 26, lambda u: .02 + .4 * u, f"tcw{i}", (.8, 1.15), 7)), 0, 0), (peak(tooth(.4, 600, 2300, f"tcx{i}", (0, -26), (.08, 0), (.4, -40))), 0, -11), (knock(130, .1, f"tcy{i}", 600), .02, -8)), 3400, 1), .3, -19) for i in range(3)], -24)
@make
def kamer():
    # The reef: a hundred small tails; a parrot fish at the coral. Under water, so all of it dull and near.
    r = give("zuid_visjes", [at(low(mix((peak(tooth(.42, 220, 1300, f"zv{i}", (0, -30), (.04 + .015 * i, 0), (.16, -8), (.42, -46))), 0, 0), (peak(sprinkle([peak(band(noise(.012, f"zw{k}"), 250, 1200, 1) * np.hanning(int(.012 * SR))) for k in range(5)], .4, 70, lambda u: .32 * u ** 1.4, f"zx{i}")), 0, -3)), 1300, 1), 1.5) for i in range(4)], -25)
    r += give("zuid_knabbel", [low(near(mix(*[(peak(sprinkle([peak(band(noise(.006, f"zk{k}"), 400, 1900, 1) * np.exp(-T(.006) / .002)) for k in range(5)], .06, 9, None, f"zl{i}{j}")), a, g) for j, (a, g) in enumerate(P)], *[(knock(260 + 20 * i, .04, f"zm{i}{j}", 900), a, g - 6) for j, (a, g) in enumerate(P)]), .15, -20), 1900, 1) for i, P in enumerate((((0, 0), (.2, -3)), ((0, -3), (.16, 0), (.38, -5)), ((0, 0), (.14, -2), (.3, -1)), ((0, -2), (.26, 0)), ((0, 0), (.12, -4), (.24, -2))))], -25)
    # His own room: the aquarium, the jellies that are bells, the suitcase with its stamp, and the elevator that giggles.
    s = 10.; q = rng("aqu"); y = .35 * peak(steady(90, 380, s, "aq1", -4, 1)); t = 0.
    while t < s - .01:
        for j in range(int(q.integers(3, 7))): ring(y, peak(drop(q.uniform(300, 720), .018, q.uniform(1.4, 2.1))), t + j * q.uniform(.03, .06), -5 - abs(q.normal(0, 3)))
        t += q.uniform(.35, .9)
    th = T(s); r += give("aquarium", dull(peak(y) + .12 * np.sin(2 * np.pi * 100 * th) + .05 * np.sin(2 * np.pi * 200 * th), 1500, 1), -26, circle=True)
    r += give("ruit_tik", [at(low(near(mix((modes(.12, 900 * k, GLASS, .0015, f"ru{i}"), 0, -5), (knock(320 * k, .06, f"rv{i}", 1500), 0, 0), (modes(.12, 960 * k, GLASS, .0015, f"rw{i}"), .15, -7), (knock(335 * k, .06, f"rx{i}", 1500), .15, -2)), .25, -18), 2200, 1), .8) for i, k in enumerate((1., 1.06))], -24)
    z = mix(*[(peak(drop(f, .05, 2.3)), a, g) for f, a, g in ((150, 0, -4), (200, .13, 0), (260, .24, -3), (330, .33, -8))], (voice(((0, 130), (.2, 175), (.45, 140)), .45, "shl", UU, .6, .03, .01) * env(.45, (0, -34), (.12, 0), (.3, -3), (.45, -44)), .3, -3)); r += give("schildpad_hallo", at(low(near(z, .35, -17), 1000, 1), .75), -23)
    r += give("band_start", at(near(low(mix((knock(190, .08, "bs1", 1000), 0, 0), (modes(.12, 420, IRON, .002, "bs2"), 0, -10), (peak(tooth(1., 130, 700, "bs3", (0, -40), (.5, 0), (.8, -5), (1., -40))), .08, -5), (whistle(((0, 90), (.7, 210), (1., 214)), 1., "bs4", .1) * env(1., (0, -44), (.6, 0), (1., -40)), .08, -5)), 1700, 1), .3, -18), .85), -23)
    r += give("rontgen", near(low(mix((whistle(((0, 300), (.5, 760), (.62, 780)), .62, "ro1", .02) * env(.62, (0, -34), (.3, -4), (.5, 0), (.62, -44)), 0, -3), (peak(sum(np.sin(2 * np.pi * 130 * k * T(.6) + k) * k ** -1.2 for k in range(1, 8)) * env(.6, (0, -34), (.2, 0), (.6, -40))), 0, -5), (modes(.5, C(19), BAR, .004, "ro2"), .6, -3), (modes(.5, C(24), GLASS, .004, "ro3"), .7, -8)), 2600, 1), .35, -17), -23)
    r += give("stempel", [at(near(low(mix((knock(150 * k, .1, f"st{i}", 900), .05, 0), (peak(tooth(.05, 300, 1400, f"su{i}", (0, -26), (.03, 0), (.05, -34))), 0, -12), (peak(tooth(.06, 250, 1100, f"sv{i}", (0, -14), (.01, 0), (.06, -34))), .055, -6), (modes(.12, 380 * k, WOOD, .0015, f"sw{i}"), .05, -9), (peak(drop(300 * k, .02, 1.9)), .2, -13)), 1900, 1), .25, -19), .65) for i, k in enumerate((1., .94))], -22)
    gg = [peak(cap(tidy(high(pitch(own("samen_giechel" + k), v), 200, 2), .004, .1), 1.2, .2)) for k, v in (("_4", .74), ("_6", .70))]
    r += give("draak_giechel", [hall(low(mix((g, 0, 0), (peak(purr(1.2, 24, f"dg{i}", ((100, 1.), (210, .8), (420, .4)), .3)[:int(1.2 * SR)] * env(1.2, (0, -34), (.3, 0), (1.2, -40))), 0, -9)), 2100, 1), .7, -15, 1200, .03)[:int(1.8 * SR)] for i, g in enumerate(gg)], -21)
    # The dome of the village that opens, and the pilot in the other glider who answers over the radio.
    d = 2.4; r += give("dorp_koepel", at(hall(low(mix((peak(band(noise(d, "dk1"), 90, 620, 1) * np.clip(1 + .4 * slow(d, 9., "dk2")[:int(d * SR)], .2, 2) * env(d, (0, -34), (.3, 0), (1.9, -2), (d, -44))), 0, 0), (peak(sum(np.sin(2 * np.pi * 74 * k * T(d) + k) * k ** -1.2 for k in range(1, 9)) * env(d, (0, -40), (.35, 0), (2., -1), (d, -44))), 0, -5), (peak(creak(((0, 16), (1., 24), (2.2, 13)), 2.2, "dk3", ((210, 5), (430, 4)), 900)), .1, -9), (knock(95, .2, "dk4", 500), 0, -4), (knock(85, .25, "dk5", 500), 2.2, -2)), 1300, 1), 1.3, -14, 800, .04)[:int(3.2 * SR)], .6), -21)
    y = []; forms = (AH, EE, OH, EH, UU)
    for i in range(3):
        q = rng(f"zb{i}"); a = 0.; Z = []
        for j in range(5): e = q.uniform(.07, .15); f = 175 * 2 ** (q.normal(0, 2.5) / 12) * (1.25 if j == 4 else 1); Z.append((voice(((0, f), (e * .5, f * 1.08), (e, f * .92)), e, f"zb{i}{j}", forms[int(q.integers(5))], .3, .05) * env(e, (0, -16), (.02, 0), (e * .6, -2), (e, -34)), a, -abs(q.normal(0, 2)))); a += e + q.uniform(0, .03)
        z = high(low(mix(*Z), 2100, 2), 380, 2); z = np.tanh(2.2 * peak(z)); y.append(low(mix((peak(z), .04, 0), (peak(tooth(a + .1, 700, 2000, f"zc{i}", (0, -20), (.02, 0), (a, 0), (a + .1, -30))), 0, -24), (peak(tooth(.03, 600, 2000, f"zd{i}", (0, -8), (.004, 0), (.03, -30))), 0, -12), (peak(tooth(.05, 600, 2000, f"ze{i}", (0, -8), (.004, 0), (.05, -30))), a + .08, -10)), 2300, 1))
    return r + give("zwaai_brabbel", y, -24)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
