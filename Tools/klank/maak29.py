# What his own house still asked for (thuis/sounds-new.json), 23 December: the choir in the shop windows, the singing toadstool, the little train behind glass. Calculated; nothing bought.
from maak28 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
EE_ = ((400, 160, 0), (2100, 420, -8), (2900, 450, -15)); MM = ((300, 120, 0), (1000, 200, -26), (2200, 300, -34))
def zing(s, seed, *stages, cents=0., tilt=.9, air_=.02):
    "One held note, exactly C5 and without a tremble. stages: (time, vowel): the mouth moves from the one to the next."
    t = T(s); f = C(12) * 2 ** (cents / 1200); y = np.zeros(len(t)); F = lambda forms, h: sum(lin(g) * np.exp(-.5 * ((h - c) / w) ** 2) for c, w, g in forms)
    for k in range(1, 9): y += np.sin(2 * np.pi * f * k * t + .5 * k) * np.interp(t, [a for a, _ in stages], [F(v, k * f) for _, v in stages]) * k ** -tilt
    return peak(y) + air_ * peak(band(noise(s, seed + "a"), 500, 2600, 1))
hold = lambda s, up=.03, body=.75: env(s, (0, -32), (up, 0), (s * body, -2), (s, -46))
@make
def koor():
    p = lambda a, b, seed, d=.035: peak(tooth(d, a, b, seed, (0, -10), (.004, 0), (d, -36))); r = []
    r += give("koor_boek", near(low(mix((zing(.62, "kb", (0, ((380, 130, 0), (1200, 220, -10))), (.05, AH), (.6, AH)) * hold(.62), 0, 0), (peak(tooth(.05, 700, 2600, "kbp", (0, -20), (.02, 0), (.05, -36))), 0, -24)), 2700, 1), .3, -19), -22)
    r += give("koor_sok", near(low(mix((zing(.66, "ks", (0, UU), (.6, UU), air_=.05) * hold(.66, .07), 0, 0), (peak(tooth(.6, 250, 900, "ksw", (0, -36), (.1, 0), (.6, -44))), 0, -19)), 950, 2), .25, -21), -23)
    r += give("koor_brood", near(low(mix((zing(.55, "kd", (0, OH), (.2, OH), (.3, MM), (.55, MM)) * hold(.55, .015, .6), .02, 0), (p(150, 900, "kdp"), 0, -7), (knock(170, .06, "kdk", 600), 0, -10)), 1900, 1), .25, -20), -22)
    r += give("koor_snoep", near(low(mix((zing(.42, "kn", (0, EE_), (.4, EE_)) * hold(.42, .015, .6), .02, 0), (p(900, 3000, "knp", .025), 0, -15), (modes(.35, C(24), GLASS, .003, "kng"), .01, -19)), 3300, 1), .25, -19), -23)
    r += give("koor_pizza", near(low(mix(*[(zing(.72, f"kz{i}", (0, MM), (.09, MM), (.17, OH), (.7, OH), cents=c, tilt=.6) * hold(.72, .05, .8), .004 * i, -5 * (i > 0)) for i, c in enumerate((0, -5, 5))]), 2500, 1), .6, -16), -22)
    z = mix((zing(.52, "kx", (0, UU), (.08, OH), (.2, UU), (.5, UU)) * hold(.52, .02, .65), .012, 0), (p(200, 1300, "kxp"), 0, -11), (knock(210, .07, "kxk", 700), 0, -13)); r += give("koor_doos", low(mix((bell(z, 330, 5, .8), 0, 0), (bell(z, 620, 7, .4), .006, -8), (bell(z, 480, 7, .4), .011, -10)), 1500, 2), -22)
    return r + give("paddo", near(low(mix((zing(.8, "pd", (0, OH), (.12, UU), (.8, UU)) * hold(.8, .03, .6), .012, 0), (tuned(.7, C(12), ((1, 0, .45, .001), (3.93, -20, .12, 0)), .0012, "pdm"), 0, -3), (knock(260, .05, "pdk", 900), 0, -13)), 2200, 1), .35, -18), -22)
@make
def klein_goed():
    # The jelly he lands on: wet and round, with the C5 they asked for (first I had made it an octave lower).
    t = T(.45); wob = np.sin(2 * np.pi * np.cumsum(np.interp(t, (0, .05, .45), (120, 175, 150)) * (1 + .22 * np.sin(2 * np.pi * 9 * t) * np.exp(-t / .2))) / SR) * env(.45, (0, -20), (.02, 0), (.2, -8), (.45, -44))
    r = give("kwal", near(low(mix((tuned(1.3, C(12), ((1, 0, 1.0, .010), (2, -13, .6, .006), (1.0015, -6, .9, .014), (4, -26, .3, .003)), .005, "kwl"), 0, 0), (peak(wob), 0, -5), (peak(drop(210, .03, 2.2)), 0, -11)), 2300, 1), .6, -16)[:int(1.6 * SR)], -23)
    r += give("vogeltje", [near(low(whistle(((0, 1750 * k), (.05, 2350 * k), (.1, 2050 * k)), .11, f"vo{i}", .06) * env(.11, (0, -30), (.015, 0), (.07, -3), (.11, -46)), 3300, 1), .25, -17) for i, k in enumerate((1., 1.05))], -25)
    smak = mix((peak(tooth(.13, 300, 1500, "gk1", (0, -34), (.1, -2), (.13, -12))), 0, -9), (voice(((0, 190), (.14, 240)), .15, "gk2", MM, .5, .05) * env(.15, (0, -34), (.08, 0), (.15, -8)), 0, -6), (peak(drop(380, .022, 2.3)), .15, 0), (p2(700, "gk3"), .15, -4), (voice(((0, 330), (.06, 420), (.22, 270)), .24, "gk4", AH, .5, .12) * env(.24, (0, -14), (.02, 0), (.24, -44)), .165, -4), (whistle(((0, 900), (.09, 1300)), .1, "gk5", 0) * env(.1, (0, -36), (.05, 0), (.1, -46)), .36, -14)); r += give("giraf_kus", at(near(low(smak, 2400, 1), .3, -18), .8), -22)
    tt = lambda d, k, sd: peak(mix(*[(whistle(((0, f * k * .95), (.03, f * k), (d, f * k * .985)), d, f"{sd}{i}", .22) * env(d, (0, -28), (.02, 0), (d - .05, -1), (d, -42)), 0, g) for i, (f, g) in enumerate(((1174.66, 0), (1479.98, -4)))]))
    r += give("treintje_fluit", near(low(mix((tt(.2, 1., "tw"), 0, -1), (tt(.38, 1., "tx"), .3, 0)), 2100, 2), .4, -17), -25)
    s = 4.; y = np.zeros(int(s * SR)); q = rng("tj")
    for i in range(16):
        for j, dt in enumerate((0, .055)): ring(y, peak(mix((modes(.05, (1320, 1190)[j], WOOD, .0008, f"tj{i % 3}{j}"), 0, 0), (knock(420, .03, f"tk{i % 3}{j}", 1500), 0, -4))), i * .25 + dt + q.uniform(-.003, .003), -3 * j - abs(q.normal(0, 1)))
    for i in range(24): ring(y, peak(tooth(.07, 500, 1900, f"tc{i % 4}", (0, -20), (.012, 0), (.07, -38))), i / 6 + q.uniform(-.003, .003), -8 - (2 if i % 2 else 0))
    return r + give("treintje_rijdt", dull(y + .35 * peak(steady(300, 1600, s, "tl", -3, 1)), 1900, 1), -26, circle=True)
def p2(hz, seed): return peak(tooth(.05, hz * .5, hz * 2.6, seed, (0, -8), (.005, 0), (.05, -34)))
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
