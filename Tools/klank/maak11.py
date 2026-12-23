# The 52 rides of the part "wagens": what they have instead of an engine, and a loop of every engine for the garage.
from maak10 import *
import motor as mo
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def engine_loop(name, rpm, s, rate=1.): return mo.layer(name, mo.ENGINES[name], rpm, True, s)[0]
def lap(x, n): return np.resize(x, n)                                             # a circle laid on again and again
def fit(x, s): n = int(s * SR); return resample(x, len(x), n)[:n] if abs(len(x) - n) < .03 * n else np.resize(x, n)
def whole(name, rpm, s):                                                          # an engine that goes round a whole number of times in exactly s seconds
    x = engine_loop(name, rpm, s); f = np.interp(np.linspace(0, len(x), int(s * SR), endpoint=False), np.arange(len(x) + 1), np.append(x, x[0])); return peak(f)
def beats(s, times, sounds, seed, vary=2., rate=.05):
    "Sounds at fixed moments of a circle, never twice alike."
    y = np.zeros(int(s * SR)); g = rng(seed); last = -1
    for t in times:
        i = g.integers(len(sounds)); i = (i + 1) % len(sounds) if i == last and len(sounds) > 1 else i; last = i
        ring(y, pitch(sounds[i], 1 + rate * g.uniform(-1, 1)), (t + g.normal(0, .004)) % s, -vary * g.random())
    return y
def rattle(s, count, lo, hi, seed, long=.012, spread=12):
    y = np.zeros(int(s * SR)); g = rng(seed)
    for t in g.uniform(0, s, count):
        f = np.exp(g.uniform(np.log(lo), np.log(hi))); u = np.arange(int(5 * long * SR)) / SR; ring(y, (np.sin(2 * np.pi * f * u) + .5 * np.sin(2 * np.pi * f * 1.63 * u)) * np.exp(-u / long), t, -spread * g.random())
    return y
@make
def wagen_rollen():
    "What rolls, glides and floats without an engine."
    r = []; s = 4.
    ro = grains(low(high(clip(243765), 170, 1), 4200, 1), s, "sk", .7, 6); ro2 = grains(low(high(clip(346380), 220, 1), 3600, 1), s, "sk2", .6, 5); grit = peak(steady(900, 3200, s, "sk3", -4, 1))
    r += give("wagen_skate_rol", dull(.6 * ro + .45 * ro2 + .16 * grit + .14 * peak(rattle(s, 26, 500, 1300, "sk4", .008)), 3600, 1), -21, circle=True)
    s = 6.; bub = grains(low(high(clip(139768), 180, 1), 2600, 1), s, "bb", 1.1, 4) if (WAV / "139768.wav").exists() else grains(low(old("bubbles"), 2600, 1), s, "bb", 1.1, 4)
    plons = [cap(low(pitch(own(k), .85), 2800, 1), .7, .4) for k in ("splash_small_2", "splash_small_3", "splash_small_5")]; foam = peak(steady(1500, 5200, s, "bb2", -3, 1)) * swell(s, .8, .3, "bb3", .3)
    r += give("wagen_bad_bubbel", dull(.55 * bub + .3 * peak(pops(s, 260, 380, 1500, "bb4", .022)) + .16 * foam + .3 * peak(beats(s, (.7, 2.9, 4.6), plons, "bb5", 5)), 3800, 1), -22, circle=True)
    s = 5.; ca = grains(low(high(clip(141462)[:int(3. * SR)], 250, 1), 3000, 1), s, "be", .35, 6); joint = [mix((knock(f, .05, f"bj{f}", 1500), 0, 0), (modes(.09, f * 3.1, IRON, .0008, f), .001, -13)) for f in (210, 240, 190, 265)]
    veer = [cap(low(high(own(k), 300, 1), 2600, 1), .35, .2) for k in ("houtkraak", "houtkraak_3", "houtkraak_5")]
    r += give("wagen_bed_rammel", dull(.42 * ca + .3 * peak(rattle(s, 120, 700, 2300, "be2", .007)) + .5 * peak(beats(s, np.arange(0, s, .3125) + np.tile((0, .07), 8), joint, "be3", 7)) + .2 * peak(beats(s, (.6, 1.9, 3.3, 4.4), veer, "be4", 5)), 3200, 1), -21, circle=True)
    hiss = grains(low(high(own("band_sneeuw"), 260, 1), 3800, 1), s, "sl", .8, 5); wood = [cap(low(high(own(k), 120, 1), 1100, 1), .4, .25) for k in ("houtkraak_2", "houtkraak_4", "houtkraak_6")]
    r += give("wagen_slee_glij", dull(.6 * hiss + .4 * peak(steady(700, 3400, s, "sl2", -5, 1)) * swell(s, .7, .25, "sl3", .4) + .22 * peak(steady(80, 300, s, "sl4", -5, 1)) + .14 * peak(beats(s, (1.1, 2.4, 4.2), wood, "sl5", 6)), 3000, 1), -23, circle=True)
    s = 4.; t = np.arange(int(s * SR)) / SR; ch = grains(low(high(clip(156192), 220, 1), 3800, 1), s, "fi", .5, 5); lk = [mix((modes(.03, f, ((1, 0, .02), (2.3, -6, .012)), .0004, f), 0, 0)) for f in (1650, 1780, 1720, 1600)]
    r += give("wagen_fiets_ketting", dull(.34 * peak(ch) + .5 * peak(beats(s, np.arange(0, s, s / 44), [low(z, 3400, 1) for z in lk], "fi2", 5, .04)) + .3 * peak(steady(250, 1500, s, "fi3", -4, 1)) * (1 + .25 * np.sin(2 * np.pi * 1.25 * t)) , 3400, 1), -24, circle=True)
    sk = high(clip(141462), 200, 1); on = [.32, .95, 1.4, 1.95]; st = [low(part(sk, a, a + .62, .08, .3), 2800, 1) for a in on]; s = 2.
    r += give("wagen_skeeler", dull(.9 * peak(beats(s, (.02, 1.02), [peak(z) for z in st[:3]], "ro", 1.)) + .16 * peak(steady(300, 1700, s, "ro2", -4, 1)), 3000, 1), -22, circle=True)
    s = 5.; ice = grains(low(high(own("schaats"), 300, 1), 3600, 1), s, "bo", .3, 6); rum = peak(steady(60, 420, s, "bo2", -4, 1)) * swell(s, 2., .35, "bo3", .4)
    r += give("wagen_bobslee", dull(.55 * rum + .45 * peak(steady(600, 3000, s, "bo4", -4, 1)) * swell(s, 1.4, .3, "bo5", .4) + .2 * ice + .22 * peak(rattle(s, 90, 240, 900, "bo6", .012)), 3000, 1), -20, circle=True)
    return r
@make
def wagen_wind_en_water():
    r = []; s = 6.; t = np.arange(int(s * SR)) / SR
    cl = [cap(low(high(own(k), 160, 1), 2200, 1), .5, .3) for k in ("vlag", "vlag_2", "vlag_3", "vlag_4")]; flut = grains(low(high(clip(78966), 120, 1), 1800, 1), s, "ta", .5, 6)
    gl = np.zeros(int(s * SR)); g = rng("glim")
    for i in range(22): ring(gl, modes(1.2, note(int(g.choice((12, 16, 19, 23, 24, 26, 28)))), GLASS, .012, i), g.uniform(0, s), -12 * g.random())
    wind_ = peak(steady(220, 1300, s, "ta2", -4, 1)) * swell(s, .5, .4, "ta3", .25)
    r += give("wagen_tapijt_suis", dull(.55 * wind_ + .32 * flut * (1 + .5 * np.sin(2 * np.pi * 2.5 * t)) + .16 * peak(beats(s, np.arange(0, s, .4), cl, "ta4", 8)) + .10 * peak(gl), 3600, 1), -23, circle=True)
    rope = [cap(low(high(own(k), 150, 1), 1500, 1), .5, .3) for k in ("houtkraak", "houtkraak_2", "houtkraak_5")]; ze = own("zeil")
    r += give("wagen_zeil_wapper", dull(.5 * grains(low(high(ze, 90, 1), 2600, 1), s, "zw", 1.2, 5) + .34 * peak(steady(180, 1500, s, "zw2", -4, 1)) * swell(s, .5, .5, "zw3", .2) + .2 * peak(beats(s, (.4, 1.3, 2.7, 3.1, 4.6, 5.2), cl, "zw4", 6)) + .2 * peak(beats(s, (1.7, 3.8, 5.6), rope, "zw5", 4)), 3200, 1), -22, circle=True)
    r += give("wagen_zweef", dull(.7 * peak(steady(240, 1100, s, "gl", -5, 1)) * swell(s, .4, .35, "gl2", .35) + .26 * peak(steady(1100, 3000, s, "gl3", -4, 1)) * swell(s, .6, .4, "gl4", .25) + .1 * peak(steady(610, 660, s, "gl5", 0, 2)) * swell(s, .3, 1., "gl6", 0.), 3000, 1), -26, circle=True)
    tube = peak(steady(70, 420, s, "su", -4, 1)) * swell(s, .5, .3, "su2", .4); curl = grains(low(high(own("golf_rots"), 260, 1), 2800, 1), s, "su3", 1.2, 5); hol = lambda x: bell(bell(x, 300, 6, .8), 760, 4, .6)
    r += give("wagen_surf_golf", dull(hol(.6 * tube + .5 * curl + .3 * peak(steady(900, 4200, s, "su4", -4, 1)) * swell(s, 1., .3, "su5", .4)) + .1 * peak(pops(s, 90, 500, 1600, "su6", .02)), 3400, 1), -20, circle=True)
    w = {i: high(clip(i), 200, 1) for i in (316568, 316570, 316571, 316574, 316575) if (WAV / f"{i}.wav").exists()}; stroke = [tidy(low(cap(x, 1.2, .5), 3200, 1), .03, .4) for x in w.values()]; s = 4.
    drip = [cap(own(k), .5, .3) for k in ("druppel", "druppel_4", "druppel_6")]; lapw = grains(low(high(own("bed_oever"), 220, 1), 2400, 1), s, "pe", 1., 4)
    r += give("wagen_peddel", dull(.8 * peak(beats(s, (.05, 1.05, 2.05, 3.05), stroke, "pe2", 3)) + .2 * lapw + .14 * peak(beats(s, (.9, 1.2, 1.95, 2.8, 3.1, 3.9), drip, "pe3", 8)), 3200, 1), -22, circle=True)
    wiel = [tidy(low(high(pitch(cap(own(k), .4, .25), .8), 160, 1), 2400, 1), .01, .2) for k in ("splash_small_2", "splash_small_3", "splash_small_4", "splash_small_5", "splash_small_6")]; ped = [mix((knock(f, .06, f"zp{f}", 1200), 0, 0)) for f in (180, 205)]
    r += give("wagen_zwaan_trap", dull(.55 * peak(beats(s, np.arange(0, s, .25), wiel, "zt", 6)) + .3 * grains(low(high(own("boeg"), 160, 1), 2200, 1), s, "zt2", .7, 5) + .25 * peak(beats(s, np.arange(0, s, .5), ped, "zt3", 3)) + .1 * peak(beats(s, (.8, 2.8), rope, "zt4", 3)), 3000, 1), -22, circle=True)
    oar = np.zeros(int(s * SR)); g = rng("viking")
    for t0 in (0., 2.):                                                           # twenty oars go in at almost the same moment, pull, and come out dripping
        for i in range(9): ring(oar, pitch(stroke[g.integers(len(stroke))], g.uniform(.62, .84)), t0 + .1 + abs(g.normal(0, .045)), -8 * g.random())
        for i in range(5): ring(oar, pitch(rope[g.integers(3)], g.uniform(.7, .95)), t0 + .12 + g.uniform(0, .5), -10 - 8 * g.random())
        for i in range(8): ring(oar, drip[g.integers(3)], t0 + 1.25 + g.uniform(0, .6), -20 - 10 * g.random())
        ring(oar, knock(120, .09, f"vk{t0}", 800), t0 + .08, -9); ring(oar, knock(105, .09, f"vl{t0}", 800), t0 + 1.2, -13)
    return r + give("wagen_viking_riem", dull(.85 * peak(oar) + .2 * lapw, 2600, 1), -21, circle=True)
@make
def wagen_motoren():
    "Every engine as one circle, from the same machines he hears on the way."
    r = []; m = lambda key, x, lufs=-20: give(key, dull(x, 5200, 1), lufs, circle=True)
    r += m("wagen_motor", whole("twin", 2100, 4.)); r += m("wagen_dragster", whole("drag", 2800, 4.)); r += m("wagen_tuktuk", whole("brommer", 2500, 4.)); r += m("wagen_busje", whole("kever", 1900, 4.))
    s = 4.; tr = grains(low(high(own("band_sneeuw"), 200, 1), 2600, 1), s, "ss", .5, 5); r += m("wagen_sneeuwscooter", .8 * whole("tweetakt", 3400, s) + .3 * tr + .16 * peak(rattle(s, 100, 260, 900, "ss2", .01)))
    s = 5.; big = [knock(f, .1, f"mt{f}", 700) for f in (78, 88, 70)]; r += m("wagen_mijntruck", .85 * whole("reus", 900, s) + .1 * peak(steady(1900, 2100, s, "mt", 0, 2)) + .12 * peak(beats(s, (.5, 1.7, 2.6, 4.1), big, "mt2", 4)))
    t = np.arange(int(s * SR)) / SR; reel = [low(high(own(k), 250, 1), 2600, 1) for k in ("ritsel", "ritsel_2", "ritsel_3", "ritsel_4")]
    r += m("wagen_maaidorser", .6 * whole("vracht", 1300, s) + .34 * peak(steady(300, 2200, s, "md", -4, 1)) * (1 + .35 * np.sin(2 * np.pi * 9 * t)) + .3 * peak(beats(s, np.arange(0, s, .3125), [cap(z, .35, .2) for z in reel], "md2", 6)) + .2 * peak(rattle(s, 130, 400, 1500, "md3", .009)))
    link = [mix((modes(.1, f, IRON, .001, f), 0, -8), (knock(f / 4, .06, f"pb{f}", 900), 0, 0)) for f in (520, 610, 570)]
    r += m("wagen_pistenbully", .7 * whole("vracht", 1150, s) + .3 * peak(beats(s, np.arange(0, s, .125), link, "pb", 6)) + .22 * grains(low(high(own("band_sneeuw"), 200, 1), 2400, 1), s, "pb2", .6, 5))
    r += m("wagen_sleepboot", .9 * whole("sleep", 312, s) + .2 * grains(low(high(own("boeg"), 120, 1), 1500, 1), s, "tb", .9, 4))
    s = 4.; a = whole("cross", 3000, s); f = np.fft.rfftfreq(len(a), 1 / SR); hol = np.fft.irfft(np.fft.rfft(a) * (1 + .8 * np.exp(-2j * np.pi * f * .0046) + .4 * np.exp(-2j * np.pi * f * .0092)), len(a))
    t = np.arange(int(s * SR)) / SR; r += m("wagen_monowiel", .85 * peak(hol) * (1 + .12 * np.sin(2 * np.pi * 2.5 * t)) + .12 * peak(steady(300, 1600, s, "mw", -4, 1)))
    r += m("wagen_step_zoem", whole("elektrisch", 1500, s), -24)
    r += m("wagen_drone", whole("drone", 2900, s)); r += m("wagen_jetpack", .75 * whole("straal", 6200, s) + .3 * peak(steady(70, 420, s, "jp", -4, 1)) * swell(s, 3., .3, "jp2", .4) + .12 * peak(steady(1200, 4200, s, "jp3", -4, 1)))
    r += m("wagen_vleugelboot", .7 * whole("jetski", 3600, s) + .3 * grains(low(high(own("boeg"), 400, 1), 4200, 1), s, "vb", .5, 5)); r += m("wagen_moerasboot", .85 * whole("prop", 1750, s) + .16 * grains(low(high(own("boeg"), 300, 1), 3200, 1), s, "mb", .6, 5))
    s = 5.; r += m("wagen_stermotor", .9 * whole("ster", 1150, s) + .16 * peak(steady(300, 1800, s, "dd", -4, 1)) * swell(s, .6, .4, "dd2", .3))
    fan = lap(whole("drone", 3300, s), int(s * SR)); skirt = peak(steady(500, 3600, s, "hc", -4, 1)) * swell(s, 2.4, .28, "hc2", .4); r += m("wagen_hover", .5 * fan + .45 * grains(low(high(clip(235362), 90, 1), 2600, 1), s, "hc3", .8, 5) + .3 * skirt + .22 * peak(steady(60, 240, s, "hc4", -4, 1)))
    s = 6.; t = np.arange(int(s * SR)) / SR; pr = sum(np.cos(2 * np.pi * h * 9 * t) / h ** 1.1 for h in range(1, 14)); wash = peak(steady(140, 900, s, "ls", -4, 1)) * np.clip(.55 + .45 * np.cos(2 * np.pi * 9 * t), .1, 1); hum = sum(lin(d) * np.sin(2 * np.pi * h * t) for h, d in ((58, 0), (116, -4), (174, -9), (232, -14), (59, -2)))
    r += give("wagen_luchtschip", dull(.4 * wash + .3 * peak(low(pr, 700, 1)) + .4 * peak(hum) + .12 * peak(steady(300, 1300, s, "ls2", -4, 1)), 1800, 1), -24, circle=True)
    s = 4.; t = np.arange(int(s * SR)) / SR; v = lambda f_, n, d, p=0.: np.sin(2 * np.pi * f_ * t + d * np.sin(2 * np.pi * n * t / s + p))      # a chord that turns round itself; whole turns only
    q = lambda k: round(note(k) * s) / s; y = v(q(-12), 6, 1.6) + .8 * v(q(-5), 7, 2.1, 1.) + .6 * v(q(0), 5, 2.6, 2.) + .3 * v(q(4), 9, 1.8, .5) + .12 * v(q(12), 11, 2.4, 1.4); trem = 1 + .22 * np.sin(2 * np.pi * 26 * t / s) * np.sin(2 * np.pi * t / s)
    r += give("wagen_ufo_zoem", dull(.9 * peak(y * trem) + .1 * peak(steady(300, 1500, s, "uf", -4, 1)), 2600, 1), -23, circle=True)
    s = 3.; t = np.arange(int(s * SR)) / SR; y = np.zeros(int(s * SR)); g = rng("straal")
    for i in range(36): u = np.arange(int(.5 * SR)) / SR; f0 = note(int(g.choice((0, 4, 7, 11, 12, 16)))); ring(y, np.sin(2 * np.pi * (f0 * u + f0 * .22 * u * u)) * np.sin(np.pi * u / .5) ** 1.5, i * s / 36, -7 * g.random())
    return r + give("wagen_ufo_straal", dull(.7 * peak(y) + .35 * peak(v(round(note(-12) * s) / s, 24, 1.2)) + .1 * peak(steady(1500, 4000, s, "st", -4, 1)), 3400, 1), -22, circle=True)
@make
def wagen_stoom():
    r = []; s = 4.; pf = [cap(low(high(own(k), 90, 1), 2800, 1), .42, .26) for k in ("spoor_puf", "spoor_puf_2", "spoor_puf_3", "spoor_puf_4")]; rod = [mix((knock(f, .05, f"sr{f}", 1500), 0, 0), (modes(.08, f * 5, IRON, .001, f), 0, -12)) for f in (150, 170)]
    y = beats(s, np.arange(0, s, .25), pf, "st", 2.5, .03); y = y + 0; acc = np.tile(np.concatenate([np.full(int(.25 * SR), v) for v in (1., .72, .86, .7)]), 4)[:len(y)]
    r += give("wagen_stoomtrein", dull(.85 * peak(y * low(acc, 40, 1)) + .3 * peak(beats(s, np.arange(.12, s, .5), rod, "st2", 3)) + .12 * peak(steady(500, 2600, s, "st3", -4, 1)), 3400, 1), -21, circle=True)
    def pipe(f_, sec, seed): t = T(sec); e = env(sec, (0, -45), (.05, 0), (sec - .16, -1.5), (sec, -48)); w = 1 + .004 * slow(sec, 5., seed)[:len(t)] - .05 * np.exp(-t / .03); ph = 2 * np.pi * np.cumsum(f_ * w) / SR; return (np.sin(ph) + .34 * np.sin(2 * ph) + .13 * np.sin(3 * ph)) * e + .16 * band(noise(sec, seed), f_ * .8, f_ * 3, 1) * e
    toot = lambda a, b, d: hall(low(mix((pipe(a, .34, f"fa{a}"), 0, -2), (pipe(a * 1.26, .34, f"fb{a}"), 0, -6), (pipe(b, d, f"fc{b}"), .4, 0), (pipe(b * 1.26, d, f"fd{b}"), .4, -5)), 3600, 1), 1.1, -13, 2600)
    r += give("wagen_stoomfluitje", [toot(784., 988., .75), toot(784., 1047., .62), toot(740., 932., .9)], -20)
    hb = lambda f_, d, seed: reed(d, f_, 16, -6., 1500, seed, .05, .12, .03, .002)
    chord = lambda a, d: mix((hb(a, d, "ra"), 0, 0), (hb(a * 1.26, d - .1, "rb"), .09, -1), (hb(a * 1.498, d - .2, "rc"), .18, -1))
    r += give("wagen_roadtrain_hoorn", [hall(low(chord(207.65, 1.5), 2200, 1), 1.3, -13, 1800), hall(low(mix((chord(207.65, .55), 0, -1), (chord(207.65, 1.1), .62, 0)), 2200, 1), 1.3, -13, 1800)], -18)
    b = [cap(own(k), 1., .5) for k in ("fietsbel", "fietsbel_2", "fietsbel_3")]
    def trring(f_, n, seed): g = rng(seed); one = [modes(.75, f_ * k, ((1, 0, .8), (2.76, -9, .45), (5.4, -17, .2)), .0009, f"{seed}{k}") for k in (1., 1.012)]; return mix(*[(one[i % 2], i * .058 + g.uniform(0, .006), -1.2 * (n - i) * .3 - 2 * g.random()) for i in range(n)])
    return r + give("wagen_fiets_bel", [near(low(mix((trring(f_, 4, f"tr{f_}"), 0, 0), (trring(f_, 5, f"ts{f_}"), .36, -1)), 5200, 1), .4, -18) for f_ in (1240, 1310, 1180)], -21)
@make
def wagen_grapjes():
    r = []; d = [bow_(cap(low(high(old("duck_quack"), 180, 1), 2600, 1), .5, .2), a, b) for a, b in ((.52, .44), (.6, .46), (.5, .56))]; rub = high(clip(240015), 500, 2); q = part(rub, .15, .62, .02, .12)
    r += give("wagen_badeend_kwaak", [near(mix((peak(x), 0, 0), (low(bow_(q, a, b), 1900, 1) / (np.abs(q).max() + 1e-9), .01, -4), (boom(92, 58, .4, .1), 0, -7)), .5, -15) for x, a, b in zip(d, (.34, .3, .38), (.24, .4, .27))], -19)
    def corn(seed, n):                                                            # one, then two, then all of them
        g = rng(seed); y = []
        for u in np.sort(g.random(n)): f_ = g.uniform(340, 900); at = 2.7 * u ** .45; y.append((mix((boom(f_ * 1.5, f_, .06, .013), 0, 0), (peak(band(noise(.03, f"{seed}{u}"), 700, 3200, 1) * np.exp(-T(.03) / .005)), 0, -8)), at, -10 * g.random()))
        return near(low(mix(*y), 3800, 1), .3, -16)
    r += give("wagen_popcorn", [corn("pc1", 110), corn("pc2", 130)], -21)
    zool = low(high(raw("band_piep"), 700, 2), 2600, 1) if True else 0
    r += give("wagen_stampvoet", [near(mix((boom(a, a * .5, .5, .13), 0, 0), (peak(low(noise(.16, f"sv{a}"), 420, 2) * np.exp(-T(.16) / .04)), 0, -5), (peak(low(high(cap(own("stap_zacht"), .3, .15), 100, 1), 1400, 1)), .01, -9), (peak(bow_(part(zool, p, p + .22, .03, .1), .6, .8)), .2, -19)), .5, -16) for a, p in ((78, .1), (72, .5), (84, .9), (68, 1.3))], -20)
    def boing_(f_, seed): s_ = .75; t = T(s_); w = f_ * (1 + .9 * np.exp(-t / .035) + .16 * np.sin(2 * np.pi * 11 * t) * np.exp(-t / .22)); ph = 2 * np.pi * np.cumsum(w) / SR; return mix(((np.sin(ph) + .3 * np.sin(2.1 * ph) + .12 * np.sin(3.3 * ph)) * np.exp(-t / .2) * np.minimum(1, t / .003), 0, 0), (peak(low(noise(.08, seed), 900, 2) * np.exp(-T(.08) / .015)), 0, -10))
    r += give("wagen_skippy", [near(low(boing_(f_, f"sb{f_}"), 2400, 1), .4, -17) for f_ in (150, 165, 140, 178)], -20)
    hk = high(clip(115357), 220, 2); ph = phrases(hk, .2, -20, .2); print("husky", [round(len(z) / SR, 2) for z in ph]); dogs = [cap(high(old("dog_bark") if k == "dog_bark" else own(k), 200, 1), .4, .15) for k in ("dog_bark", "dog_bark_2", "dog_bark_3", "dog_bark_4")]
    longs = sorted(ph, key=len)[-3:]; shorts = sorted(ph, key=len)[:3]
    def pack(seed):
        g = rng(seed); y = [(low(pitch(dogs[g.integers(4)] if g.random() < .5 else cap(shorts[g.integers(len(shorts))], .5, .2), g.uniform(.95, 1.35)), 3000, 1), t_, -4 - 6 * g.random()) for t_ in np.sort(g.uniform(0, .95, 8))]
        y += [(low(pitch(cap(z, 1.5, .7), v), 2600, 1), .85 + .07 * i, -3 * i) for i, (z, v) in enumerate(zip(longs, g.uniform(.92, 1.2, 3)))]; return near(mix(*[(peak(a), b, c) for a, b, c in y]), .8, -15)
    r += give("wagen_husky", [pack("hu1"), pack("hu2"), pack("hu3")], -20)
    def hoo(seed, f0=118.):                                                       # eight men who shout "hoo!" together: the vowel in the throat, no word
        g = rng(seed); y = 0; s_ = .62; t = T(s_); f = np.fft.rfftfreq(len(t), 1 / SR)
        for i in range(8):
            w = f0 * 2 ** (g.normal(0, .9) / 12) * (1 + .1 * np.exp(-t / .05) - .1 * (t / s_) ** 2 + .006 * slow(s_, 6., f"{seed}{i}")[:len(t)]); p_ = np.cumsum(w) / SR + g.random(); src = 2 * (p_ % 1.) - 1 + .15 * g.standard_normal(len(t))
            H = sum(a / (1 + 1j * 5 * (f / c - c / np.maximum(f, 1))) for c, a in ((340 * g.uniform(.94, 1.06), 1.), (820 * g.uniform(.94, 1.06), .4), (2300, .05))); y = y + np.roll(np.fft.irfft(np.fft.rfft(src) * H, len(t)), int(g.uniform(0, .02) * SR))
        return peak(y) * env(s_, (0, -40), (.05, 0), (.3, -3), (s_, -45))
    drum = lambda f_: mix((boom(f_ * 1.5, f_, .9, .26), 0, 0), (peak(low(noise(.1, f"dr{f_}"), 700, 2) * np.exp(-T(.1) / .02)), 0, -9), (modes(.5, f_ * 2.3, WOOD, .002, "dr"), 0, -14))
    return r + give("wagen_viking_trommel", [hall(low(mix((drum(f_), 0, 0), (hoo(f"ho{f_}"), .13, -7)), 1900, 1), 1., -15, 1400) for f_ in (62, 66, 58)], -19)
