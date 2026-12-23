# The countries that sounded the same by night as by day: their own night now, and the steppe a voice of its own. Everything out of what is there; nothing bought.
from maak13 import *
from maak14 import cavern
ALL = {}
def make(f): ALL[f.__name__] = f; return f
S = 28.
air = lambda seed, a, b, sw=.4, hz=.12, tilt=-4: peak(steady(a, b, S, seed, tilt, 1)) * swell(S, hz, sw, seed + "s", .1)
def bells(notes, seed, every, long, gap=0.):
    "Glass far away: single soft notes that come up slowly and go again, never two of the same after each other."
    y = np.zeros(int(S * SR)); q = rng(seed); t = q.uniform(0, 1.); was = -1
    while t < S - gap:
        k = q.choice([i for i in range(len(notes)) if i != was]); was = k; s = long * q.uniform(.8, 1.3); u = np.arange(int(s * SR)) / SR; f = notes[k] * q.uniform(.998, 1.002)
        z = (np.sin(2 * np.pi * f * u) + .5 * np.sin(2 * np.pi * f * 1.0035 * u + 1) + .16 * np.sin(2 * np.pi * 2.01 * f * u)) * np.sin(np.pi * np.minimum(1, u / s)) ** 1.6
        ring(y, z, t, -8 * q.random()); t += every * q.uniform(.6, 1.5)
    return peak(y)
def chirps(f, pulses, rate, each, every, seed, spread=.02):
    "One cricket: a few pulses, a rest, again; a little uneven."
    y = np.zeros(int(S * SR)); q = rng(seed); t = q.uniform(0, every)
    while t < S:
        for i in range(pulses):
            u = np.arange(int(each * 3 * SR)) / SR; ring(y, np.sin(2 * np.pi * f * u) * np.sin(np.pi * np.minimum(1, u / (each * 1.6))) ** 2, t + i / rate + q.normal(0, .001), -5 * (i == 0) - 2 * q.random())
        t += every * q.uniform(1 - spread * 8, 1 + spread * 8)
    return peak(y)
def crickets(seed, base, count):
    "A field of them: some near, most far, every one its own pitch and pace."
    q = rng(seed); y = 0
    for i in range(count): y = y + lin(-3 - 13 * i / count) * chirps(base * q.uniform(.88, 1.12), int(q.integers(2, 5)), q.uniform(17, 26), .021, q.uniform(.62, 1.5), f"{seed}{i}")
    return peak(y)
@make
def noordnacht():
    r = []
    lucht = bells((440., 659.3, 880., 987.8, 1318.5), "nl", 2.6, 6.); stil = air("tn", 80, 240, .5, .1); fluit = peak(steady(520, 760, S, "tn2", -3, 3)) * swell(S, .1, .9, "tn3", 0)
    r += bed("bed_toendra_nacht", dull(.62 * stil + .13 * fluit + .20 * lucht, 2400, 1), -26, hp=90)
    rijp = peak(pops(S, 210, 2300, 4300, "rijp", .008, 1.02)); dons = air("sn", 70, 190, .35, .08)
    k0 = low(high(raw("staal_kreun"), 60, 1), 700, 1); kraak = np.zeros(int(S * SR)); q = rng("snk")
    for _ in range(3): ring(kraak, tidy(peak(pitch(part(k0, .2, 2.2), q.uniform(.45, .6))), .6, .9), q.uniform(0, S), -6 * q.random())
    r += bed("bed_sneeuw_nacht", dull(.8 * dons + .06 * low(rijp, 3400, 1) + .10 * peak(kraak) + .07 * bells((523.3, 784., 1046.5), "sl", 7., 5.), 2600, 1), -28, hp=70)
    return r
@make
def veldnacht():
    r = []
    gras = peak(steady(420, 1900, S, "st", -4, 1)) * swell(S, .24, .75, "st1", .05); laag = air("st2", 90, 420, .5, .1); halm = grains(low(high(clip(424740), 700, 2), 4200, 1), S, "st3", 1.5, 4)
    r += bed("bed_steppe", dull(.62 * gras + .5 * laag + .13 * halm * swell(S, .24, .9, "st1", .02), 3400, 1), -24, hp=130)
    r += bed("bed_steppe_nacht", dull(.6 * laag + .2 * gras + .19 * crickets("stn", 2700, 6), 3600, 1), -25, hp=120)
    # the heath by night: the long even song of the bush crickets, low and soft
    sirr = band(noise(S, "hsir"), 2500, 3300, 2) * (.55 + .45 * np.sin(2 * np.pi * round(23 * S) / S * T(S))); sirr = loop(np.concatenate([sirr, sirr[:SR * 2]]), S, 1.) if len(sirr) < S * SR else sirr
    r += bed("bed_heide_nacht", dull(.5 * air("hn", 130, 620, .5, .12) + .12 * peak(sirr) * swell(S, .09, .6, "hn2", .1) + .16 * crickets("hnk", 2250, 4), 3200, 1), -25, hp=130)
    return r
@make
def bosnacht():
    r = []
    drop_ = [low(own(k), 2600, 1) for k in ("druppel", "druppel_2", "druppel_3")]; y = np.zeros(int(S * SR)); q = rng("rn")
    for _ in range(15): ring(y, peak(pitch(drop_[q.integers(3)], q.uniform(.5, .9))), q.uniform(0, S), -14 * q.random())
    for i in range(3):      # little tree frogs, each its own bell note, far apart
        t = q.uniform(0, 2); f = (1180., 1400., 1575.)[i]
        while t < S: ring(y, .5 * drop(f, .05, 1.04), t, -7 - 5 * q.random()); t += q.uniform(1.6, 3.4)
    wet = hall(y, 2.8, -1, 1700, .05); w = wet[:len(y)].copy(); w[:len(wet) - len(y)] += wet[len(y):][:len(y)]
    r += bed("bed_reuzen_nacht", dull(.8 * air("rn1", 60, 300, .4, .08) + .42 * peak(w), 2400, 1), -25, hp=75)
    palm = grains(low(high(raw("palmblad"), 300, 1), 2600, 1), S, "pn", 2.4, 4)
    r += bed("bed_palm_nacht", dull(.34 * palm * swell(S, .13, .8, "pn1", .03) + .4 * air("pn2", 120, 700, .5) + .20 * crickets("pnk", 3050, 7) + .10 * peak(pops(S, 26, 900, 1500, "pnf", .04, 1.1)), 3600, 1), -24, hp=140)
    lv = own("bed_lavaveld"); lv = np.resize(lv, int(S * SR)) if abs(len(lv) / SR - S) > .01 else lv
    r += bed("bed_lavaveld_nacht", dull(.6 * peak(low(np.concatenate([lv[-SR:], lv, lv[:SR]]), 900, 1)[SR:-SR]) + .45 * air("ln", 45, 130, .5, .07), 1800, 1), -25, hp=60)
    return r
@make
def stadnacht():
    "Both cities late at night: the wash of streets far off, a sign that hums, once in a while something small that echoes between the walls."
    ver = grains(high(raw("stad_nacht"), 70, 1), S, "sc", 3.6, 3); laag = air("sc1", 60, 340, .35, .07); q = rng("sc2")
    zoem = sum(lin(-6 * i) * np.sin(2 * np.pi * 100 * k * T(S) + i) for i, k in enumerate((1, 2, 3, 5))) * swell(S, .1, .5, "sc3", .2)
    klein = np.zeros(int(S * SR))
    for _ in range(4): ring(klein, peak(low(pitch(own("uithangbord"), q.uniform(.7, .9)), 1500, 1)), q.uniform(0, S), -8 * q.random())
    wet = hall(klein, 2.6, -1, 1500, .06); w = wet[:len(klein)].copy(); w[:len(wet) - len(klein)] += wet[len(klein):][:len(klein)]
    return bed("bed_stad_nacht", dull(.62 * ver + .5 * laag + .045 * peak(zoem) + .12 * peak(w), 2800, 1), -23, hp=110)
@make
def nachtzwaluw():
    "The nightjar of the heath: a long churr on one note that drops a little and comes back."
    def churr(i):
        q = rng(f"nz{i}"); s = 5.5; y = np.zeros(int((s + .4) * SR)); t = 0.; f, rate = 1720. * (1 + .04 * i), 38.
        turn = np.cumsum(q.uniform(.7, 1.7, 9))
        while t < s:
            k = np.searchsorted(turn, t) % 2; p = np.arange(int(.02 * SR)) / SR; ff = f * (.86 if k else 1.); z = np.sin(2 * np.pi * ff * p) * np.sin(np.pi * p / .02) ** 1.5; a = int(t * SR); y[a:a + len(z)] += z * (1 + .12 * q.normal()); t += 1 / (rate * (.8 if k else 1.))
        return cavern(low(peak(y) * env(s + .4, (0, -30), (.7, 0), (s - .9, -1), (s + .4, -45)), 2500, 1), 1.4, -13, 1500)
    return many("nachtzwaluw", [churr(i) for i in range(2)], -24)
if __name__ == "__main__":
    import sys
    for k in sys.argv[1:] or ALL: print(k, *(x[0] for x in ALL[k]()), flush=True)
