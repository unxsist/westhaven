# What he touches in and round the house, in the toy box and with the digger.
from maak4 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def bits_of(x, over=8., gap=.1, hz=(200, 9000)): return onsets(x, gap, over, hz)
@make
def graver():
    s = 6.; h = high(raw("hydrauliek"), 60, 1); r = [save("hydrauliek", dull(texture(h, s, .7, 5, "hy"), 3000), -19, -3, circle=True)]
    x = low(high(raw("schep_reeks"), 50, 1), 4200, 1); r += many("schep", [mix((peak(part(x, a, b, .03, .35)), 0, -1), (peak(boom(80, 45, .3, .09)), .02, -8)) for a, b in ((0., .75), (1.2, 2.2), (2.3, 3.4))], -19)
    st = dull(texture(low(high(raw("stort"), 120, 1), 3600, 2)[int(.3 * SR):int(1.9 * SR)], 4., .35, 6, "so"), 4200); r += [save("stort", peak(st) + .5 * peak(steady(90, 700, 4., "so2", -4, 1)), -19, -3, circle=True)]
    sc = high(raw("schraap"), 90, 1); r += [save("schraap", dull(texture(sc, 4., .3, 6, "sc"), 2600), -18, -3, circle=True)]
    w = low(raw("vuur_woesj"), 2600, 1); r += many("vuur_woesj", [mix((peak(tidy(pitch(w, q)[:int(1.8 * SR)], .02, .9)), 0, 0)) for q in (1., .84, 1.16)], -16)
    t = take("ton_om", 3200); return r + many("ton", [mix((peak(cap(again(t, q), s)), 0, -1), (knock(110 * q, .12, k), 0, -9)) for k, (q, s) in enumerate(((1., 1.3), (.86, 1.5), (1.14, 1.), (.95, .8)))], -17)
@make
def blokken():
    x = high(raw("blok_hout"), 90, 1); on = bits_of(x)[:5] or [.03]; k = [low(part(x, max(0, t - .003), t + .16, .001, .08), 4200, 1) for t in on[:4]]
    r = many("blok_hout", [mix((peak(q), 0, -3), (modes(.3, f, WOOD, .0008, f"bh{i}"), 0, -4), (knock(f * .42, .1, i, 1200), 0, -5)) for i, (q, f) in enumerate(zip((k * 5)[:5], (330, 300, 360, 315, 345)))], -20)
    c = high(raw("blok_klik"), 200, 1); on = bits_of(c, 10.)[:2] or [.03]; q = [low(part(c, max(0, t - .002), t + .09, .0006, .05), 5000, 1) for t in on]
    r += many("blok_klik", [mix((peak(q[i % len(q)]), 0, -2), (modes(.12, f, WOOD, .0004, f"bk{i}"), .002, -6), (knock(240, .05, i, 2400), 0, -7)) for i, f in enumerate((980, 900, 1060))], -21)
    return r + many("blok_groot", [mix((knock(h, .4, f"bg{i}", 700), 0, 0), (modes(.6, h * 2.6, [(1, 0, .4), (1.6, -5, .3), (2.4, -9, .2)], .002, i), 0, -6), (peak(k[i % len(k)]), .004, -9), (peak(swish(.4, 140, 900, f"bh{i}", .1)), .01, -14)) for i, h in enumerate((66, 60, 72))], -16)
@make
def huis():
    d = low(high(raw("deur_huis"), 70, 2), 3600, 1); creak = lambda f, seed: _kraak(f, .55, seed); r = many("deur_huis", [mix((peak(part(d, 0, .5, .003, .25)), 0, -5), (knock(190, .06, "dh", 2000), .0, -8), (creak(f, i), .14, -12), (peak(swish(.6, 120, 900, f"dv{i}", .4)), .08, -14)) for i, f in enumerate((210, 180, 240))], -23)
    t = low(high(raw("deur_toe"), 40, 1), 3200, 1); r += many("deur_toe", [mix((peak(cap(again(t, q), .7)), 0, -2), (knock(95 * q, .14, i, 900), 0, -5), (modes(.08, 1100, IRON, .0004, i), .05, -20)) for i, q in enumerate((1., .92, 1.08))], -21)
    k = take("koelkast", 4200); r += many("koelkast", [mix((peak(cap(again(k, q), .8)), 0, -2), (peak(low(sprinkle([modes(.35, f, GLASS, .001, f) for f in (1480, 1760, 1975)], .7, 3, lambda u: .1 + .7 * u, f"ko{i}"), 3000, 1)), .12, -13)) for i, q in enumerate((1., .93))], -21)
    s = take("slurp", 3600); r += many("slurp", [peak(cap(s, 1.6, .4)), peak(cap(again(s, .88), 1.8, .4))], -21); h = low(take("hap", 4800), 3800, 1); r += many("hap", [peak(cap(h, .7)), peak(cap(again(h, .9), .8)), peak(cap(again(h, 1.12), .6))], -21)
    z = raw("sissen"); r += many("sissen", [tidy(low(high(z, 300, 1), 4500, 2)[:int(2.8 * SR)], .05, 1.2)], -24)
    b = low(high(raw("bladzij"), 200, 1), 5000, 1); r += many("bladzij", [peak(b), peak(again(b, 1.12)), peak(again(b, .9))], -23); q = low(high(raw("kleren"), 200, 2), 3800, 1); r += many("kleren", [peak(trim(q, -26, -30)), peak(again(trim(q, -26, -30), .88)), peak(again(trim(q, -26, -30), 1.12))], -23)
    a = low(raw("airhockey"), 4200, 1); r += many("airhockey", [peak(trim(a, -26, -36)), peak(again(trim(a, -26, -36), 1.14))], -21); g = low(high(raw("minigolf"), 200, 1), 4500, 1); r += many("minigolf", [peak(trim(g, -34, -36))], -22)
    return r
def _kraak(f, s, seed):
    """Wood that turns in its hinge: small jerks that come faster and slower."""
    g = rng(f"kr{seed}"); n = int(s * SR); t = T(s); rate = f * .45 * (1 + .35 * np.sin(np.pi * t / s) + .06 * low(g.standard_normal(n), 12, 1) * 10); ph = np.cumsum(rate) / SR; hit = np.diff(np.floor(ph), prepend=0) > 0; x = hit * g.uniform(.5, 1, n); return peak(fold(x, modes(.05, f * 3.1, [(1, 0, .03), (1.7, -5, .025), (2.9, -10, .02)], .0004, seed))[:n] * np.sin(np.pi * t / s) ** .6)
@make
def buiten():
    x = low(high(raw("trampoline"), 35, 1), 4200, 1); on = bits_of(x, 8., .25, (40, 4000))[:3] or [.02]; r = many("trampoline", [mix((peak(part(x, max(0, t - .004), t + .5, .002, .25)), 0, -1), (peak(low(sum(np.sin(2 * np.pi * h * (1 + .05 * np.sin(2 * np.pi * 7 * T(.5))) * T(.5)) for h in (92 * q, 141 * q)), 900, 1) * np.exp(-T(.5) / .14)), .01, -6)) for t, q in zip((on * 3)[:3], (1., 1.08, .94))], -18)
    f = [read(OUT / f"stap_sneeuw{n}.wav") for n in ("", "_2", "_4")]; return r + many("sneeuwbal", [mix((peak(low(pitch(q, 1.1), 3600, 1)), 0, -2), (knock(150, .08, i, 1300), 0, -4), (peak(low(noise(.16, f"sb{i}"), 2600, 1) * np.exp(-T(.16) / .035)), 0, -7)) for i, q in enumerate(f)], -20)
