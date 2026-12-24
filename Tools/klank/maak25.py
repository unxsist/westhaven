# The third round of wishes of 23 December: the beach of dorp (steel drum, great bucket and its bell, pier) and the dragon boat of werf (drum, penguins, the dragon Sputter, a bell buoy in tune). Calculated or made out of what is there; nothing bought.
from maak23 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
C5 = 523.251
def tuned(s, f0, partials, soft, seed):
    "A tone that has to be in tune: the partials exactly where they belong, and each swells before it dies (k, dB, seconds to -60, seconds to swell)."
    t = T(s); q = rng(seed); y = np.zeros(len(t))
    for k, d, r, up in partials: y += lin(d) * np.sin(2 * np.pi * f0 * k * t + q.uniform(0, 6.28)) * 10 ** (-3 * t / r) * (1 - np.exp(-t / max(up, .0008)))
    return y * np.minimum(1, t / soft)
@make
def strand():
    # A pan of thin steel: the octave and the twelfth come up a moment after the stroke, that is the whole secret of it. A rubber stick, no tick.
    pan = tuned(1.6, C5, ((1, 0, 1.5, .002), (2, -4, 1.05, .022), (3, -13, .6, .03), (4, -19, .4, .012), (.5, -24, .5, .004), (1.004, -14, 1.2, .01)), .002, "pan")
    r = give("dorp_steeldrum", near(low(mix((peak(pan), 0, 0), (knock(262, .05, "pan2", 900), 0, -12)), 3400, 1), .5, -18)[:int(1.9 * SR)], -20)
    # The great bucket: the axle, a breath, then a wall of water on stone, and children.
    ax = own("houtkraak_2"); sp = own("splash_big"); s2 = own("splash_big_3"); wall = band(noise(2.2, "kw"), 90, 2600, 1) * env(2.2, (0, -34), (.05, 0), (.3, -2), (.8, -12), (2.2, -52)); drops = pops(1.6, 60, 420, 1500, "kd")
    kids = mix((own("kids_scream"), 0, -3), (own("kids_yay_3"), .55, -2), (own("kids_yay_5"), .8, -5))
    ki = near(low(mix((peak(cap(pitch(ax, .62), .9, .3)), 0, -9), (peak(cap(pitch(ax, .5), .7, .3)), .42, -8), (peak(pitch(sp, .72)), 1.02, 0), (peak(pitch(s2, .6)), 1.12, -4), (peak(wall), 1.0, -2), (boom(80, 36, .8, .2), 1.02, -5), (peak(drops), 1.7, -20), (peak(low(kids, 2600, 1)), 1.32, -12)), 4200, 1), .6, -15)[:int(3.9 * SR)]; r += give("dorp_kiep", ki * np.interp(T(3.9)[:len(ki)], (0, 1.5, 2.7, 3.9), (1, 1, .32, 0)) ** 1.5, -17, top=-3)
    b = np.zeros(int(1.7 * SR)); KLEIN = ((1, 0, .5, 0), (2, -9, .3, 0), (2.76, -17, .16, 0), (5.4, -30, .06, 0))
    r += give("dorp_kiepbel", near(low(mix(*[(peak(tuned(.7, 1046.5, KLEIN, .0015, f"kb{i}")), .19 * i, -abs(i % 2) * 2) for i in range(5)]), 3800, 1), .35, -18), -22)
    # Under the pier: slaps between the piles, low and hollow; a rope; far gulls.
    s = 10.; y = np.zeros(int(s * SR)); q = rng("pier"); rope = [own(f"brug_touw{k}") for k in ("", "_2", "_3")]; gul = [own("meeuw_klif_2"), own("meeuw_klif_4")]
    t = .3
    for i in range(13):
        d = q.uniform(.28, .5); f = q.uniform(150, 260); a = q.uniform(-9, 0)
        z = mix((peak(band(noise(d, f"pz{i}"), 160, 900, 1) * env(d, (0, -26), (.05, 0), (d * .5, -9), (d, -44))), 0, 0), (peak(tuned(d, f, ((1, 0, .22, .006), (1.7, -8, .14, .004)), .004, f"pw{i}")), .02, -5), (peak(pops(.35, 4, 260, 620, f"pp{i}")), .06, -13))
        ring(y, peak(z), t, a); t += s / 13 * q.uniform(.75, 1.25)
    ring(y, peak(low(cap(pitch(rope[0], .8), 1.1, .4), 1500, 1)), 2.6, -13); ring(y, peak(low(cap(pitch(rope[2], .72), 1.2, .4), 1300, 1)), 7.3, -15)
    ring(y, peak(cavern(cap(pitch(gul[0], .92), 1.4, .5), 1.4, -6, 1500)), 4.4, -21); ring(y, peak(cavern(cap(pitch(gul[1], .97), 1.2, .5), 1.4, -6, 1500)), 8.6, -23)
    return r + give("dorp_pier", dull(y + .10 * peak(steady(140, 700, s, "pq", -5, 1)) + .05 * peak(steady(60, 200, s, "pq2", -3, 1)), 2300, 1), -25, circle=True)
def voice(pts, s, seed, forms, tilt=.7, air_=.05, shake=0.):
    "A small throat with an open mouth: harmonics through a few resonances."
    t = T(s); f = np.exp(np.interp(t, [p[0] for p in pts], np.log([p[1] for p in pts]))) * (1 + .01 * np.resize(slow(s + .1, 7., seed), len(t))) * (1 + shake * np.sin(2 * np.pi * 7. * t)); ph = 2 * np.pi * np.cumsum(f) / SR; y = np.zeros(len(t))
    F = lambda h: sum(lin(g) * np.exp(-.5 * ((h - c) / w) ** 2) for c, w, g in forms)
    for k in range(1, 26): y += np.sin(k * ph + .4 * k) * F(k * f) * k ** -tilt
    return peak(y) + air_ * peak(band(noise(s, seed + "a")[:len(t)], 500, 2600, 1))
@make
def draak():
    r = give("roei_trommel", [near(low(mix((boom(1.25 * f, f, .5, .13), 0, 0), (peak(tuned(.4, f, ((1.59, 0, .2, 0), (2.14, -5, .13, 0), (2.65, -10, .1, 0)), .002, f"rt{i}")), 0, -9), (peak(low(noise(.03, f"rn{i}"), 700, 1) * np.exp(-T(.03) / .006)), 0, -11)), 1500, 1), .35, -17) for i, f in enumerate((104, 99, 108))], -20)
    # Six penguins: "hup!" A quick squeak upward that shuts with a p. Nobody is quite in time.
    OE = ((430, 170, 0), (980, 240, -7), (2300, 420, -20)); y = []
    for v in range(4):
        q = rng(f"hup{v}"); L = []
        for p in range(6):
            f = (330, 370, 415, 466, 523, 587)[p] * q.uniform(.96, 1.05); d = q.uniform(.17, .25); at = .02 + abs(q.normal(0, .035)) + (.09 if p == (v + 2) % 6 else 0)
            z = voice(((0, f * .8), (d * .35, f * 1.12), (d, f * 1.3)), d, f"h{v}{p}", OE, .55, .09) * env(d, (0, -30), (.03, 0), (d - .035, -1), (d - .012, -34), (d, -60)); pop_ = peak(band(noise(.03, f"hp{v}{p}"), 300, 1700, 1) * np.exp(-T(.03) / .005))
            L += [(z, at, -q.uniform(0, 4)), (pop_, at + d + .012, -15), (peak(band(noise(.05, f"hh{v}{p}"), 600, 2400, 1)), max(0, at - .03), -23)]
        y.append(near(low(mix(*L), 3000, 1), .35, -17))
    r += give("roei_hup", y, -21)
    # Sputter: a proud roar out of a small chest, then the water gets into it, and he has to laugh about it himself.
    AA = ((560, 210, 0), (1050, 280, -6), (2300, 480, -20)); MM = ((210, 90, 0), (520, 160, -13), (1000, 250, -26)); y = []
    for v, (f, giggle) in enumerate(((132, (205, 232, 220)), (120, (190, 214, 238, 210)), (142, (230, 212, 246)))):
        s = 1.05; roar = voice(((0, f * .75), (.18, f * 1.25), (.6, f * 1.12), (s, f * .72)), s, f"sp{v}", AA, .45, .16); t = T(s)[:len(roar)]
        rough = 1 - .38 * (.5 + .5 * np.sin(2 * np.pi * np.cumsum(31 * (1 + .2 * np.resize(slow(s + .1, 6., f"sr{v}"), len(t)))) / SR)); g = np.interp(t, (.45, .8), (0, 1)); water = 1 - .8 * g * (.5 + .5 * np.sin(2 * np.pi * np.cumsum(np.interp(t, (.4, s), (9, 19)) * (1 + .3 * np.resize(slow(s + .1, 8., f"sw{v}"), len(t)))) / SR)) ** 1.5
        L = [(roar * rough * water * env(s, (0, -34), (.09, 0), (.6, -2), (s, -26))[:len(roar)], 0, 0), (peak(pops(1.0, 26, 240, 760, f"sb{v}", .03, 1.5)), .5, -8), (peak(low(noise(.5, f"sn{v}"), 900, 1) * env(.5, (0, -40), (.2, 0), (.5, -44))), .5, -20)]; at = 1.16
        for j, h in enumerate(giggle): L.append((voice(((0, h * 1.12), (.1, h * .9)), .115, f"sg{v}{j}", AA, .6, .14) * env(.115, (0, -30), (.02, 0), (.08, -5), (.115, -44)), at, -6 - 1.5 * j)); at += .15
        y.append(near(low(mix(*L), 2700, 1), .45, -17))
    r += give("sputter_brul", y, -19)
    sn = lambda k, d=.2: peak(band(noise(d, k), 260, 1500, 1) * env(d, (0, -30), (.03, 0), (d * .6, -5), (d, -46)) * (1 - .6 * (.5 + .5 * np.sin(2 * np.pi * 34 * T(d)))))
    hm = lambda pts, s, k: voice(pts, s, k, MM, .5, .03, .01) * env(s, (0, -34), (.07, 0), (s - .16, -3), (s, -46)); d = .3
    oef = voice(((0, 235), (.06, 262), (d, 128)), d, "oef", OE, .5, .12) * env(d, (0, -22), (.02, 0), (.16, -4), (d, -44)); fff = peak(band(noise(.22, "fff"), 500, 2300, 1) * env(.22, (0, -40), (.05, 0), (.22, -46)))
    r += give("sputter_snuif", [near(low(z, 2400, 1), .35, -18) for z in (mix((sn("s1"), 0, -3), (hm(((0, 128), (.2, 156), (.62, 118)), .62, "m1"), .19, 0)), mix((hm(((0, 112), (.3, 148), (.45, 136), (.8, 152)), .8, "m2"), 0, 0), (sn("s2", .14), .78, -7)))], -21); r += give("sputter_oef", near(low(mix((oef, 0, 0), (fff, .2, -9), (peak(pops(.3, 5, 300, 700, "op")), .26, -13)), 2400, 1), .35, -18), -21)
    # The bell of the buoy: a ship's bell without its rattle, tuned: nothing in it but octaves, a fifth and a bright stroke that is gone at once.
    bel = tuned(3., C5, ((1, 0, 2.7, .002), (2, -5, 1.9, 0), (3, -11, 1.1, 0), (4, -16, .7, 0), (.5, -13, 2.2, .01), (5.43, -24, .12, 0), (1.0011, -9, 2.5, .003)), .0012, "boei")
    return r + give("boei_bel", hall(low(mix((peak(bel), 0, 0), (knock(520, .025, "boei2", 2600), 0, -17)), 4600, 1), 1.1, -19, 2400, .03)[:int(3.1 * SR)], -20)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
