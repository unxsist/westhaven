"""More that belongs to a ride of our own: the floats of the seaplane. Used by build.py. Game axes, metres."""
import math
from maker import *
from hall import on_wall, star_outline, NAVY_, YEL, RED_, STEEL_

import look, kit
look.TABLE.setdefault("haze", dict(kind="glass", opacity=.2)); kit.TILE.update(haze=1.0)
look.TABLE.setdefault("spin", dict(kind="glass", opacity=.5)); kit.TILE.update(spin=1.0)
UP = .52            # how far the plane itself is lifted (IslandRides.inl)


def floats(parts):
    """Two floats with a step, a keel line, little wheels to roll ashore, struts and wires. z=0 is the ground."""
    p = parts["Floats"]
    nose, tail = 3.05, -3.25
    for s in (-1, 1):
        y = s * 1.28
        rows = []
        n = 41
        for i in range(n):
            t = i / (n - 1)
            x = tail + (nose - tail) * t
            u = (x - tail) / (nose - tail)
            # Width and height along the float: a fine tail, full in the middle, a round nose that rises.
            w = .34 * min(1., .22 + 1.5 * u) * math.sqrt(max(0., 1 - max(0., (u - .80) / .20) ** 2.4)) + .012
            top = .74 - .16 * max(0., .45 - u) + .02 * math.sin(u * PI)
            low = .16 + (.13 if x < -.35 else 0.) + .34 * max(0., .42 - u) + .48 * max(0., (u - .74) / .26) ** 2.0
            low = min(low, top - .05)
            ring_ = []
            for a, b in ((0, 0), (.62, .16), (1, .40), (1.0, .74), (.82, .95), (.45, 1.0), (0, 1.02)): ring_.append((x, y + w * a, low + (top - low) * b))
            for a, b in ((-.45, 1.0), (-.82, .95), (-1.0, .74), (-1, .40), (-.62, .16)): ring_.append((x, y + w * a, low + (top - low) * b))
            rows.append(ring_)
        P = np.array(rows)
        p.sheet(P, "gloss", YEL, closed_v=True, flip=True)
        # A navy belt just under the deck, a hair outside the skin.
        for side, ks in ((1, (2, 3)), (-1, (10, 11))):
            q = P[2:-3, list(ks)].copy(); q[:, :, 1] += side * .006
            p.sheet(q, "gloss", NAVY_, flip=True)
        p.cyl((nose - .16, y, .60), (nose + .06, y, .62), .09, "rubber", "#23272c", 14, .06)
        for x in (1.9, -1.55):                                      # the wheels, half hidden in the float
            p.cyl((x, y - .07, .15), (x, y + .07, .15), .15, "rubber", "#1c1e21", 20); p.cyl((x, y - .075, .15), (x, y + .075, .15), .07, "steel", STEEL_, 14)
            p.box(x - .03, x + .03, y - .11, y - .08, .12, .34, "steel", STEEL_, .006); p.box(x - .03, x + .03, y + .08, y + .11, .12, .34, "steel", STEEL_, .006)
        p.box(tail - .20, tail + .02, y - .015, y + .015, .18, .56, "gloss", NAVY_, .006)            # the water rudder
        for x0, x1, z1 in ((1.45, .95, 1.42), (-.85, -.55, 1.40)):  # struts to the belly
            p.cyl((x0, y, .70), (x1, s * .52, z1), .036, "gloss", "#f4f6f8", 12)
        p.cyl((1.45, y, .72), (-.55, s * .52, 1.40), .012, "steel", STEEL_, 8); p.cyl((-.85, y, .72), (.95, s * .52, 1.42), .012, "steel", STEEL_, 8)
        for k in range(6): p.box(.5 - k * .16, .6 - k * .16, y - .2, y + .2, .735, .748, "rubber", "#2b3036", .003)      # a grip to step on
        r = (1, 0, 0) if s > 0 else (-1, 0, 0)
        on_wall(p, star_outline(0, 0, .15, PI / 2), (1.15, y + s * .338, .50), r, (0, 0, 1), .012, "gloss", "#ffffff")
    for x in (1.45, -.85): p.cyl((x, -1.28, .64), (x, 1.28, .64), .032, "gloss", "#f4f6f8", 12)


def disc(parts):
    """What the eye makes of a propeller that turns fast: a thin veil, a metre in radius, looking along x (MI_haze)."""
    p = parts["Disc"]
    a = np.linspace(0, 2 * PI, 49)
    rows = [[(0., r * math.cos(t), r * math.sin(t)) for t in a] for r in (.06, .5, 1.)]
    p.sheet(np.array(rows), "haze", "#ffffff", smooth=False)


def blur(parts):
    """What the eye makes of a rim that turns fast: a dull silver plate over it, a metre in radius, looking along y (MI_spin)."""
    p = parts["Blur"]
    a = np.linspace(0, 2 * PI, 41)
    p.sheet(np.array([[(r * math.cos(t), 0., r * math.sin(t)) for t in a] for r in (.02, .5, 1.)]), "spin", "#ffffff", smooth=False)


def taxi(parts):
    """The sign on the roof of the taxi. It burns after dark."""
    p = parts["TaxiSign"]
    p.box(-.13, .13, -.36, .36, 0., .035, "gloss", "#16181c", .012)
    for y in (-.25, .25): p.cyl((0, y, -.03), (0, y, .01), .05, "rubber", "#16181c", 14)
    rows = []
    for z, w, d in ((.035, .335, .105), (.06, .345, .110), (.19, .315, .085), (.225, .295, .066), (.235, .27, .04)):
        rows.append([(x, y, z) for x, y in rrect(-d, d, -w, w, .035, 5)])
    q = Part()
    q.sheet(np.array(rows), "gloss", rgb("#ffc21c", .55), closed_v=True, flip=True)
    q.plate(rrect(-.04, .04, -.27, .27, .03, 5), z=.235, mat="gloss", col=rgb("#ffc21c", .55), under=False)
    p.put(q)
    lean = math.atan2(.025, .13)
    for s in (1, -1):
        write_on(p, "TAXI", (s * .107, 0, .072), (0, -s, 0), (-s * math.sin(lean), 0, math.cos(lean)), .165, .012, "gloss", "#14161a", spacing=1.25)


def make(parts):
    floats(parts); disc(parts); blur(parts); taxi(parts)


def shots(obs, out):
    for n, o in obs.items(): o.location = (0, 6000, 0)
    place(obs["TaxiSign"], 0, 9, 0)
    shoot(out / "taxi.png", (1.5, 9.7, .7), (0, 9, .1), 50, (960, 540), 32)
    obs["TaxiSign"].location = (0, 6000, 0)
    place(obs["Floats"], 0, 0, 0)
    shoot(out / "drijvers.png", (5.5, 5.2, 2.2), (0, 0, .7), 40, (1280, 720), 32)
