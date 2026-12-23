"""Toys and small decoration for the bedroom and the other rooms upstairs. Front +x, right +y."""
import math
import numpy as np
from kit import lin, mix, shade, put, circle, rounded, spline
from plan import *
import furniture as F

PI = math.pi
BRIGHT = ("#d8382c", "#f2b933", "#2f7fa8", "#4f9a4b", "#e8822e", "#7b5aa8", "#f4efe2")


def teddy(k, x, y, z, yaw=0., s=.5, col="#b98555"):
    """Sitting bear, s metres high."""
    with k.at(x, y, z, yaw, scale=s):
        lite = mix(col, "#fff2dc", .6)
        k.ball(0, 0, .3, .2, .215, .27, "Plush", col, 24, 16); k.ball(.07, 0, .3, .15, .15, .2, "Plush", lite, 20, 12); k.ball(.02, 0, .72, .2, .225, .2, "Plush", col, 26, 16); k.ball(.18, 0, .675, .085, .1, .075, "Plush", lite, 18, 12)
        k.ball(.262, 0, .705, .02, .032, .022, "Gloss", "#1b1512", 12, 8); k.tube([(.255, -.04, .655), (.262, 0, .64), (.255, .04, .655)], .006, "Plain", "#3a2a20", 6)
        for q in (-1, 1):
            k.ball(0, q * .17, .89, .05, .08, .08, "Plush", col, 16, 10); k.ball(.035, q * .17, .89, .03, .05, .05, "Plush", lite, 14, 8); k.ball(.2, q * .075, .765, .018, .02, .022, "Gloss", "#120d0a", 12, 8)
            k.ball(.1, q * .23, .42, .075, .075, .17, "Plush", col, 16, 12, pitch=.75, roll=-q * .35); k.ball(.25, q * .15, .1, .2, .09, .09, "Plush", col, 18, 12, yaw=q * .2); k.ball(.425, q * .185, .115, .03, .07, .085, "Plush", lite, 14, 10)
        k.tube([(.13 * math.cos(a), .15 * math.sin(a), .55) for a in np.linspace(0, math.tau, 25)[:-1]], .025, "Fabric", "#c8342b", 8, closed=True)
        for q in (-1, 1):
            k.ball(.16, q * .055, .545, .03, .055, .04, "Fabric", "#c8342b", 12, 8)


def globe(k, x, y, z, r=.16, stand=WALNUT):
    k.cyl(x, y, z, z + .03, r * .6, "Wood", stand, 28, b=.008); k.cyl(x, y, z + .03, z + r * .42, .012, "Metal", BRASS, 10)
    c = (x, y, z + r * 1.5); k.ball(*c, r, mat="Gloss", col="#2d7fb5", n=36, m=22); g = np.random.default_rng(5)
    for a, e, q, m in ((.3, .5, .42, 9), (1.2, .1, .34, 8), (2.4, .6, .4, 9), (3.6, -.2, .4, 8), (4.5, .35, .36, 8), (5.4, -.4, .3, 7), (.0, 1.4, .3, 9), (0, -1.4, .3, 9)):      # land: patches that follow the ball
        o = np.array([math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)]); u = np.cross(o, (0, 0, 1.)); u /= np.linalg.norm(u); v = np.cross(u, o); n = 18; rr = q * (1 + .35 * np.sin(np.arange(n) * 2.1 + a) * g.uniform(.5, 1., n))
        rings = []
        for f in (0., .55, 1.):
            rings.append([o + (u * math.cos(t) + v * math.sin(t)) * rr[i % n] * f for i, t in enumerate(np.linspace(0, math.tau, n + 1))])
        R = np.array(rings); R /= np.linalg.norm(R, axis=-1)[..., None]; k.grid(np.array(c) + R * (r * 1.006), R, R[..., :2], "Gloss", "#f1efe8" if abs(e) > 1 else ("#6ba04c", "#c9a55a", "#4f8a4b")[int(a) % 3])
    k.tube([(c[0] + 1.1 * r * math.cos(t) * .92, c[1] + 1.1 * r * math.cos(t) * .39, c[2] + 1.1 * r * math.sin(t)) for t in np.linspace(-PI / 2, PI / 2, 24)], .009, "Metal", BRASS, 8)


def blocks(k, x, y, z, s=.075, seed=1, n=7):
    """Little tower of wooden blocks."""
    g = np.random.default_rng(seed); pts = [(-1, 0, 0), (0, 0, 0), (1, 0, 0), (-.5, 0, 1), (.55, 0, 1), (0, 0, 2), (0, 0, 3)][:n]
    for i, (a, b, c) in enumerate(pts):
        k.cbox(x + a * s * 1.05, y + b * s, z + (c + .5) * s, s, s, s, "Satin", BRIGHT[(i + seed) % 6], .006, yaw=g.uniform(-.15, .15))
    k.ball(x, y, z + s * n / 2 + s * .9, .03, mat="Satin", col=SUN, n=12, m=8) if 0 else None


def bin_(k, y, z, w, d, h, col, x0=.02):
    """Toy box on a shelf, with a hole to grab it and toys that stick out."""
    k.box(x0, x0 + d, y - w / 2, y + w / 2, z, z + h, "Satin", col, .015); k.plane(x0 + .02, x0 + d - .02, y - w / 2 + .02, y + w / 2 - .02, z + h + .001, "Plain", shade(col, .25)); k.box(x0 + d, x0 + d + .003, y - .05, y + .05, z + h * .68, z + h * .68 + .025, "Plain", "#1a1c20", .001)
    g = np.random.default_rng(int(abs(y * 100 + z * 37)) + 3)
    for i in range(5):
        a, b = x0 + g.uniform(.08, d - .07), y + g.uniform(-w / 2 + .07, w / 2 - .07); q = g.uniform(.035, .055); c = BRIGHT[int(g.integers(6))]
        (k.ball(a, b, z + h + q * .4, q, mat="Gloss", col=c, n=16, m=10) if i % 2 else k.cbox(a, b, z + h + q * .5, q * 1.6, q * 1.4, q * 1.4, "Satin", c, .006, yaw=g.uniform(0, 3), pitch=g.uniform(-.4, .4)))


def games(k, y, z, w=.3, d=.26, n=4, seed=0, x=.16):
    g = np.random.default_rng(seed); h = 0
    for i in range(n):
        t = g.uniform(.035, .06); c = BRIGHT[int(g.integers(6))]; k.cbox(x, y + g.uniform(-.01, .01), z + h + t / 2, d, w, t, "Satin", c, .003, yaw=g.uniform(-.06, .06)); k.cbox(x + d / 2 + .001, y, z + h + t / 2, .003, w * .5, t * .4, "Satin", "#ffffff", 0); h += t


def ribbon(k, P, up, w, mat, col, th=.006, lips=0., lipcol=None):
    """Band along a path with a given upward direction per point; lips: raised edges."""
    P, up = np.asarray(P, float), np.asarray(up, float); t = np.gradient(P, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]; up = up - (up * t).sum(1)[:, None] * t; up /= np.linalg.norm(up, axis=1)[:, None]; s = np.cross(t, up); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
    def face(a, b, n):
        k.grid(np.stack([a, b], 0), np.stack([n, n], 0), np.stack([np.stack([L, 0 * L], 1), np.stack([L, 0 * L + w], 1)], 0), mat, col)
    h = w / 2; face(P - s * h + up * th, P + s * h + up * th, up); face(P - s * h, P + s * h, -up)
    for q in (-1, 1):
        if lips:
            k.tube(P + s * h * q + up * (th + lips / 2), lips / 2 + .002, mat, lipcol or col, 6)
        else:
            face(P + s * h * q, P + s * h * q + up * th, s * q)


def looptrack(k, x0, y, z, z0=.95, R=.34, col=ORANGE):
    """Orange race track: starts high, dives, goes over its head and runs out. Along +x."""
    pts, ups = [], []
    for a in np.linspace(0, 1, 30):                                                                       # ramp
        s = a * a * (3 - 2 * a); pts.append((x0 + a * 1.9, y, z + .03 + (z0 - .03) * (1 - s))); ups.append((0, 0, 1.))
    cx = x0 + 2.35; n = 48
    pts.append((x0 + 2.15, y, z + .03)); ups.append((0, 0, 1.))
    for i in range(n + 1):
        a = math.tau * i / n; pts.append((cx + R * math.sin(a), y + .16 * i / n, z + .03 + R - R * math.cos(a))); ups.append((-math.sin(a), 0, math.cos(a)))
    for q in np.linspace(.25, 1.9, 10):
        pts.append((cx + q, y + .16, z + .03 + .06 * max(0, q - 1.3))); ups.append((0, 0, 1.))
    ribbon(k, pts, ups, .1, "Gloss", col, .006, .016)
    k.box(x0 - .05, x0 + .05, y - .07, y + .07, z, z + z0 - .01, "Satin", "#2f7fa8", .01); k.cbox(x0 + .75, y, z + .3, .03, .08, .58, "Satin", "#2f7fa8", .006)
    for s in (-1, 1):
        k.rod((cx, y + .08 + s * .13, z), (cx, y + .08 + s * .13, z + 2 * R + .12), .012, "Satin", "#2f7fa8", 8)
    k.box(cx - .015, cx + .015, y - .06, y + .22, z + 2 * R + .06, z + 2 * R + .13, "Satin", SUN, .006)
    for a, c in ((1.2, RED), (1.62, "#2f5fa8")):
        pass


def tipi(k, x, y, z, yaw, r=.95, h=2.5, col="#f2ead8"):
    """Play tent with an opening to +x."""
    n = 6; top = np.array([0, 0, h * .84])
    with k.at(x, y, z, yaw):
        an = [PI / n + math.tau * i / n for i in range(n)]; foot = [np.array([r * math.cos(a), r * math.sin(a), 0.]) for a in an]
        for i, f in enumerate(foot):
            e = top + (top - f) * .16; k.rod(f, e, .016, "Wood", OAK, 10)
        for i in range(n):
            a, b = foot[i] * .985, foot[(i + 1) % n] * .985; t = top * .985; N = np.cross(b - a, t - a); N /= np.linalg.norm(N); N = N if N[0] * (a + b)[0] + N[1] * (a + b)[1] > 0 else -N
            front = i == n - 1
            lo = 0.
            def panel(p, q, s, c, m="Fabric"):
                for sg in (1, -1):
                    P = np.array([p, q, s]) + N * .006 * sg; k._push(m, P, np.broadcast_to(N * sg, (3, 3)), np.stack([P @ ((b - a) / np.linalg.norm(b - a)), P[:, 2]], 1), lin(c), None, [(0, 1, 2)], None)
            if front:                                                                                      # two flaps tied back
                m = (a + b) / 2
                for p, q in ((a, b), (b, a)):
                    mid = p + (t - p) * .42; inn = p + (q - p) * .13; topi = p * .0 + (a + b) / 2 * .3 + t * .7
                    panel(p, inn, mid, col); panel(mid, inn * .42 + mid * .58, topi, col); panel(mid, topi, t, col); k.tube([mid + N * .02, (inn * .42 + mid * .58) + N * .03, topi + N * .01], .02, "Fabric", shade(col, .9), 8); k.ball(*(inn * .42 + mid * .58 + N * .04), .035, mat="Fabric", col=RED, n=12, m=8)
            else:
                panel(a, b, t, col)
                for lo_, hi_, c in ((.0, .07, SEA), (.16, .2, SUN), (.42, .46, ORANGE)):                   # bands of colour
                    A, B, C, D = a + (t - a) * lo_, b + (t - b) * lo_, b + (t - b) * hi_, a + (t - a) * hi_
                    for sg in (1, -1):
                        k.quad([p + N * .009 * sg for p in (A, B, C, D)], "Fabric", c, normal=tuple(N * sg))
        for i in range(n):                                                                                 # fairy lights along the poles
            for q in np.linspace(.08, .95, 9):
                p = foot[i] + (top - foot[i]) * q; o = np.array([p[0], p[1], 0.]); o = o / max(.01, np.linalg.norm(o)) * .035; k.ball(*(p + o), .014, mat="Lamp", col=(1., .78, .42), n=8, m=6)
        k.tube([(0.035 * math.cos(a), .035 * math.sin(a), h * .84 - .02) for a in np.linspace(0, math.tau, 13)[:-1]], .02, "Fabric", RED, 8, closed=True); k.prism(circle(0, 0, r * .82, 30), 0, .05, "Plush", "#8fb8c9", b=.02, bottom=False)
        for q, c, a in ((-.25, SUN, .3), (.28, RED, -.4), (.02, SEA, 0.)):
            F.pillow(k, -.42 + abs(q) * .3, q, .25, .4, c, a, 1.0)


def hang(k, x, y, z, zc, pts=((0, 0),)):
    for a, b in pts:
        k.rod((x + a * .05, y + b * .05, zc), (x + a, y + b, z), .0022, "Plain", "#e9ecef", 4)


def orrery(k, x, y, z, zc):
    """The sun as a lamp, with its planets on brass arms."""
    k.rod((x, y, z), (x, y, zc), .012, "Metal", BRASS, 10); k.cyl(x, y, zc - .04, zc, .12, "Metal", BRASS, 28); k.ball(x, y, z, .24, mat="Lamp", col=(1., .74, .3), n=32, m=20); k.lathe([(.25, -.012), (.27, -.012), (.27, .012), (.25, .012), (.25, -.012)], "Metal", BRASS, 40, x=x, y=y, z=z)
    for i, (r, R, c, a) in enumerate(((.46, .04, "#b9a58c", .4), (.62, .06, "#e6b56a", 2.2), (.82, .07, "#2f7fc4", 4.0), (1.0, .055, "#c8502e", 5.6), (1.28, .15, "#d9a873", 1.2), (1.55, .12, "#e8cf93", 3.3), (1.76, .09, "#8fd0d8", 5.0), (1.95, .085, "#3c62c9", .1))):
        zz = z - .06 + i * .035; px, py = x + r * math.cos(a), y + r * math.sin(a); k.rod((x, y, zz), (px, py, zz), .006, "Metal", BRASS, 8); k.rod((px, py, zz), (px, py, zz + .05), .005, "Metal", BRASS, 6); k.ball(px, py, zz + .05 + R, R, mat="Gloss", col=c, n=24, m=14)
        if i == 5:
            k.lathe([(R * 1.3, -.002), (R * 2., -.002), (R * 2., .002), (R * 1.3, .002), (R * 1.3, -.002)], "Satin", "#c9a35a", 40, x=px, y=py, z=zz + .05 + R)
        if i == 2:
            k.ball(px + .11, py, zz + .16, .02, mat="Satin", col="#dcdcdc", n=12, m=8)


def robot(k, x, y, z, yaw=0., s=.3):
    with k.at(x, y, z, yaw, scale=s):
        c = "#8fa3ad"; k.cbox(0, 0, .42, .28, .4, .34, "Satin", c, .03); k.cbox(0, 0, .78, .26, .32, .26, "Satin", "#e8822e", .04); k.rod((0, 0, .91), (0, 0, 1.0), .012, "Metal", STEEL, 8); k.ball(0, 0, 1.02, .03, mat="Neon", col="#ff5a3a", n=12, m=8); k.box(.14, .15, -.12, .12, .36, .52, "Plain", "#1b2430", .004)
        for q in (-1, 1):
            k.ball(.135, q * .075, .81, .02, .04, .04, "Neon", "#8ff0ff", 12, 8); k.cbox(0, q * .24, .46, .1, .08, .26, "Satin", "#e8822e", .02); k.cbox(0, q * .1, .13, .16, .12, .26, "Satin", "#e8822e", .02); k.cbox(.03, q * .1, .03, .24, .14, .06, "Satin", "#3a4650", .02)
        for i, c in enumerate(("#f5cf3a", "#5cc46a", "#e0392c")):
            k.ball(.152, -.07 + i * .07, .4, .008, .02, .02, "Neon", c, 10, 6)


def toy(k, name, x, y, z, L, yaw=0., full=False):
    """Vehicle model scaled to a length; full: the finer one, for toys he walks up to."""
    import kit
    n = ("toy_" if full else "mini_") + name; put(k, n, x, y, z, yaw, L / kit.prop(n).size[0])
