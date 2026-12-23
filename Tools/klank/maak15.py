# For the part "werf": port, airport, Boemterrein, rocket base, the space station and the moon (notes/klank-vraag-werf.md).
from maak14 import *
from maak13 import own
ALL = {}
def make(f): ALL[f.__name__] = f; return f
have = lambda *ks: [own(k) for k in ks if (OUT / f"{k}.wav").exists() or (OLD / f"{k}.wav").exists()]
STEEL = [(1, 0, .9), (1.52, -4, .7), (2.27, -6, .5), (3.1, -9, .4), (4.4, -13, .25), (6.1, -18, .15)]
def spring(s, f, seed, wob=11, depth=.12): t = T(s); ph = 2 * np.pi * np.cumsum(f * (1 + depth * np.exp(-t / (.45 * s)) * np.sin(2 * np.pi * wob * t))) / SR; return (np.sin(ph) + .35 * np.sin(2.76 * ph)) * np.exp(-t / (.3 * s))
def yard(x, s=1.4, wet=-12): return hall(low(x, 2600, 1), s, wet, 1300, .06)
@make
def werf_haven():
    r = []; b = 4.; t = T(b); mo_ = sum(lin(-4.5 * (k - 1)) * np.sin(2 * np.pi * f * k * t + k) for f in (62.5,) for k in range(1, 12)) + .5 * np.sin(2 * np.pi * 437.5 * t + .5 * np.sin(2 * np.pi * 1.5 * t)) + .25 * np.sin(2 * np.pi * 875 * t)
    cr = high(clip(340633), 70, 1); wheel = np.zeros(int(b * SR))
    for i in range(10): ring(wheel, knock(120 + 9 * (i % 3), .09, f"kw{i}", 700), i * b / 10, -2 * (i % 2))
    r += give("werf_kraan", dull(.6 * peak(mo_) * (1 + .08 * np.sin(2 * np.pi * 2.5 * t)) + .35 * peak(wheel) + .3 * peak(grains(low(cr, 1100, 1), b, "wk", .7, 5)), 1500, 1), -22, circle=True)
    lock = lambda f, k: mix((knock(f * .8, .14, k, 1100), 0, 0), (modes(.8, f * 1.9, STEEL, .001, k), .003, -8), (knock(f * 1.5, .05, k + "b", 2400), .045, -9)); co = have("container", "container_2", "container_3")
    r += give("werf_pak", [yard(mix(*[(lock(96 + 7 * ((i + j) % 4), f"wp{i}{j}"), t_ + .01 * i, -2 * (j % 2)) for j, t_ in enumerate((0, .07, .3, .36))], (peak(low(cap(co[i % len(co)], .9, .5), 1400, 1)), .3, -9))) for i in range(3)], -18)
    ch = high(raw("container_1"), 45, 1); r += give("werf_zet", [yard(mix((boom(70 + 4 * i, 42, .9, .22), 0, 0), (peak(low(cap(pitch(ch, .8 + .07 * i), 1.3, .7), 1500, 1)), 0, -3), *[(modes(.2, 300 + 40 * j, IRON, .001, f"wd{i}{j}"), .32 + .07 * j + .02 * i, -14 - 2 * j) for j in range(4)])) for i in range(3)], -17)
    r += give("werf_giraf", [near(low(hum(1.25, ((0, a), (.5, a * .93), (1., a * 1.66), (1.25, a * 1.75)), 210, f"wg{i}", .3), 950, 1), .7, -13) for i, a in enumerate((58, 64, 53))], -20)
    tok = lambda f, k: mix((modes(.2, f, WOOD, .001, k), 0, 0), (knock(f * .5, .07, k, 1100), 0, -5)); r += give("werf_piep", [near(low(mix(*[(tok(560, f"pi{j}"), .3 * j, 0) for j in range(3)]), 2400, 1), .4, -17)], -22)
    t = T(1.0); f = 150 * 2 ** (1.7 * (t / 1.) ** 1.3); wo = sum(lin(-6 * (k - 1)) * np.sin(2 * np.pi * k * np.cumsum(f) / SR) for k in range(1, 7)) * (.6 + .4 * np.sin(2 * np.pi * np.cumsum(5 + 6 * t) / SR)) * env(1., (0, -34), (.7, 0), (1., -30))
    r += give("werf_scan", [near(low(mix((low(peak(wo), 1300, 1), 0, -3), (box(12, .8), .86, -2), (box(19, .8), .96, -5)), 3400, 1), .6, -14)], -21)
    ho = lambda f, s, k: mix((reed(s, f, 16, -6.5, 420, k, .16, .3, .05, .002), 0, 0), (reed(s, f * 1.498, 12, -7, 460, k + "5", .2, .3, .05, .002), 0, -7), (peak(low(noise(s, k), 380, 2)) * env(s, (0, -30), (.2, -6), (s, -34)), 0, -14))
    r += give("werf_scheepshoorn", [hall(low(ho(73.4, 2.7, "sch"), 900, 1), 2.8, -10, 900, .12)], -17)
    up = lambda a, b_, s, k: (lambda t: low(sum(lin(-6.5 * (n - 1)) * np.sin(2 * np.pi * n * np.cumsum(a * (b_ / a) ** ((t / s) ** .7) * (1 + .012 * np.sin(2 * np.pi * 6 * t))) / SR + n) for n in range(1, 12)), 900, 1) * env(s, (0, -40), (.09, 0), (s - .14, -2), (s, -44)))(T(s))
    r += give("werf_dolfijnhoorn", [hall(low(mix((peak(up(147, 196, .5, "a")), 0, -1), (peak(up(175, 262, .5, "b")), .55, 0), (peak(up(220, 392, .75, "c")), 1.1, 0)), 1500, 1), 2., -11, 1200, .1)], -18)
    sq = [high(clip(i), 300, 1) for i in (201285, 240015, 365517, 11567)]; on = [(k, t_) for k, x in enumerate(sq) for t_ in onsets(x, .15, 8)[:4]] or [(0, .02)]
    def ducks(i): g = rng(f"wed{i}"); return mix(*[(peak(cap(pitch(part(sq[k], max(0, t_ - .005), t_ + .3, .003, .1), g.uniform(.72, 1.15)), .26, .1)), at + .02 * g.random(), -7 * g.random()) for at in np.linspace(0, 1.45, 16) ** 1.0 for k, t_ in [on[g.integers(len(on))]]], *[(knock(g.uniform(200, 330), .07, f"we{i}{j}", 900), at, -7 - 4 * g.random()) for j, at in enumerate(np.linspace(.03, 1.5, 14))])
    r += give("werf_eendjes", [near(low(ducks(i), 2300, 1), .5, -15) for i in range(3)], -20)
    kl = have("kleren", "kleren_2", "stap_zacht", "stap_zacht_2"); r += give("werf_koffer", [near(low(mix((knock(82 + 7 * i, .16, f"kf{i}", 600), 0, 0), (peak(low(cap(kl[i % len(kl)], .3, .2), 1600, 1)), 0, -8), (modes(.12, 700 + 60 * i, IRON, .001, f"kg{i}"), .07, -15), (modes(.1, 640 + 50 * i, IRON, .001, f"kh{i}"), .13, -18), (knock(110, .08, f"ki{i}", 700), .15, -9)), 2000, 1), .5, -15) for i in range(4)], -21)
    r += give("werf_dingdong", [hall(low(mix(*[(modes(1.6, hz(k), BAR, .008, f"dd{k}"), .34 * i, -i) for i, k in enumerate((12, 7, 4))]), 2400, 1), 2.4, -9, 1700, .04)], -21)
    return r
@make
def werf_vliegveld():
    r = []; sl = have("door_slide", "schuifdeur") or [high(raw("schuifdeur"), 60, 1)]
    r += give("werf_deurvlieg", [near(low(mix((peak(swish(.5, 90, 700, "dv", .75)), 0, -7), (knock(56, .28, "dv2", 420), .46, 0), (peak(low(noise(.25, "dv3"), 500, 2) * env(.25, (0, 0), (.25, -40))), .46, -6), (knock(230, .06, "dv4", 1600), .82, -5), (modes(.12, 620, IRON, .001, "dv5"), .82, -14)), 1700, 1), .5, -14)], -20)
    b = 5.; t = T(b); idl = high(clip(187734), 60, 1); q = grains(low(idl, 1500, 1), b, "tf", .9, 5); wh = sum(lin(d) * np.sin(2 * np.pi * round(f * b) / b * t + .6 * np.sin(2 * np.pi * k * t / b)) for k, (f, d) in enumerate(((622, 0), (629, -2), (1244, -9), (1866, -16)), 1))
    r += give("werf_motoren", dull(.75 * peak(q) + .16 * peak(wh) + .5 * peak(steady(45, 320, b, "tf2", -5, 1)), 1700, 1), -19, circle=True)
    sk = have("skid_hit", "skid_hit_2", "skid_hit_3"); ch = lambda i, v: peak(low(cap(pitch(sk[i % len(sk)], v), .2, .13), 1900, 1))
    r += give("werf_touchdown", [near(low(mix((ch(i, .92), 0, -3), (ch(i + 1, .98), .16, -4), (knock(48, .3, f"td{i}", 300), .01, -1), (peak(low(noise(1.3, f"te{i}"), 260, 2)) * env(1.3, (0, -20), (.1, 0), (1.3, -40)), .12, -4)), 1900, 1), .7, -14) for i in range(2)], -18)
    return r
@make
def boem_pers():
    r = []; kl = [high(raw("blik_kauwen"), 60, 1)]; on = onsets(kl[0], .3, 7)[:4] or [.05]; cm = have("crunch_mid", "crunch_mid_2", "crunch_mid_3", "crunch_small"); air = have("remlucht", "remlucht_2", "remlucht_3")
    r += give("boem_hap", [yard(mix((peak(low(cap(air[i % len(air)], .4, .15), 1900, 1)), 0, -9), (boom(68 + 4 * i, 40, .5, .13), .34, 0), (peak(low(cap(pitch(cm[i], .72), .5, .3), 1700, 1)), .34, -3), (modes(.7, 118 + 9 * i, STEEL, .002, f"bh{i}"), .34, -8), (knock(140, .1, f"bi{i}", 1100), .46, -7)), .8, -14) for i in range(3)], -17)
    ka = lambda i: part(kl[0], max(0, on[i % len(on)] - .01), on[i % len(on)] + .42, .004, .15); sq = high(raw("band_piep"), 500, 1); zz = lambda a, v: peak(cap(pitch(part(sq, a, a + .2, .03, .08), v), .2, .08))
    r += give("boem_kauw", [near(low(mix((peak(low(ka(i), 1800, 1)), 0, 0), (peak(low(cap(pitch(cm[(i + 1) % len(cm)], .85), .35, .2), 1300, 1)), .02, -7), (zz(.3 + .2 * i, .62), .16, -14), (knock(90 + 8 * i, .13, f"bk{i}", 600), .01, -5)), 2000, 1), .4, -17) for i in range(4)], -19)
    bu = high(own("dino_burp"), 40, 1); belly = lambda x: hall(low(mix((peak(x), 0, 0), (modes(1.2, 73, STEEL, .02, "bb"), .02, -11)), 1100, 1), 1.5, -8, 620, .03); hik = peak(slide(320, 760, .11, "hik")) * env(.11, (0, -20), (.03, 0), (.11, -30))
    r += give("boem_boer", [belly(pitch(bu, .62)), belly(pitch(bu, .7)), belly(mix((peak(pitch(bu, .58)), 0, 0), (low(hik, 1300, 1), len(bu) / SR / .58 * .8 + .25, -3)))], -19)
    ni = high(raw("ijzer_nies"), 60, 1); e = level(ni, .02); at = float(np.argmax(e) * .02); lead = max(0., at - 1.05); x = ni[int(lead * SR):]; pad = max(0., 1.05 - at); x = np.concatenate([np.zeros(int(pad * SR)), x])
    r += give("boem_hatsjie", [yard(mix((peak(low(x, 2100, 1)), 0, 0), (boom(80, 44, .4, .1), 1.05, -5), (peak(spring(.8, 165, "hs", 9)), 1.12, -13)), 1., -13), yard(mix((peak(low(bow_(x, 1., 1.), 1700, 1)), 0, 0), (boom(70, 40, .4, .1), 1.05, -4), (peak(spring(.8, 140, "ht", 8)), 1.12, -11)), 1., -13)], -18)
    pp = have("pop", "pop_2", "pop_3"); hs = have("horn_small", "horn_small_2") or [toet_(1)]
    r += give("boem_plop", [near(low(mix((peak(cap(pp[i % len(pp)], .2, .1)), 0, -1), (peak(spring(.55, 210 + 25 * i, f"pp{i}", 13, .2)), .02, -4), (modes(.3, 330 + 30 * i, STEEL, .001, f"pq{i}"), .01, -10), (peak(cap(pitch(hs[i % len(hs)], 1.05 + .06 * i), .2, .07)), .5, -7)), 2600, 1), .5, -15) for i in range(3)], -20)
    return r
@make
def boem_plein():
    r = []; t = T(3.2); f = np.interp(t, (0, 1.3, 2.3, 3.2), (150, 430, 455, 235)) * (1 + .01 * np.sin(2 * np.pi * 5 * t)); ph = np.cumsum(f) / SR; cut_ = np.tanh(2.2 * np.sin(2 * np.pi * ph)) + .5 * np.sin(4 * np.pi * ph)
    r += give("boem_sirene", [np.concatenate([hall(low(cut_ * env(3.2, (0, -30), (.7, -3), (1.6, 0), (2.4, -2), (3.2, -34)), 850, 1), 1.4, -13, 900, .05)])[:int(3.3 * SR)]], -20)
    r += give("boem_tel", [near(low(mix((modes(.2, 620, WOOD, .001, "te"), 0, 0), (knock(290, .06, "tf", 1300), 0, -5), (modes(.5, 1244, GLASS, .001, "tg"), .004, -11)), 3000, 1), .5, -16)], -21)
    gi = high(raw("kinder_giechel"), 250, 1); win = lambda n, k: rattle(1.6, n, 700, 1900, k, .02, 9)
    def lach(i): t = T(1.6); g = np.clip(np.sin(2 * np.pi * np.cumsum(5.6 + 1.2 * np.sin(2 * np.pi * .9 * t + i)) / SR), 0, 1) ** 1.6 * env(1.6, (0, -9), (.35, 0), (1.1, -3), (1.6, -30)); return near(low(mix((peak(win(420, f"gw{i}") * g), 0, 0), (peak(win(90, f"gx{i}")) * g, 0, -5), (peak(low(cap(pitch(gi, .72 + .06 * i), 1.5, .5), 1500, 1)), .02, -9), (peak(sum(np.sin(2 * np.pi * (96 + 7 * i) * k * t) / k for k in range(1, 5))) * g, 0, -9)), 2300, 1), .6, -14)
    r += give("boem_giechel", [lach(0), lach(1)], -21)
    g = rng("flat"); bn = have("boom_far", "boom_far_2") ; dp = have("debris_patter", "debris_patter_2"); st_ = high(raw("stort"), 45, 1)
    val = np.zeros(int(4.2 * SR)); n = noise(4.2, "fl9"); val = peak(low(n, 420, 2) * env(4.2, (0, -30), (.7, 0), (1.9, -3), (4.2, -44))) + .4 * peak(band(noise(4.2, "fl8"), 300, 1500, 1) * env(4.2, (0, -34), (.9, 0), (2.2, -7), (4.2, -48)))
    r += give("boem_flat", [hall(low(mix(*[(mix((boom(74 - 3 * (j % 3), 42, .5, .12), 0, 0), (peak(low(noise(.18, f"fb{j}"), 700, 2) * np.exp(-T(.18) / .04)), 0, -8)), .19 * j + .02 * (j % 2), -1.5 - (j % 2)) for j in range(6)], (val, .95, -2), (peak(low(cap(st_, 3., 1.6), 1500, 1)), 1.4, -9), *[(knock(g.uniform(150, 420), .07, f"fc{j}", 1100), g.uniform(1.6, 4.3), -13 - 6 * g.random()) for j in range(26)]), 2300, 1), 1.6, -13, 900, .07)[:int(5.6 * SR)]], -16, -4.)
    kr = lambda j: cap(pitch(have("staal_kreun")[0] if j % 2 else own("houtkraak"), .55 + .08 * j), .8, .4); br = [(knock(g.uniform(240, 520), .05, f"sb{j}", 1500), .15 + 2.6 * (j / 26) ** .7 + .05 * g.random(), -14 + 5 * j / 26) for j in range(26)]
    r += give("boem_schoorsteen", [hall(low(mix((peak(low(kr(0), 900, 1)), .1, -9), (peak(low(kr(1), 800, 1)), 1.0, -8), *br, (peak(swish(1.5, 90, 800, "ss", .85)), 1.85, -5), (boom(58, 33, 1.1, .26), 3.3, 0), (peak(low(noise(1.2, "st"), 500, 2) * env(1.2, (0, 0), (1.2, -40))), 3.3, -5), *[(knock(g.uniform(180, 380), .08, f"sd{j}", 1000), 3.45 + .8 * g.random(), -13) for j in range(9)]), 2000, 1), 1.4, -13, 900, .06)[:int(5.2 * SR)]], -17)
    r += give("boem_blokje", [near(low(mix((modes(.16, 523.25, WOOD, .001, "bl"), 0, 0), (drop(262, .035, 1.8), 0, -5), (knock(220, .05, "bm", 1200), 0, -8)), 2700, 1), .3, -18)], -21)
    r += give("boem_verf", [near(low(mix((peak(swish(.22, 160, 1200, f"vf{i}", .2)), 0, -4), (boom(150 + 12 * i, 80, .16, .035), 0, 0), (drop(240 + 25 * i, .03, 2.), .03, -8)), 1800, 1), .4, -17) for i in range(4)], -21)
    md = have("mud_splash", "mud_splash_2", "mud_splash_3", "stap_modder", "stap_modder_3"); r += give("boem_klodder", [near(low(mix((peak(low(cap(x, .45, .25), 2400, 1)), 0, 0), (knock(125 + 10 * i, .1, f"kd{i}", 700), 0, -5), (peak(own("pop")), 0, -13), (drop(420 + 60 * i, .02), .2 + .03 * i, -14), (drop(560 - 40 * i, .016), .31, -18)), 2600, 1), .3, -18) for i, x in enumerate((md * 2)[:5])], -20)
    return r
@make
def raket():
    r = []; b = 6.; vs = high(raw("raket_start"), 30, 1); st = clip(174628); tk = np.zeros(int(b * SR)); g = rng("rk")
    for j in range(11): ring(tk, modes(.12, g.uniform(900, 1700), IRON, .001, f"rt{j}"), g.uniform(0, b), -6 - 8 * g.random())
    t = T(b); r += give("raket_druk", dull(.55 * peak(steady(500, 2300, b, "rd", -3, 1)) * (1 + .5 * np.sin(2 * np.pi * t / b) * np.sin(2 * np.pi * 3 * t / b)) + .6 * peak(np.sin(2 * np.pi * 41 * t) + .5 * np.sin(2 * np.pi * 82 * t + 1)) + .22 * peak(tk), 2000, 1), -24, circle=True)
    body = lambda s, k: peak(steady(28, 230, s, k, -5, 1)) + .5 * peak(steady(200, 1100, s, k + "b", -4, 1)) * (1 + .25 * np.resize(slow(s + .01, 9., k), int(s * SR)))
    lp = body(6., "rv"); own_ = grains(low(part(vs, len(vs) / SR * .45, len(vs) / SR * .9, .02, .02), 1500, 1), 6., "rv2", .9, 5); fire = dull(peak(lp) + .55 * peak(own_), 1400, 1); r += give("raket_vuur", fire, -16, -3.5, circle=True)
    n = int(4. * SR); r += give("raket_start", [mix((peak(fire[:n]) * env(4., (0, -36), (.5, -20), (1.3, -8), (2.8, 0), (4., 0)), 0, 0), (boom(60, 30, 1.2, .35), .45, -4), (peak(low(cap(st, .9, .5), 1500, 1)), 0, -15))], -16, -3.5)
    klonk = lambda f, k: mix((knock(f, .2, k, 700), 0, 0), (modes(1., f * 2.1, STEEL, .002, k), 0, -9)); r += give("raket_trap", [hall(low(mix((klonk(88 - 6 * i, f"k{i}a"), 0, 0), (klonk(80 - 6 * i, f"k{i}b"), .13, -2), (peak(swish(1.1, 90, 900, f"kt{i}", .2)), .15, -7)), 1500, 1), 1., -15, 700) for i in range(2)], -19)
    r += give("raket_landt", [hall(mix((peak(body(3.2, "rl")) * env(3.2, (0, -34), (1.6, -5), (2.7, 0), (2.95, -3), (3.2, -40)), 0, 0), *[(knock(76 + 6 * j, .16, f"rp{j}", 600), 3.02 + .05 * j, -4 - j) for j in range(4)], (peak(low(noise(.7, "rq"), 700, 1) * env(.7, (0, 0), (.7, -42))), 3.1, -8)), 1., -14, 900, .05)], -18)
    return r
@make
def ruimte():
    r = []; b = 10.; t = T(b); bl = np.zeros(int(b * SR)); 
    for at, ks in ((1.7, (12, 16)), (5.2, (19,)), (8.1, (16, 12, 19))):
        for j, k in enumerate(ks): ring(bl, modes(.5, hz(k), BAR, .006, f"rs{at}{k}"), at + .11 * j, -3 * j)
    r += give("ruimte_stil", dull(peak(steady(70, 520, b, "sta", -4, 1)) + .3 * peak(np.sin(2 * np.pi * 110 * t) + .6 * np.sin(2 * np.pi * 110.4 * t) + .3 * np.sin(2 * np.pi * 220.2 * t)) + .3 * peak(bl), 1500, 1), -27, circle=True)
    b = 6.; t = T(b); y = np.zeros(int(b * SR)); inn = band(noise(1.25, "ain"), 500, 2100, 1) * env(1.25, (0, -40), (.45, 0), (1., -5), (1.25, -44)); out = band(noise(1.6, "aout"), 260, 1200, 1) * env(1.6, (0, -40), (.3, 0), (.9, -7), (1.6, -46))
    for i in range(2):
        for x, at, d in ((inn, .1, -3), (out, 1.45, 0)):
            z = hall(low(pitch(peak(x), 1 - .04 * i), 1500, 1), .35, -8, 900, .006); ring(y, z, at + 3 * i, d)
    r += give("ruimte_adem", dull(y + .05 * peak(steady(80, 400, b, "adh", -4, 1)), 1500, 1), -26, circle=True)
    def vlies(i): s = .8; t = T(s); f = (380 + 50 * i) * 2 ** (1.1 * np.sin(np.pi * t / s) - .3 * t / s); ph = 2 * np.pi * np.cumsum(f) / SR; return hall(low((np.sin(ph) + .5 * np.sin(1.503 * ph) + .3 * np.sin(2.01 * ph)) * env(s, (0, -40), (.25, 0), (s, -42)) + .15 * peak(swish(s, 500, 2600, f"vl{i}", .3)), 2600, 1), 1.1, -10, 2000)
    r += give("ruimte_vlies", [vlies(i) for i in range(3)], -23)
    ss = have("stap_zand", "stap_zand_2", "stap_zand_3", "stap_zand_4"); r += give("maan_stap", [near(low(mix((peak(low(pitch(cap(x, .32, .2), .72), 520, 2)), 0, -1), (knock(62 + 4 * i, .12, f"ms{i}", 260), 0, -2)), 620, 2), .1, -26) for i, x in enumerate(ss)], -24)
    def muis(i):
        ks = ((0, 4, 7, 4, 12), (0, 2, 4, 7, 12), (7, 4, 0, 4, 7))[i]; return near(low(mix(*[(peak(sum(np.sin(2 * np.pi * np.cumsum(np.interp(T(.26), (0, .05, .26), (.86, 1, .97)) * hz(k + 12 + v) * (1 + .004 * q) * (1 + .013 * np.sin(2 * np.pi * (7 + q) * T(.26) + q))) / SR) * lin(-5 * h) for h, v in enumerate((0, 12)))) * env(.26, (0, -34), (.03, 0), (.18, -4), (.26, -40)), .33 * j + .012 * q, -3 * q) for j, k in enumerate(ks) for q in range(4)]), 2500, 1), .8, -13)
    return r + give("maan_piep", [muis(i) for i in range(3)], -24)
@make
def stadion_roep():                                                                             # children on the pitch: calls without words
    a, b, c = (high(raw(k), 250, 1) for k in ("kinder_joepie_1", "kinder_joepie_2", "kinder_lach")); r = []; s = []
    for x in (a, b):
        for t0 in onsets(x, .3, 7)[:3] or [.03]: s.append(part(x, max(0, t0 - .02), min(len(x) / SR, t0 + .75), .01, .2))
    s = [x for x in s if len(x) > .3 * SR and db(level(x, .05).max()) > -45][:4]; v = (1., .92, 1.07, 1.13, .86, 1.18, .97, 1.24)
    y = [near(low(peak(pitch(s[i % len(s)], v[i])), 3300, 1), .8, -14) for i in range(8)]
    return give("stadion_roep", y, -22)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
