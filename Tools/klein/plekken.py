"""Places in his house where the small things of `klein` stand. Metres of the house. Read by baan.py and spul.py.
  python Tools/klein/plekken.py      checks every thread and every golden button against the map of the house"""
import math
# His four toy cars, where they stand when nobody races: the first on the road rug beside the start.
PARKEER = [(9.9, 11.95, 5.02, math.pi), (4.75, 12.0, 5.0, math.pi / 2), (3.0, -5.6, .0, 0.), (4.4, -13.55, .0, math.pi)]
WOL, JOJO, SPAGHETTI = 0, 1, 2
# Lines that carry him: (name, kind, speed, points). He takes hold at the first point.
LIJNEN = [
    ("wol-kast", WOL, 1.5, [(8.3, 22.12, 8.90), (7.9, 20.5, 7.9), (7.2, 18.2, 6.8), (6.4, 16.6, 5.9), (5.6, 14.6, 5.24)]),
    ("jojo-plank", JOJO, 1.0, [(2.37, 19.0, 5.17), (2.37, 19.0, 8.99), (2.08, 19.0, 8.95)]),
    ("wol-plank", WOL, 2.1, [(13.96, 14.2, 8.90), (12.4, 14.6, 8.2), (10.6, 15.0, 7.35), (8.6, 15.4, 6.5), (7.2, 15.6, 5.75), (6.3, 15.7, 5.22)]),
    ("wol-hal", WOL, 2.3, [(-2.45, 3.0, 6.235), (-4.6, 3.0, 4.95), (-6.6, 3.0, 3.62), (-8.8, 3.0, 2.12), (-10.6, 3.0, .92), (-11.6, 3.0, .22)]),
    ("jojo-hal", JOJO, 1.3, [(-3.1, 1.5, .17), (-3.1, 1.5, 6.36), (-2.4, 1.5, 6.24)]),
    ("spaghetti", SPAGHETTI, 1.2, [(1.95, -15.72, 1.16), (1.45, -15.72, 1.11), (1.08, -15.72, 1.0), (.80, -15.55, .72), (.5, -15.2, .42), (.15, -14.85, .20), (-.15, -14.5, .07), (-.4, -14.3, .035)]),
]
# Twelve golden buttons for whoever looks well: (name, x, y, about how high). They lie on whatever is there.
PAN = (2.02, -15.72, .936)        # the pan of spaghetti on the kitchen island
HOED = (24.6, 4.5, -.10)          # a straw hat adrift in the swimming pool: an island
KNOPEN = [("kussen", 3.0, 15.2, 5.95), ("treinplank", 13.95, 20.9, 8.8), ("bureau", 7.0, 22.05, 6.0), ("onder-bed", 2.6, 16.4, 5.05), ("bad", -3.8, 11.25, 6.1), ("piano", 10.75, -4.7, 1.0),
          ("eettafel", 7.0, -11.75, 1.0), ("strohoed", 24.6, 4.5, .15), ("bank", 5.8, .75, .6), ("trap", -6.6, 6.6, 2.8), ("ballenbak", 2.45, 1.4, .85), ("aanrecht", 5.5, -15.6, 1.2)]
def knopen():
    """(x, y, z) of each: what lies under it, from the map; the hat is not on the map of the bare house."""
    import baan
    a = baan.ask([(x, y, z) for _, x, y, z in KNOPEN]); return [(x, y, HOED[2] + .127 if n == "strohoed" else float(a[i][0])) for i, (n, x, y, z) in enumerate(KNOPEN)]


if __name__ == "__main__":
    import baan
    for name, kind, _, p in LIJNEN:
        q = []
        for a, b in zip(p, p[1:]):
            n = max(2, int(math.dist(a, b) / .06))
            for i in range(n + 1): q.append(tuple(a[k] + (b[k] - a[k]) * i / n for k in range(3)))
        low = .0 if kind == SPAGHETTI else .115; r = []
        for dz in ((.03, .08) if low == 0 else (.0, -.05, -low)):
            for dx, dy in ((0, 0), (.035, 0), (-.035, 0), (0, .035), (0, -.035)): r += [(x + dx, y + dy, z + dz) for x, y, z in q]
        a = baan.ask(r); bad = [tuple(round(c, 2) for c in r[i]) for i in range(len(r)) if a[i][2] < .5]; end = baan.ask([(p[0][0], p[0][1], p[0][2] - low + .01), (p[-1][0], p[-1][1], p[-1][2] - low + .01)])
        print("%-12s %5.2f m; under the start %.2f, under the end %.2f; %s" % (name, sum(math.dist(a, b) for a, b in zip(p, p[1:])), p[0][2] - low - end[0][0], p[-1][2] - low - end[1][0], "free" if not bad else "SHUT %d: %s" % (len(bad), bad[:: max(1, len(bad) // 5)][:6])))
    print("pan", baan.ask([(PAN[0] + dx, PAN[1] + dy, 1.3) for dx in (-.14, 0, .14) for dy in (-.17, 0, .17)])[:, :2].round(3).tolist()); print("hat", baan.ask([(HOED[0] + dx, HOED[1] + dy, 0.) for dx in (-.3, .3) for dy in (-.3, .3)])[:, :2].round(2).tolist())
    a = baan.ask([(x, y, z) for _, x, y, z in KNOPEN]); b = baan.ask([(x + dx, y + dy, z) for _, x, y, z in KNOPEN for dx in (-.03, .03) for dy in (-.03, .03)])
    for i, (n, x, y, z) in enumerate(KNOPEN): print("%-11s floor %.3f roof %.2f %s; round it %s" % (n, *a[i][:2], "open" if a[i][2] > .5 else "SHUT", [round(float(v[0]), 3) for v in b[i * 4:i * 4 + 4]]))
