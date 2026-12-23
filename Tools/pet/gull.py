"""The gulls of the beach and the quay: one bird of eight bones, wings spread in the rest pose. The game folds and beats them (IslandGull.cpp).

    blender -b --factory-startup --python Tools/pet/gull.py -- [--look] [--draft]

Metres, it looks at -Y, its left is +X, the ground is z = 0. The order of BONES and the joints are repeated in Source/Eiland/IslandGull.cpp.
"""
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), "hero")]
import asset  # noqa: E402
import dog  # noqa: E402
import geo  # noqa: E402
import paint  # noqa: E402
import studio  # noqa: E402
from geo import NOISE, ramp  # noqa: E402
from paint import Mat, lin  # noqa: E402
from sea import Critter, ball, mixc  # noqa: E402

BONES = [("body", None, (0, .02, .220)), ("head", "body", (0, -.120, .275)), ("wing_l", "body", (.050, -.050, .262)), ("tip_l", "wing_l", (.290, -.075, .262)), ("wing_r", "body", (-.050, -.050, .262)),
         ("tip_r", "wing_r", (-.290, -.075, .262)), ("leg_l", "body", (.030, .030, .165)), ("leg_r", "body", (-.030, .030, .165))]
WHITE, GREY, BLACK, YELLOW, LEG = (.93, .93, .92), (.55, .61, .68), (.07, .07, .09), (.98, .74, .12), (.96, .62, .40)


def gull(A):
    C = Critter()
    for b in BONES:
        C.bone(*b)
    ix = C.i

    def trunk(P):
        """Body and head; the neck is in between."""
        W = np.zeros((len(P), len(C.names)))
        k = ramp(-P[:, 1] * .75 + (P[:, 2] - .262) * 1.0, .075, .150)
        W[:, ix["head"]] = k
        W[:, ix["body"]] = 1 - k
        return W
    C.weights = trunk

    def coat(P, N, o):
        n = NOISE.fbm(P * np.float32(60), 2)
        o["rgb"][:] = lin(WHITE)
        # The back is grey, as the wings are.
        mixc(o, GREY, ramp(P[:, 2], .258, .276) * ramp(P[:, 1], -.085, -.045) * (1 - ramp(P[:, 1], .150, .185)))
        o["rgb"] *= (1 + .06 * n)[:, None]
        o["rough"][:] = .72 + .08 * n
    white = Mat((1, 1, 1), .7, detail=coat, grain=.02, wash=.6, bump=lambda P: .0009 * NOISE.fbm(P * np.float32((90, 34, 90)), 2))
    F = geo.Field()

    def body(P):
        q = geo.ellipsoid(P, (0, .015, .218), (.071, .178, .074))
        q = geo.smin(q, geo.ellipsoid(P, (0, -.085, .238), (.056, .085, .060)), .04)
        q = geo.smin(q, geo.capsule(P, np.float32((0, -.115, .262)), np.float32((0, -.158, .318)), .048, .043), .035)
        q = geo.smin(q, geo.ellipsoid(P, (0, -.172, .332), (.047, .055, .047)), .018)
        # the tail: flat and a little wider at its end
        y = P[:, 1]
        w = np.interp(y, [.12, .20, .315], [.040, .046, .058]).astype(np.float32)
        tail = np.maximum(np.maximum(np.abs(P[:, 0]) - w, np.abs(P[:, 2] - (.228 - .05 * (y - .15))) - .006), np.maximum(y - .315, .10 - y))
        return geo.smin(q, tail, .022)
    F.add(body, (-.10, -.25, .12), (.10, .34, .40), white)
    A.sculpt(F, .0042, 1500, weights=trunk)
    # The bill, with the red spot.
    B = geo.Field()

    def horn(P, N, o):
        o["rgb"][:] = lin(YELLOW)
        mixc(o, (.90, .16, .08), np.exp(-(((P[:, 1] + .247) / .008) ** 2 + ((P[:, 2] - .312) / .006) ** 2)) * (P[:, 2] < .318))
        mixc(o, (.45, .22, .05), np.exp(-((P[:, 2] - .3195 + .10 * (P[:, 1] + .23) ** 2) / .0011) ** 2) * .8)
        o["rough"][:] = .35
    beak = Mat((1, 1, 1), .35, detail=horn, grain=0., wash=.3)
    B.cap((0, -.205, .3225), (0, -.256, .3185), .0135, .0075, mat=beak)
    B.cap((0, -.256, .3185), (0, -.268, .3095), .0075, .0040, mat=beak, k=.006)
    B.cap((0, -.205, .3130), (0, -.250, .3110), .0110, .0050, mat=beak, k=.004)
    A.sculpt(B, .0022, 260, weights=lambda P: C.one(P, "head"), keep=0.)
    for s in (1, -1):
        V, Q = ball(np.array([s * .0395, -.196, .342]), .0105, 12, 8)
        A.skin(V, Q, C.one(V, "head"), Mat((.02, .02, .03), .06, grain=0., wash=0.), density=1.6)
        V, Q = ball(np.array([s * .0462, -.2025, .3465]), .0030, 8, 5)
        A.skin(V, Q, C.one(V, "head"), Mat((1, 1, 1), .2, grain=0., wash=0.))
    # The legs and the webbed feet.
    for e, s in (("l", 1), ("r", -1)):
        L = geo.Field()
        m = Mat(LEG, .55, grain=.03)
        L.cap((s * .030, .030, .170), (s * .032, .036, .085), .0085, .0062, mat=m)
        L.cap((s * .032, .036, .085), (s * .033, .022, .010), .0060, .0055, mat=m, k=.004)
        for t in (-.36, 0., .36):
            L.cap((s * .033, .022, .0075), (s * .033 + .058 * np.sin(t), .022 - .058 * np.cos(t), .0050), .0055, .0035, mat=m, k=.003)

        def web(P, s=s):
            x, y = P[:, 0] - s * .033, .022 - P[:, 1]
            r = np.hypot(x, y)
            return np.maximum(np.maximum(r - .050, np.abs(np.arctan2(x, np.maximum(y, 1e-4))) * r - .36 * r), np.maximum(np.abs(P[:, 2] - .0045) - .0026, -y))
        L.add(web, (s * .033 - .03, -.045, 0.), (s * .033 + .03, .03, .012), m, k=.002)
        A.sculpt(L, .0026, 260, weights=lambda P, e=e: C.one(P, "leg_" + e), keep=0.)

    # The wings: a closed skin round a thin, curved section.
    span = np.array([.030, .080, .150, .220, .290, .360, .430, .500, .560, .610, .650, .672])
    lead = np.interp(span, [.03, .10, .20, .29, .40, .52, .62, .672], [-.070, -.100, -.128, -.130, -.095, -.030, .035, .078])
    chord = np.interp(span, [.03, .10, .20, .29, .40, .52, .60, .65, .672], [.150, .168, .172, .165, .142, .104, .066, .034, .012])
    thick = np.interp(span, [.03, .29, .672], [.024, .016, .004])
    ring = np.array([(0., 0.), (.06, .55), (.22, 1.), (.45, .80), (.72, .42), (.93, .12), (1., 0.), (.93, -.05), (.72, -.06), (.45, -.05), (.22, -.20), (.06, -.32)])

    def feathers(P, N, o):
        x, y = np.abs(P[:, 0]), P[:, 1]
        le, ch = np.interp(x, span, lead), np.interp(x, span, chord)
        c = (y - le) / np.maximum(ch, .01)
        up = N[:, 2] > 0
        o["rgb"][:] = lin(WHITE)
        mixc(o, GREY, up * ramp(-c, -.86, -.80))
        quill = np.abs(((np.arctan2(y - le - .02, np.maximum(x - .10, .02)) * 11 + x * 22) % 1) - .5)
        o["rgb"] *= (1 - .20 * np.exp(-(quill / .07) ** 2) * ramp(c, .35, .55))[:, None]
        mixc(o, BLACK, ramp(x - .10 * (1 - c), .475, .500))
        mixc(o, WHITE, np.exp(-(((x - .618) / .014) ** 2 + ((c - .45) / .24) ** 2) * 1.2) * 1.2)
        o["rough"][:] = .68
    vane = Mat((1, 1, 1), .68, detail=feathers, grain=.02, wash=.4)
    for e, s in (("l", 1), ("r", -1)):
        V = np.concatenate([np.stack([np.full(len(ring), s * x), le + ring[:, 0] * ch, .262 + ring[:, 1] * th + .020 * np.sin(np.pi * min(1., x / .55)) - .05 * max(0., x - .45)], 1) for x, le, ch, th in zip(span, lead, chord, thick)])
        n, m = len(ring), len(span)
        idx = np.arange(n * m).reshape(m, n)
        nx = np.roll(idx, -1, 1)
        Q = np.stack([idx[:-1].ravel(), idx[1:].ravel(), nx[1:].ravel(), nx[:-1].ravel()], 1)
        if s < 0:
            Q = Q[:, ::-1]
        W = np.zeros((len(V), len(C.names)))
        k = ramp(np.abs(V[:, 0]), .262, .318)
        W[:, ix["tip_" + e]], W[:, ix["wing_" + e]] = k, 1 - k
        A.skin(V, Q, W, vane, density=1.15)
    return C


def main():
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    out = os.path.join(dog.ROOT, "Art", "Pet")
    studio.reset()

    class One:
        names = [b[0] for b in BONES]
        i = {n: k for k, n in enumerate(names)}

        def weights(self, P):
            return np.eye(len(self.names))[np.zeros(len(P), int)]
    A = asset.Asset("pet_gull", One(), 512 if "--draft" in av else 1024)
    gull(A)
    fs = [p["field"] for p in A.pieces if p["field"]]
    S = paint.Shade(fs, voxel=.009, reach=.06)
    A.shade = lambda P, N: .45 + .55 * S(P, N)
    A.build()
    dog.finish(A, out, lods=(.40, .16), info=dict(kind="gull", tints=[]))
    if "--look" in av:
        dog.look(out, "pet_gull", shots=[((0, 0, .24), 2.4, 40, 24), ((0, -.05, .25), 1.0, 60, 6), ((0, 0, .24), 2.2, 170, 50)], fur=False, res=(700, 480))
    print("GULL DONE", flush=True)


if __name__ == "__main__":
    main()
