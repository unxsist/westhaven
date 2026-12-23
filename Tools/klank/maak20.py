# Running onto the pitch: brass and drums, invented here, calculated note by note (no recording of an orchestra, nothing bought).
from maak13 import *
from pathlib import Path
import sys
KIT = Path(__file__).resolve().parents[3] / "stadion" / "Art" / "Sounds"
B = .5                                                    # a beat: 120 a minute
N = {n: i for i, n in enumerate(("C", "Cs", "D", "Ds", "E", "F", "Fs", "G", "Gs", "A", "As", "B"))}
hz = lambda n: 440 * 2 ** ((N[n[:-1]] + 12 * (int(n[-1]) + 1) - 69) / 12)
def blow(f, s, seed, gold=1., hard=1.):
    "One player: the harder he blows the brighter it gets; the note slides in from just below and shivers a little when it is held."
    n = int((s + .16) * SR); t = np.arange(n) / SR; q = rng(seed)
    e = np.minimum(1, t / .035) * (1 - .22 * np.minimum(1, t / .22)) * np.where(t > s - .03, np.exp(-(t - s + .03) / .05), 1.)
    bend = 1 - .018 * np.exp(-t / .03) + .0035 * np.sin(2 * np.pi * 5.3 * t + q.uniform(0, 6)) * np.clip((t - .3) / .3, 0, 1); ph = 2 * np.pi * np.cumsum(f * bend * q.uniform(.9985, 1.0015)) / SR
    y = np.zeros(n)
    for k in range(1, int(min(22, 7000 / f)) + 1): y += np.sin(k * ph + q.uniform(0, .6)) * e ** (1 + .32 * k / gold) * k ** -.55 / (1 + (k * f / (1500 * gold)) ** 2.4)
    return y * hard
def put(y, z, t, g=0.): a = int(t * SR); m = min(len(z), len(y) - a); y[a:a + m] += z[:m] * lin(g)
TUNE = [("G4", 0, 1.5), ("G4", 1.5, .5), ("C5", 2, 2), ("D5", 4, 1), ("E5", 5, 1), ("C5", 6, 2), ("E5", 8, 1.5), ("E5", 9.5, .5), ("F5", 10, 1), ("G5", 11, 1), ("E5", 12, 2), ("D5", 14, 2),
        ("C5", 16, 1), ("E5", 17, 1), ("G5", 18, 2), ("A5", 20, 1), ("G5", 21, 1), ("D5", 22, 1), ("B4", 23, 1), ("C5", 24, 4)]
HARM = {0: "C4 E4", 2: "E4 G4", 4: "G4 B4", 5: "G4 C5", 6: "E4 G4", 8: "G4 C5", 10: "A4 C5", 11: "B4 D5", 12: "G4 C5", 14: "G4 B4", 16: "E4 G4", 17: "G4 C5", 18: "C5 E5", 20: "C5 F5", 21: "B4 D5", 22: "G4 B4", 23: "F4 G4", 24: "E4 G4"}
BASS = [("C3", 0, 1), ("G2", 1, 1), ("C3", 2, 1), ("G2", 3, 1), ("G2", 4, 1), ("C3", 5, 1), ("C3", 6, 1), ("G2", 7, 1), ("C3", 8, 1), ("C3", 9, 1), ("F2", 10, 1), ("G2", 11, 1), ("C3", 12, 1), ("C3", 13, 1), ("G2", 14, 1), ("G2", 15, 1),
        ("C3", 16, 1), ("E3", 17, 1), ("C3", 18, 1), ("G2", 19, 1), ("F2", 20, 1), ("G2", 21, 1), ("G2", 22, 1), ("G2", 23, 1), ("C2", 24, 4), ("C3", 24, 4)]
def main():
    y = np.zeros(int(16.5 * SR)); r = np.zeros_like(y)
    for i, (n, t, d) in enumerate(TUNE):
        for p in range(3): put(y, blow(hz(n), d * B * (.86 if d < 2 else .95), f"tr{i}{p}", 1.15), t * B + .006 * p, -4)
    ends = sorted(HARM) + [28]
    for i, t in enumerate(sorted(HARM)):
        d = ends[i + 1] - t
        for n in HARM[t].split():
            for p in range(2): put(y, blow(hz(n), d * B * .9, f"hn{i}{n}{p}", .62), t * B + .009 * p, -8)
    for i, (n, t, d) in enumerate(BASS): put(y, blow(hz(n), d * B * .8, f"tb{i}", .42), t * B, -3)
    kit = lambda k: read(KIT / f"{k}.wav")
    bas = [peak(kit(k)) for k in ("stadion_d_bas", "stadion_d_bas_2")]; sn = [peak(low(kit(k), 5200, 1)) for k in ("stadion_d_snaar", "stadion_d_snaar_2", "stadion_d_snaar_3")]; bek = peak(low(kit("stadion_d_bekken"), 5200, 1)); q = rng("op")
    for b in range(0, 24): put(r, bas[b % 2] if b % 2 == 0 else sn[b % 3], b * B, -2 if b % 2 == 0 else -6)
    for b in (3.5, 7.5, 11.5, 15.5, 19.5): put(r, sn[1], b * B, -11); put(r, sn[2], (b + .25) * B, -9)
    for i in range(16): put(r, sn[i % 3], (22 + i / 8) * B, -17 + .75 * i)         # the roll into the last note
    for b in (0, 8, 16, 24): put(r, bek, b * B, -8)
    put(r, bas[0], 24 * B, 0); put(r, bas[1], 26 * B, -5); put(r, bas[0], 27 * B, -3)
    m = peak(y) + .62 * peak(r); wet = hall(low(m, 4200, 1), 1.9, -10, 2200, .03)[:len(m)]
    return [save("stadion_opkomst", low(tidy(peak(wet), .002, .9), 6500, 1), -16.5, -2.5)]
if __name__ == "__main__": print(main()[0][0])
