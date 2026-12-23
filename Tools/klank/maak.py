# Every other sound: what he touches, what he drives, what breaks. Each from recordings, layers or our own synthesis.
import sys, re, struct; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *
from vragen import boom, crackles
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def many(key, sounds, lufs, top=-1.5, **k): return [save(key + (f"_{i + 1}" if i else ""), s, lufs, top, **k) for i, s in enumerate(sounds)]
def ring(key, x, lufs, top=-3.): return [save(key, x, lufs, top, circle=True)]
def swish(s, a, b, seed, up=.3): return band(noise(s, seed), a, b, 1) * env(s, (0, -50), (s * up, 0), (s, -50))
def knock(hz, s=.12, seed=0, dark=1800): return mix((boom(hz * 1.6, hz, s, s / 3), 0, 0), (peak(low(noise(s * .6, seed), dark, 2) * np.exp(-T(s * .6) / .008)), 0, -7))

# ---------------- his body
@make
def sprong(): return many("sprong", [low(mix((peak(swish(s, a, b, k, u)), 0, -4), (peak(swish(s * .6, a * 3, b * 1.8, k + 9, .3)), s * at, -13), (knock(f, .08, k), at * .1, -9)), 3000, 2) for k, (s, a, b, u, at, f) in enumerate(((.2, 260, 1900, .4, .15, 120), (.27, 200, 1400, .55, .3, 104), (.16, 340, 2400, .3, .05, 142), (.23, 230, 1650, .2, .45, 128)))], -27)
@make
def neerkomen():
    # two feet, one just after the other, and the clothes that follow
    f = [read(OUT / f"stap_steen{n}.wav") for n in ("", "_3", "_5", "_6")]; g = [read(OUT / f"stap_gras{n}.wav") for n in ("_2", "", "_4", "_6")]
    return many("neerkomen", [mix((knock(h, .22, k, 900), 0, -1), (peak(low(pitch(f[k], .8), 2600, 1)), 0, -4), (peak(low(pitch(g[k], .86), 2400, 1)), gap, -4), (knock(h * 1.15, .16, k + 5, 900), gap, -5), (peak(swish(sw, 200, 1500, k + 20, .25)), .02, -12)) for k, (h, gap, sw) in enumerate(((62, .018, .25), (71, .055, .32), (56, .034, .2), (66, .009, .4)))], -19)
@make
def landing_thud(): return many("landing_thud", [mix((peak(low(pitch(trim(old("landing_thud")), r), 4500, 1)), 0, -2), (knock(h, .22, k + 40, 1100), 0, -3)) for k, (r, h) in enumerate(((1., 66), (.93, 60), (1.07, 72), (.88, 57)))], -15)

# ---------------- cars
@make
def deuren():
    shut = [part(clip(173009), .35, 1.1, .003, .3), part(clip(208695), .08, .8, .003, .3), part(clip(387983), 2.72, 3.25, .004, .2), part(clip(349846), 4.28, 5., .004, .3)]
    shut = [mix((peak(low(trim(x, -34), 5200, 1)), 0, -1), (knock(74 + 6 * k, .16, k, 700), .004, -7)) for k, x in enumerate(shut)]
    opens = [part(clip(170575), .55, 1.15, .004, .2), part(clip(387983), .3, 1.05, .004, .2), part(clip(349846), .35, 1., .004, .2)]
    heavy = [mix((peak(low(pitch(s, .72), 3200, 1)), 0, -1), (knock(52, .25, 60 + k, 600), 0, -4), (peak(modes(.3, 210, IRON, .001, k)), .01, -17)) for k, s in enumerate(shut[:3])]
    return many("autodeur_dicht", shut, -19) + many("autodeur_open", [low(x, 6500, 1) for x in opens], -25) + many("zwaar_deur", heavy, -18)
@make
def starten():
    a = low(high(raw("start_auto"), 50), 6500, 1); v = low(high(raw("start_v8"), 40), 5000, 1); motor = lambda n, r, s: _idle(n, r, s)
    crank = part(raw("start_auto"), .0, 1.02, .01, .05); g = rng("st")
    diesel = mix((peak(low(pitch(crank, .7), 2600, 1))[:int(1.0 * SR)], 0, -6), (_idle("vracht", (420, 1150, 600), 1.8), .82, -1)); bike = mix((peak(low(pitch(crank, 1.25), 5000, 1))[:int(.42 * SR)], 0, -9), (_idle("cross", (1600, 3600, 1700), 1.5), .32, -1))
    car = mix((peak(crank), 0, -5), (_idle("klein", (700, 2100, 880), 1.7), .88, -2)); vee = mix((peak(low(pitch(crank, .86), 4200, 1))[:int(.75 * SR)], 0, -6), (_idle("v8", (650, 2400, 720), 1.8), .62, 0), (peak(low(v[:int(1.2 * SR)], 1800, 1)), .6, -9))
    off = [mix((_idle(n, (r, r * .5, r * .12), .55) * env(.55, (0, 0), (.2, -3), (.55, -40)), 0, 0), (knock(70, .14, k, 600), .3, -11)) for k, (n, r) in enumerate((("klein", 850), ("sport", 880), ("v8", 760)))]
    t = T(1.1); f = 180 + 420 * (t / 1.1) ** .6; ev = sum(lin(-7 * k) * np.sin(2 * np.pi * (k + 1) * np.cumsum(f) / SR) for k in range(4)) * env(1.1, (0, -40), (.15, -3), (.8, -4), (1.1, -45)); ev = mix((ev, 0, -4), (modes(.9, 660, BAR, .006, 1), .05, -9), (modes(.9, 990, BAR, .006, 2), .22, -9))
    fade = lambda x: tidy(x, .003, .8)
    return many("start_auto", [fade(car), fade(peak(a[:int(2.7 * SR)]))], -20) + many("start_v8", [fade(vee), fade(peak(v[:int(2.6 * SR)]))], -18) + many("start_diesel", [fade(diesel)], -18) + many("start_motor", [fade(bike)], -20) + many("motor_uit", off, -23) + many("stroom_aan", [low(ev, 3000, 1)], -27)
def _idle(name, rpms, s):
    """The engine of the tables, running up and coming to rest."""
    import wave as w
    x = read(OUT / f"motor_{name}.wav"); b = (OUT / f"motor_{name}.wav").read_bytes(); i = b.index(b"klnk") + 12; rows = [struct.unpack_from("<ffIII", b, i + 20 * k) for k in range(struct.unpack_from("<I", b, i - 4)[0])]
    t = T(s); r = np.interp(t, (0, s * .22, s), rpms); y = np.zeros(len(t)); W = np.zeros(len(t)); cyc = np.cumsum(r) / 120 / SR; pull = [q for q in rows if q[4]]; lr = np.log2(r)
    for k, (rpm, c, a, n, _) in enumerate(pull):
        lo = np.log2(pull[k - 1][0]) if k else -99; hi = np.log2(pull[k + 1][0]) if k + 1 < len(pull) else 99; m = np.log2(rpm); g = np.where(lr <= m, np.clip((lr - lo) / (m - lo), 0, 1), np.clip((hi - lr) / (hi - m), 0, 1))
        if g.max() <= 0: continue
        y += g * np.interp((cyc % c) / c * n, np.arange(n + 1), np.append(x[a:a + n], x[a]))
    return peak(y * (.55 + .45 * np.clip(r / max(rpms), 0, 1)) * np.minimum(1, t / .05))
@make
def lucht():
    x = raw("remlucht_reeks"); y = clip(234782); r = []
    for k, (a, hold, q, cut) in enumerate(((.3, .10, .22, 2900), (1.1, .16, .3, 2400), (1.9, .06, .16, 3400), (2.6, .13, .26, 2600))):
        s = .75; t = T(s); e = np.where(t < hold, 1, np.exp(-(t - hold) / q)) * np.minimum(1, t / .006); p = low(x[int(a * SR):int((a + s) * SR)], cut, 2) * e; r.append(mix((peak(p), 0, -2), (knock(95, .07, k, 1500), 0, -10), (peak(band(noise(s, k), 250, 1100, 1) * e), 0, -12)))
    return many("remlucht", r, -22)
@make
def turbo():
    x = raw("turbo_af_reeks"); r = []
    for k, (f0, f1, s) in enumerate(((34, 20, .55), (40, 24, .42), (30, 17, .68), (37, 22, .5))):
        t = T(s); ph = np.cumsum(np.interp(t, (0, s), (f0, f1))) / SR; gate = np.clip(np.sin(2 * np.pi * ph) * 1.4 + .35, 0, 1); e = np.exp(-t / (s * .42)) * np.minimum(1, t / .008); a = 1.1 + .45 * k
        p = low(band(x[int(a * SR):int((a + s) * SR)], 350, 2600, 1), 3600, 1); r.append(mix((peak(p * (.35 + .65 * gate) * e), 0, 0), (np.sin(2 * np.pi * np.cumsum(np.interp(t, (0, s), (2100, 900))) / SR) * e * (.3 + .7 * gate), 0, -21)))
    return many("turbo_af", r, -24)
@make
def plof():
    r = []
    for k in range(8):
        g = rng(f"plof{k}"); s = .2; t = T(s); h = 78 * 1.095 ** ((k * 5) % 8); q = g.uniform(.007, .024); n = g.standard_normal(len(t)); p = np.exp(-t / q) * np.minimum(1, t / .0007); y = np.sin(2 * np.pi * (h * t + 26 * h * t * np.exp(-t / .004) * .02)) * np.exp(-t / .028) + 1.1 * low(n, 1500, 1) * p + .3 * band(n, 1500, 4200, 1) * np.exp(-t / (q * .45))
        for d, a in ((.0044, -.5), (.0089, .27), (.0131, -.15)): m = int(d * SR); y[m:] += a * y[:-m]           # the pipe answers
        y = low(y, g.uniform(1400, 3600), 1)
        if k % 3 == 2: m = int(g.uniform(.03, .06) * SR); y[m:] += .6 * y[:-m]                                                      # some come in pairs
        r.append(tidy(y, .0005, .06))
    return many("plof", r, -19)
@make
def schakel(): return many("schakel", [low(mix((knock(h, .07, k, 1400), 0, 0), (modes(.12, i, IRON, .0006, k), .004, m), (knock(h * .75, .05, k + 9, 900), at, -6)), 3800, 1) for k, (h, i, m, at) in enumerate(((135, 520, -13, .045), (118, 640, -10, .07), (156, 430, -16, .03), (127, 760, -12, .058)))], -24)
@make
def veer():
    x = raw("veer_reeks"); o = [.12, .72]; r = []
    for k, (at, p) in enumerate(((.05, 1.), (.52, 1.), (.05, .86), (.52, 1.14))):
        b = part(x, at, at + .55, .003, .3); r.append(mix((peak(low(pitch(trim(b, -26), p), 3000, 1)), 0, -2), (boom(78 * p, 40, .4, .09), 0, -2), (peak(low(swish(.25, 300, 1600, k + 70, .2), 1600, 1)), .05, -15)))
    return many("veer", r, -16)

# ---------------- wheels, wind and water that go on
def steady(a, b, s, seed, tilt=-3., o=1, sway=.0):
    n = int(s * SR); g = rng(seed); f = np.fft.rfftfreq(n, 1 / SR); X = np.fft.rfft(g.standard_normal(n)) * (np.maximum(f, 20) / 500) ** (tilt / 6.02) / np.sqrt(1 + (a / np.maximum(f, .1)) ** (2 * o)) / np.sqrt(1 + (f / b) ** (2 * o)); y = np.fft.irfft(X, n); y /= y.std()
    if sway: q = np.fft.irfft(np.fft.rfft(g.standard_normal(n)) * (f > 0) / (1 + (f / .7) ** 4), n); y *= np.clip(1 + sway * q / q.std(), .2, 3)
    return y * .1
@make
def banden():
    s = 6.; r = ring("band_rol", steady(55, 850, s, "rol", -4) + .5 * steady(250, 1900, s, "rol2", -3, 1, .15) + .25 * peak(texture(band(old("road_roll"), 90, 1600, 1), s, .3, 5, "rr")), -24)
    g = low(raw("band_grind"), 6500, 1); grit = texture(g, s, .11, 9, "grind", rate=(.8, 1.15)); pebbles = [part(high(g, 500), max(0, t - .004), t + .07, .001, .04) for t in onsets(g, .05, 9, (900, 9000))[:40]]; peb = sprinkle(pebbles, s, 170, None, "peb", (.7, 1.3), 6, loop=True) if pebbles else 0
    r += ring("band_grind", peak(grit) * lin(-3) + peak(peb) * lin(-6) + .5 * steady(60, 500, s, "gr", -4), -23)
    gr = clip(48248); blades = [part(band(gr, 500, 7000, 1), t, t + .12, .004, .06) for t in onsets(high(gr, 500), .18, 7)[:20]]; r += ring("band_gras", steady(60, 520, s, "gs", -4) + .55 * steady(700, 3800, s, "gs2", -4, 1, .3) + peak(sprinkle(blades, s, 60, None, "bl", (.7, 1.2), 5, loop=True)) * .16, -25)
    r += ring("band_sneeuw", texture(low(raw("band_sneeuw"), 5200, 1), s, .16, 7, "sn", rate=(.85, 1.1)) + .25 * steady(60, 400, s, "sn2", -4), -24)
    r += ring("band_zand", peak(texture(low(raw("band_grind"), 1500, 1), s, .14, 8, "zd", rate=(.6, .85))) * .4 + steady(300, 2600, s, "zd2", -5, 1, .2) + .8 * steady(55, 380, s, "zd3", -4), -25)
    m = low(raw("band_modder"), 4200, 1); r += ring("band_modder", peak(texture(m, s, .2, 6, "mo", rate=(.75, 1.05))) * .6 + .5 * steady(60, 420, s, "mo2", -4), -24)
    drops = [part(high(clip(i), 700), 0, .12, .001, .05) for i in (164593, 164594, 166967, 166980)]; r += ring("band_nat", steady(900, 5200, s, "nat", -2.5, 1, .12) + peak(sprinkle(drops, s, 150, None, "nd", (.8, 1.6), 6, loop=True)) * .12, -27)
    r += ring("band_schuif", peak(texture(g, s, .09, 10, "sch", rate=(.6, .9))) * .5 + steady(120, 1500, s, "sch2", -3, 1, .35), -23)
    return r
@make
def piep():
    # Rubber sings: two tyres that stick and slip, each a rough tone with its overtones, never quite steady; over it the rush of the recording.
    s = 6.; n = int(s * SR); f = np.fft.rfftfreq(n, 1 / SR); g = rng("piep"); slow = lambda hz, k: (lambda q: q / q.std())(np.fft.irfft(np.fft.rfft(rng(f"p{k}").standard_normal(n)) * (f > 0) / (1 + (f / hz) ** 4), n)); y = np.zeros(n)
    for k, (h, a) in enumerate(((592, 0), (741, -3), (1033, -9))):
        drift = 1 + .013 * slow(3., k) + .004 * slow(35., k + 9); ph = np.cumsum(h * drift) / SR; ph += (np.round(ph[-1]) - ph[-1]) * np.arange(n) / n; y += lin(a) * sum(lin(d) * np.sin(2 * np.pi * o * ph + o) for o, d in ((1, 0), (2, -8), (3, -17))) * np.clip(1 + .35 * slow(5., k + 3) + .25 * slow(60., k + 6), .1, 2.5)
    x = band(raw("band_piep"), 300, 3800, 1); return ring("band_piep", dull(y / y.std() + .6 * (lambda q: q / q.std())(texture(x, s, .35, 5, "pp")) + .45 * steady(500, 2600, s, "pn", -2) / .1 * 1., 3600, 1), -21)
@make
def wind():
    s = 8.; n = int(s * SR); f = np.fft.rfftfreq(n, 1 / SR); g = rng("wind"); slow = lambda hz, k: (lambda q: q / q.std())(np.fft.irfft(np.fft.rfft(rng(f"w{k}").standard_normal(n)) * (f > 0) / (1 + (f / hz) ** 4), n))
    base = steady(60, 700, s, "wa", -4) * (1 + .22 * slow(1.5, 1)) + .7 * steady(500, 5000, s, "wb", -4.5) * np.clip(1 + .3 * slow(2.5, 2), .2, 2); howl = band(noise(s, "h"), 380, 620, 3); howl = loop(np.concatenate([howl, howl[:SR]]), s, 1.); base += .14 * howl[:n] / howl.std() * np.clip(slow(.8, 3), 0, 2) * .1
    r = ring("wind_rit", base, -22)
    burn = texture(low(old("fire_burn"), 2600, 1), 4., .3, 5, "brand"); m = int(4 * SR); fl = np.fft.rfftfreq(m, 1 / SR); q = np.fft.irfft(np.fft.rfft(rng("fl").standard_normal(m)) * (fl > 0) / (1 + (fl / 11) ** 4), m); r += ring("brander", (peak(burn) * .5 + steady(70, 900, 4., "br", -4) * 2.2) * (1 + .16 * q / q.std()), -19)
    t = T(1.); r += ring("achteruit", low(sum(lin(d) * np.sin(2 * np.pi * h * t) for h, d in ((880, 0), (1760, -16), (2640, -26))) * np.clip(np.minimum(t / .02, (.42 - t) / .03), 0, 1), 3000, 1), -24)
    return r
@make
def boot():
    s = 6.; w = low(high(clip(119501), 200), 6500, 1); st = texture(w, s, .22, 6, "boeg"); lap = clip(139769); drops = [part(high(clip(i), 300), 0, .4, .002, .2) for i in (164591, 164592, 164593, 143257)]
    r = ring("boeg", peak(st) * .45 + steady(90, 1300, s, "bw", -4, 1, .4) * 1.3 + peak(sprinkle(drops, s, 30, None, "bd", (.6, 1.1), 6, loop=True)) * .2, -23)
    sp = old("splash_small"); return r + many("romp_klap", [mix((boom(88 - 7 * k, 42, .35, .08), 0, 0), (peak(low(pitch(trim(sp), .7 + .08 * k), 3800, 1))[:int(.7 * SR)], .012, -7), (peak(swish(.4, 250, 2600, k, .12)), .01, -9)) for k in range(4)], -19)

if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    import maak2, maak3, maak4, maak5, maak6, maak7, maak8, maak9, maak10, maak11, maak12          # the bangs and bells of the game; the places
    ALL.update(maak2.ALL); ALL.update(maak3.ALL); ALL.update(maak4.ALL); ALL.update(maak5.ALL); ALL.update(maak6.ALL); ALL.update(maak7.ALL); ALL.update(maak8.ALL); ALL.update(maak9.ALL); ALL.update(maak10.ALL); ALL.update(maak11.ALL); ALL.update(maak12.ALL); want = sys.argv[2:] or list(ALL); done = []
    with ProcessPoolExecutor(2) as pool: jobs = [(n, pool.submit(ALL[n])) for n in want]
    for n, j in jobs:
        try: done += j.result()
        except Exception as e: import traceback; print(n, "FAILED", repr(e), traceback.format_tb(e.__traceback__)[-1].strip()[:200])
    groups = {}
    for k, y in done:
        l, a = loud(y); b = re.sub(r"_\d$", "", k); groups.setdefault(b, []).append((k, y, l))
    for b, g in groups.items():
        like = likeness([y for _, y, _ in g]) if len(g) > 1 else None; top = max(like[i, j] for i in range(len(g)) for j in range(i)) if like is not None else 0
        print(f"{b:16s} x{len(g)}  {np.mean([len(y) for _, y, _ in g]) / SR:5.2f}s  loudest {np.mean([l for *_, l in g]):6.1f}  peak {max(db(np.abs(y).max()) for _, y, _ in g):5.1f}  centre {np.mean([centre(y) for _, y, _ in g]):5.0f}" + (f"  alike {top:.2f}" if len(g) > 1 else f"  seam {seam(g[0][1]):.0f}"))
    if sys.argv[1] != "-": picture(done, sys.argv[1], cols=7, w=270, h=125)
