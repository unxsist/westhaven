# Asked for on the morning of 23 December: the toucan, one pair of wings, the bell of the old fire engine, the bus that plays the accordion.
from maak15 import *
from maak13 import own
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def toekan():
    def rrk(i, j, s=.30):                                        # a frog's croak: slow pulses in a throat with its mouth open
        t = T(s); f = (27 + 2 * i - 3 * j) * (1 - .18 * t / s); ph = np.cumsum(f) / SR; pulse = np.exp(-(ph % 1) * 5.2) * np.minimum(1, (ph % 1) / .03)
        v = stem(620 + 40 * i, f"tk{i}{j}", s, ((0, 168 + 9 * i), (s, 146 + 9 * i)), ((0, -40), (.03, 0), (s - .08, -1), (s, -44)), .5) + .5 * peak(band(noise(s, f"tn{i}{j}"), 500, 1500, 1))
        return peak(v * pulse)
    def tok(i, j): f = 392 * (1 + .05 * j) * (1 + .04 * i); return mix((modes(.16, f, WOOD, .001, f"tw{i}{j}"), 0, 0), (knock(f * .5, .05, f"tq{i}{j}", 1600), 0, -4), (np.sin(2 * np.pi * f * .72 * T(.14)) * np.exp(-T(.14) / .035) * np.minimum(1, T(.14) / .002), 0, -7))
    def bird(i): two = .36 + .02 * i; at = .80 + .03 * i; return mix((rrk(i, 0), 0, -1), (rrk(i, 1), two, 0), *[(tok(i, j), at + (.088 + .006 * i) * j, -3 - 1.2 * abs(j - 1)) for j in range(5 + i % 2)])
    return many("dier_toekan", [near(low(bird(i), 2600, 1), .5, -15) for i in range(3)], -21)
@make
def vleugelklap():
    def fly(i): g = rng(f"vk{i}"); return mix(*[(mix((peak(swish(.17, 170, 900, f"va{i}{j}", .45)), 0, 0), (knock(120, .05, f"vb{i}{j}", 420), .04, -8)), .205 * j * (1 - .03 * j), -1.5 * abs(j - 1) + g.uniform(-1, 0)) for j in range(4)])
    return many("dier_vleugelklap", [near(low(fly(i), 1700, 1), .2, -22) for i in range(2)], -26)
@make
def brandbel():
    def strike(i): return mix((modes(1.5, 740, [(.5, -11, 1.4), (1, 0, 1.5), (1.19, -9, 1.), (2., -5, .9), (2.67, -15, .5), (3.01, -14, .4), (4.17, -20, .25)], .0022, f"bb{i}"), 0, 0), (knock(260, .04, f"bc{i}", 1500), 0, -13))
    return many("wagen_brandbel", [near(low(strike(i), 3400, 1), .7, -17) for i in range(2)], -21)
@make
def harmonica():
    beat = .383; n = {k: 440 * 2 ** ((m - 69) / 12) for k, m in dict(C2=48, G2=43, D2=50, A2=45, F2=41, e=64, f=65, g=67, a=69, b=71, c=72, d=74, E=76, F=77, G=79, A=81, h=59, C=60).items()}
    def key(name, s, d, bright=1500, two=True):                   # two reeds a little apart: that is what makes it French
        f = n[name]; y = reed(s, f * 1.0035, 12, -8, bright, f"ha{name}{s:.2f}", .025, .05, .004, .001)
        if two: y = y + .85 * reed(s, f * .9965, 12, -8, bright, f"hb{name}{s:.2f}", .03, .05, .004, .001)
        return peak(y), d
    tune = [("E", 0, 1), ("G", 1, .5), ("F", 1.5, .5), ("E", 2, 1), ("d", 3, 1.5), ("c", 4.5, .5), ("b", 5, 1), ("d", 6, 1), ("F", 7, .5), ("E", 7.5, .5), ("d", 8, 1), ("c", 9, 2.7)]
    bass = [("C2", ("C", "e", "g")), ("G2", ("h", "d", "f")), ("G2", ("h", "f", "g")), ("C2", ("C", "e", "g"))]; r = []
    for name, at, lg in tune: y, d = key(name, max(.12, lg * beat * .93), 0); r.append((y, at * beat, 0))
    for bar, (lo, ch) in enumerate(bass):
        y, _ = key(lo, beat * .7, 0, 500); r.append((y, 3 * bar * beat, -5))
        if bar < 3:
            for b in (1, 2):
                for c in ch: y, _ = key(c, beat * .42, 0, 1100, False); r.append((y, (3 * bar + b) * beat, -13))
        else:
            for c in ch: y, _ = key(c, beat * 1.9, 0, 1100, False); r.append((y, (3 * bar + 1) * beat, -14))
    x = mix(*r); s = len(x) / SR; t = T(s)[:len(x)]; third = s / 3
    x = x * (.62 + .38 * np.sin(np.pi * np.clip((t % third) / third, 0, 1)) ** .6)                    # three breaths of the bellows
    x = mix((x, 0, 0), (peak(band(noise(s, "hz"), 300, 1300, 1)) * np.sin(np.pi * (t % third) / third) ** 2, 0, -31))
    return [save("wagen_harmonica", near(low(x, 2500, 1), .8, -16), -18.5)]
if __name__ == "__main__":
    for n_ in sys.argv[1:] or ALL: print(n_, len(ALL[n_]()))
