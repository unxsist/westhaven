"""The garage of Westhaven: the hall for the cars, the hangar for everything that flies and the quay for the boats.
Used by build.py. They stand in the bay itself, so what he sees through the windows is his own island.
Game axes, metres. He looks along +x from the open front; +y is on his right. The ride stands in the middle at 0,0,0."""
import math
from maker import *
import look

# Three slots of our own (Tools/ImportRide.py makes the materials): light that is always on, the floor and thin window panes.
look.TABLE.setdefault("strip", dict(kind="light", day=3.0, dark=3.0))
look.TABLE.setdefault("floor", dict(kind="mirror"))
look.TABLE.setdefault("pane", dict(kind="glass", opacity=.08))
import kit
from pathlib import Path
look.FONT = next((str(up / "Art/Fonts/BarlowCondensed-BlackItalic.ttf") for up in Path(__file__).resolve().parents if (up / "Art/Fonts/BarlowCondensed-BlackItalic.ttf").exists()), None)
kit.TILE.update(strip=1.0, floor=4.0, pane=3.0)

NAVY_, WHITE_, YEL, RED_, STEEL_, DARK_, SKY_, ORANGE_, GREEN_ = "#17325f", "#f3f5f7", "#ffc928", "#e2382e", "#c9d0d6", "#2a3038", "#57b4ea", "#ff7e24", "#35b565"
WARM, COOL, GOLD = "#fff1d8", "#dff1ff", "#ffd23a"
BACK, FRONT, SIDE_, HIGH_ = 19.0, -13.0, 13.0, 8.0


def star_outline(x, y, r, turn=0.0, inner=.47, n=5):
    return [(x + r * (1 if k % 2 == 0 else inner) * math.cos(turn + k * PI / n), y + r * (1 if k % 2 == 0 else inner) * math.sin(turn + k * PI / n)) for k in range(2 * n)]


def flat_plate(p, outline, z, thick, mat, col):
    o = np.array(outline)
    p.prism(o if area(o) > 0 else o[::-1], z, z + thick, mat, col)


def on_wall(p, outline, at, right, up, thick, mat, col):
    """A flat shape on a wall: the outline in (right, up), seen from the side it faces."""
    right, up = unit(right), unit(up)
    out = np.cross(up, right)
    q = Part()
    o = np.array(outline, float)
    q.prism(o if area(o) > 0 else o[::-1], 0., thick, mat, col)
    p.put(q, (tuple(at),), R=np.stack([right, up, out], 1))


def ring(p, r0, r1, z, thick, mat, col, seg=72):
    p.lathe([(r0, z), (r1, z), (r1, z + thick), (r0, z + thick), (r0, z)], mat, col, seg)


def round_rect_strip(p, x0, x1, y0, y1, r, z, w, mat, col, thick=.012):
    """A line that runs round a rectangle with round corners."""
    path = rrect(x0, x1, y0, y1, r, 10)
    pts = [(float(a), float(b), z) for a, b in path]
    prof = [(-w / 2, 0), (w / 2, 0), (w / 2, thick), (-w / 2, thick)]
    p.sweep(pts, prof, mat, col, loop=True, up=(0, 0, 1))


# ---------------------------------------------------------------- things that stand in a garage
def tyre(p, at, r=.34, w=.24, rim=True, lying=True, col="#1c1e21"):
    q = Part()
    q.lathe([(r * .62, -w * .5), (r * .9, -w * .5), (r, -w * .34), (r, w * .34), (r * .9, w * .5), (r * .62, w * .5), (r * .62, -w * .5)], "rubber", col, 28)
    if rim:
        q.lathe([(0, -.02), (r * .60, -w * .3), (r * .62, w * .42), (r * .52, w * .42), (r * .48, w * .15), (r * .12, w * .1), (0, w * .16)], "steel", STEEL_, 28)
        for k in range(5):
            a = 2 * PI * k / 5
            spoke = Part(); spoke.box(r * .1, r * .55, -.035, .035, w * .12, w * .36, "steel", "#eef2f5", .01); q.put(spoke, ((0, 0, 0),), R=rotz(a))
    p.put(q, (at,), R=np.eye(3) if lying else rotx(PI / 2))


def cabinet(p, x, y, yaw, col=RED_, w=1.2, n=6):
    q = Part()
    q.box(-w / 2, w / 2, -.28, .28, .12, 1.02, "gloss", col, .02)
    for k in range(n):
        z = .16 + k * .14
        q.box(-w / 2 + .03, w / 2 - .03, -.30, -.27, z, z + .125, "gloss", col, .008)
        q.box(-w / 2 + .08, w / 2 - .08, -.325, -.30, z + .088, z + .104, "steel", STEEL_, .004)
    q.box(-w / 2 - .02, w / 2 + .02, -.30, .30, 1.02, 1.06, "wood", "#d29a54", .008)
    for sx in (-1, 1):
        for sy in (-1, 1): q.cyl((sx * (w / 2 - .1) - .02, sy * .2, .06), (sx * (w / 2 - .1) + .02, sy * .2, .06), .06, "rubber", "#222222", 12)
    p.put(q, ((x, y, 0),), yaw)


def spanner(s, col="#e8edf2"):
    """An open-ended spanner, s long, in (right, up)."""
    o = []
    for k in range(9):                                              # the jaw
        a = math.radians(125 + k * 290 / 8)
        o.append((.17 * s * math.sin(a) * .8, s - .15 * s + .17 * s * -math.cos(a) * .8))
    body = [(-.045 * s, .14 * s), (.045 * s, .14 * s), (.05 * s, .74 * s), (-.05 * s, .74 * s)]
    head = [(-.05 * s, .72 * s), (.05 * s, .72 * s), (.13 * s, .80 * s), (.13 * s, .98 * s), (.055 * s, 1.0 * s), (.05 * s, .88 * s), (-.05 * s, .88 * s), (-.055 * s, 1.0 * s), (-.13 * s, .98 * s), (-.13 * s, .80 * s)]
    foot = [(.09 * s * math.cos(a), .09 * s + .09 * s * math.sin(a)) for a in np.linspace(0, 2 * PI, 14, endpoint=False)]
    return [body, head, foot]


def tool_wall(p, at, right, w, h, seed=0):
    """A yellow board with the tools hung in rows, small to big, as in a real workshop."""
    right = unit(right); up = np.array([0, 0, 1.0]); out = np.cross(up, right)
    at = np.array(at, float)
    def W(u, v, d=0.0): return at + right * u + up * v + out * d
    on_wall(p, [(-w / 2, 0), (w / 2, 0), (w / 2, h), (-w / 2, h)], W(0, 0), right, up, .05, "gloss", NAVY_)
    on_wall(p, [(-w / 2 + .06, .06), (w / 2 - .06, .06), (w / 2 - .06, h - .06), (-w / 2 + .06, h - .06)], W(0, 0, .045), right, up, .02, "gloss", YEL)
    base = .068
    n = int(w / .20) - 1                                             # spanners along the top
    for k in range(n):
        u = -w / 2 + .22 + k * (w - .44) / (n - 1)
        s = .24 + .22 * k / (n - 1)
        for shape in spanner(s): on_wall(p, [(a + u, b + h - .20 - s) for a, b in shape], W(0, 0, base), right, up, .02, "steel", "#eef2f6")
    cols = (RED_, SKY_, GREEN_, ORANGE_, NAVY_, "#8c4fd0")
    m = int(w / .17) - 1                                             # screwdrivers below them
    y0 = h - 1.02
    for k in range(m):
        u = -w / 2 + .20 + k * (w - .40) / (m - 1)
        on_wall(p, [(u - .024, y0), (u + .024, y0), (u + .028, y0 + .13), (u - .028, y0 + .13)], W(0, 0, base), right, up, .045, "gloss", cols[(k + seed) % 6])
        on_wall(p, [(u - .008, y0 - .17), (u + .008, y0 - .17), (u + .008, y0), (u - .008, y0)], W(0, 0, base + .012), right, up, .014, "steel", STEEL_)
    y1 = h - 1.72                                                    # hammers, a saw, pincers
    if y1 > .1:
        for k in range(4):
            u = -w / 2 + .3 + k * .32
            on_wall(p, [(u - .02, y1), (u + .02, y1), (u + .016, y1 + .36), (u - .016, y1 + .36)], W(0, 0, base), right, up, .035, "wood", "#c98a45")
            on_wall(p, [(u - .11, y1 + .34), (u + .08, y1 + .34), (u + .08, y1 + .42), (u - .05, y1 + .42), (u - .11, y1 + .38)], W(0, 0, base), right, up, .05, "steel" if k % 2 else "gloss", STEEL_ if k % 2 else RED_)
        u = -w / 2 + 1.75
        if u + .8 < w / 2:
            on_wall(p, [(u, y1 + .1), (u + .62, y1 + .2), (u + .62, y1 + .26), (u, y1 + .36)], W(0, 0, base), right, up, .008, "steel", "#f2f5f8")
            on_wall(p, [(u - .15, y1 + .08), (u, y1 + .08), (u, y1 + .38), (u - .15, y1 + .34)], W(0, 0, base), right, up, .035, "gloss", ORANGE_)


def bench(p, x, y, yaw, w=2.6):
    q = Part()
    q.box(-w / 2, w / 2, -.36, .36, .86, .94, "wood", "#d9a25e", .012)
    for sx in (-1, 1): q.box(sx * (w / 2 - .12) - .05, sx * (w / 2 - .12) + .05, -.3, .3, 0, .86, "gloss", NAVY_, .01)
    q.box(-w / 2 + .1, w / 2 - .1, -.26, .3, .28, .33, "steel", STEEL_, .006)
    q.box(-.95, -.45, -.18, .12, .94, 1.16, "gloss", RED_, .02); q.pipe([(-.86, -.03, 1.16), (-.86, -.03, 1.24), (-.54, -.03, 1.24), (-.54, -.03, 1.16)], .014, "steel", STEEL_, 8)   # a toolbox
    q.box(.55, .85, -.12, .12, .94, 1.08, "steel", "#8c969e", .02); q.cyl((.70, -.26, 1.05), (.70, .2, 1.05), .035, "steel", STEEL_, 12)                                      # a vice
    for k, c in enumerate((SKY_, YEL, GREEN_)): q.cyl((-.2 + k * .2, .1, .94), (-.2 + k * .2, .1, 1.12), .06, "gloss", c, 16); q.cyl((-.2 + k * .2, .1, 1.12), (-.2 + k * .2, .1, 1.18), .025, "steel", STEEL_, 10)
    for k in range(3): tyre(q, (-.7 + k * .72, .02, .46), .30, .20)
    p.put(q, ((x, y, 0),), yaw)


def drum(p, x, y, col, z=0.):
    p.lathe([(0, 0), (.29, 0), (.29, .28), (.305, .30), (.29, .32), (.29, .56), (.305, .58), (.29, .60), (.29, .88), (.27, .88), (.27, .86), (0, .86)], "gloss", col, 28, at=(x, y, z))


def lift():
    """A two-post car lift. The car stands with its floor at 1.95 (IslandHall.cpp hangs it there)."""
    p = Part()
    for s in (-1, 1):
        y = s * 1.62
        p.box(-.20, .20, y - .14, y + .14, 0, 3.9, "gloss", YEL if s > 0 else YEL, .02)
        p.box(-.34, .34, y - .26, y + .26, 0, .05, "steel", STEEL_, .01)
        p.box(-.24, .24, y - s * .16 - .05, y - s * .16 + .05, 1.62, 2.12, "gloss", NAVY_, .015)      # the carriage
        for d in (-1, 1): p.cyl((d * .14, y - s * .2, 1.90), (d * 1.15, s * .72, 1.90), .06, "gloss", NAVY_, 12); p.cyl((d * 1.15, s * .72, 1.84), (d * 1.15, s * .72, 2.02), .075, "rubber", "#222222", 14)
        for k in range(8): p.box(-.205, .205, y - .145, y + .145, .30 + k * .42, .30 + k * .42 + .02, "gloss", "#e0a800", .002)
        p.box(-.10, .10, y - s * .15 - .01, y - s * .15 + .01, .1, 3.8, "strip", COOL, 0)
    p.box(-.16, .16, -1.76, 1.76, 3.9, 4.06, "gloss", YEL, .02)
    return p


# ---------------------------------------------------------------- the hall for the cars
def hall(parts):
    f = parts["HallFloor"]
    f.box(FRONT - 14, BACK + 7, -SIDE_ - 6, SIDE_ + 6, -.5, -.001, "floor", "#39465c", 0)
    # A dark ring for the turntable, a star of light under it and a line of light round the place.
    ring(f, 6.35, 7.2, 0, .008, "floor", "#0f2142"); ring(f, 6.16, 6.30, 0, .012, "strip", GOLD)
    for k in range(5):
        a = 2 * PI * k / 5
        o = [(8.1 * math.cos(a) + 1.05 * math.cos(b), 8.1 * math.sin(a) + 1.05 * math.sin(b)) for b in (a, a + 2.35, a - 2.35)]
        flat_plate(f, o, 0, .008, "gloss", YEL)
    round_rect_strip(f, -11.2, 16.6, -10.9, 10.9, 3.2, 0, .10, "strip", COOL)
    round_rect_strip(f, -11.7, 17.1, -11.4, 11.4, 3.5, 0, .30, "gloss", YEL, .006)
    for s in (-1, 1):                                               # the way out to the quay: arrows of paint
        for k in range(3):
            x = 9.4 + k * 2.2
            flat_plate(f, [(x, s * .9), (x + .55, s * .9), (x - .15, 0), (x - .7, 0)], 0, .006, "gloss", "#ffffff")
    f.box(BACK - .1, BACK + 7, -SIDE_ - 6, SIDE_ + 6, -.2, .004, "concrete", "#c9cdd0", 0)
    f.box(BACK + 6.7, BACK + 7.0, -SIDE_ - 6, SIDE_ + 6, 0, .22, "gloss", YEL, .03)
    for y in np.arange(-SIDE_ - 5, SIDE_ + 5.1, 3.0): f.lathe([(0, 0), (.20, 0), (.16, .10), (.13, .42), (.24, .46), (.24, .56), (0, .60)], "gloss", NAVY_, 20, at=(BACK + 6.2, float(y), 0))

    t = parts["HallTable"]                                          # turns with the car
    t.lathe([(0, .0), (0, .05), (5.7, .05), (6.05, .035), (6.12, .0)], "steel", "#aab4bf", 96)
    ring(t, 5.52, 5.62, .05, .012, "strip", GOLD, 96); ring(t, 2.05, 2.11, .05, .010, "strip", GOLD, 64)
    for k in range(10):
        a = 2 * PI * k / 10
        ray = Part(); ray.box(2.5, 5.2, -.035, .035, .05, .058, "gloss", NAVY_, .002); t.put(ray, ((0, 0, 0),), R=rotz(a))
    flat_plate(t, star_outline(0, 0, 1.75), .05, .010, "gloss", YEL)

    w = parts["HallShell"]
    # The big window on the bay: a navy frame with an open doorway in the middle.
    x = BACK
    posts = [-13., -9.9, -6.8, -3.7, 3.7, 6.8, 9.9, 13.]
    for y in posts: w.box(x - .11, x + .11, y - .09, y + .09, 0, HIGH_, "gloss", NAVY_, .02)
    w.box(x - .11, x + .11, -13, 13, HIGH_ - .16, HIGH_ + .05, "gloss", NAVY_, .02)
    for a, b in ((-13., -3.7), (3.7, 13.)):
        w.box(x - .10, x + .10, a, b, 0, .38, "gloss", NAVY_, .02); w.box(x - .08, x + .08, a, b, 5.30, 5.42, "gloss", NAVY_, .015)
    w.box(x - .13, x + .13, -3.9, 3.9, 5.25, 5.50, "gloss", YEL, .02)
    # The name over the doorway, as an own shield with light round it.
    w.box(x - .30, x - .12, -3.3, 3.3, 5.62, 6.92, "gloss", NAVY_, .08)
    write_on(w, "WESTHAVEN", (x - .30, 0, 6.02), (0, 1, 0), (0, 0, 1), .92, .05, "gloss", "#ffffff", look.FONT)
    for a, b, c, d in ((-3.42, 3.42, 5.56, 5.60), (-3.42, 3.42, 6.94, 6.98)): w.box(x - .24, x - .18, a, b, c, d, "strip", GOLD, 0)
    on_wall(w, star_outline(0, 0, .72, PI / 2), (x - .30, -3.95, 6.28), (0, 1, 0), (0, 0, 1), .10, "gloss", YEL)
    on_wall(w, star_outline(0, 0, .72, PI / 2), (x - .30, 3.95, 6.28), (0, 1, 0), (0, 0, 1), .10, "gloss", YEL)
    # The sides: white panels between navy ribs, a yellow line, a row of high windows.
    for s in (-1, 1):
        y = s * SIDE_
        a, b = sorted((y, y + s * .25))
        w.box(FRONT, BACK, a, b, 0, 5.2, "paint", "#e9edf1", 0)
        w.box(FRONT, BACK, a - (.02 if s > 0 else 0), b + (.02 if s < 0 else 0), 0, .55, "gloss", NAVY_, 0)
        w.box(FRONT, BACK, a - (.03 if s > 0 else 0), b + (.03 if s < 0 else 0), .55, .66, "gloss", YEL, 0)
        w.box(FRONT, BACK, a, b, 6.9, HIGH_, "paint", "#e9edf1", 0)
        for k in range(9):
            xx = FRONT + k * 4.0
            w.box(xx - .12, xx + .12, y - .10 - s * .02, y + .10 - s * .02, 0, HIGH_, "gloss", NAVY_, .02)
        w.box(FRONT, BACK, y - s * .18 - .03, y - s * .18 + .03, 5.02, 5.08, "strip", COOL, 0)
    # The roof: bows of steel, glass between them (HallPane), and two rows of lamps.
    for k in range(9):
        xx = FRONT + k * 4.0
        line = [(xx, -SIDE_ * math.cos(a), HIGH_ + 1.9 * math.sin(a)) for a in np.linspace(0, PI, 25)]
        w.sweep(line, [(-.09, -.14), (.09, -.14), (.09, .14), (-.09, .14)], "gloss", "#f7f9fb", up=(1, 0, 0))
        w.cyl((xx, -SIDE_, HIGH_ - .1), (xx, SIDE_, HIGH_ - .1), .045, "steel", STEEL_, 10)
        for y in np.linspace(-9, 9, 7): w.cyl((xx, float(y), HIGH_ - .1), (xx, float(y), HIGH_ + 1.9 * math.sin(math.acos(max(-1, min(1, -y / SIDE_))))), .025, "steel", STEEL_, 8)
    for y in (-13., -9.75, -6.5, -3.25, 0., 3.25, 6.5, 9.75, 13.):
        z = HIGH_ + 1.9 * math.sqrt(max(0., 1 - (y / SIDE_) ** 2))
        w.box(FRONT, BACK, y - .05, y + .05, z - .06, z + .06, "gloss", "#f7f9fb", .01)
    for y in (-7.4, -3.0, 3.0, 7.4):
        w.box(FRONT + 1, BACK - 1, y - .16, y + .16, 6.92, 7.02, "gloss", "#dfe5ea", .02); w.box(FRONT + 1.05, BACK - 1.05, y - .11, y + .11, 6.90, 6.925, "strip", "#ffffff", 0)
        for xx in np.arange(FRONT + 3, BACK, 4.0): w.cyl((float(xx), y, 7.0), (float(xx), y, HIGH_), .012, "steel", STEEL_, 6)

    g = parts["HallPane"]
    for a, b in zip(posts[:-1], posts[1:]):
        if a == -3.7: continue
        for z0, z1 in ((.38, 5.30), (5.42, HIGH_ - .16)): g.box(x - .012, x + .012, a + .09, b - .09, z0, z1, "pane", "#ffffff", 0)

    q = parts["HallThings"]
    # In both far corners a lift with a car on it, and along the sides the workshop.
    for s in (-1, 1): q.put(lift(), ((13.6, s * 8.7, 0),), yaw=s * .62)
    for s in (-1, 1):
        y = s * (SIDE_ - .02)
        tool_wall(q, (7.4, y, 1.45), (-s * 1., 0, 0) if s > 0 else (1, 0, 0), 3.4, 2.1, 0 if s > 0 else 2)
        bench(q, 7.4, s * (SIDE_ - .62), 0 if s > 0 else PI, 3.0)
        cabinet(q, 4.6, s * (SIDE_ - .6), 0 if s > 0 else PI, RED_ if s > 0 else SKY_)
        cabinet(q, 3.1, s * (SIDE_ - .6), 0 if s > 0 else PI, RED_ if s > 0 else SKY_)
    for k in range(4):                                              # towers of tyres
        for j in range(4 - k % 2): tyre(q, (17.3 - .02 * k, -12.0 + k * .78, .13 + j * .25), .36, .24)
    for k, c in enumerate((SKY_, YEL, RED_, SKY_)): drum(q, 17.2 + (k % 2) * .62, 11.6 - (k // 2) * .64, c)
    drum(q, 17.5, 11.3, RED_, .885)
    # A petrol pump as in the old days, with a globe that glows.
    for s, col in ((1, RED_),):
        x0, y0 = 17.4, 5.2
        q.box(x0 - .28, x0 + .28, y0 - .34, y0 + .34, 0, .16, "gloss", NAVY_, .02); q.box(x0 - .22, x0 + .22, y0 - .28, y0 + .28, .16, 1.55, "gloss", col, .06)
        q.box(x0 - .245, x0 - .20, y0 - .20, y0 + .20, 1.0, 1.36, "gloss", "#fdfdf8", .02); q.cyl((x0 - .26, y0, 1.18), (x0 - .24, y0, 1.18), .13, "gloss", "#ffffff", 24)
        q.ball((x0, y0, 1.86), .27, "strip", GOLD, 24, 14); q.cyl((x0, y0, 1.55), (x0, y0, 1.64), .12, "steel", STEEL_, 20)
        q.pipe([(x0, y0 + .28, 1.2), (x0 - .1, y0 + .46, 1.15), (x0 - .12, y0 + .50, .6), (x0 - .08, y0 + .42, .35), (x0, y0 + .38, .7), (x0, y0 + .34, .95)], .022, "rubber", "#1b1d20", 8)
    # A stack of traffic cones, a trolley jack, flags with the star.
    for k in range(3): q.cyl((3.0, -11.0, .04 + .12 * k), (3.0, -11.0, .62 + .12 * k), .17, "gloss", ORANGE_, 20, .035)
    for s in (-1, 1):
        for k, xx in enumerate((1.0, 9.9)):
            y = s * (SIDE_ - .22)
            r = (-1, 0, 0) if s > 0 else (1, 0, 0)
            on_wall(q, [(-.62, -1.5), (0, -1.2), (.62, -1.5), (.62, .9), (-.62, .9)], (xx + 1.2 * s * 0, y, 3.72), r, (0, 0, 1), .02, "fabric", (NAVY_, RED_)[k])
            on_wall(q, star_outline(0, 0, .42, PI / 2), (xx, y - s * .02, 3.75), r, (0, 0, 1), .015, "fabric", YEL)


# ---------------------------------------------------------------- the hangar
HW, HB, HH = 24.0, 30.0, 15.0


def hangar(parts):
    f = parts["HangarFloor"]
    f.box(-44, HB + 9, -HW - 8, HW + 8, -.8, -.001, "floor", "#4b5768", 0)
    round_rect_strip(f, -15, 24, -19, 19, 5, 0, .16, "strip", COOL); round_rect_strip(f, -15.8, 24.8, -19.8, 19.8, 5.6, 0, .5, "gloss", YEL, .008)
    f.box(13, HB + 9, -.14, .14, 0, .008, "gloss", YEL, 0)
    for k in range(9): f.box(15 + k * 2.6, 16.4 + k * 2.6, -.75, -.45, 0, .006, "gloss", "#ffffff", 0); f.box(15 + k * 2.6, 16.4 + k * 2.6, .45, .75, 0, .006, "gloss", "#ffffff", 0)
    ring(f, 11.1, 11.35, 0, .010, "strip", GOLD, 96); ring(f, 11.5, 12.6, 0, .006, "gloss", NAVY_, 96)
    for s in (-1, 1):
        for y in np.arange(4, HW + 7, 4.0): f.lathe([(0, 0), (.16, 0), (.16, .10), (.10, .14), (0, .16)], "strip", SKY_, 16, at=(HB + 8.2, float(s * y), 0))

    w = parts["HangarShell"]
    def bow(xx, r=1.0): return [(xx, -HW * r * math.cos(a) * (1.0 if abs(math.cos(a)) < .999 else 1), HH * r * math.sin(a) ** .72 if math.sin(a) > 0 else 0.) for a in np.linspace(0, PI, 41)]
    n = 10
    for k in range(n):
        xx = -15 + k * 5.0
        w.sweep(bow(xx), [(-.16, -.28), (.16, -.28), (.16, .28), (-.16, .28)], "gloss", "#f7f9fb", up=(1, 0, 0))
        low = bow(xx, .93)
        w.sweep(low[2:-2], [(-.07, -.07), (.07, -.07), (.07, .07), (-.07, .07)], "steel", STEEL_, up=(1, 0, 0))
        top = bow(xx)
        for j in range(3, 38, 2): w.cyl(tuple(low[j]), tuple(top[j + (1 if j % 4 == 1 else -1)]), .05, "steel", STEEL_, 8)
    # The skin: white sheets on the outside of the bows, with a glass band along the top that lets the sun in.
    def skin(a, b, mat, col):
        rows = [[(x0, *bow(0, 1.015)[j][1:]) for j in range(a, b + 1)] for x0 in np.linspace(-15, 30, 10)]
        w.sheet(np.array(rows), mat, col, two=True)
    skin(0, 4, "gloss", NAVY_); skin(4, 5, "gloss", YEL); skin(5, 15, "paint", "#eef2f5"); skin(25, 35, "paint", "#eef2f5"); skin(35, 36, "gloss", YEL); skin(36, 40, "gloss", NAVY_)
    for y in (-15.5, -8.5, 8.5, 15.5):
        z = HH * (1 - (y / HW) ** 2) ** .36 - 1.6
        w.box(-14, 29, y - .30, y + .30, z, z + .14, "gloss", "#dfe5ea", .03); w.box(-13.9, 28.9, y - .22, y + .22, z - .02, z, "strip", "#ffffff", 0)
    # Over the opening: the name and the star.
    for a, b in ((-24, -21.6), (21.6, 24)): w.box(HB - .2, HB + .2, a, b, 0, 9.5, "gloss", NAVY_, .04)
    w.box(HB - .3, HB + .1, -9.5, 9.5, 11.6, 14.1, "gloss", NAVY_, .12)
    write_on(w, "VLIEGVELD WESTHAVEN", (HB - .30, 0, 12.35), (0, 1, 0), (0, 0, 1), 1.45, .08, "gloss", "#ffffff", look.FONT)
    for zz in (11.5, 14.16): w.box(HB - .22, HB - .12, -9.6, 9.6, zz, zz + .07, "strip", GOLD, 0)

    q = parts["HangarThings"]
    # Steps on wheels, a tug with two carts of cases, a wind sock, a fuel cart, chocks and drums.
    st = Part()
    for k in range(9): st.box(k * .30, k * .30 + .34, -.55, .55, .28 + k * .24, .33 + k * .24, "steel", STEEL_, .006)
    st.box(2.6, 3.9, -.62, .62, 2.40, 2.48, "steel", STEEL_, .01)
    for s in (-1, 1):
        st.cyl((0, s * .6, .3), (2.75, s * .6, 2.45), .05, "gloss", YEL, 10); st.pipe([(0, s * .6, 1.2), (2.7, s * .6, 3.4), (3.9, s * .6, 3.4)], .035, "gloss", YEL, 10)
        for xx, zz in ((0, .3), (1.35, 1.4), (2.7, 2.45), (3.88, 2.45)): st.cyl((xx, s * .6, zz), (xx, s * .6, zz + .95), .025, "gloss", YEL, 8)
        for xx in (.4, 3.6): st.cyl((xx, s * .5, .16), (xx, s * .62, .16), .16, "rubber", "#1c1e21", 16)
        st.cyl((3.6, s * .5, .2), (3.6, s * .5, 2.4), .045, "gloss", NAVY_, 10)
    st.box(.3, 3.7, -.5, .5, .18, .28, "gloss", NAVY_, .02)
    q.put(st, ((16.5, -15.2, 0),), yaw=2.3)
    tug = Part()
    tug.box(-1.1, 1.1, -.62, .62, .28, .72, "gloss", YEL, .06); tug.box(.2, 1.1, -.58, .58, .72, .98, "gloss", YEL, .06); tug.box(-.7, -.25, -.45, .45, .72, .86, "rubber", "#23272c", .04); tug.box(-.85, -.7, -.45, .45, .72, 1.25, "rubber", "#23272c", .04)
    tug.pipe([(.15, 0, .95), (-.12, 0, 1.18)], .025, "steel", STEEL_, 8)
    for sx in (-.72, .72):
        for s in (-1, 1): tug.cyl((sx, s * .5, .27), (sx, s * .68, .27), .27, "rubber", "#1c1e21", 20); tug.cyl((sx, s * .68, .27), (sx, s * .69, .27), .15, "gloss", "#ffffff", 16)
    for k, c in enumerate((SKY_, RED_)):
        x0 = -3.4 - k * 2.6
        tug.box(x0 - 1.0, x0 + 1.0, -.6, .6, .38, .48, "steel", STEEL_, .01); tug.cyl((x0 + 1.0, 0, .4), (x0 + 1.5, 0, .4), .03, "steel", STEEL_, 8)
        for sx in (-.7, .7):
            for s in (-1, 1): tug.cyl((x0 + sx, s * .5, .19), (x0 + sx, s * .62, .19), .19, "rubber", "#1c1e21", 16)
        for j in range(7):
            a, b = (j % 3) * .62 - .62, (j % 2) * .5 - .25
            z = .48 if j < 5 else .95
            tug.box(x0 + a - .28, x0 + a + .28, b - .22, b + .22, z, z + .44, "gloss", (RED_, SKY_, GREEN_, ORANGE_, "#8c4fd0", YEL, NAVY_)[(j + k) % 7], .05)
    q.put(tug, ((17.5, 14.2, 0),), yaw=-2.55)
    for k, c in enumerate((RED_, YEL, SKY_, RED_, SKY_)): drum(q, 25.5 + (k % 2) * .66, -18.5 + (k // 2) * .66, c)
    q.cyl((HB + 6.5, 19.5, 0), (HB + 6.5, 19.5, 6.2), .06, "gloss", "#ffffff", 12)
    for k in range(5): q.cyl((HB + 6.5 - .25 - k * .5, 19.5 + .1 * k, 6.0 - .02 * k), (HB + 6.0 - .25 - k * .5, 19.5 + .1 * (k + 1), 5.98 - .02 * k), .34 - .045 * k, "fabric", ORANGE_ if k % 2 == 0 else "#ffffff", 20, .34 - .045 * (k + 1))
    for s in (-1, 1): cabinet(q, 10, s * 20.8, 0 if s > 0 else PI, RED_, 1.8, 7); bench(q, 6, s * 20.6, 0 if s > 0 else PI, 3.6)


# ---------------------------------------------------------------- the quay
def quay(parts):
    """A wooden landing stage on one side of the boat. Its edge lies along x at y=0, the wood goes on to +y; z=0 is the water."""
    p = parts["Quay"]
    top, L0, L1 = .78, -26., 40.
    n = 0
    for x in np.arange(L0, L1, .30):
        n += 1
        c = np.array(rgb("#c99b63")[:3]) * (.86 + .22 * ((n * 7919) % 97) / 97.)
        p.boxes([[x + .008, x + .292, 0., 4.6, top - .08, top + .004 * ((n * 31) % 5)]], "teak", tuple(float(v) for v in c), .008)
    p.box(L0, L1, -.10, .06, top - .34, top - .02, "gloss", "#ffffff", .02)
    for x in np.arange(L0 + 1, L1, 5.5):
        x = float(x)
        for y in (.25, 4.3): p.cyl((x, y, -3.5), (x, y, top + (1.0 if y < 1 else .1)), .16, "wood", "#8a5d38", 16)
        p.cyl((x, .25, top + 1.0), (x, .25, top + 1.06), .19, "gloss", YEL, 16)
        p.cyl((x, .25, top + .62), (x, .25, top + .80), .168, "gloss", "#ffffff", 16)
        p.lathe([(.02, -.3), (.17, -.22), (.20, 0), (.17, .22), (.02, .3)], "gloss", "#ffffff", 16, at=(x + 1.6, -.24, .36)); p.cyl((x + 1.6, -.2, .6), (x + 1.6, 0, top - .05), .015, "fabric", "#e8dcc0", 6)
    for a in np.arange(L0 + 1, L1 - 5.5, 5.5):                      # rope between the posts
        pts = [(float(a + 5.5 * t), .25, top + .70 - .35 * math.sin(PI * t)) for t in np.linspace(0, 1, 13)]
        p.pipe(pts, .028, "fabric", "#eadfc4", 7)
    for x in np.arange(L0 + 3.75, L1, 11.0):                        # lamps
        x = float(x)
        p.cyl((x, 3.9, top), (x, 3.9, top + 3.3), .05, "gloss", NAVY_, 12); p.pipe([(x, 3.9, top + 3.2), (x, 3.75, top + 3.55), (x, 3.3, top + 3.6)], .035, "gloss", NAVY_, 8)
        p.lathe([(.0, -.02), (.20, -.10), (.24, -.10), (.10, .04), (.0, .06)], "gloss", NAVY_, 20, at=(x, 3.2, top + 3.58)); p.ball((x, 3.2, top + 3.46), .12, "strip", WARM, 16, 10)
    # Things for the water: crates, a life ring on its board, oars, a flag, a rack of surf boards.
    for k, (x, y, s, c) in enumerate(((4.2, 3.6, .8, "#d7a35f"), (5.2, 3.7, .7, "#c98f4c"), (4.6, 3.6, .6, "#e0b473"))):
        z = top + (.8 if k == 2 else 0)
        p.box(x - s / 2, x + s / 2, y - s / 2, y + s / 2, z, z + s, "wood", c, .02)
        for zz in (z + .04, z + s - .12): p.box(x - s / 2 - .015, x + s / 2 + .015, y - s / 2 - .015, y + s / 2 + .015, zz, zz + .08, "wood", "#a8763d", .008)
    for x in (9.0, -9.0, 22.0):
        p.box(x - .55, x + .55, 4.15, 4.25, top, top + 1.75, "gloss", NAVY_, .03)
        q = Part(); q.lathe([(.25, 0), (.34, -.07), (.43, 0), (.34, .07), (.25, 0)], "gloss", "#ffffff", 32)
        p.put(q, ((x, 4.09, top + 1.12),), R=rotx(PI / 2))
        for j in range(4):
            a = PI / 4 + j * PI / 2
            q = Part(); q.lathe([(.245, 0), (.34, -.078), (.438, 0), (.34, .078), (.245, 0)], "gloss", RED_, 8, turn=(a - .30, a + .30))
            p.put(q, ((x, 4.09, top + 1.12),), R=rotx(PI / 2))
    for k, c in enumerate((RED_, SKY_, YEL, GREEN_)):
        x = 14.2 + k * .62
        q = Part(); o = [(.26 * math.sin(a) * (1 - .22 * math.cos(a)), 1.1 - 1.1 * math.cos(a)) for a in np.linspace(0, 2 * PI, 28, endpoint=False)]
        on_wall(p, o, (x, 3.95, top + .02), (1, 0, 0), (0, 0, 1), .07, "gloss", c); on_wall(p, [(-.03, .25), (.03, .25), (.03, 1.95), (-.03, 1.95)], (x, 3.88, top + .02), (1, 0, 0), (0, 0, 1), .008, "gloss", "#ffffff")
    p.box(13.8, 16.6, 4.0, 4.1, top + .9, top + 1.0, "wood", "#a8763d", .01); p.box(13.8, 13.9, 4.0, 4.1, top, top + 1.0, "wood", "#a8763d", .01); p.box(16.5, 16.6, 4.0, 4.1, top, top + 1.0, "wood", "#a8763d", .01)
    p.cyl((26, 3.6, top), (26, 3.6, top + 6.5), .06, "gloss", "#ffffff", 12); p.ball((26, 3.6, top + 6.56), .11, "gloss", YEL, 14, 8)
    rows = [[(26 - .06 - 2.4 * u, 3.6 + .16 * math.sin(u * 7.0) * u, top + 6.3 - 1.5 * v) for v in (0, .5, 1)] for u in np.linspace(0, 1, 15)]
    p.sheet(np.array(rows), "fabric", NAVY_, two=True)
    on_wall(p, star_outline(0, 0, .5, PI / 2), (24.7, 3.62 - .16, top + 5.55), (1, 0, 0), (0, 0, 1), .02, "fabric", YEL)


def make(parts):
    hall(parts); hangar(parts); quay(parts)


def shots(obs, out):
    """Look at the three with a block for the ride, from where he looks."""
    def eye(R): return (-R, -.09 * R, .19 * R), (0, -.09 * R, .085 * R)
    names = dict(hal=("HallFloor", "HallTable", "HallShell", "HallThings", "HallPane"), hangar=("HangarFloor", "HangarShell", "HangarThings"), kade=("Quay",))
    for name, those in names.items():
        for n, o in obs.items(): o.location = (0, 6000, 0)
        for n in those: place(obs[n], 0, 2.2 if name == "kade" else 0, 0)
        for R in dict(hal=(9.5, 16.), hangar=(14., 30.), kade=(12., 26.))[name]:
            a, b = eye(R)
            shoot(out / ("%s_%d.png" % (name, R)), a, b, 36.9, (1280, 720), 40)
