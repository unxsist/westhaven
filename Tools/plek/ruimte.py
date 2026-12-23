"""The launch centre: a gate with the sun on it, a blue path with the eight planets beside it, a blown-up astronaut who waves, and a frame round
the board that counts down. usage: blender -b --factory-startup --python ruimte.py [-- --foto <folder>]"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from basis import *
from vuur import ell

LOOSE = ("XMan", "XArm", "XPad")
GOLD = "#ffc21c"
# name, radius, colours from the south pole up
PLANETS = [("Mercurius", .62, ["#8d8078", "#a89a8c", "#8d8078", "#b9aa9a"]), ("Venus", .86, ["#e8a94a", "#f2c777", "#e59c3c", "#f6d796", "#e8a94a"]),
           ("Aarde", .92, None), ("Mars", .74, ["#f3e4d6", "#c8482a", "#d9603a", "#b83d22", "#d9603a", "#c8482a", "#f3e4d6"]),
           ("Jupiter", 1.55, ["#c98a5a", "#f0dcc0", "#d99a68", "#f4e6d0", "#b9693f", "#f4e6d0", "#d99a68", "#f0dcc0", "#c07c50"]),
           ("Saturnus", 1.18, ["#e2b862", "#f3dc9a", "#e8c26c", "#f7e6b4", "#e2b862"]), ("Uranus", 1.02, ["#6fd0d8", "#8ee3e6", "#7fdade", "#a4ecec"]),
           ("Neptunus", 1.0, ["#1f55d8", "#2f74f0", "#1f55d8", "#4d92ff", "#2560e0"])]


def bol(p, r, colour, seg=48, rows=32):
    """A ball in the middle; colour(unit points of the triangles) gives its colours."""
    q = Part().ball((0, 0, 0), 1.0, "gloss", WHITE, seg, rows)
    for l in q.mats.values():
        for c in l:
            c[4] = np.asarray(colour(unit(c[0][c[1]].mean(1))), F)
    p.put(q, [(0, 0, 0)], scale=r)


def planeet(i):
    """A planet, its middle in the origin, so that it can turn."""
    p = Part()
    name, r, cols = PLANETS[i]
    if cols is None:
        # the earth: green lands in a blue sea under white caps, with a few clouds
        rg = np.random.default_rng(12)
        land = unit(rg.normal(size=(9, 3))) * [1, 1, .7]
        def aarde(P):
            wob = .10 * np.sin(P[:, 0] * 9 + 2 * P[:, 2] * 5) + .08 * np.sin(P[:, 1] * 11)
            d = (P @ unit(land).T).max(1) + wob
            c = np.where((d > .86)[:, None], rgb("#3fae3c")[None], rgb("#1f6fe0")[None])
            return np.where((np.abs(P[:, 2]) + wob * .3 > .90)[:, None], rgb("#ffffff")[None], c)
        bol(p, r, aarde, 64, 40)
    else:
        K = np.array([rgb(c) for c in cols])
        bol(p, r, lambda P: K[np.clip(((np.arcsin(np.clip(P[:, 2], -1, 1)) / PI + .5) * len(K)).astype(int), 0, len(K) - 1)])
    if name == "Jupiter":
        ell(p, (0, -r * .90, -r * .32), (.42, .16, .24), "#c8402c", "gloss", 20, 12)
    if name == "Mercurius" or name == "Mars":
        rg = np.random.default_rng(i)
        for d in unit(rg.normal(size=(9, 3))):
            ell(p, d * r * .985, (.13, .13, .13), "#6f645c" if name == "Mercurius" else "#a5371f", "gloss", 12, 8)
    if name == "Saturnus":
        for a, b, c in ((1.30, 1.62, "#d8a94e"), (1.68, 2.02, "#f3dc9a"), (2.07, 2.22, "#c9974a")):
            q = Part().lathe([(a * r, 0), (b * r, 0), (b * r, .06), (a * r, .06), (a * r, 0)], "gloss", c, 64)
            p.put(q, [(0, 0, 0)], R=rotx(.42))
    return p


def rotx(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])


def pad(length=43.0):
    """The path from the yard to the lift: dark blue with a light edge, stars and dots, and the feet of the planets. x along it from 0, 6 m wide."""
    p = Part()
    p.box(0, length, -3.2, 3.2, -.25, .05, "paint", "#17306f", 0)
    for s in (-1, 1):
        p.box(0, length, s * 3.2 - .14, s * 3.2 + .14, -.25, .075, "paint", "#ffffff", .02)
        p.box(0, length, s * 2.86 - .05, s * 2.86 + .05, .05, .06, "glowpaint", rgb("#7fd8ff", .8), 0)
    rg = np.random.default_rng(5)
    for i, x in enumerate(np.arange(2.2, length - 1, 2.7)):
        q = Part()
        S = np.vstack([ster(.62 if i % 2 else .86, turn=rg.uniform(0, 1.2)), [[0, 0]]])
        q.add("glowpaint", np.column_stack([S, np.full(11, 0.)]), [(k, (k + 1) % 10, 10) for k in range(10)], None, None, rgb(GOLD if i % 2 else "#ffffff", .7))
        p.put(q, [(x, rg.uniform(-.9, .9), .062)])
        for k in range(5):
            r, y = rg.uniform(.05, .13), rg.uniform(-2.5, 2.5)
            p.cyl((x + rg.uniform(-1.3, 1.3), y, .04), (x + rg.uniform(-1.3, 1.3) * 0 + x * 0 + x + 0.0, y, .0), 0, "paint") if False else None
            c = np.array([x + rg.uniform(-1.3, 1.3), y])
            a = np.linspace(0, 2 * PI, 13)[:-1]
            q = Part()
            q.add("glowpaint", np.vstack([np.column_stack([np.cos(a) * r, np.sin(a) * r, np.zeros(12)]), [[0, 0, 0]]]), [(j, (j + 1) % 12, 12) for j in range(12)], None, None, rgb("#bfe6ff", .6))
            p.put(q, [(c[0], c[1], .061)])
    return p


def voet(i):
    """The foot of a planet: a white cone on a disc, a ring of light, and as many studs as its place from the sun."""
    p = Part()
    r = PLANETS[i][1]
    c = ("#a89a8c", "#f2b04a", "#2f7dff", "#e0452a", "#d99a68", "#f3c95a", "#5fd0d8", "#2f5df0")[i]
    p.lathe([(.98, 0), (.98, .22), (.90, .30), (.62, .36), (.34, .72), (.22, 1.18), (.30, 1.24), (.30, 1.32), (.02, 1.32)], "paint", WHITE, 32)
    p.lathe([(.985, .06), (1.0, .08), (1.0, .18), (.985, .20)], "paint", c, 32)
    p.lathe([(.305, 1.235), (.335, 1.25), (.335, 1.31), (.305, 1.325)], "glow", "#fff1c4", 24)
    for k in range(i + 1):
        a = -PI / 2 + (k - i / 2) * .24
        p.ball((math.cos(a) * .80, math.sin(a) * .80, .335), .055, "gloss", GOLD, 10, 6)
    return p


def poort():
    """The gate at the start of the path: two striped pillars like rockets, a beam, and the sun with rays on top. Seen from -y; 9.4 m between the pillars."""
    p = Part()
    for s in (-1, 1):
        x = s * 4.7
        p.lathe([(1.0, 0), (1.0, .4), (.8, .5)], "concrete", "#c9c6bc", 28, (x, 0, 0))
        for k in range(5):
            p.lathe([(.55, .5 + k * 1.1), (.55, 1.6 + k * 1.1)], "paint", ("#e23a2a", "#ffffff")[k % 2], 28, (x, 0, 0))
        p.lathe([(.56, 6.0), (.60, 6.1), (.60, 6.5), (.50, 7.0), (.30, 7.7), (.02, 8.3)], "gloss", "#e23a2a", 28, (x, 0, 0))
        p.ball((x, 0, 8.3), .10, "goud", WHITE, 12, 8)
        for k in range(4):
            a = PI / 4 + k * PI / 2
            q = Part()
            q.box(.5, 1.05, -.05, .05, .42, 1.5, "gloss", "#2f7dff", .03).box(.5, .80, -.05, .05, 1.5, 2.1, "gloss", "#2f7dff", .03)
            p.put(q, [(x, 0, 0)], a)
        p.ball((x, -.50, 3.9), .30, "darkglass", "#6fb4d8", 18, 12)
        p.lathe([(.30, 0), (.38, .02), (.38, .10), (.30, .12)], "goud", WHITE, 22, (0, 0, 0)) if False else None
    p.box(-4.5, 4.5, -.28, .28, 5.35, 6.15, "paint", "#17306f", .08)
    for s in (-1, 1):
        for z in (5.42, 6.08):
            p.box(-4.4, 4.4, s * .29 - .03, s * .29 + .03, z - .04, z + .04, "glow", "#fff1c4", 0)
        for k, x in enumerate((-3.6, -2.7, 2.7, 3.6)):
            q = Part()
            upright(q, ster(.27), [], 0, .06, "goud", WHITE)
            p.put(q, [(x, s * .29 + (0 if s < 0 else .06), 5.75)], 0)
    q = Part()
    ray = ster(2.55, .74, 14)
    upright(q, ray, [], .12, .24, "gloss", GOLD)
    p.put(q, [(0, 0, 7.3)], 0)
    ell(p, (0, 0, 7.3), (1.55, .62, 1.55), "#ffd743", "gloss", 40, 24)
    for s in (-1, 1):                                       # a friendly face on both sides
        for x in (-.5, .5):
            ell(p, (x, s * .57, 7.55), (.14, .07, .20), "#2a1c10", "gloss", 14, 10)
            ell(p, (x * 1.75, s * .47, 7.12), (.19, .06, .14), "#ff8f3a", "gloss", 14, 10)
        t = np.linspace(-1.0, 1.0, 15)
        p.pipe(np.column_stack([np.sin(t) * .62, s * (.60 - .10 * np.abs(t)), 7.30 - np.cos(t) * .42 + .02]), .055, "gloss", "#2a1c10", 8)
    return p


def man():
    """An astronaut full of air, nine metres high, with one hand on his hip; he looks towards -y. The arm that waves is XArm."""
    p = Part()
    W, G, R_, N = "#f7f7f2", "#c9ced4", "#e23a2a", "#17306f"
    for s in (-1, 1):
        ell(p, (s * 1.02, -.28, .42), (.86, 1.18, .50), N, "gloss", 28, 16)
        ell(p, (s * .98, 0, 1.55), (.84, .84, 1.35), W, "gloss", 28, 18)
        p.lathe([(.80, 0), (.90, .08), (.90, .30), (.80, .38)], "gloss", R_, 28, (s * .98, 0, 1.05))
    ell(p, (0, 0, 4.05), (1.95, 1.55, 2.05), W, "gloss", 40, 26)
    p.lathe([(1.88, 0), (1.99, .08), (1.99, .34), (1.88, .42)], "gloss", N, 40, (0, 0, 3.0), squash=.80)
    ell(p, (0, 1.55, 4.35), (1.30, .85, 1.55), G, "gloss", 28, 18)
    for s in (-1, 1):
        p.cyl((s * .62, 1.95, 3.1), (s * .62, 1.95, 5.9), .34, "gloss", R_, 20)
    # a panel with buttons, and a star
    q = Part().box(-.78, .78, -.12, .10, -.45, .45, "gloss", G, .08)
    for k, c in enumerate((R_, GOLD, "#2fbf4a", "#2f7dff")):
        q.ball((-.48 + k * .32, -.13, .12), .12, "gloss", c, 14, 8)
    q.box(-.55, .55, -.16, -.10, -.32, -.14, "glow", "#8fe8ff", .01)
    p.put(q, [(0, -1.53, 4.0)], R=rotx(-.05))
    q = Part()
    upright(q, ster(.46), [], 0, .10, "gloss", GOLD)
    p.put(q, [(0, -1.47, 5.06)], R=rotx(.36))
    p.lathe([(1.12, 0), (1.30, .10), (1.30, .36), (1.12, .46)], "gloss", R_, 36, (0, 0, 5.72))
    ell(p, (0, 0, 7.22), (1.82, 1.74, 1.68), W, "gloss", 40, 26)
    ell(p, (0, -.62, 7.22), (1.42, 1.28, 1.16), "#17306f", "gloss", 36, 22)
    ell(p, (0, -.86, 7.24), (1.16, 1.12, .92), "#ffb53a", "goud", 36, 22)
    for s in (-1, 1):
        p.cyl((s * 1.70, 0, 7.2), (s * 1.98, 0, 7.2), .46, "gloss", R_, 24)
    p.cyl((1.98, 0, 7.4), (2.15, 0, 8.7), .05, "steel", WHITE, 8).ball((2.15, 0, 8.78), .16, "gloss", R_, 14, 8)
    # the other hand rests on his hip
    ell(p, (-2.22, -.02, 4.62), (.62, .60, 1.05), W, "gloss", 24, 16, R=roty(.62))
    ell(p, (-2.35, -.35, 3.62), (.52, .52, .82), W, "gloss", 24, 16, R=roty(-.75))
    ell(p, (-1.86, -.62, 3.12), (.48, .46, .46), N, "gloss", 22, 14)
    # ropes to the ground, and little flags on them
    for x, y in ((-3.6, -2.2), (3.6, -2.2), (-3.6, 2.6), (3.6, 2.6)):
        p.cyl((x * .42, y * .3, 4.6), (x, y, .05), .03, "touw", WHITE, 7).box(x - .16, x + .16, y - .16, y + .16, 0, .22, "paint", GOLD, .03)
    return p


def roty(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])


def arm():
    """The arm that waves: its shoulder in the origin, up along z."""
    p = Part()
    W, R_, N = "#f7f7f2", "#e23a2a", "#17306f"
    ell(p, (.10, 0, .55), (.62, .60, 1.05), W, "gloss", 24, 16, R=roty(.35))
    ell(p, (.42, 0, 1.72), (.54, .54, .98), W, "gloss", 24, 16)
    p.lathe([(.50, 0), (.60, .08), (.60, .26), (.50, .34)], "gloss", R_, 26, (.42, 0, 2.18))
    ell(p, (.42, 0, 2.86), (.56, .34, .52), N, "gloss", 24, 16)
    for k in range(4):
        x = (k - 1.5) * .27
        ell(p, (.42 + x * 1.15, 0, 3.36 - abs(k - 1.5) * .06), (.15, .15, .36), N, "gloss", 14, 10, R=roty(x * .5))
    ell(p, (-.16, 0, 2.92), (.15, .15, .34), N, "gloss", 14, 10, R=roty(-.9))
    return p


def bord():
    """The frame round the countdown: 22 by 6.4 m, its middle 11.4 above the ground; the game writes on it 0.75 m before its middle. Seen from -y."""
    p = Part()
    w, h, z = 22.0, 6.4, 11.4
    for s in (-1, 1):
        A = (s * 9, 0, 0)
        truss(p, (s * 9, -.5, .5), (s * 9, -.5, z - h / 2 - .1), (0, 1, 0), 1.0, 6, .09, "paint", "#ffffff")
        p.box(s * 9 - .9, s * 9 + .9, -.9, .9, 0, .55, "concrete", "#c9c6bc", .06)
        for k in range(4):
            p.box(s * 9 - .68, s * 9 + .68, -.68, .68, 1.6 + k * 1.7, 1.9 + k * 1.7, "paint", "#e23a2a", .03)
    p.box(-w / 2, w / 2, -.5, .5, z - h / 2, z + h / 2, "gloss", "#101a33", .1)
    for a, b in ((z - h / 2 - .35, z - h / 2 + .12), (z + h / 2 - .12, z + h / 2 + .35)):
        p.box(-w / 2 - .4, w / 2 + .4, -.72, .72, a, b, "paint", "#e23a2a", .08)
    for s in (-1, 1):
        p.box(s * (w / 2 - .10), s * (w / 2 + .36), -.69, .69, z - h / 2 + .05, z + h / 2 - .05, "paint", "#e23a2a", .02)
    n = 24
    for zz in (z - h / 2 - .12, z + h / 2 + .12):
        for i in range(n):
            p.ball((-w / 2 + (i + .5) * w / n, -.74, zz), .12, "glow", "#fff1c4", 10, 6)
    # stars and a little rocket at both ends of the numbers
    for x, y, r in ((-9.6, 1.9, .42), (-8.2, -2.0, .30), (9.6, -1.8, .42), (8.4, 2.1, .30), (-7.0, 2.3, .22), (7.0, -2.4, .22)):
        q = Part()
        upright(q, ster(r), [], 0, .06, "goud", WHITE)
        p.put(q, [(x, -.51, z + y)], 0)
    for x, t in ((-8.7, .5), (8.7, -.5)):
        q = Part()
        q.lathe([(.02, -1.15), (.30, -1.1), (.42, -.7), (.46, 0), (.36, .7), (.16, 1.15), (.02, 1.3)], "gloss", "#ffffff", 22)
        q.lathe([(.37, .68), (.17, 1.17), (.02, 1.33)], "gloss", "#e23a2a", 22).ball((0, -.42, .15), .17, "darkglass", "#6fb4d8", 14, 9)
        for k in range(3):
            v = Part().box(.3, .82, -.05, .05, -1.35, -.55, "gloss", "#e23a2a", .03)
            q.put(v, [(0, 0, 0)], PI / 2 + k * 2 * PI / 3)
        ell(q, (0, 0, -1.55), (.20, .20, .46), GOLD, "gloss", 14, 10)
        p.put(q, [(x, -.72, z)], R=roty(t))
    # on top a star with a tail
    q = Part()
    upright(q, ster(1.15), [], 0, .26, "goud", WHITE)
    p.put(q, [(0, .1, z + h / 2 + 1.5)], 0)
    return p


def alle(parts):
    for i in range(8):
        parts["XPlaneet%d" % i], parts["XVoet%d" % i] = planeet(i), voet(i)
    parts["XPad"], parts["XPoort"], parts["XMan"], parts["XArm"], parts["XBord"] = pad(), poort(), man(), arm(), bord()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, LOOSE)
        T, Rz = Matrix.Translation, lambda a: Matrix.Rotation(-math.radians(a), 4, "Z")
        # the game's x is along the path; here it runs away from the camera at -x
        obs["XPad"].matrix_world = T((0, 0, .02))
        for i in range(8):
            x, y = 6 + i * 4.9, (-4.6 if i % 2 else 4.6)
            obs["XVoet%d" % i].matrix_world = T((x, y, 0)) @ Rz(-90)
            obs["XPlaneet%d" % i].matrix_world = T((x, y, 1.45 + PLANETS[i][1])) @ Rz(-90)
        obs["XPoort"].matrix_world = T((-1.5, 0, 0)) @ Rz(270)
        obs["XMan"].matrix_world = T((10, 17, 0)) @ Rz(270)
        obs["XArm"].matrix_world = T((10, 17, 0)) @ Rz(270) @ T((1.72, 0, 5.05))
        obs["XBord"].matrix_world = T((-4, 34, 0)) @ Rz(270)
        stage(0)
        shoot(out / "ruimte1.png", (-24, -3, 4.2), (8, 5, 4.6), 26, (1100, 700), 10)
        shoot(out / "ruimte2.png", (5, -7.5, 4.0), (22, 2.5, 1.6), 26, (1100, 700), 10)
        shoot(out / "ruimte3.png", (-14, 22, 5), (-2, 32, 8), 24, (1100, 700), 10)
    else:
        export(parts, True, LOOSE)
