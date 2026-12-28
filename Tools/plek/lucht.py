"""The airfield: a hall with sliding doors that open for him and a stunt plane inside, the control tower with its room of glass and a
turning radar, the yellow car that shows the way, and the lamps that lie in the runway.
python3 lucht.py writes Source/Eiland/IslandLoods.inl (what carries and stops him in the hall); inside Blender it makes the models.
Metres; the hall opens towards -y, z 0 is the floor."""
import math
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
PI = math.pi
W, D, EAVE, RIDGE = 13.0, 10.0, 5.6, 10.4                   # half the width, half the depth, the wall, the top of the roof
GATE, LIFT = 8.4, 6.2                                       # half the opening, its height


def arch(x):
    return EAVE + (RIDGE - EAVE) * math.sqrt(max(0.0, 1 - (x / W) ** 2))


def plan():
    from schrijf import schrijf
    slabs = []
    s = lambda a, b, c, d, low, top: slabs.append((round((a + b) / 2, 3), round((c + d) / 2, 3), round((b - a) / 2, 3), round((d - c) / 2, 3), low, top))
    for k in (-1, 1):
        a, b = sorted((k * W, k * (W - .4)))
        s(a, b, -D, D, -1, 8.6)                              # the side walls
        a, b = sorted((k * W, k * GATE))
        s(a, b, -D - .35, -D + .3, -1, 7.5)                  # beside the doors
        a, b = sorted((k * 10.6, k * 12.6))
        s(a, b, -3.2, 3.6, -1, 1.2 if k < 0 else 2.2)        # the bench with tools, the shelves
    s(-W, W, D - .4, D, -1, 9.6)
    s(-W, W, -D - .3, -D + .3, LIFT, 10.2)                   # over the opening
    for k in (-1, 1):
        a, b = sorted((k * W, k * 6.5))
        s(a, b, -D, D, 8.5, 9.0)                             # the roof, in two heights
    s(-6.5, 6.5, -D, D, 10.0, 10.6)
    s(-.6, .6, -4.2, 3.4, .35, 2.4)                          # the plane: its body and its wings
    s(-4.3, 4.3, -2.7, -1.2, .9, 2.7)
    s(6.6, 7.6, 6.6, 7.6, -1, 1.3)                           # a stack of tyres
    nooks = [("loodsdeur", 0, -14, 0, PI / 2, 1.2), ("loodsmotor", 0, -6.3, 0, PI / 2, 2.0)]
    lamps = [(x, y, 7.9, 15, 1, .93, .82, 130) for x in (-6.5, 6.5) for y in (-5, 4.5)] + [(0, 0, 8.6, 16, 1, .93, .82, 150)]
    pieces = [("SM_PlekLLoods", False, 0, 0, 0, 0), ("SM_PlekLStunt", False, 0, -.4, 0, 0)]
    doors = [("SM_PlekLDeurL", -GATE / 2, -D - .52, 0, PI / 2, 7.7, 1), ("SM_PlekLDeurR", GATE / 2, -D - .52, 0, -PI / 2, 7.7, 1)]
    schrijf("lucht.py", "IslandLoods.inl", "The hall on the airfield.", "loods_", ["inline constexpr double HallX=at::VX(290.), HallY=at::VY(58.);"],
            [("Slab", "Slabs", slabs), ("Piece", "Pieces", pieces), ("Door", "Doors", doors), ("Lamp", "Lamps", lamps), ("Nook", "Nooks", nooks)],
            'inline constexpr Inside LoodsInside{"vliegloods",loods_::HallX,loods_::HallY,3.,loods_::Slabs,%d,nullptr,0,nullptr,0,nullptr,0,loods_::Pieces,%d,loods_::Doors,%d,loods_::Lamps,%d,loods_::Nooks,%d};'
            % (len(slabs), len(pieces), len(doors), len(lamps), len(nooks)))
    print("PLAN %d slabs" % len(slabs))


if "bpy" not in sys.modules and __name__ == "__main__":
    plan()
    raise SystemExit

from basis import *
from kasteel import ton
RED, BLUE, YELLOW, NAVY, WHITE_, INK, GREEN = "#e3221b", "#1f6fd0", "#ffc91f", "#14306b", "#f4f3ee", "#23262b", "#2fa84f"
rng = np.random.default_rng(1922)
FORE = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], float)  # turned things lie with their top towards -y


def boog(x0, x1, n):
    return [(x, arch(x)) for x in np.linspace(x0, x1, n)]


def loods():
    p = Part()
    # the floor: big tiles in two greys, yellow lines, a red star where the plane belongs
    p.box(-W, W, -D - 1.6, D, -.25, .012, "stone", "#a4a9ac", 0)
    for i in range(13):
        for k in range(10):
            p.box(-W + i * 2 + .02, -W + i * 2 + 1.98, -D + k * 2 + .02, -D + k * 2 + 1.98, -.02, .025, "gloss", ("#c9ced1", "#a9b1b6")[(i + k) % 2], 0)
    for s in (-1, 1):
        p.box(min(s * 5.6, s * 5.8), max(s * 5.6, s * 5.8), -D - 1.5, 6.8, .02, .035, "paint", YELLOW, 0)
    for i in range(14):
        p.box(-5.8 + i * .83, -5.8 + (i + .5) * .83, -D - 1.5, -D - .9, .02, .04, "paint", YELLOW, 0)
    # walls: white plates with ribs, a blue belt; the same inside
    for s in (-1, 1):
        a = s * W
        p.box(min(a, a - s * .3), max(a, a - s * .3), -D, D, 0, EAVE + .2, "paint", WHITE_, 0)
        p.box(min(a + s * .05, a - s * .35), max(a + s * .05, a - s * .35), -D, D, .0, 1.3, "paint", BLUE, .02)
        for y in np.arange(-D + .5, D, 1.0):
            p.box(min(a + s * .1, a - s * .02), max(a + s * .1, a - s * .02), y - .12, y + .12, 1.3, EAVE + .1, "paint", "#e2e3de", .02)
        for k in range(4):                                   # high windows
            y = -7.2 + k * 4.8
            p.box(min(a + s * .14, a - s * .36), max(a + s * .14, a - s * .36), y - 1.5, y + 1.5, 3.1, 4.9, "paint", NAVY, .03)
            p.box(min(a + s * .17, a - s * .39), max(a + s * .17, a - s * .39), y - 1.36, y + 1.36, 3.24, 4.76, "glowpaint", rgb("#ffe6b4", .55), 0)
            for q in (-.45, .45):
                p.box(min(a + s * .19, a - s * .41), max(a + s * .19, a - s * .41), y + q - .04, y + q + .04, 3.24, 4.76, "paint", NAVY, 0)
    back = [(-W, 0), (W, 0)] + boog(W, -W, 40)
    upright(p, back, [], D, .3, "paint", WHITE_)
    p.box(-W, W, D - .36, D + .05, 0, 1.3, "paint", BLUE, .02)
    front = [(-W, 0), (-GATE, 0), (-GATE, LIFT), (GATE, LIFT), (GATE, 0), (W, 0)] + boog(W, -W, 40)
    upright(p, front, [], -D + .2, .5, "paint", WHITE_)
    for s in (-1, 1):
        p.box(min(s * GATE, s * W), max(s * GATE, s * W), -D - .34, -D + .22, 0, 1.3, "paint", BLUE, .02)
        p.box(min(s * GATE, s * (GATE + .35)), max(s * GATE, s * (GATE + .35)), -D - .40, -D + .26, 0, LIFT + .3, "paint", YELLOW, .04)
    p.box(-GATE - .35, GATE + .35, -D - .40, -D + .26, LIFT, LIFT + .35, "paint", YELLOW, .04)
    # the rail the doors hang on
    p.box(-17.4, 17.4, -D - .98, -D - .34, LIFT + .36, LIFT + .62, "steel", "#8d969c", .03)
    for x in np.arange(-17, 17.1, 2.0):
        p.box(x - .06, x + .06, -D - .8, -D - .3, LIFT + .62, LIFT + .95, "steel", "#8d969c", .01) if abs(x) < W else None
    for s in (-1, 1):
        p.box(s * 17.2 - .14, s * 17.2 + .14, -D - .95, -D - .65, 0, LIFT + .62, "paint", YELLOW, .03)
    # the gable: a sun with rays, and a golden star in the middle
    z0 = LIFT + .62
    for i in range(13):
        a, b = PI * i / 13, PI * (i + 1) / 13
        rim = []
        for t in np.linspace(a, b, 7):
            r = 1.9
            while abs(r * math.cos(t)) < W - .7 and z0 + r * math.sin(t) < arch(r * math.cos(t)) - .5 and r < 20:
                r += .05
            rim.append((r * math.cos(t), z0 + r * math.sin(t)))
        inn = [(1.75 * math.cos(t), z0 + 1.75 * math.sin(t)) for t in np.linspace(b, a, 5)]
        upright(p, rim + inn, [], -D - .29, .1, "paint", (RED, YELLOW)[i % 2])
    upright(p, [(1.75 * math.cos(t), z0 + 1.75 * math.sin(t)) for t in np.linspace(0, PI, 20)], [], -D - .29, .16, "paint", BLUE)
    q = ster(1.35)
    upright(p, np.array(q) + [0, z0 + .95], [], -D - .44, .2, "goud", WHITE)
    # the roof: red, with a star that he sees from the air
    nx, ny = 150, 104
    u = np.linspace(-PI / 2, PI / 2, nx + 1)
    lay = lambda r: np.array([[(math.sin(t) * (W + .25 + r), y, EAVE + math.cos(t) * (RIDGE - EAVE + .12 + r)) for y in np.linspace(-D - .75, D + .25, ny + 1)] for t in u])
    P = lay(.10)
    C = np.zeros((nx, ny, 4))
    C[:] = rgb("#d92b20")
    mid = (P[:-1, :-1] + P[1:, 1:]) / 2
    arc = (u[:-1] + u[1:]) / 2 * 11.6
    from vorm import binnen
    st = ster(6.6, .46)
    big, small = binnen(st * 1.13, arc[:, None], mid[:, :, 1]), binnen(st, arc[:, None], mid[:, :, 1])
    C[big] = rgb(WHITE_)
    C[small] = rgb(YELLOW)
    edge = np.abs(mid[:, :, 1] + .25) > D - .55
    C[edge] = rgb(WHITE_)
    p.sheet(P, "paint", C.astype(F), None, True, flip=True)
    p.sheet(lay(-.10), "paint", "#e9ebea", None, True)
    for y in (-D - .75, D + .25):                            # its edges
        L = np.array([(math.sin(t) * (W + .25), y, EAVE + math.cos(t) * (RIDGE - EAVE + .12)) for t in np.linspace(-PI / 2, PI / 2, 49)])
        p.pipe(L, .14, "paint", WHITE_, 8)
    for s in (-1, 1):
        p.cyl((s * (W + .25), -D - .75, EAVE), (s * (W + .25), D + .25, EAVE), .14, "paint", WHITE_, 10)
    # ribs, purlins and lamps inside
    for y in (-7.4, -3.2, 1.0, 5.2):
        for r in (-.35, -.85):
            p.pipe([(math.sin(t) * (W - .1 + r), y, EAVE + math.cos(t) * (RIDGE - EAVE + r)) for t in np.linspace(-PI / 2, PI / 2, 33)], .07, "paint", BLUE, 8)
        t = np.linspace(-PI / 2, PI / 2, 25)
        A = np.array([(math.sin(k) * (W - .1 + (-.35, -.85)[i % 2]), y, EAVE + math.cos(k) * (RIDGE - EAVE + (-.35, -.85)[i % 2])) for i, k in enumerate(t)])
        p.cyls(A[:-1], A[1:], .035, "paint", BLUE, 6)
        for s in (-1, 1):
            p.box(s * (W - .62) - .2, s * (W - .62) + .2, y - .14, y + .14, 0, EAVE, "paint", BLUE, .03)
    for x in (-6.5, 0, 6.5):
        for y in (-5, 0, 4.5):
            z = arch(x) - 1.55
            p.cyl((x, y, z), (x, y, arch(x) - .2), .02, "rubber", INK, 6)
            p.lathe([(.55, z - .02), (.5, z + .12), (.18, z + .34), (.06, z + .4)], "gloss", RED, 20, (x, y, 0)).lathe([(.01, z - .02), (.5, z - .02)], "glow", "#fff6e2", 20, (x, y, 0))
    # the bench on the left: drawers, a board with tools, a vice; a propeller on the wall
    p.box(-12.5, -10.7, -3.1, 3.5, 0, .95, "gloss", RED, .05).box(-12.6, -10.6, -3.2, 3.6, .95, 1.05, "plank", "#e0b783", .03)
    for i in range(6):
        for k in range(3):
            y = -2.95 + i * 1.08
            p.box(-10.72, -10.66, y, y + .98, .1 + k * .28, .35 + k * .28, "gloss", "#f0453a", .015).box(-10.67, -10.62, y + .3, y + .68, .24 + k * .28, .28 + k * .28, "steel", WHITE, 0)
    p.box(-12.68, -12.6, -3.0, 3.4, 1.35, 2.9, "paint", NAVY, .02)
    for i in range(15):
        y, h = -2.7 + i * .42, .28 + .13 * (i * 7 % 4)
        c = (RED, YELLOW, GREEN, "#ff8a1f")[i % 4]
        p.box(-12.58, -12.52, y - .035, y + .035, 2.5 - h, 2.55, "steel", "#dfe4e8", .01).box(-12.6, -12.5, y - .055, y + .055, 2.2 - h, 2.55 - h, "gloss", c, .02).ball((-12.55, y, 2.6), .085, "steel", "#dfe4e8", 8, 6)
    for k, (y, c) in enumerate(((-2.6, YELLOW), (-1.7, BLUE), (1.6, GREEN), (2.5, RED))):
        p.cyl((-11.9, y, 1.05), (-11.9, y, 1.38), .16, "gloss", c, 14).cyl((-11.9, y, 1.38), (-11.9, y, 1.42), .12, "paint", WHITE_, 12)
    # shelves on the right with boxes, a wing that waits, jerrycans
    for z in (.1, .95, 1.8):
        p.box(10.7, 12.6, -3.1, 3.5, z, z + .06, "steel", "#c7cdd1", .01)
        for i in range(5):
            if (i * 3 + int(z * 4)) % 5 == 4:
                continue
            y, h = -2.4 + i * 1.3, .38 + .14 * ((i * 5 + int(z * 3)) % 3)
            p.box(10.95, 12.4, y - .48, y + .48, z + .06, z + .06 + h, "gloss", (YELLOW, "#ff8a1f", BLUE, GREEN, RED)[(i + int(z * 2)) % 5], .05)
    for x in (10.72, 12.58):
        for y in (-3.06, 0.2, 3.46):
            p.box(x - .04, x + .04, y - .04, y + .04, 0, 2.35, "steel", "#aab2b8", .01)
    # the back wall: a big round badge, two pennants, a clock-like propeller
    q = Part().lathe([(.01, 0), (2.0, 0), (2.0, .12), (1.8, .16), (.01, .16)], "gloss", BLUE, 48).lathe([(1.8, .155), (1.93, .2), (2.0, .155)], "goud", WHITE, 48)
    p.put(q, [(0, D - .3, 5.4)], R=FORE)
    q = Part()
    upright(q, ster(1.45), [], -.12, .14, "goud", WHITE)
    p.put(q, [(0, D - .45, 5.4)])
    for s in (-1, 1):
        w = Part()
        for k in (0, 1):
            t = np.linspace(.18, 1.9, 12)
            L = np.stack([t * (1 - 2 * k), np.zeros(12), np.zeros(12)], 1)
            half = .10 + .17 * np.sin(PI * np.clip((t - .1) / 1.95, 0, 1)) ** .7
            S = np.array([[(x, -.02 - .05 * m, z) for m, z in ((0, -h), (1, -h * .3), (1, h * .3), (0, h))] for (x, _, _), h in zip(L, half)])
            w.sheet(S, "gloss", "#b9793f", None, True, two=True)
        w.put(Part().lathe([(.22, 0), (.2, .16), (.01, .24)], "goud", WHITE, 20), [(0, 0, 0)], R=FORE)
        p.put(w, [(s * 6.2, D - .34, 5.0)], R=roty(s * .6))
        for i in range(9):                                    # bunting from the badge to the corners
            t = (i + .5) / 9
            x, z = s * (2.2 + 9.6 * t), 7.4 - 1.1 * math.sin(PI * t) - 1.0 * t
            upright(p, [(x - .26, z), (x + .26, z), (x, z - .6)], [], D - .34, .02, "paint", (RED, YELLOW, BLUE, WHITE_, GREEN)[i % 5])
    # tyres, a step-ladder, cones, a trolley with a red canister, a blue barrel
    band = Part().lathe([(.22, .02), (.46, .0), (.50, .06), (.50, .24), (.46, .30), (.22, .28)], "rubber", "#1b1d20", 26)
    p.put(band, [(7.1, 7.1, .02 + k * .31) for k in range(4)])
    for s in (-1, 1):
        p.cyl((-7.3 + s * .35, 7.2, 0), (-7.3 + s * .22, 6.75, 2.5), .04, "gloss", YELLOW, 8).cyl((-7.3 + s * .35, 6.2, 0), (-7.3 + s * .22, 6.65, 2.5), .04, "gloss", YELLOW, 8)
    for k in range(6):
        z = .35 + k * .38
        p.box(-7.62 + k * .022, -6.98 - k * .022, 7.13 - k * .07, 7.31 - k * .07, z, z + .04, "steel", "#cfd4d8", .01)
    p.box(-7.6, -7.0, 6.5, 6.9, 2.48, 2.55, "gloss", RED, .02)
    for x, y in ((-6.6, -8.6), (6.6, -8.6)):
        p.box(x - .24, x + .24, y - .24, y + .24, .02, .07, "gloss", "#ff6a13", .02).cyl((x, y, .06), (x, y, .72), .17, "gloss", "#ff6a13", 16, .04).cyl((x, y, .30), (x, y, .46), .128, "gloss", WHITE, 16, .092)
    for x, c in ((9.0, BLUE), (9.8, GREEN)):
        ton(p, x, 8.6, 0, .95, c)
    return p


def deur(side):
    """Half of the big door: blue with half a yellow star, so that the two make one. Its own +y is the way it slides open."""
    p = Part()
    w, h = GATE + .08, LIFT + .3
    # drawn as seen from the front: x to the right of him who stands before it, then turned
    q = Part()
    q.box(-w / 2, w / 2, 0, .12, .06, h, "paint", BLUE, .03)
    for i in range(9):
        x = -w / 2 + (i + .5) * w / 9
        q.box(x - .10, x + .10, -.05, .02, .1, h - .1, "paint", "#2b7de0", .02).box(x - .10, x + .10, .10, .16, .1, h - .1, "paint", "#2b7de0", .02)
    for z in (.06, h - .28):
        q.box(-w / 2, w / 2, -.08, .18, z, z + .24, "paint", YELLOW, .03)
    q.box(-w / 2, -w / 2 + .22, -.08, .18, .06, h, "paint", YELLOW, .03).box(w / 2 - .22, w / 2, -.08, .18, .06, h, "paint", YELLOW, .03)
    e = -side * GATE / 2                                      # where the middle of the opening lies
    st = np.array(ster(2.2) + [0, 3.3])
    half = []
    n = len(st)
    keep = lambda x: x * side >= -1e-9
    for i in range(n):
        a, b = st[i], st[(i + 1) % n]
        if keep(a[0]):
            half.append(a)
        if keep(a[0]) != keep(b[0]):
            t = a[0] / (a[0] - b[0])
            half.append(a + (b - a) * t)
    half = np.array(half) + [e, 0]
    upright(q, half, [], -.13, .1, "goud", WHITE)
    for z in (1.5,):
        q.box(e + side * .5 - .05, e + side * .5 + .05, -.2, -.05, z, z + .9, "steel", "#e4e8ea", .02)
    for x in (-w / 2 + 1.1, w / 2 - 1.1):                     # rollers on the rail
        q.cyl((x, -.06, h + .1), (x, .16, h + .1), .17, "rubber", INK, 14).box(x - .06, x + .06, 0, .1, h - .05, h + .12, "steel", "#aab2b8", .01)
    # the left one stands turned a quarter clockwise in the plan, the right one the other way
    p.put(q, [(0, 0, 0)], side * PI / 2)
    return p


def vleugel(p, x0, x1, chord, y, z, mat, cols, tip=.35, up=0.):
    """A wing from x0 to x1 with a round tip at x1; the nose towards -y. Striped along its length with `cols`."""
    n, m = 22, 14
    t = np.linspace(0, 1, n + 1)
    x = x0 + (x1 - x0) * t
    c = chord * np.sqrt(np.clip(1 - np.clip((t - (1 - tip)) / tip, 0, 1) ** 2.6, .02, 1))
    a = np.linspace(0, 2 * PI, m + 1)
    pro = np.stack([-np.cos(a) * .5, np.sin(a) * .5 * (.55 + .45 * np.cos(a))], 1)
    P = np.array([[(xx, y + pr[0] * cc, z + up * tt + pr[1] * .26 * cc ** .5) for pr in pro] for xx, cc, tt in zip(x, c, t)])
    C = np.zeros((n, m, 4))
    for i in range(n):
        C[i] = rgb(cols[int(t[i] * len(cols)) % len(cols)])
    p.sheet(P, mat, C.astype(F), None, True, False, False, flip=(x1 < x0))
    return p


def stunt():
    """A biplane with a friendly face: red and white, its nose towards -y, standing on its wheels."""
    p = Part()
    zc = 1.62
    prof = np.array([(.02, -3.5), (.10, -3.45), (.20, -3.0), (.33, -2.0), (.48, -.8), (.60, .5), (.66, 1.6), (.68, 2.3), (.70, 2.7), (.66, 2.95), (.44, 3.05), (.02, 3.06)])
    cols = np.array([rgb(c) for c in (RED, RED, WHITE_, RED, RED, RED, WHITE_, YELLOW, YELLOW, YELLOW, "#ffdf6a", "#ffdf6a")])
    body = Part().lathe(prof, "gloss", cols, 40, hard=70)
    p.put(body, [(0, 0, zc)], R=FORE)
    # face: eyes on both sides of the cowling, a smile
    for s in (-1, 1):
        ell(p, (s * .40, -2.62, zc + .36), (.21, .16, .27), "#ffffff", "gloss", 18, 12)
        ell(p, (s * .43, -2.76, zc + .35), (.12, .07, .17), "#1677c8", "gloss", 14, 10)
        ell(p, (s * .44, -2.80, zc + .35), (.07, .05, .11), "#101215", "gloss", 12, 8)
        ell(p, (s * .46, -2.835, zc + .42), (.028, .02, .034), "#ffffff", "gloss", 8, 6)
        p.pipe([(s * .58, -2.60, zc + .72), (s * .42, -2.74, zc + .80), (s * .22, -2.78, zc + .76)], .035, "gloss", INK, 7)
    p.pipe([(math.sin(t) * .60, -2.86 - .06 * math.cos(t), zc - .22 - .26 * math.cos(t * 1.25)) for t in np.linspace(-1.05, 1.05, 15)], .04, "gloss", INK, 8)
    # the wings, with struts and wires
    strip = [RED, RED, WHITE_, RED, RED, WHITE_]
    for z, y, L in ((.98, -1.55, 4.2), (2.72, -1.85, 4.6)):
        vleugel(p, 0, L, 1.45, y, z, "gloss", strip, up=.12)
        vleugel(p, 0, -L, 1.45, y, z, "gloss", strip, up=.12)
    for s in (-1, 1):
        for y in (-2.1, -1.35):
            p.cyl((s * 3.1, y + .1, 1.05), (s * 3.1, y - .1, 2.78), .045, "gloss", YELLOW, 8)
            p.cyl((s * .45, y + .1, zc + .4), (s * .7, y - .1, 2.72), .04, "gloss", YELLOW, 8)
        p.cyls([(s * .5, -1.6, 1.0), (s * 3.05, -1.6, 1.1)], [(s * 3.05, -1.7, 2.76), (s * .7, -1.75, 2.7)], .012, "steel", "#dfe4e8", 6)
        # wheels with spats
        p.cyl((s * .4, -1.9, 1.1), (s * .85, -2.0, .45), .06, "gloss", YELLOW, 10).cyl((s * .4, -1.4, 1.1), (s * .85, -1.9, .45), .05, "gloss", YELLOW, 10)
        ell(p, (s * .92, -1.88, .42), (.16, .50, .28), RED, "gloss", 18, 12)
        p.cyl((s * .92 - .075, -1.98, .30), (s * .92 + .075, -1.98, .30), .30, "rubber", "#1b1d20", 22)
        # stars on the wings and the sides
        q = Part()
        q.plate(ster(.52), (), 0, .02, "goud", WHITE)
        p.put(q, [(s * 2.4, -1.85, 2.93)]).put(q, [(s * 2.4, -1.55, 1.18)])
        q = Part()
        upright(q, ster(.34), [], -.02, .03, "goud", WHITE)
        p.put(q, [(s * .57, .15, zc + .02)], s * PI / 2)
        # tail
        vleugel(p, 0, s * 1.55, .85, 3.0, zc + .06, "gloss", [RED, WHITE_, RED], .5)
    fin = [(2.45, zc + .15), (3.55, zc + .1), (3.62, zc + .95), (3.40, zc + 1.28), (3.05, zc + 1.22), (2.75, zc + .6)]
    q = Part()
    upright(q, fin, [], .04, .08, "gloss", RED)
    p.put(q, [(0, 0, 0)], PI / 2)
    q = Part()
    upright(q, np.array(ster(.24)) + [3.2, zc + .72], [], .06, .12, "goud", WHITE)
    p.put(q, [(0, 0, 0)], PI / 2)
    p.cyl((0, 3.1, zc - .1), (0, 3.35, .16), .04, "steel", "#dfe4e8", 8).cyl((-.05, 3.36, .13), (.05, 3.36, .13), .13, "rubber", INK, 14)
    # an open seat with a little window, a scarf-red cushion
    p.lathe([(.36, 0), (.40, .05), (.36, .10), (.30, .06)], "rubber", "#4a2f22", 28, (0, -.55, zc + .52))
    ell(p, (0, -.52, zc + .50), (.30, .34, .10), "#2a2320", "paint", 18, 10)
    p.box(-.2, .2, -.28, -.16, zc + .5, zc + .95, "gloss", "#8a2b22", .05)
    t = np.linspace(-1.1, 1.1, 13)
    G = np.array([[(math.sin(a) * r, -.98 + .1 * (1 - math.cos(a)) + d, zc + z) for a in t] for r, z, d in ((.36, .55, -.08), (.27, .88, .06))])
    p.sheet(G, "darkglass", "#9fd0e6", None, True, two=True)
    return p


def prop():
    p = Part()
    for k in (0, 1):
        t = np.linspace(.08, 1.02, 14)
        half = .05 + .085 * np.sin(PI * np.clip(t / 1.06, 0, 1)) ** .8
        S = np.array([[((1 - 2 * k) * x, -.03 - .045 * m, z) for m, z in ((-.2, -h), (.6, -h * .5), (1, 0), (.6, h * .5), (-.2, h))] for x, h in zip(t, half)])
        tip = np.zeros((13, 4, 4))
        tip[:] = rgb("#3a2a20")
        tip[-3:] = rgb(YELLOW)
        p.sheet(S, "gloss", tip.astype(F), None, True, two=True)
    p.put(Part().lathe([(.22, -.05), (.22, .08), (.17, .26), (.08, .38), (.01, .41)], "gloss", RED, 24, hard=70), [(0, 0, 0)], R=FORE)
    return p


def verkeer():
    """The control tower: a white house of 10 by 10, a shaft with red and white squares, a room of glass that leans out, the star on top."""
    p = Part()
    p.box(-5, 5, -5, 5, -.6, 4.0, "paint", WHITE_, .12).box(-5.06, 5.06, -5.06, 5.06, -.6, .8, "paint", BLUE, .05).box(-5.3, 5.3, -5.3, 5.3, 4.0, 4.4, "paint", RED, .08)
    for f in range(4):
        q = Part()
        for x in (-3.1, 3.1) if f == 0 else (-3.1, 0, 3.1):
            q.box(x - 1.05, x + 1.05, -5.12, -4.9, 1.5, 3.3, "paint", NAVY, .04).box(x - .92, x + .92, -5.16, -4.9, 1.63, 3.17, "glowpaint", rgb("#ffe2a8", .55), .01).box(x - .04, x + .04, -5.18, -5.1, 1.6, 3.2, "paint", NAVY, 0)
        if f == 0:
            q.box(-1.15, 1.15, -5.12, -4.9, 0, 3.0, "paint", NAVY, .04).box(-1.0, -.04, -5.17, -4.9, .1, 2.85, "darkglass", "#6fa9c4", .02).box(.04, 1.0, -5.17, -4.9, .1, 2.85, "darkglass", "#6fa9c4", .02)
            q.box(-1.8, 1.8, -6.5, -5.0, 3.1, 3.3, "paint", RED, .05)
            for s in (-1, 1):
                q.cyl((s * 1.65, -6.35, 0), (s * 1.65, -6.35, 3.1), .07, "paint", WHITE_, 10)
                q.box(s * 2.4 - .5, s * 2.4 + .5, -6.0, -5.2, 0, .5, "paint", "#7a4a2a", .04)
        p.put(q, [(0, 0, 0)], f * PI / 2)
        if f == 0:
            for s in (-1, 1):
                groen(p, (s * 2.4 - .45, -5.95, .45), (s * 2.4 + .45, -5.25, .95), 70, rng)
                bloesem(p, (s * 2.4 - .45, -5.95, .6), (s * 2.4 + .45, -5.25, 1.05), 16, rng, ("#ff5f8f", "#ffd23f", "#ffffff"))
    # the shaft: eight sides, a stair of light, the squares under the room
    oct_ = lambda r, k=8: [(r * math.cos((i + .5) * 2 * PI / k), r * math.sin((i + .5) * 2 * PI / k)) for i in range(k)]
    H = 20.5
    p.plate(oct_(3.3), (), H, H - 4.4, "paint", WHITE_)
    for z0 in (13.2, 15.0, 16.8):
        for i in range(8):
            a, b = np.array(oct_(3.36)[i]), np.array(oct_(3.36)[(i + 1) % 8])
            for k in range(2):
                for r in range(2):
                    if (k + r + i * 0) % 2:
                        continue
                    u, v = a + (b - a) * k / 2, a + (b - a) * (k + 1) / 2
                    n = unit(np.array([a[0] + b[0], a[1] + b[1]]))
                    lo, hi = z0 + r * .9, z0 + (r + 1) * .9
                    P = [(*u, lo), (*v, lo), (*v, hi), (*u, hi)]
                    p.add("paint", P, [(0, 1, 2), (0, 2, 3)], None, None, rgb(RED))
    for z in np.arange(5.6, 12.6, 1.75):
        p.box(-.45, .45, -3.16, -2.9, z, z + 1.1, "paint", NAVY, .03).box(-.34, .34, -3.20, -2.9, z + .1, z + 1.0, "glowpaint", rgb("#ffe2a8", .8), 0)
    # the gallery and the room of glass
    p.plate(oct_(4.2), (), H - .6, .5, "paint", RED).plate(oct_(6.3), (), H, .45, "paint", WHITE_)
    for z in (.45, .8, 1.15):
        p.pipe([(x, y, H + z) for x, y in oct_(6.1)], .035 if z < 1 else .05, "paint", RED, 8, loop=True)
    for x, y in oct_(6.1) + [tuple((np.array(oct_(6.1)[i]) + oct_(6.1)[(i + 1) % 8]) / 2) for i in range(8)]:
        p.cyl((x, y, H), (x, y, H + 1.15), .04, "paint", RED, 8)
    lo, hi = np.array(oct_(4.5)), np.array(oct_(5.4))
    p.plate(oct_(4.52), (), H + .9, .9, "paint", BLUE)
    ring = lambda Q, z: np.column_stack([np.vstack([Q, Q[:1]]), np.full(9, z)])
    for i in range(8):                                        # a pane in every side
        a, b, c, d = (*lo[i], H + .9), (*lo[(i + 1) % 8], H + .9), (*hi[(i + 1) % 8], H + 4.0), (*hi[i], H + 4.0)
        n = unit(np.cross(np.subtract(b, a), np.subtract(d, a)))
        p.add("darkglass", [a, b, c, d], [(0, 1, 2), (0, 2, 3)], None, None, rgb("#8fd0ea"))
        p.cyl(a, d, .09, "paint", WHITE_, 8)
        m0, m1 = (np.array(a) + b) / 2, (np.array(d) + c) / 2
        p.cyl(m0, m1, .05, "paint", WHITE_, 6)
        mid = (m0 * .72 + m1 * .28)
        p.box(mid[0] - .01, mid[0] + .01, mid[1] - .01, mid[1] + .01, mid[2], mid[2] + .01, "paint", WHITE_, 0)
    p.plate(oct_(5.5), (), H + 4.05, .1, "glow", rgb("#ffe9c0", .6), under=True)
    p.plate(oct_(6.2), (), H + 4.75, .65, "paint", RED).plate(oct_(5.7), (), H + 5.0, .3, "paint", WHITE_)
    p.lathe([(5.2, H + 5.0), (3.2, H + 5.9), (1.0, H + 6.4), (.01, H + 6.45)], "paint", RED, 8, turn=(PI / 8, 2 * PI + PI / 8), hard=20)
    for i in range(8):
        x, y = oct_(6.24)[i]
        p.ball((x, y, H + 4.45), .13, "glow", "#ffd27a", 10, 7)
    # aerials and the star
    p.cyl((0, 0, H + 6.3), (0, 0, H + 7.2), .30, "steel", "#cfd4d8", 16)
    for x, y, h in ((-3.0, 1.6, 4.0), (2.8, 2.2, 3.0), (-2.2, -2.6, 2.4)):
        z = H + 5.6
        p.cyl((x, y, z), (x, y, z + h), .05, "steel", "#e4e8ea", 8).ball((x, y, z + h), .13, "glow", "#ff3b2a", 10, 7)
    return p


def radar():
    """Turns on top of the tower: a curved dish of bars on one side, the golden star on the other."""
    p = Part().cyl((0, 0, -.1), (0, 0, .5), .22, "paint", WHITE_, 14)
    t = np.linspace(-1, 1, 15)
    bow = lambda z, r: [(x * 2.6, -1.1 + .75 * x * x + r, z) for x in t]
    for k, z in enumerate((.35, .75, 1.15, 1.55)):
        p.pipe(bow(z, 0), .05, "paint", RED if k in (0, 3) else WHITE_, 8)
    for x in t:
        p.cyl((x * 2.6, -1.1 + .75 * x * x, .35), (x * 2.6, -1.1 + .75 * x * x, 1.55), .03, "paint", WHITE_, 6)
    for s in (-1, 1):
        p.cyl((0, 0, .35), (s * 1.3, -.9, .6), .05, "steel", "#cfd4d8", 8)
    p.cyl((0, 0, .4), (0, -2.0, .95), .04, "steel", "#cfd4d8", 8).ball((0, -2.0, .95), .13, "gloss", YELLOW, 10, 7)
    q = Part()
    upright(q, np.array(ster(1.0)) + [0, 1.35], [], .95, .2, "goud", WHITE)
    q.cyl((0, 0, .4), (0, .85, .8), .07, "steel", "#cfd4d8", 8)
    return p.merge(q) or p


def volg():
    """FOLLOW ME: a small round car, yellow with black squares, its nose towards +x, a board with an arrow on its back."""
    p = Part()
    shape = [(-1.95, .42), (1.75, .42), (2.02, .62), (2.02, .95), (1.80, 1.12), (.95, 1.22), (.45, 1.86), (.25, 1.94), (-1.35, 1.94), (-1.62, 1.84), (-1.95, 1.25), (-2.02, .9)]
    def flank(y0, w, col, pts, mat="gloss", grow=0.):
        q = Part()
        upright(q, pts, [], y0, w, mat, col)
        p.merge(q)
    flank(.80, 1.60, YELLOW, shape)
    low = [(-2.0, .40), (2.0, .40), (2.06, .62), (2.06, .98), (1.84, 1.14), (-1.98, 1.18), (-2.06, .9)]
    flank(.93, 1.86, YELLOW, low)
    for s in (-1, 1):
        y = s * .935
        for i in range(9):
            for k in range(2):
                if (i + k) % 2 == 0:
                    p.box(-1.62 + i * .36, -1.26 + i * .36, min(y, y + s * .012), max(y, y + s * .012), .62 + k * .19, .81 + k * .19, "gloss", INK, 0)
        y = s * .805                                          # windows
        for pts in ([(.62, 1.24), (.36, 1.74), (-.30, 1.74), (-.30, 1.24)], [(-.42, 1.24), (-.42, 1.74), (-1.35, 1.74), (-1.62, 1.24)]):
            q = Part()
            upright(q, pts, [], 0, .012, "darkglass", "#7fb6d0")
            p.put(q, [(0, y, 0)] if s < 0 else [(0, y + .012, 0)])
        for x in (-1.25, 1.22):
            p.cyl((x, s * .72, .40), (x, s * .97, .40), .40, "rubber", "#1b1d20", 26).cyl((x, s * .965, .40), (x, s * .985, .40), .24, "steel", "#e4e8ea", 20).cyl((x, s * .98, .40), (x, s * .995, .40), .09, "gloss", RED, 14)
            p.cyl((x, s * .70, .455), (x, s * .945, .455), .45, "paint", INK, 26)
        ell(p, (2.00, s * .58, .82), (.09, .20, .20), "#fffbe8", "glow", 16, 10)
        ell(p, (2.06, s * .58, .82), (.05, .09, .10), "#23262b", "gloss", 12, 8)
        p.box(-2.08, -2.0, s * .66 - .13, s * .66 + .13, .76, .98, "glow", "#ff3b2a", .03)
        ell(p, (.55, s * 1.03, 1.28), (.09, .10, .13), YELLOW, "gloss", 12, 8)
    # front window, bumpers, a smile
    q = Part().quad((0, 0, 0), np.array([0, 1, 0.]), unit(np.array([-.5, 0, .64])), 1.42, .66, "darkglass", (0, 0, 1, 1), "#7fb6d0")
    p.put(q, [(.735, 0, 1.545)])
    p.pipe([(2.08 - .05 * abs(t) ** 2, t * .34, .62 - .1 * math.cos(t * 1.4)) for t in np.linspace(-1, 1, 11)], .03, "gloss", INK, 7)
    p.box(1.95, 2.14, -.9, .9, .40, .54, "rubber", INK, .05).box(-2.12, -1.96, -.9, .9, .42, .58, "rubber", INK, .05)
    # the board: an arrow of light, and the word
    p.box(-1.55, -1.40, -.95, .95, 2.0, 3.0, "gloss", INK, .04).box(-1.58, -1.37, -.99, .99, 1.94, 2.02, "gloss", YELLOW, .02).box(-1.58, -1.37, -.99, .99, 2.98, 3.06, "gloss", YELLOW, .02)
    q = Part()
    words(q, "VOLG MIJ", 0, 0, 2.72, .36, YELLOW, .03, "glowpaint", 1., 1.7, UP, -RIGHT)
    upright(q, [(-.12, 2.08), (.12, 2.08), (.12, 2.28), (.30, 2.28), (0, 2.54), (-.30, 2.28), (-.12, 2.28)], [], -.03, .03, "glowpaint", rgb("#7dff8a", 1.))
    p.put(q, [(-1.56, 0, 0)], -PI / 2)
    p.box(.0, .16, -.5, .5, 1.94, 1.99, "rubber", INK, .02)
    return p


def zwaai(which):
    p = Part()
    p.lathe([(.12, 0), (.12, .10), (.08, .19), (.01, .21)], "glow", "#ffab1f" if which else "#ff6a13", 16, (.08, .34 * (1 if which else -1), 1.98), hard=70)
    return p


def licht(col):
    """A lamp that lies in the runway: a flat steel ring with a small dome; wheels roll over it."""
    p = Part().lathe([(.30, 0), (.27, .035), (.17, .05)], "steel", "#aab2b8", 20)
    p.lathe([(.17, .04), (.15, .085), (.08, .115), (.01, .12)], "brugbol", col, 16, hard=80)
    return p


LOOSE = ("LProp",)


def alle(parts):
    for name, f in dict(LLoods=loods, LDeurL=lambda: deur(-1), LDeurR=lambda: deur(1), LStunt=stunt, LProp=prop, LToren=verkeer, LRadar=radar, LVolg=volg, LZwaaiA=lambda: zwaai(0), LZwaaiB=lambda: zwaai(1),
                        LBaanWit=lambda: licht("#fff1c8"), LBaanGroen=lambda: licht("#5dff86"), LBaanRood=lambda: licht("#ff5a4a")).items():
        parts[name] = f()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, LOOSE)
        put_ = lambda n, x, y, z=0., yaw=0.: setattr(obs[n], "matrix_world", Matrix.Translation((x, -y, z)) @ Matrix.Rotation(-yaw, 4, "Z"))
        for n, x, y, z, yaw in (("LStunt", 0, -.4, 0, 0), ("LProp", 0, -3.52, 1.62, .5), ("LDeurL", -GATE / 2 - 7.6, -D - .52, 0, PI / 2), ("LDeurR", GATE / 2 + 7.6, -D - .52, 0, -PI / 2),
                                ("LToren", 23, -2, 0, 0), ("LRadar", 23, -2, 27.6, .6), ("LVolg", 8, -20, 0, .5), ("LZwaaiA", 8, -20, 0, .5), ("LZwaaiB", 8, -20, 0, .5),
                                ("LBaanWit", -6, -24, 0, 0), ("LBaanGroen", -4, -24, 0, 0), ("LBaanRood", -2, -24, 0, 0)):
            put_(n, x, y, z, yaw)
        g = Part().box(-80, 80, -80, 80, -.2, -.03, "stone", "#a9adaf", 0)
        to_blender(g, "grond", material)
        stage(0)
        shoot(out / "lucht1.png", (-14, -44, 9), (6, 0, 9), 26, (900, 620), 7)
        shoot(out / "lucht2.png", (-4.5, -15, 3.4), (1, 2, 3.2), 20, (720, 512), 7)
        shoot(out / "lucht3.png", (15, -27, 3.0), (8, -20, 1.1), 40, (720, 512), 7)
        shoot(out / "lucht4.png", (30, -44, 40), (6, 0, 6), 26, (720, 512), 7)
    else:
        export(parts, True, LOOSE)
