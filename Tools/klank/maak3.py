# The places: soft beds that never show their seam, and the loose sounds that come from somewhere in them.
from maak2 import *
from maak2 import _drop
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def slow(s, hz, seed):
    n = int(s * SR); f = np.fft.rfftfreq(n, 1 / SR); q = np.fft.irfft(np.fft.rfft(rng(f"slow{seed}").standard_normal(n)) * (f > 0) / (1 + (f / hz) ** 4), n); return q / q.std()
def bed(key, y, lufs=-18., sr=None, hp=110.):
    """The deep part is taken down: that room belongs to the engine."""
    f = np.fft.rfftfreq(len(y), 1 / SR); y = np.fft.irfft(np.fft.rfft(y) / np.sqrt(1 + (hp / np.maximum(f, .1)) ** 2), len(y)); return [save(key, y, lufs, -3., sr, circle=True)]
def grains(x, s, seed, grain=1.8, dense=4, **k): return peak(texture(x, s, grain, dense, seed, **k))
def moving(y, s, hz, how, seed): return y * np.clip(1 + how * slow(s, hz, seed), .25, 2.2)
def there(key, sounds, lufs=-16., **k): return many(key, [tidy(x, .004, .08) for x in sounds], lufs, -2., **k)
def quiet_of(x, s=.35):
    """The stillest piece of a recording: that is what its hiss sounds like."""
    e = level(x, .05); m = int(s / .05); c = np.convolve(e, np.ones(m) / m, "valid"); a = int(c.argmin() * .05 * SR); return x[a:a + int(s * SR)]
def bird(x, lo, hi, amount=2.2, floor=.03): y = band(x, lo, hi, 2); return clean(y, quiet_of(y), amount, floor)
def phrases(x, gap=.35, over=-26, least=.25):
    """Cuts at the silences."""
    e = db(level(x, .02)); on = e > e.max() + over; m = int(gap / .02); r = []; a = None; still = 0
    for i, o in enumerate(on):
        if o:
            if a is None: a = i
            still = 0
        elif a is not None:
            still += 1
            if still >= m: r.append((a, i - still + 1)); a = None
    if a is not None: r.append((a, len(on)))
    return [part(x, max(0, p * .02 - .01), q * .02 + .06, .006, .05) for p, q in r if (q - p) * .02 >= least]
air = lambda x, s=.9, w=-13, dark=3200: hall(x, s, w, dark, .02)

# ---------------- beds
@make
def bed_wind():
    s = 24.; leaves = high(raw("bos_wind"), 250, 1); lv = .6 * grains(leaves, s, "lv", 2., 4) + .55 * grains(low(high(clip(371719), 300, 1), 5000, 1), s, "lw", 2.2, 4); g1 = slow(s, .22, "g1")
    r = bed("bed_bos", dull(moving(lv, s, .16, .3, "bb"), 6000, 1) + .35 * peak(steady(120, 900, s, "bb2", -5, 1)), -19)
    r += bed("blad_wind", dull(lv, 7500, 1) * np.clip(1 + .35 * g1, .4, 2) + .5 * peak(steady(150, 1400, s, "bw2", -4, 1)) * np.clip(1 + .35 * g1, .4, 2), -18)
    d = peak(steady(70, 520, s, "de", -5, 1)) * np.clip(1 + .3 * slow(s, .2, "de1"), .3, 2); sand = peak(steady(1800, 5200, s, "de2", -4, 1)) * np.clip(.6 + .6 * slow(s, .3, "de3"), .02, 2.4)
    r += bed("bed_woestijn", d + .10 * sand + .12 * peak(grains(band(clip(238040), 90, 1200, 1), s, "dew", 2.)), -20)
    w = peak(steady(80, 900, s, "be", -4, 1)) * np.clip(1 + .4 * slow(s, .25, "be1"), .3, 2.2); hol = peak(steady(300, 1900, s, "be2", -3, 1)) * np.clip(.7 + .5 * slow(s, .35, "be3"), .05, 2.2)
    return r + bed("bed_berg", w + .4 * hol + .12 * peak(grains(band(clip(238040), 70, 900, 1), s, "bew", 2.)), -18)
@make
def bed_land():
    s = 24.; hum = lambda f, k: np.sin(2 * np.pi * f * T(s)) * np.clip(slow(s, 1.1, k) - .6, 0, 2)
    grass = peak(steady(500, 4200, s, "we", -5, 1)) * np.clip(1 + .35 * slow(s, .25, "we1"), .3, 2); low_air = peak(steady(90, 600, s, "we2", -5, 1)); cr = grains(band(clip(20062), 3600, 7600, 2), s, "wec", 1.1, 4)
    r = bed("bed_weide", .5 * grass + .45 * low_air + .045 * moving(cr, s, .12, .8, "wed"), -21)
    n = grains(low(old("night_crickets"), 6000, 1), s, "nc", 1.6, 4); r += bed("bed_nacht", .3 * n * np.clip(1 + .5 * slow(s, .13, "nce"), .2, 2) + .4 * low_air + .08 * moving(cr, s, .15, .7, "ncd"), -21)
    f = grains(low(old("farm_ambience"), 5000, 1), s, "fa", 2.2, 3); return r + bed("bed_boerderij", .8 * f + .25 * low_air, -19, hp=240)
@make
def bed_water():
    s = 32.; w = raw("strand_golven"); a = loop(low(w, 8500, 1), 15., 1.); y = np.concatenate([a, a]); back = grains(low(clip(418366), 3000, 1), 30., "sb", 2., 4)
    # two turns of the same waves would be heard: the second is laid over with another recording at its own pace
    o = low(resample(clip(222638), 10, 9), 5200, 1); o2 = grains(low(clip(164911), 5200, 1), 30., "s2", 3.2, 3); r = bed("bed_strand", peak(y) * np.clip(.85 + .35 * slow(30., .07, "sx"), .3, 1.6) + .35 * peak(o2) * np.clip(1 + .5 * slow(30., .1, "sy"), .2, 2) + .16 * back, -17)
    h = high(raw("haven_kade"), 70, 2); r += bed("bed_haven", dull(grains(h, 28., "ha", 3.5, 3), 6000, 1) + .3 * grains(low(clip(139769), 3200, 1), 28., "hb", 1.6, 4), -19, hp=240)
    return r + bed("bed_diep", dull(grains(raw("onderwater"), 20., "ow", 2., 4), 900, 1) + .3 * peak(steady(40, 260, 20., "ow2", -5, 1)) * np.clip(1 + .3 * slow(20., .2, "ow3"), .3, 2), -19, hp=50)
@make
def bed_mens():
    st = high(raw("stad_dag"), 90, 2); r = bed("bed_stad", dull(grains(st, 28., "st", 3., 3), 5500, 1) + .3 * peak(steady(60, 420, 28., "st2", -5, 1)) * np.clip(1 + .25 * slow(28., .15, "st3"), .3, 2), -19, hp=260)
    r += bed("bed_station", dull(grains(high(raw("station_hal"), 200, 2), 28., "sh", 3.2, 3), 5000, 1), -20, hp=220) + bed("bed_speeltuin", dull(grains(high(raw("speeltuin"), 220, 2), 24., "sp", 3.4, 3), 5500, 1), -20, hp=260)
    s = 20.; g = peak(steady(90, 420, s, "gr", -4, 1)) * np.clip(1 + .2 * slow(s, .15, "gr1"), .3, 2); tone = sum(lin(d) * peak(band(noise(s + 3, f"gt{f}"), f * .985, f * 1.015, 3)) for f, d in ((98, -4), (147, -9), (233, -15))); tone = loop(tone, s, 2., .5)
    r += bed("bed_grot", g + .35 * peak(tone) + .1 * peak(steady(900, 2800, s, "gr2", -4, 1)), -21)
    k = peak(steady(60, 340, s, "ka", -5, 1)) + .05 * peak(steady(500, 2400, s, "ka2", -5, 1)); r += bed("bed_kamer", k, -26)
    x = low(high(raw("regen_autodak"), 160, 1), 4200, 1); return r + bed("regen_dak", grains(x, 16., "ra", 1.2, 5) + .5 * peak(steady(120, 900, 16., "ra2", -3, 1)), -18)
@make
def zeil():
    r = []
    h = low(raw("heli_dicht"), 1500, 1); beat = level(h, .005); f = np.abs(np.fft.rfft(beat - beat.mean(), 1 << 14)); hz = np.fft.rfftfreq(1 << 14, .005); m = (hz > 4) & (hz < 25); rate = hz[m][f[m].argmax()]; turns = int(rate * 4); n = int(turns / rate * SR)
    r += [save("rotor_ver", loop(low(h, 1100, 1), n / SR, .08), -18, -2, circle=True)]; print(f"heli: {rate:.2f} slaps a second, loop {n / SR:.2f} s"); return r

# ---------------- what flies and sings
@make
def vogels():
    r = there("merel", [air(low(pitch(clip(i), .9), 6000, 1)) for i in (189521, 189522, 189523, 189524)], -18)
    v = [x for i, q, m in ((434024, .11, 4), (122618, .22, 2)) for x in sorted(phrases(bird(clip(i), 1500, 7000), q, -24, .3), key=len)[-m:]]; v = [x[:int(2.6 * SR)] for x in v]; t = [bird(clip(351649), 1400, 7000)[:int(5.5 * SR)]]; t = [trim(x, -30, -36) for x in t]
    r += there("vink", [air(low(pitch(x, .92), 6000, 1)) for x in t + v], -19)
    d = bird(clip(319512), 200, 1400, 1.6); q = phrases(d, .28, -18, .8) or [d[:int(3 * SR)]]; q = [x[:int(3.4 * SR)] for x in q]; r += there("duif", [air(x, 1., -14, 1500) for x in q[:4]], -19)
    s = clip(389304); s = high(s, 220, 2); h = phrases(clean(s, quiet_of(s), 2.4, .02), .5, -26, .4)[:2]; r += there("specht", [hall(low(x, 4500, 1), 1.3, -9, 2600, .04) for x in [*h, *(again(x, q) for x, q in zip(h, (.88, 1.1)))]], -18)
    u = bird(clip(157870), 330, 1300, 2.6, .015); u = trim(u, -24, -30)[:int(4 * SR)]; r += there("uil", [hall(x, 1.8, -8, 1400, .06) for x in (u, again(u, .9), _uil())], -18)
    k = lambda f: mix((_fluit(.17, f, f * .985), 0, 0), (_fluit(.24, f * .8, f * .785), .42, -1)); r += there("koekoek", [hall(np.concatenate([np.concatenate([k(f), np.zeros(int(.62 * SR))]) for _ in range(m)]), 1.6, -8, 1500, .06) for f, m in ((655, 2), (648, 3), (668, 2))], -19)
    kr = [x for i, a, b in ((346318, 700, 5000), (231302, 700, 5000)) for x in phrases(bird(clip(i), a, b, 2.6, .02), .16, -20, .12)]; kr = [x[:int(.6 * SR)] for x in kr][:5]
    r += there("kraai", [air(mix(*[(low(peak(kr[(i + j) % len(kr)]), 4000, 1), j * .55, -j * 2) for j in range(m)]), 1.3, -10, 2200) for i, m in ((0, 3), (1, 2), (2, 2))], -20)
    l = bird(clip(244357), 1800, 7500); r += there("leeuwerik", [low(tidy(l[int(a * SR):int((a + 5.) * SR)], .5, .9), 6000, 1) for a in np.linspace(.2, max(.3, len(l) / SR - 5.3), 3)], -22)
    b = bird(clip(338824), 1500, 7000, 2.4); b = trim(b, -26, -32); return r + there("roofvogel", [hall(low(pitch(x, .8), 4000, 1), 2., -8, 2400, .08) for x in (b, again(b, .9))], -21)
def _fluit(s, a, b, breath=-24): t = T(s); f = np.linspace(a, b, len(t)); ph = 2 * np.pi * np.cumsum(f) / SR; e = np.sin(np.pi * (t / s) ** .75) ** 1.3; return (np.sin(ph) + lin(-17) * np.sin(2 * ph) + lin(-26) * np.sin(3 * ph)) * e + lin(breath) * peak(band(noise(s, a), a * .8, a * 1.3, 2)) * e
def _uil(): w = _fluit(1.4, 640, 610) * (1 + .55 * np.sin(2 * np.pi * 13 * T(1.4))) * .7; return mix((_fluit(.75, 690, 615), 0, 0), (_fluit(.14, 640, 620), 2.1, -6), (w, 2.4, -1))
@make
def beestjes():
    q = bird(clip(149092), 250, 3600, 1.8); f = phrases(q, .1, -18, .12); f = [x[:int(.8 * SR)] for x in f][:5] or [q[:SR]]; r = there("kikker", [air(mix(*[(low(again(peak(f[(i + j) % len(f)]), p), 3000, 1), j * .62, -j * 1.5) for j in range(m)]), .8, -14, 2200) for i, m, p in ((0, 2, 1.), (1, 3, .92), (2, 1, 1.08), (3, 2, .85))], -20)
    chirp = lambda f, n: np.concatenate([np.concatenate([np.sin(2 * np.pi * f * (1 - .02 * T(.019) / .019) * T(.019)) * np.hanning(int(.019 * SR)) * (.5 + .5 * (i + 1) / n), np.zeros(int(.014 * SR))]) for i in range(n)])   # the field cricket: a few pulses of one tone
    pat = lambda f, n, m, gap: np.concatenate([np.concatenate([chirp(f, m) * (.7 + .3 * np.sin(1 + i)), np.zeros(int(gap * (1 + .12 * np.sin(i * 2.7)) * SR))]) for i in range(n)]); r += there("krekel", [air(low(pat(*a), 5000, 1), .5, -16, 4000) for a in ((4100, 8, 4, .24), (3850, 6, 3, .31), (4300, 10, 4, .2), (3950, 5, 5, .27))], -26)
    b = [bird(clip(117145), 130, 1900, 1.8)[int(1.2 * SR):int(3.4 * SR)], bird(clip(103047), 130, 1900, 1.8)[int(.9 * SR):int(2.6 * SR)]]; b.append(again(b[0], 1.12)); return r + there("bij", [peak(x) * np.hanning(len(x)) ** .7 for x in b], -23)

# ---------------- what people and things do further off
@make
def verte():
    w = low(raw("strand_golven"), 7000, 1); e = level(w, .25); tops = [i * .25 for i in range(4, len(e) - 10) if e[i] == e[max(0, i - 8):i + 9].max()][:4] or [4.]; g = [tidy(w[int(max(0, t - 2.) * SR):int((t + 3.2) * SR)], 1.2, 2.2) for t in tops]; g = g + [again(x, .88) for x in g]; r = there("golf", g[:5], -18)
    bell = lambda f, s=3.: modes(s, f, BELL, .002, f); r += there("klok_ver", [hall(low(mix(*[(bell(f), i * 2.1, 0) for i in range(n)]), 2200, 1), 2.8, -7, 1500, .09) for f, n in ((311, 2),)] + [far(tidy(high(clip(383192), 260, 3)[int(a * SR):int((a + d) * SR)], .01, 1.2), 1700, -8, 2.6) for a, d in ((0., 4.4), (1.45, 4.4))] + [far(tidy(high(clip(405029), 300, 3)[int(.45 * SR):int(6.2 * SR)], .02, 1.6), 1500, -7, 2.6)], -19)
    car, dog, ship = take("toet_auto", 3000), take("dier_hond", 3000), take("toet_schip", 900); r += there("toeter_ver", [far(peak(low(high(part(clip(118070), .3, .75, .005, .08), 250, 2), 3000, 1)), 1200), far(peak(low(part(clip(125520), .2, .98, .01, .08), 2600, 1)), 1000), far(peak(cap(car, .5, .1)), 1100), far(old("horn_car"), 1000), far(mix((peak(cap(again(car, .9), .25, .05)), 0, 0), (peak(cap(again(car, .9), .4, .1)), .38, 0)), 1100)], -20)
    r += there("hond_ver", [far(old("dog_bark"), 1200), far(mix((old("dog_bark"), 0, 0), (again(old("dog_bark"), .96), .55, -2)), 1200), far(again(old("dog_bark"), .82), 1000)], -21)
    r += there("hoorn_ver", [far(tidy(high(clip(352374), 60, 2)[int(.3 * SR):int(4.2 * SR)], .05, .5), 520, -4, 3.4), far(tidy(high(clip(371290), 60, 2)[int(.2 * SR):int(3.6 * SR)], .05, .5), 480, -4, 3.4), far(peak(cap(ship, 3.4, 1.)), 480, -4, 3.4), far(low(reed(2.4, 98, 12, -4, 380, "hv", .15, .6), 700, 1), 420, -4, 3.6)], -19)
    buoy = lambda f: mix(*[(modes(2.6, f, BELL, .0015, f"{f}{i}"), t, d) for i, (t, d) in enumerate(((0, 0), (1.1, -5), (1.5, -9)))]); r += there("boei", [hall(low(buoy(f), 2600, 1), 1.4, -13, 1800, .03) for f in (520, 494, 554)], -20)
    drip = lambda f, s: mix((modes(.05, f, [(1, 0, .03)], .0008, s), 0, -10), (_drop(f, .075, 1.45), .018, 0), (_drop(f * 1.5, .05, 1.3), .075, -12)); r += there("druppel", [hall(drip(f, i), 2.2, -9, 3000, .04) for i, f in enumerate((820, 690, 1040))] + [hall(low(pitch(part(high(clip(249806), 500, 2), a, b, .002, .15), .72), 3000, 1), 2.4, -8, 2600, .04) for a, b in ((.18, 1.), (1.15, 1.9), (2.05, 2.6))] + [hall(low(trim(high(clip(i), 160, 2), -28, -34), 2600, 1), 2.4, -7, 2000, .05) for i in (174787, 174788)], -23)
    r += there("steentje", [hall(sprinkle([modes(.06, f, WOOD, .0004, f) for f in (900, 1240, 1600)], .9, n, lambda u: u ** .8 * .9, f"st{n}", (.8, 1.3), 5), 1.2, -12, 2600, .05) for n in (5, 8, 3)], -24)
    twig = lambda s: mix((modes(.12, 620, WOOD, .0004, s), 0, 0), (peak(high(noise(.03, s), 1200, 1) * np.exp(-T(.03) / .005)), 0, -5), (modes(.1, 830, WOOD, .0004, s + "b"), .05, -8)); r += there("tak", [air(low(again(twig(f"t{i}"), p), 4500, 1)) for i, p in enumerate((1., .85, 1.2))], -24)
    lv = [clip(259697), clip(106115)]; r += there("ritsel", [low(high(part(x, a, a + .9, .15, .35), 350, 1), 4200, 2) for x, a in ((lv[0], .3), (lv[1], .2), (lv[0], 1.2), (lv[1], 1.1)) if len(x) > (a + .9) * SR], -25)
    k = low(high(raw("speeltuin"), 200, 1), 3600, 1); r += there("kinderen_ver", [tidy(k[int(a * SR):int((a + 3.4) * SR)], .7, 1.2) for a in (.3, 3.2, 6.2)], -21)
    r += there("koe_ver", [far(low(old("cow_moo"), 2600, 1), 900), far(take("dier_koe", 2600), 850), far(again(take("dier_koe", 2600), .87), 800)], -20) + there("schaap_ver", [far(low(old("sheep_baa"), 3000, 1), 1300), far(take("dier_schaap", 3000), 1200), far(again(take("dier_schaap", 3000), 1.15), 1300)], -21)
    r += there("kat_ver", [far(low(old("cat_meow"), 3000, 1), 1500, -9, 1.2), far(take("dier_kat", 3000), 1400, -9, 1.2)], -22) + there("eend", [air(low(old("duck_quack"), 3600, 1)), air(take("dier_eend", 3600))], -20)
    c = high(raw("kraan_kabel"), 80, 1); r += there("kraan", [far(tidy(c[:int(3.8 * SR)], .8, 1.2), 1300, -8), far(mix((peak(cap(take("ton_blik", 3000), 1.2)), 0, 0), (peak(tidy(c[:2 * SR], .3, .8)), .4, -8)), 1100, -6), far(modes(1.2, 210, [(q, d, z * 4) for q, d, z in IRON], .002, "kr"), 1000, -5)], -21)
    flap = [low(trim(clip(i), -30, -34), 2600, 1) for i in (244976, 244977)]; fl = [sum(np.pad(again(flap[int(q.integers(2))], q.uniform(.8, 1.35)) * lin(-q.uniform(0, 9)), (int(u * SR), 4 * SR))[:int(2.2 * SR)] for u in np.sort(q.uniform(0, 1.6, 6 + i))) for i, q in ((i, rng(f"v{i}")) for i in range(4))]; r += there("vlag", [high(peak(x), 60, 1) for x in fl], -22)
    p = []
    for i, (a, b) in enumerate(((2150, 1980), (2350, 2100))): x = _vlieg(a, b, 11.); p.append(x)
    r += there("vlieger", p, -20)
    j, vv, a = take("jet_voorbij", 3500), take("vracht_voorbij", 3500), take("auto_voorbij", 4000); air_ = [part(vv, .5, 2.2, .3, .7), again(part(vv, .5, 2.2, .3, .7), 1.2), again(part(vv, .6, 2., .25, .6), .88)]
    return r + there("voorbij", [low(x, 2600, 1) for x in air_], -18) + more("f1_flyby", [cap(a, 2.8, 1.2), cap(again(a, 1.18), 2.4, 1.)], softer=2.)
def _vlieg(a, b, s):
    import maak; x = maak._idle("prop", (a, (a + b) / 2, b), s); return hall(low(x, 700, 2) * np.hanning(len(x)) ** 1.3, 2., -9, 700, .07)
@make
def straat():
    r = there("fietsbel", [air(low(high(x, 1200, 2), 5200, 2), .9, -14) for x in (trim(clip(188032), -30, -40), trim(clip(156064)[:int(.55 * SR)], -30, -40), part(clip(134688), 1.92, 3.1, .002, .4), again(trim(clip(188032), -30, -40), 1.09))], -25)
    tb = lambda f, n, seed: mix(*[(modes(1.4, f, [(1, 0, 1.2), (2.02, -7, .8), (2.98, -12, .5), (4.2, -18, .3)], .0015, f"{seed}{i}"), i * .19, -i) for i in range(n)]); roll = peak(steady(70, 900, 4., "tr", -4, 1)) * np.hanning(int(4 * SR)); sing = peak(band(noise(4., "ts"), 900, 1300, 2)) * np.hanning(int(4 * SR))
    wh = tidy(low(high(clip(395626), 80, 1), 2600, 1)[int(1 * SR):int(5.5 * SR)], 1.6, 2.); town = tidy(low(high(clip(340461), 60, 1), 1800, 1)[int(.5 * SR):int(5. * SR)], 1.6, 2.)
    return r + there("tram", [far(mix((peak(town), 0, 0), (tb(740, 2, "tz"), .9, -8)), 1300, -10, 1.4), far(mix((peak(wh), 0, -3), (peak(town), .3, -5)), 1500, -9, 1.5), far(mix((tb(740, 2, "ta"), .3, 0), (roll, 0, -4), (sing, 0, -20)), 1500, -9, 1.5), far(mix((tb(698, 3, "tb"), .5, -2), (roll, 0, -2), (sing, 0, -18)), 1400, -9, 1.5), far(tb(784, 2, "tc"), 1700, -8, 1.6)], -20)
