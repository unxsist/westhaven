# For the part "dieren" (what he rides on and what lives in the wood) and samen (hide and seek, tag, races together).
from maak9 import *
from geluid import shape
import vragen
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def give(key, sounds, lufs, top=-2., circle=False):
    "Into the game at full width, and for who needs it at 24 kHz."
    r = []
    for i, s in enumerate(sounds if isinstance(sounds, list) else [sounds]):
        k = key + (f"_{i + 1}" if i else ""); r.append(save(k, s, lufs, top, circle=circle)); save(k, s, lufs, top, sr=24000, where=vragen.GIVE, circle=circle)
    return r
def near(x, s=.35, wet=-19): return hall(x, s, wet, 2600, .008)             # close by, in the open: hardly a room
def breath(s, a, b, seed, up=.4): return peak(band(noise(s, seed), a, b, 1) * env(s, (0, -40), (s * up, 0), (s * .75, -9), (s, -45)))
def flutter(x, hz, how, seed): q = np.resize(slow(len(x) / SR + .01, 3., seed), len(x)); ph = 2 * np.pi * np.cumsum(hz * (1 + .12 * q)) / SR; return x * (1 - how * (.5 + .5 * np.cos(ph)))
def purr(s, f0, seed, form=((95, 1.), (190, .8), (330, .5), (560, .3)), rough=.18, q=2.2):
    "A very big throat that purrs: a slow row of soft pulses through a deep chest."
    y = np.zeros(int(s * SR)); g = rng(seed); t = .0; w = slow(s, .7, seed + "w")
    while t < s - .03:
        i = int(t * SR); y[i] += 1 + rough * g.standard_normal(); y[min(len(y) - 1, i + g.integers(20, 160))] -= .55; t += (1 + .05 * g.standard_normal()) / (f0 * (1 + .1 * w[min(i, len(w) - 1)]))
    f = np.fft.rfftfreq(len(y), 1 / SR); Y = np.fft.rfft(y); H = sum(a / (1 + 1j * q * (f / c - c / np.maximum(f, 1))) for c, a in form); return peak(np.fft.irfft(Y * H, len(y)))
@make
def dier_groot():
    "Horse, elephant, bear, llama."
    r = []; h = high(clip(149024), 260, 2); w = part(h, 3.32, 5.35, .02, .16); h2 = high(clip(347036), 700, 2); w2 = clean(h2, quiet_of(h2), 1.8, .05); w2 = part(w2, 1.25, 3.5, .03, .2)
    r += give("dier_paard_hinnik", [near(low(pitch(w, v), 3600, 1)) for v in (.86, .8, .92)] + [near(low(pitch(w2, .8), 3000, 1))], -19)
    b = high(clip(275388), 150, 1); blow = lambda a, z, v, hz: near(flutter(low(pitch(part(b, a, z, .06, .3), v), 2600, 1), hz, .55, f"bl{a}"), .3)
    r += give("dier_paard_snuif", [blow(.52, 1.18, .82, 21), blow(1.2, 1.95, .78, 18), blow(1.92, 2.62, .86, 24)], -22)
    x = high(clip(345656), 300, 1); on = [t for t in onsets(x, .16, 8) if t > .6 and (x[int(t * SR):int((t + .06) * SR)] ** 2).mean() > 0]; e = [(np.abs(x[int(t * SR):int((t + .05) * SR)]).max(), t) for t in on]; best = [t for _, t in sorted(e, reverse=True)[2:26]]
    cl = [low(pitch(part(x, t - .003, t + .2, .001, .1), v), 3300, 1) for t, v in zip(best[::4], (.84, .9, .8, .95, .87, .92))]
    r += give("dier_hoef_steen", [near(mix((peak(c), 0, 0), (knock(f, .06, f"hs{f}", 1500), 0, -5), (boom(118, 74, .16, .035), .001, -9)), .4, -17) for c, f in zip(cl, (420, 455, 395, 470, 430, 448))], -24)
    g = [own(k) for k in ("stap_gras", "stap_gras_2", "stap_gras_3", "stap_gras_4", "stap_gras_5")]
    r += give("dier_hoef_zand", [mix((boom(f, f * .55, .24, .055), 0, 0), (peak(low(noise(.09, f"hz{f}"), 520, 2) * np.exp(-T(.09) / .02)), 0, -5), (peak(low(pitch(c, .72), 1800, 1))[:int(.26 * SR)], .004, -10)) for c, f in zip(g, (112, 104, 120, 98, 108))], -24)
    el = [high(own(k), 170, 1) for k in ("elephant", "elephant_2", "elephant_3")]; tuba = high(clip(350421), 150, 1)      # a real one, rounder, and it goes up at the end: glad to see you
    def trump(i, a, b, s): z = part(el[i], 0, s, .03, .35); z = bow_(z, a, b); return z
    r += give("dier_olifant", [hall(low(mix((peak(trump(i, a, b, s)), 0, 0), (peak(low(bow_(tuba, a * .9, b * .9), 900, 1)), .02, -13)), 2300, 1), 1., -14, 1800, .03) for i, a, b, s in ((0, .72, .98, 1.5), (1, .7, .9, 1.7), (2, .8, 1.02, 1.5))], -19)
    ru = lambda s, f, k: mix((np.tanh(1.6 * purr(s, f, k, ((62, 1.), (120, .9), (210, .6), (360, .32)), .12)) * env(s, (0, -40), (.35, 0), (s - .8, -3), (s, -45)), 0, 0), (breath(s * .8, 140, 700, k + "b", .5), .1, -17))
    r += give("dier_olifant_brom", [ru(2.2, 23, "ob1"), ru(1.9, 27, "ob2"), ru(2.5, 21, "ob3")], -21)
    wh = high(own("water_hose"), 160, 1); sp = grains(low(high(own("bed_oever"), 300, 1), 2600, 1), 4., "os", .8, 4)
    r += give("dier_olifant_spuit", dull(.8 * grains(low(wh, 3400, 1), 4., "os2", .9, 5) + .5 * sp + .25 * peak(steady(120, 700, 4., "os3", -4, 1)), 3000, 1), -22, circle=True)
    be = raw("beer_brom"); bz = lambda a, z, v0, v1: near(low(bow_(part(be, a, z, .22, .55), v0, v1), 1100, 1), .4)
    r += give("dier_beer", [bz(.05, 1.75, .92, .8), bz(1., 2.75, .8, .92), bz(.4, 1.6, .74, .7)], -20)
    la = high(raw("lama_hum"), 180, 1); hum = lambda a, z, v0, v1: near(low(bow_(part(la, a, z, .07, .22), v0, v1), 1900, 1), .35)
    r += give("dier_lama", [hum(.3, 1., .74, 1.14), hum(1.06, 1.62, .66, 1.05), mix((hum(1.06, 1.4, .8, .74), 0, -3), (hum(.45, 1., .72, 1.2), .42, 0))], -21)
    ln = high(raw("lama_nee"), 200, 1); a_, b_ = part(ln, .56, 1.12, .01, .1), part(ln, 0, .3, .01, .08)
    r += give("dier_lama_nee", [near(mix((low(pitch(b_, .62), 2200, 1), 0, -7), (flutter(low(pitch(a_, v), 2600, 1), hz, .6, f"ln{v}"), at, 0)), .3) for v, hz, at in ((.8, 19, .3), (.72, 16, .34), (.88, 23, .22))], -22)
    return r
@make
def dier_draak():
    "The dragon, the runner, the turtle, the manta."
    r = []; d = high(raw("draakje"), 50, 1); q = rng("dr")
    def laugh(x, at, n):                                                     # the end of it shakes: he, he, he
        t = np.arange(len(x)) / SR; e = np.ones(len(x)); m = t > at; e[m] = .12 + .88 * np.clip(np.sin(np.pi * ((t[m] - at) * n % 1.)), 0, 1) ** .8 * np.exp(-(t[m] - at) * .8); return x * low(e, 60, 1)
    ro = lambda a, z, v0, v1, n: hall(low(laugh(bow_(part(d, a, z, .15, .3), v0, v1), (z - a) * .62, n), 1900, 1), .8, -15, 1300, .02)
    r += give("dier_draak", [ro(.1, 2.6, 1., 1.25, 5.5), ro(.5, 2.8, 1.1, 1.35, 6.2), ro(0., 2.2, .92, 1.2, 5.)], -20)
    f = [own(k) for k in ("vuur_woesj", "vuur_woesj_2", "vuur_woesj_3")]; m = [own(k) for k in ("magic_sparkle", "magic_sparkle_2", "magic_sparkle_3")]
    r += give("dier_draak_vuur", [hall(mix((peak(low(pitch(cap(x, 1.4, .7), 1.12), 1500, 1)), 0, 0), (peak(low(high(cap(s, 1.2, .8), 900, 1), 4200, 1)), .22, -17), (peak(pops(1., 14, 500, 1300, f"df{i}", .012, 1.2)) * env(1., (0, -20), (.3, 0), (1., -30)), .25, -19)), .6, -18, 1700) for i, (x, s) in enumerate(zip(f, m))], -21)
    s = 6.; e = np.zeros(int(s * SR)); t = np.arange(len(e)) / SR                 # in and out, twice in the circle
    ph = (t / 3.) % 1.; inn = np.clip(np.sin(np.pi * ph / .46), 0, 1) * (ph < .46); out = np.clip(np.sin(np.pi * (ph - .5) / .46), 0, 1) * (ph > .5) * (ph < .96)
    p1 = purr(s, 25, "sp1", ((80, 1.), (170, .9), (300, .55), (520, .25))); p2 = purr(s, 21, "sp2", ((70, 1.), (140, .8), (260, .4))); cat = grains(low(high(clip(155651), 60, 1), 1200, 1), s, "spc", .9, 5)
    r += give("dier_draak_spin", dull(p1 * inn ** .7 + 1.1 * p2 * out ** .7 + .22 * peak(pitch(cat, 1.)) * (inn + out) ** .7 + .12 * peak(steady(200, 900, s, "sp3", -4, 1)) * inn, 1500, 1), -23, circle=True)
    fl = high(clip(164475), 60, 1); ft = onsets(fl, .12, 6)
    def beat(k, v, s_): return mix((peak(band(noise(s_, f"vl{k}"), 70 * v, 420 * v, 1) * env(s_, (0, -30), (s_ * .32, 0), (s_ * .5, -5), (s_, -40))), 0, 0), (boom(74 * v, 40 * v, .3, .07), s_ * .22, -8), (peak(low(high(cap(part(fl, .05 + ft[k % max(1, len(ft))], .5 + ft[k % max(1, len(ft))]), .3, .2), 150, 1), 1500, 1)), s_ * .2, -12))
    r += give("dier_vleugel", [beat(k, v, s_) for k, v, s_ in ((0, 1., .66), (1, 1.12, .6), (2, .9, .72), (3, 1.05, .62))], -23)
    def runner(f, n, seed):                                                      # a rolling call that climbs, and a click of the tongue
        s_ = .72; t = T(s_); g = rng(seed); lf = 27.; car = f * (1 + .16 * t / s_ + .1 * np.sin(2 * np.pi * lf * t)); ph = 2 * np.pi * np.cumsum(car) / SR; am = .35 + .65 * np.clip(np.sin(2 * np.pi * lf * t - 1), 0, 1)
        y = (np.sin(ph) + .45 * np.sin(2 * ph + .4) + .2 * np.sin(3 * ph)) * am * env(s_, (0, -30), (.06, 0), (.5, -2), (s_, -30)); y = y + .12 * band(noise(s_, seed), 500, 1800, 1) * am * env(s_, (0, -30), (.1, 0), (s_, -30))
        ck = lambda h: peak(modes(.09, h, ((1, 0, .03), (1.7, -8, .02)), .0006, seed)); return mix((peak(y), 0, 0), (ck(1150), s_ + .05, -5), *([(ck(1020), s_ + .19, -8)] if n > 1 else []))
    r += give("dier_renner", [near(low(runner(f, n, f"rn{f}"), 2400, 1), .5, -16) for f, n in ((560, 1), (505, 2), (610, 1), (470, 2))], -21)
    b = high(clip(275388), 90, 1); sigh = lambda a, z, v, k: mix((low(pitch(part(b, a, z, .12, .45), v), 900, 1), 0, 0), (purr(1.3, 19, k, ((90, 1.), (210, .6)), .2) * env(1.3, (0, -40), (.4, 0), (1.3, -40)), .1, -11))
    r += give("dier_schildpad", [near(sigh(.52, 1.2, .46, "ts1")), near(sigh(1.2, 1.96, .52, "ts2")), near(sigh(1.92, 2.66, .43, "ts3"))], -23)
    def flute(n0, n1, s_, seed): t = T(s_); f_ = np.interp(t, (0, .3 * s_, .7 * s_, s_), (n0, n0, n1, n1 * .97)) * (1 + .007 * np.sin(2 * np.pi * 4.6 * t) * np.minimum(1, t)); p_ = 2 * np.pi * np.cumsum(f_) / SR; return (np.sin(p_) + .22 * np.sin(2 * p_) + .08 * np.sin(3 * p_)) * env(s_, (0, -45), (.28, 0), (s_ - .7, -3), (s_, -45)) + .05 * band(noise(s_, seed), n0 * .9, n0 * 2.2, 1) * env(s_, (0, -30), (.2, 0), (s_, -45))
    return r + give("dier_manta", [hall(low(mix((flute(a, b_, 1.9, f"mf{a}"), 0, 0), (pops(1.4, 5, 260, 700, f"mg{a}", .04, 1.4), .3, -24)), 950, 1), 3., -7, 800, .06) for a, b_ in ((220., 294.), (262., 220.), (196., 262.))], -22)
@make
def dier_wild():
    r = []; far_ = lambda x, s=1.8, wet=-7, dark=1700: hall(x, s, wet, dark, .07)
    r += give("dier_uil", [far_(low(pitch(trim(own(k)), v), 1300, 1), 2.6, -4, 1100) for k, v in (("uil", .92), ("uil_2", .9), ("uil_3", .94))], -27)
    v = trim(high(raw("vosje"), 400, 2), -30, -38); yap = lambda q: low(pitch(cap(v, .42, .2), q), 3200, 1)
    r += give("dier_vos", [far_(mix((yap(.72), 0, 0), (yap(.78), .34, -2), (yap(.7), .66, -4)), 1., -13), far_(mix((yap(.8), 0, 0), (yap(.74), .3, -3)), 1., -13), far_(mix((yap(.68), 0, -1), (yap(.76), .27, 0), (yap(.82), .52, -2), (yap(.72), .9, -5)), 1., -13)], -25)
    h = high(clip(253871), 380, 2); h = clean(h, quiet_of(h, .12), 1.6, .06); k = high(clip(200333), 420, 2); on = phrases(k, .3, -18, .3); print("kid goats", [round(len(z) / SR, 2) for z in on])
    fawn = lambda x, a, b, hz=2400: far_(low(soften(bow_(tidy(cap(x, .62, .3), .05, .25), a, b), 2600, 6, 1.2), hz, 1), 1.2, -11)
    r += give("dier_hert", [fawn(h, .84, .72), fawn(on[1], .66, .56, 1900), fawn(h, .76, .66)], -26)
    o = high(raw("otter"), 5200, 3); p = phrases(o, .07, -16, .12); print("otter", [round(len(z) / SR, 2) for z in p]); p = [low(pitch(tidy(z, .01, .04), .34), 3000, 1) for z in p]
    def chirps(ix, gap, seed): q = rng(seed); return far_(mix(*[(peak(cap(p[i % len(p)], .3, .1)), n * gap + q.uniform(0, .05), -2.5 * n) for n, i in enumerate(ix)]), .9, -13)
    r += give("dier_otter", [chirps((1, 2, 3), .3, "o1"), chirps((4, 1), .34, "o2"), chirps((2, 5, 1, 3), .26, "o3")], -27)
    pg = trim(high(raw("pinguins"), 260, 1), -30, -40); honk = lambda a, b_, z0, z1: near(low(bow_(part(pg, a, b_, .05, .2), z0, z1), 2300, 1), .8, -14)
    r += give("dier_pinguin", [honk(.2, 1.3, .8, .7), honk(1.6, 2.7, .72, .82), honk(2.6, 4., .86, .74)], -23)
    s = 24.; br = lambda f0, seed, v: peak(low(pitch(part(high(clip(275388), 90, 1), .52, 1.2, .12, .4), v), 900, 1))      # somebody very big who breathes
    def sleeper(gap, seed, v): y = np.zeros(int(s * SR)); n = int(round(s / gap)); g = rng(seed); [(ring(y, br(0, seed, v * g.uniform(.95, 1.05)), i * s / n + g.uniform(0, .15), -2 * g.random()), ring(y, br(0, seed, v * .82), i * s / n + gap * .42, -4 - 2 * g.random())) for i in range(n)]; return y
    gr = grains(low(high(clip(424740), 260, 1), 2400, 1), s, "wd", 2.2, 5) * swell(s, .12, .5, "wd1", .1); bell = np.zeros(int(s * SR)); g = rng("wdb"); kb = [own(k_) for k_ in ("koebel", "koebel_2", "koebel_3")]
    for i in range(7): ring(bell, peak(low(kb[g.integers(3)], 2000, 1)), i * s / 7 + g.uniform(0, 1.6), -10 * g.random())
    munch = grains(low(high(clip(382290), 200, 1), 1500, 1), s, "wdm", .9, 3) * swell(s, .1, 1., "wdm1", 0.) if (WAV / "382290.wav").exists() else 0
    air = peak(steady(180, 1200, s, "wda", -4, 1)) * swell(s, .1, .5, "wda1", .1)
    r += give("dier_wei_dag", dull(.4 * gr + .3 * air + .13 * peak(bell) + .3 * peak(sleeper(5.6, "wds", .5)) + .1 * munch, 3000, 1), -26, circle=True)
    cr = grains(low(high(own("bed_nacht"), 700, 1), 3800, 1), s, "wn", 3., 4); steep = lambda y: shape(y, lambda f: 1 / np.sqrt(1 + (f / 6500) ** 12))
    return r + give("dier_wei_nacht", steep(.3 * cr + .75 * peak(sleeper(7.4, "wns", .34)) + .2 * air), -27, circle=True)
@make
def samen_spel():
    r = []; bar = lambda k, s_=1.: modes(s_, note(k - 12), BAR, .003, f"sp{k}"); gl = lambda k, s_=.7: modes(s_, note(k), GLASS, .002, f"sg{k}")
    r += give("samen_tel", [near(mix((knock(540, .09, "tel", 2600), 0, 0), (bar(7, .3), 0, -7), (gl(12, .3), .004, -17)), .35, -17)], -19)
    def peas(s_, f_, seed):                                                      # a whistle with a pea in it: bright but round
        t = T(s_); w = 38.; car = f_ * (1 + .02 * np.sin(2 * np.pi * w * t) + .015 * slow(s_, 8., seed)[:len(t)]); ph = 2 * np.pi * np.cumsum(car) / SR; am = .55 + .45 * np.sin(2 * np.pi * w * t + .7)
        return peak((np.sin(ph) + .3 * np.sin(1.27 * ph) + .1 * np.sin(2 * ph)) * am * env(s_, (0, -40), (.02, 0), (s_ - .09, -1), (s_, -45)) + .1 * band(noise(s_, seed), f_ * .7, f_ * 1.5, 1) * env(s_, (0, -30), (.02, 0), (s_, -40)))
    r += give("samen_start", [hall(low(mix((peas(.14, 1950, "f1"), 0, -3), (peas(.42, 2150, "f2"), .19, 0), (gl(12), .19, -13), (gl(16), .26, -13), (gl(19), .33, -13), (gl(24), .40, -12)), 4200, 1), .7, -14, 3000)], -18)
    bo = [own(k) for k in ("boing_2", "boing_3", "boing_4")]; c = high(raw("klap_applaus"), 200, 1); slap = lambda t_: low(part(c, t_ - .003, t_ + .07, .0008, .04), 2600, 1)
    r += give("samen_tik", [near(mix((peak(slap(t_)), 0, -3), (knock(190, .06, f"ti{t_}", 1500), 0, -5), (peak(bow_(cap(b_, .5, .2), .95, v)), .07, -2)), .35, -17) for t_, b_, v in zip((.32, .68, 1.02), bo, (1.3, 1.45, 1.2))], -18)
    G = [(235165, None), (235166, None), (235167, None), (235168, None), (252218, None), (410572, None), (367493, (.0, .56)), (184616, None), (135387, (.0, 1.3)), (346903, (.3, 1.5))]; gg = []
    for i, w in G:
        if not (WAV / f"{i}.wav").exists(): continue
        x = trim(high(clip(i), 260, 2), -30, -36); x = part(x, *w, .02, .12) if w else x; x = pitch(x, {235168: 1.3, 252218: 1.25, 410572: 1.2, 367493: 1.1}.get(i, 1.)); x = mix((x, 0, 0), (pitch(x, 1.07), len(x) / SR + .05, -2)) if len(x) < .55 * SR else x; gg.append((i, low(soften(cap(x, 1.05, .25), 3200, 5, 1.), 2600, 1)))
    print("giggles", [(i, round(len(x) / SR, 2), round(centre(x))) for i, x in gg])
    r += give("samen_giechel", [x for _, x in gg[:8]], -23)                       # behind a hand: no high tones, no room
    lid = lambda v: peak(low(pitch(own("deur_toe"), v), 2400, 1))
    two = [x for i, x in gg if i in (367493, 184616, 135387)] or [gg[0][1]]; kd = high(clip(416703), 250, 2) if (WAV / "416703.wav").exists() else None
    la = peak(part(kd, .2, 1.6, .02, .4)) if kd is not None else peak(two[0])
    r += give("samen_gevonden", [near(mix((peak(own("pop_2")), 0, -2), (bow_(peak(own("boing_4"))[:int(.3 * SR)], 1., 1.7), .02, -9), (lid(1.5), .12, -9), (low(la, 3400, 1), .22, 0), (peak(two[-1]), .3, -5)), .6, -15),
                                    near(mix((peak(own("pop_4")), 0, -2), (lid(1.3), .10, -8), (low(pitch(la, 1.06), 3400, 1), .2, -1), (peak(two[0]), .26, -3)), .6, -15)], -19)
    wo = [own(k) for k in ("whoosh", "whoosh_3")]; r += give("samen_verkleed", [near(mix((peak(low(cap(x, .34, .2), 1600, 1)), 0, 0), (knock(f_, .07, f"vk{f_}", 1700), .2, -4), (knock(f_ * 1.3, .05, f"vl{f_}", 1700), .29, -8)), .35, -17) for x, f_ in zip(wo, (300, 260))], -21)
    ap = clip(102102) if (WAV / "102102.wav").exists() else c; ap = low(high(ap, 300, 1), 3600, 1); mel = [(0, 0), (4, .15), (7, .3), (12, .45), (9, .72), (12, .95)]
    notes = mix(*[(bar(k, 1.3 if i > 3 else .8), t_, -1.5 if i < 3 else 0) for i, (k, t_) in enumerate(mel)], (bar(4, 1.4), .95, -6), (bar(7, 1.4), .95, -6), (gl(24), .97, -15), (gl(28), 1.05, -17))
    return r + give("samen_feest", [hall(low(mix((peak(notes), 0, 0), (peak(cap(ap[int(.3 * SR):], 1.9, .9)) * env(min(1.9, len(ap) / SR - .3), (0, -30), (.35, 0), (1.9, -6))[:len(cap(ap[int(.3 * SR):], 1.9, .9))], .55, -11)), 4200, 1), 1., -14, 3200)], -17)
