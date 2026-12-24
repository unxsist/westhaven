"""What stands on his meadow: the pole with the nest of the storks, and the open stable with the hay. Made like the things of Dino-eiland (Tools/dino/props.py), written to Art/Dieren as dier_<name>.

    blender -b --factory-startup --disable-autoexec --python Tools/dieren/spullen.py -- <names|all> [--draft] [--look]"""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), "dino")]
from props import *  # noqa: F401,F403,E402
import props as P0  # noqa: E402

P0.OUT = os.path.join(kit.ROOT, "Art", "Dieren")
OAK, STRAW = (.52, .37, .23), (.82, .68, .36)


def twigs(fld, c, r0, r1, z0, z1, n, thick, seed):
    r_ = np.random.RandomState(seed)
    for i in range(n):
        a, r = r_.uniform(0, 2 * np.pi), r_.uniform(r0, r1)
        z = r_.uniform(z0, z1)
        L, off = r_.uniform(.25, .50), r_.uniform(-.28, .28)
        pts = []
        for t in np.linspace(-1, 1, 5):
            b = a + t * L
            pts.append((c[0] + math.cos(b) * (r + off * t * .35), c[1] + math.sin(b) * (r + off * t * .35), c[2] + z + .06 * t * math.sin(i * 1.3) + .012 * math.sin(t * 9 + i)))
        k = r_.uniform(.7, 1.25)
        fld.tube(pts, np.linspace(1., .5, 5) * thick * r_.uniform(.7, 1.3), Mat((.47 * k, .36 * k, .25 * k), .88, grain=.20, bump=lambda P: F(.0016) * NOISE.fbm(P * F(70), 2)))


def paal(A, los=False):
    """A high pole, a cartwheel on it and a nest that is a little bigger every year. The storks stand at 6.6 m. los: only the wheel and the nest on a short post, for the ridge of a church; there they stand at .50 m."""
    up = -6.10 if los else 0.
    f = geo.Field()
    log(f, (0, 0, -1.6 if los else -.5), (0, 0, 6.16 + up), .115, bark(OAK, 2, .8, .004), disp=.05)
    for i in range(4):
        a = i * np.pi / 2 + .4
        d = np.array((math.cos(a), math.sin(a), 0))
        f.cap(d * .06 + (0, 0, 5.45 + up), d * .52 + (0, 0, 6.10 + up), .036, .032, grain(OAK, 2, 1.2), k=0.)
    A.sculpt(f, .017, 5200, weights=ONE)
    w = geo.Field()
    iron = Mat((.20, .17, .15), .55, metal=.6, grain=.15)
    w.ring((0, 0, 6.18 + up), .70, .036, grain(OAK, 0, 1.4))
    w.ring((0, 0, 6.18 + up), .735, .014, iron)
    for i in range(8):
        a = i * np.pi / 4
        w.cap((0, 0, 6.18 + up), (.70 * math.cos(a), .70 * math.sin(a), 6.18 + up), .028, .022, grain(OAK, 0, 1.4))
    w.cap((0, 0, 6.10 + up), (0, 0, 6.28 + up), .085, .070, grain(OAK, 2, 1.4))
    A.sculpt(w, .010, 5200, weights=ONE)
    t = geo.Field()
    twigs(t, (0, 0, 6.22 + up), .46, .80, .00, .40, 170, .017, 5)
    A.sculpt(t, .0085, 22000, weights=ONE, keep=.002)

    def straw(P, N, o):
        a, b = NOISE.fbm(P * np.float32((60, 9, 30)) + 2, 3), NOISE.fbm(P * np.float32((9, 60, 30)) + 8, 3)
        o["rgb"][:] = lin((.78, .66, .40)) * (1 + .45 * np.where(NOISE(P * F(6)) > 0, a, b))[:, None]
        o["rough"][:] = .92
    s = geo.Field()
    s.ell((0, 0, 6.44 + up), (.62, .62, .14), Mat((1, 1, 1), .92, detail=straw, grain=.1, bump=lambda P: F(.010) * NOISE.fbm(P * np.float32((40, 12, 30)), 2)), disp=lambda P: F(.022) * NOISE(P * F(8)))
    A.sculpt(s, .014, 2400, weights=ONE)


def nest(A):
    paal(A, True)


def stal(A):
    """An open stable of round poles with a roof of thatch: 9 m wide, 5.4 m deep, 4.6 m high. Its open side is -Y. Hay, a manger, a lantern on a hook."""
    pole, beam = bark(OAK, 2, .7, .005), grain(OAK, 0, .8)
    X, Y0, Y1, H0, H1, RZ = 4.2, -2.3, 2.3, 2.95, 2.55, 4.35
    f = geo.Field()
    for x in (-X, 0., X):
        log(f, (x, Y0, -.4), (x, Y0, H0), .125, pole, disp=.07)
        log(f, (x, Y1, -.4), (x, Y1, H1), .125, pole, disp=.07)
        log(f, (x, 0, H0 - .3), (x, 0, RZ - .12), .085, pole, disp=.07)
    for y, h in ((Y0, H0), (Y1, H1)):
        log(f, (-X - .45, y, h + .06), (X + .45, y, h + .06), .105, bark(OAK, 0, .7, .005), disp=.06)
    log(f, (-X - .55, 0, RZ - .10), (X + .55, 0, RZ - .10), .105, bark(OAK, 0, .7, .005), disp=.06)
    for x in (-X, 0., X):
        f.cap((x, Y0, H0 - .02), (x, Y1, H1 + .02), .075, .075, bark(OAK, 1, .7, .004))
        for q in (1, -1):
            if abs(x + q * .62) < X + .1:
                f.cap((x, Y0, H0 - .75), (x + q * .62, Y0, H0 + .02), .050, .046, pole)
    A.sculpt(f, .024, 15000, weights=ONE)
    # planks behind and at the sides, not one of them quite straight
    w = geo.Field()
    r_ = np.random.RandomState(9)
    for i in range(23):
        x = -X + .19 + i * (2 * X - .3) / 22
        w.box((x, Y1 + .13, 1.28 + r_.uniform(-.05, .05)), (.178, .022, 1.24), .010, grain(tuple(np.array(OAK) * r_.uniform(.80, 1.25)), 2, 1.1))
    for q in (1, -1):
        for i in range(8):
            y = Y1 - .22 - i * .37
            top = 2.35 - .13 * i
            w.box((q * (X + .13), y, top / 2 + .05), (.022, .172, top / 2), .010, grain(tuple(np.array(OAK) * r_.uniform(.80, 1.25)), 2, 1.1))
    A.sculpt(w, .020, 9000, weights=ONE, keep=.004)
    # the roof: thick thatch, cut round at its edges, a ridge of heather

    def thatch(P, N, o):
        s = P * np.float32((34, 5, 5))
        g = NOISE.fbm(s, 3)
        o["rgb"][:] = lin((.60, .49, .31)) * (1 + .55 * g + .25 * NOISE.fbm(P * F(1.4), 2))[:, None]
        mixc(o, (.33, .42, .17), .50 * ramp(NOISE.fbm(P * F(1.7) + 7, 4) + .30 * NOISE.fbm(P * F(13), 2) + .25 * N[:, 1], .05, .62))
        under = ramp(-N[:, 2], .1, .5)
        mixc(o, (.36, .27, .16), .6 * under)
        o["rough"][:] = .95

    def roof(P):
        x, y, z = np.abs(P[:, 0]), P[:, 1], P[:, 2]
        k = np.where(y < 0, (RZ - H0 - .10) / F(-Y0), (RZ - H1 - .10) / F(Y1)).astype(F)
        line = F(RZ + .16) - np.sqrt(y * y + F(.05)) * k                                             # the middle of the thatch
        d = np.abs(z - line) / np.sqrt(1 + k * k) - F(.17)
        edge = np.maximum(x - F(X + .75), np.maximum(-y - F(-Y0 + .78), y - F(Y1 + .70)))
        n = F(.028) * NOISE.fbm(P * np.float32((5, 2, 2)), 2)
        a, b = np.maximum(d + F(.10), 0), np.maximum(edge + F(.10), 0)
        return (np.minimum(np.maximum(d, edge) + F(.10), 0) + np.hypot(a, b) - F(.10) + n).astype(F)
    t = geo.Field()
    t.add(roof, (-X - 1.0, Y0 - 1.0, 2.0), (X + 1.0, Y1 + 1.0, RZ + .6), Mat((1, 1, 1), .95, detail=thatch, grain=.08, wash=.8, bump=lambda P: F(.016) * np.abs(NOISE.fbm(P * np.float32((40, 5, 5)), 3)).astype(F)))
    A.sculpt(t, .045, 9000, weights=ONE)
    h = geo.Field()

    def ridge(P, N, o):
        o["rgb"][:] = lin((.40, .27, .24)) * (1 + .5 * NOISE.fbm(P * F(24), 3))[:, None]
        mixc(o, (.55, .36, .48), .42 * ramp(NOISE.fbm(P * F(38) + 3, 2) + .35 * NOISE.fbm(P * F(3) + 9, 2), .0, .5))     # the last flowers of the heather
        o["rough"][:] = .95
    h.cap((-X - .72, 0, RZ + .20), (X + .72, 0, RZ + .20), .20, .20, Mat((1, 1, 1), .95, detail=ridge, grain=.1, bump=lambda P: F(.02) * NOISE.fbm(P * F(20), 3)))
    A.sculpt(h, .036, 2200, weights=ONE)
    # hay in two heaps, a manger, a bucket with apples
    s = geo.Field()

    def hay(P, N, o):
        a, b = NOISE.fbm(P * np.float32((30, 5, 14)) + 2, 3), NOISE.fbm(P * np.float32((5, 30, 14)) + 8, 3)
        o["rgb"][:] = lin(STRAW) * (1 + .60 * np.where(NOISE(P * F(3)) > 0, a, b))[:, None]
        mixc(o, (.56, .57, .28), .3 * ramp(NOISE.fbm(P * F(6) + 5, 3), .0, .5))
        o["rough"][:] = .95
    hm = Mat((1, 1, 1), .95, detail=hay, grain=.1, bump=lambda P: F(.020) * np.maximum(NOISE.fbm(P * np.float32((30, 5, 14)), 3), NOISE.fbm(P * np.float32((5, 30, 14)), 3)))
    s.ell((-2.6, 1.15, -.05), (1.35, .95, .85), hm, disp=lambda P: F(.10) * NOISE.fbm(P * F(2.4), 3))
    s.ell((-1.7, .55, -.10), (1.1, .9, .45), hm, disp=lambda P: F(.08) * NOISE.fbm(P * F(2.4), 3), k=.3)
    s.ell((2.4, 1.35, -.05), (1.0, .75, .55), hm, disp=lambda P: F(.08) * NOISE.fbm(P * F(2.4), 3))
    A.sculpt(s, .034, 7000, weights=ONE)
    m = geo.Field()
    for y in (.72, 1.18):
        m.box((2.55, y - .1, .60), (1.0, .028, .20), .010, grain(OAK, 0, 1.2))
    m.box((2.55, .85, .42), (1.0, .24, .026), .008, grain(OAK, 0, 1.2))
    for x in (1.62, 3.48):
        m.box((x, .85, .42), (.035, .26, .42), .010, grain(OAK, 2, 1.2))
    A.sculpt(m, .013, 2600, weights=ONE)
    ap = geo.Field()
    for i in range(20):
        c = (1.75 + r_.uniform(0, 1.6), .74 + r_.uniform(0, .24), .56 + r_.uniform(0, .10))
        ap.ell(c, (.050, .050, .046), Mat([(.80, .13, .10), (.62, .72, .20), (.90, .58, .16)][i % 3], .32, grain=.12))
    A.sculpt(ap, .010, 2200, weights=ONE)
    l_ = geo.Field()
    iron = Mat((.12, .11, .11), .5, metal=.6, grain=.1)
    l_.cap((X * .5, Y0 - .02, H0 - .02), (X * .5, Y0 - .30, H0 - .02), .012, .012, iron)
    l_.ring((X * .5, Y0 - .28, H0 - .12), .05, .008, iron, R=geo.rx(90))
    l_.box((X * .5, Y0 - .28, H0 - .20), (.085, .085, .016), .008, iron)
    l_.box((X * .5, Y0 - .28, H0 - .50), (.085, .085, .016), .008, iron)
    for a, b in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
        l_.cap((X * .5 + a * .075, Y0 - .28 + b * .075, H0 - .50), (X * .5 + a * .075, Y0 - .28 + b * .075, H0 - .20), .008, .008, iron)
    l_.box((X * .5, Y0 - .28, H0 - .35), (.062, .062, .125), .02, Mat((1., .82, .45), .25, grain=.02))
    A.sculpt(l_, .0068, 1800, weights=ONE)


VX, VY, VR = 4.6, 3.4, 1.7                     # half the pond, to the middle of the rim, and how round its corners are (IslandDierenWild.cpp knows them too)


def oever(t, off=0.):
    """A point on the rim, t from 0 to 1 all the way round, and which way is out."""
    a, b, r = VX - VR, VY - VR, VR + off
    parts = [(2 * b, 0), (np.pi / 2 * r, 1), (2 * a, 2), (np.pi / 2 * r, 3), (2 * b, 4), (np.pi / 2 * r, 5), (2 * a, 6), (np.pi / 2 * r, 7)]
    s = (t % 1.) * sum(p_[0] for p_ in parts)
    for L, k in parts:
        if s <= L:
            break
        s -= L
    q = k // 2
    sx, sy = [(1, 1), (-1, 1), (-1, -1), (1, -1)][q]
    if k % 2:
        w = q * np.pi / 2 + s / r
        return np.array((sx * a + r * math.cos(w), sy * b + r * math.sin(w))), w
    w = q * np.pi / 2
    o = np.array((math.cos(w), math.sin(w)))
    along = np.array((-math.sin(w), math.cos(w)))
    start = np.array([(a, -b), (a, b), (-a, b), (-a, -b)][q]) + o * r
    return start + along * s, w


def vijver(A):
    """A pond with a rim of field stones, 9.6 m by 7.2 m: reeds, lilies, and a little house on a post for the ducks. The water itself is drawn by the game, at .40 m."""
    r_ = np.random.RandomState(21)

    def stone(rgb, seed):
        def det(P, N, o):
            o["rgb"][:] = lin(rgb) * (1 + .34 * NOISE.fbm(P * F(9) + F(seed), 3) + .22 * NOISE(P * F(46) + F(seed)))[:, None]
            mixc(o, (.70, .72, .62), .55 * ramp(NOISE.fbm(P * F(7) + F(seed + 3), 2), .22, .36))                     # lichen
            mixc(o, (.30, .43, .15), .85 * ramp(NOISE.fbm(P * F(2.3) + 8, 3) + .42 * N[:, 2] - .15, .10, .34))      # moss on top
            mixc(o, (.17, .19, .13), .75 * ramp(-P[:, 2], -.36, -.10) * ramp(-(np.abs(P[:, 0]) / F(VX) + np.abs(P[:, 1]) / F(VY)), -1.6, -1.2))
            o["rough"][:] = .88
        return Mat((1, 1, 1), .88, detail=det, grain=.05, wash=1.1, bump=lambda P: F(.007) * NOISE.fbm(P * F(15) + F(seed), 3))
    tints = [(.52, .50, .46), (.60, .55, .47), (.45, .46, .47), (.56, .47, .40), (.63, .61, .56)]
    f = geo.Field()
    for z, n, high, thick, off in ((.02, 47, .145, .25, .02), (.23, 51, .125, .23, .0), (.41, 41, .075, .29, -.02)):
        t = r_.uniform(0, 1)
        wide = r_.uniform(.75, 1.25, n)
        wide /= wide.sum()
        for i in range(n):
            t += wide[i]
            (x, y), w = oever(t - wide[i] / 2, off + r_.uniform(-.03, .03))
            L = 29.2 * wide[i] / 2 * 1.03
            f.box((x, y, z + r_.uniform(-.02, .02)), (thick * r_.uniform(.9, 1.1), L, high * r_.uniform(.92, 1.12)), .062, stone(tuple(np.array(tints[r_.randint(5)]) * r_.uniform(.85, 1.15)), r_.uniform(0, 60)),
                  R=geo.rz(math.degrees(w)) @ geo.ry(r_.uniform(-5, 5)) @ geo.rx(r_.uniform(-4, 4)))
    A.sculpt(f, .026, 21000, weights=ONE, keep=.0005)

    # the bottom: mud with pebbles, dark towards the middle
    def mud(P, N, o):
        o["rgb"][:] = lin((.30, .27, .18)) * (1 + .5 * NOISE.fbm(P * F(3), 3))[:, None]
        mixc(o, (.47, .43, .34), .45 * ramp(NOISE.fbm(P * F(5), 3), .02, .50))
        mixc(o, (.56, .54, .48), .55 * ramp(NOISE(P * F(23) + 5), .52, .70))                   # a pebble here and there
        mixc(o, (.20, .30, .12), .6 * ramp(NOISE.fbm(P * F(1.6) + 4, 3), -.05, .45))
        o["rough"][:] = .8
    b = geo.Field()
    b.box((0, 0, -.14), (VX - .1, VY - .1, .17), .05, Mat((1, 1, 1), .8, detail=mud, grain=.1, bump=lambda P: F(.008) * NOISE.fbm(P * F(12), 2)))
    A.sculpt(b, .06, 900, weights=ONE)

    # lilies on the water, some with a flower
    pads = geo.Field()

    def pad(c, a):
        def det(P, N, o):
            d = P[:, :2] - np.float32(c)
            w = np.arctan2(d[:, 1], d[:, 0]) - F(a)
            r = np.hypot(d[:, 0], d[:, 1])
            o["rgb"][:] = lin((.20, .46, .14)) * (1 + .25 * np.cos(w * 11) ** 8 + .22 * NOISE.fbm(P * F(9), 2))[:, None]
            mixc(o, (.55, .62, .22), .6 * ramp(-r, -.03, -.0))
            mixc(o, (.50, .22, .16), .5 * ramp(-N[:, 2], -.2, .4))
            o["rough"][:] = .34
        return Mat((1, 1, 1), .34, detail=det, grain=.05)
    spots = []
    for cx, cy, m in ((2.35, -1.35, 7), (-.55, 1.75, 6), (-3.2, -1.2, 4)):
        for i in range(m * 9):
            r = r_.uniform(.17, .33)
            x, y = cx + r_.normal(0, .62), cy + r_.normal(0, .50)
            if abs(x) > VX - .75 or abs(y) > VY - .75 or any(math.hypot(x - u, y - v) < (r + q) * .97 for u, v, q in spots):
                continue
            spots.append((x, y, r))
            a = r_.uniform(0, 6.28)

            def fn(P, x=x, y=y, r=r, a=a):
                dx, dy = P[:, 0] - F(x), P[:, 1] - F(y)
                d, w = np.hypot(dx, dy), np.arctan2(dy, dx) - F(a)
                w = np.abs((w + np.pi) % (2 * np.pi) - np.pi)
                notch = np.where(w < F(.20), d * np.sin(F(.20) - w), F(-1)).astype(F)
                lift = F(.415) + F(.030) * (d / F(r)) ** 4
                return np.maximum(np.maximum(d - F(r), np.abs(P[:, 2] - lift) - F(.011)), notch).astype(F)
            pads.add(fn, (x - r - .03, y - r - .03, .38), (x + r + .03, y + r + .03, .47), pad((x, y), a), k=0.)
            if len([1 for s_ in spots if s_[2] > .28]) and sum(1 for s_ in spots if math.hypot(s_[0] - cx, s_[1] - cy) < 2.4) >= m:
                break
    A.sculpt(pads, .0105, 5200, weights=ONE, keep=.0005)
    fl = geo.Field()
    for i, (x, y, r) in enumerate(spots[::3]):
        rgb = [(.98, .93, .95), (.97, .66, .78), (.99, .94, .72)][i % 3]
        x, y = x + r * .7, y + r * .5
        for ring, (m, lean, L) in enumerate(((9, 26, .13), (8, 48, .115), (6, 68, .09))):
            for k in range(m):
                w = 360. * (k + .5 * (ring % 2)) / m
                R = geo.rz(w) @ geo.ry(-lean)
                d = R @ np.array((1., 0, 0))
                f0 = np.array((x, y, .43))
                fl.ell(f0 + d * L * .62, (L * .60, .034, .011), Mat(tuple(np.array(rgb) * (1. - .03 * ring)), .5, grain=.06), R=R)
        fl.ell((x, y, .485), (.030, .030, .030), Mat((.98, .74, .16), .6, grain=.3))
    A.sculpt(fl, .0075, 5600, weights=ONE, keep=.0005)

    # reeds and bulrushes in two corners
    re = geo.Field()
    for cx, cy, m, sx in ((3.45, 2.15, 30, .55), (-3.65, 1.75, 17, .40)):
        for i in range(m):
            x, y = cx + r_.normal(0, sx * .62), cy + r_.normal(0, sx * .5)
            x, y = np.clip(x, -VX + .42, VX - .42), np.clip(y, -VY + .42, VY - .42)
            h, a, bend = r_.uniform(.95, 1.75), r_.uniform(0, 6.28), r_.uniform(.05, .34)
            pts = [(x + math.cos(a) * bend * t ** 2.2, y + math.sin(a) * bend * t ** 2.2, .0 + h * t - .10 * bend * t ** 4) for t in np.linspace(0, 1, 7)]
            g = r_.uniform(.8, 1.2)
            green = Mat((.33 * g, .47 * g, .15 * g), .6, grain=.12)
            if i % 4 == 0:                                                                   # a bulrush: a stalk with a brown cigar
                re.tube(pts, np.linspace(.0125, .0085, 7), green)
                p_, q_ = np.array(pts[-2]), np.array(pts[-1])
                re.cap(p_, p_ + (q_ - p_) * .82, .030, .028, Mat((.33, .19, .10), .95, grain=.30, bump=lambda P: F(.002) * NOISE(P * F(300))))
            else:
                re.tube(pts, [.012, .017, .019, .018, .014, .009, .004], green)
    A.sculpt(re, .0082, 9000, weights=ONE, keep=.0004)

    # the house of the ducks, on a post, with a door, a roof of shingles and a plank down to the water
    h = geo.Field()
    X, Y, Z = -1.75, -.55, .72
    log(h, (X, Y, -.1), (X, Y, Z), .075, bark(OAK, 2, .8, .004), disp=.05)
    h.box((X, Y, Z), (.50, .44, .028), .010, grain(OAK, 0, 1.3))
    red = lambda k: grain((.62 * k, .20 * k, .14 * k), 2, 1.3, rough=.6)  # noqa: E731
    for q in (-1, 1):
        for i in range(5):
            h.box((X + q * .38, Y - .29 + i * .145, Z + .21), (.014, .070, .20), .005, red(r_.uniform(.88, 1.1)))
    for i in range(6):
        x = X - .32 + i * .127
        top = (.70 - .62 * abs(x - X)) / 2                                                       # up to under the shingles
        h.box((x, Y + .35, Z + .02 + top), (.063, .014, top), .004, red(r_.uniform(.88, 1.1)))
        if abs(x - X) > .17:
            h.box((x, Y - .35, Z + .02 + top), (.063, .014, top), .004, red(r_.uniform(.88, 1.1)))
        else:
            h.box((x, Y - .35, Z + .02 + top + .15), (.063, .014, top - .15), .004, red(r_.uniform(.9, 1.1)))
    white = Mat((.93, .90, .83), .6, grain=.08)
    for q in (-1, 1):
        h.box((X + q * .19, Y - .368, Z + .165), (.022, .012, .150), .004, white)
        for row in range(5):                                                                    # the shingles
            for i in range(6):
                u = .05 + row * .095
                h.box((X + q * u * 1.02, Y - .40 + i * .16 + .04 * (row % 2), Z + .74 - u * .62 + .012 * (5 - row) * .3), (.068, .074, .011), .004, grain(tuple(np.array((.45, .36, .28)) * r_.uniform(.78, 1.2)), 0, 1.4), R=geo.ry(q * 34))
    h.box((X, Y - .368, Z + .33), (.21, .012, .022), .004, white)
    h.cap((X, Y - .47, Z + .755), (X, Y + .47, Z + .755), .026, .026, grain(OAK, 1, 1.2))
    a, b_ = np.array((X, Y - .42, Z + .02)), np.array((X, Y - 1.42, .37))
    d = (b_ - a) / np.linalg.norm(b_ - a)
    tilt = math.degrees(math.atan2(d[2], -d[1]))
    h.box((a + b_) / 2, (.13, np.linalg.norm(b_ - a) / 2, .014), .005, grain(OAK, 1, 1.3), R=geo.rx(-tilt))
    for i in range(6):
        c = a + (b_ - a) * (.10 + i * .16)
        h.box(c + (0, 0, .020), (.12, .013, .010), .004, grain(OAK, 0, 1.3), R=geo.rx(-tilt))
    A.sculpt(h, .0095, 8200, weights=ONE, keep=.0004)


def vrucht(fld, at, r, kind, seed, tip=(0., 0., 1.), leaf=True):
    """An apple: broad shoulders, a dimple with a stalk in it, red over yellow in fine stripes."""
    r_ = np.random.RandomState(seed)
    z = np.array(tip, float)
    z /= np.linalg.norm(z)
    x = np.cross((.3, 1., .1), z)
    x /= np.linalg.norm(x)
    R = np.stack([x, np.cross(z, x), z], 1)
    at = np.array(at, float)
    under, over = (((.86, .66, .20), (.70, .07, .06)), ((.80, .70, .24), (.78, .20, .10)), ((.62, .70, .22), (.48, .64, .16)))[kind]

    def local(P):
        return (P - at.astype(F)) @ R.astype(F)

    def skin(P, N, o):
        q = local(P)
        a = np.arctan2(q[:, 1], q[:, 0])
        streak = NOISE.fbm(np.stack([np.cos(a) * 9, np.sin(a) * 9, q[:, 2] / F(r) * .8], 1).astype(F) + F(seed), 3)
        side = .5 + .5 * np.cos(a - 1.)
        o["rgb"][:] = lin(under) * (1 + .12 * streak)[:, None]
        mixc(o, over, np.clip(ramp(streak + .75 * side + .1, .05, .55), 0, 1))
        mixc(o, (.55, .56, .20), .8 * ramp(q[:, 2] / F(r) + .25 * streak, .62, .86) * ramp(-np.hypot(q[:, 0], q[:, 1]) / F(r), -.42, -.15))      # green round the stalk
        mixc(o, (.93, .84, .56), .55 * ramp(NOISE(P * F(5.2 / r) + F(seed)), .62, .74))                                                            # little dots
        o["rough"][:] = .30

    def shape(P):
        q = local(P)
        rr = (q[:, 0] ** 2 + q[:, 1] ** 2) / F(r * r)
        up = q[:, 2] / F(r)
        return (F(r) * (.30 * np.exp(-rr * 9.) * np.clip(up, 0, 1) + .12 * np.exp(-rr * 14.) * np.clip(-up, 0, 1) - .05 * np.exp(-(up - .35) ** 2 * 6.))).astype(F) * F(-1.)
    fld.ell(at, (r, r, r * .93), Mat((1, 1, 1), .3, detail=skin, grain=.03), R=R, disp=shape)
    top = at + z * r * .62
    fld.cap(top, top + z * r * .55 + x * r * .16, r * .055, r * .075, Mat((.30, .20, .10), .9, grain=.2), k=0.)
    if leaf:
        w = r_.uniform(0, 6.28)
        d = x * math.cos(w) + np.cross(z, x) * math.sin(w)
        L = np.stack([d, np.cross(z, d), z], 1)
        fld.ell(top + z * r * .42 + d * r * .50, (r * .46, r * .20, r * .035), Mat((.24, .46, .13), .55, grain=.1), R=L @ geo.ry(-.35), k=0.)


def appel(A):
    """One apple, as large as his hand can hold. Its middle is the origin."""
    f = geo.Field()
    vrucht(f, (0, 0, 0), .054, 0, 4)
    A.sculpt(f, .0016, 1500, weights=ONE, keep=.0002)


def krat(A):
    """A crate of slats full of apples, 0.72 x 0.52 x 0.40 m."""
    r_ = np.random.RandomState(12)
    c = geo.Field()
    X, Y, H = .36, .26, .40
    for sx in (-1, 1):
        for sy in (-1, 1):
            c.box((sx * (X - .03), sy * (Y - .03), H / 2 - .02), (.022, .022, H / 2 + .02), .005, grain(OAK, 2, 1.3))
    for i in range(3):
        z = .055 + i * .125
        for s_ in (-1, 1):
            k = r_.uniform(.88, 1.14)
            c.box((r_.uniform(-.006, .006), s_ * (Y - .004), z + r_.uniform(-.006, .006)), (X + .004, .009, .050), .004, grain(tuple(np.array(OAK) * k * 1.12), 0, 1.4))
            c.box((s_ * (X - .004), 0, z + r_.uniform(-.006, .006)), (.009, Y + .002, .050), .004, grain(tuple(np.array(OAK) * k * 1.05), 1, 1.4))
    c.box((0, 0, .03), (X - .01, Y - .01, .012), .003, grain(OAK, 0, 1.2))
    A.sculpt(c, .0062, 3600, weights=ONE, keep=.0004)
    a = geo.Field()
    n = 0
    for layer, (z, nx, ny, shrink) in enumerate(((.315, 6, 4, 1.), (.392, 5, 3, .84), (.462, 3, 2, .60))):
        for i in range(nx):
            for j in range(ny):
                x = ((i + .5) / nx * 2 - 1) * (X - .035) * shrink + r_.uniform(-.008, .008)
                y = ((j + .5) / ny * 2 - 1) * (Y - .035) * shrink + r_.uniform(-.008, .008)
                kind = 2 if n % 7 == 3 else 1 if n % 3 == 1 else 0
                vrucht(a, (x, y, z + r_.uniform(-.010, .010)), r_.uniform(.049, .056), kind, 20 + n, (r_.normal(0, .5), r_.normal(0, .5), 1.), leaf=n % 4 == 0)
                n += 1
    a.box((0, 0, .235), (X - .03, Y - .03, .045), .01, Mat((.30, .10, .07), .9, grain=.2))
    A.sculpt(a, .0042, 11000, weights=ONE, keep=.0004)


P0.THINGS = {"paal": (paal, 1., 2048), "nest": (nest, 1., 1024), "stal": (stal, 1., 2048), "vijver": (vijver, 1., 2048), "krat": (krat, 1., 1024), "appel": (appel, 1., 512)}

if __name__ == "__main__":
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    names = [a for a in av if not a.startswith("--")]
    names = list(P0.THINGS) if names == ["all"] else names
    for n in names:
        t0 = time.time()
        fn, S, px = P0.THINGS[n]
        kit.studio.reset()
        A = asset.Asset("dier_" + n, One(), px // 2 if "--draft" in av else px)
        fn(A)
        fs = [p["field"] for p in A.pieces if p["field"]]
        sh = paint.Shade(fs, voxel=.03, reach=.22)
        A.shade = lambda P, N, sh=sh: .38 + .62 * sh(P, N)
        A.build(margin=.0016)
        lo, hi = write(A, S)
        if "--look" in av:
            c, d = (lo + hi) / 2, float(np.linalg.norm(hi - lo))
            kit.look(P0.OUT, "dier_" + n, [(tuple(c), d * 1.35, 20, 8), (tuple(c + (0, 0, hi[2] * .32)), d * .55, -38, 16)], res=(1000, 700))
        print(f"DIER {n} ready {time.time() - t0:.0f} s", flush=True)
