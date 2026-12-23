# The new land: a summit, a mountain river, a waterfall near and far, breakers on rock, the water's edge of a lake, a gorge, a volcano, an evening in a harbour town.
from maak3 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def swell(s, hz, how, seed, lo=.3, hi=2.): return np.clip(1 + how * slow(s, hz, seed), lo, hi)
def soften(x, hz, by, width=.8): return bell(x, hz, -by, width)
def waves(x, count, before=1.2, after=3., win=.25):
    """The highest moments of a recording of the sea, each with its run-up and its run-off."""
    w = level(x, win); order = []
    for i in np.argsort(w)[::-1]:
        t = i * win
        if t < before + .05 or t > len(x) / SR - after * .7 or any(abs(t - u) < 2.6 for u in order): continue
        order.append(t)
        if len(order) == count: break
    return [part(x, t - before, min(len(x) / SR, t + after), .5 * before, .6 * after) for t in sorted(order)]
@make
def bergtop():
    s = 26.; a = soften(high(raw("top_wind"), 60, 1), 238, 14, 1.1); b = high(clip(135447)[int(1 * SR):int(6.2 * SR)], 90, 1)
    y = .7 * grains(low(a, 5200, 1), s, "tp", 3.2, 4) * swell(s, .16, .3, "tp1") + .4 * grains(low(b, 3600, 1), s, "tp2", 1.6, 4) * swell(s, .24, .45, "tp3", .1) + .38 * peak(steady(260, 2600, s, "tp4", -4, 1)) * swell(s, .3, .5, "tp5", .08)
    r = bed("bed_top", dull(y, 4600, 1), -18)
    s = 22.; k = grains(low(high(raw("kloof_wind"), 90, 1), 2600, 1), s, "kl", 3., 4); h = peak(steady(140, 520, s, "kl2", -4, 2)) * swell(s, .13, .5, "kl3", .1)
    return r + bed("kloof", dull(.6 * k + .5 * h, 1800, 1), -20, hp=80)
@make
def stroom():
    s = 18.; a = grains(high(clip(205177), 110, 1), s, "ri", 1.4, 5); b = grains(high(clip(348825), 260, 1), s, "ri2", 1.1, 5); c = grains(high(clip(258005)[:int(14.5 * SR)], 200, 1), s, "ri3", 1.3, 5)
    y = .7 * a * swell(s, .5, .1, "ri4") + .4 * b + .45 * c * swell(s, .8, .16, "ri5"); r = bed("rivier", dull(y, 4200, 1), -19, hp=170)
    s = 20.; g = grains(high(clip(383732), 60, 1), s, "wv", 1.6, 5); n = grains(low(clip(379905), 1400, 1), s, "wv2", 2.2, 4); f = grains(high(clip(348818)[int(1.5 * SR):int(27 * SR)], 900, 1), s, "wv3", 1.2, 5)
    r += bed("waterval", dull(.75 * g + .4 * n + .28 * f, 5200, 1), -17, hp=95)
    # From afar only the low roar is left, and it comes and goes with the wind.
    return r + bed("waterval_ver", dull((.4 * g + .8 * n) * swell(s, .22, .22, "wv4"), 600, 2), -20, hp=80)
@make
def rotskust():
    s = 30.; q = rng("rk"); n = int(s * SR)
    y = .5 * grains(high(clip(380646), 60, 1), s, "rk1", 2.6, 4) * swell(s, .12, .35, "rk2") + .35 * grains(high(clip(222468), 60, 1), s, "rk3", 2.4, 4) * swell(s, .09, .4, "rk4")
    one = waves(high(clip(391974), 50, 1), 5, 1.4, 3.2) + waves(high(clip(77466), 50, 1), 3, 1., 2.6); at = .8; k = 0
    while at < s - 1.:
        x = peak(low(pitch(one[k % len(one)], q.uniform(.84, 1.02)), 4200, 1)) * lin(-q.uniform(1, 6)); np.add.at(y, (int(at * SR) + np.arange(len(x))) % n, x * .8); at += q.uniform(3.6, 5.8); k += 1
    r = bed("bed_rots", dull(y, 4600, 1), -17, hp=80)
    # The great ones, each by itself: the blow, the spray that comes down, the water that runs away.
    a, b = high(raw("rots_klap_1"), 40, 1), high(raw("rots_klap_2"), 40, 1); real = waves(high(clip(376799), 50, 1), 4, .7, 3.4)
    rain = lambda x, q0: low(pitch(x, q0), 3800, 1)
    out = [mix((peak(rain(part(a, 0, 5.4, .02, 2.), .94)), 0, -2), (peak(real[0]), .1, -9))]
    for i, x in enumerate(real): out.append(mix((peak(low(x, 4200, 1)), 0, -1), (peak(rain(part(a, 1.1 + .45 * i, 5.6, .5, 1.8), .78 + .09 * i)), .7 + .12 * i, -12 - 2 * i), (boom(66 - 5 * i, 34, .5, .15), .55 + .1 * i, -10 - 2 * (i % 2))))
    out.append(mix((peak(low(part(b, 0, 4.2, .05, 1.2), 3000, 1)), 0, -3), (peak(rain(part(a, .4, 4.5, .3, 2.6), 1.08)), 1.1, -11)))
    r += there("golf_rots", [air(x, 1.3, -14, 2600) for x in out], -17)
    # The edge of a lake, a cove or a quay: small water against stone and wood.
    s = 22.; h = raw("haven_kade"); d = grains(high(clip(254130), 180, 1), s, "oe", 2.4, 4); e = grains(low(high(clip(192553) if (WAV / "192553.wav").exists() else h, 160, 1), 4200, 1), s, "oe2", 2., 4)
    lap = grains(band(h, 220, 2600, 1), s, "oe3", 1.5, 4); return r + bed("bed_oever", dull(.45 * d + .6 * lap * swell(s, .35, .4, "oe4", .1) + .3 * e, 3800, 1), -21, hp=170)
@make
def klifvogels():
    """Gulls that nest on a cliff: two or three at once, near and far, and the rock answers."""
    q = rng("klif"); dry = bird(clip(331685)[:int(24.6 * SR)], 1300, 7000, 2.6, .01); town = bird(clip(174902), 900, 6000, 2.8, .01)
    calls = [part(c, 0, min(len(c) / SR, 1.9), .03, .16) for c in phrases(dry, .16, -20, .18) + phrases(town, .16, -14, .22)]; calls = [peak(low(c, 4400, 1)) for c in calls]; r = []
    print("gull calls", len(calls), [round(len(c) / SR, 2) for c in calls])
    order = list(q.permutation(len(calls))) * 9
    for i in range(6):
        lay = []; at = 0.; lead = q.uniform(.86, 1.)
        for k in range(int(q.integers(3, 6))):
            c = calls[order.pop()]; f = min(1., .15 + k * .22 + q.uniform(-.1, .15)); lay.append((peak(low(pitch(c, lead * q.uniform(.94, 1.06)), 4600 - 2800 * f, 1)), at, -1 - 13 * f)); at += len(c) / SR * q.uniform(.5, 1.1) + q.uniform(.05, .5)
        m = mix(*lay); r.append(mix((m, 0, 0), (low(hall(m, 1.7, -4, 2200), 2300, 1), .36, -10)))
    return there("meeuw_klif", r, -20)
@make
def vuurberg():
    s = 26.; v = grains(high(raw("vulkaan_rommel"), 26, 1), s, "vr", 3.6, 4); t = grains(low(high(clip(194849)[int(2.4 * SR):], 30, 1), 420, 1), s, "vr2", 3., 3); o = grains(low(old("volcano_rumble"), 700, 1), s, "vr3", 2.4, 3)
    y = .7 * v + .4 * t * swell(s, .16, .4, "vr4", .1) + .3 * o + .22 * peak(steady(70, 260, s, "vr5", -4, 1)) * swell(s, .2, .4, "vr6", .15)
    r = bed("volcano_rumble", dull(y, 900, 1), loud(old("volcano_rumble"))[0], hp=48)
    s = 16.; a = low(high(raw("vulkaan_sis"), 300, 1), 4200, 1); c = low(high(clip(182359)[int(3.5 * SR):int(15.5 * SR)], 260, 1), 3600, 1)
    r += bed("stoom", dull((.6 * grains(a, s, "sm", 2.2, 3) + .4 * grains(c, s, "sm2", 1.8, 3)) * swell(s, .28, .45, "sm3", .08), 3400, 1), -21, hp=200)
    s = 18.; p = grains(high(raw("vulkaan_plop"), 60, 1), s, "lv", 2.6, 3); return r + bed("lava", dull(p + .2 * peak(steady(60, 240, s, "lv2", -4, 1)), 1500, 1), -19, hp=70)
@make
def havenavond():
    s = 30.; a = grains(high(raw("haven_avond"), 150, 2), s, "ha1", 4.2, 3); m = grains(low(high(clip(174229), 260, 2), 2000, 1), s, "ha2", 3.2, 4); b = grains(high(clip(275617), 200, 1), s, "ha3", 3., 3)
    return bed("bed_avond", dull(.75 * a + .16 * m * swell(s, .1, .4, "ha4") + .3 * b, 4600, 1), -21, hp=200)
