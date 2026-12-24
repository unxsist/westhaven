"""Koepeldorp, the white village in the wall of the Kettle (IslandKoepel.h). The numbers of the terraces, stairs and the slide come from koepelplan.json, which
plan/koepelplan.cpp writes: never change them here. A house: y 0 is its front, z 0 its doorstep, it reaches 4.7 m back. The terraces lie in world directions
(x east, y south) round the middle of the harbour, z above the sea; they are cut in pieces of some 24 m, so that light and shadow stay sharp."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
import huizen
from huizen import raam
from woningen import deur, lampje, kat
from visser import vlak, romp as bootromp, kotter
from lagune import bol

PLAN = json.load(open(HERE / "koepelplan.json"))
KALK, KALK2, STEEN, BLAUW, HEMEL = "#ece8dd", "#dfd9cb", "#b7b0a2", "#1f5fb8", "#6fb0e0"
# Every street has its own colour: along the foot of its wall, and on the risers of the stairs that lead to it.
STRAAT = ("#3f8fd8", "#ffc93c", "#ff8a5c", "#35b8a0", "#f07ab0", "#8a7be0", "#7cc454", "#3aa9e8", "#ff9d3a")
ROZE = ("#e8388a", "#f05aa0", "#c82a78", "#ff86bc")
D = 4.7
ROWS, WIDE, DEEP, RISE = PLAN["rows"], PLAN["wide"], PLAN["deep"], PLAN["rise"]


def pol(r, a, z):
    r, a, z = np.broadcast_arrays(np.asarray(r, float), np.asarray(a, float), np.asarray(z, float))
    return np.stack([-r * np.cos(a), r * np.sin(a), z], -1)


def vel(p, Q, mat, col, naar, smooth=True):
    """A sheet of points that looks towards `naar` (a direction, or a grid of them)."""
    Q = np.asarray(Q, float)
    n = np.cross(Q[1:, :-1] - Q[:-1, :-1], Q[:-1, 1:] - Q[:-1, :-1])
    m = np.asarray(naar, float)
    m = m[:-1, :-1] if m.ndim == 3 else m
    p.sheet(Q, mat, col, None, smooth, flip=bool((n * m).sum() < 0))


def vrij(a0, a1, cuts):
    out = [(a0, a1)]
    for c0, c1 in cuts:
        new = []
        for u, v in out:
            if c1 <= u or c0 >= v:
                new.append((u, v)); continue
            if c0 > u: new.append((u, c0))
            if c1 < v: new.append((c1, v))
        out = new
    return out


def kalk(shape, rng, col=KALK, v=.03):
    """Lime wash: every cell a little different."""
    c = np.tile(np.array(rgb(col)), shape + (1,)).astype(float)
    c[..., :3] *= (1 + rng.uniform(-v, v, shape))[..., None]
    return np.clip(c, 0, 1)


def flagstones(p, r0, r1, a0, a1, z, rng, maat=.78):
    """Grey slabs with broad white joints, as in every street of an island village."""
    rm = (r0 + r1) / 2; nu, nv = max(2, int((a1 - a0) * rm / maat)), max(1, int((r1 - r0) / (maat * .86)))
    A = np.linspace(a0, a1, nu + 1)[None] + rng.uniform(-.24, .24, (nv + 1, nu + 1)) * maat / rm; R = np.linspace(r0, r1, nv + 1)[:, None] + rng.uniform(-.20, .20, (nv + 1, nu + 1)) * maat
    A[:, 0], A[:, -1], R[0], R[-1] = a0, a1, r0, r1
    P, T, C = [], [], []
    base = np.array(rgb(STEEN)[:3])
    for j in range(nv):
        for i in range(nu):
            q = np.array([[R[j, i], A[j, i]], [R[j, i + 1], A[j, i + 1]], [R[j + 1, i + 1], A[j + 1, i + 1]], [R[j + 1, i], A[j + 1, i]]])
            q[:, 1] *= rm; m = q.mean(0); q = m + (q - m) * (1 - .085 / np.maximum(.2, np.linalg.norm(q - m, axis=1, keepdims=True)))
            h = []                                                          # corners cut off
            for k in range(4):
                h += [q[k] * .82 + q[k - 1] * .18, q[k] * .82 + q[(k + 1) % 4] * .18]
            h = np.array(h); o = len(P)
            w = pol(h[:, 0], h[:, 1] / rm, z + .012); P += list(w); t = [(o, o + k, o + k + 1) for k in range(1, 7)]
            n = np.cross(w[2] - w[0], w[4] - w[0])[2]; T += t if n > 0 else [x[::-1] for x in t]
            c = np.r_[np.clip(base * rng.uniform(.86, 1.14) * np.array([1 + rng.uniform(-.03, .03), 1, 1]), 0, 1), rgb(STEEN)[3]]; C += [c] * 6
    p.add("stone", P, T, None, None, np.array(C))


def rand_profiel(h=.86, d=.30):
    """The low wall along an edge, soft on top: (outwards, up)."""
    t = np.linspace(PI, 0, 9)
    return [(0, 0)] + [(d / 2 + d / 2 * math.cos(x), h - .10 + .10 * math.sin(x)) for x in t] + [(d, 0)]


def muurtje(p, r, a0, a1, z, rng, h=.86, d=.30):
    n = max(2, int((a1 - a0) * r / .6) + 1); A = np.linspace(a0, a1, n); pr = np.array(rand_profiel(h, d))
    scheef = rng.uniform(-.008, .008, n); Q = np.stack([pol(r + o + scheef, A, z + u) for o, u in pr], 1)
    vel(p, Q[:, 5:], "paint", kalk((n - 1, len(pr) - 6), rng), pol(1, A, 0)[:, None].repeat(len(pr) - 5, 1) + [0, 0, .3]); vel(p, Q[:, :6], "paint", kalk((n - 1, 5), rng), -pol(1, A, 0)[:, None].repeat(6, 1) + [0, 0, .3])
    for e, s in ((0, -1), (-1, 1)):                                         # its two ends
        w = Q[e]; m = w.mean(0); t = np.array([math.sin(A[e]), math.cos(A[e]), 0]) * s; T = []
        for k in range(len(w) - 1):
            a, b, c = 0, k, k + 1
            if k: T.append((a, b, c) if np.cross(w[b] - w[a], w[c] - w[a]) @ t > 0 else (a, c, b))
        p.add("paint", w, T, None, None, rgb(KALK))


def vis_(q, soort):
    """A picture of shiny tiles on a wall, some two metres wide, round (0, 0): x to the right, z up, 3 cm thick."""
    def rond(x, z, a, b, c, y=.03): ell(q, (x, 0, z), (a, y, b), c, "gloss", 20, 10)
    def drie(P, c, y=.028): upright(q, np.array(P, float), (), y, .03, "gloss", c)
    if soort == 0:                                                          # a fish
        rond(0, 0, .78, .46, "#ff8a3c"); drie([(-.62, 0), (-1.12, -.42), (-1.0, 0), (-1.12, .42)], "#ff6a3c")
        for x in (-.15, .18): rond(x, 0, .07, .40, "#fff3d8", .036)
        rond(.46, .12, .10, .10, "#ffffff", .045); rond(.48, .12, .05, .05, "#1c2430", .055); drie([(-.1, .40), (.05, .72), (.32, .36)], "#ff6a3c")
    elif soort == 1:                                                        # the sun
        for k in range(12): a = k * PI / 6; c, s = math.cos(a), math.sin(a); drie([(.62 * c + .13 * s, .62 * s - .13 * c), (1.05 * c, 1.05 * s), (.62 * c - .13 * s, .62 * s + .13 * c)], ("#ffb52e", "#ff7a4a")[k % 2])
        rond(0, 0, .58, .58, "#ffd84a"); [rond(x, .12, .06, .08, "#1c2430", .045) for x in (-.2, .2)]
        q.pipe(np.array([(.30 * math.cos(a), .03, -.06 + .26 * math.sin(a)) for a in np.linspace(PI * 1.12, PI * 1.88, 9)]), .03, "gloss", "#d8502e", 6)
    elif soort == 2:                                                        # a little boat
        drie([(-.85, -.25), (-.55, -.62), (.55, -.62), (.85, -.25)], "#e8503a"); drie([(-.04, -.15), (-.04, .85), (-.70, -.15)], "#ffffff"); drie([(.06, -.15), (.62, -.15), (.06, .62)], "#ffc93c")
        for x in (-.75, -.25, .25, .75): rond(x, -.78, .28, .10, "#3aa9e8")
    elif soort == 3:                                                        # an octopus
        for x in range(6): a = -.95 + x * .38; q.pipe(curve([(a * .45, .02, -.1), (a * .8, .03, -.45), (a * 1.1, .03, -.62), (a * 1.1 + .12 * (1 if x % 2 else -1), .02, -.85)], 10), .075, "gloss", "#c85ad0", 7)
        rond(0, .22, .52, .50, "#d872e0"); [rond(x, .26, .11, .13, "#ffffff", .042) for x in (-.18, .18)]; [rond(x, .25, .05, .07, "#1c2430", .052) for x in (-.16, .16)]
    else:                                                                   # a star of the sea
        P = []
        for k in range(10): a = PI / 2 + k * PI / 5; r = .92 if k % 2 == 0 else .40; P.append((r * math.cos(a), r * math.sin(a)))
        drie(P, "#ff6f91"); [rond(.45 * math.cos(PI / 2 + k * PI * .4), .45 * math.sin(PI / 2 + k * PI * .4), .06, .06, "#ffe0a0", .04) for k in range(5)]
        for x in (-.12, .12): rond(x, .08, .05, .07, "#1c2430", .045)
    return q


def grot(rng, kleur, soort):
    """The front of a cave house: only its door, its window and its lamp show in the wall."""
    q = Part()
    if soort == 0:
        o = boog(0, 1.12, 0, 2.25)
        upright(q, boog(0, 1.02, .02, 2.18), (), .035, .06, "gloss", kleur); q.pipe(np.array([(u, .03, v) for u, v in o[1:]] + [(-.56, .03, 0)]), .06, "paint", WHITE, 8)
        for x in (-.25, 0, .25): q.box(x - .010, x + .010, .034, .040, .08, 1.7, "paint", tone(kleur, .7), 0)
        q.ball((.38, .07, 1.0), .04, "gloss", GOLD, 8, 5); q.cyls([(0, .03, 1.78)], [(0, .045, 1.78)], .16, "glow", rgb("#ffe2a8"), 14); lampje(q, .92, 1.95)
        o = boog(1.75, .62, 1.05, 1.95); upright(q, o, (), .02, .05, "darkglass", "#20303c"); q.pipe(np.array([(u, .03, v) for u, v in o[1:]] + [(1.75 - .31, .03, 1.05), (1.75 + .31, .03, 1.05)]), .045, "paint", kleur, 7); q.box(1.735, 1.765, .02, .04, 1.05, 1.93, "paint", kleur, 0)
        bloembak(q, 1.42, 2.08, .02, .26, .74, .20, rng, "#c8643a", ("#ff3f6f", "#ffffff", "#ffc93c"), .8)
    else:
        for x in (-.62, .62):
            q.box(x - .42, x + .42, -.02, .02, 1.05, 2.25, "darkglass", "#20303c", 0)
            for a, b, c, d in ((-.46, -.38, 1.0, 2.30), (.38, .46, 1.0, 2.30), (-.03, .03, 1.05, 2.25)): q.box(x + a, x + b, -.02, .05, c, d, "paint", WHITE, 0)
            for a in (1.0, 1.62, 2.24): q.box(x - .38, x + .38, -.02, .045, a, a + .06, "paint", WHITE, 0)
        for x in (-1.34, 1.34): q.box(x - .27, x + .27, -.02, .045, 1.0, 2.3, "paint", kleur, .01); [q.box(x - .20, x + .20, .045, .055, u, u + .5, "paint", tone(kleur, 1.15), .005) for u in (1.08, 1.70)]
        bloembak(q, -1.05, 1.05, .02, .28, .66, .22, rng, "#c8643a", ("#ff3f6f", "#ffffff", "#ff8a2e"), .8)
    return q


def hart(p, lo, hi, kleur, maat=.66, op=.38):
    """The heart of a cushion of leaves: one closed lump, hidden among them. From afar the engine drops leaves smaller than a dot, and then this is what he sees; without
    it a tree stands bare and a garland fades to dust. (Not with "preserve area": that hands the surface of the leaves to the wall beside them.)
    `op`: gereed.groen leaves the lower part of its box bare."""
    lo, hi = np.array(lo, float), np.array(hi, float); lo[2] += op * (hi[2] - lo[2]); ell(p, tuple((lo + hi) / 2), tuple((hi - lo) / 2 * maat), kleur, "leaf", 10, 6)


def hartkleur(cols):
    """In the shade behind the flowers: their own colour with some green, and darker."""
    c = np.array(rgb("#5c9a38"), float); c[:3] = .72 * (.8 * np.mean([rgb(k)[:3] for k in cols], 0) + .2 * c[:3]); return c


def slinger(rng, lang, cols, dik=1.):
    """Bougainvillea that hangs over the edge of the street above: (0, 0) is the edge, it hangs down in front. One mass with a ragged end, no row of tufts."""
    q = Part(); w = rng.uniform(.55, .85) * dik
    kern = hartkleur(cols); hart(q, (-w, -.34, .62), (w, .16, 1.08), kern, .74)
    groen(q, (-w, -.34, .62), (w, .16, 1.08), int(46 * dik), rng, .13); bloesem(q, (-w * .95, -.30, .74), (w * .95, .18, 1.10), int(70 * dik), rng, cols, 1.3)
    for i in range(5):
        u = (i - 2) * w * .42 + rng.uniform(-.1, .1); d = lang * (1. if i == 2 else rng.uniform(.35, .9)); b = w * rng.uniform(.24, .36); m = max(2, int((.9 + d) / .34)); x = u
        for j in range(m):
            t = j / m; z = .86 - (.86 + d) * t; x += rng.uniform(-.06, .06); c = b * (1.1 - .55 * t) + .06; y = .10 + .12 * math.sin(PI * min(1, t + .3))
            hart(q, (x - c, .0, z - .40), (x + c, y + .02, z + .16), kern, .78, 0)
            groen(q, (x - c, -.01, z - .30), (x + c, y + .06, z + .12), 9, rng, .12); bloesem(q, (x - c, .02, z - .34), (x + c, y + .08, z + .12), int(15 + 5 * dik), rng, cols, 1.25)
    return q


def versier(p, k, a0, a1, r0, z, rng):
    """What makes the high white wall under street k alive, seen from street k - 1: a band in the colour of that street, cave houses, pictures of tiles, and flowers
    that hang down from above. All of it is flat, so nothing stands in his way."""
    onder = z - RISE; n = max(3, int((a1 - a0) * r0 / 1.2) + 1); A = np.linspace(a0, a1, n)
    vel(p, pol(r0 - .05, A[:, None], np.array([onder - .02, onder + .62])[None]), "paint", kalk((n - 1, 1), rng, STRAAT[k - 1], .04), -pol(1, A, 0)[:, None].repeat(2, 1)); vel(p, pol(np.array([r0 - .05, r0 + .04])[None], A[:, None], onder + .62), "paint", tone(STRAAT[k - 1], 1.1), (0, 0, 1))
    huis = [(h["a"] - h["wide"] / 2 / h["r"], h["a"] + h["wide"] / 2 / h["r"], h["high"]) for h in PLAN["houses"] if h["row"] == k - 1]; trap = [(min(f["foot"], f["rest"]), max(f["foot"], f["rest"])) for f in PLAN["flights"] if f["row"] == k - 1]
    los = vrij(-WIDE, WIDE, [(u - .5 / r0, v + .5 / r0) for u, v, _ in huis] + [(u - .5 / r0, v + .5 / r0) for u, v in trap]); wat = k * 3
    for u, v in los:
        m = int((v - u) * r0 / 4.4); wat += 1
        for i in range(m):
            a = u + (v - u) * (i + .5) / m; wat += 1; s = (0, 4, 1, 4, 2)[wat % 5]
            if not a0 <= a < a1: continue
            if s in (0, 1): q = grot(rng, (BLAUW, "#2f8f7a", "#e8503a", HEMEL, "#8a5ac8")[wat % 5], s); hoog = 0
            else: q = vis_(Part(), (wat * 2 + k) % 5); hoog = 1.75
            p.merge(zet(q, pol(r0 - .045, a, onder + hoog), a))
    gat = [(g["a0"], g["a1"]) for g in PLAN["gaps"] if g["row"] == k]; m = max(1, int((a1 - a0) * r0 / 4.6))
    for i in range(m):
        a = a0 + (a1 - a0) * (i + .5 + rng.uniform(-.42, .42)) / m; hoog = max([h for u, v, h in huis if u - .8 / r0 < a < v + .8 / r0] + [0]); in_trap = any(u < a < v for u, v in trap); luck, dik = rng.uniform(), rng.uniform(.75, 1.75)
        if luck < .28 or hoog > 4 or any(u - 1.4 / r0 < a < v + 1.4 / r0 for u, v in gat): continue
        p.merge(zet(slinger(rng, rng.uniform(.7, 1.6) if hoog else rng.uniform(1.2, 2.2) if in_trap else rng.uniform(1.6, 3.6), (ROZE, ROZE, ("#ffffff", "#fff0c0", "#ffd0e0"), ("#ff8a2e", "#ffb52e", "#ff6a4a"))[int(rng.integers(4))], dik), pol(r0, a, z), a))


def rij(k, a0, a1, rng, eerste, laatste):
    """One piece of a terrace, from angle a0 to a1."""
    p = Part(); r0, z = ROWS[k]["r"], ROWS[k]["z"]; r1 = 22 + DEEP * (k + 1); n = max(3, int((a1 - a0) * r1 / 1.2) + 1); A = np.linspace(a0, a1, n)
    # ---- The floor: white, with slabs where one walks.
    R = np.array([r0, r0 + 1.5, r0 + 3.4, r0 + 6., r1 + .05]); vel(p, pol(R[None], A[:, None], z), "paint", kalk((n - 1, 4), rng, KALK2, .02), (0, 0, 1))
    flagstones(p, r0 + (.34 if k else .5), min(r1 - 1.9, r0 + 6.3), a0, a1, z, rng)
    if not k:
        vel(p, pol((r0 + np.array([-.06, .44]))[None], A[:, None], z + .02), "stone", "#d8d2c4", (0, 0, 1))
        vel(p, pol(r0 - .06, A[:, None], np.array([z + .02, z - .22])[None]), "stone", "#d8d2c4", -pol(1, A, 0)[:, None].repeat(2, 1))
    # ---- The wall below it, by hand and not quite flat.
    H = np.linspace(z, z - (RISE + .35 if k else 8.), 6); B = rng.uniform(-.035, .035, (n, 6)); B[:, 0] = 0
    vel(p, pol(r0 + B, A[:, None], H[None]), "paint" if k else "stone", kalk((n - 1, 5), rng, KALK if k else "#cfc8ba", .035), -pol(1, A, 0)[:, None].repeat(6, 1))
    if k: versier(p, k, a0, a1, r0, z, rng)
    # ---- The low wall along the edge.
    if k:
        cuts = [(g["a0"], g["a1"]) for g in PLAN["gaps"] if g["row"] == k]
        if k == len(ROWS) - 1: cuts += [(WIDE - 3.2 / r0, 9)]
        for u, v in vrij(a0, a1, cuts):
            if (v - u) * r0 > .15: muurtje(p, r0, u, v, z, rng)
    # ---- Its ends, with a wall that goes up in steps against the rock.
    for on, a, s in ((eerste, a0, -1), (laatste, a1, 1)):
        if not on: continue
        t = np.array([math.sin(a), math.cos(a), 0]) * s; rr = np.linspace(r0, r1, 7)
        vel(p, pol(rr[:, None], a, np.array([z, z - RISE * .5, z - RISE - (.35 if k else 2.)])[None]), "paint", kalk((6, 2), rng), t)
        if 0 < k < len(ROWS) - 1:
            q = Part(); L = r1 - .4 - r0; q.sweep(pol(np.array([r0, r1 - .4]), a - s * .12 / ((r0 + r1) / 2), z), [(-.12, 0), (.12, 0), (.12, .78), (.07, .86), (-.07, .86), (-.12, .78)], "paint", KALK, up=(0, 0, 1)); p.merge(q)
    # ---- The stairs that begin here.
    for f in PLAN["flights"]:
        if f["row"] != k or not a0 <= (f["foot"] + f["top"]) / 2 < a1: continue
        b = r0 + (0 if k else 2); ri, ro = b + PLAN["flightin"], b + PLAN["flightout"]; N = 24; S = np.linspace(f["foot"], f["top"], N + 1); s = np.sign(f["top"] - f["foot"])
        for i in range(N):
            h = z + RISE * (i + 1) / N; u, v = S[i], S[i + 1]
            vel(p, pol(np.array([ri + .22, ro])[None], np.array([u - s * .02 / ri, v])[:, None], h), "stone", tone(STEEN, 1 + .05 * ((i * 7) % 3 - 1)), (0, 0, 1))
            g = np.array([math.sin(u), math.cos(u), 0]) * -s
            vel(p, pol(np.array([ri + .22, ro])[None], u, np.array([h - RISE / N, h])[:, None]), "paint", STRAAT[k + 1], g)
            vel(p, pol(np.array([ri + .22, ro])[None], np.array([u - s * .02 / ri, u + s * .05 / ri])[:, None], h + .004), "paint", WHITE, (0, 0, 1))
        # the closed side with a low band that climbs along
        M = np.linspace(f["foot"], f["top"], 9); top = z + RISE * np.linspace(0, 1, 9) + .42; e = np.full(9, z - .02)
        inn, ou = -pol(1, M, 0), pol(1, M, 0); top[0] = z + .34
        vel(p, pol(ri, M[:, None], np.stack([e, top], 1)), "paint", kalk((8, 1), rng), inn[:, None].repeat(2, 1)); vel(p, pol(np.array([ri, ri + .22])[None], M[:, None], top[:, None]), "paint", KALK, (0, 0, 1))
        vel(p, pol(ri + .22, M[:, None], np.stack([top - 1.0, top], 1)), "paint", KALK, ou[:, None].repeat(2, 1)); vel(p, pol(np.array([ri, ri + .22])[None], M[0], np.array([z, top[0]])[:, None]), "paint", KALK, np.array([math.sin(M[0]), math.cos(M[0]), 0]) * -s)
        # and in that high wall somebody lives: a window, further up a picture of tiles
        n_ = k * 2 + (s > 0)
        for deel, wat in ((.50, 0), (.76, 1)):
            am = f["foot"] + (f["top"] - f["foot"]) * deel; q = grot(rng, (BLAUW, "#2f8f7a", "#e8503a", HEMEL, "#8a5ac8", "#e8a22a")[n_ % 6], 1) if wat == 0 else vis_(Part(), (n_ + n_ // 5) % 5); p.merge(zet(q, pol(ri - .01, am, z + (0 if wat == 0 else 2.05)), am))
        # the landing
        L = np.linspace(f["top"], f["rest"], 3); hh = z + RISE; vel(p, pol(np.array([ri, ro + .35])[None], L[:, None], hh), "paint", KALK2, (0, 0, 1)); flagstones(p, ri + .3, ro + .3, min(L[0], L[-1]), max(L[0], L[-1]), hh, rng)
        vel(p, pol(ri, L[:, None], np.array([z - .02, hh])[None]), "paint", KALK, -pol(1, L, 0)[:, None].repeat(2, 1)); vel(p, pol(np.array([ri, ro])[None], L[-1], np.array([z - .02, hh])[:, None]), "paint", KALK, np.array([math.sin(L[-1]), math.cos(L[-1]), 0]) * s)
        # a blue door under the landing: somebody keeps his nets there
        am = L[1]; q = Part(); q.box(-.50, .50, -.02, .03, 0, 1.85, "gloss", BLAUW, .01); q.cyls([(0, -.02, 1.85)], [(0, .03, 1.85)], .50, "gloss", BLAUW, 20)
        for x in (-.17, .17): q.box(x - .012, x + .012, .03, .036, .05, 1.8, "paint", tone(BLAUW, .7), 0)
        q.ball((.36, .06, 1.0), .035, "gloss", GOLD, 8, 5); p.merge(zet(q, pol(ri - .005, am, z), am))
    return p


def zet(q, at, a):
    """Puts a part that looks along +y at a place on a terrace, with its face to the harbour."""
    # its x to the right of whoever looks at it, its y towards the harbour
    f = np.array([math.cos(a), -math.sin(a), 0]); r = np.array([f[1], -f[0], 0]); n = Part(); n.put(q, [tuple(at)], R=np.column_stack([r, f, [0, 0, 1]])); return n


def rijen():
    """name -> (row, a0, a1, first, last)"""
    out = {}
    for k, w in enumerate(ROWS):
        r1 = 22 + DEEP * (k + 1); n = max(2, int(round(2 * WIDE * r1 / 26))); cut = np.linspace(-WIDE, WIDE, n + 1)
        # no seam through a stair
        for f in PLAN["flights"]:
            if f["row"] == k:
                lo, hi = min(f["foot"], f["rest"]), max(f["foot"], f["rest"])
                for i in range(1, n):
                    if lo - .5 / r1 < cut[i] < hi + .5 / r1: cut[i] = lo - .6 / r1 if cut[i] - lo < hi - cut[i] else hi + .6 / r1
        for i in range(n):
            out["Koepelrij%d%s" % (k, chr(97 + i))] = (k, cut[i], cut[i + 1], i == 0, i == n - 1)
    return out


def bovenplein(rng):
    """The square on the rim, and the two ends of the top terrace where the cabin and the slide begin."""
    p = Part(); z = ROWS[-1]["z"]; h, r0, r1 = PLAN["pleinhalf"], 22 + DEEP * len(ROWS), PLAN["pleinback"]; A = np.linspace(-h, h, 25)
    vel(p, pol(np.linspace(r0, r1, 6)[None], A[:, None], z), "paint", kalk((24, 5), rng, KALK2, .02), (0, 0, 1)); flagstones(p, r0 + .02, r1 - .45, -h + .004, h - .004, z, rng, .95)
    vel(p, pol(r1, A[:, None], np.array([z, z - 2.5])[None]), "stone", STEEN, pol(1, A, 0)[:, None].repeat(2, 1))
    for s in (-1, 1): vel(p, pol(np.array([r0, r1])[None], s * h, np.array([z, z - 2.5])[:, None]), "stone", STEEN, np.array([math.sin(s * h), math.cos(s * h), 0]) * s)
    # a compass rose of coloured stones in the middle
    q = Part()
    for k in range(16):
        a = k * PI / 8; L = 2.6 if k % 4 == 0 else 1.9 if k % 2 == 0 else 1.2; c = (BLAUW, "#e8b23a", HEMEL)[0 if k % 4 == 0 else 1 if k % 2 == 0 else 2]
        e, t = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)]); w = .30 if k % 4 == 0 else .22
        P = [(0, 0, 0), (*(e * L * .32 + t * w), 0), (*(e * L), 0), (*(e * L * .32 - t * w), 0)]; q.add("gloss", np.array(P), [(0, 2, 1), (0, 3, 2)], None, None, rgb(c)); t2 = q.mats["gloss"][-1]
        if np.cross(np.subtract(P[2], P[0]), np.subtract(P[1], P[0]))[2] < 0: t2[1] = t2[1][:, ::-1]; t2[2] = -t2[2]
    p.put(q, [tuple(pol(99., 0, z + .02))]); p.lathe([(3.0, 0), (2.75, 0)], "gloss", BLAUW, 48, tuple(pol(99., 0, z + .02)))
    # both ends of the top terrace
    for a0, a1 in ((WIDE, WIDE + 6.8 / 88), (-WIDE - 12.4 / 88, -WIDE)):
        r0 = ROWS[-1]["r"]; A = np.linspace(a0, a1, 9); vel(p, pol(np.linspace(r0, r0 + 5.2, 4)[None], A[:, None], z), "paint", KALK2, (0, 0, 1)); flagstones(p, r0 + .1, r0 + 5.1, a0, a1, z, rng)
        vel(p, pol(r0, A[:, None], np.array([z, z - 6.])[None]), "paint", KALK, -pol(1, A, 0)[:, None].repeat(2, 1)); vel(p, pol(r0 + 5.2, A[:, None], np.array([z, z - 5.])[None]), "paint", KALK, pol(1, A, 0)[:, None].repeat(2, 1))
        e = a1 if a0 > 0 else a0; vel(p, pol(np.array([r0, r0 + 5.2])[None], e, np.array([z, z - 6.])[:, None]), "paint", KALK, np.array([math.sin(e), math.cos(e), 0]) * np.sign(e))
    # the platform where the cabin waits below
    a0, a1 = -1.235, -WIDE + .0; r0, r1, z = 22.1, 27.7, ROWS[0]["z"]; A = np.linspace(a0, a1, 7); vel(p, pol(np.linspace(r0, r1, 4)[None], A[:, None], z), "paint", KALK2, (0, 0, 1)); flagstones(p, r0 + .1, r1 - .1, a0, a1, z, rng)
    vel(p, pol(r0, A[:, None], np.array([z, z - 8.])[None]), "stone", "#cfc8ba", -pol(1, A, 0)[:, None].repeat(2, 1)); vel(p, pol(np.array([r0, r1])[None], a0, np.array([z, z - 8.])[:, None]), "stone", "#cfc8ba", np.array([math.sin(a0), math.cos(a0), 0]) * -1); vel(p, pol(r1, A[:, None], np.array([z, z - 5.])[None]), "paint", KALK, pol(1, A, 0)[:, None].repeat(2, 1))
    return p


# ------------------------------------------------------------------ the houses
def boog(x, w, z0, z1, n=12):
    """The outline of an opening with a round top."""
    r = w / 2; t = np.linspace(0, PI, n + 1); return np.array([(x - r, z0), (x + r, z0)] + [(x + r * math.cos(u), z1 - r + r * math.sin(u)) for u in t])


def blauw_raam(p, x, w, z0, z1, col=BLAUW, luik=True, bak_=None, rng=None):
    raam(p, x - w / 2, x + w / 2, z0, z1, col, 1, .62, KALK, -.12)
    if luik: huizen.luiken(p, x - w / 2 - .02, x + w / 2 + .02, z0 - .02, z1 + .02, col)
    if bak_: bloembak(p, x - w / 2, x + w / 2, .02, .30, z0 - .36, .22, rng, "#c8643a", ("#ff3f6f", "#ffffff", "#ff8a2e"), .7)


def doos(p, b, h, gaten, col=KALK, rand=.34, dak=True):
    """A white block with soft corners: its front with holes, a flat roof with a rim."""
    e = b / 2; upright(p, rect(-e, e, 0, h + rand), gaten, 0., .30, "paint", col); p.box(-e, e, -D, -.29, 0, h, "paint", col, 0)
    if rand > .1:
        for s in (-1, 1): p.box(s * e - (.26 if s > 0 else 0), s * e + (.26 if s < 0 else 0), -D, -.29, h - .01, h + rand, "paint", col, .05)
        p.box(-e + .25, e - .25, -D, -D + .26, h - .01, h + rand, "paint", col, .05)
    p.pipe(np.array([(-e + .02, -.13, h + rand - .02), (e - .02, -.13, h + rand - .02)]), .155, "paint", col, 12)
    for s in (-1, 1): p.pipe(np.array([(s * (e - .03), -.03, 0), (s * (e - .03), -.03, h + rand - .05)]), .06, "paint", col, 10)
    if dak: p.box(-e + .2, e - .2, -D + .2, -.2, h - .02, h + .02, "stone", "#d6cfc0", 0)


def schoorsteen(p, x, y, z):
    p.box(x - .24, x + .24, y - .24, y + .24, z, z + .95, "paint", KALK, .06); p.box(x - .32, x + .32, y - .32, y + .32, z + .95, z + 1.05, "paint", KALK, .03)
    for a in range(4): p.box(x - .20 + .27 * (a % 2), x - .07 + .27 * (a % 2), y - .20 + .27 * (a // 2), y - .07 + .27 * (a // 2), z + 1.05, z + 1.25, "paint", KALK, 0)
    p.box(x - .28, x + .28, y - .28, y + .28, z + 1.25, z + 1.33, "dakpan", WHITE, .01)


def klimmer(p, x, z0, z1, rng, over=1.7, kant=1, cols=ROZE):
    """A bougainvillea that climbs beside a door and hangs over it."""
    t = curve([(x, .10, 0), (x + .05 * kant, .16, z0 + (z1 - z0) * .5), (x + .10 * kant, .14, z1 - .1), (x + over * .6 * kant, .20, z1 + .16), (x + over * kant, .22, z1 - .02)], 14); p.pipe(t, .035, "bark", "#7a5a3c", 7)
    for q, w in ((3, .20), (5, .26), (7, .34), (9, .42), (11, .46), (13, .36)):
        q = min(q, len(t) - 1); c = t[q]; lo, hi = (c[0] - w, .02, c[2] - w * .8), (c[0] + w, .20 + w * .8, c[2] + w * .7); groen(p, lo, hi, int(120 * w + 20), rng, .12); hart(p, lo, hi, hartkleur(cols), .7); bloesem(p, (lo[0], .10, lo[2]), hi, int(230 * w + 10), rng, cols, 1.25)


def potten(p, plaatsen, rng):
    for x, y, s in plaatsen:
        p.lathe([(0, 0), (.15 * s, 0), (.21 * s, .18 * s), (.17 * s, .33 * s), (.19 * s, .37 * s), (.15 * s, .37 * s), (0, .33 * s)], "paint", "#c8643a", 16, (x, y, 0)); c = ((x - .2 * s, y - .2 * s, .32 * s), (x + .2 * s, y + .2 * s, .68 * s)); groen(p, *c, 34, rng, .11); bloesem(p, (c[0][0], y, .45 * s), c[1], 12, rng, ("#e8362f", "#ff7aa8", "#ffffff"))


def wit1(rng):
    """The oldest kind: a round vault, with a window like half a moon over the door."""
    p = Part(); b, e, h = 6.0, 3.0, 3.0; t = np.linspace(0, PI, 19); R = 2.62
    om = np.array([(-e, 0), (e, 0), (e, h + .05)] + [(R * math.cos(u), h + .05 + 1.55 * math.sin(u)) for u in t] + [(-e, h + .05)])
    half = np.array([(1.05 * math.cos(u), 3.05 + .85 * math.sin(u)) for u in np.linspace(0, PI, 11)])
    upright(p, om, [rect(-.55, .55, .02, 2.3), rect(-2.3, -1.2, .95, 2.15), rect(1.2, 2.3, .95, 2.15), half], 0., .30, "paint", KALK)
    p.box(-e, e, -D, -.29, 0, h, "paint", KALK, 0); w = np.array([[(R * math.cos(u), y, h + .05 + 1.55 * math.sin(u)) for u in t] for y in (-.28, -1.4, -2.6, -D)]); vel(p, w, "paint", KALK, np.stack([np.cos(t), 0 * t, np.sin(t)], 1)[None].repeat(4, 0))
    upright(p, np.array([(R * math.cos(u), h - .02 + (.07 + 1.55 * math.sin(u) if 0 < u < PI else 0)) for u in t]), (), -D + .10, .10, "paint", KALK)      # the vault is shut at the back too: he comes over the roofs
    p.pipe(np.array([(R * math.cos(u), -.13, h + .05 + 1.55 * math.sin(u)) for u in t]), .17, "paint", KALK, 10); huizen.kamer(p, -1.05, 1.05, 3.05, 3.9, -.14); p.box(-1.05, 1.05, -.12, -.05, 3.02, 3.10, "paint", BLAUW, .01); p.box(-.03, .03, -.12, -.06, 3.05, 3.9, "paint", BLAUW, 0)
    for s in (-1, 1): p.box(s * 2.62 - (.38 if s < 0 else 0), s * 2.62 + (.38 if s > 0 else 0), -D + .02, .03, h, h + .12, "paint", KALK, .03)
    deur(p, 0, 1.1, .02, 2.3, BLAUW, True, -.14); blauw_raam(p, -1.75, 1.1, .95, 2.15, BLAUW, True, True, rng); blauw_raam(p, 1.75, 1.1, .95, 2.15, BLAUW); lampje(p, .85, 2.0); potten(p, ((.95, .42, 1.15), (2.6, .36, .9)), rng)
    return p


def wit2(rng):
    """Flat, with a pergola before the door and a bougainvillea over it."""
    p = Part(); doos(p, 7.2, 3.3, [rect(-1.95, -.85, .02, 2.35), rect(.35, 1.35, .95, 2.2), rect(2.05, 3.05, .95, 2.2)])
    deur(p, -1.4, 1.1, .02, 2.35, HEMEL, True, -.14); blauw_raam(p, .85, 1.0, .95, 2.2, HEMEL, False); blauw_raam(p, 2.55, 1.0, .95, 2.2, HEMEL, False); klimmer(p, -2.45, 0, 2.6, rng, 2.4)
    for x in (.2, 3.3): p.cyl((x, 1.35, 0), (x, 1.35, 2.5), .06, "wood", "#c79a66", 8)
    p.boxes([(x - .04, x + .04, 0, 1.6, 2.50, 2.60) for x in np.linspace(.1, 3.4, 8)], "wood", "#c79a66", 0); p.box(0, 3.5, 1.30, 1.42, 2.40, 2.50, "wood", "#b98a52", .01); potten(p, ((3.25, .35, 1.1), (-.55, .4, 1.2)), rng); schoorsteen(p, 2.6, -3.6, 3.3); kat(p, -.5, -.5 + .37, 3.62 + .02, "#f2efe6")
    return p


def wit3(rng):
    """Under the dome: a cube with a round door and two small windows. The dome itself is another part, because it gives way."""
    p = Part(); b = 6.6; doos(p, b, 3.4, [boog(0, 1.5, .02, 2.55), boog(-2.15, .8, 1.0, 2.2), boog(2.15, .8, 1.0, 2.2)], rand=.0, dak=False); y = -.16
    huizen.kamer(p, -.75, .75, .02, 2.55, y - .06); p.box(-.75, 0 - .02, y - .04, y + .04, .02, 1.95, "gloss", BLAUW, .01); p.box(.02, .75, y - .04, y + .04, .02, 1.95, "gloss", BLAUW, .01); p.box(-.75, .75, y - .02, y + .06, 1.92, 2.0, "paint", WHITE, .01)
    for s in (-1, 1): p.ball((s * .12, y + .08, 1.0), .045, "gloss", GOLD, 10, 6); huizen.kamer(p, s * 2.15 - .4, s * 2.15 + .4, 1.0, 2.2, y); p.box(s * 2.15 - .03, s * 2.15 + .03, y, y + .06, 1.0, 2.2, "paint", BLAUW, 0); p.box(s * 2.15 - .4, s * 2.15 + .4, y, y + .06, 1.62, 1.68, "paint", BLAUW, 0)
    for w, z0, z1, x in ((1.5, .02, 2.55, 0), (.8, 1.0, 2.2, -2.15), (.8, 1.0, 2.2, 2.15)): o = boog(x, w + .16, z0, z1 + .08)[1:]; p.pipe(np.array([(u, .02, v) for u, v in o] + [(x - w / 2 - .08, .02, z0)]), .055, "paint", BLAUW if w < 1 else HEMEL, 8)
    # the rim the dome stands in
    p.lathe([(2.62, 3.36), (2.62, 3.62), (2.55, 3.68), (2.42, 3.68), (2.40, 3.40)], "paint", KALK, 48, (0, -2.35, 0)); potten(p, ((-1.2, .4, 1.15), (1.2, .4, 1.15)), rng); lampje(p, 1.05, 2.45)
    return p


def kap(rng):
    """The dome: z 0 is where it begins. Blue as the sea, shiny, with ribs."""
    p = Part(); R = PLAN.get("kap", 2.35); t = np.linspace(0, PI / 2, 15); p.lathe([(R * math.cos(u) + 1e-4, .10 + 2.02 * math.sin(u)) for u in t][::1], "gloss", BLAUW, 48, hard=80); p.lathe([(R, -.15), (R, .10)], "gloss", BLAUW, 48)
    for k in range(8):
        a = k * PI / 4; p.pipe(np.array([(R * 1.004 * math.cos(u) * math.cos(a), R * 1.004 * math.cos(u) * math.sin(a), .10 + 2.03 * math.sin(u)) for u in np.linspace(.02, PI / 2 - .10, 12)]), .035, "gloss", HEMEL, 6)
    p.lathe([(.26, 2.08), (.24, 2.16), (0, 2.18)], "gloss", "#ffffff", 20); return p


def wit4(rng, kleur="#f3c9bd", deurk="#c8453a"):
    """Two storeys, so high that its roof is a terrace of the next street."""
    p = Part(); e = 3.0; upright(p, rect(-e, e, 0, 6.0), [rect(-2.2, -1.1, .02, 2.35), rect(.2, 1.2, .95, 2.2), rect(1.65, 2.45, .95, 2.2), rect(-.65, .65, 3.15, 5.25), rect(-2.35, -1.45, 3.8, 5.0), rect(1.45, 2.35, 3.8, 5.0)], 0., .30, "paint", kleur); p.box(-e, e, -D, -.29, 0, 6.0, "paint", kleur, 0)
    deur(p, -1.65, 1.1, .02, 2.35, deurk, True, -.14); blauw_raam(p, .7, 1.0, .95, 2.2, BLAUW, False); blauw_raam(p, 2.05, .8, .95, 2.2, BLAUW, False); blauw_raam(p, -1.9, .9, 3.8, 5.0); blauw_raam(p, 1.9, .9, 3.8, 5.0); raam(p, -.65, .65, 3.15, 5.25, BLAUW, 1, .7, None, -.12)
    p.box(-1.35, 1.35, 0, 1.0, 2.95, 3.10, "paint", WHITE, .02); huizen.hek(p, -1.3, 1.3, .95, 3.10, .95, BLAUW, .15, .93)
    for x in (-1.2, 1.2): p.pipe(curve([(x, .02, 2.45), (x, .30, 2.55), (x, .60, 2.95)], 6), .06, "paint", WHITE, 7)
    p.box(-e, e, -.02, .07, 2.92, 3.05, "paint", WHITE, .01); p.box(-e, e, -.02, .10, 5.80, 6.0, "paint", WHITE, .02); dakterras(p, rng); lampje(p, -.85, 2.1); klimmer(p, 2.8, 0, 2.5, rng, .9, -1); return p


def dakterras(p, rng):
    """On the roof of a tall house: slabs, a rim with flowers, two chairs. The back stays open: there lies the street above."""
    p.box(-2.95, 2.95, -D, -.02, 5.985, 6.004, "stone", "#d0c8b8", 0); p.box(-3.0, 3.0, -.28, .0, 6.0, 6.42, "paint", KALK, .05)
    for s in (-1, 1): p.box(s * 3.0 - (.26 if s > 0 else 0), s * 3.0 + (.26 if s < 0 else 0), -3.6, -.2, 6.0, 6.42, "paint", KALK, .05)
    bloembak(p, -2.2, 2.2, -.24, -.04, 6.38, .14, rng, KALK, ROZE + ("#ffffff",), .7)


def wit5(rng):
    """Small and yellow as butter."""
    p = Part(); doos(p, 5.2, 3.1, [rect(-1.75, -.65, .02, 2.3), boog(1.05, 1.3, .9, 2.35)], "#f4dc98"); deur(p, -1.2, 1.1, .02, 2.3, "#2f8f7a", True, -.14); huizen.kamer(p, .4, 1.7, .9, 2.35, -.16); p.box(1.02, 1.08, -.16, -.08, .9, 2.35, "paint", WHITE, 0); p.box(.4, 1.7, -.16, -.08, 1.62, 1.68, "paint", WHITE, 0)
    p.pipe(np.array([(u, .02, v) for u, v in boog(1.05, 1.44, .86, 2.42)[1:]] + [(1.05 - .72, .02, .86)]), .05, "paint", WHITE, 8); bloembak(p, .35, 1.75, .02, .30, .58, .22, rng, "#2f8f7a", ("#ffffff", "#ff5f8f"), .9); lampje(p, -.4, 2.05); potten(p, ((-2.25, .4, 1.1),), rng); schoorsteen(p, 1.6, -3.4, 3.1); return p


def wit6(rng):
    """The fish kitchen on the quay: a wide opening, a striped awning, a chalk board."""
    p = Part(); doos(p, 7.2, 3.3, [rect(-3.0, 1.2, .02, 2.5), rect(1.75, 2.85, .02, 2.35)]); deur(p, 2.3, 1.1, .02, 2.35, "#e8503a", True, -.14)
    p.box(-3.0, 1.2, -2.6, -2.5, 0, 2.5, "paint", "#f6e2b0", 0); p.box(-3.0, -2.9, -2.6, -.29, 0, 2.5, "paint", "#f6e2b0", 0); p.box(1.1, 1.2, -2.6, -.29, 0, 2.5, "paint", "#f6e2b0", 0); p.box(-3.0, 1.2, -2.6, -.02, 0, .03, "stone", "#c8643a", 0); p.box(-3.0, 1.2, -2.6, -.29, 2.42, 2.5, "paint", "#f6e2b0", 0)
    p.box(-2.8, .9, -.75, -.25, .02, .95, "paint", HEMEL, .02); p.box(-2.9, 1.0, -.85, -.15, .95, 1.02, "wood", "#d8a868", .01)
    for k in range(9): ell(p, (-2.6 + k * .40, -.5 + (k % 2) * .16, 1.07), (.17, .06, .05), ("#ff8a6a", "#8fc0e0", "#c8d4da")[k % 3], "gloss", 10, 6)
    for k in range(5): p.cyl((-2.4 + k * .75, -2.45, 1.55), (-2.4 + k * .75, -2.45, 1.95), .10, "gloss", ("#e8503a", "#ffd23f", "#35c48a", "#3aa6f0", "#ff7ab8")[k], 12)
    p.box(-2.8, 1.0, -2.5, -2.25, 1.47, 1.55, "wood", "#b98a52", 0); p.box(-1.6, -.2, -1.5, -.9, 2.36, 2.42, "glow", rgb("#ffd9a0"), 0)
    n = 14; x = np.linspace(-3.2, 1.4, n + 1)
    for k in range(n): c = "#ffffff" if k % 2 else "#2f74c8"; vel(p, np.array([[(x[k], .02, 2.85), (x[k + 1], .02, 2.85)], [(x[k], 1.55, 2.35), (x[k + 1], 1.55, 2.35)], [(x[k], 1.57, 2.12), (x[k + 1], 1.57, 2.12)]]), "fabric", c, (0, .4, 1)); vel(p, np.array([[(x[k], .02, 2.83), (x[k + 1], .02, 2.83)], [(x[k], 1.54, 2.33), (x[k + 1], 1.54, 2.33)], [(x[k], 1.55, 2.12), (x[k + 1], 1.55, 2.12)]]), "fabric", tone(c, .8), (0, -.4, -1))
    ell(p, (-.9, .10, 3.12), (.62, .07, .27), "#ff8a4a", "gloss", 20, 12); p.add("gloss", [(-1.42, .10, 3.12), (-1.80, .10, 3.38), (-1.72, .10, 3.12), (-1.80, .10, 2.86), (-1.50, .16, 3.12)], [(0, 1, 2), (0, 2, 3), (0, 4, 1), (0, 3, 4), (1, 4, 2), (2, 4, 3)], None, None, rgb("#ff8a4a")); p.ball((-.55, .165, 3.17), .045, "gloss", "#ffffff", 10, 6); p.ball((-.545, .20, 3.17), .022, "gloss", "#20261f", 8, 5); schoorsteen(p, 2.4, -3.6, 3.3); potten(p, ((3.2, .4, 1.1),), rng); return p


def wit7(rng):
    """Two storeys with a gallery of round arches upstairs; its roof belongs to the street above."""
    p = Part(); e, k = 3.5, "#f4efe4"; B = [boog(x, 1.35, 3.05, 5.2) for x in (-2.35, -.78, .78, 2.35)]
    upright(p, rect(-e, e, 0, 6.0), [rect(-.6, .6, .02, 2.4), rect(-2.75, -1.65, .95, 2.2), rect(1.65, 2.75, .95, 2.2)] + B, 0., .30, "paint", k); p.box(-e, e, -D, -.29, 0, 2.95, "paint", k, 0); p.box(-e, e, -D, -1.6, 2.95, 6.0, "paint", "#bcd8ea", 0)
    for s in (-1, 1): p.box(s * e - (.25 if s > 0 else 0), s * e + (.25 if s < 0 else 0), -1.6, -.29, 2.95, 6.0, "paint", k, 0)
    p.box(-e + .26, e - .26, -1.6, -.29, 5.75, 5.99, "paint", k, 0); huizen.hek(p, -3.1, 3.1, -.14, 3.0, .85, BLAUW, .15); deur(p, 0, 1.2, .02, 2.4, "#2f8f7a", True, -.14); blauw_raam(p, -2.2, 1.1, .95, 2.2, "#2f8f7a", False, True, rng); blauw_raam(p, 2.2, 1.1, .95, 2.2, "#2f8f7a", False, True, rng)
    for x in (-1.57, 1.57): vlak(p, x, -1.6, 1.0, 3.2, 5.0, 1)
    p.box(-e, e, -.02, .08, 2.86, 3.0, "paint", WHITE, .01); dakterras(p, rng); lampje(p, .95, 2.15); return p


# ------------------------------------------------------------------ what stands about
def kruik(n):
    def maak(rng):
        p = Part(); c = ("#c8643a", "#f2efe6")[n]; p.lathe([(0, 0), (.26, 0), (.44, .32), (.46, .62), (.30, .92), (.24, 1.0), (.31, 1.10), (.25, 1.10), (.20, 1.0), (0, .95)], "paint", c, 24)
        if n: p.lathe([(.462, .54), (.468, .60), (.465, .66)], "gloss", BLAUW, 24)
        for s in (-1, 1): p.pipe(curve([(s * .25, 0, 1.0), (s * .50, 0, .92), (s * .43, 0, .66)], 8), .035, "paint", c, 7)
        groen(p, (-.55, -.5, 1.0), (.55, .5, 1.95), 170, rng, .15, droop=.4); bloesem(p, (-.55, -.1, 1.15), (.55, .55, 2.0), 90, rng, ROZE if n == 0 else ("#ffffff", "#ffd23f", "#ff8a2e"), 1.4); return p
    return maak


def witbank(rng):
    p = Part(); p.box(-1.1, 1.1, -.42, .10, 0, .44, "paint", KALK, .06); p.box(-1.1, 1.1, -.55, -.36, 0, .95, "paint", KALK, .06)
    for k, c in enumerate((BLAUW, "#ffffff", "#ffd23f", HEMEL)): p.box(-1.0 + k * .51, -.53 + k * .51, -.36, .06, .44, .53, "fabric", c, .03)
    return p


def tafel(rng):
    p = Part(); p.put(table(.55, .74, "#ffffff"), [(0, 0, 0)])
    for k in range(3): a = k * 2 * PI / 3 + .4; p.put(chair(HEMEL if k % 2 else BLAUW, "#c79a66"), [(math.cos(a) * 1.02, math.sin(a) * 1.02, 0)], yaw=a + PI)
    p.put(parasol("#ffffff", BLAUW, 1.75, 2.6), [(0, 0, 0)]); p.cyl((.12, .1, .74), (.12, .1, .90), .035, "gloss", "#ff9a3a", 8); ell(p, (-.2, -.05, .80), (.13, .13, .06), "#ffd23f", "gloss", 12, 8); return p


def put_(rng):
    """The well on the little square, with an old olive tree beside it."""
    p = Part(); p.lathe([(1.0, 0), (1.02, .70), (1.08, .78), (1.08, .86), (.80, .86), (.78, .3)], "paint", KALK, 28); p.lathe([(.80, .45), (0, .45)], "gloss", "#3a8fc0", 28)
    for s in (-1, 1): p.box(s * .92 - .08, s * .92 + .08, -.08, .08, .8, 2.35, "wood", "#a87a4a", .01)
    p.cyl((-1.05, 0, 2.2), (1.05, 0, 2.2), .07, "wood", "#c79a66", 10); p.pipe(np.array([(0, 0, 2.2), (0, 0, 1.35)]), .02, "fabric", "#e8dcc0", 6); p.lathe([(0, 1.0), (.14, 1.0), (.19, 1.33), (.17, 1.33), (0, 1.05)], "paint", BLAUW, 14)
    return p


def onder(p, m, h, n, rng):
    """Leaves on the underside as well: a child stands below it and must not see the heart. (gereed.groen turns its lower leaves up.)"""
    q = Part(); h = np.array(h); groen(q, -h, h, n, rng, .17, ("#7f9468", "#6a8054", "#8a9f74")); p.put(q, [tuple(m)], R=np.diag([1., -1., -1.]))


def olijf(rng):
    """An old olive tree: a thick twisted stem, silver leaves."""
    p = Part(); stam = curve([(0, 0, 0), (.12, .05, .6), (-.08, .10, 1.2), (.05, 0, 1.75)], 12)
    for a in (0, 2.1, 4.2): p.sweep(np.array([s + [.13 * math.cos(a + k * .22), .13 * math.sin(a + k * .22), 0] for k, s in enumerate(stam)]), circle(0, 0, .17, 9), "bark", "#8a7a64", scale=np.linspace(1.35, .75, len(stam)))
    for k in range(6):
        a, u = k * PI / 3 + .3, rng.uniform(1.0, 1.5); e = np.array([math.cos(a) * u, math.sin(a) * u, 2.5 + rng.uniform(-.2, .5)]); p.pipe(curve([(0, 0, 1.65), tuple(e * [.5, .5, 1] - [0, 0, .5]), tuple(e)], 7), .055, "bark", "#8a7a64", 6)
        groen(p, e - [.85, .85, .45], e + [.85, .85, .75], 420, rng, .17, ("#7f9468", "#98ab84", "#b3c2a2", "#6a8054"))
        hart(p, e - [.85, .85, .45], e + [.85, .85, .75], "#647850", .56); onder(p, e + [0, 0, .28], (.62, .62, .34), 150, rng)
    hart(p, (-1.0, -1.0, 2.6), (1.0, 1.0, 3.7), "#647850", .56); onder(p, (0, 0, 3.24), (.72, .72, .36), 200, rng); groen(p, (-1.0, -1.0, 2.6), (1.0, 1.0, 3.7), 520, rng, .17, ("#7f9468", "#98ab84", "#b3c2a2", "#6a8054")); return p


def poort(rng):
    """The gate to the square on the rim: two pillars and a high wall with five openings for the bells. It looks at the harbour and at the square alike."""
    p = Part(); e = 4.15; om = [(-e, 0), (-2.65, 0), (-2.65, 2.2)] + [(2.65 * math.cos(u), 2.2 + 1.45 * math.sin(u)) for u in np.linspace(PI, 0, 17)][1:-1] + [(2.65, 2.2), (2.65, 0), (e, 0), (e, 5.3), (3.0, 5.5)] + [(3.0 * math.cos(u), 5.5 + 2.1 * math.sin(u)) for u in np.linspace(0, PI, 21)][1:-1] + [(-3.0, 5.5), (-e, 5.3)]
    gat = [boog(x, .82, 4.15, 5.35 + h) for x, h in ((-3.3 + .0, -.15), (-1.55, .35), (0, 1.0), (1.55, .35), (3.3, -.15))]
    upright(p, np.array(om), gat, .45, .90, "paint", KALK); p.pipe(np.array([(x, 0, z) for x, z in om[om.index((3.0, 5.5)):om.index((-3.0, 5.5)) + 1]]), .22, "paint", BLAUW, 10)
    for x, h in ((-3.3, -.15), (-1.55, .35), (0, 1.0), (1.55, .35), (3.3, -.15)): p.cyl((x - .45, 0, 5.02 + h), (x + .45, 0, 5.02 + h), .045, "wood", "#7a5a3c", 8)
    for s in (-1, 1):
        p.box(s * 3.4 - .85, s * 3.4 + .85, -.55, .55, 0, .5, "paint", KALK2, .05)
        for y in (.46, -.46): ell(p, (s * 3.4, y, 2.9), (.32, .05, .32), BLAUW, "gloss", 20, 10); ell(p, (s * 3.4, y * 1.08, 2.9), (.17, .05, .17), "#ffd23f", "gloss", 16, 8)
    klimmer(p, -2.95, 0, 3.3, rng, 1.2, -1); return p


def klok(rng):
    """One bell; z 0 is where it hangs."""
    p = Part(); p.lathe([(0, -.42), (.10, -.44), (.25, -.56), (.30, -.56), (.22, -.44), (.18, -.22), (.10, -.10), (0, -.08)], "gloss", "#e8b23a", 24, hard=40); p.cyl((0, 0, -.10), (0, 0, .03), .035, "paint", "#262c31", 8); p.ball((0, 0, -.56), .065, "gloss", "#8a6a2a", 10, 6); return p


def molen(rng):
    """A white mill with a cap of reed; its sails are another part. It looks along y."""
    p = Part(); p.lathe([(2.55, -1.2), (2.5, 0), (2.2, 6.4), (2.3, 6.5), (2.3, 6.75), (0, 6.75)], "paint", KALK, 40, hard=30); p.lathe([(2.62, 6.70), (2.55, 6.82), (.12, 9.0), (0, 9.05)], "fabric", "#c8a860", 32, hard=50); p.lathe([(0, 6.72), (2.62, 6.70)], "fabric", "#a88a48", 32)
    for k in range(3): p.lathe([(2.62 - k * .72, 6.76 + k * .63), (2.66 - k * .72, 6.70 + k * .63), (2.50 - k * .72, 6.90 + k * .63)], "fabric", "#b0904c", 32)
    q = Part(); q.box(-.55, .55, 2.30, 2.52, 0, 2.2, "gloss", BLAUW, .02); q.box(-.68, .68, 2.25, 2.48, 0, 2.34, "paint", WHITE, .02); p.merge(q)
    for a, z in ((.9, 2.6), (-.9, 4.2), (0, 4.6), (2.4, 3.0), (-2.4, 3.6)):
        r = 2.42 - z * .047; q = Part(); q.box(-.36, .36, r - .08, r + .05, z, z + .85, "paint", BLAUW, .02); huizen.kamer(q, -.27, .27, z + .08, z + .77, r + .055); p.put(q, [(0, 0, 0)], yaw=a)
    p.cyl((0, 1.6, 7.15), (0, 3.15, 7.15), .14, "wood", "#8a6a48", 12); return p


def wieken(rng):
    """Twelve poles with little three-cornered sails; it turns round y, 0 is its hub."""
    p = Part(); p.cyl((0, -.15, 0), (0, .30, 0), .24, "wood", "#7a5a3c", 14); n, L = 12, 3.5; E = [np.array([math.cos(k * 2 * PI / n), 0, math.sin(k * 2 * PI / n)]) for k in range(n)]
    for k, e in enumerate(E):
        p.cyl((0, .05, 0), tuple(e * L + [0, .05, 0]), .035, "wood", "#b98a52", 7); f = E[(k + 1) % n]; a, b, c = e * .9 + [0, .06, 0], e * (L - .1) + [0, .06, 0], (e * .45 + f * .55) * (L * .80) + [0, -.18, 0]
        if k % 2 == 0 or True: col = "#ffffff" if k % 3 else HEMEL; P = np.array([a, b, c]); p.add("fabric", P, [(0, 1, 2)], None, None, rgb(col)); p.add("fabric", P, [(0, 2, 1)], None, None, rgb(tone(col, .94)))
        p.pipe(np.array([e * L + [0, .05, 0], f * L + [0, .05, 0]]), .010, "fabric", "#d8c9a0", 4)
        p.pipe(np.array([e * L + [0, .05, 0], (0, .95, 0)]), .008, "fabric", "#d8c9a0", 4)
    p.cyl((0, .2, 0), (0, .95, 0), .05, "wood", "#8a6a48", 8); return p


def cabine(rng):
    """The cabin that goes up the wall: z 0 is its floor, it looks along y, down over the harbour. Open to the front, so that he sees everything."""
    p = Part(); w, d = 1.15, 1.0; p.box(-w, w, -d, d, -.14, .0, "wood", "#c79a66", .02)
    for x in (-w + .06, w - .06):
        for y in (-d + .06, d - .06): p.box(x - .05, x + .05, y - .05, y + .05, 0, 2.35, "paint", WHITE, .015)
    for y in (-d + .03, d - .03): p.box(-w, w, y - .03, y + .03, .05, .85, "gloss", BLAUW, .02)
    p.box(-w + .0, -w + .06, -d, d, .05, .85, "gloss", HEMEL, .02)
    P = np.array([[(x, y, 2.35 + .42 * math.sqrt(max(0, 1 - (x / (w + .14)) ** 2))) for y in (-d - .14, d + .14)] for x in np.linspace(-w - .14, w + .14, 15)]); vel(p, P, "gloss", BLAUW, (0, 0, 1)); vel(p, P - [0, 0, .04], "paint", WHITE, (0, 0, -1))
    for y in (-d - .12, d + .12): p.pipe(np.array([q[0] * [1, 0, 1] + [0, y, 0] for q in P]), .05, "paint", WHITE, 8)
    p.ball((0, 0, 2.95), .13, "gloss", GOLD); p.cyl((0, 0, 2.75), (0, 0, 2.9), .03, "gloss", GOLD, 8); p.box(-.9, .9, -d + .1, -d + .45, .32, .42, "wood", "#d8a868", .02); return p


def spoor(rng):
    """The two rails of the cabin, from the harbour to the rim, on white trestles; in world directions round the middle of the harbour, z above the sea."""
    p = Part(); mx, my = PLAN["mid"]; a, b = [np.array([q[0] - mx, q[1] - my, q[2]]) for q in PLAN["rope"]]; d = b - a; f = unit(np.array([d[0], d[1], 0])); s = np.array([-f[1], f[0], 0]); a2, b2 = a - d * .01, b + d * .012
    for k in (-1, 1): p.sweep(np.array([a2 + s * .55 * k - [0, 0, .32], b2 + s * .55 * k - [0, 0, .32]]), rrect(-.06, .06, -.09, .09, .02, 1), "steel", "#d8dde0", up=(0, 0, 1))
    n = int(np.linalg.norm(d) / 1.2)
    for k in range(n): q = a + d * (k + .5) / n - [0, 0, .44]; p.sweep(np.array([q - s * .8, q + s * .8]), rrect(-.09, .09, -.06, .06, .01, 1), "wood", "#8a6a48", up=(0, 0, 1))
    for k in range(1, 12):
        q = a + d * k / 12 - [0, 0, .5]
        for e in (-1, 1): p.sweep(np.array([q + s * .62 * e, q + s * .78 * e - [0, 0, 3.4]]), rrect(-.16, .16, -.16, .16, .05, 2), "paint", KALK, up=tuple(f))
        p.sweep(np.array([q - s * .85, q + s * .85]), rrect(-.16, .16, -.14, .10, .05, 2), "paint", KALK, up=(0, 0, 1))
    p.pipe(np.array([a - [0, 0, .20], b - [0, 0, .20]]), .025, "steel", "#4a5258", 6); return p


def glijbaan(rng):
    """The slide: a smooth trough, white outside and blue in it, on posts; round the middle of the harbour, z above the sea."""
    p = Part(); mx, my = PLAN["mid"]; L = np.array([(x - mx, y - my, z) for x, y, z in PLAN["slide"]]); g = np.gradient(L, axis=0); f = unit(g); s = unit(np.cross(f, [0, 0, 1.])); u = np.cross(s, f); bend = np.gradient(unit(g * [1, 1, 0]), axis=0); lean = np.clip((bend * s).sum(1) * 3.4, -.42, .42)
    for _ in range(12): lean = np.convolve(np.r_[lean[0], lean, lean[-1]], [.25, .5, .25], "valid")
    s2 = s * np.cos(lean)[:, None] - u * np.sin(lean)[:, None]; u2 = np.cross(s2, f); t = np.linspace(-1.35, 1.35, 13); R = .78
    G = L[:, None] + s2[:, None] * (R * np.sin(t))[None, :, None] + u2[:, None] * (R * (1 - np.cos(t)) - .10)[None, :, None]; O = L[:, None] + s2[:, None] * ((R + .07) * np.sin(t))[None, :, None] + u2[:, None] * (R * (1 - np.cos(t)) - .17 + .02 * np.abs(t))[None, :, None]
    c = np.tile(np.array(rgb("#4aa8ea")), (len(L) - 1, 12, 1)).astype(float); c[:, 5:7] = np.array(rgb("#bfe6ff")); vel(p, G, "gloss", c, u2[:, None].repeat(13, 1)); vel(p, O, "gloss", "#ffffff", -u2[:, None].repeat(13, 1))
    for e in (0, -1): p.pipe((G[:, e] + O[:, e]) / 2, .075, "gloss", "#ffd23f", 8)
    for k in range(9, len(L) - 6, 11):
        m = L[k] - u2[k] * .2
        for e in (-1, 1): p.cyl(tuple(m + s[k] * .28 * e), tuple(m + s[k] * .75 * e - [0, 0, 5.2]), .085, "paint", WHITE, 9)
    # an arch where it begins
    q, w = L[2], s[2]; p.pipe(np.array([q + w * 1.15 * math.cos(v) + np.array([0, 0, 2.3 * math.sin(v) - .2]) for v in np.linspace(0, PI, 19)]), .13, "gloss", "#ffd23f", 10); return p


def boot(wit, rand):
    return lambda rng: bootromp(Part(), wit, rand, rng)


NAMEN = {"Wit1": wit1, "Wit2": wit2, "Wit3": wit3, "Wit4": wit4, "Wit5": wit5, "Wit6": wit6, "Wit7": wit7, "Koepelkap": kap, "Kruik1": kruik(0), "Kruik2": kruik(1), "Witbank": witbank, "Tafel": tafel, "Put": put_, "Olijf": olijf, "Klokpoort": poort, "Dorpsbel": klok, "Molen": molen, "Molenwiek": wieken,
         "Cabine": cabine, "Cabinespoor": spoor, "Glijgoot": glijbaan, "Bovenplein": bovenplein, "Witboot1": boot("#ffffff", "#1f5fb8"), "Witboot2": boot("#6fb0e0", "#ffffff"), "Witboot3": boot("#ffffff", "#e8503a"), "Witkotter": lambda r: kotter(r, "#1f5fb8", "#ffffff")}


def alle(parts):
    for k, (n, f) in enumerate(NAMEN.items()): parts[n] = f(np.random.default_rng(900 + k))
    for k, (n, q) in enumerate(rijen().items()): parts[n] = rij(q[0], q[1], q[2], np.random.default_rng(1000 + k), q[3], q[4])


def dorp(ps, grond):
    """The whole village, for a picture: with the ground from tmp/koepelgrond.json."""
    G = json.load(open(grond)); mx, my = G["mid"]; g = G["ground"]; w = g["w"]; H = np.array(g["h"]).reshape(-1, w); n = H.shape[0]
    X, Y = np.meshgrid(g["x"] - mx + g["d"] * np.arange(w), g["y"] - my + g["d"] * np.arange(n)); q = Part(); vel(q, np.stack([X, Y, H], -1), "turf", "#8f9a6a", (0, 0, 1)); vel(q, np.array([[(-200, -200, 0), (-200, 200, 0)], [(300, -200, 0), (300, 200, 0)]]), "gloss", "#1f6fa8", (0, 0, 1))
    maak = {}
    def zet_(naam, x, y, z, yaw):
        nieuw = naam not in maak
        if nieuw: maak[naam] = to_blender(ps[naam].pack(), naam, material)
        place(maak[naam], x, y, z, yaw, copy=not nieuw)
    place(to_blender(q.pack(), "grond", material), 0, 0, 0, 0)
    # `place` turns a part that looks along y to a direction: yaw counts from y
    for m in list(rijen()) + ["Bovenplein", "Cabinespoor", "Glijgoot"]: zet_(m, 0, 0, 0, 0)
    q90 = -PI / 2
    for h in G["houses"]: o = pol(h["r"], h["a"], h["z"]); zet_(h["m"], *o, -h["a"] + q90)
    for d in G["domes"]: zet_("Koepelkap", d["x"] - mx, d["y"] - my, d["z"], 0)
    for t in G["things"]:
        if t["m"] in ps: zet_(t["m"], t["x"] - mx, t["y"] - my, t["z"], t["yaw"] + q90)
    for b in G["boats"]: zet_(b["m"], b["x"] - mx, b["y"] - my, 0, b["yaw"])
    for a in G["mills"]: zet_("Molen", a[0] - mx, a[1] - my, a[2], a[3] + q90); f = (math.cos(a[3]), math.sin(a[3])); zet_("Molenwiek", a[0] - mx + f[0] * 3.05, a[1] - my + f[1] * 3.05, a[2] + 7.15, a[3] + q90)
    o = pol(G["poort"], 0, ROWS[-1]["z"]); zet_("Klokpoort", *o, q90)
    for x, h in ((-3.3, -.15), (-1.55, .35), (0, 1.0), (1.55, .35), (3.3, -.15)): zet_("Dorpsbel", o[0], o[1] - x, o[2] + 5.0 + h, q90)
    c = np.array(G["rope"]); m = c[0] + (c[1] - c[0]) * .45; zet_("Cabine", m[0] - mx, m[1] - my, m[2], -(-1.16) + q90); zet_("Put", *pol(ROWS[4]["r"] + 5.4, 0, ROWS[4]["z"]), q90); zet_("Olijf", *pol(ROWS[4]["r"] + 5.6, .062, ROWS[4]["z"]), 0)


if __name__ == "__main__":
    ps = Parts(); alle(ps)
    if "--fbx" in sys.argv: export(ps, fbx=True)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects): bpy.data.objects.remove(o)
        stage(); out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True); wat = sys.argv[sys.argv.index("--foto") + 2]
        if wat == "delen":
            for k in range(7): place(to_blender(ps["Wit%d" % (k + 1)].pack(), "w%d" % k, material), (k - 3) * 8.0, 0, 0)
            place(to_blender(ps["Koepelkap"].pack(), "kap", material), -8.0, -2.35, 3.42)
            for k, (n, x, y) in enumerate((("Kruik1", -14, 5), ("Kruik2", -12, 5), ("Witbank", -8.5, 5), ("Tafel", -4, 6), ("Put", 1, 6), ("Olijf", 5, 6), ("Cabine", 10, 6), ("Witboot1", 15, 7), ("Witkotter", 22, 7))): place(to_blender(ps[n].pack(), n, material), x, y, 0)
            place(to_blender(ps["Klokpoort"].pack(), "poort", material), -36, 0, 0); place(to_blender(ps["Molen"].pack(), "molen", material), -46, 0, 0); place(to_blender(ps["Molenwiek"].pack(), "wiek", material), -46, 3.05, 7.15)
            shoot(out / "koepel1.jpg", (-10, 30, 7), (-10, 0, 2.6), 30, (2000, 900), 24); shoot(out / "koepel2.jpg", (12, 28, 7), (12, 0, 2.2), 30, (2000, 900), 24); shoot(out / "koepel3.jpg", (-41, 24, 5), (-41, 0, 4), 32, (1600, 1000), 24)
        else:
            dorp(ps, sys.argv[sys.argv.index("--foto") + 3])
            shoot(out / "dorp1.jpg", (75, 10, 30), (-30, 0, 24), 30, (2000, 1200), 24); shoot(out / "dorp2.jpg", (-20, 8, 3.2), (-48, -6, 16), 24, (2000, 1200), 24); shoot(out / "dorp3.jpg", (-75, 42, 47.5), (-20, -16, 12), 22, (2000, 1200), 24); shoot(out / "dorp4.jpg", (-10, 90, 70), (-55, 0, 22), 30, (2000, 1200), 24)
