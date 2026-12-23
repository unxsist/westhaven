# The old city late at night: a fountain on the square, a courtyard, and far off behind an open window somebody plays an accordion. Two waltzes of our own, calculated.
from maak13 import *
from maak19 import air, S
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def oudenacht():
    font = grains(low(high(own("beek"), 420, 1), 3000, 1), S, "on1", 1.6, 4); drup = peak(pops(S, 150, 700, 2100, "on2", .014)); q = rng("on3"); klein = np.zeros(int(S * SR)); hk = own("houtkraak")
    for t in (4.2, 17.6): ring(klein, peak(low(pitch(own("uithangbord"), q.uniform(.75, .95)), 1700, 1)), t, -5 * q.random())
    for t in (11.3, 12.05, 12.8, 13.5, 14.3): ring(klein, peak(low(pitch(own("stap_steen"), .9), 1500, 1)), t, -9 - 2 * abs(t - 12.8))            # somebody goes home
    wet = hall(klein, 1.8, -2, 1600, .04); w = wet[:len(klein)].copy(); w[:len(wet) - len(klein)] += wet[len(klein):][:len(klein)]
    return bed("bed_oude_nacht", dull(.5 * font + .20 * drup + .34 * air("on4", 90, 420, .35, .09) + .16 * peak(w), 3000, 1), -24, hp=120)
@make
def accordeon():
    N = {n: i for i, n in enumerate(("C", "Cs", "D", "Ds", "E", "F", "Fs", "G", "Gs", "A", "As", "B"))}; hz = lambda n: 440 * 2 ** ((N[n[:-1]] + 12 * (int(n[-1]) + 1) - 69) / 12); r = []; memo = {}
    def key(n, s, bright, two=True):
        k = (n, round(s, 2), bright, two)
        if k not in memo:
            f = hz(n); y = reed(s, f * 1.0032, 11, -8, bright, f"oa{n}{s:.2f}", .035, .07, .004, .001); memo[k] = peak(y + .85 * reed(s, f * .9968, 11, -8, bright, f"ob{n}{s:.2f}", .04, .07, .004, .001) if two else y)
        return memo[k]
    CH = {"Am": ("A2", "A3 C4 E4"), "Dm": ("D3", "A3 D4 F4"), "E": ("E3", "Gs3 B3 E4"), "C": ("C3", "G3 C4 E4"), "G": ("G2", "G3 B3 D4"), "F": ("F2", "A3 C4 F4")}
    TUNES = ((.52, "Am Am Dm Am E E Am Am C G Am E Dm Am E Am".split(), "E5 2 C5 1|A4 3|F5 1.5 E5 .5 D5 1|C5 3|B4 1 C5 1 D5 1|E5 2 B4 1|C5 1 B4 1 A4 1|A4 3|G5 2 E5 1|D5 1 B4 1 G4 1|C5 1 D5 1 E5 1|B4 3|A4 1 D5 1 F5 1|E5 2 C5 1|B4 1.5 A4 .5 Gs4 1|A4 3"),
             (.47, "C C F C G G C C Am Dm G C F C G C".split(), "G4 1 C5 1 E5 1|E5 2 D5 1|C5 1 A4 1 C5 1|G4 3|B4 1 D5 1 F5 1|F5 2 E5 1|D5 1 E5 1 D5 1|C5 3|E5 1.5 D5 .5 C5 1|A4 2 F5 1|D5 1 B4 1 G4 1|E5 3|F5 1 E5 1 D5 1|E5 1 C5 1 G4 1|B4 1 A4 1 B4 1|C5 3"))
    for i, (b, chords, tune) in enumerate(TUNES):
        y = np.zeros(int((48 * b + 1.5) * SR)); q = rng(f"oc{i}")
        def put(z, t, g): a = int((t + abs(q.normal(0, .008))) * SR); m = min(len(z), len(y) - a); y[a:a + m] += z[:m] * lin(g)
        for bar, (ch, notes) in enumerate(zip(chords, tune.split("|"))):
            lo_, tri = CH[ch]; put(key(lo_, b * .8, 500), 3 * bar * b, -7)
            for k in (1, 2):
                if bar < 15 or k == 1:
                    for n in tri.split(): put(key(n, b * (.42 if bar < 15 else 1.7), 1000, False), (3 * bar + k) * b, -17)
            at = 3 * bar * b; w = notes.split()
            for n, d in zip(w[::2], w[1::2]): put(key(n, float(d) * b * .95, 1500), at, 0); at += float(d) * b
        t = T(len(y) / SR)[:len(y)]; y = y * (.72 + .28 * np.sin(np.pi * (t % (6 * b)) / (6 * b)) ** .7)                 # the bellows breathe every two bars
        r.append(tidy(hall(low(high(peak(y), 200, 1), 1300, 1), 1.9, -5, 1300, .05), .05, 1.2))                            # behind a window, two streets away
    return many("accordeon_ver", r, -22)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
