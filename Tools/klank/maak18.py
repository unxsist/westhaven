# The harbour works asked for six more: the winch, a net that comes up, a crab, an octopus, a bicycle that rides off, the rocket from far away.
from maak15 import *
from maak13 import own, cave, drop
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def lier():
    s = 1.25; n = int(s * SR); b = np.zeros(n)
    for i in range(10): ring(b, mix((modes(.12, 640 * (1 + .03 * (i % 3)), IRON, .0008, f"li{i % 5}"), 0, 0), (knock(190, .05, f"lk{i % 5}", 1400), 0, -3)), i * .125, -1.5 * (i % 2))
    m = steady(70, 420, s, "lm", -4, 1)
    return [save("haven_lier", dull(peak(b) + .16 * peak(m), 2600, 1), -23, circle=True)]
@make
def net():
    def up(i):
        g = rng(f"ne{i}"); s = 2.2; w = peak(swish(s, 260, 2600, f"nw{i}", .16)) * env(s, (0, -6), (.25, 0), (.9, -9), (s, -30)); sp = peak(low(own("splash_small"), 1800, 1)); dr = np.zeros(int(s * SR) + SR)
        for t in np.sort(.35 + 1.75 * g.random(46) ** .8): a = int(t * SR); q = drop(g.uniform(420, 1250), .018, 1.5) * lin(-4 - 12 * t / s - 6 * g.random()); dr[a:a + len(q)] += q
        return near(low(mix((cap(sp, 1.2, .8), 0, -3), (w, .05, -4), (peak(dr), 0, -7)), 2600, 1), .5, -16)
    return many("haven_net", [up(i) for i in range(2)], -21)
@make
def krab():
    def snap(f, k): return mix((modes(.07, f, WOOD, .0008, k), 0, 0), (knock(f * .45, .04, k, 2200), 0, -5))
    def grom(i): return hum(.34, ((0, 190 + 14 * i), (.12, 215 + 14 * i), (.34, 150 + 10 * i)), 640, f"kg{i}", .35)
    def crab(i): v = 1 + .08 * i; t = ((0, 900), (.13, 700), (.25, 960)) if i != 1 else ((0, 820), (.09, 980), (.22, 700)); return mix(*[(snap(f * v, f"ks{i}{j}"), a, -1.5 * (j == 1)) for j, (a, f) in enumerate(t)], (peak(flutter(grom(i), 21, .5, f"kf{i}")), .36, -3))
    return many("haven_krab", [near(low(crab(i), 3200, 1), .2, -20) for i in range(3)], -24)
@make
def octopus():
    def ha(j, f, s=.30): return peak(hum(s, ((0, f * 1.18), (s * .4, f * 1.05), (s, f * .86)), 360, f"oh{j}{int(f)}", .3))
    lach = mix(*[(ha(j, 104 - 5 * j), .1 + .31 * j, -1.2 * abs(j - 1.5)) for j in range(5)], (pops(2.2, 26, 180, 640, "obub", .04), 0, -7))
    neur = mix((peak(hum(2.1, ((0, 92), (.5, 110), (1.05, 98), (1.5, 123), (2.1, 92)), 330, "oneu", .2)), 0, 0), (pops(2.1, 12, 200, 560, "obu2", .05), 0, -9))
    return many("haven_octopus", [cavern(peak(x), 1.2, -13, 900) for x in (lach, neur)], -21)
@make
def fiets():
    bel = own("wagen_fiets_bel") if (OUT / "wagen_fiets_bel.wav").exists() else old("bike_bell"); g = rng("hf"); r = np.zeros(int(1.5 * SR))
    for i, t in enumerate(np.arange(.18, 1.35, .085)): a = int((t + .012 * g.random()) * SR); q = modes(.09, 1180 * (1 + .12 * g.random()), IRON, .001, f"hr{i % 6}") * lin(-3 * (i % 3) - 5 * t); r[a:a + len(q)] += q[:len(r) - a]
    x = mix((cap(peak(bel), 1.1, .6), 0, 0), (peak(low(r, 2400, 1)), 0, -8)); s = len(x) / SR
    return [save("haven_fietsbel", near(low(x * env(s, (0, 0), (s * .6, -4), (s, -20)), 3000, 1), .5, -16), -23)]
@make
def ver():
    s = 14.; a = low(band(noise(s + 1, "rv1"), 26, 170, 1), 120, 1)[:int(s * SR)]; t = T(s); slow_ = low(np.abs(noise(s, "rv2")), 1.1, 2); slow_ = slow_ / slow_.max(); cr = low(noise(s, "rv3"), 420, 2) * np.clip(low(np.abs(noise(s, "rv4")), 9, 2) * 9 - 1.6, 0, 1)
    b = (peak(a) * (.55 + .6 * slow_) + .22 * peak(cr)) * env(s, (0, -44), (3.6, -4), (5.5, 0), (8.5, -4), (s, -46))
    return [save("raket_ver", hall(b, 3.4, -9, 260, .12), -24)]
if __name__ == "__main__":
    for n_ in sys.argv[1:] or ALL: print(n_, len(ALL[n_]()))
