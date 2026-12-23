"""The small animals of the garden, as big as horses for a boy of eight centimetres. Metres, x ahead, y to the right, z up; the origin on the ground under the middle."""
import math, sys
from pathlib import Path
import numpy as np
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE.parent / "house"))
from kit import Mesh, lin, shade, mix, rot, spline
TAU = math.tau; INK, WHITE = "#1d1f24", "#ffffff"


def eyes(k, x, y, z, r, look=.25, lid=None):
    """Two big glad eyes."""
    for s in (-1, 1):
        k.ball(x, s * y, z, r * .8, r, r * 1.08, "Gloss", WHITE, 22, 14); k.ball(x + r * .48, s * (y - r * .10), z + r * .05, r * .46, r * .62, r * .70, "Gloss", "#3a2516", 18, 12); k.ball(x + r * .80, s * (y - r * .10), z + r * .06, r * .20, r * .36, r * .42, "Gloss", "#08090b", 14, 10)
        k.ball(x + r * .93, s * (y - r * .10) - r * .16, z + r * .34, r * .10, r * .15, r * .15, "Lamp", WHITE, 10, 8)


def shell(name, side, col, spots, L=.056, W=.047, H=.050, seam=.0012):
    """One wing case, hinged at the front (origin). side -1 left, 1 right."""
    k = Mesh(name); n, m = 15, 22; P = np.zeros((n, m, 3)); N = np.zeros_like(P)
    for i in range(n):
        for j in range(m):
            a = i / (n - 1) * math.pi / 2; b = j / (m - 1) * math.pi; x, y, z = math.cos(b), math.sin(b) * math.sin(a), math.sin(b) * math.cos(a)
            P[i, j] = (L * x - L * .92, side * (W * y + seam), H * z); N[i, j] = (x / L, side * y / W, z / H)
    N /= np.linalg.norm(N, axis=2)[..., None]; C = np.broadcast_to(lin(col), P.shape); k.grid(P, N, P[..., :2], "Gloss", C); k.grid(P - N * .002, -N, P[..., :2], "Satin", np.broadcast_to(lin(shade(col, .45)), P.shape))
    for u, v, r in spots:
        a, b = u * math.pi / 2, v * math.pi; x, y, z = math.cos(b), math.sin(b) * math.sin(a), math.sin(b) * math.cos(a); c = np.array((L * x - L * .92, side * (W * y + seam), H * z)); d = np.array((x / L, side * y / W, z / H)); d /= np.linalg.norm(d); e = np.cross(d, (0, 0, 1.) if abs(d[2]) < .9 else (1., 0, 0)); e /= np.linalg.norm(e); f = np.cross(d, e)
        ring = [(c + (e * math.cos(q) + f * math.sin(q)) * r * h + d * (.0010 - .5 * (r * h) ** 2 / .05 + .0004)) for h in (0., .5, 1.) for q in np.linspace(0, TAU, 17)[:-1]]; ring = np.array(ring).reshape(3, 16, 3); ring = np.concatenate([ring, ring[:, :1]], 1); k.grid(ring, np.broadcast_to(d, ring.shape), ring[..., :2], "Gloss", np.broadcast_to(lin(INK), ring.shape))
    return k


def lieveheer():
    k = Mesh("KleinLieveheer")
    k.ball(-.004, 0, .034, .058, .043, .024, "Satin", INK, 32, 16); k.ball(.050, 0, .040, .024, .034, .023, "Gloss", INK, 28, 16); k.ball(.070, 0, .038, .020, .025, .020, "Gloss", "#2a2c33", 26, 16)
    for s in (-1, 1):
        k.ball(.056, s * .024, .050, .009, .009, .006, "Satin", "#fff7e6", 16, 10); k.tube([(.078, s * .010, .054), (.092, s * .018, .074), (.104, s * .021, .080)], .0016, "Satin", INK, 8, smooth=5); k.ball(.105, s * .021, .081, .0038, mat="Gloss", col="#e8452c", n=12, m=8)
    eyes(k, .080, .0125, .046, .0100); k.tube([(.0885 - abs(y) * .25, y, .0315 - .0040 * math.cos(y / .0095 * 1.5)) for y in np.linspace(-.0095, .0095, 9)], .0010, "Satin", "#f28b82", 6)
    # a little saddle between the wing cases, held by a ribbon
    k.ball(-.012, 0, .0535, .021, .017, .0075, "Leather", "#8a4b22", 24, 12); k.tube([(-.030 + .003 * math.cos(a), .016 * math.sin(a), .0595 + .004 * math.cos(a)) for a in np.linspace(-1.5, 1.5, 11)], .0022, "Leather", "#6e3917", 8); return k


def neushoorn():
    k = Mesh("KleinNeushoorn"); c, d = "#7a3e1d", "#a45a2b"
    k.ball(-.018, 0, .042, .066, .046, .034, "Gloss", c, 36, 20, e=.9); k.ball(.040, 0, .044, .034, .040, .030, "Gloss", d, 30, 18); k.ball(.072, 0, .036, .021, .025, .018, "Gloss", c, 26, 16)
    k.tube([(-.078, 0, .056), (-.03, 0, .0775), (.014, 0, .074)], .0009, "Satin", "#3b1c0c", 6, smooth=6)
    for s in (-1, 1):
        for q in (.35, .62, .85): k.tube([(-.018 + .066 * math.cos(a) * math.cos(q * 1.0) * .98, s * .046 * math.sin(q) * .99, .042 + .034 * math.cos(q) * math.sin(a) * 1.0 + .0008) for a in np.linspace(.5, 2.6, 13)], .0007, "Satin", "#3b1c0c", 5)
        k.tube([(.084, s * .012, .046), (.098, s * .024, .056), (.106, s * .030, .053)], .0015, "Satin", c, 8, smooth=4); k.ball(.107, s * .031, .053, .0040, .0028, .0028, "Gloss", d, 12, 8)
    k.tube([(.082, 0, .046), (.104, 0, .062), (.110, 0, .090), (.098, 0, .114)], .0072, "Gloss", c, 16, r1=.0022, smooth=7)       # the horn
    eyes(k, .079, .0165, .045, .0085)
    k.ball(-.010, 0, .0765, .022, .019, .0075, "Leather", "#c0392b", 24, 12); k.tube([(-.010 + .002, y, .079 - (abs(y) / .046) ** 2 * .040) for y in np.linspace(-.046, .046, 17)], .0024, "Leather", "#8e2a20", 8); return k


def poot():
    """One leg: the hip at the origin, it goes out along +y and down to the ground."""
    k = Mesh("KleinPoot"); k.tube([(0, 0, 0), (.001, .017, .010), (.002, .030, -.012), (.004, .036, -.030)], .0036, "Satin", INK, 10, r1=.0018, smooth=6); k.ball(.007, .037, -.0305, .0052, .0036, .0024, "Satin", INK, 12, 8); return k


def vleugel(side):
    def make():
        k = Mesh("KleinVleugel" + ("L" if side < 0 else "R")); n, m = 9, 5; P = np.zeros((n, m, 3))
        for i in range(n):
            t = i / (n - 1); w = .030 * math.sin(math.pi * min(1., .12 + t * .95)) ** .6
            for j in range(m): P[i, j] = (-t * .036 + (j / (m - 1) - .5) * w * 1.0, side * t * .098, .004 * math.sin(t * 3) + .002 * math.cos((j - 2) * 1.5))
        k.grid(P, np.broadcast_to((0, 0, 1.), P.shape), P[..., :2], "Frost", np.broadcast_to(lin("#e8f4ff"), P.shape)); k.grid(P - (0, 0, .0006), np.broadcast_to((0, 0, -1.), P.shape), P[..., :2], "Frost", np.broadcast_to(lin("#e8f4ff"), P.shape))
        for j in (0, 2, 4): k.tube([tuple(P[i, j]) for i in range(n)], .0007, "Satin", "#9fb3c4", 5, caps=False)
        return k
    return make


STIP = [(.55, .30, .0105), (.62, .60, .0120), (.25, .47, .0085), (.92, .45, .0080), (.35, .77, .0075)]
ALL = dict(Lieveheer=lieveheer, DekL=lambda: shell("KleinDekL", -1, "#e0261b", STIP), DekR=lambda: shell("KleinDekR", 1, "#e0261b", STIP), Neushoorn=neushoorn, Poot=poot, VleugelL=vleugel(-1), VleugelR=vleugel(1))
