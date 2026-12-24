"""The loose things he drives into everywhere: straw bales, crates, barrels, cones and bins. They have exactly the measures of the plain ones
of Tools/BuildToys.py (origin on the ground below the middle), so the game rolls and stacks them as before."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *

RED, YELLOW, ORANGE, GREEN = "#d92b22", "#f7c522", "#ff5f12", "#2f8a4e"


def shade(c, f):
    q = np.array(rgb(c), float)
    q[:3] = np.clip(q[:3] * f, 0, 1)
    return q


def baal():
    """1.35 x .90 x .84 m of pressed straw: stalks on every side, the cut ends at the heads, two ropes that press into it."""
    p, rng = Part(), np.random.default_rng(2)
    X, Y, Z = .665, .44, .83
    p.box(-X, X, -Y, Y, .0, Z, "wood", "#b98f3a", .05)
    cols = ("#e3c25e", "#d4ac45", "#f0d780", "#c1963a", "#dcb855")
    faces = [(np.array([0, Y, Z / 2]), np.array([0, 1.0, 0]), np.array([1.0, 0, 0]), X, Z / 2, 330), (np.array([0, -Y, Z / 2]), np.array([0, -1.0, 0]), np.array([1.0, 0, 0]), X, Z / 2, 330),
             (np.array([0, 0, Z]), np.array([0, 0, 1.0]), np.array([1.0, 0, 0]), X, Y, 340)]
    for mid, n, u, a, b, k in faces:
        v = np.cross(n, u)
        for i in range(k):
            s, t = rng.uniform(-a, a), rng.uniform(-b * .97, b * .97)
            L = rng.uniform(.10, .30)
            d = unit(u * rng.choice([-1, 1]) + v * rng.normal(0, .28) + n * rng.normal(.02, .05))
            c = mid + u * s + v * t + n * rng.uniform(.002, .014)
            e0, e1 = c - d * L / 2, c + d * L / 2
            if abs(e0[0]) > X + .03 or abs(e1[0]) > X + .03:
                continue
            w = unit(np.cross(d, n)) * rng.uniform(.004, .008)
            h = n * .007
            p.add("wood", [e0 - w, e0 + w, e1 + w, e1 - w, (e0 + e1) / 2 + h * 1.4 - w * .2, (e0 + e1) / 2 + h * 1.4 + w * .2], [(0, 1, 5), (0, 5, 4), (1, 2, 5), (3, 0, 4), (2, 3, 4), (2, 4, 5)] if np.dot(np.cross(2 * w, d), n) > 0 else [(0, 5, 1), (0, 4, 5), (1, 5, 2), (3, 4, 0), (2, 4, 3), (2, 5, 4)], None, None, shade(cols[i % 5], rng.uniform(.85, 1.12)))
    for s in (-1, 1):                                           # the heads: folded straw, short tufts sticking out
        for i in range(260):
            y, z = rng.uniform(-Y * .96, Y * .96), rng.uniform(.03, Z - .03)
            q = np.array([s * (X - .01), y, z])
            d = unit(np.array([s, rng.normal(0, .55), rng.normal(0, .55)]))
            p.cyl(q, q + d * rng.uniform(.02, .06), rng.uniform(.005, .009), "wood", shade(cols[i % 5], rng.uniform(.8, 1.15)), 4)
    for x in (-.33, .33):
        o = rrect(-Y - .006, Y + .006, -.004, Z + .010, .06, 4)
        p.pipe(np.column_stack([np.full(len(o), x), o[:, 0], o[:, 1]]), .011, "fabric", "#e4572e", 6, True)
    return p


def krat():
    """A crate of one metre: boards with gaps, a frame with a cross brace, nails, a painted star on two sides and an arrow on the others."""
    p, rng = Part(), np.random.default_rng(3)
    p.box(-.44, .44, -.44, .44, .05, .95, "wood", "#5a3b1e", .0)
    for side in range(4):
        R = rotz(side * PI / 2)
        q = Part()
        for i in range(6):
            z0 = .06 + i * .147
            q.box(-.45, .45, .44, .475, z0, z0 + .138, "wood", shade("#c9935a", rng.uniform(.82, 1.12)), .006)
        for x0, x1, z0, z1 in ((-.5, .5, 0, .115), (-.5, .5, .885, 1.0), (-.5, -.385, .1, .9), (.385, .5, .1, .9)):
            q.box(x0, x1, .455, .5, z0, z1, "wood", shade("#a06a35", rng.uniform(.92, 1.06)), .012)
        d = Part().box(-.52, .52, .462, .492, -.05, .05, "wood", "#a06a35", .008)
        q.put(d, [(0, 0, .5)], R=roty(PI / 4))
        for x in (-.44, .44):
            for z in (.055, .945):
                q.ball((x, .5, z), .016, "steel", "#6d7479", 8, 4)
        if side % 2 == 0:
            a = np.linspace(0, 2 * PI, 11)[:-1] + PI / 2
            r = np.where(np.arange(10) % 2, .095, .21)
            q.put(Part().plate(np.column_stack([r * np.cos(a), r * np.sin(a)]), (), 0, .012, "gloss", YELLOW), [(0, .492, .5)], R=STAND)
        else:
            q.put(Part().plate([(-.05, -.17), (.05, -.17), (.05, .02), (.13, .02), (0, .19), (-.13, .02), (-.05, .02)], (), 0, .012, "gloss", RED), [(0, .492, .5)], R=STAND)
        p.put(q, [(0, 0, 0)], R=R)
    for i in range(6):
        x0 = -.45 + i * .15
        p.box(x0, x0 + .141, -.45, .45, .945, .985, "wood", shade("#c9935a", rng.uniform(.82, 1.12)), .006)
    for y in (-.45, .45):
        p.box(-.5, .5, y - .055 if y > 0 else y - .05, y + .05 if y > 0 else y + .055, .94, 1.0, "wood", "#a06a35", .01)
    return p


def ton(col, band, fuel=False):
    """A steel drum, .93 m high: two rolled ribs, rims, a lid with a cap, a band with a sign."""
    p = Part()
    p.lathe([(0, .0), (.285, .0), (.30, .0), (.315, .012), (.315, .035), (.302, .045), (.300, .27), (.306, .28), (.326, .30), (.326, .315), (.306, .335), (.300, .345),
             (.300, .58), (.306, .59), (.326, .61), (.326, .625), (.306, .645), (.300, .655), (.300, .875), (.315, .885), (.315, .912), (.300, .92), (.288, .90), (.286, .885), (0, .885)],
            "gloss", col, 40, hard=32)
    p.lathe([(.302, .365), (.3045, .368), (.3045, .557), (.302, .56)], "gloss", band, 40)
    p.lathe([(0, .885), (.045, .885), (.045, .915), (.035, .925), (0, .925)], "steel", "#c9d0d4", 14, (.17, 0, 0))
    p.lathe([(0, .885), (.025, .885), (.025, .905), (0, .905)], "steel", "#c9d0d4", 12, (-.19, .02, 0))
    for s in (-1, 1):
        if fuel:                                                # a flame
            o = np.array([(0, -.075), (.045, -.06), (.06, -.015), (.035, .03), (.03, .005), (.01, .055), (-.012, .085), (-.03, .03), (-.055, .0), (-.055, -.04), (-.03, -.07)])
        else:                                                   # a drop
            t = np.linspace(-.25 * PI, 1.25 * PI, 14)
            o = np.vstack([np.column_stack([.045 * np.cos(t), -.025 + .045 * np.sin(-t)]), [(0, .08)]])
        if np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1]) < 0:
            o = o[::-1]
        p.put(Part().plate(o, (), 0, .02, "gloss", WHITE if not fuel else "#ffb31a"), [(0, .292, .463)] if s > 0 else [(0, -.292, .463)], R=STAND if s > 0 else rotz(PI) @ STAND)
    return p


def pion():
    """A road cone, .82 m: a rubber foot, orange with two shining white bands."""
    p = Part()
    p.box(-.30, .30, -.30, .30, 0, .045, "rubber", "#23272b", .02)
    p.lathe([(.265, .045), (.25, .075), (.225, .085), (.195, .235)], "gloss", ORANGE, 28, hard=40)
    p.lathe([(.195, .235), (.198, .237), (.154, .428), (.151, .43)], "glowpaint", rgb("#f6f8f8", .25), 28)
    p.lathe([(.151, .43), (.119, .57)], "gloss", ORANGE, 28)
    p.lathe([(.119, .57), (.122, .572), (.090, .688), (.087, .69)], "glowpaint", rgb("#f6f8f8", .25), 28)
    p.lathe([(.087, .69), (.056, .80), (.046, .82), (.030, .82), (.024, .79), (0, .79)], "gloss", ORANGE, 28, hard=40)
    return p


def kliko():
    """A wheelie bin of 1.07 m: a ribbed body, a lid with a rim, a grip, two wheels with spokes, and a sticker with leaves."""
    p = Part()
    def ring(k):
        w, d0, d1, z = -.27 - .045 * k, -.30 - .05 * k, .30 + .05 * k, .08 + .92 * k
        o = rrect(w, -w, d0, d1, .06, 4)
        return np.column_stack([o, np.full(len(o), z)])
    rows = [ring(k) for k in (0, .5, 1.0)]
    p.sheet(rows, "gloss", GREEN, closed_v=True, flip=True)
    o = rows[0]; p.add("gloss", o, [(0, k + 1, k) for k in range(1, len(o) - 1)], None, None, rgb(GREEN))      # the bottom looks down
    for z in (.90, .97):
        k = (z - .08) / .92
        o = rrect(-.28 - .05 * k, .28 + .05 * k, -.31 - .05 * k, .31 + .05 * k, .07, 4)
        p.prism(o, z, z + .03, "gloss", shade(GREEN, .85))
    for x in (-.17, 0, .17):
        p.box(x - .02, x + .02, .30, .335, .25, .85, "gloss", shade(GREEN, .92), .01, R=None)
    p.box(-.335, .335, -.37, .40, 1.0, 1.035, "gloss", shade(GREEN, .80), .015)
    p.box(-.29, .29, -.32, .35, 1.03, 1.065, "gloss", shade(GREEN, .88), .02)
    p.cyl((-.26, -.42, .98), (.26, -.42, .98), .022, "rubber", "#1c1f22", 10)
    for s in (-1, 1):
        p.box(s * .24 - .02, s * .24 + .02, -.43, -.33, .955, 1.0, "gloss", shade(GREEN, .8), .008)
        p.cyl((s * .30, -.30, .10), (s * .365, -.30, .10), .10, "rubber", "#17191b", 22)
        p.cyl((s * .30, -.30, .10), (s * .372, -.30, .10), .055, "gloss", "#c9d0d4", 14)
    for a in (-.6, .0, .6):
        t = np.linspace(0, PI, 8)
        leaf_ = np.vstack([np.column_stack([.035 * np.sin(t), .13 * t / PI]), np.column_stack([-.035 * np.sin(t[::-1][1:-1]), .13 * t[::-1][1:-1] / PI])])
        c, s = math.cos(a), math.sin(a)
        o = leaf_ @ np.array([[c, -s], [s, c]])
        if np.sum(o[:, 0] * np.roll(o[:, 1], -1) - np.roll(o[:, 0], -1) * o[:, 1]) < 0:
            o = o[::-1]
        p.put(Part().plate(o, (), 0, .012, "gloss", "#d8f28a"), [(0, .338, .50)], R=STAND)
    return p


def alle(parts):
    parts["ToyBaal"], parts["ToyKrat"], parts["ToyPion"], parts["ToyKliko"] = baal(), krat(), pion(), kliko()
    parts["ToyTon"], parts["ToyVat"] = ton("#1f6fd6", YELLOW), ton(RED, "#fff1d8", True)


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        for k, n in enumerate(sorted(ps)):
            ob = to_blender(ps[n].pack(), n, material)
            ob.location = (k * 1.45, 0, 0)
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "speelgoed.jpg", (2.4, 5.2, 2.0), (3.5, 0, .45), 30, (1500, 620), 24)
        shoot(out / "speelgoed2.jpg", (.6, 2.2, 1.3), (.6, 0, .45), 30, (1100, 620), 24)
