"""The supporters in the stands: seated children, mothers, fathers and grandfathers of a few hundred triangles that he may look in the face from the big drum.
The material M_StadionFan dresses, seats and moves them (Tools/StadionBouw.py); `houding` here does the same sums, so that one can look at every movement in Blender."""
import math
import numpy as np
from basis import *

HEAD, RH = (0., -.01, 1.15), .135


def _op(x, z, more=.0):
    """On the face: how far forward it lies at x, z."""
    return HEAD[1] - math.sqrt(max((RH + more) ** 2 - x * x - (z - HEAD[2]) ** 2, 1e-6))


def fan(kind):
    """Looks along -y, sits. Red: which part (0 skin, .2 hair, .4 shirt, .6 trousers, .8 scarf or cap, .9 dark, .95 mouth, 1 white). Green: 1 where it rises when standing up.
    Blue: 1 on an arm. UV on arms: (how far under the shoulder in metres, -1 or 1 for the side; the engine turns the second into 1 - v)."""
    p = Part()

    def bit(q, part, rise=1., arm=None):
        q.pack()
        for l in q.mats.values():
            for P, T, N, U, C in l:
                U2 = P[T][..., [0, 2]] if arm is None else np.stack([.93 - P[T][..., 2], np.full((len(T), 3), float(arm))], 2)
                r = rise(P[T]) if callable(rise) else np.full((len(T), 3), rise)
                p.add("fan", P, T, N, U2, np.stack([np.full_like(r, part), r, np.full_like(r, 0. if arm is None else 1.), np.ones_like(r)], 2))
    W = WHITE
    bit(Part().lathe([(.09, .42), (.165, .46), (.185, .56), (.187, .70), (.172, .88), (.12, .965), (.05, 1.0)], "fan", W, 14, hard=70, squash=.74), .4)
    bit(Part().cyl((0, 0, .96), (0, 0, 1.06), .055, "fan", W, 9, caps=False), 0.)
    bit(Part().ball(HEAD, RH, "fan", W, 16, 11), 0.)
    for s in (-1, 1):
        bit(Part().ball((s * .134, .0, 1.145), .030, "fan", W, 6, 5), 0.)                              # ears
    bit(Part().ball((0, _op(0, 1.135) - .004, 1.135), .020, "fan", W, 6, 5), 0.)                          # nose
    if kind == 0:                                                                                        # short hair
        bit(Part().lathe([(.138, 1.165), (.150, 1.19), (.146, 1.24), (.105, 1.292), (.05, 1.312), (.001, 1.316)], "fan", W, 16, (0, .012, 0), hard=80), .2)
        bit(Part().ball((.03, -.105, 1.262), .045, "fan", W, 8, 6), .2)
    elif kind == 1:                                                                                      # long hair, open at the face
        bit(Part().lathe([(.150, .99), (.162, 1.05), (.158, 1.18), (.142, 1.25), (.10, 1.30), (.05, 1.322), (.001, 1.327)], "fan", W, 18, (0, .020, 0), hard=80, turn=(PI * -.17, PI * 1.17)), .2)
        bit(Part().lathe([(.142, 1.21), (.140, 1.25), (.10, 1.30), (.001, 1.322)], "fan", W, 16, (0, .008, 0), hard=80), .2)
    else:                                                                                                # a woollen hat with a ball on it
        bit(Part().lathe([(.140, 1.194), (.154, 1.199), (.154, 1.240), (.143, 1.244), (.130, 1.275), (.085, 1.325), (.001, 1.352)], "fan", W, 14, (0, .008, 0), hard=60), .8)
        bit(Part().ball((0, .008, 1.372), .042, "fan", W, 8, 6), 1.)
    for s in (-1, 1):                                                                                    # eyes with a light in them, brows
        bit(Part().ball((s * .048, _op(.048, 1.170) + .006, 1.170), .0185, "fan", W, 8, 6), .9)
        bit(Part().ball((s * .048 - .005, _op(.048, 1.177) - .0125, 1.177), .0055, "fan", W, 4, 3), 1.)
        if kind != 1:
            bit(Part().pipe(np.array([(s * x, _op(x, z, .003), z) for x, z in ((.028, 1.203), (.048, 1.210), (.068, 1.203))]), .0055, "fan", W, 4), .2)
    if kind == 0:                                                                                        # he smiles; the others laugh out loud
        t = np.linspace(-1, 1, 7)
        bit(Part().pipe(np.array([(.050 * k, _op(.050 * k, 1.082 + .026 * k * k, .001), 1.082 + .026 * k * k) for k in t]), .0062, "fan", W, 6), .95)
    else:
        w = .046 if kind == 1 else .052
        d = .040 if kind == 1 else .050
        t = np.linspace(-1, 1, 9)
        for part, lo, hi, out in ((.95, lambda k: 1.104 - d * math.sqrt(max(1 - k * k, 0)), lambda k: 1.106, .0025), (1., lambda k: 1.094, lambda k: 1.104, .0045)):
            q = Part()
            for i in range(len(t) - 1):
                a, b = t[i], t[i + 1]
                if part == 1. and max(abs(a), abs(b)) > .8:
                    continue
                c = [(w * a, lo(a)), (w * b, lo(b)), (w * b, hi(b)), (w * a, hi(a))]
                m = [np.array((x, _op(x, z, out), z)) for x, z in c]
                P = np.array(m)
                n = np.cross(P[1] - P[0], P[2] - P[0]) if i else np.cross(P[1] - P[2], P[3] - P[2])
                n = n / max(np.linalg.norm(n), 1e-9)
                T = np.array([(0, 1, 2), (0, 2, 3)])
                if n[1] > 0:
                    n, T = -n, T[:, ::-1]
                q.add("fan", P, T, np.broadcast_to(n, (2, 3, 3)).copy(), np.zeros((2, 3, 2)), np.ones((2, 3, 4)))
            bit(q, part)
    for s in (-1, 1):
        bit(Part().box(s * .085 - .066, s * .085 + .066, -.42, .06, .42, .555, "fan", W, .030), .6, lambda q: np.clip((q[..., 1] + .42) / .42, 0, 1))
        bit(Part().box(s * .085 - .056, s * .085 + .056, -.455, -.335, .04, .50, "fan", W, .025), .6, 0.)
        bit(Part().box(s * .085 - .06, s * .085 + .06, -.565, -.33, .0, .078, "fan", W, .028), 1., 0.)
        # an arm that hangs: a sleeve, a hand with a thumb; the shader turns it round the shoulder
        bit(Part().cyl((s * .205, -.01, .93), (s * .235, -.10, .52), .056, "fan", W, 10, .042), .4, 1., s)
        bit(Part().ball((s * .197, -.01, .925), .064, "fan", W, 8, 6), .4)
        h = Part()
        h.ball((s * .238, -.112, .468), .053, "fan", W, 8, 6)
        h.ball((s * .196, -.135, .485), .021, "fan", W, 5, 4)
        bit(h, 0., 1., s)
    if kind == 0:                                                                                        # a scarf round the neck
        bit(Part().lathe([(.10, .955), (.152, .968), (.160, 1.0), (.147, 1.032), (.09, 1.038)], "fan", W, 14, hard=70, squash=.85), .8)
        bit(Part().box(-.10, -.02, -.170, -.140, .62, .985, "fan", W, .008), .8)
    elif kind == 1:                                                                                      # a scarf between the hands
        for i in range(6):
            x0, x1 = -.24 + i * .08, -.16 + i * .08
            q = Part().box(x0, x1, -.152, -.136, .37, .51, "fan", W, 0)
            q.pack()
            for l in q.mats.values():
                for P, T, N, U, C in l:
                    p.add("fan", P, T, N, np.stack([np.full((len(T), 3), .46), P[T][..., 0] / .24], 2), np.broadcast_to(np.array([.8, 1., 1., 1.]), (len(T), 3, 4)).copy())
    return p


def houding(kind, stand=0., arms=0., klap=0., meet=0., th=None, zing=0., Sz=1.):
    """The same sums as M_StadionFan, for looking: a dressed supporter in this attitude."""
    src, p = fan(kind).pack(), Part()
    tone = lambda c: {0: "#d9a077", 2: "#3a2416", 4: "#f4f4f1", 6: "#26345c", 8: "#17181b", 9: "#0b0c0e", 10: "#f4f4f1"}[c]
    for l in src.mats.values():
        for P, T, N, U, C in l:
            V = P[T].reshape(-1, 3).copy()
            uv, c = U.reshape(-1, 2), C.reshape(-1, 4)
            part, rise, arm = c[:, 0], c[:, 1], c[:, 2] > .5
            real = arm & (part < .7)
            side, L = np.where(arm, uv[:, 1], 0.), uv[:, 0]
            a, f = np.where(real, V[:, 0] * side - .205, 0.), np.where(real, -V[:, 1] - .01, 0.)
            q = 2.62 * arms if th is None else th
            a1, z1 = a * math.cos(q) + L * math.sin(q), a * math.sin(q) - L * math.cos(q)
            f1 = f + np.where(real, L * .25 * math.sin(min(q, 1.57) * 2), 0.)
            kl = klap * (1 - arms) * real
            ph, ps = kl * 1.12, kl * (.13 + .29 * meet)
            f2, z2 = f1 * np.cos(ph) - z1 * np.sin(ph), f1 * np.sin(ph) + z1 * np.cos(ph)
            a3, f3 = a1 * np.cos(ps) - f2 * np.sin(ps), a1 * np.sin(ps) + f2 * np.cos(ps)
            V[:, 0] += arm * side * (a3 - a)
            V[:, 1] -= arm * (f3 - f)
            V[:, 2] += arm * (z2 + L)
            V[:, 2] += rise * stand * .30
            V[:, 1] -= rise * stand * .16
            V = V.reshape(-1, 3, 3)
            n = np.cross(V[:, 1] - V[:, 0], V[:, 2] - V[:, 0])
            n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
            key = np.round(c[:, 0].reshape(-1, 3)[:, 0] * 10).astype(int)
            k95 = np.abs(c[:, 0].reshape(-1, 3)[:, 0] - .95) < .01
            for v in np.unique(key):
                for red in (False, True):
                    m = (key == v) & (k95 == red)
                    if m.any():
                        t = np.arange(m.sum() * 3).reshape(-1, 3)
                        p.add("paint", V[m].reshape(-1, 3), t, np.repeat(n[m][:, None], 3, 1), np.zeros((m.sum(), 3, 2)), np.broadcast_to(np.array(rgb("#7a1414" if red else tone(int(v)))), (m.sum(), 3, 4)).copy())
    return p


def proef():
    """All the attitudes beside each other."""
    p = Part()
    for i, (k, d) in enumerate(((0, {}), (1, {}), (2, {}), (0, dict(stand=1, arms=1)), (1, dict(stand=1, arms=1)), (2, dict(stand=.9, klap=1, meet=0)), (0, dict(stand=.9, klap=1, meet=1)), (2, dict(stand=1, arms=1, th=2.2)))):
        p.put(houding(k, **d), [((i - 3.5) * .95, 0, 0)])
    return p


MAKE = dict(Fan0=lambda: fan(0), Fan1=lambda: fan(1), Fan2=lambda: fan(2))
PROEF = dict(FanProef=proef)
