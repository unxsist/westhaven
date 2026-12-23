# The seat of his car (asked for in notes/stuur-wiel.md), and second and third takes of what still had one recording only.
from maak2 import *
import vragen
def give(key, sounds, lufs):
    r = []
    for i, s in enumerate(sounds): k = key + (f"_{i + 1}" if i else ""); r.append(save(k, s, lufs)); save(k, s, lufs, sr=24000, where=vragen.GIVE)
    return r
def glide(s, *points):
    t = T(s); f = np.interp(t, [p[0] for p in points], [p[1] for p in points]); return np.sin(2 * np.pi * np.cumsum(f) / SR)
def beside(key, sounds, cut=None):
    """As loud as the first one is NOW (some of the old ones were made softer in maak4)."""
    f = OUT / f"{key}.wav"; l = loud(read(f) if f.exists() else old(key))[0]; return [save(f"{key}_{i + 2}", low(s, cut, 1) if cut else s, l, -1.5) for i, s in enumerate(sounds)]
@make
def stoel():
    w = high(raw("wisser"), 70, 1); r = []
    for i, (hz, s) in enumerate(((1500, .62), (1280, .66))):          # there and back: two strokes that differ a little
        n = band(noise(s, f"wi{i}"), 420, hz * 1.5, 1) * env(s, (0, -40), (.07, -8), (.3, -3), (s - .12, -7), (s, -50)); sq = glide(s, (0, 300), (.3, 380 + 40 * i), (s, 310)) * env(s, (0, -60), (.12, -26), (.4, -22), (s, -60))
        r.append(low(mix((n, 0, -3), (sq, 0, -2), (peak(low(part(w, .02, .5, .02, .2), 900, 1)), 0, -12), (knock(170 + 14 * i, .09, f"wk{i}", 900), s - .09, -9)), 2600, 1))
    out = give("zit_wisser", r, -26)
    out += give("zit_klik", [low(mix((knock(f, .035, f"kl{f}", 3200), 0, -3), (modes(.09, f * 2.1, WOOD, .0005, f"km{f}"), 0, -9)), 4200, 1) for f in (880, 690)], -27)
    c = trim(high(raw("radio_knop"), 200, 1), -34, -40); hiss = band(noise(.75, "ra"), 500, 3000, 1) * env(.75, (0, -60), (.06, -10), (.3, -16), (.75, -46))
    spark = noise(.6, "rs") * 0; q = rng("rq"); at = q.integers(0, len(spark) - 9, 26); spark[at] = q.choice((-1., 1.), 26) * q.uniform(.3, 1., 26); spark = low(spark, 2800, 1)
    wh = glide(.62, (0, 1900), (.2, 900), (.42, 1250), (.62, 1180)) * env(.62, (0, -50), (.06, -17), (.45, -20), (.62, -60))
    out += give("zit_radio_aan", [low(mix((peak(cap(c, .2, .1)), 0, -3), (hiss, .05, 0), (peak(spark), .08, -16), (wh, .14, 2)), 3600, 1)], -24)
    d = low(high(raw("badeend"), 250, 1), 5200, 1); on = [.03, .2, .385]
    def duck(k, q):
        x = part(d, on[k], on[k] + .17, .004, .05); wob = modes(.5, 150 * q, BAR, .002, f"du{k}") * (1 + .5 * np.sin(2 * np.pi * 13 * T(.5) * (1 - .25 * T(.5)))) * np.exp(-T(.5) / .11)
        return mix((peak(pitch(x, q)), 0, -2), (peak(wob), .1, -13), (peak(pitch(x, q * 1.12)) * 1, .2, -15))
    return out + give("zit_poppetje", [low(duck(k, q), 4600, 1) for k, q in ((0, .92), (1, .99), (2, 1.06))], -23)
@make
def nog_meer():
    k2, k3 = take("kegels_2", 5200), take("kegels_3", 5200); th = lambda f, v=-7: (boom(f, f * .55, .3, .08), .0, v)
    r = beside("pins_strike", [mix((peak(k2), 0, -1), th(90)), mix((peak(k3), 0, -1), th(100)), mix((peak(again(k2, 1.1)), 0, -1), (peak(k3), .12, -6), th(84))])
    r += beside("parachute_open", [mix((peak(take("parachute", 4200)), 0, -1), (boom(85, 45, .4, .12), .28, -9))])
    r += beside("elephant", [hall(take("olifant_2", 4200), 1.2, -14, 2600), hall(again(take("olifant_2", 4200), .88), 1.4, -14, 2400)], cut=4200)
    p = take("papegaai_2", 5000); r += beside("parrot", [p, cap(again(part(p, .35), 1.1), 1.1)], cut=5000)
    r += beside("rooster_crow", [hall(take("haan_2", 4200), .9, -15, 2600), hall(again(take("haan_2", 4000), .92), .9, -13, 2400)], cut=4200)
    g = take("achtbaan_gil", 4000); r += beside("kids_scream", [g, again(g, .93), mix((again(g, 1.07), 0, -2), (again(g, .97), .07, -5))], cut=4000)
    o = take("stadion_oeh", 3200); r += beside("stadium_ooh", [o, again(o, .92)], cut=3200)
    j = take("stadion_goal", 3600); r += beside("stadium_roar", [j, mix((again(j, .93), 0, -1), (again(j, 1.05), .05, -5))], cut=3600)
    s = take("schuifdeur", 3600); r += beside("door_slide", [s, again(s, .92)])
    return r
@make
def natte_voeten():
    """Wading: shorter and rounder than something that falls in the water, and a bit of the leg that is pulled out again."""
    r = []
    for i, (k, q) in enumerate(((2, 1.1), (3, 1.18), (4, 1.05), (5, 1.22), (6, .98), (2, .94))):
        f = OUT / f"splash_small_{k}.wav"
        if not f.exists(): continue
        x = trim(high(read(f), 140, 1), -30, -40); a = low(cap(pitch(x, q), .34, .22), 3400, 1); b = low(cap(pitch(x[::1], q * 1.35), .22, .16), 2400, 1)
        r.append(save("stap_water" + (f"_{i + 1}" if i else ""), mix((peak(a), 0, -1), (peak(b), .13, -9)), -24, -5))
    return r

def tikken():
    """The rope that slaps against a mast in the wind: loose clinks out of one recording."""
    x = high(clip(179906), 500, 2); on = onsets(x, .3, 9); return [low(tidy(part(x, t - .004, t + .5, .001, .3)), 5200, 1) for t in on if t + .5 < len(x) / SR][:10]
@make
def zeilboot():
    from maak3 import grains, slow, steady, there, air
    t = tikken(); q = rng("mast"); s = 14.; n = int(s * SR); print(len(t), "clinks")
    r = there("mast", [air(mix(*[(peak(t[int(q.integers(len(t)))]), .02 + u + q.uniform(0, .07), -q.uniform(0, 8)) for u in np.cumsum([0] + [q.uniform(.24, .6) for _ in range(m)])]), .9, -13) for m in (1, 2, 3, 2)], -25)
    def lay(y, x, at, d):                                               # round the circle
        i = (int(at * SR) + np.arange(len(x))) % n; np.add.at(y, i, x * lin(d))
    y = .55 * peak(dull(grains(high(clip(179907), 160, 1), s, "zb", 2., 4), 2400)) + .35 * peak(steady(90, 700, s, "zb2", -4, 1)); y *= .16 * np.clip(1 + .3 * slow(s, .3, "zb3"), .3, 2)
    cloth = [peak(low(high(trim(clip(i), -30, -34), 190, 2), 2800, 1)) for i in (244976, 244977)]; at = 0.
    while at < s - .3:                                                  # a loose sail flaps in little bursts
        for k in range(int(q.integers(1, 5))): lay(y, pitch(cloth[int(q.integers(2))], q.uniform(.62, .95)), at + k * q.uniform(.16, .26), -2 - q.uniform(0, 8))
        at += q.uniform(1.1, 2.6)
    for at in (2.1, 2.5, 6.9, 10.2, 10.5, 10.9): lay(y, peak(t[int(q.integers(len(t)))]), at, -19 - q.uniform(0, 5))
    return r + [save("zeil", dull(y, 5000), -23, -3, circle=True)]

@make
def nieuw_land():
    """A river, a windmill and a church, for the new shape of the island and the new city."""
    from maak3 import grains, slow, steady, bed, there
    s = 16.; b = high(clip(119501), 260, 2); r = bed("beek", dull(grains(b, s, "bk", .9, 5), 3600) + .22 * peak(steady(300, 1500, s, "bk2", -3, 1)), -21, hp=180)
    s = 12.; n = int(s * SR); y = np.zeros(n); q = rng("molen"); t = T(s)
    for k in range(8):                                                 # eight sails go by, no two the same
        m = int(1.5 * SR); w = band(noise(1.5, f"mo{k}"), 110, 620 + 60 * q.uniform(-1, 1), 1) * np.sin(np.pi * np.arange(m) / m) ** 3 * lin(-q.uniform(0, 2.5)); np.add.at(y, (int((k * 1.5 + q.uniform(-.04, .04)) * SR) + np.arange(m)) % n, w)
    y = peak(y); wood = peak(low(high(pitch(trim(old("gate_creak"), -30, -36), .52), 90, 1), 900, 2))[:int(1.8 * SR)]; wood = tidy(wood, .1, .5)
    for at, d in ((1.1, -15), (7.2, -17)): np.add.at(y, (int(at * SR) + np.arange(len(wood))) % n, wood * lin(d))
    for k in range(16): z = knock(120 + 9 * (k % 3), .12, f"mk{k}", 700); np.add.at(y, (int((k * .75 + .31) * SR) + np.arange(len(z))) % n, z * lin(-20 - 3 * (k % 2)))
    r += [save("molen", dull(y, 1900), -23, -4, 24000, circle=True)]
    k = lambda f: modes(5., f, [(.5, -5, 4.), (1., 0, 2.6), (1.19, -7, 1.9), (1.5, -13, 1.4), (2., -5, 1.6), (2.52, -16, .8), (3.01, -15, .7), (4.1, -21, .4)], .0025, "kerk")
    return r + there("kerk", [hall(low(mix((k(262.), 0, 0), (knock(190, .1, "kk", 1200), 0, -17)), 2600, 1), 2.6, -13, 1500, .08)], -18)
