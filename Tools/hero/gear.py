"""What stands or rolls beside the people of the town: a pram, a town bicycle, a table with chairs under a parasol, the ice-cream cart, a swing.
Made like the people, so it belongs with them; nothing bends, so in the game they have no row of movement (row -1)."""
import json
import math
import os

import numpy as np

import geo
from geo import NOISE, capsule, ramp, rx, ry, rz, smax, smin
from paint import Mat, dab

STEEL = Mat((0.72, 0.74, 0.76), 0.28, 0.9)
TYRE = Mat((0.055, 0.055, 0.06), 0.85, grain=0.03)
BLACK = Mat((0.07, 0.07, 0.08), 0.6)
WOOD = Mat((0.62, 0.42, 0.24), 0.65, grain=0.10)
A_ = Mat((1, 1, 1), 0.38, 0.0, "A", grain=0.02)
Ac = Mat((1, 1, 1), 0.88, 0.0, "A", grain=0.05)
Bc = Mat((1, 1, 1), 0.88, 0.0, "B", grain=0.05)
WHITE = Mat((0.95, 0.95, 0.93), 0.5, grain=0.02)


def cyl(F, a, b, ra, rb, mat, rnd=0.004, **kw):
    """Flat at both ends, unlike a cap of the field."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = float(np.linalg.norm(b - a))
    d = np.float32((b - a) / L)
    r = max(ra, rb) + 0.01

    def fn(P):
        q = P - np.float32(a)
        h = q @ d
        t = np.clip(h / L, 0, 1)
        return smax(np.sqrt(np.maximum((q * q).sum(1) - h * h, 0)) - ra - (rb - ra) * t, np.abs(h - L / 2) - L / 2, rnd)
    F.add(fn, np.minimum(a, b) - r, np.maximum(a, b) + r, mat, **kw)


def wheel(F, c, r, thick, spokes=9, mat=TYRE, hub=0.018, wide=None):
    R = ry(90)
    F.ring(c, r - thick, thick, mat, R=R, tag="tyre")
    F.ring(c, r - 2.0 * thick, thick * 0.55, STEEL, R=R, tag="rim")
    c = np.asarray(c, float)
    F.cap(c - [hub * 1.3, 0, 0], c + [hub * 1.3, 0, 0], hub, hub, STEEL, tag="hub")
    for i in range(spokes):
        a = 2 * math.pi * i / spokes
        d = np.array([0, math.cos(a), math.sin(a)])
        F.cap(c + d * hub * 0.8, c + d * (r - 2.0 * thick), 0.0044, 0.0044, STEEL, tag="spoke")


def pram(F):
    """Pushed at arm's length: the handle is at y = 0, the child looks at the parent."""
    y0 = -0.52
    for s in (1, -1):
        wheel(F, (s * 0.235, y0 + 0.27, 0.115), 0.115, 0.016, 7)
        wheel(F, (s * 0.215, y0 - 0.33, 0.095), 0.095, 0.015, 6)
        F.tube([(s * 0.215, y0 - 0.33, 0.095), (s * 0.215, y0 - 0.05, 0.42), (s * 0.215, y0 + 0.30, 0.80), (s * 0.205, 0.0, 0.985)], 0.0115, STEEL, tag="frame", k=0.004)
        F.tube([(s * 0.235, y0 + 0.27, 0.115), (s * 0.215, y0 + 0.02, 0.44)], 0.0105, STEEL, tag="frame", k=0.004)
    F.cap((-0.205, 0.0, 0.985), (0.205, 0.0, 0.985), 0.0165, 0.0165, BLACK, tag="grip")
    F.cap((-0.215, y0 - 0.05, 0.42), (0.215, y0 - 0.05, 0.42), 0.010, 0.010, STEEL, tag="axle")
    c = np.array([0, y0 - 0.02, 0.60])

    def cot(P):
        q = P - np.float32(c)
        d = geo.box(q, (0, 0, 0), (0.200, 0.375, 0.135), 0.10)
        inside = geo.box(q, (0, 0, 0.09), (0.182, 0.357, 0.150), 0.09)
        return smax(d, -inside, 0.012)
    F.add(cot, c - [0.23, 0.42, 0.16], c + [0.23, 0.42, 0.18], Ac.but(detail=lambda P, N, o: dab(o, np.abs(P[:, 2] - c[2] - 0.105) < 0.013, (0.95, 0.94, 0.9), region=None)), tag="cot")
    F.add(lambda P: geo.ellipsoid(P, (0, c[1], c[2] + 0.075), (0.170, 0.340, 0.050)) - 0.006 * NOISE.fbm(P * np.float32(14), 2), c - [0.2, 0.36, 0.0], c + [0.2, 0.36, 0.17], Bc, tag="blanket", k=0.004)
    # the hood, on the far side
    h = c + [0, -0.10, 0.10]

    def hood(P):
        q = (P - np.float32(h)) / np.float32((0.215, 0.290, 0.300))
        r = np.sqrt((q * q).sum(1))
        a = np.arctan2(q[:, 2], -q[:, 1])
        ribs = 0.010 * np.abs(np.cos(a * 5))
        d = np.abs((r - 1) * 0.215 + ribs) - 0.0065
        return smax(smax(d, P[:, 1] - h[1] - 0.02, 0.006), h[2] - P[:, 2], 0.006)
    F.add(hood, h - [0.25, 0.33, 0.02], h + [0.25, 0.05, 0.34], Ac, tag="hood")
    F.add(lambda P: geo.sphere(P, np.float32((0, c[1] - 0.20, c[2] + 0.155)), 0.068), (-0.08, c[1] - 0.28, c[2] + 0.07), (0.08, c[1] - 0.12, c[2] + 0.24), Mat((0.93, 0.73, 0.62), 0.6, detail=face((0, c[1] - 0.20, c[2] + 0.155))), tag="baby")
    F.add(lambda P: geo.torus(P, np.array([0, c[1] - 0.225, c[2] + 0.170]), 0.058, 0.021, rx(115)), (-0.1, c[1] - 0.32, c[2] + 0.06), (0.1, c[1] - 0.10, c[2] + 0.27), WHITE.but(rough=0.9), tag="bonnet", k=0.004)
    return 5200


def face(c):
    def det(P, N, o):
        q = P - np.float32(c)
        for s in (1, -1):
            dab(o, (np.hypot(q[:, 0] - s * 0.025, (q[:, 1] - 0.022) * 0.8) < 0.0085) & (q[:, 2] > 0), (0.10, 0.07, 0.06), region=None, rough=0.2)
            dab(o, (np.hypot(q[:, 0] - s * 0.036, q[:, 1] - 0.036) < 0.012) & (q[:, 2] > -0.02), (0.96, 0.60, 0.52), region=None, k=0.7)
        dab(o, (np.abs(np.hypot(q[:, 0], q[:, 1] - 0.028) - 0.018) < 0.0035) & (q[:, 1] > 0.036) & (q[:, 2] > -0.02), (0.72, 0.28, 0.26), region=None)
    return det


def bike(F, k=1.0, saddle=0.86, crank=0.29, bars=(0.165, -0.475, 1.06), wr=0.33):
    """The middle of the pedals is at y = 0; it rides to -y."""
    rear, front = np.array([0, 0.46 * k, wr]), np.array([0, -0.62 * k, wr])
    for c in (rear, front):
        wheel(F, c, wr, 0.018 * k, 14)
    B, S, H = np.array([0, 0, crank]), np.array([0, 0.135 * k, saddle]), np.array([0, -0.40 * k, bars[2] - 0.16 * k])
    st = B + (S - B) * 0.80
    F.cap(B, S - [0, 0, 0.03], 0.0150 * k, 0.0125 * k, A_, tag="tube", k=0.004)
    F.tube([H - [0, 0.012 * k, 0.06 * k], B + [0, -0.20 * k, 0.10 * k], B], 0.0185 * k, A_, tag="tube", k=0.006)
    F.cap(H - [0, 0, 0.02 * k], B + (S - B) * 0.45, 0.0140 * k, 0.0140 * k, A_, tag="tube", k=0.005)
    F.cap(H + [0, 0.02 * k, 0.06 * k], H - [0, 0.035 * k, 0.12 * k], 0.021 * k, 0.021 * k, A_, tag="head", k=0.004)
    for s in (1, -1):
        F.tube([B + [s * 0.030 * k, 0, 0], rear + [s * 0.050 * k, 0, 0]], 0.0090 * k, A_, tag="stay", k=0.004)
        F.tube([st + [s * 0.016 * k, 0, 0], rear + [s * 0.050 * k, 0, 0]], 0.0080 * k, A_, tag="stay", k=0.004)
        F.tube([H - [-s * 0.036 * k, 0.035 * k, 0.12 * k], front + [s * 0.042 * k, 0, 0]], 0.0105 * k, A_, tag="fork", k=0.004)
        g = np.array([s * bars[0], bars[1], bars[2]])
        F.tube([H + [0, 0.0, 0.13 * k], H + [s * 0.08 * k, -0.045 * k, 0.17 * k], g + [s * 0.03 * k, -0.05 * k, 0.0], g + [s * 0.045 * k, 0.09 * k, -0.01 * k]], 0.0105 * k, STEEL, tag="bar", k=0.004)
        F.cap(g + [s * 0.034 * k, -0.02 * k, 0], g + [s * 0.045 * k, 0.095 * k, -0.01 * k], 0.0165 * k, 0.0165 * k, Mat((0.32, 0.20, 0.12), 0.8), tag="grip")
        F.box(B + [s * 0.115 * k, 0, 0.0], (0.042 * k, 0.034 * k, 0.010 * k), 0.004 * k, BLACK, tag="pedal")
        F.cap(B, B + [s * 0.075 * k, 0, 0], 0.009 * k, 0.009 * k, STEEL, tag="axle")
        # the mudguard's stays
        F.cap(rear + [s * 0.028 * k, 0, 0], rear + [s * 0.030 * k, 0.24 * k, 0.24 * k], 0.0044, 0.0044, STEEL, tag="wire")
    for c, a0, a1 in ((rear, 0.12, 2.9), (front, 0.35, 2.5)):
        R = wr + 0.024 * k

        def guard(P, c=c, a0=a0, a1=a1, R=R):
            q = P - np.float32(c)
            a = np.arctan2(q[:, 2], q[:, 1])
            r = np.hypot(q[:, 1], q[:, 2])
            d = np.maximum(np.abs(r - R - 0.006 + 6 * (q[:, 0] / k) ** 2 * k) - 0.0030, np.abs(q[:, 0]) - 0.030 * k)
            return np.maximum(d, np.maximum(a0 - a, a - a1) * R)
        F.add(guard, c - [0.05, R + 0.03, 0.1], c + [0.05, R + 0.03, R + 0.03], A_, tag="guard")
    F.add(lambda P: smin(geo.ellipsoid(P, S + [0, 0.055 * k, 0.0], (0.088 * k, 0.070 * k, 0.034 * k)), geo.ellipsoid(P, S + [0, -0.045 * k, 0.004], (0.034 * k, 0.100 * k, 0.026 * k)), 0.04 * k), S - 0.17 * k, S + 0.17 * k, Mat((0.34, 0.20, 0.11), 0.55, grain=0.05), tag="saddle")
    cyl(F, B - [0.012 * k, 0, 0], B + [-0.026 * k, 0, 0], 0.072 * k, 0.072 * k, BLACK, tag="chainring")
    F.box((B + rear) / 2 + [-0.026 * k, 0, 0.012 * k], (0.012 * k, 0.25 * k, 0.042 * k), 0.012 * k, BLACK, tag="chaincase")
    F.add(lambda P: geo.sphere(P, np.float32(H + [0, -0.065 * k, 0.03 * k]), 0.036 * k), H + [-0.05, -0.12 * k, -0.02], H + [0.05, 0, 0.09], Mat((0.98, 0.97, 0.88), 0.12), tag="lamp")
    # a basket in front, and a carrier behind
    bc = H + np.array([0, -0.185 * k, 0.055 * k])

    def basket(P):
        q = P - np.float32(bc)
        w = 1 + 0.9 * q[:, 2]
        d = np.abs(geo.box(q, (0, 0, 0), np.float32((0.150 * k, 0.110 * k, 0.095 * k)), 0.03 * k) / np.maximum(w, 0.5)) - 0.0055
        d = d - 0.0022 * np.sin(q[:, 2] * 260 / k) * np.sin((q[:, 0] + q[:, 1]) * 170 / k)
        return smax(d, q[:, 2] - 0.088 * k, 0.004)
    F.add(basket, bc - 0.2 * k, bc + 0.2 * k, Mat((0.72, 0.50, 0.28), 0.8, grain=0.08), tag="basket")
    F.box(rear + [0, 0.02 * k, wr + 0.075 * k], (0.052 * k, 0.155 * k, 0.006 * k), 0.003 * k, BLACK, tag="carrier")
    F.add(lambda P: geo.sphere(P, np.float32(rear + [0, 0.37 * k, 0.17 * k]), 0.026 * k), rear + [-0.04, 0.32 * k, 0.12 * k], rear + [0.04, 0.42 * k, 0.22 * k], Mat((0.85, 0.05, 0.05), 0.15), tag="reflector")
    return 8200


def parasol(F, z, r, sides=8, y=0.0, x=0.0):
    def det(P, N, o):
        a = np.arctan2(P[:, 1] - y, P[:, 0] - x)
        k = (np.floor(a / (2 * math.pi / sides) + 0.5).astype(int) % 2) == 1
        dab(o, k, (0.96, 0.95, 0.92), region=None)
    m = Mat((1, 1, 1), 0.86, 0.0, "A", detail=det, grain=0.03)

    def fn(P):
        q = P - np.float32((x, y, z))
        a = np.arctan2(q[:, 1], q[:, 0])
        seg = 2 * math.pi / sides
        b = (a + seg / 2) % seg - seg / 2
        rr = np.hypot(q[:, 0], q[:, 1]) * (np.cos(b) / math.cos(seg / 2) * 0.5 + 0.5)
        top = 0.30 * r * (1 - (rr / r) ** 1.35)
        rim = np.where(rr > r * 0.94, 0, 0)
        d = np.abs(q[:, 2] - top + rim) * 0.9 - 0.0055
        d = smax(d, rr - r, 0.004)
        fl = np.maximum(np.abs(rr - r + 0.004) - 0.0045, np.abs(q[:, 2] + 0.035 + 0.018 * np.cos(a * sides * 3)) - 0.045)
        return np.minimum(d, fl)
    F.add(fn, (x - r - 0.05, y - r - 0.05, z - 0.12), (x + r + 0.05, y + r + 0.05, z + 0.35 * r + 0.05), m, tag="parasol")
    F.cap((x, y, 0.02), (x, y, z + 0.33 * r), 0.018, 0.016, WHITE, tag="pole")
    F.add(lambda P: geo.sphere(P, np.float32((x, y, z + 0.335 * r)), 0.030), (x - .05, y - .05, z + 0.335 * r - .05), (x + .05, y + .05, z + 0.335 * r + .05), A_, tag="knob")


def terrace(F):
    """A round table with two chairs, at y = -0.62 and y = +0.62, their seats 0.42 high."""
    cyl(F, (0, 0, 0.705), (0, 0, 0.722), 0.345, 0.350, WOOD.but(rgb=(0.80, 0.62, 0.40)), tag="top")
    F.cap((0, 0, 0.02), (0, 0, 0.70), 0.026, 0.024, BLACK, tag="leg")
    F.add(lambda P: smax(geo.ellipsoid(P, (0, 0, 0.0), (0.25, 0.25, 0.055)), -P[:, 2], 0.004), (-0.27, -0.27, -0.01), (0.27, 0.27, 0.07), BLACK, tag="foot")
    parasol(F, 2.10, 1.10)
    for s in (1, -1):
        c = np.array([0, s * 0.66, 0.0])
        for x in (-0.19, 0.19):
            F.tube([c + [x, -s * 0.17, 0.0], c + [x, -s * 0.16, 0.405]], 0.0125, STEEL, tag="chairleg")
            F.tube([c + [x, s * 0.24, 0.0], c + [x, s * 0.18, 0.405], c + [x, s * 0.235, 0.80]], 0.0125, STEEL, tag="chairleg")
        F.box(c + [0, 0.005 * s, 0.408], (0.205, 0.195, 0.011), 0.010, Mat((1, 1, 1), 0.6, 0.0, "B", grain=0.04), tag="seat")
        for z in (0.60, 0.70, 0.79):
            y = np.interp(z, [0.405, 0.80], [0.18, 0.235])
            F.box(c + [0, s * y, z], (0.200, 0.009, 0.034), 0.008, Mat((1, 1, 1), 0.6, 0.0, "B", grain=0.04), tag="back")
    # two cups and a glass of lemonade
    for x, y in ((0.12, -0.16), (-0.10, 0.17)):
        cyl(F, (x, y, 0.724), (x, y, 0.730), 0.050, 0.052, WHITE, tag="saucer")
        cyl(F, (x, y, 0.732), (x, y, 0.785), 0.026, 0.034, WHITE, tag="cup")
    cyl(F, (-0.14, -0.10, 0.726), (-0.14, -0.10, 0.83), 0.026, 0.031, Mat((0.98, 0.62, 0.12), 0.12), tag="glass")
    F.cap((-0.14, -0.10, 0.80), (-0.115, -0.125, 0.90), 0.0055, 0.0055, Mat((0.9, 0.15, 0.15), 0.5), tag="straw")
    return 6800


def icecart(F):
    """The ice-cream cart: he who sells stands at y = +0.62, the queue at -y."""
    def side(P, N, o):
        z = P[:, 2]
        dab(o, (np.floor(P[:, 0] / 0.085 + 0.5).astype(int) % 2 == 0) & (z > 0.92) & (z < 1.02), (0.97, 0.60, 0.70), region=None)
        fr = np.abs(N[:, 1]) > 0.6
        for i, (cx, col) in enumerate(((-0.34, (0.98, 0.72, 0.78)), (0.0, (0.99, 0.93, 0.70)), (0.34, (0.62, 0.40, 0.26)))):
            q = np.hypot(P[:, 0] - cx, z - 0.72) - 0.066
            dab(o, fr & (q < 0) & (z > 0.70), col, region=None)
            cone = np.maximum(np.abs(P[:, 0] - cx) - 0.052 * np.clip((z - 0.52) / 0.18, 0, 1), np.maximum(z - 0.70, 0.52 - z))
            dab(o, fr & (cone < 0), (0.86, 0.60, 0.28), region=None)
    F.box((0, 0, 0.68), (0.62, 0.34, 0.34), 0.05, Mat((0.97, 0.96, 0.92), 0.4, detail=side, grain=0.02), tag="box")
    F.box((0, 0, 1.040), (0.66, 0.38, 0.020), 0.016, A_, tag="lid")
    for i, col in enumerate(((0.98, 0.72, 0.78), (0.99, 0.94, 0.74), (0.55, 0.34, 0.22), (0.70, 0.90, 0.72))):
        x = -0.42 + i * 0.28
        cyl(F, (x, 0.05, 1.05), (x, 0.05, 1.085), 0.105, 0.108, STEEL, tag="tub")
        F.add(lambda P, x=x: geo.ellipsoid(P, (x, 0.05, 1.085), (0.096, 0.096, 0.050)) - 0.007 * NOISE.fbm(P * np.float32(22), 2), (x - .12, -.07, 1.04), (x + .12, .17, 1.16), Mat(col, 0.5), tag="ice")
    for s in (1, -1):
        wheel(F, (s * 0.68, 0.10, 0.30), 0.30, 0.020, 12)
        F.cap((s * 0.60, 0.36, 0.86), (s * 0.60, 0.62, 0.92), 0.013, 0.013, STEEL, tag="handle")
    F.cap((-0.60, 0.62, 0.92), (0.60, 0.62, 0.92), 0.016, 0.016, BLACK, tag="handle")
    F.cap((-0.68, 0.10, 0.30), (0.68, 0.10, 0.30), 0.014, 0.014, STEEL, tag="axle")
    F.tube([(0.0, -0.28, 0.34), (0.0, -0.28, 0.0)], 0.020, STEEL, tag="prop")
    parasol(F, 2.20, 1.05, x=0.0, y=0.12)
    # a stack of cones
    for i in range(4):
        F.cap((0.50, -0.20, 1.06 + i * 0.045), (0.50, -0.20, 1.15 + i * 0.045), 0.010, 0.036, Mat((0.86, 0.60, 0.28), 0.8), tag="cones")
    return 7600


def swing(F):
    """A frame with room for one seat; the seat hangs separately (swingseat), its axle 2.05 high."""
    for s in (1, -1):
        for y in (0.75, -0.75):
            F.cap((s * 1.05, y, 0.0), (s * 0.95, 0, 2.08), 0.045, 0.040, A_, tag="leg")
        F.cap((s * 1.01, 0.42, 0.90), (s * 1.01, -0.42, 0.90), 0.030, 0.030, A_, tag="bar")
    F.cap((-1.05, 0, 2.08), (1.05, 0, 2.08), 0.048, 0.048, Mat((1, 1, 1), 0.38, 0.0, "B"), tag="beam")
    return 1800


def swingseat(F):
    """Hangs from the origin."""
    for s in (1, -1):
        F.cap((s * 0.22, 0, 0.0), (s * 0.22, 0, -1.63), 0.0085, 0.0085, STEEL, tag="chain")
    F.box((0, 0, -1.650), (0.245, 0.105, 0.018), 0.014, Mat((1, 1, 1), 0.5, 0.0, "B"), tag="seat")
    return 500


def board(F):
    """A skateboard."""
    def deck(P):
        y = P[:, 1]
        z = 0.095 + 0.055 * ramp(np.abs(y), 0.26, 0.40) ** 1.5
        d = np.maximum(np.abs(P[:, 2] - z) * 0.92 - 0.0065, np.hypot(P[:, 0], np.maximum(np.abs(y) - 0.30, 0)) - 0.100)
        return d
    F.add(deck, (-0.12, -0.42, 0.06), (0.12, 0.42, 0.18), Mat((1, 1, 1), 0.7, 0.0, "A", detail=lambda P, N, o: dab(o, N[:, 2] > 0.4, (0.10, 0.10, 0.11), region=None)), tag="deck")
    for y in (0.24, -0.24):
        F.cap((-0.085, y, 0.058), (0.085, y, 0.058), 0.010, 0.010, STEEL, tag="axle")
        for s in (1, -1):
            cyl(F, (s * 0.066, y, 0.032), (s * 0.102, y, 0.032), 0.032, 0.032, Mat((0.98, 0.85, 0.25), 0.5), tag="wheel")
    return 900


def postbag(F):
    """The bicycle of the post: two big bags at the back wheel (goes with the bike)."""
    for s in (1, -1):
        F.box((s * 0.130, 0.52, 0.52), (0.075, 0.200, 0.170), 0.040, Mat((0.92, 0.35, 0.08), 0.75, grain=0.04, detail=lambda P, N, o: dab(o, np.abs(P[:, 2] - 0.60) < 0.010, (0.95, 0.95, 0.94), region=None)), tag="bag")
    F.box((0, 0.52, 0.722), (0.150, 0.170, 0.014), 0.012, Mat((0.92, 0.35, 0.08), 0.75), tag="flap")
    return 900


def stage(F):
    """The dressing room behind him: he stands at the origin on a round platform and looks at -y. The left half of the picture is under the
    buttons, so what there is to see stands to the right and behind him, and the wall behind the buttons stays quiet."""
    from wear import STAR5, poly
    R, top = 2.75, 2.62
    boards = Mat((0.80, 0.58, 0.36), 0.42, grain=0.10)

    def plank(P, N, o):
        x = P[:, 0] / 0.17
        i = np.floor(x)
        tone = 0.86 + 0.24 * ((np.sin(i * 12.9898) * 43758.5453) % 1.0) + 0.10 * NOISE.fbm(P * np.float32((30, 2.2, 1)), 2)
        gap = np.abs(x - i - 0.5) > 0.485
        y = P[:, 1] / 1.3 + 0.37 * i
        gap |= np.abs(y - np.floor(y) - 0.5) > 0.4975
        o["rgb"] *= tone[:, None]
        o["rgb"][gap] *= 0.45
    F.add(lambda P: np.maximum(np.hypot(P[:, 0], P[:, 1]) - R - 0.06, np.abs(P[:, 2] + 0.095) - 0.035), (-R - .1, -R - .1, -0.15), (R + .1, R + .1, -0.04), boards.but(detail=plank), tag="floor")

    # the round platform: a star on it, a yellow edge
    def disc(P, N, o):
        up = N[:, 2] > 0.6
        r = np.hypot(P[:, 0], P[:, 1])
        dab(o, up & (r < 0.80), (0.14, 0.22, 0.44), region=None, rough=0.55)
        dab(o, up & (r < 0.80) & (r > 0.745), (0.98, 0.78, 0.16), region=None)
        on = up & (r < 0.72)
        if on.any():
            st = poly(P[on, 0] / 0.62, P[on, 1] / 0.62, STAR5) * 0.62
            q = np.zeros(len(P), bool)
            q[np.flatnonzero(on)[st < 0]] = True
            dab(o, q, (0.99, 0.80, 0.18), region=None)
            q[:] = False
            q[np.flatnonzero(on)[np.abs(st - 0.012) < 0.012]] = True
            dab(o, q, (0.97, 0.96, 0.92), region=None)
        side = ~up & (np.abs(P[:, 2] + 0.03) < 0.012)
        dab(o, side, (0.99, 0.80, 0.18), region=None)
    cyl(F, (0, 0, -0.060), (0, 0, -0.012), 0.905, 0.900, Mat((0.95, 0.94, 0.90), 0.5, detail=disc), tag="platform", k=0.004)

    # the wall: blue with small stars, white boards below, a ledge
    def wall(P):
        r = np.hypot(P[:, 0], P[:, 1])
        a = np.arctan2(P[:, 0], P[:, 1])                       # 0 straight behind him
        d = np.maximum(np.abs(r - R - 0.02) - 0.045, np.abs(P[:, 2] - top / 2 + 0.03) - top / 2)
        low = np.maximum(np.maximum(np.abs(r - R + 0.035) - 0.016 + 0.006 * (np.abs(((a * 16) % 1.0) - 0.5) > 0.46), P[:, 2] - 0.80), -0.1 - P[:, 2])
        rail = np.hypot(r - R + 0.055, (P[:, 2] - 0.82) * 1.3) - 0.036
        crown = np.hypot(r - R + 0.03, (P[:, 2] - top) * 1.0) - 0.050
        return np.maximum(np.minimum(np.minimum(d, low), np.minimum(rail, crown)), np.abs(a) * R - 1.93 * R)

    def paper(P, N, o):
        r = np.hypot(P[:, 0], P[:, 1])
        a = np.arctan2(P[:, 0], P[:, 1]) * R
        z = P[:, 2]
        hi = (z > 0.86) & (z < top - 0.05)
        dab(o, hi, (0.17, 0.40, 0.66), region=None, rough=0.8)
        g = np.stack([a / 0.30 + 0.5 * (np.floor(z / 0.26) % 2), z / 0.26], 1)
        q = (g - np.floor(g) - 0.5) * np.float32((0.30, 0.26))
        st = poly(q[:, 0] / 0.040, q[:, 1] / 0.040, STAR5) * 0.040
        dab(o, hi & (st < 0), (0.28, 0.53, 0.78), region=None)
        del r
    F.add(wall, (-R - .1, -1.35, -0.12), (R + .1, R + .1, top + .08), Mat((0.95, 0.93, 0.88), 0.55, detail=paper), tag="wall")

    # a golden curtain on a brass rail, at the right-hand edge
    def curtain(P, a0, a1, w=0.055):
        r = np.hypot(P[:, 0], P[:, 1])
        a = np.arctan2(P[:, 0], P[:, 1])
        t = (a - a0) / (a1 - a0)
        wave = w * np.sin(t * (a1 - a0) * R * 17 + 0.9 * np.sin(P[:, 2] * 2.0 + t * 9)) * (0.55 + 0.45 * np.clip((2.4 - P[:, 2]) / 2.0, 0, 1))
        d = np.abs(r - (R - 0.20) - wave) * 0.55 - 0.012
        return np.maximum(d, np.maximum(np.maximum(a0 - a, a - a1) * R, np.maximum(P[:, 2] - 2.36, -0.045 - P[:, 2])))
    cloth = Mat((0.96, 0.66, 0.14), 0.85, grain=0.06)
    for a0, a1 in ((0.74, 1.30), (-1.62, -1.10)):
        m = cloth
        F.add(lambda P, a0=a0, a1=a1: curtain(P, a0, a1), (-R, -1.0, -0.08), (R, R, 2.40), m, tag="curtain")
    aa = np.linspace(-1.70, 1.42, 40)
    F.tube([(math.sin(a) * (R - 0.20), math.cos(a) * (R - 0.20), 2.385) for a in aa], 0.017, Mat((0.95, 0.72, 0.28), 0.25, 0.9), tag="rail")

    # the big star of lights beside him
    c = np.array([-0.46, 2.54, 1.66])
    n = np.array([c[0], c[1], 0]) / np.hypot(c[0], c[1])
    ex, S = np.array([n[1], -n[0], 0]), 0.42

    def flat(P):
        q = P - np.float32(c)
        return q @ np.float32(ex), q[:, 2], q @ np.float32(n)

    def star(P):
        x, z, y = flat(P)
        d = poly(x / S, z / S, STAR5) * S
        return smax(np.maximum(d - 0.02, np.abs(y) - 0.045), -np.maximum(d + 0.035, y + 0.012), 0.004)

    def face(P, N, o):
        x, z, y = flat(P)
        d = poly(x / S, z / S, STAR5) * S
        dab(o, (d < -0.03), (0.99, 0.82, 0.20), region=None)
    F.add(star, c - 0.55, c + 0.55, Mat((0.86, 0.16, 0.12), 0.35, detail=face), tag="star")
    pts = [np.array((math.sin(i * math.pi / 5) * (1.0 if i % 2 == 0 else 0.45), math.cos(i * math.pi / 5) * (1.0 if i % 2 == 0 else 0.45))) for i in range(10)]
    try:
        pts = [np.array(p) for p in STAR5]
    except TypeError:
        pass
    for i in range(len(pts)):
        for t in (0.0, 0.5):
            p = (pts[i] * (1 - t) + pts[(i + 1) % len(pts)] * t) * S * 0.90
            b = c + ex * p[0] + np.array([0, 0, p[1]]) - n * 0.052
            F.add(lambda P, b=b: geo.sphere(P, np.float32(b), 0.030), b - 0.04, b + 0.04, Mat((1.0, 0.97, 0.80), 0.12), tag="bulb")

    # a rail with clothes behind him, on the right: the buttons are on the left, that side stays quiet
    x0, x1, y0, h = 0.50, 1.62, 1.66, 1.40
    for x in (x0, x1):
        F.tube([(x, y0 + 0.22, -0.02), (x, y0, 0.05), (x, y0, h)], 0.016, STEEL, tag="rack")
        F.tube([(x, y0 - 0.22, -0.02), (x, y0, 0.05)], 0.016, STEEL, tag="rack")
    F.cap((x0, y0, h), (x1, y0, h), 0.016, 0.016, STEEL, tag="rack")
    hues = [(0.86, 0.16, 0.12), (0.96, 0.95, 0.92), (0.16, 0.44, 0.76), (0.98, 0.76, 0.16), (0.20, 0.58, 0.36), (0.12, 0.13, 0.17), (0.95, 0.48, 0.12), (0.52, 0.34, 0.70), (0.30, 0.64, 0.86)]
    for i, col in enumerate(hues):
        x = x0 + 0.13 + i * (x1 - x0 - 0.26) / (len(hues) - 1)
        L = 0.62 + 0.10 * math.sin(i * 2.4)

        def shirt(P, x=x, L=L, i=i):
            q = P - np.float32((x, y0, h - 0.10))
            wv = 0.012 * np.sin(q[:, 1] * 34 + i) * np.clip(-q[:, 2] / 0.3, 0, 1)
            w = 0.215 + 0.03 * np.clip(-q[:, 2], 0, 1)
            d = np.maximum(np.abs(q[:, 0] - wv) - 0.026, np.abs(q[:, 1]) - w)
            d = np.maximum(d, np.maximum(q[:, 2] + 0.9 * np.maximum(np.abs(q[:, 1]) - 0.05, 0) * 0.55, -L - q[:, 2]))
            slv = capsule(P, np.float32((x, y0 - 0.19, h - 0.20)), np.float32((x + 0.01, y0 - 0.275, h - 0.58)), 0.050, 0.042)
            slv2 = capsule(P, np.float32((x, y0 + 0.19, h - 0.20)), np.float32((x - 0.01, y0 + 0.275, h - 0.58)), 0.050, 0.042)
            return smin(d, np.minimum(np.maximum(slv, np.abs(q[:, 0]) - 0.034), np.maximum(slv2, np.abs(q[:, 0]) - 0.034)), 0.03)
        band = (lambda P, N, o, L=L: dab(o, (np.abs(P[:, 2] - h + 0.42) < 0.035), (0.97, 0.96, 0.93), region=None)) if i % 3 == 0 else None
        F.add(shirt, (x - .09, y0 - .36, h - .95), (x + .09, y0 + .36, h - 0.02), Mat(col, 0.88, detail=band, grain=0.06) if band else Mat(col, 0.88, grain=0.06), tag="shirt")
        F.tube([(x, y0, h + 0.022), (x, y0, h - 0.10)], 0.0115, STEEL, tag="hook")
    # a shelf on the wall with hats on it, under the star
    a0, a1 = -0.40, 0.00
    for k, z in enumerate((0.98,)):
        F.add(lambda P, z=z: np.maximum(np.maximum(np.abs(P[:, 2] - z) - 0.016, np.abs(np.hypot(P[:, 0], P[:, 1]) - R + 0.17) - 0.13), np.maximum(a0 - np.arctan2(P[:, 0], P[:, 1]), np.arctan2(P[:, 0], P[:, 1]) - a1) * R),
              (-1.5, 1.2, z - .04), (0.5, R, z + .04), WOOD.but(rgb=(0.86, 0.66, 0.42)), tag="shelf")
    at = lambda a, z, r=R - 0.17: np.array([math.sin(a) * r, math.cos(a) * r, z])  # noqa: E731
    p = at(-0.30, 0.996)
    cap = Mat((0.86, 0.14, 0.12), 0.8, grain=0.04)
    F.add(lambda P: smax(geo.ellipsoid(P, p, (0.125, 0.140, 0.120)), p[2] - P[:, 2], 0.006), p - 0.16, p + 0.16, cap, tag="cap")
    F.add(lambda P: smax(smax(geo.ellipsoid(P, p + np.array([0, -0.14, 0.01]), (0.105, 0.130, 0.020)), p[2] - 0.004 - P[:, 2], 0.004), P[:, 1] - p[1] + 0.06, 0.01), p - [0.14, 0.30, 0.02], p + [0.14, 0.02, 0.06], cap, tag="cap", k=0.008)
    p2 = at(-0.115, 0.996)
    F.add(lambda P: smax(geo.ellipsoid(P, p2, (0.100, 0.110, 0.130)), p2[2] - P[:, 2], 0.006), p2 - 0.16, p2 + 0.16, Mat((0.12, 0.15, 0.20), 0.6), tag="hat")
    F.add(lambda P: np.maximum(np.hypot(P[:, 0] - p2[0], P[:, 1] - p2[1]) - 0.185, np.abs(P[:, 2] - p2[2] - 0.010) - 0.008), p2 - 0.2, p2 + 0.2, Mat((0.12, 0.15, 0.20), 0.6), tag="hat")
    F.add(lambda P: np.maximum(np.abs(geo.ellipsoid(P, p2, (0.103, 0.113, 0.133))) - 0.004, np.abs(P[:, 2] - p2[2] - 0.036) - 0.018), p2 - 0.16, p2 + 0.16, Mat((0.98, 0.76, 0.16), 0.6), tag="hat")
    # shoe boxes under the clothes, a football
    for a, w, hh, col in ((0.44, 0.24, 0.085, (0.98, 0.76, 0.16)), (0.60, 0.25, 0.11, (0.30, 0.66, 0.62)), (0.76, 0.22, 0.075, (0.93, 0.42, 0.30))):
        q = at(a, -0.055 + hh, 2.02)
        F.box(q, (w * 0.72, w * 0.72, hh), 0.010, Mat((col), 0.7, detail=lambda P, N, o, q=q, hh=hh: dab(o, np.abs(P[:, 2] - q[2] - hh * 0.55) < 0.010, (0.97, 0.96, 0.93), region=None)), R=rz(-math.degrees(a)), tag="box")
    b = np.array([0.98, 0.78, 0.052])

    def patches(P, N, o):
        q = (P - np.float32(b)) / 0.113
        g = (1 + 5 ** 0.5) / 2
        V = np.array([(0, s1, s2 * g) for s1 in (1, -1) for s2 in (1, -1)] + [(s1, s2 * g, 0) for s1 in (1, -1) for s2 in (1, -1)] + [(s2 * g, 0, s1) for s1 in (1, -1) for s2 in (1, -1)]) / math.hypot(1, g)
        dab(o, (q @ np.float32(V).T).max(1) > 0.935, (0.07, 0.07, 0.08), region=None)
    F.add(lambda P: geo.sphere(P, np.float32(b), 0.113), b - 0.13, b + 0.13, Mat((0.96, 0.96, 0.94), 0.42, detail=patches), tag="ball")
    return 42000


KIDBIKE = dict(k=0.76, saddle=0.62, crank=0.22, bars=(0.165 * 0.76 + 0.03, -0.330, 0.80), wr=0.24)
GEAR = {
    "pram": (pram, ((.16, .34, .56), (.98, .88, .62)), 0.0048, 1024),
    "bike": (bike, ((.12, .34, .30), (.5, .5, .5)), 0.0047, 1024),
    "bikered": (lambda F: bike(F, **KIDBIKE), ((.86, .16, .12), (.5, .5, .5)), 0.0042, 1024),
    "terrace": (terrace, ((.86, .20, .14), (.20, .46, .42)), 0.0075, 1024),
    "icecart": (icecart, ((.92, .38, .52), (.5, .5, .5)), 0.0070, 1024),
    "swing": (swing, ((.10, .46, .78), (.96, .74, .14)), 0.0120, 512),
    "swingseat": (swingseat, ((.10, .46, .78), (.94, .30, .16)), 0.0060, 256),
    "board": (board, ((.20, .66, .56), (.5, .5, .5)), 0.0034, 512),
    "stage": (stage, ((.5, .5, .5), (.5, .5, .5)), 0.0140, 2048),
    "postbag": (postbag, ((.5, .5, .5), (.5, .5, .5)), 0.0060, 256),
}


def make(n, out, size, lods):
    import asset
    import paint
    import town
    fn, dyes, voxel, px = GEAR[n]
    r, _ = town.rig("man")
    A = asset.Asset("gear_" + n, r, size(px))
    A.dye = [*dyes, (.5,) * 3, (.5,) * 3]
    F = geo.Field()
    F.W = "pelvis"
    tris = fn(F)
    A.sculpt(F, voxel, tris)
    A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=0.016)
    A.build().write(out, (0.4, 0.12) if lods else (), dict(kind="gear", what=n, vary=(1, 0) if n in ("pram", "bike", "bikered", "board", "terrace") else (0, 0), tints=[*dyes, (.5,) * 3, (.5,) * 3], hide=0))
    print(f"HERO gear {n}: {A.tris()} triangles", flush=True)
