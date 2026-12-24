# Tiny and gigantic (klein), 23 December: he drinks, shrinks and grows; a mouse, a snail, a toy car; a giant who walks, claps and laughs. Calculated or made out of what is there; nothing bought.
from maak25 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
C = lambda n: 261.6256 * 2 ** (n / 12)
UU = ((330, 110, 0), (760, 200, -13), (2300, 400, -30)); AH = ((640, 200, 0), (1120, 260, -5), (2450, 420, -20)); EE = ((340, 120, 0), (2100, 380, -11), (2900, 450, -18))
def whistle(pts, s, seed, breath_=.05):
    "A slide whistle: nearly a pure tone, a little air, a hand that trembles."
    t = T(s); f = np.exp(np.interp(t, [p[0] for p in pts], np.log([p[1] for p in pts]))) * (1 + .012 * np.sin(2 * np.pi * 6.3 * t)); ph = 2 * np.pi * np.cumsum(f) / SR
    air_ = np.fft.irfft(np.fft.rfft(noise(s, seed)), len(t)); return peak(np.sin(ph) + .16 * np.sin(2 * ph) + .05 * np.sin(3 * ph)) + breath_ * peak(band(air_, 500, 2600, 1))
def choir(notes, s, seed, forms=UU, sing=3):
    "A few people who sing a chord with round mouths."
    L = []; q = rng(seed)
    for i, n in enumerate(notes):
        for j in range(sing): f = C(n) * 2 ** (q.normal(0, .07) / 12); L.append((voice(((0, f * .985), (.12, f), (s, f)), s, f"{seed}{i}{j}", forms, .6, .02, .006) * env(s, (0, -30), (.22, -2), (s * .6, 0), (s, -34)), .02 * j, -3 * (i > 2)))
    return peak(mix(*L))
@make
def klein():
    r = []; q = rng("klein")
    gulp = lambda k, i: mix((peak(drop(235 * k, .05, 2.1)), 0, 0), (peak(drop(470 * k, .032, 1.8)), .006, -9), (knock(150 * k, .06, f"gu{i}", 900), 0, -9), (peak(drop(330 * k, .03, 1.7)), .085, -8))
    r += give("klein_slok", near(low(mix(*[(gulp(k, i), .36 * i, -1 + .5 * i) for i, k in enumerate((1., 1.12, 1.27))]), 2200, 1), .3, -18), -21)
    pl = lambda f: mix((peak(drop(f, .06, .62)), 0, 0), (peak(drop(f * 1.5, .035, .7)), .01, -9)); S = ((1180, 860), (860, 610), (610, 400)); L = []
    for i, (a, b) in enumerate(S): L += [(whistle(((0, a), (.12, a * 1.05), (.5, b), (.6, b * .98)), .6, f"kr{i}") * env(.6, (0, -34), (.05, 0), (.42, -2), (.6, -40)), .66 * i, -1.5), (pl(b * .8), .66 * i + .56, -3)]
    r += give("klein_krimp", near(low(mix(*L, (peak(modes(.8, 1567.98, GLASS, .002, "krb")), 2.0, -9)), 3300, 1), .5, -17), -21)
    L = [(peak(modes(.7, 1567.98, GLASS, .002, "grb")), 0, -10)]
    for i, (a, b, n) in enumerate(((420, 640, (12, 16, 19)), (640, 900, (7, 12, 16)), (900, 1240, (-12, 0, 4, 7, 12)))): L += [(whistle(((0, a), (.45, b), (.6, b)), .6, f"gr{i}") * env(.6, (0, -34), (.06, 0), (.4, -3), (.6, -40)), .12 + .72 * i, -9), (choir(n, (.85, .9, 1.5)[i], f"gc{i}", (UU, UU, AH)[i]), .1 + .74 * i, (-6, -3, 0)[i])]
    t = T(1.4); tuba = sum(np.sin(2 * np.pi * C(-24) * k * t + k) * k ** -1.2 * np.minimum(1, t / (.05 + .02 * k)) for k in range(1, 9)) * env(1.4, (0, -20), (.1, 0), (.9, -4), (1.4, -44)); L.append((peak(tuba), 1.62, -4))
    r += give("klein_groei", near(low(mix(*L), 2900, 1), .9, -15), -20)
    r += give("klein_terug", near(low(mix((peak(drop(210, .03, 3.2)), 0, 0), (peak(low(noise(.05, "kork"), 1200, 1) * np.exp(-T(.05) / .009)), 0, -7), *[(peak(modes(.7, C(n), BAR, .003, f"kt{i}")), .14 + .1 * i, -5) for i, n in enumerate((12, 16, 19, 24))]), 3600, 1), .5, -17), -20)
    y = []
    for i, (a, b) in enumerate(((290, 520), (320, 480), (270, 560), (300, 450))):
        hik = voice(((0, a), (.05, b), (.11, b * .92)), .11, f"hik{i}", EE if i % 2 else AH, .6, .06) * env(.11, (0, -12), (.012, 0), (.08, -3), (.11, -46)); rum = peak(band(noise(.42, f"ru{i}"), 45, 190, 1) * env(.42, (0, -40), (.14, 0), (.42, -40)) * (1 + .7 * np.sin(2 * np.pi * (13 + i) * T(.42))))
        y.append(near(low(mix((hik, .1, 0), (rum, .12, -4), (peak(drop(95 + 9 * i, .06, 1.9)), .25, -7), (peak(drop(120, .04, 1.6)), 0, -13)), 2700, 1), .3, -19))
    r += give("klein_hik", y, -22)
    r += give("klein_tik", [low(mix((modes(.07, f, WOOD, .0006, f"ti{f}"), 0, 0), (peak(low(noise(.012, f"tj{f}"), 2600, 1) * np.exp(-T(.012) / .002)), 0, -9)), 3600, 1) for f in (980, 1060, 930, 1120, 1010, 1180)], -30)
    s = 3.; t = T(s); w = 1 + .02 * np.sin(2 * np.pi * t / s * 7); ph = 2 * np.pi * np.cumsum(np.full(len(t), 180.)) / SR; y = np.zeros(len(t))
    for k in range(1, 15): y += np.sin(k * ph + .9 * k * k) * k ** -.9 * (1 + 1.6 * np.exp(-.5 * ((k - 4) / 1.3) ** 2))
    y = peak(y * w * (1 + .10 * np.sin(2 * np.pi * 30 * t))) + .10 * peak(np.sin(ph * 7 + .4 * np.sin(2 * np.pi * 12 * t))) + .07 * peak(steady(600, 2200, s, "kau", -3, 1))
    r += give("klein_auto", dull(y, 2200, 1), -22, circle=True)
    y = np.zeros(int(s * SR)); g = [modes(.05, f, WOOD, .0008, f"ba{f}") for f in (620, 700, 790, 540)]
    for i in range(48): ring(y, peak(g[int(q.integers(4))]), (i + q.uniform(-.22, .22)) * s / 48, -abs(q.normal(0, 4)))
    r += give("klein_baan", dull(peak(y) + .35 * peak(steady(260, 1300, s, "kba", -3, 1)), 2600, 1), -24, circle=True)
    t = T(.8); wo = noise(.8, "lus"); f = np.interp(t, (0, .32, .8), (380, 1250, 420)); y = sum(np.interp(t, (0, .3, .8), g_) * peak(band(wo, *b, 2)) for b, g_ in (((180, 500), (1, .3, .9)), ((450, 1100), (.4, .9, .5)), ((950, 2200), (.05, .7, .1)))) * env(.8, (0, -36), (.3, 0), (.5, -6), (.8, -46))
    r += give("klein_lus", near(low(mix((peak(y), 0, 0), (voice(((0, 170), (.32, 420), (.6, 260)), .62, "lusv", UU, .5, .02) * env(.62, (0, -40), (.25, 0), (.62, -44)), .02, -7), *[(peak(modes(.4, C(24 + n), GLASS, .003, f"lg{n}")), .3 + .055 * i, -15) for i, n in enumerate((0, 4, 7, 12))]), 3600, 1), .4, -18), -21)
    return r
@make
def dieren():
    r = []; y = []
    for v in range(3):
        L = []; at = 0.; q = rng(f"ho{v}")
        for i, d in enumerate(((.26, .22, .3), (.3, .28), (.2, .2, .22, .3))[v]): L.append((peak(flutter(band(noise(d, f"hs{v}{i}"), 110, 760, 1), 27, .35, f"hf{v}{i}") * env(d, (0, -30), (d * .55, 0), (d * .85, -5), (d, -46))), at, -1.5 * (i % 2))); at += d + q.uniform(.03, .08)
        L += [(peak(band(noise(.75, f"hu{v}"), 70, 420, 1) * env(.75, (0, -40), (.2, 0), (.75, -46))), at + .05, -4), (peak(purr(.8, 24, f"hp{v}")) * env(.8, (0, -30), (.25, 0), (.8, -44))[:int(.8 * SR)], at + .02, -10)]; y.append(near(low(mix(*L), 1200, 1), .4, -17))
    r += give("klein_hond", y, -21)
    s = 3.; t = T(s); ph = 2 * np.pi * 112 * t; b = np.zeros(len(t)); am = 1 + .16 * np.sin(2 * np.pi * t) + .08 * np.sin(2 * np.pi * 3 * t + 1)
    for k in range(1, 17): b += np.sin(k * ph + .12 * k * np.sin(2 * np.pi * 2 * t / 1.) + k) * k ** -.8 * (1 + 1.4 * np.exp(-.5 * ((k * 112 - 420) / 160) ** 2))
    r += give("klein_zoem", dull(peak(b * am) + .10 * peak(steady(150, 900, s, "kzo", -4, 1)) * am, 1500, 1), -23, circle=True)
    y = np.zeros(int(s * SR)); wet = lambda d, k: mix((peak(flutter(band(noise(d, k), 220, 1100, 1), 21, .7, k + "f") * env(d, (0, -36), (d * .35, -3), (d * .8, 0), (d, -44))), 0, 0), (peak(pops(d, 12, 170, 520, k + "p", .03, 1.7)), 0, -5), (peak(drop(150, .06, 2.2)), d * .88, -5))
    for at, d, k in ((.15, .85, "sl1"), (1.65, .95, "sl2")): ring(y, peak(low(wet(d, k), 1300, 1)), at, 0 if k == "sl1" else -2)
    r += give("klein_slak", dull(peak(y) + .05 * peak(steady(90, 420, s, "slq", -4, 1)), 1500, 1), -25, circle=True)
    PI_ = ((1500, 700, 0), (3000, 700, -16)); r += give("klein_piep", [near(low(voice(((0, a), (d * .4, b), (d, c)), d, f"pi{i}", PI_, .9, .03, .012) * env(d, (0, -34), (.025, 0), (d * .6, -3), (d, -44)), 3300, 1), .25, -19) for i, (a, b, c, d) in enumerate(((1250, 1650, 1450, .17), (1350, 1500, 1800, .14), (1200, 1750, 1300, .22), (1450, 1700, 1600, .12), (1300, 1550, 1250, .2)))], -26)
    return r
@make
def dingen():
    r = give("klein_paraplu", near(low(mix((peak(band(noise(.3, "pap"), 420, 1900, 1) * env(.3, (0, -40), (.16, 0), (.2, -3), (.3, -44))), 0, 0), (boom(150, 88, .14, .035), .2, -3)), 2400, 1), .3, -19), -24)
    s = 3.; y = np.zeros(int(s * SR)); q = rng("bootje")
    for i in range(7): d = q.uniform(.22, .4); ring(y, peak(band(noise(d, f"bo{i}"), 260, 1300, 1) * env(d, (0, -30), (.05, 0), (d, -42))), i * s / 7 + q.uniform(0, .12), q.uniform(-7, 0)); ring(y, peak(pops(.25, 3, 420, 900, f"bp{i}")), i * s / 7 + .1, -9)
    ring(y, peak(low(high(cap(pitch(own("houtkraak_4"), 1.5), .4, .2), 380, 1), 2300, 1)), 1.1, -9); ring(y, peak(low(high(cap(pitch(own("houtkraak"), 1.65), .4, .2), 380, 1), 2300, 1)), 2.35, -12)
    r += give("klein_boot", dull(y + .07 * peak(steady(200, 900, s, "bot", -4, 1)), 2600, 1), -26, circle=True)
    y = np.zeros(int(s * SR)); tk = {a: mix((modes(.07, a, WOOD, .0008, f"tr{a}"), 0, 0), (knock(a * .45, .05, f"ts{a}", 1300), 0, -7)) for a in (520, 610, 455)}
    for i in range(6):
        for a, d, g in ((520, 0, 0), (610, .1, -6), (455, .2, -2)): ring(y, peak(tk[a]), i * .5 + d, g - (i % 2) * 1.)
    r += give("klein_trein", dull(peak(y) + .16 * peak(steady(180, 900, s, "tro", -3, 1)), 2500, 1), -24, circle=True)
    r += give("klein_pluis", near(low(mix((peak(band(noise(.6, "plu"), 380, 2300, 1) * env(.6, (0, -34), (.05, 0), (.3, -8), (.6, -46))), 0, 0), *[(peak(modes(.35, C(n), GLASS, .004, f"pg{i}")), .1 + .06 * i, -17 - i) for i, n in enumerate((31, 28, 36, 33, 40, 38))]), 3800, 1), .4, -18), -24)
    t = T(.6); dauw = np.sin(2 * np.pi * (C5 * t - 9. * np.exp(-t / .012) * .012 * 12)) * np.exp(-t / .11) + .3 * np.sin(2 * np.pi * 2 * C5 * t) * np.exp(-t / .05) + .06 * np.sin(2 * np.pi * 3 * C5 * t) * np.exp(-t / .03)
    r += give("klein_dauw", near(low(mix((peak(dauw * np.minimum(1, t / .002)), 0, 0), (peak(drop(900, .012, 1.6)), .0, -13)), 3400, 1), .4, -17), -21)
    r += give("klein_klop", near(low(mix(*[(mix((modes(.12, 390 * k, WOOD, .0012, f"kk{i}"), 0, -3), (knock(210 * k, .1, f"kl{i}", 1100), 0, 0)), .22 * i, (0, -2.5, -1)[i]) for i, k in enumerate((1., 1.04, .98))]), 2000, 1), .25, -17), -22)
    return r
@make
def reus():
    r = []; bl = own("ritsel"); sp = own("splash_big"); s2 = own("splash_big_2")
    r += give("reus_stap", [near(low(mix((boom(1.7 * f, f, 1., .24), 0, 0), (boom(2.6 * f, 1.5 * f, .4, .08), .004, -6), (peak(band(noise(.7, f"rs{f}"), 70, 420, 1) * env(.7, (0, -20), (.04, 0), (.7, -44))), .02, -10), (peak(low(high(cap(pitch(bl, .75 + .04 * i), .75, .4), 250, 1), 1900, 1)), .16, -17)), 1500, 1), .6, -16) for i, f in enumerate((43, 40, 45, 41.5, 46.5, 42))], -19, top=-3)
    r += give("reus_plons", [near(low(mix((boom(2.1 * f, f, .8, .2), 0, 0), (peak(drop(110 + 6 * i, .13, 1.7)), .06, -4), (peak(cap(pitch((sp, s2)[i % 2], .48 + .03 * i), 1.9, 1.)), .03, -3), (peak(band(noise(1.7, f"rp{i}"), 70, 520, 1) * env(1.7, (0, -40), (.5, 0), (.9, -4), (1.7, -46))), .2, -8), (peak(pops(.9, 12, 160, 420, f"rq{i}", .05)), .4, -15)), 1500, 1), .7, -16) for i, f in enumerate((46, 43, 49, 44))], -19, top=-3)
    clap = mix((boom(150, 62, .7, .12), 0, 0), (peak(band(noise(.5, "rk"), 90, 760, 1) * env(.5, (0, -10), (.012, 0), (.09, -9), (.5, -44))), 0, -1), (peak(drop(180, .05, 1.9)), .02, -9)); echo = peak(low(clap, 520, 1))
    r += give("reus_klap", hall(low(mix((peak(clap), 0, 0), (echo, .42, -10), (echo, .81, -15), (echo, 1.22, -20)), 1300, 1), 1.3, -13, 900, .06)[:int(2.6 * SR)], -18, top=-3)
    ha = [own(f"samen_giechel{k}") for k in ("_7", "_4", "_8")]; r += give("reus_lach", far(mix((peak(tidy(pitch(ha[0], .42), .004, .1)), 0, 0), (peak(tidy(pitch(ha[1], .40), .004, .12)), 1.12, -2)), 1700, -12, 1.3, "rla")[:int(3.0 * SR)], -20)
    ch = own("crowd_cheer"); ks = own("kids_yay"); r += give("reus_juich", far(high(mix((peak(tidy(pitch(part(ch, .3, 3.6), 1.22), .15, .6)), 0, 0), (peak(tidy(pitch(ks, 1.2), .05, .3)), .25, -5)), 420, 1), 2300, -11, 1.1, "rju")[:int(2.9 * SR)] * env(2.9, (0, -20), (.3, 0), (1.9, -3), (2.9, -50)), -26)
    kr = [own(k) for k in ("houtkraak", "houtkraak_4", "gate_creak")]; r += give("reus_schip", [near(low(mix((peak(cap(pitch(kr[i], (.42, .36, .4)[i]), 1.9, .7)), .1, 0), (peak(band(noise(2.3, f"sc{i}"), 60, 420, 1) * env(2.3, (0, -40), (.9, 0), (1.4, -4), (2.3, -46))), 0, -3), (boom(52, 40, .9, .3), .1, -5)), 1000, 1), .8, -15) for i in range(3)], -21)
    hoep = voice(((0, 150), (.3, 330), (.42, 390)), .42, "hoep", UU, .5, .04) * env(.42, (0, -34), (.08, 0), (.34, -2), (.42, -44)); r += give("reus_til", near(low(mix((hoep, 0, 0), (peak(band(noise(.5, "til"), 200, 1300, 1) * env(.5, (0, -40), (.3, 0), (.5, -46))), 0, -13), (peak(tidy(pitch(own("samen_giechel_7"), .74), .004, .1)), .46, -3)), 2700, 1), .4, -17), -21)
    return r
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
