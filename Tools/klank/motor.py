"""The voices of the engines. Every engine at several speeds, pulling and coasting, each a whole number of cycles, all
beginning at the same moment of the cycle: IslandKlank mixes them without beating. Built from the firing order, the lengths
of the pipes and the breath in between; the balance of the tones is pulled towards recordings of real engines (`like`)."""
import sys, struct; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *

def even_fire(n, stroke=720): return [stroke / n * i for i in range(n)]
# angle of every firing in one cycle (720 degrees; a two-stroke fires every turn, so twice), and which pipe it goes to
V8 = ([0, 90, 180, 270, 360, 450, 540, 630], [0, 1, 0, 0, 1, 0, 1, 1])                    # a crossed crank: each side burbles unevenly
V12 = (even_fire(12), [0, 1] * 6)
V10 = ([0, 72, 144, 216, 288, 360, 432, 504, 576, 648], [0, 1] * 5)
SIX = (even_fire(6), [0] * 6); FOUR = (even_fire(4), [0] * 4); FIVE = (even_fire(5), [0] * 5); THREE = (even_fire(3), [0] * 3)
BOXER = ([0, 180, 360, 540], [0, 0, 1, 1])
HOG = ([0, 315], [0, 1]); STAR7 = (even_fire(7), [0] * 7); EIGHT = (even_fire(8), [0] * 8); PUTT = ([0, 360], [0, 0]); PAIR = ([0, 180, 360, 540], [0, 1, 0, 1])      # a two-stroke fires every turn
ONE = ([0], [0]); TWO = ([0, 360], [0, 0]); TWIN = ([0, 270], [0, 0]); STAR = (even_fire(9), [0] * 9)

ENGINES = {
 # rpm layers; pipe (m), muffler (Hz, order), growl (drive), uneven (cylinder to cylinder), wild (turn to turn), air, tick
 "v12":    dict(fire=V12, rpm=(900, 1500, 2400, 3500, 4700, 6000, 7300, 8600), pipe=(.55, 1.9), muffle=(2210, 1.), growl=1.5, uneven=.13, wild=.05, air=0.198, tick=.02, intake=.5, like=["339703", "162499"], bright=2.),
 "v8":     dict(fire=V8, rpm=(680, 1050, 1600, 2300, 3200, 4200, 5300, 6400), pipe=(.8, 2.6), muffle=(1430, 1.), growl=1.9, uneven=.2, wild=.1, air=0.186, tick=.02, intake=.45, like=["339137", "205505", "119449"], bright=1.),
 "sport":  dict(fire=FIVE, rpm=(850, 1350, 2100, 3000, 4100, 5300, 6500, 7600), pipe=(.6, 2.4), muffle=(1495, 1.2), growl=1.2, uneven=.13, wild=.06, air=0.186, tick=.03, intake=.5, like=["engine_sport", "205505"], bright=0.),
 "zes":    dict(fire=(even_fire(6), [0, 1] * 3), rpm=(820, 1350, 2100, 3100, 4300, 5600, 7000, 8300), pipe=(.5, 1.6), muffle=(2080, 1.), growl=1.7, uneven=.1, wild=.05, air=0.186, tick=.05, intake=.7, like=["156204", "339703"], bright=1.),
 "kever":  dict(fire=BOXER, rpm=(780, 1200, 1800, 2600, 3600, 5000), pipe=(.45, .8), muffle=(1690, .9), growl=1.7, uneven=.22, wild=.1, air=0.26, tick=.13, intake=.35, like=["119455", "engine_sport"], bright=0.),
 "rotor":  dict(kind="rotor", rpm=(120, 190, 270, 340, 420)),
 "straal": dict(kind="straal", rpm=(3000, 4300, 5800, 7600, 10000)),
 "elektrisch": dict(kind="elektrisch", rpm=(300, 700, 1400, 2500, 4200, 6500, 9000)),
 "klein":  dict(fire=FOUR, rpm=(820, 1300, 2000, 2900, 3900, 5000, 6200), pipe=(.45, 2.8), muffle=(1040, 1.4), growl=.9, uneven=.1, wild=.06, air=0.149, tick=.04, intake=.55, like=["engine_sport", "119449"], bright=-1.),
 "f1":     dict(fire=V10, rpm=(3600, 5200, 7000, 9000, 11200, 13500, 16000), pipe=(.42, .75), muffle=(4680, .8), growl=2.2, uneven=.08, wild=.03, air=0.174, tick=0., intake=.5, like=["181187", "engine_f1"], bright=1.),
 "vracht": dict(fire=SIX, rpm=(560, 760, 1000, 1300, 1650, 2050, 2500), pipe=(.7, 3.4), muffle=(806, 1.2), growl=1.4, uneven=.16, wild=.08, air=0.248, tick=.12, intake=.3, like=["engine_truck"], bright=-1., diesel=.5),
 "trekker":dict(fire=THREE, rpm=(600, 820, 1100, 1450, 1850, 2300), pipe=(.6, 1.5), muffle=(988, 1.1), growl=1.6, uneven=.2, wild=.09, air=0.198, tick=.1, intake=.25, like=["engine_truck"], bright=0., diesel=.55),
 "cross":  dict(fire=ONE, rpm=(1500, 2300, 3300, 4500, 5900, 7400, 9000), pipe=(.5, .9), muffle=(1950, .9), growl=2., uneven=0., wild=.12, air=0.217, tick=.05, intake=.4, like=["engine_motocross", "119455"], bright=1.),
 "motor":  dict(fire=FOUR, rpm=(1300, 2200, 3400, 4900, 6700, 8700, 10800), pipe=(.45, 1.1), muffle=(2210, 1.), growl=1.5, uneven=.07, wild=.04, air=0.186, tick=.03, intake=.6, like=["156203", "156204"], bright=1.),
 "kart":   dict(fire=TWO, rpm=(1900, 2900, 4200, 5800, 7700, 9800, 12000), pipe=(.35, .7), muffle=(1950, 1.), growl=1.7, uneven=.05, wild=.07, air=0.186, tick=.02, intake=.4, like=["engine_small"], bright=-1.),
 "boot":   dict(fire=V8, rpm=(620, 950, 1450, 2100, 2900, 3800), pipe=(.6, 1.8), muffle=(728, 1.1), growl=1.3, uneven=.14, wild=.13, air=0.26, tick=.03, intake=.3, like=["boat_motor"], bright=-1., wet=.5),
 "buiten": dict(fire=FOUR, rpm=(800, 1300, 2000, 2900, 4100, 5600), pipe=(.35, 1.2), muffle=(832, 1.2), growl=1., uneven=.12, wild=.12, air=0.26, tick=.02, intake=.35, like=["boat_motor"], bright=0., wet=.55),
 "jetski": dict(fire=THREE, rpm=(1300, 2100, 3200, 4600, 6200, 8000), pipe=(.4, 1.), muffle=(1170, 1.1), growl=1.3, uneven=.08, wild=.12, air=0.26, tick=0., intake=.4, like=["boat_motor", "156204"], bright=1., wet=.5),
 "schip":  dict(fire=SIX, rpm=(150, 230, 330, 450, 600), pipe=(1.6, 5.), muffle=(338, 1.2), growl=1.1, uneven=.14, wild=.06, air=0.279, tick=.04, intake=.1, like=[], bright=0., diesel=.15, wet=.3),
 "prop":   dict(fire=SIX, rpm=(700, 1050, 1450, 1850, 2250, 2700), pipe=(.4, .6), muffle=(1430, .9), growl=1.6, uneven=.12, wild=.07, air=0.217, tick=.02, intake=.3, like=["plane_prop"], bright=0., blades=3),
 # --- the rides of the part "wagens"
 "twin":   dict(fire=HOG, rpm=(720, 1150, 1700, 2500, 3500, 4600, 5700), pipe=(.75, 1.3), muffle=(1500, 1.1), growl=1.7, uneven=.12, wild=.09, air=0.2, tick=.05, intake=.55, like=["engine_v8", "119449"], bright=0.),
 "tweetakt": dict(fire=PAIR, rpm=(1500, 2400, 3500, 4800, 6300, 8000), pipe=(.5, .9), muffle=(1450, 1.1), growl=1.5, uneven=.08, wild=.13, air=0.22, tick=.02, intake=.5, like=["engine_small"], bright=0.),
 "ster":   dict(fire=STAR7, rpm=(450, 700, 1000, 1350, 1750, 2200), pipe=(.35, .55), muffle=(1300, .9), growl=1.7, uneven=.2, wild=.13, air=0.24, tick=.05, intake=.3, like=["plane_prop"], bright=0., blades=2),
 "drag":   dict(fire=V8, rpm=(900, 1500, 2400, 3500, 4800, 6200, 7600), pipe=(.4, .5), muffle=(1750, .9), growl=2.4, uneven=.2, wild=.17, air=0.24, tick=0., intake=.6, like=["339137", "205505"], bright=-1.),
 "brommer":dict(fire=PUTT, rpm=(1000, 1500, 2200, 3100, 4200, 5400), pipe=(.6, 1.1), muffle=(1250, 1.1), growl=1.5, uneven=.05, wild=.2, air=0.2, tick=.05, intake=.45, like=["166717"], bright=0.),
 "reus":   dict(fire=V12, rpm=(420, 600, 830, 1100, 1450, 1850), pipe=(1.1, 4.4), muffle=(520, 1.2), growl=1.4, uneven=.18, wild=.09, air=0.28, tick=.07, intake=.25, like=["engine_truck"], bright=-2., diesel=.4),
 "sleep":  dict(fire=THREE, rpm=(190, 250, 320, 400, 500), pipe=(1.4, 4.2), muffle=(480, 1.1), growl=1.4, uneven=.16, wild=.09, air=0.26, tick=.07, intake=.15, like=[], bright=0., diesel=.3, wet=.3, squash=1.4),
 "acht":   dict(fire=EIGHT, rpm=(850, 1400, 2200, 3200, 4400, 5700, 7000), pipe=(.6, 1.7), muffle=(2300, .9), growl=1.9, uneven=.1, wild=.06, air=0.2, tick=.05, intake=.7, like=["156204", "339703"], bright=1.),
 "drone":  dict(kind="drone", rpm=(1500, 2100, 2900, 3800, 4800)),
}

def colour(x):
    """The balance of the tones in third octaves (dB), smooth."""
    X = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / SR); c = 40 * 2. ** (np.arange(26) / 3)
    e = np.array([10 * np.log10(X[(f > k / 1.12) & (f < k * 1.12)].sum() + 1e-9) for k in c]); e = np.convolve(np.pad(e, 2, "edge"), [.1, .2, .4, .2, .1], "valid"); return c, e - np.log10(np.mean(10 ** (e / 10))) * 10

def example(names):
    r = []
    for n in names:
        if n.isdigit() and not (WAV / f"{n}.wav").exists(): continue
        x = clip(n) if n.isdigit() else old(n); e = level(x, .1); loudest = np.flatnonzero(e > np.percentile(e, 55)); keep = np.concatenate([x[i * 4800:(i + 1) * 4800] for i in loudest]); r.append(colour(keep)[1])
    return np.mean(r, 0) if r else None

def other(name, p, rpm, pull, seconds):
    """What has no cylinders: a rotor, a jet and an electric motor. The same kind of circle: whole turns, no seam."""
    k = max(4, round(seconds * rpm / 120)); n = 2 * int(round(k * 120 / rpm * SR / 2)); f = np.fft.rfftfreq(n, 1 / SR); t = np.arange(n) / SR; g = rng(f"{name}{rpm}{pull}"); u = np.log(rpm / p["rpm"][0]) / np.log(p["rpm"][-1] / p["rpm"][0])
    ph = 2 * np.pi * k * np.arange(n) / n; hiss = lambda a, b, o=1: np.fft.irfft(np.fft.rfft(g.standard_normal(n)) / np.sqrt(1 + (a / np.maximum(f, .1)) ** (2 * o)) / np.sqrt(1 + (f / b) ** (2 * o)), n); unit = lambda x: x / (x.std() + 1e-12)
    if p["kind"] == "rotor":     # four blades, two turns in a cycle: eight slaps, no two quite alike
        y = np.zeros(n); air = np.zeros(n); s = .0052 if pull else .009
        for i in range(k * 8):
            at = int((i + g.normal(0, .012)) * n / (k * 8)); a = 1 + .16 * np.cos(np.pi * i / 2) + g.normal(0, .07); m = np.arange(int(.075 * SR)) / SR; b = np.sin(2 * np.pi * m / (s * 2.6)) * np.exp(-m / s) * a; y[(at + np.arange(len(m))) % n] += b; air[(at + np.arange(len(m))) % n] += np.exp(-m / .028) * a
        y = unit(np.fft.irfft(np.fft.rfft(y) / np.sqrt(1 + (f / (620 if pull else 260)) ** 2), n)) * (1. if pull else .7); y = y + unit(hiss(180, 1500)) * (.18 + .82 * air / air.max()) * (.55 if pull else .5) + unit(hiss(500, 2600)) * .07
    elif p["kind"] == "straal":  # a wide warm roar, and over it the fan
        roar = unit(hiss(50, 240 + 500 * u)) * (1. if pull else .55) + unit(hiss(300, 1300 + 1500 * u)) * (.42 if pull else .3); q = np.fft.irfft(np.fft.rfft(g.standard_normal(n)) / (1 + (f / 6) ** 4), n); roar *= 1 + .1 * unit(q)
        wob = .5 * unit(np.fft.irfft(np.fft.rfft(g.standard_normal(n)) / (1 + (f / 5) ** 4), n)); fan = sum(lin(d) * np.sin(o * ph + wob * o * .02 + j) for j, (o, d) in enumerate(((14, 0), (15, -12), (13, -13), (28, -9), (42, -17), (7, -9)))); y = roar + fan * (.1 + .09 * u) * (1. if pull else 1.35)
    elif p["kind"] == "drone":   # four propellers as big as cart wheels, none quite as fast as the other
        y = np.zeros(n); at = np.arange(n) / n
        for i, d in enumerate((0, 1, 2, -1)):
            q = 2 * np.pi * (k + d) * at * 2 + i * 1.7; y += sum(np.cos(h * q + h * i) / h ** (1.25 if pull else 1.5) for h in range(1, 13)) * (1 + .1 * i)
        gust = hiss(260, 2400); beat_ = 1 + .55 * np.cos(2 * np.pi * k * 2 * at); y = unit(np.fft.irfft(np.fft.rfft(y) / np.sqrt(1 + (f / (900 + 900 * u)) ** 2), n)) * (1. if pull else .7) + unit(gust * beat_) * (.2 + .1 * u)
    else:                        # it hums and sings: warm orders, a little breath
        wob = .4 * unit(np.fft.irfft(np.fft.rfft(g.standard_normal(n)) / (1 + (f / 4) ** 4), n)); y = sum(lin(d) * np.sin(o * ph + wob * o * .012 + j * 1.3) for j, (o, d) in enumerate(((4, -5), (8, 0), (12, -11), (16, -8), (24, -15), (32, -20), (48, -27)))); y = unit(y) + unit(hiss(200, 900 + 1800 * u)) * (.16 + .2 * u); y = np.fft.irfft(np.fft.rfft(y) / np.sqrt(1 + (f / 1500) ** 3), n)
    y = np.fft.irfft(np.fft.rfft(y) / np.sqrt(1 + (30 / np.maximum(f, .1)) ** 4), n); return y * lin((-18 - (6 if p["kind"] != "elektrisch" else 9) * (1 - u) - (0 if pull else 5)) - _loud(y)), k * SR / n * 120, k

def layer(name, p, rpm, pull, seconds, tint=None):
    if "kind" in p: return other(name, p, rpm, pull, seconds)
    angles, pipes = p["fire"]; k = max(4, round(seconds * rpm / 120)); n = 2 * int(round(k * 120 / rpm * SR / 2)); fc = k * SR / n; f = np.fft.rfftfreq(n, 1 / SR); w = 2j * np.pi * f
    g = rng(f"{name}{rpm}{pull}"); G = rng(name); top = p["rpm"][-1]; u = np.log(rpm / p["rpm"][0]) / np.log(top / p["rpm"][0]); load = 1. if pull else .25
    idle = max(0., 1 - u * 3); cyl = 1 + p["uneven"] * G.normal(0, 1, len(angles)); late = G.normal(0, .004 * len(angles) ** .3, len(angles)) * (p["uneven"] * 5)
    P = np.zeros((2, n)); beat = np.zeros(n); mech = np.zeros(n)
    for c in range(k):
        for i, (a, b) in enumerate(zip(angles, pipes)):
            wild = p["wild"] * (1 + 1.6 * idle + (.8 if not pull else 0)); at = (c + a / 720 + late[i] / len(angles) + g.normal(0, .0012 + .01 * wild / len(angles))) * n / k; s = cyl[i] * max(.1, 1 + g.normal(0, wild * 1.2)); j = int(np.floor(at)); q = at - j
            P[b, j % n] += s * (1 - q); P[b, (j + 1) % n] += s * q; beat[j % n] += s
            for v in (.31, .55): m = int(at + v * n / k / len(angles) + g.normal(0, 8)); mech[m % n] += g.uniform(.4, 1.)
    # One puff of the exhaust: it jumps up, blows down, and draws a little back. Pulling, it is steeper.
    rise = (.00016 if pull else .0007) * (1 + .8 * idle); fall = .0006 + .035 / (fc * 2 * max(1, len(angles)) ** .35); t = np.arange(n) / SR
    puff = (1 - np.exp(-t / rise)) * np.exp(-t / fall) - .32 * np.exp(-t / (fall * 2.4)) * (1 - np.exp(-t / fall)); Q = np.fft.rfft(puff)
    total = 0
    for b in range(2):
        if not P[b].any(): continue
        X = np.fft.rfft(P[b]) * Q; head, tail = p["pipe"]; head *= 1 + .09 * b; tail *= 1 + .05 * b
        for L, r, soft in ((head, .5, 2600), (tail, .62, 1500), (tail * .37, .3, 2200)): X = X * (1 - r * .5) / (1 + r / np.sqrt(1 + (f / soft) ** 2) * np.exp(-w * 2 * L / 430))
        total = total + X * np.exp(-w * (.0011 * b))
    x = np.fft.irfft(total, n); x /= np.sqrt((x ** 2).mean()) + 1e-12
    drive = p["growl"] * (.55 + .75 * u) * (1. if pull else .5); x = np.tanh(x * drive * .6 + .18 * drive) ; x -= x.mean(); x /= np.sqrt((x ** 2).mean()) + 1e-12
    # Breath: rushing air that beats with the cylinders.
    B = np.fft.irfft(np.fft.rfft(beat) * np.fft.rfft(np.exp(-t / (.0025 + .05 / (fc * len(angles) * 2)))), n); B = B / B.mean() ; N = np.fft.rfft(g.standard_normal(n)); shape_n = (f / 500) / (1 + (f / 500) ** 2) ** .8 / np.sqrt(1 + (f / (2600 + 2200 * u)) ** 4)
    a = np.fft.irfft(N * shape_n, n); a = a / a.std() * (.35 + .65 * B); air = p["air"] * (.35 + .65 * u) * (1. if pull else .6)
    # The intake: a hollow mouth under the bonnet, only when it pulls.
    I = np.fft.rfft(np.roll(P.sum(0), int(.5 * n / k / len(angles)))) * np.fft.rfft((t / .002) * np.exp(1 - t / .002)); mouth = 210 + 60 * (len(angles) == 1); I = I / (1 + 1j * 2.2 * (f / mouth - mouth / np.maximum(f, 1))); z = np.fft.irfft(I, n); z /= z.std() + 1e-12
    m = np.fft.irfft(np.fft.rfft(mech) * np.exp(-.5 * (np.log2(np.maximum(f, 1) / 3100) / .5) ** 2), n); m /= m.std() + 1e-12
    y = np.fft.irfft(np.fft.rfft(x + p["intake"] * load * (.4 + .6 * u) * z + air * a) / np.sqrt(1 + (f / (p["muffle"][0] * (.8 + .9 * u) * (1. if pull else .62))) ** (2 * p["muffle"][1])), n); y /= y.std() + 1e-12
    y = y + m * p["tick"] * (1.2 - u)
    if p.get("diesel"):      # the knock of every firing, that rings in the block
        K = np.fft.rfft(beat * (1 + .3 * g.standard_normal(n))); d = sum(q * np.fft.rfft(np.exp(-t / .0035) * np.sin(2 * np.pi * h * t)) for h, q in ((820, 1.), (1330, .8), (2150, .55), (3050, .28))); d = np.fft.irfft(K * d, n); y += d / (d.std() + 1e-12) * p["diesel"] * (.62 - .34 * u) * (1. if pull else .75)
    if p.get("blades"):      # the propeller chops the air: a buzz of its own
        c = np.zeros(n); q = (np.arange(k * 2 * p["blades"]) * n / (k * 2 * p["blades"])).astype(int); c[q] = 1 + .12 * np.sin(np.arange(len(q)) * 2 * np.pi / p["blades"]); s = .0011; h = np.fft.rfft((t / s) * (1 - t / (2.2 * s)) * np.exp(-t / s)); c = np.fft.irfft(np.fft.rfft(c) * h / np.sqrt(1 + (f / 1500) ** 2), n); y += c / c.std() * (.35 + .75 * u)
    if p.get("wet"):         # it blows out under water: gulps
        v = np.fft.irfft(np.fft.rfft(g.standard_normal(n)) * (f > 0) / (1 + (f / 9) ** 4), n); v /= v.std() + 1e-12; y *= np.clip(1 + .33 * p["wet"] * v, .3, 2); r = np.fft.irfft(np.fft.rfft(g.standard_normal(n)) * (f / 700) ** 1.5 / (1 + (f / 700) ** 3) / (1 + (f / 3200) ** 2), n); y += r / r.std() * p["wet"] * .34 * np.clip(1 + .6 * v, .1, 3) * (.5 + .5 * u)
    soft = (28 + 10 * (p["rpm"][0] > 1000)); F = np.fft.rfft(y) / np.sqrt(1 + (soft / np.maximum(f, .1)) ** 4) / np.sqrt(1 + (f / 9000) ** 6)
    if tint is not None: F *= lin(np.interp(np.log2(np.maximum(f, 1)), np.log2(tint[0]), tint[1]))
    y = np.fft.irfft(F, n)
    if p.get("squash"): y = np.tanh(y / (y.std() + 1e-12) / p["squash"]); y -= y.mean()
    l = _loud(y); y *= lin((-18 - 7.5 * (1 - u) ** 1.2 - (0 if pull else 5.5 + 1.5 * u)) - l)
    return y, fc * 120, k

def _loud(y):
    F = np.fft.rfft(y); f = np.fft.rfftfreq(len(y), 1 / SR); from geluid import _k; z = np.fft.irfft(F * _k(f), len(y)); return -.691 + 10 * np.log10((z ** 2).mean() + 1e-12)

def build(name):
    p = ENGINES[name]; want = example(p.get("like", [])); L = [(r, True) for r in p["rpm"]] + [(r, False) for r in p["rpm"][:: 1 if len(p["rpm"]) < 7 else 2] ]
    length = lambda r, pull: float(np.clip(26 * 120 / r, 1.1, 2.6)) * (1.5 if "kind" in p else 1) * (1 if pull else .85); tint = None; off = 0.
    if want is not None:     # first a rough build, then how far its balance is from that of the real ones: two thirds of the way there
        c, e = colour(np.concatenate([layer(name, p, r, True, .8)[0] for r in p["rpm"][2:]])); d = want - e; d -= np.average(d, weights=10 ** (e / 20)); off = float(np.sqrt((d ** 2).mean())); d = np.clip(d * .62, -9, 7) + p["bright"] * (np.log2(c / 600)).clip(-1.5, 2.5) * .5; tint = (c, d)
    data, rows, at = [], [], 0
    for r, pull in L:
        y, real, k = layer(name, p, r, pull, length(r, pull), tint); rows.append((real, k, at, len(y), int(pull))); data.append(y); at += len(y)
    return name, np.concatenate(data), rows, off

def save_engine(name, x, rows):
    extra = struct.pack("<I", len(rows)) + b"".join(struct.pack("<ffIII", *r) for r in rows); write(OUT / f"motor_{name}.wav", x, SR, b"klnk" + struct.pack("<I", len(extra)) + extra)

if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    from motorkijk import sheet
    want = sys.argv[2:] or list(ENGINES); show = []
    with ProcessPoolExecutor(3) as pool:
        for name, x, rows, off in pool.map(build, want):
            save_engine(name, x, rows); pulls = [x[a:a + n] for r, k, a, n, q in rows if q]; joins = max(seam(x[a:a + n]) for r, k, a, n, q in rows)
            print(f"{name:8s} {len(rows)} layers {len(x) / SR:5.1f} s  peak {db(np.abs(x).max()):5.1f}  centre {centre(pulls[0]):.0f} .. {centre(pulls[-1]):.0f}  worst seam {joins:.1f} dB  first distance to the real balance {off:.1f} dB")
            show.append((name, np.concatenate([p[:int(.5 * SR)] for p in pulls] + [x[a:a + n][:int(.4 * SR)] for r, k, a, n, q in rows if not q])))
    sheet(show, sys.argv[1], top=4000)
