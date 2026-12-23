# The fair and the play meadow (spel), the villages (dorp), his house and his ship (thuis): asked for on 23 December in the morning. All calculated or out of what is there; nothing bought.
from maak13 import *
from maak17 import rattle
ALL = {}
def make(f): ALL[f.__name__] = f; return f
PIN = [(1, 0, .2), (2.31, -6, .12), (3.9, -12, .06), (6.2, -19, .03)]                          # turned maple: hollow in the belly, hard at the neck
pin = lambda f, k, s=.24: low(mix((modes(s, f, PIN, .0007, k), 0, 0), (knock(f * .45, .06, f"{k}k", 2600), 0, -6)), 4600, 1)
own2 = lambda k: [own(k + (f"_{i}" if i > 1 else "")) for i in range(1, 7) if (OUT / f"{k}{'' if i < 2 else f'_{i}'}.wav").exists() or (OLD / f"{k}{'' if i < 2 else f'_{i}'}.wav").exists()]
def glide(points, s, tones=((1, 0),), seed=None, shake=0., rate=5.5):
    "A tone along (seconds, hertz) with its harmonics."
    t = T(s); f = np.exp(np.interp(t, [p[0] for p in points], np.log([p[1] for p in points]))) * (1 + shake * np.sin(2 * np.pi * rate * t))
    if seed: f = f * (1 + .012 * np.resize(slow(s + .1, 9., seed), len(t)))
    ph = 2 * np.pi * np.cumsum(f) / SR; return sum(lin(d) * np.sin(k * ph + k) for k, d in tones)
@make
def kermis():
    r = []; y = []
    for i in range(3):
        q = rng(f"kg{i}"); n = 15 + 2 * i; hit = [(pin(q.uniform(560, 900), f"kga{i}{j}"), abs(q.normal(0, .016)), -2 - 5 * q.random()) for j in range(6)]
        fall = [(pin(q.uniform(480, 1050), f"kgb{i}{j}", .2), .07 + 1.05 * q.random() ** 1.7, 0) for j in range(n)]; fall = [(x, t, -5 - 13 * t - 5 * q.random()) for x, t, _ in fall]
        roll = [(pin(620 + 40 * i, f"kgc{i}{j}", .12), 1.02 + .3 * (1 - .72 ** j), -19 - 1.6 * j) for j in range(5)]           # the last one rocks itself to rest
        y.append(near(low(mix((boom(105, 62, .4, .07), 0, -5), *hit, *fall, *roll), 4200, 1), .5, -15))
    r += give("spel_kegels", y, -18)
    r += give("spel_kegel_tik", [near(mix((pin(f, f"kt{i}", .22), 0, 0), *([(pin(f * 1.13, f"ku{i}", .14), g, -9)] if g else [])), .25, -20) for i, (f, g) in enumerate(((690, 0), (790, .07), (610, .11), (860, 0), (730, .05)))], -24)
    REUS = [(1, 0, .55), (1.58, -7, .3), (2.44, -9, .2), (3.7, -16, .1)]
    r += give("spel_reuskegel", [near(low(mix((modes(.75, f, REUS, .002, f"rk{i}", .22), 0, 0), (knock(f * .55, .16, f"rl{i}", 900), 0, -5), (peak(band(noise(.4, f"rm{i}"), f * 1.4, f * 3.2, 2) * env(.4, (0, 0), (.4, -40))), .01, -15)), 1500, 1), .5, -15) for i, f in enumerate((148, 128, 170, 139, 158))], -19)
    s = 3.; t = T(s); wob = 1 + .28 * np.sin(2 * np.pi * 11 / s * t) + .12 * np.sin(2 * np.pi * 22 / s * t + 1); b = peak(steady(70, 420, s, "rol", -3, 1)) * wob; seam = np.zeros(len(t))
    for j in range(9): ring(seam, knock(150 + 9 * (j % 4), .07, f"rs{j % 5}", 900), j * s / 9 + .02 * np.sin(j * 2.3), -3 * (j % 3))
    r += give("spel_rol", dull(b + .3 * peak(seam) + .16 * peak(steady(420, 1300, s, "rol2", -4, 1)) * wob, 1500, 1), -22, circle=True)
    s = 1.3; t = T(s); g = rng("el"); slip = np.zeros(len(t)); at = .02                                                 # rubber over wood: it sticks and lets go, quicker and quicker
    while at < s - .06: f = np.interp(at, (0, s), (260, 620)); u = T(.05); z = np.sin(2 * np.pi * f * u) * np.exp(-u / .009) + .4 * np.sin(2 * np.pi * f * 2.1 * u) * np.exp(-u / .006); a = int(at * SR); slip[a:a + len(z)] += z[:len(slip) - a] * g.uniform(.6, 1); at += np.interp(at, (0, s), (.034, .011)) * g.uniform(.8, 1.2)
    rek = glide(((0, 105), (.5, 160), (s, 330)), s, ((1, 0), (2, -5), (3, -10), (4, -16), (5, -21)), "el2") * env(s, (0, -26), (.15, -8), (1.1, 0), (s, -14))
    r += give("spel_elastiek", near(low(mix((peak(slip), 0, -3), (peak(rek), 0, -3)), 2200, 1), .3, -18), -22)
    y = []
    for i, f in enumerate((98, 84, 112)):
        u = T(.9); wv = f * (1 + .55 * np.exp(-u / .05) + .05 * np.sin(2 * np.pi * (15 + i) * u) * np.exp(-u / .3)); ph = 2 * np.pi * np.cumsum(wv) / SR
        z = sum(k ** -.9 * np.sin(k * ph + k) * np.exp(-u * (3.2 + 1.7 * k)) for k in range(1, 15)) * np.minimum(1, u / .003); y.append(near(low(mix((peak(z), 0, 0), (peak(swish(.55, 260, 1700, f"tw{i}", .22)), .02, -7), (knock(130, .09, f"tx{i}", 1200), 0, -6)), 2800, 1), .4, -16))
    r += give("spel_twang", y, -19)
    y = []
    for i, f in enumerate((132, 118, 146, 125)):
        u = T(.55); spr = np.sin(2 * np.pi * np.cumsum(f * (1.9 + .35 * np.sin(2 * np.pi * (13 + i) * u) * np.exp(-u / .18))) / SR) * np.exp(-u / .13) * np.minimum(1, u / .01)
        y.append(near(low(mix((knock(f, .14, f"wi{i}", 1700), 0, 0), (modes(.2, f * 2.7, WOOD, .001, f"wj{i}"), 0, -5), (peak(low(noise(.12, f"wk{i}"), 900, 1) * np.exp(-T(.12) / .025)), .002, -6), (spr, .03, -9)), 2600, 1), .35, -17))
    r += give("spel_wip", y, -20)
    BLIK = [(1, 0, .16), (1.51, -3, .13), (2.32, -7, .1), (3.4, -11, .07), (4.9, -16, .04)]; bol = own("schakel")
    TING = [(1, 0, 1.1), (2.01, -7, .7), (2.98, -14, .4), (5.1, -24, .2)]
    r += give("spel_raak", [near(low(mix((modes(.2, 520 + 60 * i, BLIK, .0006, f"ra{i}"), 0, 0), (knock(190, .08, f"rb{i}", 1500), 0, -4), (modes(1.1, note(k), TING, .0012, f"rc{i}"), .07, -5), (peak(bol), .21, -4), (modes(.12, 330, IRON, .001, f"rd{i}"), .235, -8)), 4600, 1), .5, -16) for i, k in enumerate((0, 4))], -20)
    y = []
    for i, (a, b, c, l) in enumerate(((620, 1080, 700, .2), (700, 1240, 820, .16), (560, 930, 600, .24), (780, 1150, 690, .18))):
        z = glide(((0, a), (l * .3, b), (l, c)), l, ((1, 0), (2, -6), (3, -8), (4, -14), (5, -18)), f"mi{i}") * env(l, (0, -30), (.02, 0), (l * .7, -3), (l, -36)) * (1 + .3 * peak(low(noise(l, f"mj{i}"), 300, 1)))
        y.append(near(low(mix((knock(105 + 8 * i, .12, f"mk{i}", 520), 0, 0), (peak(low(noise(.09, f"ml{i}"), 700, 1) * np.exp(-T(.09) / .02)), 0, -6), (peak(z), .075, -7)), 3000, 1), .3, -18))
    r += give("spel_mis", y, -21)
    y = []
    for i, l in enumerate((.24, .2, .28, .22)):
        n = noise(l, f"sp{i}"); z = band(n, 700, 3400, 1) * env(l, (0, -34), (.018, 0), (l * .6, -5), (l, -42)) + .5 * band(n, 350 + 40 * i, 900, 2) * env(l, (0, -30), (.03, 0), (l, -44))
        y.append(near(low(mix((peak(z), 0, 0), (peak(pops(.16, 9, 700, 1900, f"sq{i}", .008)), l * .62, -10), (drop(520 + 60 * i, .012), 0, -12)), 3600, 1), .2, -20))
    r += give("spel_spuit", y, -25)
    kr = own2("brug_touw") + own2("houtkraak"); gr = own2("stap_gras"); y = []
    for i in range(4): y.append(near(low(mix((peak(cap(pitch(kr[i % len(kr)], (.92, 1.08, 1., .85)[i]), .6, .3)), 0, 0), (peak(swish(.42, 260, 1500, f"to{i}", .35)), .12, -8), (peak(cap(pitch(gr[i % len(gr)], .8), .35, .2)), .2, -6), (knock(92, .1, f"tp{i}", 380), .19, -8)), 2600, 1), .25, -19))
    r += give("spel_touw", y, -22)
    mud = own2("mud_splash"); mo_ = own2("modderbel"); y = []
    for i in range(4):
        zuig = glide(((0, 170), (.12, 250), (.2, 420)), .2, ((1, 0), (2, -8), (3, -16)), f"mz{i}") * env(.2, (0, -30), (.14, -4), (.19, 0), (.2, -30))
        y.append(near(low(mix((peak(cap(pitch(mud[i % len(mud)], .7 + .05 * i), .75, .45)), 0, 0), (boom(74, 46, .4, .09), .004, -3), (peak(band(noise(.4, f"mw{i}"), 140, 620, 1) * env(.4, (0, -12), (.05, 0), (.4, -36))), .03, -7), (peak(zuig), .68 + .03 * i, -9), (drop(300 + 30 * i, .045, 1.8), .87 + .03 * i, -5)), 1900, 1), .3, -18))
    r += give("spel_modder", y, -19)
    sp = own2("splash_big"); kl = own2("splash_small"); y = []
    for i in range(2):
        z = band(noise(1.2, f"em{i}"), 260, 2300, 1) * env(1.2, (0, -20), (.05, 0), (.4, -3), (.75, -14), (1.2, -44)) * np.clip(1 + .5 * slow(1.2, 14., f"en{i}")[:int(1.2 * SR)], .3, 2)
        y.append(near(low(mix((peak(cap(pitch(sp[i % len(sp)], 1.05 - .1 * i), 1.1, .6)), 0, 0), (peak(z), .02, -4), (knock(330, .1, f"eo{i}", 1300), 0, -9), *[(drop(560 + 130 * j + 40 * i, .02), .92 + .14 * j, -15 - 3 * j) for j in range(4)]), 3200, 1), .4, -17))
    return r + give("spel_emmer", y, -20)
@make
def dorp_():
    r = []; C5 = 523.251
    GOUD = [(1, 0, 1.5), (2, -5, 1.), (3, -13, .6), (4.02, -17, .4), (5.4, -24, .25), (.5, -15, 1.4)]          # tuned like a hand bell: only octaves and fifths, so it can play a song
    r += give("dorp_bel", hall(low(mix((modes(1.6, C5, GOUD, .0012, "db"), 0, 0), (knock(420, .03, "dc", 3000), 0, -16)), 5200, 1), 1.2, -17, 2800, .03)[:int(2.2 * SR)], -20)
    gl = noise(.6, "dg"); ys = band(gl, 900, 1500, 2) + .6 * band(gl, 2300, 3000, 2); ys = peak(ys * env(.6, (0, -30), (.07, 0), (.5, -7), (.6, -26)) * np.clip(1 + .4 * slow(.6, 22., "dh")[:int(.6 * SR)], .3, 2))
    r += give("dorp_glas", near(low(mix((ys, 0, -9), (peak(low(noise(.6, "di"), 300, 1) * env(.6, (0, -24), (.1, 0), (.6, -24))), 0, -14), (modes(.55, 1660, GLASS, .0007, "dj"), .6, 0), (knock(260, .05, "dk", 1500), .6, -8), (peak(pops(.42, 26, 1500, 3400, "dl", .006)), .62, -19)), 5200, 1), .4, -18), -25)
    # A yodel: a throat that jumps from its chest into its head and back, on "o" and "u". Counted out, nobody sang it.
    def zing(notes, seed):
        y = np.zeros(int((sum(n[1] for n in notes) + .25) * SR)); at = 0.; was = notes[0][0]
        s = len(y) / SR; t = T(s)[:len(y)]; pts = []; chest = []
        for f, d in notes: pts += [(at + .028, f), (at + d - .004, f)]; chest += [(at + .012, 1. if f < 480 else 0.), (at + d - .004, 1. if f < 480 else 0.)]; at += d
        pts = [(0, notes[0][0] * .94)] + pts; f = np.exp(np.interp(t, [p[0] for p in pts], np.log([p[1] for p in pts]))); held = np.interp(t, (at - notes[-1][1] + .15, at - notes[-1][1] + .4), (0, 1))
        f = f * (1 + .011 * held * np.sin(2 * np.pi * 5.6 * t)) * (1 + .004 * np.resize(slow(s + .1, 6., seed), len(t))); ph = 2 * np.pi * np.cumsum(f) / SR; c = np.interp(t, [p[0] for p in chest], [p[1] for p in chest])
        F = lambda h, forms: sum(lin(g) * np.exp(-.5 * ((h - fc) / bw) ** 2) for fc, bw, g in forms); O_ = ((480, 130, 0), (860, 170, -4), (2500, 350, -20), (3200, 400, -26)); U_ = ((640, 210, 0), (1150, 260, -12), (2400, 380, -24), (3300, 400, -30))
        for k in range(1, 12): y += np.sin(k * ph + .3 * k) * (c * F(k * f, O_) * k ** -.25 + (1 - c) * F(k * f, U_) * k ** -.9 * 1.15)
        br = band(noise(s, seed + "b")[:len(y)], 900, 3000, 1); y = peak(y) + .035 * peak(br); e = np.ones(len(y)); q = 0.
        for _, d in notes: e *= 1 - .55 * np.exp(-((t - q) / .016) ** 2) * (q > 0); q += d
        return y * e * env(s, (0, -40), (.05, -3), (.13, 0), (at - .12, -2), (at + .2, -44))[:len(y)]
    G4, C5_, E5, G5, A4 = 392., 523.25, 659.26, 783.99, 440.
    r += give("dorp_jodel", [hall(low(zing(n, f"jo{i}"), 3400, 1), .7, -17, 2000, .04) for i, n in enumerate((((G4, .24), (E5, .3), (C5_, .16), (G4, .2), (E5, .62)), ((329.6, .2), (C5_, .24), (G4, .18), (E5, .26), (C5_, .6)), ((G4, .3), (G5, .34), (E5, .2), (C5_, .62))))], -20)
    s = 5.; t = T(s); hum = sum(lin(d) * np.sin(2 * np.pi * round(f * s) / s * t + f) for f, d in ((55, 0), (110, -4), (165, -13), (220, -15), (330, -24))) * (1 + .1 * np.sin(2 * np.pi * 3 * t / s)); wind = peak(steady(160, 900, s, "ka", -4, 1)) * swell(s, .4, .5, "kb", .3); kra = np.zeros(len(t)); kk = own2("houtkraak")
    ring(kra, peak(low(cap(pitch(kk[0], .7), .9, .5), 1300, 1)), 1.3, 0); ring(kra, peak(low(cap(pitch(kk[1], .8), .6, .4), 1300, 1)), 3.6, -7)
    r += give("dorp_kabel", dull(.35 * peak(hum) + .62 * wind + .34 * peak(kra), 1700, 1), -25, circle=True)
    s = 4.; n = lambda a, b, k: peak(steady(a, b, s, k, 0, 2)); hol = n(210, 290, "sl1") + .7 * n(400, 510, "sl2") + .4 * n(690, 860, "sl3"); jit = np.clip(1 + .45 * np.resize(slow(s, 7., "sl4"), len(hol)), .3, 2); jit[-2400:] = np.linspace(jit[-2401], jit[0], 2400); hob = np.zeros(int(s * SR)); q = rng("sl5")
    for j in range(46): ring(hob, knock(q.uniform(170, 260), .05, f"sl{j % 9}", 1100), (j + q.uniform(-.3, .3)) * s / 46, -10 * q.random())
    r += give("dorp_slee", dull(peak(hol) * jit * .7 + .38 * peak(hob) + .16 * n(1100, 2300, "sl6"), 1900, 1), -21, circle=True)
    s = 3.; y = np.zeros(int(s * SR))
    for j in range(5): ring(y, low(mix((boom(88 + 5 * (j * 2 % 5), 54 + 3 * (j * 2 % 5), .5, .1), 0, 0), (modes(.2, 190 + 14 * j, WOOD, .003, f"st{j}"), 0, -8), (peak(band(noise(.22, f"su{j}"), 250, 1100, 1) * env(.22, (0, 0), (.22, -38))), .012, -13), (knock(240, .05, f"sv{j}", 900), -.0 + .27, -17)), 900, 1), j * s / 5 + (.012, -.008, .01, 0, -.012)[j] + .02, (0, -1.5, -.8, -2, -1)[j])
    wet = hall(y, 1.2, -9, 700, .04); w = wet[:len(y)].copy(); w[:len(wet) - len(y)] += wet[len(y):][:len(y)]
    r += give("dorp_stamp", w, -21, circle=True)
    y = []; bol = own("beek"); 
    for i, p in enumerate((1., 1.18)):
        piep = glide(((0, 520 * p), (.1, 760 * p), (.24, 610 * p)), .24, ((1, 0), (2, -5), (3, -12), (4, -17)), f"pz{i}") * env(.24, (0, -34), (.05, 0), (.17, -5), (.24, -40)); terug = glide(((0, 640 * p), (.12, 470 * p)), .12, ((1, 0), (2, -6), (3, -13)), f"pq{i}") * env(.12, (0, -30), (.04, 0), (.12, -34))
        y.append(near(low(mix((peak(piep), 0, -9), (peak(terug), .5, -14), (knock(150, .09, f"pk{i}", 900), .23, -5), (drop(190 + 20 * i, .07, 1.9), .27, -2), (drop(310, .04, 1.6), .37, -7), (peak(band(noise(.4, f"pw{i}"), 350, 2300, 1) * env(.4, (0, -26), (.07, 0), (.4, -40)) * np.clip(1 + .6 * slow(.4, 18., f"px{i}")[:int(.4 * SR)], .2, 2)), .3, -7)), 2800, 1), .3, -18))
    r += give("dorp_zwengel", y, -23)
    return r
@make
def piano():
    # Four bars of a rag of our own, three times another one. The piano is counted out: two strings to a note, a little beside each other, as in a saloon.
    memo = {}
    def toets(m, d):
        k = (m, round(d, 3))
        if k in memo: return memo[k]
        f = 440 * 2 ** ((m - 69) / 12); q = rng(f"pi{m}"); s = min(1.6, d + .28); t = T(s); y = np.zeros(len(t)); B = .0004 * 2 ** ((m - 48) / 14); ring_ = 1.9 * 2 ** (-(m - 48) / 20)
        for c in (-7., 6.):
            for n in range(1, 15):
                h = n * f * 2 ** (c / 1200) * np.sqrt(1 + B * n * n)
                if h > 6500: break
                y += np.sin(2 * np.pi * h * t + q.uniform(0, 6)) * abs(np.sin(np.pi * n * .13)) * n ** -.75 * np.exp(-t * (1 + .32 * n) / ring_ * 2.2)
        y = y * np.minimum(1, t / .0018) * np.where(t > d, np.exp(-(t - d) / .06), 1.); y = peak(y) + lin(-15) * np.pad(knock(230, .05, f"ph{m}", 1900), (0, max(0, len(t) - int(.05 * SR))))[:len(t)]; memo[k] = y; return y
    b = 60 / 168.; r = []
    CH = {"C": (36, 43, (60, 64, 67)), "F": (41, 36, (60, 65, 69)), "G": (43, 38, (59, 62, 65)), "A": (45, 40, (61, 64, 67)), "D": (38, 45, (60, 62, 66))}
    TUNES = (("C", "A", "DG", "C", "76 79 84 76 79 84 81 79 | 73 76 81 73 76 81 79 76 | 74 78 81 78 74 77 79 83 | 84 79 76 79 84 - 84 -"),
             ("C", "F", "CG", "C", "72 76 - 79 - 76 79 81 | 77 81 - 84 - 81 77 74 | 76 79 - 76 74 77 - 74 | 72 76 79 76 72 - 84 -"),
             ("F", "C", "DG", "C", "81 - 81 80 81 84 - 81 | 79 - 79 78 79 84 - 79 | 78 81 74 78 77 - 83 79 | 84 88 84 79 84 - 72 -"))
    for i, T4 in enumerate(TUNES):
        y = np.zeros(int((16 * b + 1.6) * SR)); q = rng(f"tu{i}")
        for bar, ch in enumerate(T4[:4]):
            for beat in range(4):
                lo_, alt, tri = CH[ch[-1] if beat > 1 else ch[0]]; at = (bar * 4 + beat) * b + abs(q.normal(0, .004)); last = bar == 3 and beat == 3
                if last: continue
                for m in ((lo_ if beat == 0 else alt if len(ch) < 2 else lo_), (lo_ if beat == 0 else alt if len(ch) < 2 else lo_) - 12) if beat % 2 == 0 else tri: z = toets(m, b * .55); a = int(at * SR); y[a:a + len(z)] += z * lin(-7 if beat % 2 == 0 else -11)
            for j, m in enumerate(T4[4].split("|")[bar].split()):
                if m == "-": continue
                at = (bar * 4 + j / 2 + (.06 if j % 2 else 0)) * b; z = toets(int(m), b * .5); a = int(at * SR); y[a:a + len(z)] += z * lin(-3 - 2.5 * (j % 2) - 1.5 * q.random())
                if j % 4 == 0: z = toets(int(m) - 12, b * .5); y[a:a + len(z)] += z * lin(-9)
        r.append(tidy(hall(low(peak(y), 3000, 1), .7, -14, 2200, .015)[:int(6.7 * SR)], .001, .5))
    return give("dorp_piano", r, -21)
@make
def huis_en_schip():
    r = []; TIN = [(1, 0, 1.3), (2.0, -21, .8), (6.27, -19, .16), (3.01, -28, .5), (17.5, -32, .04)]
    r += give("speeldoos", near(low(mix((modes(1.4, 523.251, TIN, .0008, "sd"), 0, 0), (modes(.18, 310, WOOD, .001, "se"), 0, -15), (knock(900, .012, "sf", 3800), 0, -20)), 6000, 1), .3, -21), -21)
    y = []
    for i in range(3):
        u = .3; fl = band(noise(u, f"ku{i}"), 500, 2300, 1) * env(u, (0, -16), (.04, 0), (u, -40)) * (.55 + .45 * np.sin(2 * np.pi * (31 + 3 * i) * T(u)))
        y.append(near(low(mix((boom(92 - 6 * i, 52, .36, .07), 0, 0), (peak(low(noise(.2, f"kv{i}"), 330, 2) * env(.2, (0, -8), (.012, 0), (.2, -40))), 0, -2), (peak(fl), .035, -13)), 1700, 1), .25, -20))
    r += give("kussen", y, -19)
    BAL = [(1, 0, .06), (1.72, -5, .045), (2.6, -11, .03)]; y = []
    for i in range(3):
        q = rng(f"bb{i}"); lay = []
        for w in range(2):                                             # two strides through them: each time a wave of balls rolls away and knocks together
            for j in range(34): t = .04 + .46 * w + .4 * q.beta(1.6, 2.6); lay.append((modes(.1, q.uniform(430, 1050), BAL, .0012, f"bc{i}{w}{j}"), t, -3 - 14 * q.random()))
        lay += [(peak(swish(.42, 180, 900, f"bd{i}{w}", .4)), .46 * w, -10) for w in range(2)]; y.append(near(low(mix(*lay), 2700, 1), .35, -18))
    r += give("ballenbak", y, -23)
    s = 6.; bo = low(own("boeg"), 1500, 1); z = .6 * grains(pitch(bo, .72), s, "bg", 1.5, 4) + .5 * peak(steady(90, 520, s, "bg2", -4, 1)) * swell(s, .34, .55, "bg3", .35) + .16 * peak(steady(900, 2600, s, "bg4", -5, 1)) * swell(s, .34, .8, "bg3", .15)
    return r + give("boeggolf", dull(z, 1600, 1), -22, circle=True)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
