"""The things of the other evenings in the stadium (bouw.py makes and exports them): the monster trucks with a face, the wrecks, the ramps, the
cars and the wheels, the stage with the drums, the sled of the tractor pull, the floors of sand and ice. Metres. Whatever drives looks along +x,
the ground under it is z = 0. The ramps are the numbers of IslandAvond.cpp (Arena::Shape)."""
from basis import *
from klei import Klei, ruis, trap

HAAI, HAAI_D, BUIK = "#3f7fb4", "#1e4a74", "#f2f5f6"
GROEN, GROEN_D, GEEL = "#4fae32", "#1f6a22", "#f6c21c"
BRUIN, KREEM = "#b8722e", "#f7ead2"
ORANJE_, BLAUW_ = "#f06a12", "#16306e"
CHROOM = "#e9edf0"


def oog(p, at, r, kijk=(1., .35, .05), wit="#ffffff", pupil="#0b0c0e", lid=None, iris=None):
    """A big friendly eye on both sides, with a light in it."""
    for s in (1, -1):
        c = np.array(at, float) * [1, s, 1]
        d = unit(np.array(kijk, float) * [1, s, 1])
        p.ball(c, r, "gloss", wit, 28, 18)
        if iris:
            p.ball(c + d * r * .34, r * .74, "gloss", iris, 24, 16)
        p.ball(c + d * r * (.50 if iris else .56), r * (.56 if iris else .54), "gloss", pupil, 24, 16)
        p.ball(c + d * r * .93 + np.array([0, 0, r * .30]), r * .17, "gloss", "#ffffff", 12, 8)
        if lid:                                               # half an eyelid over it, tilted: it means well
            q = Part()
            t = np.linspace(.12, PI / 2, 8)
            q.lathe(np.stack([np.cos(t) * r * 1.09, np.sin(t) * r * 1.09], 1), "gloss", lid, 28)
            p.put(q, [c], R=rotz(math.atan2(d[1], d[0])) @ roty(-.30) @ rotx(-s * .16))


def tand(p, at, r, h, down=True, tilt=0.):
    q = Part()
    q.lathe([(r, 0), (r * .86, h * .3), (r * .5, h * .72), (.004, h)], "gloss", "#fbfaf2", 10, hard=80)
    p.put(q, [at], R=roty(tilt) @ (rotx(PI) if down else np.eye(3)))


def ster_op(p, at, r, face, col):
    q = Part()
    upright(q, ster(r), (), 0, .03, "gloss", col)
    yaw = {"+y": 0, "-y": PI}[face]
    p.put(q, [at], yaw)


# ---------------------------------------------------------------- monster trucks
def haaitruck():
    k = Klei(.042)
    k.bol((-.1, 0, 2.02), (2.55, .98, .80), HAAI, .2)
    k.bol((1.75, 0, 2.16), (1.35, .84, .60), HAAI, .35)
    k.been((-1.3, 0, 2.15), (-2.95, 0, 2.62), .66, .17, HAAI, .3)
    k.vin([(.55, 2.62), (-.75, 2.62), (-1.05, 3.78), (-.72, 3.82), (-.15, 3.25)], (0, 0, 0), .17, HAAI, .16)
    k.vin([(-2.55, 2.45), (-2.75, 2.78), (-3.62, 3.72), (-3.72, 3.55), (-3.22, 2.62), (-3.46, 1.98), (-3.30, 1.92), (-2.8, 2.35)], (0, 0, 0), .13, HAAI, .10)
    k.vin([(.62, .78), (-.36, .78), (-.98, 1.78), (-.62, 1.80), (.18, 1.35)], (0, 0, 1.78), .13, HAAI, .12, "xy", mirror=True)
    # a wide laughing mouth
    k.bol((2.02, 0, 1.58), (1.02, .66, .25), BUIK, .16)       # the lower jaw
    k.bol((2.60, 0, 1.83), (1.00, .88, .17), "#8e1420", .04, R=roty(-.10), cut=True)
    k.bol((2.10, 0, 1.70), (.70, .36, .08), "#e8607a", .04)
    k.verf(lambda P, N: trap(1.98 + .10 * np.cos(P[:, 0] * 1.1) - P[:, 2], -.03, .05) * (np.abs(P[:, 1]) < 1.05) * ~((P[:, 0] > 1.55) & (((P[:, 0] - 2.60) / 1.015) ** 2 + (P[:, 1] / .895) ** 2 + ((P[:, 2] - 1.83 - .10 * (P[:, 0] - 2.6)) / .185) ** 2 < 1.)), BUIK)
    k.verf(lambda P, N: trap(P[:, 2] - 2.62 + .05 * np.sin(P[:, 0] * 5), 0, .3) * .55, HAAI_D)
    # the windows: dark glass in the side and in front of the fin
    k.scherp(lambda P, N: 1. * (((np.abs(P[:, 0] + .42) / .74) ** 3.2 + (np.abs(P[:, 2] - 2.40) / .22) ** 3.2) < 1.) * (np.abs(P[:, 1]) > .5), "#0d1117")
    k.scherp(lambda P, N: 1. * (((np.abs(P[:, 0] - .72) / .30) ** 2.4 + (np.abs(P[:, 1]) / .52) ** 2.4) < 1.) * (N[:, 2] > .3), "#0d1117")
    p = k.into(Part())
    oog(p, (1.98, .66, 2.42), .25, (1., .55, .05), lid=HAAI_D)
    n = 13                                                    # teeth along both lips
    for i in range(n):
        t = (i / (n - 1) - .5) * 2.5
        way = (math.cos(t), math.sin(t), 0)
        q = k.rand((1.95, 0, 2.06), way, (0, 0, -1), .07)
        if q is not None:
            tand(p, q, .060, .17)
        q = k.rand((1.75, 0, 1.60), way, (0, 0, 1), .06)
        if q is not None and i % 2 and 1 < i < n - 2:
            tand(p, q, .050, .12, False)
    for s in (1, -1):                                         # gills
        for i in range(3):
            q = curve([(.98 - i * .17, s * (.895 - .01 * i), 2.28), (.93 - i * .17, s * (.955 - .01 * i), 2.08), (.99 - i * .17, s * (.93 - .01 * i), 1.90)], 6)
            p.pipe(q, .022, "gloss", HAAI_D, 6)
        p.cyl((-1.45, s * .55, 2.55), (-1.72, s * .62, 3.18), .075, "gloss", CHROOM, 14)
        p.cyl((-1.715, s * .619, 3.17), (-1.74, s * .625, 3.23), .060, "gloss", BLACK, 14)
    return p


def dinotruck():
    k = Klei(.042)
    k.bol((-.35, 0, 1.98), (2.25, .98, .78), GROEN, .2)
    k.been((.6, 0, 2.15), (1.35, 0, 2.62), .72, .55, GROEN, .3)
    k.blok((1.72, 0, 2.72), (.92, .60, .40), .30, GROEN, .22)          # the head
    k.blok((2.34, 0, 2.58), (.62, .47, .27), .22, GROEN, .18)          # the snout
    k.blok((2.02, 0, 2.00), (.78, .42, .14), .12, GROEN, .16, R=roty(.16))      # the jaw
    k.blok((2.36, 0, 2.21), (.86, .36, .10), .09, "#8e1420", .04, R=roty(.08), cut=True)
    k.bol((2.12, 0, 2.10), (.55, .24, .07), "#e8607a", .03)
    k.bol((2.78, .20, 2.82), (.12, .09, .07), GROEN, .08, mirror=True)
    k.bol((1.62, .44, 3.05), (.34, .17, .12), GROEN_D, .10, mirror=True)        # brows
    k.been((-1.6, 0, 2.1), (-2.75, 0, 2.55), .60, .28, GROEN, .3)
    k.been((-2.7, 0, 2.53), (-3.45, 0, 3.15), .28, .07, GROEN, .16)
    k.been((.98, .78, 2.02), (1.35, 1.02, 1.82), .15, .10, GROEN, .10, mirror=True)      # little arms
    k.been((1.35, 1.02, 1.82), (1.62, .98, 1.98), .10, .075, GROEN, .06, mirror=True)
    k.verf(lambda P, N: trap(1.88 + .06 * np.cos(P[:, 0] * 2) - P[:, 2], -.03, .06) * (P[:, 0] < 1.25), "#e9e7a8")
    k.verf(lambda P, N: trap(np.sin(P[:, 0] * 5.2 + .5 * np.sin(P[:, 2] * 4)) - .30, 0, .35) * trap(P[:, 2] - 2.02 - .25 * np.abs(np.sin(P[:, 0] * 2.6)), 0, .12) * (P[:, 0] < 1.0), GROEN_D)
    k.scherp(lambda P, N: 1. * (((np.abs(P[:, 0] + .55) / .72) ** 3.2 + (np.abs(P[:, 2] - 2.33) / .21) ** 3.2) < 1.) * (np.abs(P[:, 1]) > .5), "#0d1117")
    p = k.into(Part())
    oog(p, (1.82, .50, 2.90), .22, (1., .62, .05), lid=GROEN_D, iris="#f6b21c")
    for s in (1, -1):
        for i in range(6):
            tand(p, (1.75 + .20 * i, s * (.42 - .008 * i * i), 2.33 + .012 * i), .055, .17)
            if i % 2:
                tand(p, (1.72 + .20 * i, s * (.35 - .006 * i * i), 2.10 - .025 * i), .045, .12, False)
        tand(p, (2.88, s * .14, 2.36), .055, .15)
        p.ball((2.90, s * .19, 2.80), .035, "gloss", "#16300f", 10, 6)
        for c in (0., .09):
            q = Part()
            q.lathe([(.032, 0), (.02, .06), (.003, .12)], "gloss", KREEM, 8, hard=80)
            p.put(q, [(1.68, s * (.94 + c), 2.02)], R=roty(1.1))
        p.cyl((-1.35, s * .60, 2.45), (-1.62, s * .70, 3.05), .075, "gloss", CHROOM, 14)
        p.cyl((-1.615, s * .698, 3.04), (-1.64, s * .706, 3.10), .060, "gloss", BLACK, 14)
    for i in range(9):                                        # a row of plates down his back
        x = 1.22 - i * .50
        z = k.rand((x, 0, 2.2), (0, 0, 1), (0, 0, 1), 0., 1.4)
        h = .20 + .30 * math.sin(PI * (i + .8) / 9.6)
        q = Part()
        upright(q, np.array([(-.20, -.10), (.20, -.10), (.10, h * .55), (-.12, h), (-.20, h * .4)]), (), .045, .09, "gloss", ORANJE_)
        p.put(q, [z], 0.)
    return p


def hondtruck():
    k = Klei(.042)
    k.bol((-.55, 0, 2.0), (2.05, .98, .76), KREEM, .2)
    k.been((.5, 0, 2.2), (1.15, 0, 2.6), .72, .62, KREEM, .3)
    k.bol((1.45, 0, 2.82), (.78, .76, .68), BRUIN, .22)               # the head
    k.bol((2.18, 0, 2.52), (.62, .46, .36), KREEM, .16)               # the muzzle
    k.bol((2.10, 0, 2.27), (.52, .34, .15), KREEM, .08)               # the jaw
    k.bol((2.35, 0, 2.30), (.52, .34, .055), "#7a1420", .03, R=roty(.10), cut=True)
    k.been((1.30, .70, 3.16), (1.34, .93, 2.55), .22, .30, "#6f3f17", .12, .55, mirror=True)       # ears that hang
    k.bol((1.38, .95, 2.36), (.36, .13, .40), "#6f3f17", .12, mirror=True)
    k.been((-2.2, 0, 2.3), (-2.85, 0, 2.95), .28, .16, KREEM, .2)
    k.been((-2.85, 0, 2.95), (-2.72, 0, 3.55), .16, .07, BRUIN, .12)
    k.verf(lambda P, N: trap(.10 - np.hypot(P[:, 1] / .55, (P[:, 2] - 2.8) / 1.6) + .28, 0, .10) * (P[:, 0] > 1.55), KREEM)            # a blaze between the eyes
    k.scherp(lambda P, N: (ruis(P, 1.35, 3) > .26) & (P[:, 2] > 1.62) & (P[:, 0] < .7), BRUIN)
    k.scherp(lambda P, N: 1. * (((np.abs(P[:, 0] + .62) / .72) ** 3.2 + (np.abs(P[:, 2] - 2.33) / .21) ** 3.2) < 1.) * (np.abs(P[:, 1]) > .5), "#0d1117")
    p = k.into(Part())
    oog(p, (1.98, .36, 3.02), .175, (1., .32, .08), wit="#1a1210", pupil="#050505", lid=BRUIN)
    p.lathe(np.stack([np.cos(np.linspace(-PI / 2, PI / 2, 12)) * .155 + 1e-4, np.sin(np.linspace(-PI / 2, PI / 2, 12)) * .115], 1), "gloss", "#0c0c0e", 24, (2.76, 0, 2.70), hard=80)
    # the tongue hangs out beside his mouth
    t = curve([(2.40, .12, 2.27), (2.66, .16, 2.24), (2.80, .20, 2.10), (2.80, .22, 1.84)], 6)
    p.sweep(t, np.array([(-.13, 0), (-.09, .03), (0, .02), (.09, .03), (.13, 0), (.09, -.03), (-.09, -.03)][::-1]), "gloss", "#ef6f8c", up=(1., 0, .4), hard=80)
    ring = Part()
    ring.lathe([(.70, -.10), (.775, -.08), (.79, 0), (.775, .08), (.70, .10)], "gloss", ROOD_, 40, hard=80)
    p.put(ring, [(.84, 0, 2.38)], R=roty(.62))
    q = Part()
    q.lathe([(.0, 0), (.14, 0), (.14, .03), (0, .03)], "goud", "#ffffff", 20)
    p.put(q, [(1.30, 0, 1.86)], R=roty(1.35))
    for s in (1, -1):
        p.cyl((-1.55, s * .60, 2.45), (-1.82, s * .70, 3.05), .075, "gloss", CHROOM, 14)
        p.cyl((-1.815, s * .698, 3.04), (-1.84, s * .706, 3.10), .060, "gloss", BLACK, 14)
        for i in range(3):
            p.ball((2.45 + .10 * i, s * (.33 - .05 * i), 2.52 - .02 * i), .014, "gloss", "#5a3a1c", 6, 4)
    return p


ROOD_ = "#d8242b"


def wiel(R=.85, B=.72, col="#f2c21a", lugs=15):
    """A wheel of a monster truck: its axle along y, the good side to +y."""
    p = Part()
    a, b = R, B / 2
    p.lathe([(a * .56, -b * .92), (a * .80, -b), (a * .93, -b * .94), (a * .955, -b * .7), (a * .955, b * .7), (a * .93, b * .94), (a * .80, b), (a * .56, b * .92)], "rubber", "#1b1c1e", 48, hard=50)
    for s in (1, -1):
        for i in range(lugs):                                  # the profile: blocks that lean, turned half a step against the other side
            t = 2 * PI * (i + (.5 if s > 0 else 0)) / lugs
            q = Part()
            q.box(-.085, .085, min(0, s * b * .93), max(0, s * b * .93), 0, a * .055, "rubber", "#232528", .012)
            q.box(-.075, .075, min(s * b * .78, s * b * 1.02), max(s * b * .78, s * b * 1.02), -a * .16, a * .04, "rubber", "#232528", .012)
            _lug(p, q, t, a * .945, s)
    y = b
    p.lathe([(a * .57, -y * .9), (a * .60, y * .75), (a * .56, y * .86), (a * .50, y * .80), (a * .44, y * .42), (a * .20, y * .34), (a * .19, y * .70), (a * .15, y * .84), (0, y * .84)], "gloss", col, 40, hard=30)
    p.lathe([(0, -y * .5), (a * .5, -y * .5), (a * .57, -y * .9)], "gloss", "#3a3e43", 32)
    for i in range(8):
        t = 2 * PI * i / 8
        c, s = math.cos(t), math.sin(t)
        p.cyl((c * a * .335, s * a * .335, y * .36), (c * a * .335, s * a * .335, y * .50), a * .045, "gloss", CHROOM, 8)
        p.cyl((c * a * .52, s * a * .52, y * .70), (c * a * .52, s * a * .52, y * .845), a * .024, "gloss", CHROOM, 6)
    # made round z; laid down with the axle along y
    return Part().put(p, [(0, 0, 0)], R=rotx(-PI / 2))


def _lug(p, q, t, r, s):
    """A block of the profile: made with its length along y and its top to z, laid on the tyre that is still round z."""
    # tangent, along the axle (z of the wheel), outwards
    c, n = np.array([math.cos(t), math.sin(t), 0]), np.array([-math.sin(t), math.cos(t), 0])
    lean = .34 * s
    ax = np.array([0, 0, 1.]) * math.cos(lean) + n * math.sin(lean)
    tn = np.cross(ax, c)
    p.put(q, [c * r], R=np.stack([tn, ax, c], 1))


def onderstel():
    """What a monster truck stands on: the frame, two axles, springs in his colours. The wheels are pieces of their own."""
    p = Part()
    for s in (1, -1):
        p.pipe(curve([(-2.2, s * .50, 1.42), (-1.2, s * .50, 1.30), (0, s * .50, 1.18), (1.2, s * .50, 1.30), (2.2, s * .50, 1.42)], 8), .065, "gloss", "#c9ced2", 10)
        p.pipe(curve([(-1.9, s * .36, 1.02), (-.6, s * .30, .96), (.6, s * .30, .96), (1.9, s * .36, 1.02)], 8), .05, "gloss", "#c9ced2", 10)
    for x in (-1.75, 1.75):
        p.cyl((x, -.95, .85), (x, .95, .85), .10, "gloss", "#2b2f34", 16)
        p.ball((x, 0, .85), .25, "gloss", "#3a3f45", 20, 12)
        for s in (1, -1):
            for d in (-.22, .22):                              # a spring and the damper inside it
                a, b = np.array([x + d, s * .72, .93]), np.array([x + d * 1.5, s * .52, 1.72])
                t = np.linspace(0, 1, 97)
                ax = unit(b - a)
                u = unit(np.cross(ax, [0, 1., 0]))
                v = np.cross(ax, u)
                w = t * 2 * PI * 7
                p.pipe(a + (b - a) * t[:, None] + .085 * (np.cos(w)[:, None] * u + np.sin(w)[:, None] * v), .017, "gloss", ORANJE_ if d > 0 else "#f4f4f2", 6)
                p.cyl(a, b, .035, "gloss", CHROOM, 10)
    p.cyl((-1.7, 0, .86), (1.7, 0, .86), .045, "gloss", CHROOM, 12)
    p.box(-.75, .75, -.34, .34, .98, 1.40, "gloss", "#22262b", .06)
    return p


def wrak(n):
    """An old car that nobody needs any more: dented, a door of another colour, rust. The game presses it flat."""
    col, other = (("#e8b71c", "#3f7ab8"), ("#3f8fc0", "#e6e2d6"), ("#c23a2a", "#7d8a4a"), ("#dcdad0", "#c23a2a"))[n]
    long_, dak = ((2.15, .95), (2.05, .70), (2.2, 1.05), (2.1, .85))[n]

    def deuk(P):
        return .045 * ruis(P, 2.1, n) + .030 * ruis(P, 4.7, n + 3)
    k = Klei(.05)
    k.blok((0, 0, .56), (long_, .86, .30), .16, col, .05)
    k.blok((-.15 - .1 * (n % 2), 0, .98), (dak, .74, .30), .22, col, .16)
    for x in (-1.32, 1.32):
        k.bol((x, .86, .30), (.42, .30, .42), "#15171a", .03, cut=True, mirror=True)
    f = k.field
    k.field = lambda P, colour=False: (lambda r: (r[0] + deuk(P), r[1]) if colour else r + deuk(P))(f(P, colour))
    x0 = -.15 - .1 * (n % 2)
    k.scherp(lambda P, N: 1. * (np.abs(P[:, 0] - x0) < dak * .52) * (np.abs(P[:, 0] - x0) > .03) * (P[:, 2] > .86) * (P[:, 2] < 1.16) * (np.abs(N[:, 1]) > .55), "#101418")
    k.scherp(lambda P, N: 1. * (np.abs(P[:, 1]) < .60) * (P[:, 2] > .86) * (P[:, 2] < 1.18) * (np.abs(N[:, 0]) > .45), "#101418")
    k.scherp(lambda P, N: 1. * (P[:, 0] > x0 + .06) * (P[:, 0] < x0 + .82) * (P[:, 1] > .5) * (P[:, 2] > .36) * (P[:, 2] < .84), other)
    k.verf(lambda P, N: trap(ruis(P, 2.6, n + 7) - .22, 0, .30) * trap(1.0 - P[:, 2], 0, .3) * .9, "#7a3c18")
    k.verf(lambda P, N: trap(.34 - P[:, 2], 0, .08), "#2a2725")
    p = k.into(Part(), "paint")
    for s in (1, -1):
        for x in (-1.32, 1.32):
            q = Part()
            q.lathe([(0, -.09), (.20, -.09), (.30, -.10), (.33, -.05), (.33, .05), (.30, .10), (.20, .09), (0, .06)], "rubber", "#1c1d1f", 20, hard=40)
            if (n + (x > 0) + (s > 0)) % 4:                    # one has lost a wheel
                p.put(q, [(x, s * .74, .30)], R=rotx(PI / 2 + s * .10) @ rotz(.3))
        p.ball((long_ - .04, s * .60, .62), .115, "gloss", "#f3f1e2" if s > 0 or n % 2 else "#2a2a28", 14, 8)
        p.box(-long_ - .03, -long_ + .05, s * .50 - .10, s * .50 + .10, .56, .68, "gloss", "#a8141a", .02)
    p.box(long_ - .06, long_ + .10, -.78, .80, .30, .44, "gloss", "#b9bfc3", .04, R=rotx(.07))
    return p


# ------------------------------------------------------------ football with cars
def balauto(team):
    """A round little car in the colours of a shirt, with a rubber ring round it to push the ball with."""
    a, b = ((("#17181b", "#f4f4f1")), ((ORANJE_, BLAUW_)))[team]
    k = Klei(.036)
    k.bol((0, 0, .68), (1.42, .86, .44), a, .10)
    k.bol((-.14, 0, 1.02), (.80, .68, .50), a, .16)
    for x in (-.86, .86):
        k.bol((x, .84, .36), (.40, .30, .40), "#121315", .03, cut=True, mirror=True)
        k.bol((x, .70, .56), (.50, .22, .36), a, .10, mirror=True)
    k.scherp(lambda P, N: 1. * (np.abs(((P[:, 1] + .165) % .66) - .33) < .165) * (P[:, 2] > .5), b)
    k.scherp(lambda P, N: 1. * (P[:, 2] > 1.02) * (P[:, 2] < 1.30) * (N[:, 0] > .30) * (np.abs(P[:, 1]) < .50), "#10161d")
    k.scherp(lambda P, N: 1. * (P[:, 2] > 1.02) * (P[:, 2] < 1.28) * (np.abs(N[:, 1]) > .62) * (np.abs(P[:, 0] + .14) < .52) * (np.abs(P[:, 0] + .10) > .035), "#10161d")
    k.scherp(lambda P, N: 1. * (P[:, 2] > 1.04) * (P[:, 2] < 1.26) * (N[:, 0] < -.45) * (np.abs(P[:, 1]) < .42), "#10161d")
    p = k.into(Part())
    t = np.arange(48) / 48 * 2 * PI
    ring = np.stack([1.50 * np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .72, .93 * np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .72, np.full(48, .47)], 1)
    p.pipe(ring, .125, "rubber", "#202225" if team else "#2a2c30", 12, loop=True)
    p.pipe(ring * [1.045, 1.07, 1] + [0, 0, .015], .035, "gloss", b, 8, loop=True)
    oog(p, (1.18, .46, .82), .17, (1., .15, .10), lid=a)       # the lamps look at you
    p.pipe(curve([(1.40, -.24, .66), (1.455, 0, .615), (1.40, .24, .66)], 8), .022, "gloss", "#f3f4f2", 8)
    for s in (1, -1):
        p.box(-1.40, -1.33, s * .42 - .12, s * .42 + .12, .72, .82, "gloss", "#c81a20", .025)
    p.cyl((-.62, .30, 1.3), (-.80, .30, 1.98), .012, "gloss", CHROOM, 6)
    p.ball((-.80, .30, 2.0), .055, "gloss", GEEL, 12, 8)
    return p


# --------------------------------------------------------------- tractor pulling
def trekker(team):
    """A tractor with much too much engine: two of them in a row, eight pipes each."""
    a, b = (("#141518", "#f4f4f1"), ("#2f8f34", GEEL))[team]
    p = Part()
    p.box(-2.0, 2.35, -.24, .24, .72, 1.05, "gloss", "#2b2f34", .05)
    k = Klei(.036)
    k.blok((1.95, 0, 1.42), (.62, .40, .40), .16, a, .05)
    k.blok((2.52, 0, 1.34), (.12, .34, .30), .10, b, .04)
    k.scherp(lambda P, N: 1. * (np.abs(P[:, 1]) < .13) * (P[:, 0] < 2.42), b)
    k.into(p)
    for x in (-.02, .98):                                     # the engines
        p.box(x - .40, x + .40, -.26, .26, 1.05, 1.45, "gloss", "#9aa1a6", .04)
        p.box(x - .30, x + .30, -.17, .17, 1.45, 1.86, "gloss", ROOD_ if team == 0 else b, .05)
        p.box(x - .24, x + .24, -.21, .21, 1.86, 2.02, "gloss", CHROOM, .03)
        for i in range(2):
            p.cyl((x - .12 + i * .24, 0, 2.0), (x - .12 + i * .24, 0, 2.18), .085, "gloss", CHROOM, 14)
        for s in (1, -1):
            for i in range(4):
                u = x - .30 + i * .20
                p.pipe(curve([(u, s * .24, 1.32), (u, s * .46, 1.36), (u - .04, s * .56, 1.62), (u - .10, s * .62, 2.02)], 6), .038, "gloss", CHROOM, 8)
    p.box(-.62, -.52, -.42, .42, .95, 1.70, "gloss", a, .03)   # the dashboard, his seat and the bars over it
    p.box(-1.55, -.95, -.34, .34, 1.02, 1.18, "gloss", "#26292d", .05)
    p.box(-1.66, -1.50, -.34, .34, 1.02, 1.82, "gloss", "#26292d", .06)
    for s in (1, -1):
        p.pipe(curve([(-.70, s * .52, 1.0), (-.72, s * .52, 1.9), (-.86, s * .50, 2.28), (-1.5, s * .50, 2.32), (-1.78, s * .52, 2.1), (-1.86, s * .52, 1.0)], 6), .045, "gloss", b, 10)
        # mud guards over the big wheels
        t = np.linspace(.25, PI - .15, 14)
        path = np.stack([-1.45 + 1.10 * np.cos(t), np.full(14, s * .95), .92 + 1.10 * np.sin(t)], 1)
        p.sweep(path, np.array([(-.36, 0), (.36, 0), (.36, .045), (-.36, .045)]), "gloss", a, up=None)
    p.cyl((-.86, -.50, 2.28), (-.86, .50, 2.28), .045, "gloss", b, 10)
    p.cyl((-1.5, -.50, 2.32), (-1.5, .50, 2.32), .045, "gloss", b, 10)
    p.pipe(np.array([(-.66 - .10 * math.sin(t) * .5, .17 * math.cos(t), 1.80 + .17 * math.sin(t)) for t in np.arange(20) / 20 * 2 * PI]), .018, "gloss", "#1a1b1d", 8, loop=True)
    p.cyl((1.72, -.86, .46), (1.72, .86, .46), .07, "gloss", "#2b2f34", 12)
    p.cyl((-1.45, -.9, .92), (-1.45, .9, .92), .12, "gloss", "#2b2f34", 16)
    p.box(-2.45, -2.0, -.10, .10, .56, .74, "gloss", GEEL, .03)
    for s in (1, -1):
        p.ball((2.56, s * .22, 1.42), .085, "lamp", "#fff3d0", 14, 8)
    # somebody has to sit at it: a helmet with a visor, looking happy
    p.ball((-1.32, 0, 2.02), .20, "gloss", b, 20, 12)
    p.ball((-1.24, 0, 2.02), .155, "gloss", "#11151b", 20, 12)
    p.box(-1.48, -1.18, -.24, .24, 1.18, 1.84, "fabric", a if team else ROOD_, .10)
    for s in (1, -1):
        p.pipe(curve([(-1.30, s * .24, 1.72), (-1.05, s * .32, 1.62), (-.72, s * .16, 1.82)], 6), .06, "fabric", a if team else ROOD_, 8)
    return p


def slee():
    """The sled: a pan that drags over the sand, a pair of wheels behind, rails that go up; the box with weights is SleeBak. The chain is at +x."""
    p = Part()
    p.box(-2.6, 2.6, -1.15, 1.15, .10, .26, "gloss", "#2e3237", .03)
    p.sheet(np.stack(np.broadcast_arrays(np.array([2.6, 2.85, 3.0])[:, None], np.array([-1.15, 1.15])[None], np.array([.10, .20, .42])[:, None]), 2), "gloss", "#2e3237", two=True)
    for s in (1, -1):
        p.box(-3.2, 2.7, s * .92 - .07, s * .92 + .07, .26, .46, "gloss", GEEL, .02)
        for i in range(9):
            p.box(-3.0 + i * .62, -2.75 + i * .62, s * .995 - .012, s * .995 + .012, .27, .45, "gloss", "#141517", 0)
        p.pipe(np.array([(-3.1, s * .62, .50), (0, s * .62, .62), (2.5, s * .62, .92)]), .06, "gloss", CHROOM, 10)
        for x in (-2.9, -2.1):
            q = Part()
            q.lathe([(0, -.13), (.26, -.13), (.40, -.15), (.44, -.08), (.44, .08), (.40, .15), (.26, .13), (0, .10)], "rubber", "#1b1c1e", 24, hard=40)
            p.put(q, [(x, s * .92 * 1.12, .44)], R=rotx(PI / 2))
        p.cyl((2.45, s * .62, .26), (2.45, s * .62, 1.0), .05, "gloss", "#6b7278", 10)
    p.cyl((2.3, 0, .55), (3.05, 0, .62), .08, "gloss", "#c9ced2", 12)
    p.ball((3.05, 0, .62), .12, "gloss", ROOD_, 14, 8)
    # a flag on a whip and a lamp that turns
    p.cyl((-3.1, .9, .4), (-3.35, .9, 2.6), .02, "gloss", CHROOM, 6)
    p.sheet(np.stack(np.broadcast_arrays(np.linspace(-3.34, -4.0, 5)[:, None], (.9 + .05 * np.sin(np.arange(5) * 1.7))[:, None], np.array([2.58, 2.14])[None]), 2), "fabric", ORANJE_, two=True)
    return p


def ketting():
    """One metre of chain along x, from 0 to 1."""
    p = Part()
    n = 7
    for i in range(n):
        t = np.arange(14) / 14 * 2 * PI
        e = np.stack([(i + .5) / n + .098 * np.cos(t), .045 * np.sin(t), np.zeros(14)], 1)
        if i % 2:
            e = e[:, [0, 2, 1]]
        p.pipe(e, .019, "gloss", "#aab1b6", 7, loop=True)
    return p


def sleebak():
    p = Part()
    p.box(-.85, .85, -.84, .84, .14, 1.05, "gloss", ORANJE_, .06)
    for s in (1, -1):
        for x in (-.55, 0, .55):
            p.box(x - .05, x + .05, s * .84 - .02, s * .84 + .035, .16, 1.04, "gloss", "#b84a08", .01)
        q = Part()
        voetbal(q, (0, 0, 0), .30, 32, 16)
        p.put(q, [(0, s * .80, .62)])
    for i in range(3):
        for j in range(2):
            p.box(-.76 + i * .52, -.30 + i * .52, -.66 + j * .68, -.04 + j * .68, 1.05, 1.36, "gloss", "#3a3f45", .04)
            p.pipe(curve([(-.62 + i * .52, -.35 + j * .68, 1.36), (-.53 + i * .52, -.35 + j * .68, 1.48), (-.44 + i * .52, -.35 + j * .68, 1.36)], 5), .02, "gloss", CHROOM, 6)
    return p


# -------------------------------------------------------------------- the floors
def vorm(kind, x, y):
    """Arena::Shape of IslandAvond.cpp, for arrays."""
    ease = lambda k: np.clip(k, 0, 1) ** 2 * (3 - 2 * np.clip(k, 0, 1))
    if kind == "Monster":
        ax, ay = np.abs(x), np.abs(y)
        u = (22. - ax) / 12.
        up = np.where(u <= 0, 0, np.where(u < .3, u * u / .51, np.where(u < 1., (u - .15) / .85, np.clip(1. - (u - 1.) * 12. / 3., 0, 1) ** 2)))
        h = np.where((ay < 7.4) & (ax > 6.9) & (ax < 22.), 2.2 * up * (1. - ease((ay - 4.2) / 3.2)), 0.)
        g = np.where((np.abs(y - 19.) < 6.) & (ax < 28.), .52 * (.5 - .5 * np.cos(2. * PI * (x + 28.) / 7.)) * (1. - ease((np.abs(y - 19.) - 3.) / 3.)), 0.)
        r = np.hypot(ax - 36.5, ay - 10.6)
        b = np.where(r < 5., 1.5 * (.5 + .5 * np.cos(PI * r / 5.)), 0.)
        return np.maximum(np.maximum(h, g), b)
    return np.zeros_like(x)


def heuvels():
    """The ramps, the waves and the four hills, of sand with a white edge on top; the game lets them come up out of the ground (height times its rise)."""
    p = Part()
    d = .25
    X, Y = np.meshgrid(np.arange(-48, 48 + d, d), np.arange(-30, 30 + d, d), indexing="ij")
    H = vorm("Monster", X, Y)
    P = np.stack([X, Y, H + .012], 2).reshape(-1, 3)
    a, b = X.shape
    i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing="ij")
    keep = np.maximum.reduce([H[:-1, :-1], H[1:, :-1], H[:-1, 1:], H[1:, 1:]]) > .004
    i, j = i[keep], j[keep]
    q = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1], 1)
    T = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    use, T2 = np.unique(T, return_inverse=True)
    T = T2.reshape(-1, 3)
    P = P[use]
    e = .05
    gx = (vorm("Monster", P[:, 0] + e, P[:, 1]) - vorm("Monster", P[:, 0] - e, P[:, 1])) / (2 * e)
    gy = (vorm("Monster", P[:, 0], P[:, 1] + e) - vorm("Monster", P[:, 0], P[:, 1] - e)) / (2 * e)
    N = unit(np.stack([-gx, -gy, np.ones_like(gx)], 1))
    p.add("zand", P, T, N[T], None, WHITE)
    return p


def vloer(slot, halfx=54.6, halfy=36.4):
    p = Part()
    x, y = np.meshgrid(np.linspace(-halfx, halfx, 23), np.linspace(-halfy, halfy, 15), indexing="ij")
    p.sheet(np.stack([x, y, np.zeros_like(x)], 2), slot, WHITE)
    return p


def sneeuwrand():
    """Snow along the boards round the ice."""
    p = Part()
    rng = np.random.default_rng(4)
    path = rrect(-54.4, 54.4, -36.2, 36.2, 6., 10)
    n = 260
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.vstack([path, path[:1]]), axis=0), axis=1))])
    t = np.linspace(0, L[-1], n, endpoint=False)
    c = np.stack([np.interp(t, L, np.append(path[:, 0], path[0, 0])), np.interp(t, L, np.append(path[:, 1], path[0, 1])), np.zeros(n)], 1)
    s = .72 + .5 * np.interp(np.arange(n), np.arange(0, n + 13, 13), np.append(rng.random(n // 13), [.5] * (len(np.arange(0, n + 13, 13)) - n // 13)))
    a = np.linspace(0, PI, 9)
    p.sweep(c, np.stack([np.cos(a) * .62, np.sin(a) * .42 - .03], 1), "paint", "#eef5fb", closed=False, loop=True, caps=False, scale=s, hard=80)
    return p


# -------------------------------------------------------------------- the concert
STAGE = dict(x0=30., x1=46., y=11., h=1.15, ramp=5.)
DRUM = (38.4, 0.)


def podium():
    """The stage. It stands with its front to -x (the pitch); the game lifts it out of the ground. Everything stands on the deck at z = 1.15."""
    p = Part()
    x0, x1, y, h, r = STAGE["x0"], STAGE["x1"], STAGE["y"], STAGE["h"], STAGE["ramp"]
    p.box(x0, x1, -y, y, h - .16, h, "gloss", "#17181b", .03)
    for i in range(8):                                        # planks that catch the light
        p.box(x0 + .1, x1 - .1, -y + 2.75 * i + .05, -y + 2.75 * (i + 1) - .05, h - .01, h + .006, "gloss", "#22242a" if i % 2 else "#1b1d21", 0)
    p.box(x0 - .02, x0 + .12, -y, y, -.1, h - .16, "gloss", BLACK, 0)
    p.box(x1 - .12, x1 + .02, -y, y, -.1, h - .16, "gloss", BLACK, 0)
    p.box(x0 - .06, x0 - .01, -y, y, h - .14, h - .04, "glow", "#ffffff", 0)
    for i in range(12):                                       # white and black along the front, like his shirt
        c = -y + (i + .5) * 2 * y / 12
        p.box(x0 - .04, x0 - .015, c - y / 12, c + y / 12, .02, h - .20, "gloss", SNOWY if i % 2 else BLACK, 0)
    for s in (1, -1):                                         # the slopes, and rails beside them
        P = np.array([[(x0, s * y, h), (x1, s * y, h)], [(x0, s * (y + r), 0.), (x1, s * (y + r), 0.)]])
        p.sheet(P, "gloss", "#24272c", flip=s > 0)
        for x in (x0, x1):
            p.add("gloss", np.array([(x, s * y, 0), (x, s * y, h), (x, s * (y + r), 0)]), np.array([(0, 1, 2), (0, 2, 1)]), None, None, BLACK)
        for k in range(5):
            u = (k + .7) / 5.6
            p.box(x0 + .2, x1 - .2, s * (y + r * u) - .05, s * (y + r * u) + .05, h * (1 - u) - .002, h * (1 - u) + .022, "gloss", GOUD_, 0)
    # towers and the beam with lamps over it
    for s in (1, -1):
        for x in (x0 + .7, x1 - .7):
            truss(p, (x, s * (y - .5), h), (x, s * (y - .5), 9.2), (1, 0, 0), .5, 9, .035, "gloss", "#c9ced2", (0, 1, 0))
        truss(p, (x0 + .7, s * (y - .5), 9.0), (x1 - .7, s * (y - .5), 9.0), (0, 0, 1), .5, 14, .035, "gloss", "#c9ced2")
    for x in (x0 + .7, x1 - .7):
        truss(p, (x, -y + .5, 9.0), (x, y - .5, 9.0), (0, 0, 1), .5, 20, .035, "gloss", "#c9ced2")
    for i in range(9):
        q = Part()
        q.lathe([(.0, 0), (.16, 0), (.17, .30), (.21, .34), (.21, .38)], "gloss", "#16181b", 18)
        q.lathe([(.209, .372), (0, .372)], "lamp", ("#ffffff", "#ffd24a", "#ffffff", "#ff8a3a")[i % 4], 18)
        p.put(q, [(x0 + .7, -8.8 + i * 2.2, 8.72)], R=roty(PI - .35))
    p.box(x0 + .1, x1 - .1, -y + .05, y - .05, 9.55, 9.72, "gloss", "#1a1c20", .03)
    # the wall behind: a big star and rays, of lamps
    p.box(x1 - .95, x1 - .75, -y + 1.2, y - 1.2, h, 8.6, "gloss", "#0c0d10", .03)
    X = x1 - .97
    rng = np.random.default_rng(6)
    ys, zs = np.meshgrid(np.arange(-9.5, 9.6, .42), np.arange(h + .35, 8.4, .42), indexing="ij")
    ys, zs = ys.ravel(), zs.ravel()
    ang, rad = np.arctan2(zs - 4.9, ys), np.hypot(ys, zs - 4.9)
    five = np.cos(((ang - PI / 2) % (2 * PI / 5)) - PI / 5)
    star = rad * (1.25 - .62 * five) < 1.62
    ray = np.sin(ang * 12.) > 0
    col = np.where(star[:, None], rgb("#ffc61e")[None], np.where(ray[:, None], rgb("#ffffff")[None], rgb("#2a2d33")[None]))
    p.boxes(np.stack([np.full(len(ys), X - .03), np.full(len(ys), X), ys - .15, ys + .15, zs - .15, zs + .15], 1), "glow", col.astype(np.float32), 0)
    # loudspeakers
    for s in (1, -1):
        for i in range(4):
            z = h + .02 + i * 1.32
            p.box(x0 + .5, x0 + 1.7, s * 9.6 - .95, s * 9.6 + .95, z, z + 1.28, "gloss", "#121316", .04)
            for d in (-.45, .45):
                q = Part()
                q.lathe([(.36, .0), (.38, .05), (.33, .05), (.16, -.09), (.10, -.02), (0, .015)], "rubber", "#26282c", 24)
                p.put(q, [(x0 + .49, s * 9.6 + d, z + .64)], R=roty(-PI / 2))
    # a low step for the drums
    p.box(DRUM[0] - 2.1, DRUM[0] + 1.0, -1.7, 1.7, h - .02, h + .02, "gloss", GOUD_, 0)
    p.box(DRUM[0] - 2.0, DRUM[0] + .9, -1.6, 1.6, h - .02, h + .028, "fabric", "#15171b", 0)
    return p


GOUD_ = "#f2c21a"


def trom(p, at, r, d, col, R=None, vel="#f4f2ea", rand=CHROOM):
    """A drum: r round, d deep, the skin on top."""
    q = Part()
    q.lathe([(r, 0), (r * 1.01, d * .5), (r, d)], "gloss", col, 32)
    for z in (0., d):
        q.lathe([(r * 1.0, z - .022), (r * 1.06, z - .02), (r * 1.06, z + .02), (r * .98, z + .026), (r * 1.0, z - .022)], "gloss", rand, 32)
    q.lathe([(r * .99, d + .006), (0, d + .006)], "gloss", vel, 32)      # from outside in: a face to +z
    q.lathe([(0, 0), (r * .99, 0)], "gloss", vel, 32)
    for i in range(6):
        t = 2 * PI * i / 6
        q.cyl((math.cos(t) * r * 1.045, math.sin(t) * r * 1.045, .02), (math.cos(t) * r * 1.045, math.sin(t) * r * 1.045, d - .02), .011, "gloss", rand, 6)
    p.put(q, [at], R=np.eye(3) if R is None else R)


def bekken(p, at, r, tilt=0., stand=True):
    q = Part()
    q.lathe([(0, .055), (r * .18, .045), (r * .24, .018), (r * .7, .006), (r, -.008), (r * .7, .0), (r * .24, .010), (0, .030)][::-1], "goud", "#ffffff", 36, hard=80)
    p.put(q, [at], R=roty(tilt))
    if stand:
        p.cyl((at[0], at[1], 0), (at[0], at[1], at[2] + .06), .014, "gloss", CHROOM, 8)
        for i in range(3):
            t = 2 * PI * i / 3 + .4
            p.cyl((at[0], at[1], .30), (at[0] + .24 * math.cos(t), at[1] + .24 * math.sin(t), .01), .010, "gloss", CHROOM, 6)


def drumstel():
    """His drums, black with a white star. He sits at the origin and looks along +x; sized for a child of 1.30 m."""
    p = Part()
    q = Part()
    trom(p, (.50, 0, .30), .30, .36, "#17181b", R=roty(PI / 2) @ rotz(.3), vel="#f6f5ef")      # the bass drum, its front to +x
    q = Part()
    upright(q, ster(.19), (), 0, .012, "gloss", "#17181b")
    p.put(q, [(.872, 0, .30)], R=rotz(-PI / 2))
    for s in (1, -1):
        p.cyl((.60, s * .27, .18), (.52, s * .42, .01), .012, "gloss", CHROOM, 6)
    trom(p, (.26, .30, .46), .175, .13, CHROOM, R=roty(-.12))                                   # the snare
    trom(p, (.52, .17, .66), .135, .17, "#17181b", R=roty(-.42))
    trom(p, (.52, -.17, .66), .15, .19, "#17181b", R=roty(-.42))
    trom(p, (.20, -.42, .28), .205, .30, "#17181b", R=roty(-.06))
    for x, y, z0, z1 in ((.26, .30, .02, .46), (.20, -.42, .02, .30)):
        for i in range(3):
            t = 2 * PI * i / 3 + .5
            p.cyl((x + .17 * math.cos(t), y + .17 * math.sin(t), z0), (x + .13 * math.cos(t), y + .13 * math.sin(t), z1), .010, "gloss", CHROOM, 6)
    p.cyl((.50, 0, .60), (.52, 0, .78), .016, "gloss", CHROOM, 8)
    p.cyl((.52, -.17, .75), (.52, .17, .75), .012, "gloss", CHROOM, 8)
    bekken(p, (.36, .56, .80), .165)
    bekken(p, (.36, .56, .775), .165, 0., False)
    bekken(p, (.66, .44, 1.06), .21, -.30)
    bekken(p, (.62, -.50, 1.02), .24, -.28)
    # the stool
    p.lathe([(0, .36), (.15, .36), (.165, .385), (.16, .42), (.12, .435), (0, .435)], "gloss", ROOD_, 24, hard=40)
    p.cyl((0, 0, .12), (0, 0, .37), .02, "gloss", CHROOM, 8)
    for i in range(3):
        t = 2 * PI * i / 3 + 1.
        p.cyl((0, 0, .22), (.18 * math.cos(t), .18 * math.sin(t), .01), .011, "gloss", CHROOM, 6)
    return p


def stokken():
    """One drumstick, 32 cm, held at the origin, pointing to +x."""
    p = Part()
    p.cyl((-.06, 0, 0), (.24, 0, 0), .0085, "wood", "#e8c58a", 8, .006)
    p.ball((.25, 0, 0), .011, "wood", "#f2dcae", 8, 6)
    return p


def toetsen():
    """A keyboard on a stand; whoever plays it stands at -x and looks at +x."""
    p = Part()
    p.box(.12, .46, -.62, .62, .78, .88, "gloss", ROOD_, .03)
    n = 22
    for i in range(n):
        p.box(.135, .275, -.58 + i * 1.16 / n + .003, -.58 + (i + 1) * 1.16 / n - .003, .87, .895, "gloss", "#f6f5ee", .004)
        if i % 7 not in (2, 6):
            p.box(.195, .285, -.58 + (i + 1) * 1.16 / n - .012, -.58 + (i + 1) * 1.16 / n + .012, .89, .912, "gloss", "#101113", .003)
    for i in range(6):
        p.cyl((.36, -.45 + i * .18, .875), (.36, -.45 + i * .18, .905), .022, "gloss", GOUD_ if i % 2 else CHROOM, 10)
    for s in (1, -1):
        p.cyl((.10, s * .42, .02), (.48, s * .42, .78), .02, "gloss", "#2a2d31", 8)
        p.cyl((.48, s * .42, .02), (.10, s * .42, .78), .02, "gloss", "#2a2d31", 8)
    return p


def microfoon():
    """A microphone on a stand, in front of whoever sings at -x."""
    p = Part()
    p.lathe([(0, 0), (.16, 0), (.16, .02), (.03, .035), (0, .035)], "gloss", "#1c1e21", 24)
    p.cyl((0, 0, .03), (0, 0, .98), .012, "gloss", CHROOM, 8)
    p.cyl((0, 0, .98), (-.10, 0, 1.06), .016, "gloss", "#1c1e21", 10, .020)
    p.ball((-.115, 0, 1.075), .034, "gloss", "#8d959b", 14, 10)
    return p


def dinosjaal(team):
    """A scarf for a dinosaur, round a neck of 10 cm; the game makes it bigger. The neck goes through along x."""
    a, b = ((BLACK, "#f4f4f1"), (ORANJE_, BLAUW_))[team]
    p = Part()
    n = 24
    for i in range(n):
        t0, t1 = 2 * PI * i / n, 2 * PI * (i + 1) / n + .01
        q = np.array([(0, math.cos(t) * .125, math.sin(t) * .125) for t in np.linspace(t0, t1, 4)])
        p.pipe(q, .034, "fabric", (a, b)[(i // 2) % 2], 8, caps=False)
    for s, l in ((1, .30), (-1, .24)):
        P = curve([(.0, .02 * s, -.12), (.035, .045 * s, -.20), (.03, .06 * s, -.12 - l)], 8)
        for i in range(len(P) - 1):
            p.sweep(P[i:i + 2], np.array([(-.042, -.012), (.042, -.012), (.042, .012), (-.042, .012)]), "fabric", (a, b)[(i // 2) % 2], up=(1., 0, 0))
    return p


def ijsbal():
    """The ball of the ice evening, one metre round: orange with a white and a black band, to be seen on the ice and in the snow."""
    p = Part()
    t = np.linspace(-PI / 2, PI / 2, 41)
    for lo, hi, c in ((0, 14, ORANJE_), (14, 18, "#f7f7f4"), (18, 22, "#141518"), (22, 26, "#f7f7f4"), (26, 40, ORANJE_)):
        p.lathe(np.stack([np.cos(t[lo:hi + 1]) + 1e-4, np.sin(t[lo:hi + 1])], 1), "gloss", c, 40, hard=80)
    return p


def pionnen():
    """Finish for the tractor pull: every ten metres a line and a board with a number of balls, all the way a gate with flags. From the sled at x = -36."""
    p = Part()
    for i in range(1, 9):
        x = -36 + 10 * i + 3.
        p.box(x - .07, x + .07, -4.6, 4.6, .012, .02, "paint", "#ffffff" if i < 8 else GOUD_, 0)
        for s in (1, -1):
            p.box(x - .30, x + .30, s * 5.6 - .30, s * 5.6 + .30, 0, .12, "gloss", BLACK, .03)
            p.cyl((x, s * 5.6, .1), (x, s * 5.6, 1.05), .04, "gloss", SNOWY, 10)
            q = Part()
            c = ("#4fae32", "#8cc22a", "#d8cf20", "#f6b21c", "#f58a14", "#ee5a14", "#d8242b", GOUD_)[i - 1]
            p.ball((x, s * 5.6, 1.22), .20 + .012 * i, "gloss", c, 18, 12)
    return p


MAKE = dict(TruckHaai=haaitruck, TruckDino=dinotruck, TruckHond=hondtruck, TruckWiel=lambda: wiel(), TruckOnder=onderstel, Wrak0=lambda: wrak(0), Wrak1=lambda: wrak(1), Wrak2=lambda: wrak(2), Wrak3=lambda: wrak(3),
            BalAuto0=lambda: balauto(0), BalAuto1=lambda: balauto(1), BalWiel=lambda: wiel(.34, .26, "#f4f4f1", 11), Trekker0=lambda: trekker(0), Trekker1=lambda: trekker(1), Slee=slee, SleeBak=sleebak, Ketting=ketting, IjsBal=ijsbal, Pionnen=pionnen,
            Heuvels=heuvels, Zand=lambda: vloer("zand"), Ijs=lambda: vloer("ijs"), Sneeuwrand=sneeuwrand, Podium=podium, DrumStel=drumstel, DrumStok=stokken, Toetsen=toetsen, Microfoon=microfoon, DinoSjaal0=lambda: dinosjaal(0), DinoSjaal1=lambda: dinosjaal(1))
