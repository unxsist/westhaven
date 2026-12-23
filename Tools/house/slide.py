"""The slide: from his balcony, once around outside the house and into the pool. And the fire pole and lifts as rides."""
import math
import numpy as np
from kit import lin, shade
from plan import *
import shell as S

START = (18.25, 20.); RAD = 3.9; XT = 25.6; XE = XT - RAD; END = (XE, 9.35); ZT = Z1 + .32; ZE = .32
BLUE = "#1583d8"


def line(step=.25):
    pts = [(x, START[1]) for x in np.arange(START[0], XT, step)]
    n = int(RAD * 1.5 * math.pi / step)
    pts += [(XT + RAD * math.sin(a), START[1] + RAD - RAD * math.cos(a)) for a in np.linspace(0, 1.5 * math.pi, n + 1)]
    pts += [(XE, y) for y in np.arange(START[1] + RAD - step, END[1], -step)] + [END]
    p = np.array(pts); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]); u = s / s[-1]
    # gentle start, steady in the middle, nearly flat at the end
    f = np.where(u < .06, u * u / .12, np.where(u < .9, u - .03, .87 + (u - .9) - (u - .9) ** 2 / .2)); f /= f[-1]
    return np.column_stack([p, ZT + (ZE - ZT) * f]), s


def build(P):
    k = P.mesh("Slide"); q, s = line()
    # what he rides: every 1.2 m
    idx = [int(np.argmin(abs(s - t))) for t in np.arange(0, s[-1] - .5, 1.2)] + [len(q) - 1]
    P.glide("glijbaan", [tuple(float(v) for v in q[i]) for i in idx], 7.5, False)
    # bank: the trough leans into the bend
    d = np.gradient(q[:, :2], axis=0); yaw = np.unwrap(np.arctan2(d[:, 1], d[:, 0])); turn = np.gradient(yaw, s); lean = np.convolve(np.pad(turn, 12, mode="edge"), np.ones(25) / 25, "valid") * 1.5
    t = np.gradient(q, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]
    side = np.stack([-t[:, 1], t[:, 0], 0 * t[:, 0]], 1); side /= np.linalg.norm(side, axis=1)[:, None]; up = np.cross(t, side); up *= np.sign(up[:, 2])[:, None]
    c, sn = np.cos(lean)[:, None], np.sin(lean)[:, None]; side, up = side * c - up * sn * -1, up * c + side * sn * -1
    side = side / np.linalg.norm(side, axis=1)[:, None]; up = up / np.linalg.norm(up, axis=1)[:, None]
    R = .78; a0 = math.radians(12)
    ang = np.linspace(-a0, math.pi + a0, 25)
    # inside: half a tube; he sits 5 cm above its lowest line
    def surf(r, sign, col, mat="Gloss"):
        off = np.stack([-r * np.cos(ang), R - .05 - r * np.sin(ang)], 1)
        Pn = q[:, None] + side[:, None] * off[None, :, :1] + up[:, None] * off[None, :, 1:]
        Nn = (side[:, None] * np.cos(ang)[None, :, None] + up[:, None] * np.sin(ang)[None, :, None]) * sign
        UV = np.stack([np.repeat(s[:, None], len(ang), 1), np.repeat(ang[None] * r, len(q), 0)], -1)
        col = np.asarray(lin(col)); C = np.broadcast_to(col, Pn.shape).copy()
        return Pn, Nn, UV, C
    Pn, Nn, UV, C = surf(R, 1., BLUE); st = (np.abs(np.degrees(ang) - 90) < 9)
    C[:, st] = lin("#7fd0ff"); k.grid(Pn, Nn, UV, "Gloss", C)
    Po, No, UVo, Co = surf(R + .05, -1., "#f4f6f7"); k.grid(Po, No, UVo, "Gloss", Co)
    for e in (0, -1):                                   # rolled rims with a line of light under them
        rim = (Pn[:, e] + Po[:, e]) / 2; k.tube(rim, .055, "Gloss", "#f4f6f7", 14); out = (Po[:, e] - Pn[:, e]); out /= np.linalg.norm(out, axis=1)[:, None]
        k.tube(rim + out * .05 - up * .05, .014, "Neon", (.25, .75, 1.), 8)
    for e in (0, -1):                                   # the open ends of the shell
        for j in range(len(ang) - 1):
            k._push("Gloss", [Pn[e, j], Pn[e, j + 1], Po[e, j + 1], Po[e, j]], np.broadcast_to(t[e] * (-1 if e == 0 else 1), (4, 3)), np.zeros((4, 2)), lin("#f4f6f7"), [(0, 1, 2, 3)], None)
    # flanges every 2.4 m
    for i in range(0, len(q), 10):
        a2 = np.linspace(-a0, math.pi + a0, 19); r = R + .07; off = np.stack([-r * np.cos(a2), R - .05 - r * np.sin(a2)], 1)
        k.tube(q[i] + side[i] * off[:, :1] + up[i] * off[:, 1:], .028, "Gloss", "#dfe4e7", 8)
    # arches over the first bend: a see-through tunnel with rings of light
    i0, i1 = [int(np.argmin(abs(s - v))) for v in (10., 21.)]
    a3 = np.linspace(math.pi + a0, math.tau - a0, 17); r = R + .01
    off = np.stack([-r * np.cos(a3), R - .05 - r * np.sin(a3)], 1); Pt = q[i0:i1, None] + side[i0:i1, None] * off[None, :, :1] + up[i0:i1, None] * off[None, :, 1:]
    Nt = -(side[i0:i1, None] * np.cos(a3)[None, :, None] + up[i0:i1, None] * np.sin(a3)[None, :, None])
    P.mesh("Glass").grid(Pt, Nt, np.zeros(Pt.shape[:2] + (2,)), "BlueGlass", lin("#ffffff"))
    cols = ((1., .25, .2), (1., .55, .1), (1., .85, .2), (.3, .9, .35), (.2, .65, 1.), (.6, .35, 1.))
    for j, i in enumerate(range(i0, i1 + 1, 8)):
        i = min(i, len(q) - 1); rr = R + .03; of = np.stack([-rr * np.cos(a3), R - .05 - rr * np.sin(a3)], 1)
        k.tube(q[i] + side[i] * of[:, :1] + up[i] * of[:, 1:], .035, "Neon", cols[j % 6], 8)
    # the start: a portal on the balcony
    k.box(17.95, 18.6, 18.9, 21.1, Z1 - .02, Z1 + .1, "Gloss", "#f4f6f7", .03)
    for y in (18.92, 21.08):
        k.box(17.9, 18.5, y - .07, y + .07, Z1, Z1 + 2.5, "Gloss", BLUE, .04); P.slab(17.9, 18.5, y - .08, y + .08, Z1, Z1 + 2.5, "slide portal")
    k.box(17.9, 18.5, 18.85, 21.15, Z1 + 2.42, Z1 + 2.72, "Gloss", BLUE, .05)
    k.box(17.88, 17.9, 19.1, 20.9, Z1 + 2.5, Z1 + 2.64, "Neon", (1., .8, .2), .004)
    for y in (19.02, 20.98):
        k.box(17.885, 17.9, y - .02, y + .02, Z1 + .2, Z1 + 2.4, "Neon", (.25, .75, 1.), .004)
    # pillars
    for v in (4.5, 10.5, 15., 20.5, 25.6, 33.):
        i = int(np.argmin(abs(s - v))); x, y, z = q[i]; n = side[i]; foot = np.array([x, y]) ; zt = z - .11
        if v == 33.:
            k.box(x - .5, x + .5, y - .06, y + .06, 0., zt - .02, "Gloss", "#f4f6f7", .03)
        else:
            k.cyl(x, y, -.1, zt, .1, "Gloss", "#f4f6f7", 24); k.cyl(x, y, 0., .05, .24, "Metal", "#8a8f93", 28)
            if y > 12:
                P.slab(x - .12, x + .12, y - .12, y + .12, 0, min(3., zt), "pillar")
    i = int(np.argmin(abs(s - 29.))); P.slab(XE - .85, XE + .85, 10.5, 17.2, 0., 1.0, "slide end")
    P.lamp(25.6, 24., 3., 9., 50., (.5, .8, 1.)); P.nook("glijbaan", 17.3, 20., Z1, 0., 1.6)
