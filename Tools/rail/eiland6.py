"""What tells from far away what an island is, and what he sees over the bushes from the road (round eight, step 2): the giant aeroplane that climbs on its own trail out of a
cloud, over the trees at the end of the airport; the giant skateboard at the way up to the bowl. IslandKleed.inl puts them down (KleedSkyline, KleedSkate)."""
from eiland import *

REUS, HELLING = 1.55, math.radians(35)


def reus(p):
    """The aeroplane of the airport as large as a real one, 40 m long, its nose 53 m over the grass; it climbs to +x. The trail is three broad ribbons."""
    t = np.linspace(0, 1, 41); path = np.stack([-27 + 42 * t ** 1.12, 0 * t, -.4 + 35.4 * t ** 1.75], 1); w = 1.55 - 1.05 * t
    for y, c in ((-2.45, TEAL), (0, WIT), (2.45, ORANGE)):
        q = path + np.stack([0 * t, y * w, 0 * t], 1)
        p.sweep(q, [(-1.17, -.42), (1.17, -.42), (1.17, .42), (-1.17, .42)], "lak", c, True, hard=50, scale=w)
    v = Part(); vliegtuig(v, False); u = Part(); schroef(u)
    for s in SCHROEVEN:
        v.put(u, [s])
    q = Part(); q.put(v, scale=REUS, R=rotx(.16)); d = np.array([math.cos(HELLING), 0, math.sin(HELLING)]); p.put(q, [path[-1] + d * 9.4 + np.array([-math.sin(HELLING), 0, math.cos(HELLING)]) * 1.5], R=roty(-HELLING))
    # the cloud it comes out of, on a round bed with a rim of stone to sit on
    r = np.random.default_rng(8); at = np.array([-25.5, 0, 0])
    turned(p, [(11.6, -.8), (11.6, .46), (11.4, .56), (10.7, .56), (10.6, .30), (.02, .30)], tuple(at), "z", "steen", "#d8d2c4", 72)
    for x, y, z, k in ((-3.6, 0, 1.2, 3.4), (-1.2, 4.0, 1.1, 3.0), (-1.4, -4.1, 1.0, 3.1), (2.8, 5.0, .7, 2.3), (2.6, -5.2, .8, 2.4), (5.6, 3.6, .5, 1.8), (5.4, -3.8, .5, 1.7), (-5.8, 3.2, .7, 2.2), (-6.0, -2.9, .8, 2.3), (-2.6, 1.8, 3.2, 2.2), (-2.4, -2.0, 3.0, 2.1)):
        p.ball(at + [x, y, z], k, "stof", WIT, 26, 16)
    for k in range(330):
        a, e = r.uniform(0, 2 * PI), r.uniform(7.9, 10.3); g = at + [e * math.cos(a), e * math.sin(a), 0]; c = (ORANGE, GEEL, "#ff5d8f", TEAL)[int(a / (PI / 6)) % 4]; h = r.uniform(.24, .5)
        p.cyl(g + [0, 0, .28], g + [0, 0, .32 + h], .022, "leaf", "#3f8a3a", 5); p.ball(g + [0, 0, .36 + h], r.uniform(.13, .20), "stof", c, 8, 5)


def plank(p):
    """A skateboard nine metres tall that stands on its tail; its wheels and its picture look to +x, his side of the road."""
    n = 41; z = np.linspace(0, 9.2, n); u = np.abs(z - 4.6); back = np.where(u > 2.9, -(u - 2.9) ** 1.35 * .40, 0); half = np.where(u > 3.55, 1.22 * np.sqrt(np.maximum(.004, 1 - ((u - 3.55) / 1.055) ** 2)), 1.22)
    ring = lambda x, h, zz: [(x + a, b, zz) for a, b in [(.11, -h + .06), (.11, h - .06), (.06, h), (-.06, h), (-.11, h - .06), (-.11, -h + .06), (-.06, -h), (.06, -h)]]
    def kleur(a, v, m):
        if v > .125:
            return "#c98d52" if v < .5 or v > .75 else "#22262a"
        k = m[2] - .55 * abs(m[1])
        return (ORANGE, GEEL, TEAL, TEAL, "#0d7f7b", TEAL, TEAL, GEEL, ORANGE)[int(np.clip(k / 9.2 * 9 + .4, 0, 8))]
    loft(p, [ring(b, h, a) for a, b, h in zip(z, back, half)], "lak", kleur)
    for e in (2.55, 6.65):
        p.box(.10, .24, -.34, .34, e - .42, e + .42, "chroom", WHITE, .04); p.cyl((.24, 0, e), (.62, 0, e), .17, "lak", ROOD, 18); p.cyl((.70, -.98, e), (.70, .98, e), .13, "chroom", WHITE, 16)
        for s in (-1, 1):
            turned(p, [(.10, -.02), (.50, 0), (.60, .10), (.60, .42), (.50, .52), (.24, .50), (.22, .40), (.10, .40)], (.70, s * .60, e), "y", "lak", GEEL, 34, s=s); p.ball((.70, s * 1.02, e), .15, "chroom", WHITE, 14, 8)
    q = Part(); q.plate(ster(.92), (), 0, .10, "lak", WIT); p.put(q, [(.17, 0, 4.6)], R=roty(PI / 2) @ rotz(PI / 2))
    p.box(-.9, .9, -1.5, 1.5, -.8, .22, "beton", "#c9c6be", .06); p.cyl((-.75, 0, -.2), (-.16, 0, 4.4), .10, "chroom", WHITE, 14)


LOOSE = ("EilReus", "EilPlank")


def make(parts, seats):
    reus(parts["EilReus"]); plank(parts["EilPlank"])


def views(parts, out):
    P = parts
    look_at(scene([(P["EilReus"], (0, 0, 0))]), {"reus_voor": ((62, -52, 2.2), (0, 0, 24), 62), "reus_zij": ((0, -96, 3), (0, 0, 24), 54), "reus_wolk": ((-52, -20, 2.4), (-20, 0, 9), 66)}, out, ground=0)
    look_at(scene([(P["EilPlank"], (0, 0, 0))]), {"plank": ((13, -5, 2.0), (0, 0, 4.4), 58), "plank_rug": ((-13, -5, 2.0), (0, 0, 4.4), 58)}, out, ground=0)
