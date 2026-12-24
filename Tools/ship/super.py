"""The two long blocks with cabins: balconies, the recess with the lifeboats, the front and the stepped stern."""
import math
import numpy as np
import layout as L
from kit import *
import atlas

BAY = 3.0
WALL = 22.55                     # plane of the balcony doors
EDGE = 24.22                     # front of the balconies
CAN_WALL, CAN_EDGE = 10.55, 9.06
W = "#f3f5f6"
GLASS_TINT = "#b9dcea"


def bays(y0, y1):
    n = int((y1 - y0) / BAY + 1e-6)
    off = (y1 - y0 - n * BAY) / 2
    return [(y0 + off + BAY * (i + .5)) for i in range(n)], y0 + off, y1 - off


def seat():
    """Balcony chair and table, sixty triangles."""
    p = Part()
    for s in (-1, 1):
        p.boxes([[-.25, .25, s * .75 - .25, s * .75 + .25, .36, .42], [-.28, -.22, s * .75 - .25, s * .75 + .25, .42, .86]], "fabric", "#eef1f2", .0)
    p.boxes([[-.2, .2, -.2, .2, .42, .46], [-.03, .03, -.03, .03, 0, .42]], "paint", "#5b4636", 0)
    return p


SEAT = seat()


def balconies(t, side, y0, y1, z, wall, edge, rng, share=.62, deck=0, ends=True, first=False):
    """One deck of balconies in a wall that looks along side*x."""
    ys, a, b = bays(y0, y1)
    k = len(ys)
    if not k:
        return
    o = abs(edge - wall)
    inward = edge < wall
    d = -side if inward else side                     # the way the balconies look
    X = lambda v: side * wall + d * v                 # distance in front of the door wall
    H = L.DH
    y = np.array(ys)

    def bx(v0, v1, c0, c1, z0, z1):
        p, q = X(v0), X(v1)
        n = max(np.size(c0), 1)
        return np.column_stack([np.full(n, min(p, q)), np.full(n, max(p, q)), np.broadcast_to(c0, n), np.broadcast_to(c1, n), np.full(n, z0), np.full(n, z1)])
    right = (0, -d, 0)
    # wall around the doors: a strip above, one below and piers, with the picture set back
    t.boxes(bx(-.16, 0, y0, y1, z + 2.36, z + H), "paint", W, .0)
    t.boxes(np.vstack([bx(-.16, 0, np.r_[y0, y + 1.30], np.r_[y - 1.30, y1], z, z + 2.36)]), "paint", W, .02)
    uv = np.array([atlas.cabin_uv(i) for i in rng.integers(0, atlas.CABINS, k)])
    # a mirrored picture doubles the number of different cabins
    m = rng.random(k) < .5
    uv[m] = uv[m][:, [2, 1, 0, 3]]
    lit = rng.random(k) < share
    atlas.pictures(t, np.column_stack([np.full(k, X(-.10)), y, np.full(k, z + 1.19)]), right, (0, 0, 1), 2.6, 2.34, uv, atlas.light(lit, rng, k))
    # floor with its front edge, and a thin line of light under it
    t.boxes(bx(-.1, o, y0, y1, z - .20, z), "paint", W, .02)
    t.boxes(bx(o - .02, o + .05, y0, y1, z - .26, z + .06), "paint", W, .015)
    # partitions between the cabins
    q = np.r_[y - BAY / 2, y[-1] + BAY / 2]
    t.boxes(bx(0, o - .08, q - .03, q + .03, z, z + H - .2), "paint", "#e9eef0", 0)
    # railing: glass with a picture of what is behind it, posts and a wooden rail
    uvr = np.array([atlas.rail_uv(i) for i in rng.integers(0, 8, k)])
    uvr[m] = uvr[m][:, [2, 1, 0, 3]]
    c = atlas.light(lit, rng, k)
    c[:, 3] = 1 - (1 - c[:, 3]) * .35
    atlas.pictures(t, np.column_stack([np.full(k, X(o - .02)), y, np.full(k, z + .56)]), right, (0, 0, 1), BAY - .05, 1.0, uvr, c, "balcony")
    atlas.pictures(t, np.column_stack([np.full(k, X(o - .05)), y, np.full(k, z + .56)]), (0, d, 0), (0, 0, 1), BAY - .05, 1.0, uvr, c, "balcony")
    t.boxes(bx(o - .055, o + .015, y0, y1, z + 1.07, z + 1.13), "wood", "#f3cf9b", 0)
    t.boxes(bx(o - .06, o - .01, q - .025, q + .025, z, z + 1.08), "steel", WHITE, 0)
    # lamp on the ceiling, burning where somebody is in
    g = np.ones((k, 4), F) * [1, .86, .62, 1]
    on = rng.random(k) < .5
    cz = z + H - .215
    for mat, sel in (("glow", on), ("paint", ~on)):
        if sel.any():
            n = sel.sum()
            t.boxes(np.column_stack([np.full(n, X(.75) - .09), np.full(n, X(.75) + .09), y[sel] - .09, y[sel] + .09, np.full(n, cz - .02), np.full(n, cz + .03)]), mat, "#ffdca8" if mat == "glow" else W, 0)
    f = rng.random(k) < .7
    if f.any():
        t.put(SEAT, np.column_stack([np.full(f.sum(), X(.55)), y[f], np.full(f.sum(), z)]), 0.0 if d > 0 else PI)
    # closed ends
    if ends:
        for yy in (y0, y1):
            t.boxes(bx(-.1, o + .02, yy - .10, yy + .10, z - .26, z + H - .2), "paint", W, .02)


def tower_band(t, side, y, z0, z1, rng, w=4.2):
    """A smooth white band with the windows of a stairwell, between two rows of balconies."""
    x = side * EDGE
    t.box(side * (WALL - .2), x + side * .10, y - w / 2, y + w / 2, z0 - .2, z1, "plate", "#f4f6f7", .05)
    xx = x + side * .115
    for z in np.arange(z0 + .5, z1 - 1.5, L.DH):
        atlas.window(t, (xx, y, z + .95), (0, -side, 0), 2.6, 1.9, rng.integers(0, 4), True, rng, "hall")
        t.boxes([[min(xx, xx + side * .05), max(xx, xx + side * .05), y - 1.38, y + 1.38, z + dz, z + dz + .08] for dz in (-.06, 1.88)], "paint", "#cfd9dd", .01)


SECT = dict(A=(-128.0, -38.0), B=(-38.0, 38.0), C=(38.0, 112.0), D=(112.0, 178.0))


def sides(parts):
    rng = np.random.default_rng(11)
    bands = [-98.0, -38.0, 38.0, 100.0]
    for side in (-1, 1):
        sd = "E" if side > 0 else "W"
        for k in range(8):
            z = L.DECKS[k]
            end = L.stern_end(k)
            cuts = [-119.0] + [b + s * 2.1 for b in bands for s in (-1, 1)] + [end]
            for a, b in zip(cuts[::2], cuts[1::2]):
                # split where the pieces end
                for s, (s0, s1) in SECT.items():
                    p0, p1 = max(a, s0), min(b, s1)
                    if p1 - p0 > BAY:
                        balconies(parts["Side%s%s" % (sd, s)], side, p0, p1, z, WALL, EDGE, rng, .62, k, ends=(p0 == a or p1 == b))
        for b in bands:
            s = "A" if b < -38 else "B" if b < 38 else "C"
            t = parts["Side%s%s" % (sd, "A" if b == -98 else "B" if b == -38 else "C")]
            tower_band(t, side, b, L.Z_PARK, L.Z_TOP, rng)
        # edge of the open deck: a broad white band with a blue line
        for s, (a, b) in SECT.items():
            t = parts["Side%s%s" % (sd, s)]
            a, b = max(a, -121.0), min(b, L.stern_end(7))
            x = side * EDGE
            t.box(x - side * .4, x + side * .10, a, b, 42.35, 43.05, "plate", W, .03)
            t.box(x + side * .08, x + side * .14, a, b, 42.55, 42.75, "glowpaint", rgb("#2f87c4", .5), .01)
            t.box(x - side * 1.7, x, a, b, 42.3, 42.5, "paint", W, 0)
        # the recess with the promenade deck and the lifeboats
        recess(parts, side, rng)
        blank(parts, side, rng)


def blank(parts, side, rng):
    """The stepped stern: the closed ends and the terraces on top of each step."""
    t = parts["Side%sD" % ("E" if side > 0 else "W")]
    for k in range(8):
        z, end = L.DECKS[k], L.stern_end(k)
        x0, x1 = L.CAN_S, EDGE - (0 if k > 1 else .4)
        # wall that looks over the stern, with doors and windows
        t.box(side * x0, side * x1, end - .25, end, z - .2, z + L.DH, "paint", W, .03)
        for x in np.arange(x0 + 2.0, x1 - 1, 3.1):
            atlas.window(t, (side * x, end + .015, z + 1.2), (1, 0, 0), 2.5, 2.3, rng.integers(0, atlas.CABINS), rng.random() < .7, rng)
        # terrace on the deck below
        if k:
            e0 = L.stern_end(k - 1)
            t.plate(rect(*sorted((side * x0, side * x1)), end - .1, e0 + .3), (), z, .24, "teak", WHITE, "paint", W)
            o = [(side * (x1 - .1), end), (side * (x1 - .1), e0 + .2), (side * (x0 + .1), e0 + .2), (side * (x0 + .1), end)]
            glassrail(t, o, z)
            for x in np.arange(x0 + 2.6, x1 - 1, 3.4):
                t.put(SEAT, [(side * x, (end + e0) / 2 + .2, z)], -PI / 2)


def glassrail(t, line, z, h=1.1, mat="balcony", post=1.6):
    """Opaque glass railing along an open line, for places he only sees from afar."""
    rng = np.random.default_rng(3)
    for (x0, y0), (x1, y1) in zip(line, line[1:]):
        a, b = np.array([x0, y0, z]), np.array([x1, y1, z])
        L_ = np.linalg.norm(b - a)
        n = max(1, int(round(L_ / post)))
        d = (b - a) / L_
        for i in range(n):
            c = a + d * L_ * (i + .5) / n + [0, 0, h / 2]
            o = np.cross([0, 0, 1.0], d) * .012
            atlas.pictures(t, [c + o], d, (0, 0, 1), L_ / n - .04, h - .12, [atlas.rail_uv(rng.integers(0, 8))], [(1, 1, 1, 1)], mat)
            atlas.pictures(t, [c - o], -d, (0, 0, 1), L_ / n - .04, h - .12, [atlas.rail_uv(rng.integers(0, 8))], [(1, 1, 1, 1)], mat)
        q = a + d[None] * (np.arange(n + 1) * L_ / n)[:, None]
        t.cyls(q, q + [0, 0, h], .022, "steel", WHITE, 6)
        t.cyl(a + [0, 0, h], b + [0, 0, h], .035, "wood", "#f3cf9b", 8)


def recess(parts, side, rng):
    """Promenade deck along the lifeboats: wall with large windows, floor, pillars, lights in the ceiling."""
    X, E = L.X_REC, L.HB
    z0, z1 = L.Z_BOAT, L.Z_REC
    lo, hi = lambda a, b: min(side * a, side * b), lambda a, b: max(side * a, side * b)
    for s, a, b in (("A", -100, -38), ("B", -38, 38), ("C", 38, 100)):
        t = parts["Side%s%s" % ("E" if side > 0 else "W", s)]
        t.box(lo(X - .3, X), hi(X - .3, X), a, b, z0, z1 + .6, "paint", "#eef1f2", 0)
        t.box(lo(X, E), hi(X, E), a, b, z0 - .3, z0, "teak", WHITE, 0)
        t.box(lo(X, E + .05), hi(X, E + .05), a, b, z1, L.Z_PARK - .2, "paint", W, 0)
        t.box(lo(E - .05, E + .06), hi(E - .05, E + .06), a, b, z1 - .45, L.Z_PARK - .22, "plate", W, .02)
        t.box(lo(E - .02, E + .08), hi(E - .02, E + .08), a, b, z0 - .34, z0 + .05, "plate", W, .02)
        n = int(round((b - a) / 4.0))
        for i in range(n):
            y = a + (b - a) * (i + .5) / n
            atlas.window(t, (side * (X + .02), y, z0 + 1.5), (0, -side, 0), 3.0, 2.3, rng.integers(0, 4), rng.random() < .9, rng, "hall")
            atlas.window(t, (side * (X + .02), y, z0 + 4.9), (0, -side, 0), 3.0, 1.9, rng.integers(0, 4), rng.random() < .8, rng, "hall")
            t.boxes([[lo(X, X + .10), hi(X, X + .10), y + 1.8, y + 2.2, z0, z1]], "paint", "#e2e8eb", .02)
            t.boxes([[lo(X + 1.7, X + 1.95), hi(X + 1.7, X + 1.95), y - .6, y + .6, z1 - .05, z1]], "glow", "#ffe2b4", 0)
        t.box(lo(X, X + .16), hi(X, X + .16), a, b, z0 + 3.1, z0 + 3.4, "paint", "#2f87c4", .02)
    # railing on the edge, between the boats
    t = parts["Boats"]
    for a, b in ((-100, 100),):
        x = side * (E - .12)
        ys = np.arange(a, b + .1, 2.0)
        ys = ys[~((ys > -26) & (ys < -13))] if side > 0 else ys
        q = np.column_stack([np.full(len(ys), x), ys, np.full(len(ys), z0)])
        t.cyls(q, q + [0, 0, 1.1], .025, "paint", WHITE, 6)
        for h in (.3, .56, .83, 1.1):
            t.cyl((x, a, z0 + h), (x, b, z0 + h), .02 if h < 1 else .032, "paint" if h < 1 else "wood", WHITE if h < 1 else "#f3cf9b", 6)


def boat():
    """Lifeboat for 370 people, 15.5 m: white below, orange above, with windows all around."""
    p = Part()
    n = 25
    s = np.linspace(-1, 1, n)
    L2, B2 = 7.75, 2.35

    def ring(u, prof, mat, col, flip=True):
        pass
    w = np.clip(1 - np.abs(s) ** 4.2, 0, 1) ** .5
    w = np.maximum(w, .02)
    # hull: rows from keel to gunwale
    rows = [(0.02, -1.30, .80), (.45, -1.22, .86), (.78, -.85, .94), (.95, -.25, .985), (1.0, .35, 1.0)]
    P = np.array([[(r * B2 * w[i] ** (1.0 if r > .5 else 1.3), s[i] * L2 * e, z + (abs(s[i]) ** 5) * (.35 if z < 0 else .12)) for i in range(n)] for r, z, e in rows])
    top = [(1.0, .35, 1.0), (1.0, .55, 1.0), (.97, 1.15, .985), (.90, 1.75, .955), (.72, 2.18, .90), (.42, 2.40, .84), (.0, 2.46, .82)]
    Q = np.array([[(r * B2 * w[i], s[i] * L2 * e, z + (abs(s[i]) ** 5) * .12 * (1 if z < 1 else -2.6)) for i in range(n)] for r, z, e in top])
    for m in (1, -1):
        p.sheet(P * [m, 1, 1], "gloss", "#f4f6f7", flip=m > 0)
        p.sheet(Q * [m, 1, 1], "gloss", "#f47a1c", flip=m > 0)
        # rubbing strake
        p.sweep((Q[0] + [.02, 0, 0]) * [m, 1, 1] if m > 0 else (Q[0] + [.02, 0, 0])[::-1] * [m, 1, 1], rrect(-.07, .09, -.10, .10, .04, 2), "paint", "#22303c", caps=False)
        # windows
        for k, y in enumerate(np.arange(-5.6, 5.7, 1.4)):
            x = B2 * .955 * (1 - abs(y / L2) ** 4.2) ** .5
            p.quad((m * (x + .03), y, 1.30), (0, -m, 0), (m * -.10, 0, 1), .95, .55, "darkglass", (0, 0, 1, 1), rgb("#16222c", .10))
        # grab lines and reflecting tape
        p.boxes([[m * B2 - .03, m * B2 + .03, y - .25, y + .25, .0, .10] for y in np.arange(-4.8, 5, 2.4)], "paint", "#dfe6ea", 0)
    # steering house, hooks, propeller, hatch
    p.box(-.85, .85, 3.6, 5.6, 2.2, 3.0, "gloss", "#f47a1c", .18)
    for a, b, c, d in ((.87, 4.6, (0, -1, 0), 1.6), (-.87, 4.6, (0, 1, 0), 1.6)):
        p.quad((a, b, 2.72), c, (0, 0, 1), d, .36, "darkglass", (0, 0, 1, 1), rgb("#16222c"))
    p.quad((0, 5.62, 2.72), (-1, 0, 0), (0, 0, 1), 1.4, .36, "darkglass", (0, 0, 1, 1), rgb("#16222c"))
    p.quad((0, 3.58, 2.72), (1, 0, 0), (0, 0, 1), 1.4, .36, "darkglass", (0, 0, 1, 1), rgb("#16222c"))
    for y in (-5.4, 5.9):
        p.cyl((0, y, 2.0), (0, y, 2.9), .12, "steel", WHITE, 10)
    p.cyl((0, 7.2, -.9), (0, 7.5, -.9), .42, "steel", "#b08a4a", 14)
    return p


def davit():
    """Arm that holds one end of a boat; x towards the sea, from the wall."""
    p = Part()
    q = [(0.2, 0, 0.0), (1.2, 0, .9), (2.6, 0, 1.25), (4.6, 0, 1.2), (5.0, 0, 1.0)]
    p.sweep(spl(q, 14), rrect(-.16, .16, -.22, .22, .05, 2), "paint", "#f3f5f6", up=(0, 0, 1))
    p.box(0, .5, -.4, .4, -2.2, .5, "paint", "#f3f5f6", .05)
    p.cyl((4.55, -.12, .85), (4.55, .12, .85), .3, "paint", "#c9d2d7", 16)
    p.cyl((.55, -.5, -1.2), (.55, .5, -1.2), .35, "paint", "#5d6b73", 16)
    for d in (-.08, .08):
        p.cyl((4.55, d, .8), (4.55, d, -1.2), .02, "steel", "#8a9298", 6)
    return p


def spl(q, n):
    """A smooth line through a few points."""
    q = np.asarray(q, float)
    p = np.vstack([q[:1] * 2 - q[1:2], q, q[-1:] * 2 - q[-2:-1]])
    out = []
    for i in range(1, len(p) - 2):
        a, b, c, d = p[i - 1:i + 3]
        for t in np.arange(0, 1, 1 / max(1, n // (len(q) - 1))):
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    out.append(q[-1])
    return np.array(out)


def boats(parts):
    t = parts["Boats"]
    b, d = boat(), davit()
    at, yaw = [], []
    dv, dy = [], []
    for side in (-1, 1):
        ys = L.BOATS_Y if side > 0 else [-80, -60, -40, -20, 0, 20, 40, 60, 80]
        for i, y in enumerate(ys):
            at.append((side * 24.55, y, 15.9))
            yaw.append(0 if side > 0 else PI)
            for o in (-5.4, 5.9):
                o = o if side > 0 else -o
                dv.append((side * L.X_REC, y + o, 19.0))
                dy.append(0 if side > 0 else PI)
    t.put(b, at, yaw)
    t.put(d, dv, dy)


# ------------------------------------------------------------------ the front, below the bridge
def front_y(x, z):
    """The front of the superstructure: round in plan, leaning back a little."""
    return -139.0 + 9.6 * (abs(x) / 24.0) ** 2.5 + (z - 21.0) * .035


def front(parts):
    t = parts["Fore"]
    rng = np.random.default_rng(4)
    xs = np.linspace(-24.1, 24.1, 49)
    W2 = "#f3f5f6"
    door = 2.5
    # rows of wall between the windows, deck by deck
    zs = [L.Z_PARK + L.DH * k for k in range(7)]
    for k, z in enumerate(zs[:6]):
        z1 = z + L.DH if k < 5 else 36.9
        pts = lambda h: np.array([(x, front_y(x, h), h) for x in xs])
        t.sheet(np.stack([pts(z), pts(z1)]), "plate", W2, flip=True) if k else None      # to the bow
        if k == 0:
            for a, b in ((-24.1, -door), (door, 24.1)):
                q = np.linspace(a, b, 22)
                t.sheet(np.stack([np.array([(x, front_y(x, h), h) for x in q]) for h in (z, z1)]), "plate", W2, flip=True)
            t.box(-door, door, -138.9, -138.5, L.Z_PARK + L.DH, 25.6, "plate", W2, .02)      # also the inside above the door
            t.box(-door - .18, -door, -139.25, -138.5, z, 24.75, "paint", "#2f87c4", .03)
            t.box(door, door + .18, -139.25, -138.5, z, 24.75, "paint", "#2f87c4", .03)
            t.box(-door - .18, door + .18, -139.25, -138.5, 24.75, 24.95, "paint", "#2f87c4", .03)
            atlas.panel(t, "p_brug", (4.4, front_y(4.4, 23) - .05, 23.2), (-1, 0, 0), h=1.5)
            atlas.panel(t, "p_lift", (-4.4, front_y(4.4, 23) - .05, 23.2), (-1, 0, 0), h=1.5)
        # windows follow the curve
        s = np.linspace(-22.2, 22.2, 17)
        for x in s:
            if k == 0 and abs(x) < 6.2:
                continue
            e = .05
            dy = (front_y(x + e, z) - front_y(x - e, z)) / (2 * e)
            r = -unit([1, dy, 0])                        # for someone on the foredeck, who looks to the stern
            n = np.cross([0, 0, 1.0], r)
            zc = z + 1.45
            up = unit(np.array([0, .035, 1.0]) - n * (np.array([0, .035, 1.0]) @ n) * 0)       # the wall leans back
            n = np.cross(up, r)
            p = np.array([x, front_y(x, zc), zc]) + n * .03
            atlas.window(t, p, r, 2.15, 1.75, rng.integers(0, atlas.CABINS), rng.random() < .6, rng, up=up)
            R = np.stack([r, n, up], 1)
            q = Part()
            q.boxes([[-1.2, 1.2, 0, .08, .88, .98], [-1.2, 1.2, 0, .12, -.98, -.88], [-1.2, -1.08, 0, .08, -.9, .9], [1.08, 1.2, 0, .08, -.9, .9]], "paint", "#dde5e9", .015)
            t.put(q, [p - n * .01], R=R)
        # a thin ledge per deck
        if k:
            ledge = np.array([(x, front_y(x, z) - .06, z) for x in xs])
            t.sweep(ledge[::-1], rect(-.1, .12, -.08, .08), "paint", "#e7edef", caps=False)
    # rounded corners between the front and the balconies
    for side in (-1, 1):
        zz = (20.9, 30.0, 36.9, 42.4)
        P = np.array([[(side * 24.1, front_y(24.1, z), z), (side * 24.17, -127.6, z), (side * 24.22, -125.5, z), (side * 24.22, -118.9, z)] for z in zz])
        t.sheet(P, "plate", W2, flip=side > 0)
        for k in range(8):
            z = L.DECKS[k]
            atlas.window(t, (side * 24.235, -122.6, z + 1.35), (0, -side, 0), 3.4, 1.8, rng.integers(0, 4), rng.random() < .8, rng, "hall")


DONE = {"cabins", "boats", "front"}


def make(parts, origins):
    sides(parts)
    boats(parts)
    front(parts)
