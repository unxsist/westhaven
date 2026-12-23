"""The mobile crane once more: a round low cabin you look into, a tidy deck, a turning cab of glass, and wheels with real rims.
The measures and the pins are those of Tools/work/build.py (crane), so everything that moves stays where it was.
KraanBase, KraanPane, KraanTurn, KraanTurnPane, KraanWheel, KraanName; and for the excavator GraafHouse, GraafPane. Used by build.py. Game axes, metres."""
import math
import sys
from maker import *
from hall import on_wall, star_outline, NAVY_, YEL, RED_, STEEL_

SUN, DEEP, DARK, IRON, MID, CHROME, PALE = "#ffb91a", "#e09a06", "#23272d", "#3a3d41", "#737a80", "#dfe4e8", "#f5f7f8"
XZ = np.array([[1.0, 0, 0], [0, 0, -1.0], [0, 1.0, 0]])
WHEELS = (2.9, -1.55, -3.0)


def inset(r, d):
    r = np.asarray(r, float)
    e = unit(np.roll(r, -1, 0) - r)
    n = np.stack([-e[:, 1], e[:, 0]], 1)
    a, b = np.roll(n, 1, 0), n
    return r + (a + b) * (d / np.maximum(1.0 + np.sum(a * b, 1), .35))[:, None]


def plate(part, out, y0, y1, mat, col, bev=.03, flat=False):
    """A thick plate with the side view `out` (x, z) from y0 to y1, its edges broken. flat: `out` is (x, y) and it lies from z=y0 to y1."""
    from mathutils.geometry import tessellate_polygon
    from mathutils import Vector
    out = np.asarray(out, float)
    if area(out) < 0: out = out[::-1]
    w0, w1 = (y0, y1) if flat else (-y1, -y0)
    bev = min(bev, (w1 - w0) * .4)
    p, n = Part(), len(out)
    rings = [(inset(out, bev), w0), (inset(out, bev * .3), w0 + bev * .3), (out, w0 + bev), (out, w1 - bev), (inset(out, bev * .3), w1 - bev * .3), (inset(out, bev), w1)]
    q = rings[0][0]
    t = np.array(tessellate_polygon([[Vector((x, y, 0)) for x, y in q]]))
    s = np.cross(q[t][:, 1] - q[t][:, 0], q[t][:, 2] - q[t][:, 0])
    t[s < 0] = t[s < 0][:, ::-1]; t = t[np.abs(s) > 1e-9]
    p.add(mat, np.column_stack([q, np.full(n, w1)]), t, None, None, col)
    p.add(mat, np.column_stack([q, np.full(n, w0)]), t[:, ::-1], None, None, col)
    i = np.arange(n); j = (i + 1) % n
    for (a, za), (b, zb) in zip(rings[:-1], rings[1:]):
        P = np.concatenate([np.column_stack([a, np.full(n, za)]), np.column_stack([b, np.full(n, zb)])])
        p.add(mat, P, np.concatenate([np.stack([i, j, j + n], 1), np.stack([i, j + n, i + n], 1)]), None, None, col)
    part.put(p, R=np.eye(3) if flat else XZ)


def rbox(p, x0, x1, y0, y1, z0, z1, r, mat, col, bev=.03): plate(p, rrect(x0, x1, y0, y1, min(r, (x1 - x0) * .49, (y1 - y0) * .49), 6), z0, z1, mat, col, bev, flat=True)


def quad(p, a, b, c, d): p.sheet(np.array([[a, b], [d, c]], float), "pane", "#ffffff", smooth=False)


def arc(x, z, r, a0, a1, n=14): return [(x + r * math.cos(math.radians(a0 + (a1 - a0) * k / n)), z + r * math.sin(math.radians(a0 + (a1 - a0) * k / n))) for k in range(n + 1)]


def side(s): return (float(s), 0, 0)                                # `right` on a wall that looks to +y (s = 1) or to -y


def beacon(p, x, y, z):
    p.cyl((x, y, z), (x, y, z + .05), .11, "steel", IRON, 18)
    p.lathe([(.095, .05), (.095, .15), (.075, .20), (.03, .225), (.001, .23)], "lamp", "#ff9a1c", 18, (x, y, z))


def warning(p, x, y0, y1, z0, z1, n, s):
    """Slanting red and white, looking to +x (s = 1) or to the back."""
    p.box(x - .006, x + .006, y0, y1, z0, z1, "gloss", PALE, 0)
    w = (y1 - y0) / n; h = z1 - z0
    for k in range(0, n, 2):
        a = y0 + k * w
        o = np.clip([(a, z0), (a + w, z0), (a + w + h * .5, z1), (a + h * .5, z1)], (y0, z0), (y1, z1))
        on_wall(p, [(-s * (y - (y0 + y1) / 2), z - z0) for y, z in o][::1], (x + s * .008, (y0 + y1) / 2, z0), (0, -s, 0), (0, 0, 1), .004, "gloss", "#e02a1e")


def base(b, g):
    # ---- the frame, the deck and what hangs under it
    for s in (-1, 1): b.box(-4.45, 3.6, s * .46 - .09, s * .46 + .09, .70, 1.2, "steel", IRON, .02)
    for x in WHEELS: b.cyl((x, -.9, .535), (x, .9, .535), .10, "steel", MID, 16); b.ball((x, 0, .535), .22, "steel", IRON, 18, 10)
    b.cyl((-2.7, 0, .62), (2.7, 0, .62), .05, "steel", MID, 12)
    rbox(b, -4.52, 2.28, -1.27, 1.27, 1.20, 1.42, .10, "gloss", SUN, .04)
    b.box(-4.40, 2.18, -1.17, 1.17, 1.415, 1.432, "steel", "#8b9298", .004)
    for k in range(22):                                             # the ribs he sees from above
        x = -4.3 + k * .30
        if abs(x + .9) > .95: b.box(x - .015, x + .015, -1.12, 1.12, 1.43, 1.442, "steel", "#5d646a", .003)
    for s in (-1, 1):
        b.box(-4.36, 2.14, *sorted((s * 1.268, s * 1.276)), 1.27, 1.35, "gloss", NAVY_, 0)
        # Three lockers with handles, a step, and a mudguard round every wheel.
        for k in range(3):
            x0 = -.66 + k * .84
            b.box(x0, x0 + .80, *sorted((s * .74, s * 1.25)), .52, 1.17, "gloss", SUN if k != 1 else NAVY_, .04)
            b.box(x0 + .09, x0 + .71, *sorted((s * 1.245, s * 1.258)), .60, 1.09, "gloss", DEEP if k != 1 else "#24365c", .01)
            b.cyl((x0 + .30, s * 1.29, .93), (x0 + .50, s * 1.29, .93), .016, "steel", CHROME, 10)
            for x in (x0 + .30, x0 + .50): b.cyl((x, s * 1.25, .93), (x, s * 1.29, .93), .012, "steel", CHROME, 8)
        on_wall(b, star_outline(0, 0, .17, PI / 2), (.58, s * 1.258, .84), side(s), (0, 0, 1), .012, "gloss", YEL)
        plate(b, arc(-1.55, .535, .74, 8, 118) + arc(-3.0, .535, .74, 62, 172) + arc(-3.0, .535, .67, 172, 64) + arc(-1.55, .535, .67, 116, 8), *sorted((s * .82, s * 1.27)), "gloss", DARK, .02)
        b.box(-4.62, -4.52, *sorted((s * .78, s * 1.22)), 1.20, 1.40, "gloss", DARK, .02)
        for k, c in enumerate(("#ff2a1a", "#ff9a1c", "#ff2a1a")): b.cyl((-4.62, s * (.87 + k * .13), 1.30), (-4.645, s * (.87 + k * .13), 1.30), .052, "lamp", c, 18)
        for x in (-4.1, 2.02):                                      # the boxes of the legs
            b.box(x - .21, x + .21, *sorted((s * .2, s * 1.28)), .72, 1.06, "gloss", DARK, .03)
            b.box(x - .23, x + .23, *sorted((s * 1.25, s * 1.32)), .70, 1.08, "gloss", "#e02a1e", .02); b.box(x - .23, x + .23, *sorted((s * 1.30, s * 1.326)), .84, .94, "gloss", PALE, 0)
        b.box(-4.70, -4.62, *sorted((s * .3, s * .42)), .62, .92, "steel", IRON, .02)
    b.box(-4.58, -4.50, -1.24, 1.24, .92, 1.16, "gloss", DARK, .02); warning(b, -4.585, -1.2, 1.2, .95, 1.13, 12, -1)
    plate_no(b, "KRAAN-1", -4.60, .78, -1)
    b.cyl((-.9, 0, 1.40), (-.9, 0, 1.52), .92, "gloss", DARK, 40); b.cyl((-.9, 0, 1.50), (-.9, 0, 1.62), .80, "steel", MID, 40)
    for k in range(24): b.cyl((-.9 + .86 * math.cos(k * PI / 12), .86 * math.sin(k * PI / 12), 1.52), (-.9 + .86 * math.cos(k * PI / 12), .86 * math.sin(k * PI / 12), 1.55), .025, "steel", CHROME, 6)
    # Chrome exhaust and air filter behind the cabin, a rail, chains and blocks on the deck.
    b.cyl((2.10, .95, 1.42), (2.10, .95, 2.50), .085, "steel", CHROME, 18); b.pipe([(2.10, .95, 2.48), (2.10, .95, 2.62), (2.00, .95, 2.72)], .07, "steel", CHROME, 14)
    for z in (1.7, 1.86, 2.02, 2.18): b.cyl((2.10, .95, z), (2.10, .95, z + .05), .098, "steel", IRON, 18)
    b.cyl((2.08, -.95, 1.42), (2.08, -.95, 1.95), .16, "gloss", DARK, 20); b.lathe([(.19, 0), (.19, .10), (.10, .16), (.001, .16)], "gloss", DARK, 20, (2.08, -.95, 1.95))
    for k in range(3): b.box(-4.25 + k * .02, -3.75 + k * .02, -.95, -.55, 1.44 + k * .13, 1.56 + k * .13, "teak", "#c98f4a", .015)
    for y in (.55, .95): b.cyl((-4.0, y, 1.44), (-4.0, y, 1.62), .17, "rubber", "#222428", 20)
    # ---- the cabin: one round shape with the arch of the wheel in it
    low = [(2.34, 1.60), (2.34, 1.19)] + arc(2.9, .535, .70, 129, 6, 16) + [(3.70, .58), (4.36, .58), (4.60, .74), (4.71, .98), (4.72, 1.24), (4.66, 1.48), (4.56, 1.60)]
    plate(b, low, -1.27, 1.27, "gloss", SUN, .05)
    b.box(2.36, 3.62, -.80, .80, .70, 1.45, "gloss", DARK, .02)
    for s in (-1, 1):
        b.pipe([(x, s * 1.262, z) for x, z in arc(2.9, .535, .70, 146, 4, 18)], .035, "gloss", DARK, 10)
        b.box(2.40, 4.60, *sorted((s * 1.262, s * 1.278)), 1.34, 1.42, "gloss", NAVY_, .003)
        # Doors: a seam, a handle, and two steps to climb in.
        for x in (3.62, 4.50): b.box(x - .008, x + .008, *sorted((s * 1.262, s * 1.273)), 1.0 if x < 4 else .80, 1.60, "gloss", "#7a5204", 0)
        b.box(3.70, 3.90, *sorted((s * 1.27, s * 1.30)), 1.46, 1.50, "steel", CHROME, .01)
        for z in (.40, .16 + .06): b.box(3.78, 4.30, *sorted((s * .98, s * 1.24)), z, z + .05, "steel", MID, .012)
        for x in (3.80, 4.28): b.box(x - .02, x + .02, *sorted((s * 1.10, s * 1.14)), .24, .62, "steel", IRON, .006)
    # Pillars, the high back and the roof with a dark visor.
    rbox(b, 2.36, 2.80, -1.22, 1.22, 1.56, 2.50, .16, "gloss", SUN, .04)
    top = rrect(2.32, 4.20, -1.20, 1.20, .30, 8)
    plate(b, top, 2.46, 2.63, "gloss", PALE, .06, flat=True)
    plate(b, [(4.02, 2.44), (4.34, 2.40), (4.36, 2.46), (4.10, 2.56)], -1.12, 1.12, "gloss", DARK, .02)
    A0, A1, w0, w1 = (4.55, 1.60), (4.10, 2.48), 1.20, 1.12
    for s in (-1, 1):
        b.pipe([(A0[0], s * w0, A0[1] - .04), (4.36, s * 1.175, 2.0), (A1[0], s * w1, A1[1])], .055, "gloss", SUN, 14)
        b.pipe([(3.58, s * 1.225, 1.58), (3.58, s * 1.16, 2.48)], .045, "gloss", DARK, 12)
        b.pipe([(2.78, s * 1.225, 1.60), (4.54, s * 1.21, 1.60)], .035, "gloss", DARK, 10)
        quad(g, (2.80, s * 1.215, 1.60), (4.52, s * 1.20, 1.60), (4.10, s * 1.13, 2.47), (2.80, s * 1.16, 2.47))
        b.pipe([(4.40, s * 1.20, 1.72), (4.62, s * 1.44, 1.80), (4.62, s * 1.46, 2.28), (4.22, s * 1.17, 2.38)], .020, "steel", IRON, 8)
        rbox(b, 4.52, 4.66, *sorted((s * 1.36, s * 1.62)), 1.78, 2.22, .05, "gloss", DARK, .03); b.box(4.505, 4.522, *sorted((s * 1.39, s * 1.59)), 1.82, 2.18, "steel", CHROME, .004)
    b.pipe([(4.555, y, 1.59) for y in np.linspace(-1.2, 1.2, 5)], .035, "gloss", DARK, 10)
    G = np.array([[(x + .10 * (1 - (y / w) ** 2), y, z) for y in np.linspace(-w, w, 9)] for x, z, w in ((4.55, 1.60, 1.19), (4.33, 2.04, 1.15), (4.09, 2.48, 1.10))]); g.sheet(G, "pane", "#ffffff")
    for y in (-.62, .10): b.pipe([(4.66, y, 1.62), (4.56, y + .34, 1.88), (4.46, y + .62, 2.08)], .012, "rubber", "#15171a", 6); b.cyl((4.62, y, 1.60), (4.68, y, 1.62), .03, "steel", IRON, 10)
    # What you see inside: two seats, the dashboard and the wheel.
    b.box(2.8, 4.52, -1.15, 1.15, 1.36, 1.42, "fabric", "#3b4048", 0)
    for y in (-.56, .56):
        rbox(b, 3.12, 3.68, y - .26, y + .26, 1.42, 1.60, .10, "fabric", "#2f5fae", .04); plate(b, [(3.02, 1.56), (3.18, 1.56), (3.10, 2.12), (2.98, 2.10)], y - .25, y + .25, "fabric", "#2f5fae", .04)
        plate(b, [(2.98, 2.14), (3.08, 2.14), (3.06, 2.32), (2.96, 2.31)], y - .13, y + .13, "fabric", "#24478a", .03)
    plate(b, [(4.12, 1.42), (4.52, 1.42), (4.54, 1.60), (4.30, 1.72), (4.10, 1.66)], -1.12, 1.12, "gloss", "#2b3038", .04)
    for k, c in enumerate(("#39c46a", "#ffb52e", "#39a8e0")): b.cyl((4.16, -.10 + k * .13, 1.69), (4.15, -.10 + k * .13, 1.715), .035, "strip", c, 12)
    ang = np.linspace(0, 2 * PI, 25)[:-1]; c = np.array([3.74, -.56, 1.92]); u, v = np.array([0, 1., 0]), np.array([-.50, 0, .86]); v /= np.linalg.norm(v)
    b.pipe([tuple(c + .20 * (u * math.cos(t) + v * math.sin(t))) for t in ang], .017, "rubber", "#15171a", 8, loop=True); b.cyl(tuple(c), (4.22, -.56, 1.64), .025, "steel", IRON, 10)
    for t in (PI / 2, PI * 7 / 6, PI * 11 / 6): b.cyl(tuple(c), tuple(c + .20 * (u * math.cos(t) + v * math.sin(t))), .012, "steel", MID, 8)
    # The face: a dark mask with bright slats and our star, round headlights, a fat bumper.
    on_wall(b, rrect(-.62, .62, -.20, .20, .10), (4.722, 0, 1.16), (0, -1, 0), (0, 0, 1), .012, "gloss", DARK)
    for z in (1.04, 1.12, 1.20, 1.28): b.box(4.73, 4.752, -.54, .54, z - .012, z + .012, "steel", CHROME, .004)
    on_wall(b, star_outline(0, 0, .17, PI / 2), (4.752, 0, 1.16), (0, -1, 0), (0, 0, 1), .025, "gloss", YEL)
    for s in (-1, 1):
        on_wall(b, rrect(-.27, .27, -.17, .17, .13), (4.722, s * .93, 1.13), (0, -1, 0), (0, 0, 1), .016, "gloss", DARK)
        b.cyl((4.72, s * .87, 1.13), (4.756, s * .87, 1.13), .135, "steel", CHROME, 26); b.cyl((4.74, s * .87, 1.13), (4.764, s * .87, 1.13), .108, "lamp", "#fff3d0", 26)
        b.cyl((4.72, s * 1.10, 1.13), (4.752, s * 1.10, 1.13), .062, "lamp", "#ff9a1c", 18)
        b.cyl((4.80, s * .95, .60), (4.835, s * .95, .60), .07, "steel", CHROME, 18); b.cyl((4.82, s * .95, .60), (4.842, s * .95, .60), .055, "lamp", "#fff3d0", 18)
        b.cyl((3.55, s * .28, 2.70), (3.88, s * .28, 2.70), .030, "steel", "#e6b23a", 14); b.cyl((3.88, s * .28, 2.70), (4.02, s * .28, 2.70), .030, "steel", "#e6b23a", 18, r2=.095); b.box(3.60, 3.66, s * .28 - .02, s * .28 + .02, 2.62, 2.70, "steel", IRON, .004)
        beacon(b, 2.75, s * .92, 2.62)
    plate(b, rrect(4.50, 4.82, -1.29, 1.29, .14, 8), .40, .78, "gloss", DARK, .05, flat=True); warning(b, 4.822, -.72, .72, .66, .75, 10, 1)
    plate_no(b, "KRAAN-1", 4.828, .52, 1)
    write_on(b, "WESTHAVEN", (4.135, 0, 2.545), (0, -1, 0), (0, 0, 1), .10, .012, "gloss", NAVY_, spacing=1.15)


def plate_no(p, text, x, z, s):
    on_wall(p, rrect(-.30, .30, -.075, .075, .02), (x, 0, z), (0, -s, 0), (0, 0, 1), .010, "gloss", "#ffcf1e")
    write_on(p, text, (x + s * .010, 0, z - .042), (0, -s, 0), (0, 0, 1), .105, .006, "gloss", "#15171a", spacing=1.05)


def turn(t, g):
    """Origin: the middle of the ring, 1.6 above the ground. The boom pin at (-1.05, 0, 1.2), the ram at (.62, 0, .42)."""
    rbox(t, -1.55, 1.05, -1.18, 1.18, .02, .28, .22, "gloss", SUN, .05)
    t.box(-1.45, .95, -1.186, 1.186, .11, .17, "gloss", NAVY_, 0)
    for y in (-.46, .46):
        plate(t, [(-1.40, .22), (.55, .22), (.30, .42), (-.20, .62), (-.78, 1.42), (-1.32, 1.44), (-1.42, 1.30)], y - .06, y + .06, "gloss", SUN, .025)
        t.cyl((-1.05, y - .10, 1.2), (-1.05, y + .10, 1.2), .16, "steel", MID, 22)
    t.cyl((-1.05, -.60, 1.2), (-1.05, .60, 1.2), .09, "steel", CHROME, 18)
    for y in (-.2, .2): plate(t, [(.38, .26), (.88, .26), (.72, .55), (.52, .55)], y - .04, y + .04, "gloss", SUN, .015)
    t.cyl((.62, -.27, .42), (.62, .27, .42), .07, "steel", CHROME, 14)
    # The weight at the back, round and dark, with slanting stripes; the winch with its rope.
    rbox(t, -2.20, -1.42, -1.27, 1.27, .08, 1.02, .30, "gloss", DARK, .06)
    warning(t, -2.206, -.78, .78, .30, .52, 9, -1); on_wall(t, star_outline(0, 0, .16, PI / 2), (-2.203, 0, .76), (0, 1, 0), (0, 0, 1), .015, "gloss", YEL)
    for s in (-1, 1): t.cyl((-2.18, s * 1.02, .40), (-2.215, s * 1.02, .40), .07, "lamp", "#ff2a1a", 18)
    for k in range(15): t.cyl((-1.75, -.42 + k * .058, 1.26), (-1.75, -.42 + k * .058 + .040, 1.26), .235 + .012 * (k % 2), "steel", "#8f9aa4", 24)
    for y in (-.47, .47): t.cyl((-1.75, y - .025, 1.26), (-1.75, y + .025, 1.26), .34, "gloss", RED_, 28); t.cyl((-1.75, y - .045, 1.26), (-1.75, y + .045, 1.26), .10, "steel", CHROME, 18)
    # The engine under its hood.
    rbox(t, -1.36, .16, .56, 1.24, .26, 1.12, .14, "gloss", SUN, .06)
    for k in range(6): t.box(-1.18, -.10, 1.235, 1.262, .44 + k * .085, .475 + k * .085, "gloss", DARK, .006)
    t.cyl((-.95, .90, 1.1), (-.95, .90, 1.42), .055, "steel", CHROME, 14); t.pipe([(-.95, .90, 1.40), (-.95, .90, 1.48), (-1.05, .90, 1.54)], .05, "steel", CHROME, 12)
    # The cab of glass: posts, a red seat, two levers.
    x0, x1, y0, y1, z0, z1 = -.78, .98, -1.30, -.52, .30, 1.78
    rbox(t, x0, x1, y0, y1, z0 - .04, z0 + .34, .10, "gloss", SUN, .04); plate(t, rrect(x0 - .05, x1 - .22, y0 - .04, y1 + .04, .14, 8), z1 - .02, z1 + .12, "gloss", PALE, .05, flat=True)
    front = [(x1 - .03, z0 + .32), (x1 - .02, z0 + .72), (x1 - .34, z1)]
    for y in (y0 + .04, y1 - .04):
        t.pipe([(x, y, z) for x, z in front], .035, "gloss", SUN, 12); t.cyl((x0 + .05, y, z0 + .3), (x0 + .05, y, z1), .045, "gloss", SUN, 12); t.cyl((.12, y, z0 + .3), (.12, y, z1), .03, "gloss", DARK, 10)
        g.sheet(np.array([[(x0 + .05, y, z0 + .34), (x1 - .03, y, z0 + .34)], [(x0 + .05, y, z0 + .72), (x1 - .02, y, z0 + .72)], [(x0 + .05, y, z1), (x1 - .34, y, z1)]]), "pane", "#ffffff", smooth=False)
    g.sheet(np.array([[(x, y0 + .05, z), (x, y1 - .05, z)] for x, z in front]), "pane", "#ffffff", smooth=False)
    quad(g, (x0 + .05, y0 + .05, z0 + .34), (x0 + .05, y1 - .05, z0 + .34), (x0 + .05, y1 - .05, z1), (x0 + .05, y0 + .05, z1))
    rbox(t, -.52, -.04, -1.13, -.69, .62, .78, .10, "fabric", "#c8332c", .04); plate(t, [(-.62, .74), (-.46, .74), (-.52, 1.34), (-.64, 1.33)], -1.12, -.70, "fabric", "#c8332c", .04)
    for y in (-1.16, -.66): t.box(-.40, .02, y - .05, y + .05, .84, .90, "gloss", DARK, .015); t.cyl((-.02, y, .88), (.03, y, 1.06), .012, "steel", CHROME, 8); t.ball((.03, y, 1.07), .032, "gloss", "#15171a", 12, 8)
    for y in (-1.14, -.68): t.box(.56, .66, y - .07, y + .07, 1.90, 2.02, "gloss", DARK, .02); t.box(.66, .672, y - .055, y + .055, 1.915, 2.005, "lamp", "#fff3d0", .004)
    beacon(t, -.40, -.91, 1.90)
    t.pipe([(-.05, -1.32, .52), (-.05, -1.39, .56), (-.05, -1.39, 1.18), (-.05, -1.32, 1.22)], .014, "steel", CHROME, 8)


def house(h, g):
    """The upper part of the excavator (DiggerHouse in Tools/work/build.py). Origin: the middle of its ring, 1.05 above the ground.
    The foot of the boom at (.55, .06, .62), the rams at (1.08, .06, .42); the dog sits on the hood at 1.5."""
    rbox(h, -1.98, 1.48, -1.25, 1.25, .08, .34, .18, "gloss", DARK, .04)
    h.box(-1.6, 1.3, -1.256, 1.256, .18, .24, "gloss", SUN, 0)
    # The weight: a big round back with slanting stripes, our star and red lamps.
    back = [(-1.72, -1.30)] + [(-1.95 - .64 * math.cos(-PI / 2 + PI * k / 22), 1.30 * math.sin(-PI / 2 + PI * k / 22)) for k in range(23)] + [(-1.72, 1.30)]
    plate(h, back, .14, 1.20, "gloss", DARK, .07, flat=True); plate(h, [(x * .985 - .03, y * .97) for x, y in back], 1.18, 1.36, "gloss", SUN, .06, flat=True)
    on_wall(h, star_outline(0, 0, .19, PI / 2), (-2.585, 0, .92), (0, 1, 0), (0, 0, 1), .03, "gloss", YEL)
    for k in range(-7, 8):                                          # around the curve
        a = k * .085; x, y = -1.95 - .647 * math.cos(a), 1.315 * math.sin(a)
        n = np.array([-math.cos(a) * 1.315, math.sin(a) * .647]); n /= np.linalg.norm(n)
        on_wall(h, [(-.058, 0), (.056, 0), (.086, .20), (-.028, .20)], (x, y, .40), (n[1], -n[0], 0), (0, 0, 1), .012, "gloss", "#e02a1e" if k % 2 else PALE)
    for s in (-1, 1): h.cyl((-2.33, s * .98, .78), (-2.41, s * .99, .78), .065, "lamp", "#ff2a1a", 18)
    # The engine: louvres, a blue line, a chrome pipe, rails to hold on to.
    rbox(h, -1.82, -.36, -1.27, 1.27, .32, 1.42, .12, "gloss", SUN, .06); rbox(h, -1.66, -.50, -1.12, 1.12, 1.40, 1.50, .10, "gloss", DARK, .03)
    for k in range(8): h.box(-1.55 + k * .13, -1.49 + k * .13, -.92, .92, 1.50, 1.515, "steel", IRON, .003)
    for s in (-1, 1):
        for k in range(6): h.box(-1.62, -.80, *sorted((s * 1.262, s * 1.288)), .66 + k * .085, .695 + k * .085, "gloss", DARK, .006)
        h.box(-1.80, -.38, *sorted((s * 1.266, s * 1.276)), .42, .52, "gloss", NAVY_, 0)
        h.pipe([(-1.70, s * 1.18, 1.42), (-1.70, s * 1.18, 1.80), (-1.62, s * 1.18, 1.86), (-.70, s * 1.18, 1.86), (-.62, s * 1.18, 1.80), (-.62, s * 1.18, 1.42)], .022, "gloss", SUN, 10)
    h.cyl((-1.1, .78, 1.48), (-1.1, .78, 1.98), .075, "steel", CHROME, 18); h.pipe([(-1.1, .78, 1.96), (-1.1, .78, 2.06), (-1.24, .78, 2.14)], .062, "steel", CHROME, 14)
    h.cyl((-.95, -.58, 1.48), (-.95, -.58, 1.68), .15, "gloss", DARK, 20); h.lathe([(.18, 0), (.18, .07), (.08, .12), (.001, .12)], "gloss", DARK, 20, (-.95, -.58, 1.68))
    # The tank at the right with steps up, and the name.
    rbox(h, -.38, .64, .36, 1.27, .32, 1.20, .12, "gloss", SUN, .05); h.box(-.30, .56, 1.266, 1.276, .42, .52, "gloss", NAVY_, 0)
    on_wall(h, star_outline(0, 0, .19, PI / 2), (.13, 1.27, .84), side(1), (0, 0, 1), .014, "gloss", NAVY_)
    h.cyl((.40, .60, 1.19), (.40, .60, 1.27), .10, "gloss", RED_, 20)
    for k in range(3): h.box(.64, .92, .52, 1.20, .14 + k * .26, .19 + k * .26, "steel", MID, .012)
    h.pipe([(-.34, 1.18, 1.18), (-.34, 1.18, 1.58), (-.26, 1.18, 1.64), (.46, 1.18, 1.64), (.54, 1.18, 1.58), (.54, 1.18, 1.18)], .022, "gloss", SUN, 10)
    for y in (-.22, .28): plate(h, [(-.1, .3), (1.22, .3), (1.22, .44), (.78, .82), (.38, .82)], y - .05, y + .05, "gloss", SUN, .02)
    for x, z, r in ((.55, .62, .09), (1.08, .42, .07)): h.cyl((x, -.32, z), (x, .40, z), r, "steel", CHROME, 16)
    # The cab: a round roof, thin posts and glass all round, so you see him work.
    x0, x1, y0, y1, z0, z1 = -.32, 1.46, -1.28, -.30, .34, 1.98
    rbox(h, x0, x1, y0, y1, z0 - .04, z0 + .36, .12, "gloss", SUN, .05); h.box(x0 + .02, x1 - .06, y0 - .004, y0 + .01, z0 + .10, z0 + .19, "gloss", NAVY_, 0)
    plate(h, rrect(x0 - .06, x1 - .20, y0 - .05, y1 + .05, .18, 8), z1 - .02, z1 + .13, "gloss", PALE, .06, flat=True); plate(h, [(1.18, 1.95), (1.44, 1.90), (1.46, 1.95), (1.22, 2.03)], y0 + .02, y1 - .02, "gloss", DARK, .015)
    front = [(x1 - .03, z0 + .34), (x1 - .01, z0 + .72), (x1 - .30, z1)]
    for y in (y0 + .045, y1 - .045):
        h.pipe([(x, y, z) for x, z in front], .038, "gloss", SUN, 12); h.cyl((x0 + .06, y, z0 + .3), (x0 + .06, y, z1), .05, "gloss", SUN, 12); h.cyl((.50, y, z0 + .3), (.50, y, z1), .03, "gloss", DARK, 10)
        g.sheet(np.array([[(x0 + .06, y, z0 + .34), (x1 - .03, y, z0 + .34)], [(x0 + .06, y, z0 + .72), (x1 - .01, y, z0 + .72)], [(x0 + .06, y, z1), (x1 - .30, y, z1)]]), "pane", "#ffffff", smooth=False)
    g.sheet(np.array([[(x, y0 + .06, z), (x, y1 - .06, z)] for x, z in front]), "pane", "#ffffff", smooth=False)
    quad(g, (x0 + .06, y0 + .06, z0 + .34), (x0 + .06, y1 - .06, z0 + .34), (x0 + .06, y1 - .06, z1), (x0 + .06, y0 + .06, z1))
    rbox(h, .02, .56, -1.02, -.56, .68, .82, .10, "fabric", "#c8332c", .04); plate(h, [(-.10, .78), (.08, .78), (.00, 1.36), (-.13, 1.35)], -1.01, -.57, "fabric", "#c8332c", .04); plate(h, [(-.13, 1.39), (-.03, 1.39), (-.05, 1.56), (-.15, 1.55)], -.91, -.67, "fabric", "#9d231d", .03)
    for y in (-1.10, -.48): h.box(.10, .58, y - .05, y + .05, .90, .97, "gloss", DARK, .02); h.cyl((.62, y, .95), (.67, y, 1.12), .012, "steel", CHROME, 8); h.ball((.67, y, 1.14), .036, "gloss", "#15171a", 14, 9)
    h.box(1.24, 1.30, -.62, -.42, 1.02, 1.18, "gloss", DARK, .015); h.box(1.232, 1.24, -.60, -.44, 1.04, 1.16, "strip", "#2a6fb0", 0)
    h.pipe([(1.47, -.80, z0 + .40), (1.46, -.60, z0 + .80), (1.38, -.55, z0 + 1.1)], .012, "rubber", "#15171a", 6)
    h.pipe([(1.38, y0, 1.50), (1.52, y0 - .16, 1.52), (1.52, y0 - .18, 1.42)], .016, "steel", IRON, 8); rbox(h, 1.47, 1.57, y0 - .29, y0 - .09, 1.10, 1.44, .04, "gloss", DARK, .02); h.box(1.462, 1.472, y0 - .27, y0 - .11, 1.13, 1.41, "steel", CHROME, .003)
    h.pipe([(.40, y0, .72), (.40, y0 - .06, .76), (.40, y0 - .06, 1.34), (.40, y0, 1.38)], .014, "steel", CHROME, 8)
    for y in (-1.10, -.48): h.box(1.02, 1.14, y - .09, y + .09, 2.10, 2.24, "gloss", DARK, .02); h.box(1.14, 1.152, y - .07, y + .07, 2.12, 2.22, "lamp", "#fff3d0", .004)
    h.box(.64, .70, .72, .90, .86, 1.02, "gloss", DARK, .015); h.box(.70, .712, .74, .88, .88, 1.0, "lamp", "#fff3d0", .004)
    beacon(h, .10, -.79, 2.11)


def wheel(w):
    """Its axle along y, the outside towards +y."""
    lying = np.array([[1.0, 0, 0], [0, 0, 1.0], [0, -1.0, 0]])
    q = Part()
    ty = [(.30, -.17), (.42, -.19), (.505, -.17), (.522, -.10), (.522, .10), (.505, .17), (.42, .19), (.30, .17)]
    q.lathe(ty, "rubber", "#1c1d20", 40)
    def out(prof, mat, col, seg=36):                                # seen from the outside (+z here) whatever way it is walked
        P = np.array([[(r * math.cos(a), r * math.sin(a), z) for r, z in prof] for a in np.linspace(0, 2 * PI, seg + 1)])
        q.sheet(P, mat, col, two=True)
    out([(.32, .17), (.305, .10), (.28, .04), (.22, .02), (.17, .07), (.12, .10), (.08, .10)], "steel", "#d9dee2")
    out([(.32, -.17), (.30, -.08), (.001, -.08)], "steel", "#5a5f64")
    out([(.085, .10), (.085, .17), (.06, .19), (.001, .19)], "gloss", RED_)
    for k in range(10):
        a = k * PI / 5
        q.cyl((.145 * math.cos(a), .145 * math.sin(a), .07), (.145 * math.cos(a), .145 * math.sin(a), .125), .017, "steel", CHROME, 8)
        q.cyl((.25 * math.cos(a + .3), .25 * math.sin(a + .3), .026), (.25 * math.cos(a + .3), .25 * math.sin(a + .3), .034), .026, "gloss", "#23272d", 12)
    w.put(q, R=lying)
    for k in range(34):
        for s in (-1, 1):
            bx = Part().box(-.020, .020, .012 if s > 0 else -.168, .168 if s > 0 else -.012, .512, .540, "rubber", "#24262a", .004)
            w.put(bx, R=roty(k * 2 * PI / 34 + s * .046))


def make(parts):
    base(parts["KraanBase"], parts["KraanPane"]); turn(parts["KraanTurn"], parts["KraanTurnPane"]); wheel(parts["KraanWheel"]); house(parts["GraafHouse"], parts["GraafPane"])
    n = parts["KraanName"]                                          # on the sides of the first piece of the boom
    for s in (-1, 1):
        write_on(n, "WESTHAVEN", (2.75, s * .318, -.075), side(s), (0, 0, 1), .20, .012, "gloss", "#ffffff", spacing=1.25)
        for x in (1.22, 4.02): on_wall(n, star_outline(0, 0, .095, PI / 2), (x, s * .318, -.01), side(s), (0, 0, 1), .012, "gloss", YEL)


def shots(obs, out):
    for n, o in obs.items(): o.location = (0, 6000, 0)
    def put(Y, a=0.):
        place(obs["KraanBase"], 0, Y, 0); place(obs["KraanPane"], 0, Y, 0); place(obs["KraanTurn"], -.9, Y, 1.6, a); place(obs["KraanTurnPane"], -.9, Y, 1.6, a)
        for k, x in enumerate(WHEELS):
            for s in (-1, 1): place(obs["KraanWheel"], x, Y + s * 1.06, .535, 0 if s > 0 else PI, copy=True)
    place(obs["GraafHouse"], 0, 80, 1.05); place(obs["GraafPane"], 0, 80, 1.05)
    if "graaf" in sys.argv:
        shoot(out / "graaf_a.png", (6.2, 74.6, 3.4), (-.2, 80, 2.0), 40, (1280, 720), 24)
        shoot(out / "graaf_b.png", (-6.2, 86, 3.8), (-.2, 80, 2.0), 40, (1280, 720), 24)
        return
    put(40)
    shoot(out / "kraan_a.png", (10.5, 48, 3.0), (.4, 40, 1.5), 40, (1280, 720), 24)
    shoot(out / "kraan_b.png", (-9.5, 31, 4.6), (-.4, 40, 1.5), 40, (1280, 720), 24)
    shoot(out / "kraan_c.png", (8.2, 36.2, 2.2), (3.6, 40, 1.55), 40, (1280, 720), 24)
