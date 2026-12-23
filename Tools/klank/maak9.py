# The archipelago: every kind of country its own voice, by day and by night, on land and in the water round it.
from maak8 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
S = 28.
def ring(y, z, t, gain=0.):
    n = len(y); np.add.at(y, (int(t * SR) + np.arange(len(z))) % n, z * lin(gain))
def pops(s, count, lo, hi, seed, tail=.018, up=1.35):
    "Small round bubbles that break: a short tone that slides up."
    y = np.zeros(int(s * SR)); q = rng(seed)
    for _ in range(count):
        f = np.exp(q.uniform(np.log(lo), np.log(hi))); d = tail * (900 / f) ** .5 * q.uniform(.7, 1.5); t = np.arange(int(5 * d * SR)) / SR
        ring(y, np.sin(2 * np.pi * f * (t + (up - 1) * t * t / (10 * d))) * np.exp(-t / d) * np.minimum(1, t / .0012), q.uniform(0, s), -14 * q.random() ** .6)
    return y
@make
def noordbedden():
    s = S; r = []; air = lambda seed, a=300, b=1700, sw=.4: peak(steady(a, b, s, seed, -4, 1)) * swell(s, .13, sw, seed + "s", .1)
    trick = grains(low(high(own("bed_oever"), 420, 1), 3400, 1), s, "wa1", 1.4, 4)
    r += bed("bed_wad", dull(.5 * peak(pops(s, 900, 900, 3000, "wad")) + .26 * peak(pops(s, 90, 420, 900, "wad2", .03)) + .18 * trick * swell(s, .1, .7, "wa2", .05) + .3 * air("wa3", 260, 1300), 4200, 1), -24, hp=200)
    wind = peak(steady(110, 520, s, "rb", -5, 1)) * swell(s, .09, .45, "rb1", .2); drop = [low(own(k), 3000, 1) for k in ("druppel", "druppel_2", "druppel_3")]; y = np.zeros(int(s * SR)); q = rng("reus")
    for _ in range(26): ring(y, peak(pitch(drop[q.integers(3)], q.uniform(.6, 1.1))), q.uniform(0, s), -16 * q.random())
    wet = hall(y, 2.4, -2, 1900, .05); w2 = wet[:len(y)].copy(); w2[:len(wet) - len(y)] += wet[len(y):][:len(y)]
    leaf = grains(low(high(raw("naaldbos"), 240, 1), 1500, 1), s, "rb2", 2.6, 4)
    r += bed("bed_reuzen", dull(.75 * wind + .5 * peak(w2) + .26 * leaf * swell(s, .1, .6, "rb3", .05), 2600, 1), -23, hp=90)
    ice = high(raw("pakijs"), 90, 2); e = level(ice, .05); g = np.interp(np.arange(len(ice)) / SR, np.arange(len(e)) * .05, np.minimum(1., 1.4 * np.percentile(e, 60) / np.maximum(e, 1e-6)) ** .6); ice = ice * g
    crk = grains(low(ice, 2600, 1), s, "pi", 2.4, 4); slap = grains(low(high(own("bed_oever"), 140, 1), 1300, 1), s, "pi2", 1.8, 4); gr = np.zeros(int(s * SR)); q = rng("floe"); k0 = low(high(raw("staal_kreun"), 60, 1), 900, 1)
    for _ in range(7): ring(gr, tidy(peak(pitch(part(k0, .2, 2.4), q.uniform(.5, .85))), .5, .9), q.uniform(0, s), -10 * q.random())
    r += bed("bed_pakijs", dull(.5 * crk + .42 * slap + .3 * peak(gr) + .22 * air("pi3", 420, 2200, .6), 2800, 1), -23, hp=100)
    h = peak(steady(700, 3000, s, "he", -3, 1)) * swell(s, .22, .6, "he1", .06); r += bed("bed_heide", dull(.5 * h + .5 * air("he2", 160, 700) + .1 * grains(low(high(clip(424740), 500, 2), 3000, 1), s, "he3", 1.6, 4), 3400, 1), -23, hp=140)
    t = peak(steady(300, 620, s, "to", -3, 2)) * swell(s, .18, .85, "to1", .02); r += bed("bed_toendra", dull(.85 * t + .5 * air("to2", 140, 900, .6) + .16 * h, 2400, 1), -23, hp=120)
    hb = [low(high(clip(i), 110, 1), 1700, 1) for i in (103047, 117145)]; bees = np.zeros(int(s * SR)); q = rng("bloesem"); t = 0.
    while t < s: ring(bees, tidy(peak(pitch(hb[q.integers(2)], q.uniform(.8, 1.25))), .5, .9), t, -3 - 11 * q.random()); t += q.uniform(.5, 1.3)
    birds = grains(pitch(band(clip(207120), 1500, 6500, 1), .8), s, "bl", 3.2, 4)
    r += bed("bed_bloesem", dull(.55 * peak(bees) + .26 * peak(birds) + .16 * grains(low(high(raw("palmblad"), 400, 1), 4200, 1), s, "bl2", 2., 4) * swell(s, .2, .6, "bl3", .05), 4000, 1), -23, hp=150)
    mur = np.zeros(int(s * SR)); pp = trim(high(raw("papegaaiduiker"), 90, 1), -30, -40); q = rng("kolonie")
    for _ in range(26): ring(mur, tidy(low(pitch(part(pp, q.uniform(0, .9), q.uniform(1.3, 2.4)), q.uniform(1.1, 1.9)), 1800, 1), .1, .25), q.uniform(0, s), -14 * q.random())
    surf = grains(low(own("bed_rots"), 1100, 1), s, "ko", 3.4, 3); gulls = grains(low(high(own("meeuw_klif"), 500, 1), 2400, 1), s, "ko2", 2.4, 3)
    return r + bed("bed_kolonie", dull(.6 * peak(mur) + .3 * surf + .14 * gulls * swell(s, .15, .8, "ko3", .02), 2600, 1), -23, hp=120)
@make
def zuidbedden():
    s = S; r = []
    reed = grains(high(clip(411846), 500, 2), s, "mo", 2.2, 5) * swell(s, .18, .7, "mo1", .05); gur = grains(low(high(own("bed_oever"), 200, 1), 1200, 1), s, "mo2", 2., 4); far = grains(band(clip(348266), 500, 3200, 1), s, "mo3", 2.6, 4)
    pap = grains(low(high(clip(145360), 420, 2), 3000, 2), s, "mo4", 4., 3)
    r += bed("bed_moeras", dull(.34 * reed + .34 * gur + .22 * far + .3 * pap + .14 * peak(pops(s, 160, 380, 1100, "mo5", .03)), 3400, 1), -23, hp=190)
    ch = grains(pitch(low(high(clip(274216), 500, 2), 4200, 2), .82), s, "ki", 3.2, 4); one = grains(low(high(clip(149092), 380, 2), 2600, 2), s, "ki2", 5., 3); cr = grains(low(high(own("bed_nacht"), 600, 1), 4200, 1), s, "ki3", 3., 3)
    r += bed("bed_kikkers", dull(.42 * ch * swell(s, .12, .5, "ki4", .1) + .42 * one * swell(s, .14, .8, "ki5", .02) + .22 * cr + .16 * gur, 3200, 1), -23, hp=260)
    kn = soften(low(high(clip(162438), 500, 1), 5200, 2), 4800, 9, .4); sw = grains(low(high(clip(151776), 600, 1), 3800, 2), s, "jn", 3., 4); drip = grains(low(high(clip(319402), 600, 1), 3600, 1), s, "jn3", 1.4, 4)
    r += bed("bed_jungle_nacht", dull(.3 * grains(kn, s, "jn1", 3.2, 4) + .36 * sw + .3 * one * swell(s, .1, .8, "jn2", .02) + .14 * drip + .2 * peak(steady(90, 420, s, "jn4", -5, 1)), 3400, 1), -23, hp=170)
    dry = grains(low(high(clip(381194), 900, 2), 5200, 1), s, "sa", 1.6, 5) * swell(s, .2, .8, "sa1", .04); gr = grains(low(high(clip(424740), 240, 1), 1800, 1), s, "sa2", 2.6, 4)
    ins = grains(low(high(own("bed_cicade"), 900, 1), 4200, 1), s, "sa3", 2., 4)
    r += bed("bed_savanne", dull(.5 * dry + .3 * gr + .06 * ins * swell(s, .1, .9, "sa4", .0), 4000, 1), -23, hp=220)
    reef = grains(low(own("golf"), 700, 1), s, "at", 3.6, 5); lap = grains(low(high(own("bed_oever"), 260, 1), 2600, 1), s, "at2", 1.8, 4)
    r += bed("bed_atol", dull(.7 * peak(low(reef, 520, 1)) + .3 * lap + .2 * peak(steady(300, 1500, s, "at3", -4, 1)) * swell(s, .15, .5, "at4", .1), 2800, 1), -23, hp=80)
    q = rng("rif"); n = int(s * SR); c = np.zeros(n); at = q.integers(0, n, 5200); c[at] = q.standard_normal(5200) * np.exp(-1.7 * q.random(5200)); snap = low(high(c, 900, 2), 2600, 2)
    r += bed("bed_rif", dull(.5 * peak(snap, 0) + .5 * peak(steady(70, 420, s, "ri2", -5, 1)) + .2 * peak(pops(s, 120, 300, 1300, "ri3", .03)), 2400, 1), -24, hp=70)
    hz = lambda f, seed, hw=.05: peak(steady(f * (1 - hw), f * (1 + hw), s, seed, 0, 2)) * swell(s, .16, 1.1, seed + "s", 0.)
    r += bed("bed_fluitrots", dull(.34 * hz(233, "fl1") + .28 * hz(311, "fl2") + .22 * hz(392, "fl3") + .12 * hz(466, "fl4") + .45 * peak(steady(140, 900, s, "fl5", -4, 1)) * swell(s, .16, .6, "fl6", .1), 1800, 1), -23, hp=120)
    k = 16.; crack = grains(low(high(clip(319402), 900, 1), 3000, 1), k, "ou", 1.2, 3); gro = np.zeros(int(k * SR)); q = rng("onderijs"); z = low(high(raw("ijs_zing"), 90, 1), 1100, 1)
    for _ in range(6): ring(gro, tidy(peak(pitch(z, q.uniform(.24, .42))), .3, .9)[:int(7 * SR)], q.uniform(0, k), -9 * q.random())
    return r + bed("bed_onderijs", dull(.55 * peak(gro) + .5 * peak(steady(60, 300, k, "ou2", -5, 1)) + .05 * crack, 1100, 1), -23, hp=55)
@make
def noordroep():
    r = []; q = rng("nr")
    p = trim(high(raw("pinguins"), 260, 1), -30, -40); o = lambda a, b, z: tidy(low(pitch(part(p, a, b), z), 2600, 1), .06, .3)
    r += there("pinguin", [hall(o(0, 4.6, .8), 1.4, -10, 1700, .08), hall(mix((o(.2, 2.4, .72), 0, 0), (o(1.6, 4.4, .9), .9, -6)), 1.4, -10, 1700, .08), hall(o(1.4, 3.1, .66), 1.4, -10, 1600, .08), hall(mix((o(2.4, 4.5, .84), 0, 0), (o(0, 2.2, .7), 1.4, -5)), 1.4, -9, 1600, .1)], -23)
    d = trim(high(raw("papegaaiduiker"), 90, 1), -30, -40); arr = lambda a, b, u, v: tidy(low(bow_(part(d, a, b), u, v), 1900, 1), .08, .2)
    r += there("papegaaiduiker", [outside(mix((arr(0, 1.2, 1.5, 1.8), 0, 0), (arr(.8, 1.6, 1.8, 1.3), 1.0, -3)), .8, -13, 1700), outside(arr(.3, 1.9, 1.7, 1.25), .8, -13, 1700), outside(mix((arr(.2, .8, 1.6, 2.), 0, -2), (arr(.9, 2.2, 2., 1.35), .6, 0)), .8, -13, 1700)], -23)
    s = trim(high(raw("scholekster"), 700, 2), -30, -40); r += there("scholekster", [hall(low(tidy(pitch(part(s, a, b), z), .04, .3), 3600, 1), 1.6, -10, 2300, .08) for a, b, z in ((0, 2.9, .78), (.8, 2.6, .72), (1.2, 2.9, .84))], -25)
    w = trim(high(raw("wulp"), 380, 2), -30, -44); r += there("wulp", [hall(low(tidy(pitch(w, z), .05, .5), 2800, 1), 2.4, -8, 1800, .15) for z in (.92, .84, 1.)], -24)
    z = trim(high(raw("zeehond"), 120, 1), -30, -40); r += there("zeehond", [hall(low(tidy(pitch(part(z, a, b), v), .1, .4), 1500, 1), 1.4, -10, 1200, .08) for a, b, v in ((0, 2.8, .8), (.2, 1.6, .7), (1.3, 2.8, .9))], -23)
    def whistle(f, n):                                                    # a marmot on guard: short whistles that fall a little, answered by the rocks
        t = T(.24); e = np.minimum(1, t / .012) * np.exp(-t / .1); one = np.sin(2 * np.pi * np.cumsum(f * (1.05 - .32 * t / .24)) / SR) * e + .16 * band(noise(.24, f"mm{f}"), f * .8, f * 1.2, 2) * e
        return hall(low(mix(*[(one, i * q.uniform(.3, .42), -2 * i) for i in range(n)]), 3600, 1), 2.2, -7, 2200, .16)
    r += there("marmot", [whistle(2150, 3), whistle(1980, 1), whistle(2250, 4), whistle(2060, 2)], -27)
    wood = high(clip(55041), 90, 1); cs = [part(wood, a, a + 1.5, .1, .5) for a in (3.5, 9., 13.1)]
    r += there("reus_kraak", [hall(low(tidy(pitch(c, v), .3, .9), 900, 1), 2.6, -6, 900, .1) for c, v in zip(cs, (.42, .36, .5))], -22)
    def calve(sec, f, seed):                                              # deep in the ice something gives: a dull boom that rolls away, a few cracks before it
        n = noise(sec, seed); rum = low(n, 210, 2) * env(sec, (0, -50), (.05, -2), (.5, -8), (sec, -48)); c = band(noise(.4, seed + "c"), 500, 1700, 1) * env(.4, (0, 0), (.03, -12), (.4, -50))
        return hall(mix((peak(rum), .22, 0), (boom(f, f * .55, .4, .12), .22, -4), (peak(c), 0, -20), (peak(c), .13, -15)), 3.4, -5, 700, .2)
    return r + there("ijs_dreun", [calve(2.6, 58, "ij1"), calve(3.2, 49, "ij2"), calve(2., 66, "ij3")], -20)
def bow_(x, a, b):
    "Played at a speed that glides from a to b."
    v = np.interp(np.linspace(0, 1, int(2 * len(x) / (a + b)) + 8), (0, 1), (a, b)); at = np.cumsum(v); n = int(np.searchsorted(at, len(x) - 1)); return np.interp(at[:n], np.arange(len(x)), x)
@make
def zuidroep():
    r = []; q = rng("zr")
    g = trim(high(raw("gibbon"), 300, 2), -30, -44); r += there("gibbon", [hall(low(tidy(pitch(g, v), .08, .5), 2300, 1), 2.8, -7, 1500, .2) for v in (.86, .76, .95)], -23)
    x = bird(clip(386985), 600, 5200, 1.4, .06); ph = [cap(z, 2.4, .2) for z in phrases(x, .3, -16, .6)]; ph = (ph * 4)[:4]; print("guineafowl", [round(len(z) / SR, 1) for z in ph]); r += there("parelhoen", [hall(low(pitch(z, .74), 2300, 2), 1.5, -9, 1700, .12) for z in ph], -25)
    w = bird(clip(351649), 1400, 7000, 1.5, .04); one = [part(w, 1.1, 4.4, .02, .4), part(w, 1.1, 3.2, .02, .4), part(w, 1.7, 4.8, .02, .4)]
    r += there("canyonvogel", [hall(low(pitch(z, v), 3800, 1), 2.6, -5, 2300, .22) for z, v in zip(one, (.62, .56, .68))], -24)
    p = bird(clip(151773), 600, 6000, 1.6, .05); ph = phrases(p, .3, -18, .3); print("jungle birds", [round(len(z) / SR, 1) for z in ph]); r += there("oerwoudvogel", [hall(low(pitch(cap(z, 2.4, .3), v), 3000, 1), 2., -8, 1900, .14) for z, v in zip((ph * 4)[:4], (.8, .7, .9, .75))], -24)
    f = high(clip(149092), 380, 2); on = onsets(f, .5, 6); ck = [part(f, max(0, t - .02), t + .5, .01, .12) for t in on[:8]]; print("frogs", len(ck)); r += there("kikker_groot", [hall(low(pitch(ck[i % len(ck)], v), 1500, 1), 1.2, -10, 1300, .06) for i, v in enumerate((.6, .52, .7, .56))], -24)
    def glass(k):                                                         # cooling rock: tiny dry ticks that run a crack
        y = np.zeros(int(1.6 * SR)); t = .02
        for i in range(q.integers(5, 11)):
            f_ = q.uniform(1500, 3000); u = np.arange(int(.05 * SR)) / SR; ring(y, np.sin(2 * np.pi * f_ * u) * np.exp(-u / .006) + .4 * np.sin(2 * np.pi * f_ * 1.51 * u) * np.exp(-u / .004), t, -12 * q.random()); t += q.uniform(.02, .2)
            if t > 1.4: break
        return hall(low(y, 3600, 1), .8, -13, 2000, .04)
    r += there("lava_tik", [glass(i) for i in range(4)], -29)
    def nut(f, seed): return mix((knock(f, .07, seed, 1300), 0, 0), (peak(low(own("landing_thud") if (OUT / "landing_thud.wav").exists() else old("landing_thud"), 500, 1)), 0, -5), (knock(f * 1.05, .05, seed + "b", 1300), .34, -11), (knock(f * 1.02, .05, seed + "c", 1200), .52, -17))
    r += there("kokosnoot", [outside(nut(v, f"kn{v}"), .5, -16, 1700, 2600) for v in (260, 230, 290)], -22)
    m = pops(1.4, 5, 260, 620, "mp", .05, 1.6); r += there("modderbel", [outside(pops(1.3, c, 240, 640, f"mp{c}", .05, 1.7), .5, -16, 1500, 2400) for c in (3, 5, 7, 4)], -26)
    return r
@make
def ijs_en_lava():
    "Steps on bare ice and on young lava."
    import stappen as st
    a = st.ground("ijs", [231852, 382275], seconds=.26, hp=700, lp=4600, body=(150, .022, -13), lufs=-25., rate=1.12); b = st.ground("lava", [364702, 267499], seconds=.34, hp=420, lp=5200, body=(120, .03, -16), lufs=-24., rate=1.18)
    return a + b
@make
def drie_stille():
    "Three countries that were too quiet to be known: the lava field, the snow, the savanna at night."
    s = S; r = []; q = rng("lv")
    gas = grains(low(high(own("stoom"), 200, 1), 2200, 1), s, "lv", 2.6, 4) * swell(s, .16, .8, "lv1", .03); deep = grains(low(own("volcano_rumble"), 260, 1), s, "lv2", 3., 4); tick = np.zeros(int(s * SR)); g = [own(k) for k in ("lava_tik", "lava_tik_2", "lava_tik_3")]
    for _ in range(16): ring(tick, peak(pitch(g[q.integers(3)], q.uniform(.7, 1.1))), q.uniform(0, s), -4 - 12 * q.random())
    r += bed("bed_lavaveld", dull(.5 * peak(gas) + .42 * peak(deep) + .16 * peak(tick) + .22 * peak(steady(180, 900, s, "lv3", -4, 1)), 2600, 1), -23, hp=60)
    n = int(s * SR); c = np.zeros(n); at = q.integers(0, n, 2600); c[at] = q.standard_normal(2600) * np.exp(-2.2 * q.random(2600)); fall = low(high(c, 1500, 2), 3800, 2)      # crystals that touch each other as they come down
    r += bed("bed_sneeuw", dull(.3 * peak(fall) * swell(s, .15, .5, "sn", .1) + .6 * peak(steady(90, 330, s, "sn2", -5, 1)) * swell(s, .1, .5, "sn3", .15), 3200, 1), -25, hp=70)
    k = grains(pitch(low(high(old("night_crickets"), 900, 2), 5200, 1), .72), s, "sv", 2.6, 4); f = grains(low(high(own("bed_nacht"), 500, 1), 3200, 1), s, "sv2", 3., 3)
    return r + bed("bed_savanne_nacht", dull(.5 * soften(k, 2600, 3, .6) * swell(s, .13, .4, "sv3", .2) + .2 * f + .3 * peak(steady(110, 700, s, "sv4", -4, 1)) * swell(s, .12, .5, "sv5", .1), 3000, 1), -24, hp=130)
