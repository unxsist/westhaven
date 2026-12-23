# The magic pencil of the part "potlood": a line in the air that becomes a roller coaster.
from maak11 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
box = lambda k, s=1.: mix((modes(s, note(k), ((1, 0, .8), (3.93, -17, .3), (9.2, -30, .07)), .0015, f"bx{k}"), 0, 0), (modes(s, note(k + 12), GLASS, .001, f"by{k}"), 0, -17))     # a music box with a little bell in it
glint = lambda ks, step, s=.7, d=-2.: mix(*[(modes(s, note(k - 12), GLASS, .002, f"gl{k}{i}"), i * step, d * (len(ks) - 1 - i) * .5) for i, k in enumerate(ks)])
def slide(a, b, s, seed, wob=0.):                                                  # a slide whistle
    t = T(s); f = a * (b / a) ** (t / s) if not callable(a) else a(t); f = f * (1 + .006 * np.sin(2 * np.pi * 6 * t) + wob); ph = 2 * np.pi * np.cumsum(f) / SR
    return (np.sin(ph) + .16 * np.sin(2 * ph) + .05 * np.sin(3 * ph)) * env(s, (0, -40), (.03, 0), (s - .06, -1), (s, -45)) + .05 * band(noise(s, seed), 500, 2600, 1) * env(s, (0, -40), (.03, 0), (s, -40))
@make
def lijn_kort():
    r = []; cork = lambda k: peak(low(own(k), 3200, 1))
    r += give("lijn_pak", [near(low(mix((cork("pop_2"), 0, 0), (glint((12, 16, 19, 24, 28), .055), .07, -8)), 5200, 1), .5, -16), near(low(mix((cork("pop_4"), 0, 0), (glint((12, 17, 21, 24, 29), .055), .07, -8)), 5200, 1), .5, -16)], -20)
    r += give("lijn_weg", [near(low(mix((glint((24, 19, 16, 12), .05, .45), 0, -7), (cork("pop_3"), .19, -4)), 4200, 1), .4, -17)], -22)
    r += give("lijn_noot", [near(low(box(0 + 0, 1.), 5200, 1), .5, -18)], -21)
    loop_ = lambda s, f0, d: slide(lambda t: f0 * 2 ** (d * np.sin(np.pi * np.clip(t / s, 0, 1)) ** 1.0 / 12) * (1 + .02 * np.sin(2 * np.pi * 9 * t)), 0, s, f"lp{f0}")
    r += give("lijn_looping", [near(low(mix((loop_(.58, f0, d), 0, 0), (box(12, .7), .6, -1), (box(19, .7), .6, -8)), 4600, 1), .6, -16) for f0, d in ((523.25, 14), (587.33, 12))], -20)
    clack = mix((modes(.3, 330, IRON, .0008, "lk"), 0, -4), (knock(150, .12, "lk2", 1500), 0, 0), (modes(.2, 505, IRON, .0008, "lk3"), .045, -9))
    r += give("lijn_klik", [near(low(mix((clack, 0, 0), (box(7, .6), .16, -6), (box(12, .6), .25, -5), (box(16, .8), .34, -4)), 4400, 1), .6, -16)], -19)
    tok = lambda f, s_=.13: mix((knock(f, .07, f"tk{f}", 2000), 0, 0), (modes(s_, f * 2.7, WOOD, .0008, f), 0, -9), (slide(f * 1.9, f * 2.8, s_, f"tv{f}") * np.exp(-T(s_) / .05), .008, -13))
    r += give("lijn_paal", [near(low(tok(f), 3600, 1), .25, -19) for f in (310, 350, 280, 395)], -22)
    ta = lambda ks, s_: mix(*[(modes(s_, note(k - 12), BAR, .006, f"td{k}"), .006 * i, -2) for i, k in enumerate(ks)], *[(reed(s_, note(k - 24), 10, -8., 1300, f"tr{k}", .03, .2, .02, .002), 0, -9) for k in ks[:3]])
    r += give("lijn_klaar", [hall(low(mix(*[(tok(260 + 34 * i), .085 * i, -7 + .7 * i) for i in range(8)], (ta((0, 4, 7), .22), .74, -3), (ta((0, 5, 9, 12), .85) if False else ta((5, 9, 12, 17), .85), .93, 0), (glint((24, 28, 31, 36), .05), .97, -13)), 4400, 1), .9, -15, 3000)], -18)
    sq = high(raw("band_piep"), 700, 2); zz = lambda a, u, v: peak(bow_(part(sq, a, a + .14, .02, .05), u, v))
    paper = lambda s_, seed: peak(band(noise(s_, seed), 900, 4200, 1)) * np.sin(np.pi * T(s_) / s_) ** 1.4
    r += give("lijn_gum", [near(low(mix((zz(.3, .9, 1.3), 0, -3), (paper(.16, "gu1"), 0, -9), (zz(.8, 1.35, .95), .2, -3), (paper(.16, "gu2"), .2, -9), (zz(1.2, .95, 1.4), .38, -4), (peak(swish(.4, 260, 1700, "gu3", .2)), .5, -1)), 3400, 1), .4, -18)], -23)
    pg = [own(k) for k in ("bladzij", "bladzij_2", "bladzij_3")]
    r += give("lijn_wissel", [near(low(mix((peak(cap(p, .4, .2)), .04, -2), (slide(500 + 60 * i, 1300 + 90 * i, .16, f"lw{i}"), 0, -11), (glint((19, 24, 28), .04, .5), .14, -9)), 4400, 1), .5, -17) for i, p in enumerate(pg)], -21)
    dr = lambda s_: mix(*[(knock(170 + 12 * (i % 2), .07, f"rl{i}", 1500), t_, -13 + 11 * t_ / s_) for i, t_ in enumerate(np.arange(0, s_, .052))])
    return r + give("lijn_verras", [hall(low(mix((dr(.72), 0, -2), (peak(swish(.8, 300, 3200, "vr", .35)), .62, -3), (glint((12, 16, 19, 24, 28, 31, 36), .045), .74, -6), (box(12, .9), .76, -5)), 4600, 1), 1., -14, 3200)], -19)
@make
def lijn_ringen():
    r = []; s = 3.; t = np.arange(int(s * SR)) / SR; q = lambda f, s_=s: round(f * s_) / s_; w = lambda n, d, p=0.: d * np.sin(2 * np.pi * n * t / s + p)      # everything whole times round
    f0 = q(note(0)); rim = sum(lin(d) * np.sin(2 * np.pi * q(f0 * k) * t + w(n, .5, p)) * (1 + w(n + 2, .22, p)) for k, d, n, p in ((1, 0, 4, 0.), (1.0045, -7, 7, 1.), (2.32, -21, 5, 2.), (4.25, -31, 9, .5)))
    grit = np.zeros(int(s * SR)); g = rng("glitter")
    for i in range(70): ring(grit, modes(.09, g.uniform(1700, 3300), ((1, 0, .06),), .001, i), g.uniform(0, s), -16 * g.random())
    r += give("lijn_teken", dull(.8 * peak(rim) + .12 * peak(grit) + .06 * peak(steady(600, 2600, s, "lt", -4, 1)), 4200, 1), -25, circle=True)
    s = 2.; t = np.arange(int(s * SR)) / SR; steel = sum(lin(d) * np.sin(2 * np.pi * round(f * s) / s * t + 1.1 * np.sin(2 * np.pi * n * t / s)) * (1 + .3 * np.sin(2 * np.pi * (n + 1) * t / s + n)) for f, d, n in ((311, 0, 3), (466, -4, 5), (622, -9, 4), (933, -15, 7), (1244, -22, 6)))
    joint = [mix((knock(f, .05, f"lj{f}", 1500), 0, 0), (modes(.12, f * 4, IRON, .001, f), 0, -10)) for f in (190, 215, 205)]
    r += give("lijn_trein", dull(.42 * peak(steel) + .4 * peak(steady(260, 1700, s, "lr", -4, 1)) + .4 * peak(beats(s, (0, .09, .5, .59, 1., 1.09, 1.5, 1.59), joint, "lr2", 3)), 3200, 1), -21, circle=True)
    plank = [low(high(own(k), 90, 1), 1700, 1) for k in ("blok_hout", "blok_hout_2", "blok_hout_3", "blok_hout_4")]; cr = [cap(low(high(own(k), 150, 1), 1500, 1), .3, .2) for k in ("houtkraak_3", "houtkraak_6")]
    r += give("lijn_mijn", dull(.6 * peak(beats(s, np.arange(0, s, .125) + np.tile((0, .02), 8), [cap(p, .16, .1) for p in plank], "lm", 8)) + .35 * peak(beats(s, (0, .08, .66, .74, 1.33, 1.41), joint, "lm2", 3)) + .3 * peak(steady(110, 700, s, "lm3", -4, 1)) + .14 * peak(beats(s, (.4, 1.2), cr, "lm4", 4)), 2800, 1), -21, circle=True)
    n = 176; z = np.zeros(int(s * SR)); g = rng("kabel")
    for i in range(n): u = np.arange(int(.02 * SR)) / SR; f_ = 760 * (1 + .04 * g.standard_normal()); ring(z, (np.sin(2 * np.pi * f_ * u) + .6 * np.sin(2 * np.pi * f_ * 2.1 * u)) * np.exp(-u / .003), i * s / n, -2.5 * g.random())
    r += give("lijn_kabel", dull(.6 * peak(z) + .22 * peak(steady(500, 2600, s, "ka", -4, 1)) + .3 * peak(sum(np.sin(2 * np.pi * round(n / s * h) * t) / h ** 1.4 for h in range(1, 9))), 3000, 1), -23, circle=True)
    s = 4.; N = int(s * SR); f = np.fft.rfftfreq(N, 1 / SR); y = np.zeros(N); g = rng("koor")               # a choir far away: many throats on an open "oo", a wide chord
    for k in (-12, -5, 0, 4, 7, 11, 14):
        for v in range(5):
            f1 = round(note(k) * 2 ** (g.normal(0, .07) / 12) * s) / s; tt = np.arange(N) / SR; ph = f1 * tt + g.random() + .012 * f1 / 5.5 * np.sin(2 * np.pi * round(5.5 * s) / s * tt + g.uniform(0, 6)) / (2 * np.pi) * 3
            src = sum(np.sin(2 * np.pi * h * ph) / h for h in range(1, 9)); a = 1 + .45 * np.sin(2 * np.pi * g.integers(1, 4) * tt / s + g.uniform(0, 6)); y += src * a * lin(-3. * abs(k) / 12)
    H = sum(a / (1 + 1j * 4 * (f / c - c / np.maximum(f, 1))) for c, a in ((360, 1.), (780, .6), (2500, .07)))
    y = np.fft.irfft(np.fft.rfft(y) * H, N); air = peak(steady(700, 2600, s, "rb", -4, 1)) * swell(s, .8, .3, "rb2", .3)
    return r + give("lijn_regenboog", dull(.85 * peak(y) + .08 * air + .08 * peak(sum(lin(-3 * i) * np.sin(2 * np.pi * round(note(k) * s) / s * np.arange(N) / SR) * (.5 + .5 * np.sin(2 * np.pi * (i + 1) * np.arange(N) / N + i)) for i, k in enumerate((24, 28, 31)))), 2600, 1), -24, circle=True)
