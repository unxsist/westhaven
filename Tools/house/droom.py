"""Good night (IslandSlaapShow.cpp): the blanket that lies over him, and what he dreams.
The blanket: he lies with his middle on its origin, his head towards -x, the bed below z 0. The cloud: seen from +x, its hole (1.24 by .62) about the origin; the game
hangs his own photographs in it. Three small balls of cloud lead from it to his head."""
import math
import numpy as np
from kit import lin, mix, shade
from plan import *

PI = math.pi
NIGHT, STAR, HEM = "#2b4fa8", "#ffd84a", "#f7f3ea"


def smooth(a, b, v):
    k = np.clip((v - a) / (b - a), 0, 1); return k * k * (3 - 2 * k)


def over(x, y):
    """How high the blanket lies: over his belly, his legs, and his toes that stand up."""
    ridge = np.interp(x, [-.34, -.20, -.05, .10, .28, .45, .56, .625, .68, .76, .84], [.205, .215, .205, .185, .160, .150, .175, .225, .205, .06, .0])
    half = np.interp(x, [-.34, -.05, .15, .5, .62, .8], [.250, .235, .190, .165, .155, .13])
    a = np.abs(y); dome = np.clip(1 - np.clip(a / half, 0, 1) ** 2.6, 0, 1) ** .55; skirt = np.exp(-np.clip(a - half * .86, 0, None) / .055) * .40
    two = 1 - .13 * np.exp(-(y / .035) ** 2) * smooth(.12, .3, x) * (1 - smooth(.6, .7, x))              # between his legs
    folds = .006 * np.sin(x * 19 + y * 9) * np.cos(y * 23 - x * 6) + .004 * np.sin(y * 41 + x * 13)
    return .022 + ridge * np.maximum(dome * two, skirt) + folds * (1 - .55 * dome)


def sheet(k, x0, x1, w, lift, paint, n=112, m=112, drop=.05):
    """A cloth over that, with a round edge that goes down to the bed on all sides."""
    e = np.array([0, .30, .62, .86, 1.])
    xs = np.concatenate([np.full(5, x0), np.linspace(x0, x1, n)[1:-1], np.full(5, x1)]); ys = np.concatenate([np.full(5, -w / 2), np.linspace(-w / 2, w / 2, m)[1:-1], np.full(5, w / 2)])
    ex = np.concatenate([1 - e, np.zeros(n - 2), e]); ey = np.concatenate([1 - e, np.zeros(m - 2), e]); X, Y = np.meshgrid(xs, ys, indexing="ij"); D = np.maximum(ex[:, None], ey[None, :])
    Z = (over(X, Y) + lift) * np.where(D > 0, np.sqrt(np.clip(1 - D ** 2, 0, 1)), 1.) - .004 * D
    sx = np.concatenate([-(1 - e), np.zeros(n - 2), e])[:, None]; sy = np.concatenate([-(1 - e), np.zeros(m - 2), e])[None, :]
    out = .016 * np.sin(np.clip(D, 0, 1) * PI / 2); X = X + np.sign(sx) * (np.abs(sx) > 0) * out; Y = Y + np.sign(sy) * (np.abs(sy) > 0) * out
    P = np.stack([X, Y, Z], -1); N = np.cross(np.gradient(P, axis=0), np.gradient(P, axis=1)); L = np.linalg.norm(N, axis=-1, keepdims=True); N = np.where(L < 1e-9, (0, 0, 1.), N / np.maximum(L, 1e-9)); N = np.where(N[..., 2:] < 0, -N, N)
    k.grid(P, N, np.stack([X, Y], -1), "Fabric", paint(X, Y))


def starry(X, Y):
    """Night blue with yellow stars and little dots, in the colour of the cloth itself."""
    C = np.broadcast_to(np.asarray(lin(NIGHT), float), X.shape + (3,)).copy(); g = np.random.default_rng(11); gold = np.asarray(lin(STAR), float); pale = np.asarray(lin("#9fc4ff"), float); spots = []
    for _ in range(900):
        x, y = g.uniform(-.12, .82), g.uniform(-.46, .46)
        if all(math.hypot(x - a, y - b) > .155 for a, b in spots):
            spots.append((x, y))
    for i, (x, y) in enumerate(spots):
        r = np.hypot(X - x, Y - y); a = np.arctan2(Y - y, X - x) + i * 1.3
        R = (.046 if i % 3 else .060) * (.70 + .30 * np.cos(5 * a)) if i % 4 != 3 else np.full(X.shape, .014)
        f = 1 - smooth(-.0045, .0045, r - R); C += f[..., None] * ((gold if i % 4 != 3 else pale) - C)
    return C


def blanket(k):
    sheet(k, -.20, .84, .98, .0, starry, 150, 140)
    sheet(k, -.335, -.165, 1.00, .014, lambda X, Y: np.broadcast_to(np.asarray(lin(HEM), float), X.shape + (3,)), 26, 110)


def cloud(k):
    def puff(y, z, r, x=0., col="#ffffff", flat=.55):
        k.ball(x, y, z, r * flat, r, r * .90, "Plush", col, 44, 26)
    # the big ones first, a heap on top and a flatter floor below; the little ones close the hole all round
    for y, z, r, x in ((-.60, .36, .27, 0.), (-.23, .50, .33, -.02), (.21, .55, .37, 0.), (.60, .40, .29, -.03), (-.84, .10, .24, -.02), (.87, .14, .26, 0.), (-.82, -.18, .23, .01), (.84, -.16, .24, -.02),
                       (-.56, -.42, .22, 0.), (-.24, -.47, .20, -.03), (.08, -.46, .23, .01), (.38, -.47, .20, -.02), (.62, -.40, .23, .01), (-1.02, -.06, .17, -.05), (1.06, -.04, .18, -.05), (.02, .82, .20, -.05), (.44, .74, .20, -.06), (-.46, .66, .19, -.06)):
        puff(y, z, r, x)
    for y, z, r in ((-.44, .345, .12), (-.04, .37, .13), (.42, .36, .12), (-.665, -.02, .115), (.67, 0., .12), (-.40, -.36, .11), (.23, -.355, .11), (.50, -.355, .11), (-.10, -.37, .115), (-.62, .20, .11), (.64, .22, .11), (-.62, -.24, .11), (.63, -.22, .11)):
        puff(y, z, r, .045, "#f6f9ff", .7)
    for y, z, r in ((-.42, .10, .5), (.40, .12, .5)): k.ball(-.13, y, z, .05, r, r * .8, "Plush", "#dfe8ff", 40, 16)        # its back, behind the picture


def build(P):
    blanket(P.part("Deken")); cloud(P.part("Droomwolk")); k = P.part("Droombel")
    for x, y, z, r in ((0, 0, 0, .10), (.02, .075, .02, .07), (.0, -.075, .01, .072), (0, .02, .07, .065)): k.ball(x, y, z, r * .8, r, r * .9, "Plush", "#ffffff", 22, 14)
    P.part("Droombeeld").picture(1., 1., "Screen", (0, 0, 1, 1), 0.)
