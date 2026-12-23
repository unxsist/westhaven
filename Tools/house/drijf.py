"""Blow-up animals for his swimming pool and the one on his ship (IslandDrijfShow.cpp): duck, flamingo, doughnut, crocodile, unicorn.
Origin on the water line, they look along +x; he sits .30 above it. Radii as in IslandDrijf.h."""
import math
import numpy as np
from kit import lin, shade, spline
from plan import *

PI = math.pi
WHITE, PINK = "#fbf8f2", "#ff6fa3"


def ring(k, R, r, top, low, z=.10, n=44, m=20, wave=None, sx=1., sy=1.):
    """A swimming ring; `top` and `low` its two colours, `wave` lets the upper one drip."""
    a, b = np.linspace(0, math.tau, n + 1), np.linspace(0, math.tau, m + 1); A, B = np.meshgrid(a, b, indexing="ij"); q = 1 + .012 * np.cos(B * 1) * np.cos(A * 14)       # the folds of a thing full of air
    P = np.stack([(R + r * q * np.cos(B)) * np.cos(A) * sx, (R + r * q * np.cos(B)) * np.sin(A) * sy, z + r * .92 * np.sin(B)], -1); N = np.stack([np.cos(B) * np.cos(A) / sx, np.cos(B) * np.sin(A) / sy, np.sin(B)], -1); N /= np.linalg.norm(N, axis=-1)[..., None]
    edge = (wave(A) if wave else 0.); t = np.clip((np.sin(B) - edge) / .10 + .5, 0, 1)[..., None]
    k.grid(P, N, np.zeros(P.shape[:2] + (2,)), "Gloss", np.array(lin(low)) * (1 - t) + np.array(lin(top)) * t)


def eye(k, x, y, z, s, r=.05, lash=False):
    k.ball(x, y, z, r, r * .55, r * 1.12, mat="Gloss", col="#ffffff", n=18, m=10); k.ball(x + r * .22, y + s * r * .34, z, r * .62, r * .42, r * .74, mat="Gloss", col="#15181c", n=16, m=9); k.ball(x + r * .45, y + s * r * .70, z + r * .28, r * .20, mat="Neon", col="#ffffff", n=8, m=6)
    if lash:
        for q in (-.5, 0., .5): k.rod((x + q * r, y + s * r * .3, z + r * .95), (x + q * r * 1.9, y + s * r * .9, z + r * 1.6), .005, "Plain", "#15181c", 6)


def handles(k, x, col):
    for s in (-1, 1):
        k.tube(spline([(x - .10, s * .50, .31), (x - .08, s * .52, .39), (x + .08, s * .52, .39), (x + .10, s * .50, .31)], 5), .016, "Gloss", col, 9)


def tail(k, col, n=4, x=-.70):
    for i in range(n):
        a = (i - (n - 1) / 2) * .42; k.ball(x - .05, a * .26, .36 + .05 * math.cos(a * 2), .16, .055, .085, mat="Gloss", col=col if i % 2 else shade(col, 1.12), n=16, m=9, yaw=PI + a, pitch=.55)


def eend(k):
    Y = "#ffcc1f"; ring(k, .52, .25, Y, "#ffd955"); handles(k, .06, WHITE); tail(k, Y, 3)
    k.tube(spline([(.50, 0, .20), (.58, 0, .42), (.62, 0, .56)], 6), .17, "Gloss", Y, 22); k.ball(.66, 0, .74, .245, .235, .235, mat="Gloss", col=Y, n=30, m=18)
    k.ball(.90, 0, .70, .15, .125, .035, mat="Gloss", col="#ff7a1a", n=22, m=10, pitch=.08); k.ball(.88, 0, .655, .11, .095, .028, mat="Gloss", col="#e8590c", n=20, m=9, pitch=-.12)
    for s in (-1, 1):
        eye(k, .80, s * .135, .83, s, .052); k.ball(-.02, s * .70, .30, .27, .055, .13, mat="Gloss", col="#ffb70f", n=22, m=10, pitch=.18, yaw=-s * .12); k.ball(.82, s * .185, .72, .035, .02, .028, mat="Gloss", col="#ff9d6b", n=12, m=7)
    k.ball(.62, 0, .985, .05, .03, .07, mat="Gloss", col=Y, n=12, m=8, pitch=.5); k.ball(.57, 0, .975, .045, .026, .06, mat="Gloss", col=Y, n=12, m=8, pitch=1.)


def flamingo(k):
    ring(k, .52, .25, "#ff7fb0", "#ff9cc2"); handles(k, .04, WHITE); tail(k, "#ff5c98", 5)
    p = spline([(.54, 0, .22), (.80, 0, .46), (.80, 0, .78), (.60, 0, 1.00), (.62, 0, 1.25), (.80, 0, 1.33)], 9); k.tube(p, [.15 - .07 * min(1., i / (len(p) * .7)) for i in range(len(p))], "Gloss", "#ff7fb0", 20)
    k.ball(.84, 0, 1.33, .135, .115, .115, mat="Gloss", col="#ff7fb0", n=24, m=14)
    q = spline([(.94, 0, 1.32), (1.05, 0, 1.28), (1.10, 0, 1.18), (1.08, 0, 1.10)], 5); k.tube(q, [.066 - .045 * i / (len(q) - 1) for i in range(len(q))], "Gloss", WHITE, 14); k.ball(1.092, 0, 1.135, .036, .034, .065, mat="Gloss", col="#1a1c20", n=14, m=9)
    for s in (-1, 1):
        eye(k, .885, s * .085, 1.375, s, .036, True); k.ball(-.04, s * .70, .31, .30, .055, .14, mat="Gloss", col="#ff5c98", n=22, m=10, pitch=.2, yaw=-s * .12); k.ball(-.10, s * .725, .34, .20, .05, .09, mat="Gloss", col="#ffb3d0", n=18, m=9, pitch=.25, yaw=-s * .12)


def donut(k):
    g = np.random.default_rng(5); ring(k, .47, .27, "#ff86b8", "#e2a35c", wave=lambda A: -.02 + .22 * np.sin(A * 5) + .13 * np.sin(A * 8 + 1.) + .08 * np.sin(A * 13 + 2.))
    for i in range(86):                                                          # sprinkles
        a, b = g.uniform(0, math.tau), g.uniform(.42, PI - .42); r = .272; c = ("#ffffff", "#ffd23a", "#39c0ff", "#7be05a", "#ff4d4d", "#a36bff")[i % 6]
        n = np.array([math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b) * .92]); p = np.array([.47 * math.cos(a), .47 * math.sin(a), .10]) + n * r; u = np.cross(n, g.normal(size=3)); u /= np.linalg.norm(u); k.rod(tuple(p - u * .026), tuple(p + u * .026), .0105, "Gloss", c, 7)
    # one bite is out of it: teeth marks in the frosting on its nose
    for i in range(4): k.ball(.70 + .012 * (i % 2), (i - 1.5) * .085, .20, .055, .05, .10, mat="Gloss", col="#f3cf92", n=14, m=8)
    for s in (-1, 1): eye(k, .60, s * .17, .39, s * .4, .062)
    handles(k, -.06, WHITE)


def krokodil(k):
    G, B = "#46b648", "#c9e86a"; P = [(-1.12, 0, .16), (-.90, 0, .12), (-.55, 0, .11), (0, 0, .11), (.42, 0, .13), (.66, 0, .17)]; p = spline(P, 8); n = len(p); w = [float(np.interp(i / (n - 1), (0, .14, .34, .66, .88, 1.), (.045, .13, .27, .30, .24, .20))) for i in range(n)]
    k.tube(p, w, "Gloss", G, 26); k.ball(-.02, 0, .055, .74, .27, .20, mat="Gloss", col=B, n=30, m=14)
    k.ball(.70, 0, .27, .27, .23, .18, mat="Gloss", col=G, n=28, m=16); k.ball(1.00, 0, .285, .30, .165, .085, mat="Gloss", col=G, n=26, m=14, pitch=.05); k.ball(.98, 0, .165, .27, .150, .055, mat="Gloss", col=B, n=26, m=12, pitch=-.08)
    k.ball(.93, 0, .225, .27, .135, .03, mat="Plain", col="#b8323a", n=22, m=8)
    for s in (-1, 1):
        k.ball(.70, s * .115, .44, .085, .075, .085, mat="Gloss", col=G, n=18, m=11); eye(k, .755, s * .125, .455, s * .5, .055); k.ball(1.22, s * .06, .355, .034, .03, .024, mat="Gloss", col=shade(G, .8), n=12, m=7)
        for i in range(6): k.cyl(.80 + i * .078, s * (.158 - .012 * i), .185, .235, .004, "Gloss", "#ffffff", 9, 0, r1=.017)
        for x in (.36, -.46): k.ball(x, s * .37, .08, .17, .15, .065, mat="Gloss", col=shade(G, .92), n=18, m=10, yaw=s * .7)
    for i in range(9):
        x = -.98 + i * .185; z = float(np.interp(x, [q[0] for q in p], [q[2] + w[j] for j, q in enumerate(p)]))
        if abs(x - .02) > .21: k.cyl(x, 0, z - .02, z + .085, .055, "Gloss", "#2f8f3a", 12, 0, r1=.012)
    handles(k, .20, "#ffd23a")


def eenhoorn(k):
    ring(k, .52, .25, WHITE, "#ffd9ea"); handles(k, .02, "#ffd23a"); C = ("#ff4d5e", "#ff9d2b", "#ffd83a", "#4fc75a", "#36a6f2", "#9a5cf0")
    p = spline([(.50, 0, .20), (.62, 0, .50), (.62, 0, .80), (.68, 0, 1.00)], 8); k.tube(p, [.185 - .055 * i / (len(p) - 1) for i in range(len(p))], "Gloss", WHITE, 22)
    k.ball(.76, 0, 1.06, .20, .145, .150, mat="Gloss", col=WHITE, n=26, m=15, pitch=-.35); k.ball(.94, 0, .97, .125, .105, .10, mat="Gloss", col="#ffc6dd", n=22, m=13, pitch=-.35)
    for i in range(7): k.cyl(.74 + i * .020, 0, 1.18 + i * .042, 1.224 + i * .042, .044 - i * .0058, "Metal", "#ffc83a", 16, .004, r1=.040 - i * .0058)
    for s in (-1, 1):
        eye(k, .845, s * .118, 1.10, s, .044, True); k.ball(.64, s * .085, 1.215, .035, .022, .075, mat="Gloss", col="#ffc6dd", n=12, m=8, roll=-s * .3); k.ball(1.035, s * .045, .985, .012, mat="Plain", col="#c4557f", n=8, m=6)
    for i in range(11):                                                          # mane and tail in the colours of the rainbow
        t = i / 10; x, z = .60 - .15 * math.sin(t * 2.4) - .05, 1.22 - .86 * t; s = 1 if i % 2 else -1; k.ball(x - .03, s * .045, z, .10, .075, .085, mat="Gloss", col=C[i % 6], n=16, m=10)
    for i, c in enumerate(C):
        a = (i - 2.5) * .16; q = spline([(-.70, a * .3, .22), (-.90, a * .7, .42), (-1.05, a * 1.1, .30), (-1.10, a * 1.4, .12)], 5); k.tube(q, [.006 + .05 * math.sin(PI * (.32 + .68 * u / (len(q) - 1))) for u in range(len(q))], "Gloss", c, 10)


def build(P):
    for i, make in enumerate((eend, flamingo, donut, krokodil, eenhoorn)):
        make(P.part("Drijf%d" % i))
