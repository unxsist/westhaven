# Every region its own voice: what always sounds there, and what calls there now and then. Also rain on leaves, water and cloth, his house, the seasons.
from maak7 import *
ALL = {}
def own(key): return read(WS / 'Art' / 'Sounds' / f'{key}.wav')
def make(f): ALL[f.__name__] = f; return f
def hits(x, gap, n, before=.01, after=.8, over=9): return [tidy(part(x, max(0, t - before), min(len(x) / SR, t + after), .003, .35 * after)) for t in onsets(x, gap, over)[:n] if t + .3 * after < len(x) / SR]
def outside(x, s=1.1, wet=-11, dark=2600, hz=4200): return hall(low(peak(x), hz, 1), s, wet, dark, .03)
@make
def streekbedden():
    s = 26.; r = []
    v = grains(low(high(clip(251977), 70, 1), 3400, 1), s, "vv", 4., 4); w = peak(steady(140, 1500, s, "vv2", -4, 1)) * swell(s, .2, .4, "vv3", .2); fl = grains(low(high(clip(208840), 90, 1), 2600, 1), s, "vv4", 2.4, 3)
    r += bed("bed_vliegveld", dull(.6 * v + .4 * w + .25 * fl * swell(s, .1, .7, "vv5", .02), 3200, 1), -20, hp=130)
    d = peak(steady(80, 700, s, "go", -4, 1)) * swell(s, .22, .45, "go1", .15); gust = peak(steady(500, 2600, s, "go2", -3, 1)) * swell(s, .3, .7, "go3", .03); wood = grains(low(high(clip(55041), 200, 1), 2600, 1), s, "go4", 1.6, 2)
    r += bed("bed_goud", dull(d + .3 * gust + .16 * wood * swell(s, .25, .9, "go5", .01), 3200, 1), -20)
    m = grains(high(clip(136852), 60, 1), s, "ba", 1.2, 5); g = grains(low(high(clip(406110)[int(.6 * SR):int(6.2 * SR)], 90, 1), 1600, 1), s, "ba2", 1.8, 4); hum = sum(lin(d) * np.sin(2 * np.pi * round(f * s) / s * T(s)) for f, d in ((100, -6), (200, -13), (300, -21), (400, -26)))
    r += bed("bed_basis", dull(.35 * m + .3 * g + .34 * hum * swell(s, .1, .15, "ba3") + .4 * w, 2400, 1), -21, hp=100)
    b = grains(high(raw("boor_dreun"), 45, 1), s, "bo", 3.4, 4); k = grains(low(high(clip(340633)[int(1.2 * SR):int(8 * SR)], 120, 1), 1500, 1), s, "bo2", 2.6, 3); sea = grains(low(high(clip(380646), 120, 1), 1600, 1), s, "bo3", 2.6, 4) * swell(s, .11, .45, "bo4", .1)
    r += bed("bed_boor", dull(.6 * b + .16 * k + .36 * sea, 2400, 1), -19, hp=75)
    o = high(clip(151776), 260, 2); c = grains(band(o, 900, 6500, 1), s, "oe", 3., 4); a = grains(low(o, 1500, 1), s, "oe2", 2.4, 4); q = grains(band(clip(222635)[:int(28 * SR)], 700, 5200, 1), s, "oe3", 3.6, 3); drip = grains(low(high(clip(319402), 600, 1), 4200, 1), s, "oe4", 1.4, 4)
    r += bed("bed_oerwoud", dull(.42 * c + .3 * a + .3 * q * swell(s, .12, .6, "oe5", .05) + .12 * drip + .25 * peak(steady(90, 420, s, "oe6", -5, 1)), 4300, 1), -20, hp=150)
    p = grains(low(high(raw("palmblad"), 260, 1), 5200, 1), s, "pa", 2., 4) * swell(s, .24, .5, "pa1", .08); br = peak(steady(120, 900, s, "pa2", -5, 1)) * swell(s, .24, .4, "pa1", .15); birds_ = grains(band(clip(222635)[:int(28 * SR)], 1200, 5200, 1), s, "pa3", 3.6, 3)
    r += bed("bed_palm", dull(.55 * p + .4 * br + .1 * birds_ * swell(s, .1, .8, "pa4", .02), 4200, 1), -21)
    e = grains(low(high(clip(245794)[int(.4 * SR):int(15.6 * SR)], 150, 2), 2400, 1), s, "pd", 3.6, 4); mens = grains(high(raw("menigte_juich") if False else old("crowd_murmur"), 200, 1), s, "pd2", 2.6, 4)
    r += bed("bed_paddock", dull(.5 * e + .45 * low(peak(mens), 3000, 1), 3000, 1), -21, hp=220)
    z = grains(high(raw("zwembad"), 240, 2), s, "zw", 3.2, 4); r += bed("bed_zwembad", dull(z + .16 * peak(steady(300, 1800, s, "zw2", -4, 1)), 3800, 1), -21, hp=220)
    return r + bed("bed_schip", dull(grains(high(raw("schip_brom"), 45, 1), 16., "sb", 2.6, 4) + .3 * peak(steady(260, 1300, 16., "sb2", -5, 1)), 1500, 1), -22, hp=60)
@make
def stadsbedden():
    s = 30.; x = high(raw("winkelstraat"), 200, 2); x = x / (1 + 2.4 * level(x, .05) / np.percentile(level(x, .05), 60))[:1].max() if False else x
    e = np.interp(np.arange(len(x)) / SR, np.arange(len(level(x, .05))) * .05, level(x, .05)); g = np.minimum(1., 1.6 * np.percentile(e, 50) / np.maximum(e, 1e-6)) ** .7; x = x * g      # the loud steps close by step back
    r = bed("bed_winkelstraat", dull(grains(x, s, "ws", 3.6, 4) + .22 * grains(high(raw("stad_dag"), 260, 2), s, "ws2", 3., 3), 4200, 1), -21, hp=240)
    n = grains(high(raw("nieuwe_stad"), 80, 1), s, "ns", 3.4, 4); far = peak(steady(160, 900, s, "ns2", -5, 1)) * swell(s, .08, .35, "ns3", .3); low_ = grains(low(high(raw("stad_dag"), 120, 1), 700, 1), s, "ns4", 3., 3)
    return r + bed("bed_nieuwestad", dull(.55 * n + .4 * far + .25 * low_, 2400, 1), -21, hp=130)
@make
def boombedden():
    s = 24.; n = grains(high(raw("naaldbos"), 260, 1), s, "na", 2.4, 4); h = peak(steady(420, 2600, s, "na2", -4, 1)); g = swell(s, .16, .45, "na3", .15)
    r = bed("bed_naald", dull((.4 * n + .7 * h) * g + .25 * peak(steady(120, 500, s, "na4", -5, 1)) * g, 3600, 1), -19)
    c = soften(band(clip(243044), 2300, 6500, 4), 1340, 16, .5); d = band(clip(20062), 3000, 7200, 2)
    return r + bed("bed_cicade", dull(.5 * grains(c, s, "ci", 1.8, 4) * swell(s, .22, .7, "ci4", .1) + .3 * grains(d, s, "ci2", 1.2, 4) * swell(s, .2, .5, "ci3", .1), 5200, 1), -24, hp=900)
@make
def regens():
    s = 18.; a = high(clip(319402), 420, 1); r = bed("regen_blad", dull(grains(a, s, "rb", 1.3, 5) + .3 * grains(high(clip(117625), 700, 1), s, "rb2", 1., 5), 4600, 1), -21, hp=340)
    w = grains(high(clip(369494), 500, 1), s, "rw", 1.2, 5); r += bed("regen_water", dull(w + .25 * peak(steady(300, 1500, s, "rw2", -4, 1)), 5200, 1), -22, hp=300)
    d = grains(high(clip(117625), 120, 1), s, "rd", 1.4, 5); e = grains(high(clip(348024), 160, 1), s, "rd2", 1.1, 4); return r + bed("regen_doek", dull(.8 * d + .4 * e, 3400, 1), -20, hp=140)
@make
def huisjes():
    x = high(clip(116636), 160, 2); on = onsets(x, .5, 8); print("ticks", len(on), np.round(np.diff(on), 3)[:12]); step = 1.; n = int(8 * SR); y = np.zeros(n); tk = [peak(low(part(x, t - .003, t + .16, .001, .08), 3600, 1)) for t in on[1:9] if t + .2 < len(x) / SR]
    for k in range(8):                                               # tick, tock: every other one a little lower
        z = pitch(tk[k % len(tk)], 1. if k % 2 == 0 else .86) * lin(-1.5 * (k % 2)); np.add.at(y, (int((k * step + .02) * SR) + np.arange(len(z))) % n, z)
    r = [save("tik", y, -26, -6, 24000, circle=True)]
    r += bed("koel", dull(grains(high(clip(413566), 45, 1), 12., "ko", 2., 4) + .2 * sum(np.sin(2 * np.pi * f * T(12.)) * lin(d) for f, d in ((50, -4), (100, -2), (150, -12), (200, -14))), 900, 1), -27, hp=60)
    bub = grains(low(high(old("bubbles"), 260, 1), 2600, 1), 12., "aq", .8, 5); return r + bed("aquarium", dull(bub + .1 * grains(low(raw("aquarium"), 4000, 1), 12., "aq2", 1.4, 4), 2400, 1), -26, hp=200)
@make
def roepers():
    r = []; h = lambda k: raw(k)
    cont = trim(high(raw("container_1"), 45, 1), -30, -46); k = clip(340633)
    r += there("container", [hall(low(cont, 2600, 1), 1.9, -9, 1500, .06), hall(low(pitch(cont, .84), 2200, 1), 2.1, -9, 1300, .07), hall(mix((low(pitch(cont, 1.12), 2600, 1), 0, -2), (low(pitch(cont, .93), 2000, 1), .34, -7)), 1.8, -9, 1500, .06), hall(low(pitch(cont, .74), 1800, 1), 2.2, -8, 1200, .08)], -18)
    g = trim(high(raw("staal_kreun"), 45, 1), -32, -46); r += there("staal_kreun", [hall(low(pitch(g, q), 1300, 1), 2.4, -8, 900, .06) for q in (.8, .66, .94)], -21)
    c1 = hits(high(clip(164494), 200, 1), .2, 3, .02, .5) + phrases(high(clip(248258), 200, 1), .1, -22, .12) + [part(high(clip(55041), 260, 1), a, a + 1.3, .05, .4) for a in (3.6, 9.1, 13.2)]; print("creaks", len(c1)); r += there("houtkraak", [outside(low(pitch(x, q), 2200, 1), .7, -15, 1500) for x, q in zip(c1[:6], (.8, .9, .7, .85, .75, .9))], -23)
    u = high(clip(394673), 380, 1); parts = [part(u, 1.0, 2.0, .06, .25), part(u, 4.7, 6.1, .08, .4), part(u, 6.2, 7.7, .08, .4)]
    r += there("uithangbord", [outside(low(pitch(x, q), 2600, 1), .8, -14, 1800) for x, q in ((parts[0], .8), (parts[1], .72), (parts[2], .7), (parts[1], .82))], -25)
    p = trim(high(low(raw("houweel"), 3400, 1), 200, 1), -30, -44); hp = [mix((peak(x), 0, -1), (knock(210, .06, f"hw{i}", 1500), 0, -10)) for i, x in enumerate(hits(p, .25, 3, .006, .5, 7))] or [p]; r += there("houweel", [hall(low(x, 2600, 1), 1.6, -6, 1700, .16) for x in (hp + [mix((hp[0], 0, 0), (pitch(hp[-1], .94), .74, -2))])[:4]], -22)
    hk = hits(high(clip(386222), 120, 1), .8, 5, .006, .55); r += there("hak", [hall(low(x, 2800, 1), 1.3, -7, 1500, .09) for x in hk[:3]] + [hall(low(mix((hk[0], 0, 0), (pitch(hk[1], .97), 1.05, -1), (hk[-1], 2.2, -1)), 2600, 1), 1.3, -7, 1500, .09)], -21)
    s1, s2 = trim(high(raw("schaats_1"), 260, 1), -30, -40), trim(high(raw("schaats_2"), 260, 1), -30, -40); glide_ = lambda x, a, b: tidy(part(x, a, b), .12, .22)
    r += there("schaats", [outside(mix((glide_(low(pitch(s1, q), 3000, 1), .05, .75), 0, -2), (glide_(low(pitch(s1, q * 1.08), 3000, 1), .7, 1.5), .62, -3), (glide_(low(pitch(s1, q * .95), 2800, 1), .3, 1.1), 1.25, -5)), .7, -15, 2200) for q in (.92, 1.04)] + [outside(low(pitch(s2, q), 2900, 1), .7, -15, 2200) for q in (.9, 1.02)], -22)
    v = trim(raw("ontluchting"), -30, -46); r += there("ontluchting", [hall(low(pitch(tidy(v, .12, .9), q), 2600, 1), 2., -9, 1500, .1) for q in (.86, 1.)], -21)
    m = high(clip(371290), 70, 1); on = phrases(m, .12, -14, 1.); print("horns", [round(len(z) / SR, 1) for z in on]); one = cap(on[0] if on else m[:int(4 * SR)], 3.6, .5)
    r += there("misthoorn", [hall(low(pitch(tidy(one, .18, .5), q), 700, 1), 3., -5, 600, .25) for q in (.72, .71)], -20)
    n = clip(33191); w = hits(high(clip(383887), 300, 1), .5, 4, .03, .75); r += there("moer", [outside(low(pitch(x, q), 2600, 1), .8, -11, 1700) for x, q in zip((w * 3)[:3], (.92, 1.04, .84))], -23)
    f = old("f1_flyby"); r += there("race_ver", [hall(low(pitch(x, q), hz, 1), 1.6, -8, 1100, .1) for x, q, hz in ((f, .9, 1500), (f, .74, 1300), (f, 1.02, 1200))], -21)
    ka = tidy(high(raw("kart_ver"), 160, 1), .6, 1.4); r += there("kart_ver", [hall(low(pitch(ka, q), 1900, 1), 1.2, -10, 1300, .08) for q in (.92, 1.05)], -22)
    b = trim(raw("winkelbel"), -30, -40); r += there("winkelbel", [outside(low(pitch(b, q), 4200, 1), .6, -15, 2600) for q in (.62, .7, .56)], -26)
    return r
@make
def dieren_ver():
    r = []; q = rng("dv")
    k = clip(118960); k2 = clip(155145); kp = phrases(bird(k, 400, 4200, 1.6, .06), .12, -20, .2)[:4] + phrases(bird(k2, 400, 4200, 1.6, .06), .16, -20, .25)[:4]; print("hens", len(kp)); r += there("kip", [outside(cap(x, 2.4, .2), .5, -17, 2200, 3200) for x in kp[:6]], -23)
    g = bird(clip(201726), 380, 4200, 1.7, .05); r += there("gans", [hall(tidy(cap(pitch(part(g, a, a + 7.), z), 7., 2.), 1.4, 2.2), 1.6, -9, 1500, .08) for a, z in ((1., 1.), (7.5, .95), (13., 1.04))], -21)
    s = bird(clip(395629), 2200, 7800, 1.6, .05); sp = phrases(s, .3, -20, .4); print("swifts", [round(len(x) / SR, 1) for x in sp]); r += there("zwaluw", [outside(low(tidy(cap(x, 3.4, .5), .15, .4), 5200, 1), .8, -13, 3000, 5200) for x in ((sp * 3)[:2] + [pitch(z, .9) for z in (sp * 3)[:2]])], -26)
    ro = bird(clip(434024), 1500, 7000, 1.2, .06); rp = phrases(ro, .32, -24, .7); print("robin", len(rp)); r += there("roodborst", [outside(low(cap(x, 3.2, .3), 4800, 1), .8, -13, 2800, 4800) for x in rp[:5]], -24)
    ra = bird(clip(328846), 380, 5200, 1.6, .05); caws = phrases(ra, .5, -20, .5); one = phrases(ra, .07, -14, .12); print("raven", len(caws), len(one), [round(len(x) / SR, 1) for x in caws])
    cs = [low(pitch(x, .82), 2600, 1) for x in one[:6]]; call = lambda *ks: mix(*[(peak(cs[j % len(cs)]), i * q.uniform(.42, .62), -q.uniform(0, 4)) for i, j in enumerate(ks)])
    r += there("raaf", [hall(call(0, 1), 1.8, -9, 1500, .09), hall(call(2), 1.8, -9, 1500, .09), hall(call(3, 4, 5), 1.8, -9, 1500, .09), hall(call(1, 3), 1.8, -8, 1400, .09)], -22)
    na = high(raw("nachtegaal"), 900, 2); r += there("nachtegaal", [hall(low(pitch(tidy(cap(na, 4.4, .4), .01, .3), z), 5200, 1), 1.4, -11, 2600, .05) for z in (.92, .85, 1.)] + [hall(low(pitch(part(na, .1, 1.9, .01, .1), .88), 5200, 1), 1.4, -11, 2600, .05)], -24)
    d = trim(high(raw("duiker"), 300, 1), -34, -46); lo = pitch(d, .78); r += there("duiker", [hall(low(tidy(lo, .2, .7), 1800, 1), 3., -7, 1300, .3), hall(low(mix((tidy(cap(pitch(d, .7), 2.6, .8), .2, .6), 0, 0), (tidy(cap(pitch(d, .93), 2., .8), .2, .5), 2.3, -3)), 1800, 1), 3., -7, 1300, .3)], -23)
    a = trim(high(raw("dino_ver_1"), 300, 1), -34, -46); b = trim(high(raw("dino_ver_2"), 40, 1), -34, -46); moo = lambda z: mix((peak(low(pitch(a, z), 900, 2)), 0, -3), (peak(low(pitch(a, z * .5), 500, 2))[:int(len(a) / z)], 0, -5), (peak(low(noise(len(a) / SR / z, f"dm{z}"), 160, 2)) * env(len(a) / SR / z, (0, -40), (1., -8), (len(a) / SR / z, -40)), 0, -13))
    r += there("dino_ver", [hall(tidy(cap(moo(z), 7., 2.), .4, 1.4), 3., -7, 700, .3) for z in (.38, .33)] + [hall(low(pitch(b, z), 1100, 1), 2.6, -7, 800, .25) for z in (.8, .7)], -20)
    v = trim(high(raw("oervogel"), 400, 1), -30, -42); r += there("oervogel", [hall(low(pitch(v, z), 2400, 1), 2., -8, 1600, .12) for z in (.8, .7, .9)], -23)
    c = bird(clip(184477), 420, 5200, 1.5, .06); kb = [part(c, x, x + 3.2, .3, .9) for x in (1., 5.5, 10., 15.)]; r += there("koebel", [outside(low(x, 3400, 1), 1., -12, 2200, 3400) for x in kb], -25)
    mw = grains(low(high(clip(156223), 120, 1), 1900, 1), 9., "mw", 1.6, 4)[:int(8.5 * SR)]; r += there("maaier", [hall(tidy(mw, 2.4, 3.), 1., -12, 1200), hall(tidy(pitch(mw, .93), 2., 3.4), 1., -12, 1100)], -26)
    return r
@make
def sneeuw_wind():
    a = trim(high(raw("sneeuw_val_1"), 120, 1), -30, -40); whump = lambda s, f: (boom(f, f * .6, .2, .05), s, -9)
    r = there("sneeuw_val", [low(mix((tidy(low(pitch(a, z), 2600, 1), .1, .3), 0, 0), whump(.9 / z, 74 + 6 * i)), 2600, 1) for i, z in enumerate((.8, .95, 1.1))], -23)
    i = trim(high(raw("ijs_zing"), 200, 1), -30, -46); r += there("ijs_zing", [hall(low(pitch(i, z), 2200, 1), 3., -6, 1500, .2) for z in (.6, .48, .72)], -23)
    w = high(clip(118978), 420, 2); g = [part(w, t, t + 4.2, .03, 1.6) for t in (1.2, 6.4, 11.5, 16.4)]; return r + there("windgong", [outside(low(pitch(x, .84), 4200, 1), 1.2, -13, 2800, 4200) for x in g], -27)
@make
def eigen_plekken():
    "Castle, kart track, garden village, his own garden: these four could not be told apart with eyes shut."
    s = 28.; r = []
    f = high(clip(181936), 160, 1); a = high(clip(363169), 240, 1); on = onsets(a, .4, 10); hit = [peak(low(part(a, t - .004, t + .7, .002, .35), 3000, 1)) for t in on[1:9] if t + .8 < len(a) / SR]; print("anvil", len(hit), "flag", round(len(f) / SR, 1))
    n = int(s * SR); y = np.zeros(n); q = rng("smid"); t = 1.2
    while t < s - 1.6:                                                   # a smith somewhere inside the walls: three or four blows, a little pause, never the same
        for k in range(q.integers(3, 6)):
            z = pitch(hit[q.integers(len(hit))], .72 + .03 * q.random()) * lin(-3 * (k % 2) - 2 * q.random()); np.add.at(y, (int(t * SR) + np.arange(len(z))) % n, z); t += .46 + .05 * q.random()
        t += q.uniform(2.6, 5.4)
    far = hall(low(y, 2100, 1), 2.4, -5, 1300, .12)[:n + int(2.4 * SR)]; tail = far[n:].copy(); far = far[:n]; far[:len(tail)] += tail
    tower = peak(steady(210, 330, s, "kt", -3, 2)) * swell(s, .16, .8, "kt1", .01) + .6 * peak(steady(330, 470, s, "kt2", -3, 2)) * swell(s, .2, .9, "kt3", .005)
    r += bed("bed_kasteel", dull(.5 * peak(far) + .5 * peak(grains(low(f, 2600, 1), s, "kv", 2.2, 4)) * swell(s, .25, .6, "kv1", .08) + .42 * tower + .2 * peak(steady(120, 700, s, "kw", -4, 1)), 3000, 1), -21, hp=140)
    ka = high(raw("kart_ver"), 160, 1); b = np.zeros(n)
    for i in range(9):                                                   # three little engines that go round, each with its own lap
        z = tidy(low(pitch(ka, (.86, 1., 1.14)[i % 3] * (1 + .02 * q.random())), 1500, 1), .9, 1.6); np.add.at(b, (int(((i % 3) * 3.1 + (i // 3) * (9.1, 9.4, 8.9)[i % 3]) * SR) + np.arange(len(z))) % n, peak(z) * lin(-4 * q.random()))
    kids = grains(low(high(old("crowd_murmur"), 260, 1), 2600, 1), s, "kk", 2.6, 4)
    r += bed("bed_kart", dull(.6 * peak(b) + .34 * peak(kids) + .1 * peak(steady(160, 900, s, "kk2", -4, 1)), 2600, 1), -21, hp=170)
    g = grains(pitch(band(clip(207120), 1500, 6500, 1), .8), s, "tu", 3.2, 4); in_ = grains(low(high(clip(199336), 500, 1), 3600, 4), s, "tu2", 3., 4); hb = [low(high(clip(i), 110, 1), 1500, 1) for i in (103047, 117145)]; h = np.zeros(n); t = 1.
    while t < s - 1.:
        z = tidy(pitch(hb[q.integers(2)], q.uniform(.85, 1.05)), .5, .9); np.add.at(h, (int(t * SR) + np.arange(len(z))) % n, peak(z) * lin(-6 * q.random())); t += q.uniform(3.6, 7.)
    r += bed("bed_tuin", dull(.42 * peak(g) + .34 * peak(in_) + .34 * peak(h) + .1 * peak(steady(300, 2200, s, "tu3", -4, 1)), 4600, 1), -23, hp=160)
    w = grains(high(clip(156969), 300, 1), s, "do", 2.4, 4); sp = grains(low(high(clip(218844), 420, 1), 3600, 1), s, "do2", 1.2, 4); rest = grains(low(high(raw("stad_dag"), 260, 2), 1500, 1), s, "do3", 3.4, 3)
    return r + bed("bed_dorp", dull(.42 * peak(low(w, 2600, 1)) + .3 * peak(sp) + .22 * peak(g) * swell(s, .1, .7, "do4", .03) + .2 * peak(rest), 3400, 1), -23, hp=240)
@make
def haven_en_sneeuw():
    "The yachts with their ropes, and the winter village on its ice."
    s = 27.; n = int(s * SR); q = rng("jh"); r = []
    def ring(z, t, y, g): z = z * lin(g); np.add.at(y, (int(t * SR) + np.arange(len(z))) % n, z)
    m = [low(high(own(k), 500, 1), 3800, 1) for k in ("mast", "mast_2", "mast_3")]; y = np.zeros(n); wind = swell(s, .16, .6, "jh1", .1)
    for boat in range(7):                                                # seven masts, each with its own note and its own swing
        tune, t, step = q.uniform(.7, 1.25), q.uniform(0, 3), q.uniform(1.1, 2.4)
        while t < s: ring(pitch(m[boat % 3], tune), t, y, -4 - 2 * boat * .6 - 5 * q.random()) if q.random() < .55 * wind[int(t * SR) % n] else None; t += step * q.uniform(.7, 1.3)
    lap = grains(low(high(own("bed_oever"), 160, 1), 1900, 1), s, "jh2", 1.6, 4); wood = grains(low(high(clip(55041), 200, 1), 1700, 1), s, "jh3", 1.6, 2) * swell(s, .2, .9, "jh4", .01)
    r += bed("bed_jachthaven", dull(.42 * peak(y) + .5 * peak(lap) + .16 * peak(wood), 3600, 1), -22, hp=170)
    k = [low(high(own(f"schaats{i}"), 260, 1), 2600, 1) for i in ("", "_2", "_3", "_4")]; c = [low(high(own(f"kinderen_ver{i}"), 260, 1), 1500, 1) for i in ("", "_2", "_3")]; y = np.zeros(n); t = .4
    while t < s: ring(peak(pitch(k[q.integers(4)], q.uniform(.86, 1.12))), t, y, -3 - 9 * q.random()); t += q.uniform(.7, 1.9)
    t = 2.
    while t < s: ring(peak(pitch(c[q.integers(3)], q.uniform(.94, 1.06))), t, y, -6 - 5 * q.random()); t += q.uniform(4., 7.5)
    fire = grains(low(high(old("fire_crackle"), 300, 1), 2600, 1), s, "wd", 1.4, 4)
    return r + bed("bed_winterdorp", dull(.6 * peak(y) + .16 * peak(fire) + .14 * peak(steady(140, 800, s, "wd2", -4, 1)) * swell(s, .1, .4, "wd3", .2), 2800, 1), -23, hp=190)
