# Zonnedorp, treasure island and the volcano (dorp); the space station, the great lamps and the way through the earth (werf), 23 December. Calculated or made out of what is there; nothing bought.
from maak26 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def eiland():
    # A cast bell: the third is what makes it a tower bell; kept soft, and the stroke tone and its octaves exactly on C.
    b = tuned(3.2, C5, ((1, 0, 2.2, .003), (2, -4, 1.4, 0), (.5, -7, 3., .02), (1.1892, -13, 1.5, .004), (1.5, -15, 1.1, .002), (3, -13, .8, 0), (4, -18, .5, 0), (1.0013, -8, 2.1, .003), (5.4, -26, .15, 0)), .002, "klok")
    r = give("dorp_klokspel", hall(low(mix((peak(b), 0, 0), (knock(300, .04, "klok2", 1500), 0, -15)), 3600, 1), 1.6, -13, 1900, .05)[:int(3.4 * SR)], -21)
    r += give("dorp_bloemlach", [near(low(high(tidy(pitch(own(f"samen_giechel{k}"), v), .004, .08), 260, 1), 3300, 1), .4, -17) for k, v in (("_2", 1.22), ("_5", 1.18), ("_3", 1.26))], -22)
    ho = own("hohoho"); on = onsets(ho, .12, 5); print("ho at", [round(float(x), 2) for x in on], len(ho) / SR); y = []
    AA_ = ((520, 170, 0), (930, 220, -4), (2100, 380, -22)); OO = ((400, 130, 0), (780, 180, -7), (2100, 380, -28))
    for v, (rate, f0) in enumerate(((.72, 96), (.68, 88), (.77, 104))):
        L = [(peak(low(tidy(pitch(ho, rate), .004, .1), 2200, 1)), 0, -2)]; at = .05; q = rng(f"pi{v}")
        for j, (k, d, g, wide) in enumerate((((1., .2, -6, 0), (1.05, .2, -4, 0), (1.45, .52, 0, 1), (1.22, .2, -3, 1), (1.1, .19, -5, 1), (.98, .2, -8, 0)), ((1., .2, -5, 0), (1.1, .19, -5, 0), (1.05, .18, -5, 0), (1.5, .6, 0, 1), (1.2, .2, -4, 1), (1.02, .24, -8, 0)), ((1., .24, -5, 0), (1.35, .45, -1, 1), (1.5, .4, 0, 1), (1.25, .2, -4, 1), (1.1, .2, -6, 1), (.95, .22, -9, 0)))[v]):
            f = f0 * k; z = voice(((0, f * .9), (d * .3, f * 1.12), (d, f * .84)), d, f"pi{v}{j}", AA_ if wide else OO, .35, .10) * env(d, (0, -16), (.03, 0), (d * .55, -3), (d, -40)); puff = peak(band(noise(.09, f"ph{v}{j}"), 350, 1500, 1) * env(.09, (0, -30), (.03, 0), (.09, -40)))
            L += [(z, at, g), (puff, max(0, at - .05), g - 15)]; at += d + q.uniform(.05, .09)
        y.append(cavern(mix(*L), 1.5, -13, 1200)[:int((at + 1.1) * SR)])
    r += give("dorp_lach", y, -19)
    q = rng("munt"); mun = [mix((modes(.32, f, ((1, 0, .22), (1.51, -4, .16), (2.29, -9, .1), (3.4, -15, .05)), .0008, f"mu{f}"), 0, 0), (peak(noise(.004, f"mv{f}")), 0, -16)) for f in (1650, 1880, 2100, 2350, 1480, 2620, 1760)]
    y = sprinkle([peak(m) for m in mun], 1.5, 95, lambda u: .02 + .9 * u ** 1.7, "mw", (.85, 1.2), 6); L = [(peak(y), 0, 0), (peak(band(noise(1.1, "mx"), 700, 2600, 1) * env(1.1, (0, -14), (.05, 0), (.5, -9), (1.1, -40))), 0, -15), (boom(110, 62, .3, .07), 0, -8)]
    for a, f, g in ((1.05, 1750, -9), (1.32, 2050, -12)):      # two roll on and fall over: the same tick, faster and faster
        t = a; d = .11
        while d > .016: L.append((peak(modes(.1, f, ((1, 0, .08), (2.29, -8, .05)), .0008, "ro")), t, g - 5 * (1 - d / .11))); t += d; d *= .87
    r += give("dorp_munten", near(low(mix(*L), 4200, 1), .4, -18), -21)
    kr = own("gate_creak"); L = [(peak(low(cap(pitch(kr, .72), 1.0, .4), 2200, 1)), 0, -3), (knock(120, .16, "kist", 700), .95, -8), (choir((0, 7, 12, 16), 1.5, "kistc", UU), .85, -1), (peak(band(noise(1.5, "kisw"), 160, 900, 1) * env(1.5, (0, -40), (.5, 0), (1.5, -46))), .75, -9)] + [(peak(modes(.7, C(n), GLASS, .004, f"ks{i}")), 1.05 + .09 * i, -15) for i, n in enumerate((24, 28, 31, 36, 40, 43))]
    r += give("dorp_kist", near(low(mix(*L), 3400, 1), .8, -16), -21)
    y = []
    for i in range(3):
        d = (.13, .11, .15)[i]; z = noise(d, f"sch{i}") * (1 + .8 * slow(d, 60., f"scg{i}")[:int(d * SR)]); w = band(noise(.24, f"scw{i}"), 420, 2300, 1) * env(.24, (0, -40), (.1, 0), (.24, -44))
        y.append(near(low(mix((peak(band(z, 380, 2700, 1) * env(d, (0, -18), (.03, 0), (d, -30))), 0, 0), (knock(150 + 9 * i, .07, f"scx{i}", 700), .01, -5), (peak(w), .19 + .02 * i, -5), (peak(sprinkle([peak(band(noise(.01, f"scz{k}"), 500, 2200, 1) * np.hanning(int(.01 * SR))) for k in range(4)], .3, 40, None, f"scy{i}")), .33, -11)), 3000, 1), .25, -20))
    r += give("dorp_schep", y, -23)
    s = 6.; am = np.clip(1 + .55 * slow(s, 7.5, "fak") + .3 * slow(s, 1.2, "fak2"), .15, 2.4); y = peak(steady(70, 520, s, "fak3", -4, 1) * am) + .28 * peak(steady(500, 1800, s, "fak4", -5, 1) * am ** 1.5); g = [peak(band(noise(.012, f"fk{k}"), 500, 2600, 1) * np.exp(-T(.012) / .0025)) for k in range(5)]; q = rng("fkk")
    for i in range(17): ring(y, g[int(q.integers(5))], q.uniform(0, s), -7 - abs(q.normal(0, 5)))
    return r + give("dorp_fakkel", dull(y, 2000, 1), -25, circle=True)
@make
def vulkaan():
    s = 2.6; t = T(s); pr = purr(s, 21, "rom", ((60, 1.), (120, .9), (230, .5), (420, .22)), .3); pr = np.resize(pr, len(t)); e = env(s, (0, -34), (.5, -2), (1.1, 0), (1.7, -5), (s, -46))
    r = give("dorp_rommel", hall(low(mix((peak(pr) * e, 0, 0), (peak(band(noise(s, "rom2"), 38, 210, 1) * np.clip(1 + .6 * slow(s, 5., "rom3")[:len(t)], .1, 2.5)) * e, 0, -2), (peak(stem(230, "rom4", 1.1, ((0, 62), (.4, 78), (1.1, 56)), ((0, -40), (.3, 0), (1.1, -44)), .1)), .95, -8)), 700, 1), 1.2, -13, 500, .05)[:int(3.2 * SR)], -19, top=-3)
    s = 4.; q = rng("aspl"); gr = [peak(band(noise(.02, f"ag{k}"), 500, 2400, 1) * np.exp(-T(.02) / .004)) for k in range(6)]; y = np.zeros(int(s * SR))
    for i in range(300): ring(y, gr[int(q.integers(6))], q.uniform(0, s), -abs(q.normal(0, 7)))
    r += give("dorp_asplank", dull(peak(y) + .5 * peak(steady(300, 1700, s, "as2", -3, 1) * np.clip(1 + .3 * slow(s, 6., "as3"), .3, 2)) + .3 * peak(steady(90, 330, s, "as4", -3, 1)), 2500, 1), -23, circle=True)
    y = np.zeros(int(s * SR))
    for i in range(16): ring(y, peak(mix((modes(.09, 720 if i % 2 else 660, IRON, .0015, f"ta{i % 4}"), 0, -4), (knock(170 if i % 2 else 150, .09, f"tb{i % 4}", 900), 0, 0))), i * .25 + q.uniform(-.004, .004), -abs(q.normal(0, 1.2)) - 2 * (i % 2))
    t = T(s); hum_ = sum(np.sin(2 * np.pi * 62 * k * t + k) * k ** -1.3 for k in range(1, 9)) * (1 + .1 * np.sin(2 * np.pi * 4 * t)); r += give("dorp_tandrad", dull(low(peak(y), 1500, 1) + .3 * peak(hum_), 1700, 1), -24, circle=True)
    return r + give("dorp_tank", near(low(mix((peak(drop(170, .08, 2.1)), 0, 0), (peak(drop(340, .05, 1.9)), .012, -8), (peak(drop(215, .06, 1.8)), .16, -5), (peak(band(noise(.35, "tan"), 260, 1200, 1) * env(.35, (0, -34), (.08, 0), (.35, -44))), 0, -12)), 1700, 1), .3, -17), -22)
@make
def werf6():
    helm = lambda x: low(bell(high(x, 130, 1), 430, 5, .9), 1700, 2); y = []
    for i in range(3):
        d = (.32, .27, .4)[i]; z = mix((peak(band(noise(d, f"puf{i}"), 230, 1700, 1) * env(d, (0, -26), (.02, 0), (d * .5, -7), (d, -46))), 0, 0), (boom(130, 90, .12, .03), 0, -9)); y.append(helm(near(mix((z, 0, 0), *([(whistle(((0, 430), (.12, 520), (.5, 1150)), .5, "pfi", .5) * env(.5, (0, -34), (.08, 0), (.35, -5), (.5, -46)), .08, -5)] if i == 2 else [])), .25, -18)))
    r = give("ruimte_puf", y, -23)
    t = T(1.5); f = np.interp(t, (0, .15, .95, 1.5), (34, 38, 100, 100)); ph = 2 * np.pi * np.cumsum(f) / SR; hm = sum(np.sin(k * ph + k * .7) * k ** -1.1 for k in range(1, 10)) * env(1.5, (0, -50), (.12, -26), (.9, 0), (1.15, -6), (1.5, -46))
    klonk = mix((boom(120, 70, .3, .07), 0, 0), (modes(.35, 330, IRON, .002, "klo"), 0, -8), (knock(240, .08, "klp", 1100), .05, -6))
    r += give("schijn_aan", near(low(mix((peak(klonk), 0, 0), (peak(hm), .12, -4), (peak(modes(.8, C(24), GLASS, .003, "klq")), 1.1, -11)), 2800, 1), .7, -15), -20)
    r += give("schijn_glas", [near(low(mix((knock(185 * k, .1, f"gl{i}", 1200), 0, 0), (modes(.1, 520 * k, WOOD, .0012, f"gm{i}"), 0, -7), (peak(band(noise(.09, f"gn{i}"), 500, 2200, 1) * env(.09, (0, -30), (.06, 0), (.09, -30))), .05, -13), (knock(255 * k, .09, f"go{i}", 1700), .15 + .02 * i, -1), (modes(.12, 760 * k, WOOD, .001, f"gp{i}"), .15 + .02 * i, -7)), 2600, 1), .5, -16) for i, k in enumerate((1., .94, 1.05))], -21)
    run = (0, 4, 7, 11, 12, 14, 16, 19, 23, 24, 26, 28, 31, 35, 36, 38); L = []; t0 = 0.
    for i, n in enumerate(run): L += [(peak(modes(1.5, C(n), ((1, 0, .9), (2, -8, .5), (3, -15, .3), (4.02, -22, .15)), .004, f"sd{i}")), t0, -6 + .25 * i), (peak(modes(1.4, C(n + 12), GLASS, .004, f"se{i}")), t0 + .03, -17)]; t0 += .15 * .955 ** i
    L.append((choir((12, 14, 19, 23), 1.7, "sdc", UU), t0 - .5, -10)); r += give("schijn_dans", hall(low(mix(*L), 3800, 1), 1.6, -13, 2600, .03)[:int(3.6 * SR)], -21)
    r += give("aarde_hart", near(low(mix((boom(82, 46, .5, .12), 0, 0), (peak(low(noise(.12, "har"), 240, 1) * np.exp(-T(.12) / .03)), 0, -10), (boom(150, 90, .2, .04), 0, -9)), 520, 1), .5, -17), -20, top=-3)
    s = 1.35; gp = voice(((0, 98), (.45, 176), (.85, 150), (s, 92)), s, "gaap", AH, .5, .14, .004) * env(s, (0, -36), (.3, -2), (.7, 0), (1.05, -5), (s, -42)); s2 = .75; oh = voice(((0, 150), (.22, 262), (.5, 247), (s2, 236)), s2, "ooh", UU, .45, .05, .008) * env(s2, (0, -30), (.09, 0), (.5, -3), (s2, -42))
    r += give("aarde_hart_wakker", hall(low(mix((gp, 0, -1), (oh, 1.3, 0), *[(peak(modes(1.2, C(n), BAR, .005, f"ahw{i}")), 1.3 + .08 * i, -11) for i, n in enumerate((0, 7, 12, 16, 19))]), 2300, 1), 1.3, -13, 1500, .04)[:int(3.1 * SR)], -20)
    s = 20.; y = peak(steady(90, 620, s, "val", -4, 1) * np.clip(1 + .35 * slow(s, .25, "val2") + .15 * slow(s, 1.3, "val3"), .3, 2.2)); q = rng("valb"); 
    for i, n in enumerate((12, 19, 16, 24, 14, 21, 12)): ring(y, peak(cavern(modes(1.6, C(n), BAR, .006, f"vb{i}"), 2.4, -5, 1500)), i * s / 7 + q.uniform(.2, 1.6), -9 - q.uniform(0, 4))
    for i, (k, at) in enumerate((("_7", 6.3), ("_4", 15.1))): ring(y, peak(cavern(pitch(own("samen_giechel" + k), .9), 2.2, -4, 1300)), at, -13 - 2 * i)
    r += give("aarde_val", dull(y, 1900, 1), -24, circle=True)
    y = []
    for i, (p, d) in enumerate(((((0, 58), (.2, 84), (.6, 64), (.95, 47)), .95), (((0, 70), (.15, 92), (.5, 60), (.75, 80), (1.15, 44)), 1.15), (((0, 52), (.35, 76), (.8, 50)), .8))):
        b = lips(p, d, f"aab{i}", 13, .45, 2.4, .16) * env(d, (0, -22), (.05, 0), (d * .7, -2), (d, -36)); tube = peak(b) + .5 * peak(bell(bell(b, 190, 12, .5), 410, 9, .5)); y.append(hall(low(mix((peak(tube), 0, 0), (peak(drop(170, .05, 2.4)), d + .1, -4)), 1300, 1), .9, -12, 900, .03)[:int((d + 1.) * SR)])
    return r + give("aarde_boer", y, -20)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
