"""The pirate ship on the beach of the treasure island, for his feet: hull, decks, stairs, rails, the plank to the sand and the rope he
slides down; and what we add to the ship itself: plank, steps, wheel, bell, chest with gold, the merry flag, a parrot.
python3 boot.py writes Source/Eiland/IslandPiraat.inl; inside Blender it makes the models. Metres from the middle of the ship: the bow
towards +x, z 0 at the keel, the sand lies at 1.9."""
import math
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
PI = math.pi
SAND = 1.9
# x0, x1, half the hull, half the deck, deck height, top of the rail
HULL = [(-21.8, -16.3, 4.0, 3.05, None, 13.75), (-16.3, -12.0, 4.6, 3.65, None, 11.4), (-12.0, -4.0, 5.1, 4.15, None, 10.6), (-4.0, -.6, 5.5, 4.3, None, 10.0),
        (-.6, 3.2, 5.6, 4.55, 6.7, 8.35), (3.2, 8.2, 5.6, 4.72, 6.7, 7.75), (8.2, 13.4, 5.4, 4.35, 8.8, 10.05), (13.4, 15.9, 4.2, 3.5, 8.9, 10.3)]
PLANK = (4.7, 1.15)                                        # x of the middle, half its width
STEPS = [(1.35, -3.75, 6.7, -1.7, -3.75, 9.12, .62), (1.35, 3.75, 6.7, -1.7, 3.75, 9.12, .62), (5.5, -3.85, 6.7, 8.5, -3.85, 8.83, .62), (5.5, 3.85, 6.7, 8.5, 3.85, 8.83, .62),
         (-12.9, -2.75, 10.2, -16.5, -2.75, 12.5, .62), (-12.9, 2.75, 10.2, -16.5, 2.75, 12.5, .62)]
WHEEL, BELL, CHEST = (-17.1, 0, 12.55), (9.2, 2.3, 8.8), (-2.35, 1.9, 6.72)        # the chest stands beside the mast, or he would not see it open
ROPE = [(-19.2, -3.0, 13.2), (-19.4, -4.4, 12.9), (-20.2, -9.5, 8.4), (-20.9, -14.0, 4.2), (-21.4, -17.6, SAND + .1)]


from schrijf import schrijf


def plan():
    slabs, stairs = [], []
    s = lambda a, b, c, d, low, top: slabs.append((round((a + b) / 2, 3), round((c + d) / 2, 3), round((b - a) / 2, 3), round((d - c) / 2, 3), low, top))
    for x0, x1, hull, half, deck, rail in HULL:
        d = deck
        if deck is None:
            d = 12.55 if x1 < -16 else 9.05
        s(x0, x1, -hull, hull, -2, 6.2 if x0 == -4 else min(d, 9.0) - .5 if deck is None else d - .5)
        for k in (-1, 1):
            a, b = sorted((k * half, k * (half + .55)))
            low = d - .6
            if x0 == 3.2:                                  # here the rail sweeps up to the foredeck, a little further in: the camera stays out of it
                s(6.95, 8.2, *sorted((k * 4.5, k * 5.2)), low, 8.95)
            if x0 == 3.2 and k < 0:                        # where the plank comes over the side
                s(x0, PLANK[0] - PLANK[1] - .1, a, b, low, rail)
                s(PLANK[0] + PLANK[1] + .1, x1, a, b, low, rail)
                s(PLANK[0] - PLANK[1] - .1, PLANK[0] + PLANK[1] + .1, a, b, low, 6.7)
            elif x1 == -16.3 and k < 0:                    # and where the rope starts
                s(x0, ROPE[0][0] - .8, a, b, low, rail)
                s(ROPE[0][0] + .8, x1, a, b, low, rail)
            else:
                s(x0, x1, a, b, low, rail)
    # The rail bends in along the fore deck and towards the stern, further than one straight wall follows (measured on the model). Without
    # these the camera ends up with its nose in the wood.
    for x0, x1, half, low, top in ((8.7, 11, 4.14, 8.2, 10.3), (11, 13.4, 3.98, 8.2, 10.3), (-7, -5.5, 4.0, 8.45, 10.6), (-9.5, -7, 3.8, 8.45, 10.6), (-12, -9.5, 3.64, 8.45, 10.8),
                                   (-14.2, -12, 3.4, 9.2, 11.4), (-16.3, -14.2, 3.32, 9.4, 11.6)):
        for k in (-1, 1):
            s(x0, x1, *sorted((k * half, k * (half + .5))), low, top)
    # The room below the steps is closed, as in his house: he does not get stuck there and the camera does not look out between the boards.
    for x0, y0, z0, x1, y1, z1, h in STEPS:
        n = 7
        for i in range(1, n):
            q, r = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n
            s(*sorted((q, r)), y0 - h, y0 + h, z0 - .5, round(z0 + (z1 - z0) * i / n - .06, 3))
    # The decks: every piece longer than 4.4 m, or the game takes it for a thing to walk around and not for a floor.
    for x0, x1, half, d in ((-21.8, -16.3, 3.15, 12.55), (-16.3, -4, 3.75, 9.05), (-12, -4, 4.25, 9.05), (-4.3, 8.2, 4.75, 6.7), (8.2, 13.4, 4.45, 8.8), (8.2, 15.9, 3.6, 8.8)):
        s(x0, x1, -half, half, 5, d)
    # the bow, the stern
    s(15.9, 18.4, -2.6, 2.6, -2, 8.7)
    s(18.4, 21.5, -1.2, 1.2, -2, 8.4)
    s(15.7, 16.2, -3.4, 3.4, 8.4, 10.2)
    s(-22.3, -21.6, -3.4, 3.4, 9, 14.4)
    # the front of the aft deck and of the poop, the edge of the fore deck
    s(-4.2, -3.85, -4.2, 4.2, 6, 9.1)
    s(-4.0, -3.7, -3.1, 3.1, 9.1, 10.05)
    for k in (-1, 1):                                      # the walk along both sides of the open well, with its rail
        a, b = sorted((k * 3.12, k * 3.27))
        s(-4.0, -1.25, a, b, 8.7, 10.05)
        stairs.append((-1.6, k * 3.9, 9.1, -4.8, k * 3.9, 9.11, .62, .3))
    s(-16.75, -16.3, -2.05, 2.05, 9, 13.5)
    for k in (-1, 1):
        a, b = sorted((k * 3.45, k * 3.65))
        s(-16.75, -16.3, a, b, 9, 13.5)
    s(8.1, 8.4, -3.15, 3.15, 6, 9.85)
    # masts, the boat on the deck, small things
    for x, z in ((-14.0, 25), (2.0, 38), (14.0, 30)):
        s(x - .42, x + .42, -.42, .42, 5, z)
    s(3.1, 7.4, -1.35, 1.35, 6, 9.0)
    s(CHEST[0] - .55, CHEST[0] + .55, CHEST[1] - .95, CHEST[1] + .95, 6, 7.75)
    s(WHEEL[0] - .25, WHEEL[0] + .25, -.8, .8, 12, 14.2)
    s(BELL[0] - .2, BELL[0] + .2, BELL[1] - .55, BELL[1] + .55, 8, 11)
    # the slope of the aft deck, the steps between the decks, the plank to the sand
    lie = lambda x: round(9.12 + (-4.4 - x) * .11565, 3)       # the aft deck rises towards the stern; the mast stands in the middle of it
    stairs.append((-4.4, 0, 9.12, -13.1, 0, lie(-13.1), 4.1, 1.0))
    for k in (-1, 1):
        stairs.append((-13.1, k * 1.3, lie(-13.1), -14.9, k * 1.3, lie(-14.9), .8, 1.0))
    stairs.append((-14.9, 0, lie(-14.9), -15.9, 0, 10.45, 4.1, 1.0))
    stairs.append((-17.75, 0, 12.6, -21.2, 0, 13.03, 3.0, .6))
    for r in STEPS:
        stairs.append((*r, .3))
    x, h = PLANK
    stairs.append((x, -17.0, SAND, x, -6.0, 7.55, h, .3))
    stairs.append((x, -6.05, 7.55, x, -4.85, 7.56, h, .3))
    stairs.append((x, -3.2, 6.7, x, -4.9, 7.55, h, .3))
    nooks = [("loopplank", x, -18.6, SAND, PI / 2, 1.2), ("piratenroer", WHEEL[0] - .95, 0, 12.62, 0, 1.4), ("scheepsbel", BELL[0], BELL[1] - 1.3, 8.85, PI / 2, 1.4), ("piratenkist", CHEST[0] + 1.3, CHEST[1], 6.72, PI, 1.5)]
    lamps = [(-4.4, 2.4, 11.2, 9, 1, .7, .4, 30), (8.8, -2.4, 11.0, 9, 1, .7, .4, 30), (x + 1.6, -16.2, 4.6, 9, 1, .7, .4, 26), (-21.6, 0, 15.6, 9, 1, .7, .4, 30)]
    pieces = [("SM_PlekSchipRomp", False, 0, 0, 0, 0), ("SM_PlekPBouw", False, 0, 0, 0, 0)]
    schrijf("boot.py", "IslandPiraat.inl", "The pirate ship on the treasure island.", "piraat_",
            ["inline constexpr double BellX=%g, BellY=%g, BellZ=%g, WheelX=%g, WheelZ=%g, ChestX=%g, ChestY=%g, ChestZ=%g;" % (*BELL, WHEEL[0], WHEEL[2], *CHEST)],
            [("Waypoint", "Rope", ROPE), ("Slab", "Slabs", slabs), ("Stair", "Stairs", stairs), ("Glide", "Glides", []), ("Piece", "Pieces", pieces), ("Lamp", "Lamps", lamps), ("Nook", "Nooks", nooks)],
            'inline constexpr Inside PiraatInside{"piratenschip",PirateX,PirateY,PirateZ,piraat_::Slabs,%d,piraat_::Stairs,%d,nullptr,0,piraat_::Glides,1,piraat_::Pieces,%d,nullptr,0,piraat_::Lamps,%d,piraat_::Nooks,%d};' % (len(slabs), len(stairs), len(pieces), len(lamps), len(nooks)))
    p = Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandPiraat.inl"
    t = p.read_text().replace("inline constexpr Glide Glides[]={\n    \n};", 'inline constexpr Glide Glides[]={{"schiptouw",Rope,%d,7.5,false}};' % len(ROPE))
    p.write_text(t)
    print("PLAN %d slabs, %d stairs" % (len(slabs), len(stairs)))


if "bpy" not in sys.modules and __name__ == "__main__":
    plan()
    raise SystemExit

from basis import *
from kasteel import rond, ton
WOOD, DARKW, PALEW = "#b27a45", "#7a4c28", "#d0a068"
rng = np.random.default_rng(1719)


def trede(p, r, n=9):
    """Wooden steps with cheeks and a rope along them."""
    x0, y0, z0, x1, y1, z1, h = r
    d = np.array([x1 - x0, y1 - y0, z1 - z0])
    for i in range(n):
        c = np.array([x0, y0, z0]) + d * (i + .5) / n
        p.box(c[0] - abs(d[0]) / n * .62, c[0] + abs(d[0]) / n * .62, c[1] - h + .06, c[1] + h - .06, c[2] - .03, c[2] + .05, "plank", tone(PALEW, rng.uniform(.9, 1.08)), .012)
    for s in (-1, 1):
        a, b = np.array([x0, y0 + s * (h - .03), z0 - .05]), np.array([x1, y1 + s * (h - .03), z1 - .05])
        p.sweep(np.array([a, b]), rect(-.04, .04, -.14, .14), "plankdonker", WHITE)
        for t in (.04, .96):
            q = a + (b - a) * t
            p.cyl(q, q + [0, 0, 1.0], .045, "plankdonker", WHITE, 8)
        u = np.linspace(.04, .96, 9)[:, None]
        L = a + (b - a) * u + [0, 0, .95]
        L[:, 2] -= .14 * np.sin(PI * (u[:, 0] - .04) / .92)
        p.pipe(L, .025, "touw", WHITE, 6)


def bouw():
    """What stands on and beside the ship: plank, steps, railings at the openings, lanterns, gold, barrels, a net to climb in."""
    p = Part()
    for r in STEPS:
        trede(p, r, 8)
    # the plank: boards with slats across, posts in the sand and a rope on both sides
    x, h = PLANK
    a, b = np.array([x, -17.0, SAND]), np.array([x, -6.0, 7.55])
    n = 5
    for i in range(n):
        q = -h + (i + .5) * 2 * h / n
        p.sweep(np.array([a + [q, 0, -.02], b + [q, 0, -.02]]), rect(-h / n + .012, h / n - .012, -.05, .02), "plank", tone(WOOD, rng.uniform(.88, 1.1)), up=(0, 0, 1))
        p.box(x + q - h / n + .012, x + q + h / n - .012, -6.0, -4.55, 7.46, 7.54, "plank", tone(WOOD, rng.uniform(.88, 1.1)), .01)
    for i in range(26):
        c = a + (b - a) * (i + .7) / 26.6
        q = Part().box(-h + .05, h - .05, -.045, .045, -.0, .05, "plankdonker", WHITE, .012)
        p.put(q, [c + [0, 0, .0]], R=rotx(math.atan2(b[2] - a[2], b[1] - a[1])))
    for s in (-1, 1):
        P = [a + (b - a) * t + [s * (h + .05), 0, 0] for t in (.02, .34, .66, .98)]
        for q in P:
            p.cyl(q - [0, 0, 1.2 if q[2] > 2.6 else .6], q + [0, 0, 1.05], .06, "plankdonker", WHITE, 10)
        for c, d in zip(P[:-1], P[1:]):
            u = np.linspace(0, 1, 9)[:, None]
            L = c + (d - c) * u + [0, 0, .98]
            L[:, 2] -= .2 * np.sin(PI * u[:, 0])
            p.pipe(L, .03, "touw", WHITE, 7)
    for t in (.36, .70):                                    # trestles under it
        c = a + (b - a) * t
        for s in (-1, 1):
            p.cyl((x + s * 1.5, c[1], SAND - .4), (x + s * .8, c[1], c[2] - .1), .09, "plankdonker", WHITE, 9)
        p.cyl((x - 1.15, c[1], (c[2] + SAND) / 2), (x + 1.15, c[1], (c[2] + SAND) / 2), .06, "plankdonker", WHITE, 8)
    n = 13                                                  # the wall behind the chest, with a door that is only a picture
    for i in range(n):
        q = -3.35 + 6.7 * (i + .5) / n
        p.box(-4.02, -3.94, q - .245, q + .245, 6.66, 8.86, "plank", tone(WOOD, rng.uniform(.8, 1.05)), .012)
    for z in (6.78, 8.6):
        p.box(-3.95, -3.88, -3.3, 3.3, z - .07, z + .07, "plankdonker", WHITE, .012)
    for s in (-1, 1):                                       # two posts beside the way through the rail
        p.box(x + s * 1.28 - .11, x + s * 1.28 + .11, -5.78, -4.52, 6.62, 8.12, "plankdonker", WHITE, .03).box(x + s * 1.28 - .15, x + s * 1.28 + .15, -5.84, -4.46, 8.10, 8.20, "plank", tone(WOOD, 1.0), .03)
        for y in (-5.62, -4.68):
            p.ball((x + s * 1.28, y, 8.30), .13, "goud", WHITE, 12, 8)
    p.box(x - 1.2, x + 1.2, -5.70, -4.60, 6.62, 7.47, "plankdonker", WHITE, 0)
    for i, z in enumerate((7.25, 6.98)):                    # two steps down to the deck
        p.box(x - h, x + h, -4.85 + i * .55, -4.25 + i * .55, z - .1, z, "plank", tone(WOOD, 1.05), .015).box(x - h, x + h, -4.8 + i * .55, -4.3 + i * .55, 6.6, z - .1, "plankdonker", WHITE, 0)
    # the arch he walks through: two posts, a sign with a star and lanterns
    for s in (-1, 1):
        p.cyl((x + s * 1.55, -17.2, SAND - .5), (x + s * 1.55, -17.2, SAND + 3.4), .13, "plankdonker", WHITE, 12).ball((x + s * 1.55, -17.2, SAND + 3.5), .2, "goud", WHITE, 14, 9)
    p.box(x - 1.9, x + 1.9, -17.28, -17.12, SAND + 2.55, SAND + 3.3, "plank", tone(WOOD, .95), .03)
    st = Part()
    upright(st, ster(.34), [], .0, .08, "goud", WHITE)
    p.put(st, [(x, -17.30, SAND + 2.93)], 0)
    for s in (-1, 1):
        q = Part()
        schedel(q, .30)
        p.put(q, [(x + s * 1.1, -17.30, SAND + 2.92)], 0)
    lamp = Part()
    lamp.box(-.16, .16, -.16, .16, 0, .05, "paint", "#23262b", .01).box(-.13, .13, -.13, .13, .05, .42, "lamp", "#ffcf7a", .02).box(-.17, .17, -.17, .17, .42, .47, "paint", "#23262b", .01).cyl((0, 0, .47), (0, 0, .62), .03, "paint", "#23262b", 6)
    for q in ((x + 1.55, -16.75, SAND + 2.6), (-4.35, 2.4, 10.85), (-4.35, -2.4, 10.85), (8.25, 2.95, 10.55), (-21.7, 0, 15.2), (-21.7, 2.2, 14.6), (-21.7, -2.2, 14.6)):
        p.put(lamp, [q], 0)
        if q[0] < 9:
            p.cyl((q[0], q[1], q[2] - .8), (q[0], q[1], q[2]), .05, "plankdonker", WHITE, 7)
    # the wall below the aft deck: planks, a door with a round window, two portholes with light behind them
    for i in range(24):
        y = -3.2 + i * 6.4 / 24
        p.box(-4.10, -3.95, y + .006, y + 6.4 / 24 - .006, 6.6, 9.05, "plank", tone(WOOD, rng.uniform(.8, 1.02)), .01)
    p.box(-3.97, -3.88, -2.55, -1.25, 6.68, 8.75, "plankdonker", WHITE, .02).box(-3.92, -3.84, -2.44, -1.36, 6.72, 8.66, "gloss", "#c3271d", .02)
    for y, z, r in ((-1.9, 8.1, .24), (1.45, 8.3, .30), (2.45, 8.3, .30)):
        q = Part().lathe([(r + .07, 0), (r + .07, .06), (r, .08), (r, .02)], "goud", WHITE, 24).lathe([(r, .02), (.01, .03)], "glowpaint", rgb("#ffd890", .8), 24)
        A = roty(PI / 2)
        for m, l in q.mats.items():
            for c in l:
                p.add(m, c[0] @ A.T + [-3.95 if y > 0 else -3.84, y, z], c[1], c[2] @ A.T, None, c[4][:, 0] if False else (WHITE if m == "goud" else rgb("#ffd890", .8)))
    p.ball((-3.80, -1.48, 7.6), .05, "goud", WHITE, 10, 7)
    # the rope he slides down, from a beam over the rail to a post in the sand
    R = np.array(ROPE) + [0, 0, 2.05]
    t = np.linspace(0, 1, 25)
    k = np.linspace(0, 1, len(R))
    L = np.column_stack([np.interp(t, k, R[:, i]) for i in range(3)])
    p.pipe(L, .045, "touw", WHITE, 9)
    p.cyl((R[-1][0], R[-1][1] - .4, SAND - .5), (R[-1][0], R[-1][1] - .4, R[-1][2] + .3), .13, "plankdonker", WHITE, 12)
    p.cyl((-19.2, -2.2, 12.5), (-19.2, -2.2, 15.5), .09, "plankdonker", WHITE, 10).cyl((-19.2, -2.2, 15.35), (-19.2, -3.3, 15.35), .07, "plankdonker", WHITE, 8)
    # the wheel's stand, the post of the bell
    x, y, z = WHEEL
    p.box(x - .18, x + .18, -.16, .16, z - .1, z + .95, "plankdonker", WHITE, .03).box(x - .3, x + .3, -.5, .5, z - .1, z + .08, "plank", WHITE, .02)
    x, y, z = BELL
    for s in (-1, 1):
        p.cyl((x, y + s * .5, z - .1), (x, y + s * .5, z + 2.0), .07, "plankdonker", WHITE, 10)
    p.box(x - .09, x + .09, y - .62, y + .62, z + 1.95, z + 2.12, "plankdonker", WHITE, .02)
    # gold that ran out on the sand, and barrels and chests beside the plank
    for i in range(150):
        u, v = rng.uniform(0, 1) ** .7, rng.uniform(-1, 1)
        q = Part()
        q.lathe([(.12, 0), (.12, .03), (.01, .035)], "goud", WHITE, 12)
        c = np.array([9.0 + v * 2.2 * (1 - u * .5), -5.6 - u * 4.6, SAND + .06 + .75 * (1 - u) ** 2 * (1 - abs(v)) + rng.uniform(0, .05)])
        M = rotz(rng.uniform(0, 6)) @ rotx(rng.uniform(-.6, .6))
        for l in q.mats["goud"]:
            p.add("goud", l[0] @ M.T + c, l[1], l[2] @ M.T, None, WHITE)
    for i in range(16):
        u, v = rng.uniform(.1, 1), rng.uniform(-1, 1)
        ell(p, (9 + v * 2, -5.8 - u * 4.2, SAND + .16 + .5 * (1 - u) ** 2), (.14, .14, .11), ("#e0263c", "#2f7dff", "#23b26a", "#b04be0")[i % 4], "gloss", 8, 5)
    for x, y, s in ((1.4, -9.6, 1.05), (.3, -9.0, .95), (.6, -10.5, 1.0), (12.4, -7.4, 1.0)):
        ton(p, x, y, SAND - .05, s)
    for x, y, s in ((-1.2, 3.6, .8), (-.3, 3.7, .75), (11.6, -3.2, .8), (12.4, -2.9, .75)):
        ton(p, x, y, 6.7 if x < 5 else 8.8, s)
    return p


def schedel(q, s, eye="#17191c", bone="#f7f3e6"):
    """A merry skull with a smile, looking along -y, and two crossed bones behind it."""
    for a in (-1, 1):
        d = np.array([math.cos(.62), 0, a * math.sin(.62)]) * s * 1.75
        q.cyl(tuple(-d + [0, .02, -.25 * s]), tuple(d + [0, .02, -.25 * s]), .13 * s, "paint", bone, 8)
        for e in (-1, 1):
            q.ball(tuple(e * d + [0, .02, -.25 * s + .1 * s]), .19 * s, "paint", bone, 8, 6).ball(tuple(e * d + [0, .02, -.25 * s - .12 * s]), .19 * s, "paint", bone, 8, 6)
    ell(q, (0, 0, .18 * s), (.95 * s, .30 * s, .85 * s), bone, "paint", 18, 12)
    ell(q, (0, 0, -.48 * s), (.62 * s, .26 * s, .42 * s), bone, "paint", 16, 10)
    for a in (-1, 1):
        ell(q, (a * .36 * s, -.24 * s, .16 * s), (.23 * s, .10 * s, .27 * s), eye, "gloss", 12, 8)
        ell(q, (a * .30 * s, -.33 * s, .26 * s), (.06 * s, .04 * s, .07 * s), "#ffffff", "gloss", 6, 5)
    ell(q, (0, -.28 * s, -.14 * s), (.09 * s, .06 * s, .11 * s), eye, "gloss", 8, 6)
    t = np.linspace(-1, 1, 11)
    q.pipe([(u * .42 * s, -.27 * s, -.42 * s - .16 * s * (1 - u * u)) for u in t], .045 * s, "paint", eye, 6)


def vlag():
    """The black flag at the top of the mast, with a skull that laughs, a red scarf and a gold star. The pole is the z axis; it blows towards -x."""
    p = Part()
    n, m = 48, 30
    w, h = 5.2, 3.3
    P = np.array([[(-w * i / n, 0, -h * j / m) for j in range(m + 1)] for i in range(n + 1)])

    def look(i, j):
        x, z = (i + .5) / n * w - w * .5, h * .5 - (j + .5) / m * h
        s = 1.0
        q = lambda cx, cz, a, b: ((x - cx) / a) ** 2 + ((z - cz) / b) ** 2 < 1
        if q(-.33, .22, .20, .24) or q(.33, .22, .20, .24) or q(0, -.10, .09, .12):
            return "#14161a"
        if abs(x) < .46 and abs(z + .34 + .20 * (1 - (x / .46) ** 2)) < .055:
            return "#14161a"
        if z > .50 + .06 * x and q(0, .22, .92, .92):
            return "#e0261e"
        if q(.98, .62, .22, .12) or q(1.0, .42, .12, .22):
            return "#e0261e"
        if q(0, .22, .88, .80) or q(0, -.42, .58, .42):
            return "#f8f4e8"
        for a in (-1, 1):
            d = abs(z + .35 - a * .62 * x) / math.hypot(1, .62)
            if d < .12 and abs(x) < 1.65 or q(1.65, a * 1.02 - .35, .2, .2) or q(-1.65, -a * 1.02 - .35, .2, .2):
                return "#f8f4e8"
        return "#17191d"
    C = np.array([[rgb(look(i, j)) for j in range(m)] for i in range(n)])
    U = np.array([[(i / n, j / m) for j in range(m + 1)] for i in range(n + 1)])
    p.sheet(P, "vlagdoek", C, U, True)
    p.cyl((0, 0, -h - 1.0), (0, 0, .5), .07, "plankdonker", WHITE, 10).ball((0, 0, .6), .16, "goud", WHITE, 12, 8)
    return p


def roer():
    """The wheel: turns round x, its origin in the hub."""
    p = Part()
    a = np.linspace(0, 2 * PI, 41)[:-1]
    ring = lambda r, x=0: np.column_stack([np.full(40, x), r * np.cos(a), r * np.sin(a)])
    p.pipe(ring(.62), .055, "plank", tone(WOOD, .9), 10, loop=True).pipe(ring(.62, .06), .016, "goud", WHITE, 6, loop=True).pipe(ring(.62, -.06), .016, "goud", WHITE, 6, loop=True)
    for k in range(8):
        t = k * PI / 4
        c, s = math.cos(t), math.sin(t)
        p.cyl((0, .1 * c, .1 * s), (0, .60 * c, .60 * s), .032, "plankdonker", WHITE, 8).cyl((0, .66 * c, .66 * s), (0, .92 * c, .92 * s), .038, "plank", WOOD, 8).ball((0, .93 * c, .93 * s), .05, "plank", WOOD, 8, 6)
    p.cyl((-.09, 0, 0), (.09, 0, 0), .15, "plankdonker", WHITE, 16).cyl((-.12, 0, 0), (.12, 0, 0), .07, "goud", WHITE, 12)
    p.cyl((0, .6, 0), (0, .95, 0), .05, "gloss", "#e0261e", 10)
    return p


def bel():
    p = Part()
    p.lathe([(.05, 0), (.13, -.02), (.18, -.12), (.21, -.32), (.30, -.46), (.31, -.50), (.26, -.50), (.17, -.30), (.13, -.10), (.02, -.06)], "goud", WHITE, 28)
    p.cyl((0, 0, -.1), (0, 0, -.55), .02, "steel", "#8d9499", 6).ball((0, 0, -.56), .06, "steel", "#8d9499", 10, 7).pipe([(0, 0, -.6), (.02, 0, -.8), (0, .02, -1.0)], .014, "touw", WHITE, 6)
    return p


def kist():
    """The chest on the deck, full of gold. The lid is SchatDeksel."""
    p = Part()
    p.box(-.48, .48, -.85, .85, 0, .62, "plank", tone(WOOD, .92), .03)
    for y in (-.72, 0, .72):
        p.box(-.51, .51, y - .07, y + .07, -.01, .64, "goud", WHITE, .015)
    p.box(-.51, .51, -.88, .88, .56, .64, "goud", WHITE, .015).box(.48, .56, -.12, .12, .34, .60, "goud", WHITE, .02)
    r = np.random.default_rng(3)
    for i in range(130):
        q = Part().lathe([(.075, 0), (.075, .02), (.01, .024)], "goud", WHITE, 10)
        x, y = r.uniform(-.38, .38), r.uniform(-.74, .74)
        M = rotz(r.uniform(0, 6)) @ rotx(r.uniform(-.7, .7))
        for l in q.mats["goud"]:
            p.add("goud", l[0] @ M.T + [x, y, .62 + .20 * (1 - (x / .5) ** 2) * (1 - (y / .9) ** 2) + r.uniform(-.02, .03)], l[1], l[2] @ M.T, None, WHITE)
    for i in range(12):
        ell(p, (r.uniform(-.3, .3), r.uniform(-.6, .6), .84), (.07, .07, .055), ("#ff2f4c", "#2f8bff", "#22c574", "#c457ff")[i % 4], "gloss", 8, 5)
    return p


def deksel():
    """Turns round y at its origin: the hinge at the back of the chest; closed it lies towards +x."""
    p = Part()
    a = np.linspace(0, PI, 13)
    w = .50
    prof = np.column_stack([w - w * np.cos(a), .42 * np.sin(a)])
    P = np.array([[(x, y, z) for y in (-.87, .87)] for x, z in prof])
    p.sheet(P, "plank", tone(WOOD, .92), None, True, two=True)
    for y in (-.87, .87):
        V = np.array([(w, y, 0)] + [(x, y, z) for x, z in prof])
        T = [(0, i, i + 1) for i in range(1, 13)]
        p.add("plank", V, T + [t[::-1] for t in T], None, None, rgb(tone(WOOD, .85)))
    for y in (-.72, 0, .72):
        p.sweep(np.array([(x, y, z + .01) for x, z in prof]), rect(-.07, .07, -.01, .03), "goud", WHITE)
    p.box(.98, 1.06, -.1, .1, -.12, .1, "goud", WHITE, .02)
    return p


def papegaai():
    """A parrot on the rail: red, with blue and yellow wings. Looks along +x."""
    p = Part()
    ell(p, (0, 0, .26), (.13, .12, .20), "#e3221b", "gloss", 14, 10, roty(.35))
    ell(p, (.07, 0, .50), (.115, .105, .115), "#e3221b", "gloss", 14, 10)
    ell(p, (.135, 0, .50), (.06, .085, .07), "#fbf6ea", "gloss", 10, 7)
    ell(p, (.19, 0, .475), (.06, .035, .055), "#23262b", "gloss", 10, 7)
    for s in (-1, 1):
        ell(p, (.14, s * .062, .53), (.02, .016, .022), "#17191c", "gloss", 8, 6)
        ell(p, (-.04, s * .115, .27), (.15, .03, .15), "#2f7dff", "gloss", 12, 8, roty(.5))
        ell(p, (.01, s * .122, .31), (.09, .028, .08), "#ffc91f", "gloss", 10, 7, roty(.5))
        p.cyl((.02, s * .05, .1), (.03, s * .05, 0), .014, "gloss", "#e8a23a", 6)
    for k, c in enumerate(("#e3221b", "#2f7dff", "#ffc91f")):
        ell(p, (-.20 - k * .03, (k - 1) * .035, .02), (.05, .022, .24), c, "gloss", 8, 7, roty(.42))
    return p


LOOSE = ("PVlag", "PDeksel")


def alle(parts):
    for name, f in dict(PBouw=bouw, PVlag=vlag, PRoer=roer, PBel=bel, PKist=kist, PDeksel=deksel, PPapegaai=papegaai).items():
        parts[name] = f()


if __name__ == "__main__":
    parts = Parts()
    alle(parts)
    if "--foto" in sys.argv:
        from mathutils import Matrix
        out = Path(sys.argv[sys.argv.index("--foto") + 1])
        obs = export(parts, False, LOOSE)
        T = Matrix.Translation
        obs["PVlag"].matrix_world = T((2.0, 0, 41.6))
        obs["PRoer"].matrix_world = T((WHEEL[0], 0, WHEEL[2] + 1.05))
        obs["PBel"].matrix_world = T((BELL[0], -BELL[1], BELL[2] + 1.95))
        obs["PKist"].matrix_world = T((CHEST[0], -CHEST[1], CHEST[2]))
        obs["PDeksel"].matrix_world = T((CHEST[0] - .5, -CHEST[1], CHEST[2] + .64)) @ Matrix.Rotation(-1.9, 4, "Y")
        obs["PPapegaai"].matrix_world = T((8.25, 1.8, 9.85))
        for n in ("SchipRomp", "SchipZeil"):
            bpy.ops.import_scene.fbx(filepath=str(ART / ("SM_Plek%s.fbx" % n)))
        g = Part().box(-60, 60, -60, 60, -.2, SAND, "stone", "#e5cf9c", 0)
        to_blender(g, "zand", material)
        stage(0)
        shoot(out / "boot1.png", (26, -34, 9), (0, -2, 11), 26, (1100, 760), 12)
        shoot(out / "boot2.png", (6.8, -21, 3.6), (0, -2, 9), 22, (900, 640), 12)
        shoot(out / "boot3.png", (7.2, -2.6, 9.2), (-6, 0, 8.5), 20, (900, 640), 12)
        shoot(out / "boot4.png", (-20.8, .4, 15.0), (6, 0, 10.5), 20, (900, 640), 12)
    else:
        export(parts, True, LOOSE)
