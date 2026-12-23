# For the part "bruggen" (what lives and turns on the bridges) and dieren (the families of the new land), notes/klank-vraag-bruggen.md and -dieren.md.
from maak13 import *
from maak13 import own
ALL = {}
def make(f): ALL[f.__name__] = f; return f
hz = lambda k: 261.63 * 2 ** (k / 12)
def swim(s, hz_, how, seed): return 1 + how * np.sin(2 * np.pi * hz_ * T(s) + rng(seed).uniform(0, 6))
def cavern(x, s=2.6, wet=-9, dark=1100): return hall(low(x, 2400, 1), s, wet, dark, .05)
def hum(s, notes, c, seed, br=.2): return stem(c, seed, s, notes, ((0, -40), (min(.12, s * .3), 0), (max(s - .35, s * .6), -3), (s, -45)), br)
@make
def brug_machine():
    r = []; b = 2.; hit = lambda g: mix((modes(.9, 1180, BELL, .001, "bk"), 0, g), (modes(.05, 2600, IRON, .0005, "bk2"), 0, g - 14))
    y = np.zeros(int(b * SR))
    for i in range(6): ring(y, hit(0 if i % 2 else -1.5), i * b / 6)
    r += give("brug_klok", dull(y, 2600, 1), -21, circle=True)
    b = 4.; cr = high(clip(340634), 60, 1); cog = np.zeros(int(b * SR)); g = rng("cog")
    for i in range(16): ring(cog, mix((knock(170 + 14 * (i % 3), .06, f"cg{i}", 1300), 0, 0), (modes(.09, 420, IRON, .001, f"ch{i % 4}"), .004, -13)), i * b / 16 + g.normal(0, .003), -3 * g.random())
    t = T(b); mo_ = sum(lin(-5 * (k - 1)) * np.sin(2 * np.pi * 50 * k * t + k) for k in range(1, 8)) * (1 + .12 * np.sin(2 * np.pi * 2 * t))
    r += give("brug_motor", dull(.3 * peak(mo_) + peak(cog) + .16 * peak(grains(low(cr, 900, 1), b, "bm", .7, 5)), 1500, 1), -21, circle=True)
    b = 3.; wh = np.zeros(int(b * SR)); g = rng("mand")
    for i in range(21): ring(wh, knock(330 + 40 * (i % 2), .04, f"mw{i % 5}", 1900), i * b / 21 + g.normal(0, .004), -5 * g.random())
    r += give("brug_mand", dull(peak(wh) + .22 * peak(steady(260, 1400, b, "touw", -3, 1)) * (1 + .3 * np.sin(2 * np.pi * 7 * T(b) / b)), 2200, 1), -23, circle=True)
    y = np.zeros(int(b * SR))
    for i in range(9): ring(y, mix((modes(.35, 1568 + 60 * (i % 3), GLASS, .001, f"bo{i}"), 0, -4), (knock(260, .05, f"bp{i}", 1500), 0, 0)), i * b / 9, -2 * (i % 2))
    r += give("brug_bol", dull(peak(y) + .3 * peak(steady(110, 640, b, "bol", -4, 1)), 2600, 1), -23, circle=True)
    mi = peak(own("lijn_mijn")); mi = fit(mi, 3.) if abs(len(mi) / SR - 3) < .05 else grains(mi, 3., "mk", .5, 5); hol = np.zeros(int(b * SR)); g = rng("plank")
    for i in range(15): ring(hol, knock(94 + 9 * (i % 4), .15, f"pl{i}", 520), i * b / 15 + g.normal(0, .006), -5 * g.random())
    r += give("brug_mijnkar", dull(.7 * peak(mi) + .8 * peak(hol) + .3 * peak(steady(70, 300, b, "mkr", -3, 1)), 2300, 1), -19, circle=True)
    s = 6.; t = T(s); ae = np.zeros(len(t))
    for i, (f, d) in enumerate(((196, 0), (293.66, -4), (392, -6), (587.3, -13), (440, -12))): fr = round(f * s) / s; ae += lin(d) * np.sin(2 * np.pi * fr * t + .8 * np.sin(2 * np.pi * (1 + i % 2) * t / s + i)) * (.5 + .5 * np.sin(2 * np.pi * (1 + i % 3) * t / s + 1.7 * i)) ** 1.5
    r += give("brug_wind", dull(peak(ae) + .5 * peak(steady(150, 900, s, "bw", -3, 1)) * (1 + .45 * np.sin(2 * np.pi * t / s + .5)), 1500, 1), -23, circle=True)
    k = [own(x) for x in ("houtkraak", "houtkraak_2", "houtkraak_3") if (OUT / f"{x}.wav").exists()]; ro = [own(x) for x in ("mast", "mast_2") if (OUT / f"{x}.wav").exists()] or k
    return r + give("brug_touw", [near(low(mix((peak(cap(pitch(k[i % len(k)], v), .6, .3)), 0, 0), (peak(cap(pitch(ro[i % len(ro)], v * 1.1), .5, .3)), .06, -8), (knock(150 + 20 * i, .09, f"bt{i}", 900), .02, -6)), 2200, 1), .3, -20) for i, v in enumerate((.95, 1.1, .85, 1.2))], -23)
@make
def brug_reuzen():
    r = []; sn = high(raw("reus_snurk"), 40, 1); s = len(sn) / SR; e = level(sn, .05)
    r += give("brug_trol_snurk", [low(peak(sn), 2000, 1), low(peak(pitch(sn, .88)), 1800, 1)], -20)
    r += give("brug_trol_wakker", [cavern(mix((hum(.8, ((0, 82), (.4, 80), (.8, 124)), 330, f"tw{i}", .3), 0, 0), *[(hum(d, ((0, a), (d, b_)), 360, f"tx{i}{j}", .15), at, -1 - j) for j, (at, d, a, b_) in enumerate(((1.15, .26, 116, 122), (1.45, .26, 124, 118), (1.75, .7, 138, 92)))]) * 1., 1.6, -12) for i in range(2)], -20)
    tune = lambda ks, i: cavern(mix(*[(hum(.78 if j < 3 else 1.1, ((0, hz(k - 24) * .97), (.1, hz(k - 24)), (.7, hz(k - 24))), 250, f"re{i}{j}", .2), .62 * j, -.5 * j) for j, k in enumerate(ks)]), 2., -11, 800)
    r += give("brug_reus", [tune(k, i) for i, k in enumerate(((0, 4, 7, 5), (7, 4, 5, 0), (0, 2, 7, 4)))], -20)
    ho = own("hohoho"); on = onsets(ho, .15, 6) or [.02]; vo = lambda s, a, b_, seed: peak(shape(stem(420, seed, s, ((0, a), (s * .25, b_), (s, a * .86)), ((0, -40), (.07, 0), (s * .7, -2), (s, -42)), .12), lambda f: 1 + 1.6 * np.exp(-.5 * (np.log2(np.maximum(f, 1) / 430) / .35) ** 2)))
    r += give("brug_sneeuwpop", [hall(low(mix((vo(.95, 118, 150, f"hs{i}"), 0, 0), (vo(.62, 165, 210, f"ht{i}"), 1.05, 0)), 2200, 1), 1.3, -12, 1500, .06) for i in range(2)], -19)
    return r
@make
def brug_dieren():
    r = []; pa = high(raw("papegaai_2"), 250, 1); toet = lambda f, s, k: peak(shape(reed(s, f, 14, -5., 1500, k, .015, .05, .05, .01), lambda q: 1 + 2 * np.exp(-.5 * (np.log2(np.maximum(q, 1) / 1500) / .3) ** 2))) * (1 + .25 * np.sin(2 * np.pi * 38 * T(s)))
    lach = lambda i: mix(*[(peak(part(pa, a, a + .16, .01, .06)) if len(pa) / SR > a + .2 else toet(700, .1, i), .09 * 0 + .13 * j, -j) for j, a in enumerate(np.linspace(.05, max(.1, len(pa) / SR - .4), 5))])
    r += give("brug_papegaai", [near(low(mix((toet(415 + 20 * i, .2, f"pt{i}"), 0, -1), (toet(415 + 20 * i, .34, f"pu{i}"), .3, 0), (lach(i), .85, -2)), 3300, 1), .5, -15) for i in range(2)], -20)
    ow = [own(k) for k in ("uil", "uil_2", "uil_3") if (OUT / f"{k}.wav").exists()]; r += give("brug_uil", [near(low(peak(cap(x, 1.8, .5)), 1900, 1), .8, -14) for x in ow[:2]], -21)
    mm = [own(k) for k in ("marmot", "marmot_2") if (OUT / f"{k}.wav").exists()]; r += give("brug_marmot", [near(low(peak(cap(pitch(x, v), .5, .2)), 3000, 1), .9, -13) for x, v in zip(mm * 2, (.95, 1.06))], -24)
    cl = lambda f, k: mix((knock(f, .05, k, 2200), 0, 0), (modes(.09, f * 2.4, WOOD, .0008, k), .002, -5))
    r += give("brug_schalen", [near(low(mix((cl(480 + 40 * i, f"sc{i}"), 0, 0), (cl(620 + 40 * i, f"sd{i}"), .11 + .02 * i, -1), (cl(500 + 40 * i, f"se{i}"), .27, -4)), 3000, 1), .3, -18) for i in range(3)], -23)
    r += give("brug_parel", [hall(low(mix(*[(modes(1.6, hz(k), BAR, .03, f"pr{k}"), .11 * i, -1.2 * i) for i, k in enumerate((0, 7, 12, 16, 19))], (pops(.5, 9, 300, 900, "prb"), 0, -16)), 2600, 1), 1.6, -11, 2200)], -23)
    sk = high(raw("scholekster"), 500, 1); wi = high(clip(120107), 200, 1); r += give("brug_scholekster", [near(low(mix((peak(cap(pitch(sk, v), 2.2, .8)), 0, 0), (peak(cap(pitch(wi, 1.2), 1., .6)), 0, -13)), 3600, 1), 1., -14) for v in (.92, 1.02)], -22)
    ze = high(raw("zeehond"), 120, 1); on = [t for t in onsets(ze, .3, 6) if t + .9 < len(ze) / SR][:3] or [.05]; zz = lambda i, v, s: near(low(peak(part(pitch(ze, v), on[i % len(on)] / v, on[i % len(on)] / v + s, .03, .3)), 2400, 1), .6, -15)
    r += give("brug_zeehond", [zz(0, 1.5, .8), zz(1, 1.62, .7)], -22); r += give("dier_zeehond", [zz(0, 1.12, 1.), zz(1, 1.2, .9), zz(2, 1.05, 1.1)], -21)
    ha = high(clip(319619), 700, 1); t0 = (onsets(ha, .5, 6) or [.05])[0]; r += give("brug_havik", [hall(low(peak(part(ha, max(0, t0 - .03), t0 + 1.7, .03, .4)), 3200, 1), 1.8, -9, 2200, .06)], -25)
    ho_ = own("horn_car"); r += give("brug_toeter_tunnel", [hall(low(pitch(ho_, v), 1300, 1), 3.4, 6, 1000, .09)[int(.32 * SR):int(3. * SR)] * env(2.68, (0, -3), (.3, 0), (2.68, -40))[:int(2.68 * SR)] for v in (1., .86)], -23)
    g = lambda s, f, k: reed(s, f, 14, -6., 520, k, .09, .22, .05, .003); hoorn = mix((g(1.05, 130.8, "sh1"), 0, 0), (g(1.05, 164.8, "sh2"), 0, -4), (g(.42, 130.8, "sh3"), 1.2, -1), (g(.42, 164.8, "sh4"), 1.2, -5), (g(1.2, 130.8, "sh5"), 1.78, 0), (g(1.2, 164.8, "sh6"), 1.78, -4))
    r += give("brug_schipshoorn", [hall(low(hoorn, 1300, 1), 2.2, -12, 1200, .08)], -18)
    return r + give("brug_ijs", [near(low(mix((modes(1.2, 523.25, [(1, 0, 1.2), (2.76, -13, .5), (5.4, -22, .25), (2.01, -20, .8)], .001, "ij"), 0, 0), (modes(.05, 2300, GLASS, .0005, "ij2"), 0, -17)), 5200, 1), .8, -14)], -21)
@make
def dier_klein():
    r = []; tik = lambda f, k: mix((knock(f, .05, k, 2300), 0, 0), (modes(.08, f * 2.2, WOOD, .0008, k), 0, -4))
    def klep(i):
        t, at, step = 0., [], .052
        while t < 1.75: at.append(t); t += step * (1 + .06 * rng(f"oo{i}{t:.2f}").standard_normal()); step *= 1.035
        return mix(*[(tik(560 + 60 * i + 40 * (j % 3) + (70 if j % 2 else 0), f"ov{i}{j % 7}"), a, -7 * a / 1.75 - 2 * (j % 2)) for j, a in enumerate(at)], *[(tik(470, f"ow{j}"), 1.95 + .1 * j, -7) for j in range(3)])
    r += give("dier_ooievaar", [near(low(klep(i), 3000, 1), .6, -14) for i in range(2)], -22)
    du = high(clip(138029), 120, 1); du = part(du, .1, min(len(du) / SR, 3.4), .05, .3); s = len(du) / SR; ru = lambda v, k: peak(low(high(pitch(du, v), 160, 1), 2300, 1)); w = lambda v: np.resize(ru(v, 0), int(3 * SR))
    r += give("dier_spreeuwen", [low((peak(steady(240, 1700, 3., f"sp{i}", -3, 1)) + .6 * w(v)) * env(3., (0, -40), (1.2, 0), (1.7, -1), (3., -44)), 2600, 1) for i, v in enumerate((1.3, 1.45))], -23)
    pe = [own(k) for k in ("dino_peep", "dino_peep_2", "dino_peep_3") if (OUT / f"{k}.wav").exists()] or [old("dino_peep")]; r += give("dier_ei", [near(mix((knock(210, .1, f"ei{i}", 700), 0, 0), (knock(225, .1, f"ej{i}", 700), .22, -1), (peak(low(cap(pe[i % len(pe)], .4, .2), 900, 2)), .55, -4)), .2, -22) for i in range(3)], -23)
    r += give("dier_konijn", [near(low(mix(*[(tik(900 + 50 * (j % 3), f"ko{i}{j}"), .055 * j, -9 - 3 * abs(np.sin(j * .9))) for j in range(9)], (peak(slide(1500, 1900, .09, f"kq{i}")) * np.exp(-T(.09) / .05), .58, -9)), 2600, 1), .15, -24) for i in range(2)], -28)
    mt = own("marmot"); vo_ = high(raw("vosje"), 400, 1); on = onsets(vo_, .25, 7)[:3] or [.05]; bl = lambda i, v: peak(cap(part(pitch(vo_, v), max(0, on[i % len(on)] / v - .01), on[i % len(on)] / v + .16, .004, .07), .16, .07)); r += give("dier_stokstaart", [near(low(mix((bl(i, 1.55), 0, 0), (bl(i + 1, 1.7), .24, -1)), 3600, 1), .4, -17) for i in range(3)], -23)
    ap = high(raw("hap"), 120, 1); sn = lambda s_, k: peak(swish(s_, 500, 2300, k, .4)); no = own("dier_paard_snuif")
    ch = own("dino_crunch") if (OUT / "dino_crunch.wav").exists() else old("dino_crunch"); smak = lambda i, k: mix((drop(300 + 40 * i, .035, 1.8), 0, -2), (peak(low(noise(.09, k), 1100, 2) * np.exp(-T(.09) / .025)), .01, 0))
    r += give("dier_hap", [near(low(mix((peak(cap(pitch(ap, v), .5, .25)), 0, 0), (smak(0, f"sm{i}a"), .62, -4), (smak(2, f"sm{i}b"), .92, -5), (smak(1, f"sm{i}c"), 1.22, -6)), 3200, 1), .2, -21) for i, v in enumerate((.9, 1.05))], -20)
    r += give("dier_snuffel", [near(low(mix((sn(.11, f"sf{i}a"), 0, -4), (sn(.11, f"sf{i}b"), .17, -3), (sn(.13, f"sf{i}c"), .34, -2), (peak(cap(pitch(no, .95), .6, .3)), .55, 0)), 2200, 1), .2, -22) for i in range(2)], -25)
    return r
@make
def dier_familie():
    r = []; ln = low(high(raw("leeuw_gaap"), 60, 1), 2200, 1); r += give("dier_leeuw", [near(peak(ln), .6, -15), near(peak(pitch(ln, .9)), .6, -15)], -20)
    zb = low(high(raw("zebra"), 220, 1), 3000, 1); r += give("dier_zebra", [near(peak(trim(x, -34, -38)), .7, -15) for x in (zb, pitch(zb, .92))], -20)
    aa = low(high(raw("aapje"), 220, 1), 3000, 1); r += give("dier_aap", [near(peak(trim(x, -34, -38)), .7, -15) for x in (aa, pitch(aa, 1.1), pitch(aa, .92))], -21)
    r += give("dier_giraf", [near(low(hum(1.6, ((0, 68 + 5 * i), (.7, 64 + 5 * i), (1.6, 104 + 6 * i)), 230, f"gi{i}", .25), 900, 1), .5, -15) for i in range(3)], -21)
    kr = lambda i: mix(*[(hum(.3, ((0, 72 + 4 * i), (.3, 60 + 4 * i)), 210, f"kk{i}{j}", .3), .34 * j, -1.5 * j) for j in range(3)], (pops(1.3, 34, 160, 520, f"kb{i}", .035), 0, -6)); r += give("dier_krokodil", [near(low(kr(i), 1000, 1), .5, -16) for i in range(2)], -21)
    ee = [own(k) for k in ("duck_quack", "duck_quack_2", "duck_quack_3") if (OUT / f"{k}.wav").exists()] or [old("duck_quack")]; e1 = high(raw("dier_eend"), 200, 1); on = onsets(e1, .15, 6)[:6] or [.02]
    q = lambda i, v: peak(part(pitch(e1, v), max(0, on[i % len(on)] / v - .01), on[i % len(on)] / v + .24, .004, .09)); r += give("dier_eend", [near(low(mix((q(i, 1.), 0, 0), (q(i + 1, 1.04), .29, -1), (q(i + 2, .97), .56, -2)), 2800, 1), .4, -17) for i in range(3)], -21)
    he = [own(k) for k in ("dier_hert", "dier_hert_2")]; bel = lambda f, k: modes(.5, f, GLASS, .001, k)
    r += give("dier_rendier", [near(low(mix((hum(.42, ((0, 96), (.42, 78)), 420, f"rd{i}", .5), 0, 0), (bel(1870, "rb1"), .5, -14), (bel(2210, "rb2"), .66, -15), (bel(1870, "rb3"), .9, -19)), 3200, 1), .4, -17) for i in range(2)], -23)
    ga = high(clip(137745), 250, 1); s = len(ga) / SR; r += give("dier_flamingo", [near(low(flutter(peak(part(pitch(ga, .8), a, a + 1.8, .06, .5)), 24, .35, f"fl{i}"), 2000, 1), .5, -16) for i, a in enumerate(np.linspace(.3, max(.5, s / .8 - 2.2), 3))], -23)
    return r
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
