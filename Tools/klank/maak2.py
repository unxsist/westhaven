# The bangs, the splashes, the bells, the horns, the people and the animals: more of each, as loud as the one the game already has.
from maak import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def more(key, sounds, first=2, softer=0., cut=None):
    """New ones beside the old one, at its loudness. first=1: the first replaces it."""
    l = loud(old(key))[0] - softer; r = []
    if first == 2 and softer > 0: r.append(save(key, low(old(key), cut or ROUND.get(key, 7000), 1), l, -1.5))       # the old one joins them, just as soft
    for i, s in enumerate(sounds): r.append(save(key + (f"_{i + first}" if i + first > 1 else ""), low(s, cut, 1) if cut else s, l, -1.5))
    return r
ROUND = dict(horn_car=3200, horn_truck=2600, horn_small=2600, glass_smash=5200, debris_patter=4500, coin_get=4500, ding=5000, magic_sparkle=5500, chime_star=5500, crunch_big=4800, skid_hit=4500, sheep_baa=4500, cat_meow=5000)
def take(key, hz=None, tail=-42, hp=30, k=-1): x = high(raw(key, k), hp, 2); return trim(low(x, hz, 1) if hz else x, -34, tail)
def again(x, rate, hz=None): y = pitch(x, rate); return low(y, hz, 1) if hz else y
def press(x, d=5.): y = peak(x) * lin(d); return np.tanh(y)            # rounds the tops off: fuller at the same peak
def cap(x, s, fade=.4): return tidy(x[:int(s * SR)], .001, min(fade, s * .6))
def far(x, hz=900, wet=-6, seconds=1.8, seed="far"): return hall(low(high(x, 120, 1), hz, 1), seconds, wet, hz * 1.2, .05, seed=seed)

# ---------------- bangs and crashes
@make
def knallen():
    n2 = take("knal_dicht_2", 5200); a, b, c = take("knal_dicht", 5200), take("knal_groot", 4200), take("knal_doffe", 5000); big = lambda f0, f1, s, q: boom(f0, f1, s, q)
    near = [mix((peak(cap(a, 2.6, 1.6)), 0, -1), (big(70, 34, 1.2, .3), 0, -4)), mix((peak(cap(c, 2.4, 1.3)), 0, -1), (big(62, 31, 1.2, .32), .004, -4), (peak(cap(again(a, .82, 2600), 2.4, 1.6)), .03, -9)), mix((peak(cap(n2, 2.8, 1.6)), 0, -1), (big(66, 33, 1.2, .3), 0, -5))]
    huge = [mix((peak(cap(again(n2, .8, 3600), 4., 2.2)), 0, -1), (big(50, 26, 2.3, .65), 0, -3)), mix((peak(cap(b, 4., 2.)), 0, -1), (big(52, 27, 2.2, .6), 0, -3)), mix((peak(cap(again(b, .84, 3600), 4.2, 2.4)), 0, -1), (peak(cap(again(a, .74, 2400), 3.6, 2.)), .06, -5), (big(48, 25, 2.4, .7), .01, -3))]
    dis = [low(hall(low(again(x, r), 420, 2), 3.2, -5, 500, .09, seed=f"d{k}"), 500, 1) for k, (x, r) in enumerate(((a, .8), (b, .86)))]
    sp = take("plons_groot", 6000); wet = [mix((peak(low(c, 900, 1)), 0, -1), (peak(sp), .03, -5), (big(80, 34, 1., .25), 0, -4)), mix((peak(low(again(a, .8), 700, 1)), 0, -1), (peak(again(sp, .84)), .05, -5), (big(68, 30, 1.2, .3), 0, -4))]
    return more("boom_near", [press(x, 5) for x in near]) + more("boom_big", [press(x, 6) for x in huge], softer=.5) + more("boom_far", [press(x, 3) for x in dis]) + more("boom_water", [press(x, 5) for x in wet], softer=.5)
@make
def klappen():
    m, l, g = take("klap_midden", 5200), None, take("klap_groot", 4800); r = high(raw("klap_reeks"), 40); on = onsets(r, .35, 8)[:5] or [.05]; bits = [low(trim(part(r, t - .004, t + .9, .001, .4)), 5000, 1) for t in on]
    l = part(high(raw("klap_auto"), 60), .1, .95, .004, .3); l = low(l, 3600, 1); rail = low(part(high(raw("klap_rail"), 40), .52, 1.9, .004, .5), 3800, 1); bump = low(part(clip(149899), .33, 1.2, .003, .3), 4000, 1)
    dull = lambda f, s, d: (boom(f, f * .55, s, s * .28), 0, d); bend = lambda k, f: (modes(.5, f, IRON, .001, f"kl{k}"), .006, -16)
    small = [mix((peak(cap(l, .8)), 0, -1), dull(110, .25, -5)), mix((peak(cap(again(l, 1.16), .7)), 0, -1), dull(125, .22, -6), bend(1, 240)), mix((peak(cap(bump, .7)), 0, -2), dull(100, .25, -4)), mix((peak(cap(again(l, .86), .8)), 0, -1), dull(95, .28, -5), bend(3, 190))]
    mid = [mix((peak(cap(m, 1.4)), 0, -2), (peak(cap(bits[0], .9)), .008, -4), dull(88, .4, -4)), mix((peak(cap(bits[len(bits) // 2], 1.2)), 0, -1), dull(82, .4, -4), bend(5, 170)), mix((peak(cap(rail, 1.3)), .006, -1), (peak(cap(m, .9)), 0, -4), dull(86, .4, -4)), mix((peak(cap(again(m, .86), 1.5)), 0, -1), dull(76, .45, -4), (peak(cap(again(l, 1.2), .5)), .11, -11)), mix((peak(cap(again(m, 1.13), 1.2)), 0, -3), (peak(cap(again(bits[-1], 1.08), .9)), .01, -3), dull(92, .35, -4), bend(7, 205))]
    big = [mix((peak(cap(g, 2.4, 1.2)), 0, -1), dull(66, .8, -2)), mix((peak(cap(again(g, .85), 2.6, 1.2)), 0, -1), dull(58, .9, -2), (peak(cap(m, 1.2)), .09, -8)), mix((peak(cap(again(m, .78), 1.6)), 0, -1), dull(62, .8, -2), (peak(cap(again(g, 1.12), 2.)), .05, -4))]
    ton = take("ton_om", 3400); roll = [mix((peak(cap(bits[-1], .7)), 0, -2), (peak(cap(ton, 1.5)), .12, -7), dull(84, .35, -4)), mix((peak(cap(again(l, .8), .6)), 0, -3), (peak(cap(bits[0], .6)), .24, -3), (peak(cap(again(l, 1.1), .5)), .52, -7), dull(78, .35, -4))]
    skid = [mix((peak(cap(band(raw("schraap"), 150, 3600, 1)[int(a * SR):], .8, .5)), .02, -5), (peak(cap(x, .7)), 0, -2), dull(90, .3, -4)) for a, x in ((.4, l), (1.7, again(l, .88)), (2.6, bits[0]))]
    bonk = [mix((peak(low(cap(again(l, q), .3, .2), 2200, 1)), 0, -6), (boom(150 * q, 70, .22, .05), 0, 0), (modes(.3, 330 * q, WOOD, .001, k), .002, -12)) for k, q in enumerate((.95, 1.1, 1.25))]
    clank = [mix((peak(cap(ton, .9)), 0, -3), (modes(1., f, IRON, .0012, f"ck{k}"), 0, -6), dull(120, .2, -8)) for k, f in ((0, 392),)] + [mix((modes(1.1, f, [(q, d, s * 3) for q, d, s in IRON], .0012, f"cl{k}"), 0, -3), (knock(140, .1, k), 0, -6), (peak(cap(again(ton, 1.2), .5)), 0, -9)) for k, f in enumerate((440, 330, 523))]
    return more("crunch_small", small) + more("crunch_mid", [press(x, 4) for x in mid]) + more("crunch_big", [press(x, 7) for x in big], softer=1.) + more("crunch_roll", [press(x, 4) for x in roll]) + more("skid_hit", [press(x, 6) for x in skid], softer=1.5) + more("bumper_bonk", bonk) + more("metal_clank", clank, cut=5200)
@make
def stuk():
    k, h, d, t = take("kist_stuk", 6000), take("hek_stuk", 6000), take("dozen_om", 5200), take("ton_blik", 5000); g = low(raw("glas_reeks"), 9000, 1); on = onsets(g, .5, 8)[:3] or [.05]
    crack = lambda q, s: (modes(.25, 210 * q, WOOD, .0006, s), 0, -9); th = lambda f, a=0., v=-6: (boom(f, f * .55, .3, .08), a, v)
    wood = [mix((peak(cap(k, 1.6)), 0, -1), th(95)), mix((peak(cap(h, 1.4)), 0, -1), crack(1., 1), th(110)), mix((peak(cap(again(k, .88), 1.6)), 0, -1), crack(.8, 2), th(85)), mix((peak(cap(again(h, .9), 1.4)), 0, -2), (peak(cap(again(k, 1.15), 1.2)), .04, -4), th(100))]
    box = [mix((peak(cap(d, 1.5)), 0, -2), (peak(cap(again(k, .94), 2.2)), .06, -4), th(90)), mix((peak(cap(k, 2.3)), 0, -2), (peak(cap(again(d, .85), 1.7)), .15, -3), th(82), (peak(cap(again(d, 1.12), 1.3)), .7, -9))]
    glass = [part(g, t0 - .004, min(len(g) / SR, t0 + 1.5), .001, .5) for t0 in on[:2]]; glass = [mix((peak(x), 0, -2), (boom(160, 90, .15, .04), 0, -10), (peak(sprinkle([modes(.3, f, GLASS, .0006, f) for f in (1980, 2640, 3130, 3720)], 1.2, 14, lambda u: .08 + .75 * u ** 1.6, f"gl{i}")), 0, -13)) for i, x in enumerate(glass + [again(glass[0], .88)])]
    grit = [part(high(x, 250), max(0, u - .003), u + .09, .001, .05) for x in (k, h, t, raw("schep_reeks")) for u in onsets(x, .06, 7, (400, 9000))[1:14]]
    debris = [low(sprinkle(grit, 2.3, 70 + 15 * i, lambda u: .02 + .85 * u ** 1.7, f"db{i}", (.7, 1.25), 7), 5500, 1) for i in range(3)]
    mud = [mix((peak(cap(part(low(raw("band_modder"), 2600, 1), a, a + .7), .6)), .02, -3), (peak(cap(again(take("plons_duik", 3200), 1.15), .6)), 0, -5), (boom(120, 60, .18, .05), 0, -5)) for a in (.5, 1.7, 3.1)]
    rust = [part(clip(i), .1, 1.2, .01, .5) for i in (259697, 421791, 106115)]; leaf = [mix((peak(low(cap(x, .9), 4600, 2)), .01, -3), (peak(swish(.5, 400, 2600, 90 + i, .1)), 0, -8), (boom(110, 60, .15, .04), 0, -9)) for i, x in enumerate(rust)]
    return more("wood_smash", wood) + more("crash_boxes", box) + more("glass_smash", glass, softer=3., cut=6500) + more("debris_patter", debris, softer=3.) + more("mud_splash", mud) + more("leaf_burst", leaf)

# ---------------- water
@make
def water():
    s, d = take("plons_groot", 7000), take("plons_duik", 6500); small = [trim(high(clip(i), 90), -34, -40) for i in (164591, 164592, 164593, 164594, 143257)]; body = lambda f, q=.35: (boom(f, f * .45, q, q * .25), 0, -6)
    bub = lambda seed, n=26, s=1.4: low(sprinkle([_drop(f) for f in (300, 380, 470, 590, 720)], s, n, lambda u: .1 + .8 * u ** 1.4, seed, (.7, 1.6), 6), 2400, 1)
    r = more("splash_small", [mix((peak(low(cap(x, .9), 6500, 1)), 0, -1), (boom(170 - 12 * k, 90, .14, .04), 0, -9)) for k, x in enumerate(small)])
    r += more("splash_big", [mix((peak(cap(s, 2.8, 1.2)), 0, -1), body(84)), mix((peak(cap(again(s, .86), 2.9, 1.4)), 0, -1), body(72), (peak(bub("sb")), .7, -13)), mix((peak(cap(again(d, .78), 2., 1.)), 0, -1), (peak(cap(again(s, 1.14), 2.2, 1.)), .05, -4), body(90))])
    r += more("dive_in", [mix((peak(cap(d, 1.6, .8)), 0, -1), (peak(bub("di")), .35, -9)), mix((peak(cap(again(d, 1.13), 1.5, .8)), 0, -1), (peak(bub("dj")), .3, -10)), mix((peak(cap(again(d, .88), 1.7, .8)), 0, -1), (peak(bub("dk", 34)), .35, -9))])
    w = low(high(clip(119501), 200), 5200, 1); r += more("swim_stroke", [mix((peak(part(w, a, a + .9) * env(.9, (0, -30), (.18, 0), (.5, -8), (.9, -40))), 0, -1), (peak(low(cap(small[k], .5), 3800, 1)), .12, -7)) for k, a in enumerate((.6, 1.9, 3.3, 4.4)) if len(w) > (a + .95) * SR])
    return r + more("surface_up", [mix((peak(low(cap(again(d, 1.3), 1.), 5200, 1)[::1] * env(min(1., len(cap(again(d, 1.3), 1.)) / SR), (0, -14), (.12, 0), (1., -18))[:len(cap(again(d, 1.3), 1.))]), 0, -1), (peak(bub("su", 20, .9)), 0, -8))])
def _drop(f, s=.09, up=1.5):
    t = T(s); return np.sin(2 * np.pi * np.cumsum(f * (1 + (up - 1) * (t / s) ** 1.5)) / SR) * np.exp(-t / (s * .28)) * np.minimum(1, t / .002)

# ---------------- the small bells and pops of the game
C6 = 1046.5; note = lambda k: C6 * 2 ** (k / 12)
@make
def belletjes():
    glim = lambda up, seed, base=0: low(mix(*[(modes(.9, note(k + base), GLASS, .003, f"{seed}{i}"), i * .045 + (.02 if i % 2 else 0), -4 - i * .8) for i, k in enumerate(up)], (peak(high(noise(1.1, seed), 5000, 1) * env(1.1, (0, -30), (.15, 0), (1.1, -40))), 0, -30)), 7000, 1)
    r = more("magic_sparkle", [hall(glim(u, f"m{i}"), 1., -13, 5000) for i, u in enumerate(((0, 4, 7, 12, 16, 19, 24), (7, 4, 12, 7, 16, 12, 19, 24), (0, 7, 4, 12, 9, 16, 24)))], softer=3.)
    # The game plays tunes with these three (chime_star, ding, pop): every variation has the same notes, only struck differently.
    r += more("chime_star", [hall(mix(*[(modes(1.6, note(k - 12), BAR, .004, f"cs{i}{j}"), j * w, -2 - j * .7) for j, k in enumerate((7, 12, 16))], *[(modes(.8, note(k), GLASS, .003, f"ct{i}{j}"), j * w + .01, g) for j, k in enumerate((7, 12, 16))]), 1.2, -14, 4200) for i, (w, g) in enumerate(((.075, -15), (.062, -19), (.088, -13)))], first=1, softer=2.)
    r += more("ding", [hall(mix((modes(1.2, 1396.9, BAR, .003, f"dg{i}"), 0, 0), (modes(.7, 2793.8, GLASS, .002, f"dh{i}"), 0, g), (modes(.5, 4190.6, GLASS, .002, f"di{i}"), .002, g - 9)), .8, w, 4200) for i, (g, w) in enumerate(((-13, -16), (-18, -14), (-10, -18)))], first=1, softer=2.)
    r += more("coin_get", [hall(mix((modes(.35, note(a), BAR, .002, f"cg{i}"), 0, -5), (modes(.9, note(b), BAR, .002, f"ch{i}"), .075, 0), (modes(.6, note(b + 12), GLASS, .002, f"ci{i}"), .075, -14)), .7, -17, 4500) for i, (a, b) in enumerate(((11, 16), (9, 14), (12, 19), (7, 12)))], softer=2.)
    g = rng("pop"); pops = []
    for k, f in enumerate((392, 396, 389, 394, 391)): t = T(.16); q = f * (1 + 1.1 * np.exp(-t / (.009 + .002 * k)) * (-.5 if k % 2 else .5 + .15 * k)); pops.append(mix((np.sin(2 * np.pi * np.cumsum(q) / SR) * np.exp(-t / .032) * np.minimum(1, t / .0015), 0, 0), (peak(low(noise(.02, f"p{k}"), 2600, 1) * np.exp(-T(.02) / .004)), 0, -10)))
    r += more("pop", pops, first=1, softer=2.)
    boing = []
    for k, (f, w) in enumerate(((150, 11), (190, 13), (128, 9))): t = T(1.); q = f * (1 + .5 * (1 - np.exp(-t / .12))) * (1 + .16 * np.exp(-t / .35) * np.sin(2 * np.pi * w * t)); ph = 2 * np.pi * np.cumsum(q) / SR; boing.append(low(sum(lin(d) * np.sin(o * ph) for o, d in ((1, 0), (2, -6), (3, -12), (4, -17), (5.1, -22))) * np.exp(-t / .3) * np.minimum(1, t / .004), 2600, 1))
    r += more("boing", boing)
    air = [swish(s, a, b, f"wh{k}", u) + .5 * swish(s, a * .5, a * 1.4, f"wi{k}", u + .08) for k, (s, a, b, u) in enumerate(((.55, 260, 1300, .42), (.7, 200, 1000, .5), (.45, 330, 1700, .36), (.62, 230, 1150, .6)))]
    for k, x in enumerate(air): n = len(x); c = np.linspace(-1, 1, n); f = 600 * 2 ** (1.3 * (1 - c ** 2)); air[k] = x * .5 + np.sin(2 * np.pi * np.cumsum(f) / SR) * low(noise(n / SR + .001, k)[:n], 60, 1) * np.hanning(n) * 2.
    r += more("whoosh", air, softer=1.)
    kick = [mix((boom(210 - 15 * k, 95, .16, .035), 0, 0), (peak(low(noise(.03, f"k{k}"), 2400, 1) * np.exp(-T(.03) / .006)), 0, -7), (modes(.2, 410 + 40 * k, [(1, 0, .12), (1.6, -6, .08)], .001, k), .002, -14)) for k in range(3)]
    return r + more("ball_kick", kick)

# ---------------- horns: real ones, rounded, and pipes of our own beside them
@make
def hoorns():
    car, truck, ship = take("toet_auto", 3600), take("toet_vracht", 2800), take("toet_schip", 1800)
    two = lambda s, a, b, br, dark, seed, g=-3: low(reed(s, a, 12, -5, br, seed) + lin(g) * reed(s, b, 12, -5, br, seed + "b"), dark, 1); room = lambda x, s=.7, w=-15: hall(x, s, w, 2200)
    r = more("horn_car", [room(peak(cap(car, 1.))), room(peak(low(part(clip(125520), .2, .98, .008, .07), 3000, 1))), room(two(.38, 392, 494, 1300, 3000, "ha")), room(mix((two(.14, 415, 523, 1300, 3000, "hb"), 0, 0), (two(.24, 415, 523, 1300, 3000, "hc"), .2, 0)))], softer=2.)
    r += more("horn_truck", [room(peak(cap(truck, 1.9)), 1.4, -12), room(two(1.1, 185, 233.1, 700, 1900, "hd") + .6 * reed(1.1, 277.2, 9, -5, 700, "he"), 1.4, -12)], softer=2.)
    r += more("horn_small", [room(two(.26, 587.3, 740, 1500, 3200, "hf")), room(mix((two(.12, 659.3, 830.6, 1500, 3200, "hg"), 0, 0), (two(.2, 659.3, 830.6, 1500, 3200, "hh"), .17, 0)))], softer=3.)
    low_horn = hall(low(reed(2.6, 116.5, 14, -4.5, 420, "hs", .12, .5) + .7 * reed(2.6, 174.6, 12, -5, 420, "ht", .16, .5), 1100, 1), 3.2, -8, 1100, .06)
    r += more("horn_boat", [hall(low(old("horn_boat"), 1500, 1), 2.4, -10, 1200, .05), hall(peak(cap(ship, 3.6, 1.)), 2.6, -10, 1200, .05), low_horn], first=1, softer=4.)
    r += more("foghorn", [hall(low(old("foghorn"), 1300, 1), 2.6, -9, 1100, .06), hall(low(reed(2.2, 98, 12, -4, 380, "fg", .15, .6), 900, 1), 3., -8, 900, .06)], first=1, softer=3.)
    return r + more("train_horn", [room(low(old("train_horn"), 2400, 1), 1.8, -11), room(low(reed(1.5, 311.1, 12, -5, 900, "tg", .05, .15) + .8 * reed(1.5, 370, 12, -5, 900, "th", .06, .15) + .7 * reed(1.5, 466.2, 10, -6, 900, "ti", .07, .15), 2300, 1), 1.8, -11)], first=1, softer=4.) + more("start_lamp", [hall(low(modes(.6, 988, [(1, 0, 1.), (2, -14, .5), (3, -24, .3)], .008, "sl"), 2600, 1), .8, -17)], first=1, softer=7.)

# ---------------- people and animals
@make
def mensen():
    j, g, m, a = take("kinder_joepie_1", 6000), take("kinder_giechel", 6000), take("menigte_juich", 5500), take("klap_applaus", 6000); q = high(raw("kinderen_joepie"), 120)
    r = more("kids_yay", [low(old("kids_yay"), 5200, 1), peak(cap(j, 2.)), peak(low(take("kinder_joepie_2", 5000), 5000, 1)), peak(low(cap(take("kinder_lach", 5000), 1.9), 5000, 1)), peak(cap(low(q, 5500, 1), 2.2, .6)), peak(mix((peak(cap(again(j, 1.07), 1.9)), 0, 0), (peak(cap(g, 2.2)), .5, -7)))], first=1, softer=3.)
    return r + more("crowd_cheer", [peak(cap(m, 4., 1.8)), peak(mix((peak(cap(again(m, .93), 4.2, 2.)), 0, 0), (peak(cap(g, 2.2)), 1., -14)))]) + more("applause_short", [peak(cap(a, 3., 1.2)), peak(low(tidy(clip(138113)[int(.2 * SR):int(3.6 * SR)], .03, 1.6), 5000, 1)), peak(mix((peak(cap(a, 3., 1.2)), 0, -2), (peak(cap(again(a, .9), 3.2, 1.4)), .15, -3)))], softer=-1.)
@make
def dieren():
    def pair(key, new, hz, soft=0., rates=(1., .9, 1.1)): x = take(new, hz); return more(key, [peak(again(x, q)) for q in rates], softer=soft)
    r = pair("sheep_baa", "dier_schaap", 5500, 2.) + more("dog_bark", [peak(low(trim(high(clip(i), 160, 2), -26, -30), 4200, 1)) for i in (118961, 118962, 118963)] + [peak(low(part(raw("woef"), .54, .86, .01, .08), 4200, 1))], first=1, softer=1.) + pair("cat_meow", "dier_kat", 5500, 2., (1., 1.1)) + more("horse_whinny", [low(old("horse_whinny"), 3800, 1), again(old("horse_whinny"), .9, 3600), low(trim(high(clip(149024)[int(3.3 * SR):int(5.4 * SR)], 200, 2), -28, -34), 3800, 1)], first=1, softer=4.) + pair("duck_quack", "dier_eend", 4800, 1.) + pair("seagull", "dier_meeuw", 5000, 1., (1., .93))
    cow = take("dier_koe", 3800); return r + more("cow_moo", [low(old("cow_moo"), 3200, 1), peak(cow), peak(again(cow, .88)), peak(again(cow, 1.12))], first=1, softer=3.) + more("hen_cluck", [low(old("hen_cluck"), 4500, 1), again(old("hen_cluck"), 1.12, 4500), again(old("hen_cluck"), .9, 4500)], first=1)
