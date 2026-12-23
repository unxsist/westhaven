# What grows, falls and blows at one spot (asked for by natuur-zuid and natuur-noord, notes/klank-vraag-natuur.md).
from maak12 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def own(key): f = OUT / f"{key}.wav"; return read(f if f.exists() else OLD / f"{key}.wav")          # mine, or the one that was there
def hush(x, hz, d=1): return low(peak(x), hz, d)
def cave(x, s=2.2, wet=-9, dark=1500): return hall(x, s, wet, dark, .035)
def drop(f, d=.05, up=1.5): t = T(6 * d); return np.sin(2 * np.pi * f * (t + (up - 1) * t * t / (12 * d))) * np.exp(-t / d) * np.minimum(1, t / .001)
def swellnoise(s, a, b, seed, *pts): return band(noise(s, seed), a, b, 1) * env(s, *pts)
def stem(c, seed, s, f0, d, hum=.35):                                                     # a throat with its mouth shut: harmonics under a soft lid
    t = T(s); f = np.interp(t, [p[0] for p in f0], [p[1] for p in f0]) * (1 + .012 * np.sin(2 * np.pi * 5.2 * t) + .01 * np.resize(slow(s + .1, 4., seed), len(t))); ph = 2 * np.pi * np.cumsum(f) / SR
    y = sum(lin(-7 * np.log2(k) + 7 * np.exp(-.5 * (np.log2(f.mean() * k / c) / .6) ** 2)) * np.sin(k * ph + k) for k in range(1, 14)); br = band(noise(s, seed + "b"), c * .6, c * 3, 1) * hum
    return peak((y + br * np.abs(y).mean() * 4) * env(s, *d))
@make
def zuid_vallen():
    r = []; ko = [own(k) for k in ("kokosnoot", "kokosnoot_2") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    r += give("zuid_kokos", [near(low(mix((knock(f, .13, f"zk{f}", dk), 0, 0), (modes(.16, f * 2.1, WOOD, .001, f), 0, -7), (sf, .002, sd), (knock(f * 1.2, .09, f"zl{f}", dk), .19, -11), (knock(f * 1.24, .07, f"zm{f}", dk), .29, -17)), 3200, 1), .3, -18)
        for f, dk, sf, sd in ((205, 700, peak(own("stap_zand")), -7), (240, 1500, modes(.14, 320, WOOD, .001, "zw"), -5), (262, 2300, peak(cap(low(own("steentje"), 2600, 3), .16, .1)), -9))], -20)
    pl = [hush(own(k), 3200) for k in ("splash_small", "splash_small_2", "splash_small_3")]
    r += give("zuid_kokos_plons", [near(mix((knock(170 + 20 * i, .1, f"kp{i}", 700), 0, -4), (peak(cap(x, .6, .35)), .012, 0), (drop(330 + 70 * i, .05), .1, -9)), .3, -18) for i, x in enumerate(pl)], -21)
    lf = [hush(x, 3600) for x in hits(high(own("palm_fall"), 200, 1), .2, 3, .01, .5, 6)[:1]] + [hush(own(k), 3600) for k in ("stap_blad", "stap_blad_3", "stap_blad_4")]
    r += give("zuid_blad", [near(mix((peak(cap(pitch(lf[1 + i], .8), .34, .2)), 0, 0), (peak(swish(.16, 220, 1100, f"zb{i}", .15)), .01, -5), (drop(900 + 130 * i, .012), .17, -17), (drop(1250 - 90 * i, .01), .25, -20), (drop(780, .013), .31, -22)), .3, -19) for i in range(3)], -23)
    r += give("zuid_krab", [near(low(mix(*[(peak(knock(f * (1 + .1 * np.sin(j * 2.1)), .02, f"kr{i}{j}", 3200)), j * g + .003 * np.sin(j * 5), -j * .9) for j in range(n)]), 3600, 1), .2, -22) for i, (f, g, n) in enumerate(((620, .021, 8), (700, .018, 9), (560, .024, 7), (760, .017, 10)))], -27)
    dry = high(own("straw_burst"), 300, 1); on = onsets(dry, .05, 5) or [.02, .1, .2, .3]
    r += give("zuid_tumble", [near(low(mix((peak(part(dry, a, a + .26, .02, .14)), 0, 0), (peak(cap(pitch(own("stap_blad" + v), 1.2), .2, .1)), .05, -5)), 3400, 1), .2, -21) for a, v in zip(np.linspace(.01, max(.05, len(dry) / SR - .4), 4), ("", "_2", "_3", "_4"))], -26)
    r += give("zuid_schelp", [near(low(mix((peak(swish(.4, 90, 420, "zs", .7)), 0, -9), (knock(118, .2, "zs1", 500), .36, 0), (modes(.2, 260, WOOD, .003, "zs2"), .36, -12), (pops(.35, 7, 240, 700, "zs3"), .4, -12)), 900, 2), .5, -14)], -22)
    cr = [_kr for _kr in (peak(own("houtkraak")), peak(own("houtkraak_2")))]
    return r + give("zuid_liaan", [near(low(mix((cap(pitch(cr[0], 1.25), .7, .3), 0, 0), (peak(cap(pitch(own("stap_blad_2"), .9), .3, .2)), .1, -13)), 2400, 1), .3, -18), near(low(mix((cap(pitch(cr[1], 1.4), .3, .15), 0, -5), (peak(swish(.65, 140, 1300, "zl9", .4)), .08, 0)), 2600, 1), .3, -18)], -22)
@make
def zuid_heet():
    r = []; ge = high(raw("geiser"), 60, 1)
    b = 4.; bub = lambda n, lo_, hi_, k, tail: pops(b, n, lo_, hi_, k, tail, 1.5); e = 1 + .5 * np.sin(2 * np.pi * T(b) / b - 1.4)
    r += give("zuid_geiser_borrel", dull(bub(46, 90, 240, "gb1", .05) * e + .6 * bub(60, 220, 620, "gb2", .03) + .5 * peak(steady(35, 150, b, "gb3", -3, 1)), 1100, 1), -21, circle=True)
    n = min(4.6, len(ge) / SR - .85); rush = low(ge[int(.8 * SR):int((.8 + n) * SR)], 1900, 1) * env(n, (0, -14), (.12, 0), (n - 1.6, -2), (n, -42))[:int(n * SR)]
    r += give("zuid_geiser_spuit", [mix((peak(boom(95, 60, .4, .09)), 0, -3), (cap(own("pop_3"), .3), 0, -8), (peak(rush), .05, 0))], -18)
    tail = part(ge, min(1.2, len(ge) / SR - 2.2), None, .05, .05); r += give("zuid_geiser_spuit2", dull(grains(low(tail, 1900, 1), 4., "gs2", .8, 5), 3400, 1), -20, circle=True)
    r += give("zuid_sis", [near(low(band(noise(1.6, f"zsis{i}"), a, b, 1) * env(1.6, (0, -34), (.16 + .08 * i, 0), (.7, -7), (1.6, -44)) + .25 * peak(pops(1.6, 14, 300, 800, f"zsp{i}", .02)) * env(1.6, (0, 0), (1.6, -30)), 2300, 1), .5, -16) for i, (a, b) in enumerate(((420, 2100), (300, 1500), (520, 2700)))], -25)
    mud = [own(k) for k in ("modderbel", "modderbel_2", "modderbel_3") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    blub = lambda f, k: mix((drop(f, .06, 1.7), 0, 0), (drop(f * 1.6, .03, 1.9), .07, -5), (peak(low(noise(.1, k), 700, 2) * np.exp(-T(.1) / .02)), .02, -10))
    t = T(.62); rude = np.interp(t, (0, .1, .35, .62), (92, 118, 96, 70)); ph = np.cumsum(rude * (1 + .09 * np.resize(slow(.7, 14., "rude"), len(t)))) / SR; pr = (np.maximum(0, np.sin(2 * np.pi * ph)) ** 3 - .25) * env(.62, (0, -30), (.03, 0), (.4, -3), (.62, -40))   # he is small
    r += give("zuid_modder", [near(low(blub(f, f"mu{f}"), 1500, 1), .3, -18) for f in (130, 168, 108)] + [near(low(mix((peak(band(pr, 80, 900, 1)), 0, 0), (blub(150, "mu9"), .48, -5)), 1300, 1), .3, -18)], -20)
    suck = lambda k, s: cave(low(mix((pops(s, 26, 110, 420, f"su{k}", .04, .6) * np.linspace(1, .4, int(s * SR)), 0, 0), (peak(bow_(low(noise(s * 1.2, f"sv{k}"), 420, 2), 1.3, .7))[:int(s * SR)] * env(s, (0, -20), (s * .4, -5), (s, -40)), 0, -4)), 900, 1), 1.4, -10, 700)
    r += give("zuid_spuitgat_zuigt", [suck(i, s) for i, s in enumerate((1.1, 1.25, 1.))], -21)
    ro = [low(high(raw(k), 45, 1), 3600, 1) for k in ("rots_klap_1", "rots_klap_2")]; sp = [hush(own(k), 3600) for k in ("splash_big", "splash_big_2", "splash_big_3") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    return r + give("zuid_spuitgat", [hall(mix((boom(62 + 5 * i, 36, .7, .17), 0, -1), (peak(swellnoise(2.4, 300, 3200, f"sg{i}", (0, -30), (.08, 0), (.5, -3), (1.2, -13), (2.4, -40))), .05, -4), (peak(cap(ro[i % 2], 2.2, 1.)), .03, -6), (peak(cap(sp[i % len(sp)], 1.6, .9)), .95, -8)), 1.1, -15, 1800, .03) for i in range(3)], -18)
@make
def zuid_lucht():
    r = []; wi = [high(clip(i), 160, 1) for i in (120107, 138029)]; pz = high(raw("papegaai_zwerm"), 160, 1); fl = lambda x, a, s: part(x, max(0, min(a, len(x) / SR - s)), min(len(x) / SR, a + s), .02, .7)
    r += give("zuid_vogels_op", [near(hush(pitch(fl(wi[1], .1, 1.9), 1.25), 4200), .5, -16), near(hush(pitch(fl(wi[1], .3, 1.5), .78), 2600), .5, -16), near(hush(fl(pz, 0., 2.6), 3800), .6, -15), near(hush(pitch(fl(wi[0], .1, 1.8), 1.1), 3800), .5, -16)], -20)
    b = 4.; ph = 2 * np.pi * T(b) * 3 / b                                                                                            # it turns three times in the circle
    r += give("zuid_stofhoos", dull(peak(steady(140, 900, b, "sh1", -2, 1)) * (1 + .5 * np.sin(ph)) + .35 * peak(steady(1200, 3800, b, "sh2", -2, 1)) * (1 + .6 * np.sin(ph + 1.2)), 3000, 1), -22, circle=True)
    s = 6.; t = T(s); tone = lambda f, a, p: np.sin(2 * np.pi * round(f * s) / s * t + p) * a; sw = 1 + .35 * np.sin(2 * np.pi * t / s) + .16 * np.sin(2 * np.pi * 2 * t / s + 1)
    r += give("zuid_duin", dull((tone(80, 1., 0) + tone(80.5, .5, 1) + tone(160, .55, 2) + tone(160.8, .3, .4) + tone(240, .16, 1.1) + tone(320.4, .08, 2.2)) * sw + .12 * peak(steady(250, 900, s, "du", -3, 1)), 700, 1), -20, circle=True)
    r += give("zuid_zand", dull(peak(steady(900, 4200, 3., "zz", -2, 1)) + .4 * peak(rattle(3., 500, 1500, 4000, "zz2", .003, 10)), 4200, 1), -27, circle=True)
    t = T(2.); g = sum(lin(-6 * i) * np.sin(2 * np.pi * f * t + i) for i, f in enumerate((1046.5, 1568., 2093., 3136.))) * env(2., (0, -46), (.55, 0), (.9, -4), (2., -50))
    return r + give("zuid_flits", [hall(low(peak(g) + .1 * peak(swellnoise(2., 1200, 3600, "fl", (0, -40), (.6, 0), (2., -44))), 3400, 1), 1.6, -9, 2800)], -27)
@make
def noord_ijs():
    r = []; sing = lambda f, k: np.sin(2 * np.pi * np.cumsum(f * (.42 + .58 * np.exp(-T(1.1) / .16))) / SR) * np.exp(-T(1.1) / .3)
    r += give("noord_ijs_krak", [hall(low(mix((knock(1300 + 150 * i, .02, f"ik{i}", 4200), 0, -4), (knock(900, .02, f"il{i}", 3400), .035 + .01 * i, -10), (sing(f, i), .006, -4), (sing(f * 1.47, i + 9), .012, -13)), 3800, 1), 1.3, -10, 1800, .02) for i, f in enumerate((980, 760, 1180))], -23)
    gv = high(raw("gletsjer_val"), 40, 1); r += give("noord_ijs_val", [hush(mix((peak(gv * env(len(gv) / SR, (0, 0), (len(gv) / SR - .8, 0), (len(gv) / SR, -40))), 0, 0), (boom(54, 32, 1.1, .3), .35, -6)), 3400), hall(low(peak(pitch(gv, .8)), 1500, 1), 2., -9, 900, .08)], -18)
    r += give("noord_pegels", [near(low(mix((modes(.8, 1760, GLASS, .0007, f"pe{i}"), 0, 0), (modes(.5, 1760 * 1.335, GLASS, .0007, f"pf{i}"), .05 + .02 * i, -9)), 6500, 1), .5, -15) for i in range(3)], -25)
    MARIMBA = [(1, 0, .75), (3.95, -13, .2), (9.6, -26, .05), (.5, -16, .4)]
    r += give("noord_rib", [near(low(mix((modes(.95, 261.63, MARIMBA, .002, f"ri{i}"), 0, 0), (knock(170, .06, f"rj{i}", 700), 0, -12)), 2600, 1), .7, -14) for i in range(2)], -20)
    wa = [hush(own(k), 2600) for k in ("romp_klap", "romp_klap_2")]
    r += give("noord_schots", [near(mix((peak(cap(wa[i], .5, .3)), 0, 0), (pops(.6, 12, 260, 800, f"so{i}", .03), .16, -9), (peak(swish(.4, 200, 1200, f"sp{i}", .3)), .05, -10)), .4, -17) for i in range(2)], -22)
    glassy = lambda i, s, g: mix((drop(1250 + 210 * i, .02 + .004 * i, 1.35), 0, 0), (drop(2300 + 160 * i, .008), .001, -12), (drop(1500 + 180 * i, .014), g, -13))
    r += give("noord_drup", [cave(glassy(i, .6, .24 + .07 * i), 2., -4, 2600) for i in range(5)], -25)
    s = 12.; t = T(s); lift = lambda p: .55 + .45 * np.sin(2 * np.pi * t / s * p[0] + p[1]); y = np.zeros(len(t))
    for i, (f, p) in enumerate(((523.25, (1, 0)), (783.99, (1, 2.)), (659.26, (2, 1.)), (987.77, (1, 4.)), (1174.7, (2, 3.)), (392., (1, 5.)))):
        for c in (-1, 0, 1): fr = round(f * s + c * 3 + i) / s; y += lin(-3.2 * i) * lift(p) * np.sin(2 * np.pi * fr * t + 1.3 * np.sin(2 * np.pi * round(4.6 * s + i) / s * t) * .25 + i * 2 + c)
    return r + give("noord_licht", dull(peak(y) + .22 * peak(steady(500, 2400, s, "nl", -3, 1)) * lift((1, 1.)), 2600, 1), -28, circle=True)
@make
def noord_bos():
    r = []; tok = lambda f, k: mix((knock(f, .16, k, 800), 0, 0), (modes(.18, f * 2.3, [(1, 0, .12), (1.7, -6, .1), (2.9, -10, .06)], .002, k), 0, -10)); st = [hush(own(k), 1600) for k in ("schraap", "schraap_2") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    r += give("noord_steen_wiebel", [near(low(mix((tok(82 + 9 * i, f"sw{i}"), 0, 0), (peak(cap(pitch(st[i % len(st)], .6), .35, .2)), .02, -15), (tok(92 + 9 * i, f"sx{i}"), .33, -7)), 1300, 1), .8, -14) for i in range(2)], -19)
    ea = [hush(own(k), 2000) for k in ("schep", "stap_grind_2", "stap_grind_4")]; sq = lambda f, k: peak(slide(f, f * 1.35, .09, k)) * np.exp(-T(.09) / .05); sn = lambda k: peak(swish(.09, 700, 2200, k, .5))
    r += give("noord_mol", [near(low(mix((peak(cap(pitch(x, .85), .3, .2)), 0, 0), (sn(f"mo{i}"), .3, -12), (sn(f"mp{i}"), .4, -13), (sq(1300 + 170 * i, f"mq{i}"), .5, -14)), 3000, 1), .3, -18) for i, x in enumerate(ea)], -23)
    r += give("noord_paddo", [near(low(mix((drop(240, .04, 1.9), 0, -3), (modes(.42, 523.25, BAR, .008, f"pa{i}"), .03, 0), (modes(.3, 1046.5, GLASS, .002, f"pb{i}"), .035, -15)), 3400, 1), .5, -16) for i in range(2)], -23)
    lv = [high(own(k), 260, 1) for k in ("ritsel", "ritsel_2", "ritsel_3")] ; r += give("noord_blaadjes", [near(low(mix((peak(cap(x, .6, .4)), 0, 0), (peak(swish(.5, 260, 1300, f"nb{i}", .25)), 0, -4)), 2200, 1), .3, -20) for i, x in enumerate(lv)], -25)
    sv = [own(k) for k in ("sneeuw_val", "sneeuw_val_2", "sneeuw_val_3") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    r += give("noord_plof_sneeuw", [near(low(mix((peak(swish(.55, 500, 2600, f"ps{i}", .8)), 0, -9), (peak(cap(x, .7, .4)), .1, -3), (knock(76 + 8 * i, .16, f"pt{i}", 420), .5, 0), (peak(low(own("stap_sneeuw" + ("", "_2", "_3")[i]), 1500, 1)), .5, -5)), 2200, 1), .3, -21) for i, x in enumerate((sv * 3)[:3])], -21)
    bl = [own(k) for k in ("leaf_burst", "leaf_burst_2", "stap_blad_2", "stap_blad_4") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]; tk = [own(k) for k in ("tak", "tak_2") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    r += give("noord_struik", [near(low(mix((peak(cap(high(x, 330, 2), .5, .3)), 0, 0), (peak(cap(high(pitch(bl[(i + 1) % len(bl)], .85), 200, 1), .4, .25)), .07, -5), (peak(cap(tk[i % len(tk)], .15, .1)), .05 + .07 * (i % 3), -15)), 3200, 1), .3, -20) for i, x in enumerate((bl * 2)[:4])], -23)
    rk = [own(k) for k in ("reus_kraak", "reus_kraak_2", "reus_kraak_3") if ((OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists())]
    r += give("noord_reus_kraak", [hall(low(mix((peak(cap(pitch(x, .82 + .06 * i), 3.2, 1.2)), 0, 0), (stem(180, f"rk{i}", 2.6, ((0, 62), (1., 74), (2.6, 58)), ((0, -40), (.8, 0), (2.6, -44)), .1), .2, -11)), 1300, 1), 1.8, -11, 1000, .05) for i, x in enumerate((rk * 3)[:3])], -21)
    lw = high(clip(371719), 150, 1); a = min(4., max(0., len(lw) / SR - 7)); x = lw[int(a * SR):int((a + 6) * SR)]; s = len(x) / SR
    r += give("noord_windgolf", [low(peak(low(x, 1200, 1)) * env(s, (0, -44), (s * .45, 0), (s * .55, -1), (s, -46)) + .6 * peak(high(low(x, 3600, 1), 900, 1)) * env(s, (0, -50), (s * .5, 0), (s, -50)), 3600, 1), low(peak(steady(170, 1500, 6., "wg", -3, 1)) * env(6., (0, -44), (2.4, 0), (3.2, -2), (6., -46)), 2600, 1)], -21)
    cl = mix((peak(low(noise(.05, "bv"), 2600, 1) * np.exp(-T(.05) / .007)), 0, 0), (knock(190, .08, "bv2", 1100), .001, -2), (peak(cap(own("splash_small_2"), .4, .3)), .015, -7), (drop(420, .03), .2, -16))
    return r + give("noord_bever", [hall(low(cl, 3400, 1), .9, -13, 1800, .04), hall(low(pitch(cl, .88), 3000, 1), .9, -13, 1800, .04)], -19)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
