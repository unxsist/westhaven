"""The skull of treasure island: tmp/venv/bin/python Tools/dorp/schedel.py [step] -> Art/Dorp/ruw/schedel.npz (skin) and schedel.json (walls).
Axes of a building: x to the right of whoever looks at its face, y towards them, z up from the sand; its teeth stand at y = 0.
Inside: the chamber with the gold, stairs along its wall, a gallery behind the eyes, a shaft for the lift and one to jump down through."""
import json
import sys
import numpy as np
from huid import *

OOG = ((-4.5, -1.2, 12.3), (4.5, -1.2, 12.3))
KAMER = (0., -15.6)                                        # the middle of the chamber, its heap of gold and the shaft above it
LIFT = (0., -10.1)                                         # the shaft of the lift
VLOER, KRUIN = 10.2, 25.1                                  # the gallery behind the eyes; the deck on the crown
TREDE = .30                                                # one step up
# the stairs: from, to (the middle of the steps), as (x, y, z)
TRAP = (((-5.8, -11.0, 0.), (-5.8, -19.2, 3.6)), ((-4.6, -20.6, 3.6), (4.6, -20.6, 7.5)), ((5.8, -19.4, 7.5), (5.8, -13.2, 10.2)))
BREED = .95                                                # half as wide


def bot(P):
    x = np.abs(P[..., 0])
    Q = np.stack([x, P[..., 1], P[..., 2]], -1)
    d = ei(Q, (0, -13.2, 14.6), (11.4, 12.4, 10.2))                       # the round of the head
    d = smin(d, ei(Q, (0, -7.2, 8.8), (8.4, 7.0, 7.6)), 2.6)              # the face
    d = smin(d, ei(Q, (7.2, -4.2, 9.0), (3.1, 4.0, 2.2)), 1.5)            # cheekbones: high and round, he laughs
    d = smin(d, buis(Q, (1.7, -.3, 16.5), (6.9, -2.2, 15.3), 1.05), 1.3)  # the brow, raised in surprise
    d = smin(d, doos(Q, (0, -4.0, 6.5), (5.6, 4.6, 1.5), 1.2), 1.6)       # the upper jaw
    d = smin(d, doos(Q, (6.6, -6.6, 2.2), (1.7, 5.4, 3.6), 1.4), 2.2)     # the corners of the mouth, down to the sand
    d = smin(d, ei(Q, (0, -17.5, 1.0), (13.6, 12.6, 8.8)), 3.4)           # the hill it grows out of
    d = smin(d, ei(Q, (12.5, -13., -1.), (6.5, 8.5, 5.2)), 3.)
    return d


def lucht(P):
    x = np.abs(P[..., 0])
    Q = np.stack([x, P[..., 1], P[..., 2]], -1)
    d = ei(Q, (4.5, -.5, 12.45), (2.75, 4.2, 2.75))                       # the sockets, as round as can be
    d = np.minimum(d, ei(Q, (.80, .1, 9.0), (.74, 1.9, 1.25)))            # the nose
    g = buis(P, (0, 6, 1.2), (0, -10, 1.6), 3.6)                          # the mouth and the way in
    g = smin(g, ei(Q, (3.9, .3, 4.6), (1.9, 3.6, 1.15)), 1.3)             # with corners that go up
    g = np.maximum(g, -(P[..., 2] + .6))
    d = smin(d, g, .5)
    d = smin(d, ei(P, (KAMER[0], KAMER[1], 3.2), (7.9, 7.7, 8.7)), 1.2)   # the chamber
    for a, b in TRAP:                                                     # room over the stairs
        d = smin(d, buis(P, (a[0], a[1], a[2] + 1.45), (b[0], b[1], b[2] + 1.45), 1.62), .5)
    h = VLOER + 1.35
    for a, b in (((5.8, -13.2), (5.2, -7.6)), ((5.2, -7.6), (-4.6, -7.6)), ((4.5, -7.6), (4.5, -1.)), ((-4.5, -7.6), (-4.5, -1.))):
        d = smin(d, buis(P, (*a, h), (*b, h), 1.72), .4)
    d = smin(d, buis(P, (0., -7.6, h), (*LIFT, h), 1.42), .4)               # a niche for the lift, and its shaft
    d = smin(d, buis(P, (*LIFT, h), (*LIFT, 40.), 1.16), .3)
    d = smin(d, buis(P, (*KAMER, 8.), (*KAMER, 40.), 1.42), .6)
    return d


def ruw(P):
    laag = .10 * np.sin(P[..., 2] * 5.1 + 1.3 * ruis3(P, 9., 4, 5)) + .07 * np.sin(P[..., 2] * 11.7 + 2. * ruis3(P, 5., 6, 5))
    return .19 * ruis3(P, 4.6, 1, 6) + .08 * ruis3(P, 1.5, 2, 6) + laag


def tanden(P):
    d = np.full(P.shape[:-1], 99.)
    # above: a crooked row, one is missing; they hang free of the lip
    for x, b, top, l in ((-3.55, .50, 5.9, 1.25), (-2.42, .54, 5.4, 1.55), (-1.20, .60, 5.2, 1.75), (.10, .62, 5.15, 1.95), (2.52, .54, 5.4, 1.65), (3.62, .50, 5.9, 1.2)):
        d = np.minimum(d, doos(P, (x, .42 - .035 * x * x, top - l / 2), (b, .42, l / 2 + .3), .28))
    for x, l in ((-4.05, 1.35), (4.1, 1.0)):
        d = np.minimum(d, doos(P, (x, .55, l / 2 - .3), (.52, .46, l / 2 + .4), .30))
    return d


def rots(P):
    r = ruw(P)
    return smax(bot(P) + r * .8, -(lucht(P) - .45 * r), .5)


def F(P):
    return np.minimum(rots(P), tanden(P) + .03 * ruis3(P, 1.2, 8, 5))


def blokjes():
    """The walls: outside and above coarse, where he walks the air is kept open."""
    vrij = lambda P: lucht(P) - .12
    G = lambda P: np.minimum(np.maximum(rots(P), -vrij(P)), tanden(P))
    # whatever lies deeper than three metres in the rock needs no block of its own height
    return blokken(G, (-20.4, -33.6, -1.2), (20.4, 3.6, 26.4), 1.2, 1.2, -3., .05)


if __name__ == "__main__":
    stap = float(sys.argv[1]) if len(sys.argv) > 1 else .24
    lo, hi = (-21., -32.5, -3.2), (21., 4.6, 26.4)
    P, T, N = net(F, lo, hi, stap)
    # crumbs that hang loose in the rock or beside it go
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    e = np.concatenate([T[:, :2], T[:, 1:]])
    _, deel = connected_components(coo_matrix((np.ones(len(e)), (e[:, 0], e[:, 1])), (len(P), len(P))), False)
    T = T[np.bincount(deel[T[:, 0]], minlength=deel.max() + 1)[deel[T[:, 0]]] > 300]
    P0 = np.abs(P[:, 0])
    lu = lucht(P)
    hol = lu < .75
    tand = tanden(P) < rots(P)
    n1, n2, n3 = ruis3(P, 6., 21), ruis3(P, 1.8, 22), ruis3(P, .8, 23)
    c = np.array([.84, .74, .56])[None] * (1 + .07 * n1 + .05 * n2)[:, None]
    c *= (1 + .07 * np.sin(P[:, 2] * 3.3 + n1))[:, None]
    c = np.where(((N[:, 2] > .55) & ~hol)[:, None], c * [1.06, 1.07, 1.05], c)
    # moss and grass on the hill, in the folds
    mos = np.clip((N[:, 2] - .30) * 1.5 + .5 * n1 - .30 - .10 * np.clip(P[:, 2] - 6., 0, 9), 0, 1) * ~hol
    c = c * (1 - mos[:, None]) + np.array([.34, .46, .19]) * (1 + .1 * n2[:, None]) * mos[:, None]
    # somebody once painted a bandana on it: red with white spots, worn by sun and rain
    rand = 18.0 + .10 * (P[:, 1] + 1.) - .5 * np.exp(-(P[:, 0] / 3.) ** 2)
    band = (P[:, 2] > rand) & ~hol
    u = np.arctan2(P[:, 0], P[:, 1] + 13.2) * 7.2
    v = (P[:, 2] - rand) * 1.25
    stip = np.hypot((u / 3.0 + .5 * (np.floor(v / 2.6) % 2)) % 1 * 3.0 - 1.5, v % 2.6 - 1.3) < .66
    verf = np.where(stip[:, None], np.array([.95, .92, .85]), np.array([.74, .085, .07])) * (1 + .06 * n2)[:, None]
    zoom = np.abs(P[:, 2] - rand - .35) < .16
    verf = np.where(zoom[:, None], np.array([.95, .92, .85]), verf)
    af = np.clip((n3 * .55 + n2 * .5 + .25 * n1 - 1.12) * 3., 0, 1)       # where the paint came off
    k = (band * (1 - af))[:, None]
    c = c * (1 - k) + verf * k
    # inside: warm and dark towards the back, soot above the torches
    diep = hol * np.clip((-P[:, 1] - 1.) / 9., 0, 1)
    c *= (1 - .25 * diep)[:, None]
    oog = np.minimum(*[np.linalg.norm((P - np.array(o)) * [1, .8, 1], axis=1) for o in OOG])
    c *= (1 - .55 * np.clip((3.6 - oog) / 1.3, 0, 1) * hol)[:, None]
    neus = np.linalg.norm((np.stack([P0, P[:, 1], P[:, 2]], 1) - [.8, .1, 9.]) / [.8, 2., 1.3], axis=1)
    c *= (1 - .55 * np.clip((1.12 - neus) / .2, 0, 1))[:, None]
    # the lips a little darker, so that the laugh is seen from the jetty
    c[tand] = np.array([.98, .94, .82]) * (1 - .12 * np.clip((P[tand, 2] - 4.6) / 1.2, 0, 1) + .03 * n2[tand])[:, None]
    np.savez_compressed(RUW / "schedel.npz", P=P.astype(np.float32), T=T.astype(np.int32), N=N.astype(np.float32), C=np.clip(c, 0, 1).astype(np.float32))
    B = blokjes()
    (RUW / "schedel.json").write_text(json.dumps(B))
    print(len(P), "points", len(T), "triangles", len(B), "blocks", "top", P[:, 2].max())
