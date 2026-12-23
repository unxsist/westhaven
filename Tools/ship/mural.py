"""What is painted on the hull: layered waves and big friendly sea animals.
Everything is a list of flat shapes [(points (n,2), colour, within)], from back to front, in metres: u towards the bow, v up.
`within` is the number of the shape (counted from the start of the same animal) outside which nothing is painted, nor outside the one that lies in.
hull.py cuts them out of the plating itself, so nothing lies on top of anything and the rivets run through the paint."""
import math
import numpy as np

PI = math.pi
NAVY, ROYAL, SEA, AQUA, FOAM = "#143f7a", "#1d66b8", "#23a3c6", "#86d8e6", "#fbfdfd"
INK = "#12284a"


# ------------------------------------------------------------------ lines
def curve(pts, closed=True, n=7):
    """A smooth line through the points. A point written as (x, y, 1) is a sharp corner."""
    P = [np.array(p[:2], float) for p in pts]
    sharp = [len(p) > 2 for p in pts]
    m = len(P)
    out = []
    for i in range(m if closed else m - 1):
        a, b = P[i], P[(i + 1) % m]
        p0 = P[i - 1] if (closed or i > 0) else 2 * a - b
        p3 = P[(i + 2) % m] if (closed or i + 2 < m) else 2 * b - a
        l = np.linalg.norm(b - a)
        def slope(q0, q1, q2, s, fwd):
            if s:
                return (q2 - q1 if fwd else q1 - q0) * 0
            d = q2 - q0
            return d / max(1e-9, np.linalg.norm(q1 - q0) + np.linalg.norm(q2 - q1)) * l
        ta, tb = slope(p0, a, b, sharp[i], True), slope(a, b, p3, sharp[(i + 1) % m], False)
        if sharp[i]:
            ta = (b - a) * 1.5 - tb * .5
        if sharp[(i + 1) % m]:
            tb = (b - a) * 1.5 - ta * .5
        for t in np.arange(n) / n:
            h = (2 * t ** 3 - 3 * t ** 2 + 1, t ** 3 - 2 * t ** 2 + t, -2 * t ** 3 + 3 * t ** 2, t ** 3 - t ** 2)
            out.append(h[0] * a + h[1] * ta + h[2] * b + h[3] * tb)
    if not closed:
        out.append(P[-1])
    return np.array(out)


def ribbon(line, w0, w1=None, tip=False):
    """A band along a line; from width w0 to w1, a point at the end with `tip`."""
    line = np.asarray(line, float)
    w1 = w0 if w1 is None else w1
    d = np.gradient(line, axis=0)
    d /= np.maximum(1e-9, np.linalg.norm(d, axis=1))[:, None]
    n = np.stack([-d[:, 1], d[:, 0]], 1)
    w = np.linspace(w0, w1, len(line))[:, None] / 2
    a, b = line + n * w, line - n * w
    return np.concatenate([a, b[::-1]] if not tip else [a[:-1], line[-1:], b[:-1][::-1]])


def disc(x, y, r, ry=None, n=22, turn=0.):
    a = np.arange(n) / n * 2 * PI
    p = np.stack([r * np.cos(a), (ry or r) * np.sin(a)], 1)
    c, s = math.cos(turn), math.sin(turn)
    return p @ np.array([[c, s], [-s, c]]) + [x, y]


def ringed(x, y, r, w, col, inner, n=22):
    return [(disc(x, y, r, n=n), col, None), (disc(x, y, r - w, n=n), inner, None)]


def spiral(r, turns=1.6, a0=0., way=1, n=44):
    t = np.linspace(0, 1, n)
    a = a0 + way * t * turns * 2 * PI
    k = r * (1 - t) ** .8
    return np.stack([k * np.cos(a), k * np.sin(a)], 1)


def eye(x, y, r, look=(.25, .1)):
    return [(disc(x, y, r), FOAM, None), (disc(x + look[0] * r, y + look[1] * r, r * .68), INK, None),
            (disc(x + look[0] * r + r * .24, y + look[1] * r + r * .28, r * .25, n=12), FOAM, None)]


def bend(shapes, r):
    """Bends an animal over an arc with radius r, so that it leaps."""
    out = []
    for p, c, w in shapes:
        a = p[:, 0] / r
        k = r + p[:, 1]
        out.append((np.stack([k * np.sin(a), k * np.cos(a) - r], 1), c, w))
    return out


def place(shapes, u, v, size=1., turn=0., flip=False):
    c, s = math.cos(turn), math.sin(turn)
    M = np.array([[c, s], [-s, c]]) * size
    return [((p * ([-1, 1] if flip else [1, 1])) @ M + [u, v], col, w) for p, col, w in shapes]


# ---------------------------------------------------------------- animals, ten units long, nose towards +u
def dolphin(back="#2f7fc4", side="#5fb2e2", belly="#eef8fb", patch=False):
    low = [(-4.7, -.10), (-3.2, -.46), (-1.2, -1.02), (1.0, -1.26), (2.6, -1.02), (3.6, -.62), (4.15, -.44), (5.05, -.36)]
    body = curve([(5.15, -.26, 1), (4.5, .02), (4.0, .14, 1), (3.75, .55), (3.0, 1.0), (1.4, 1.26), (-.8, 1.02), (-2.8, .50), (-4.0, .22), (-4.7, .14)] + low)
    s = [(curve([(.95, 1.0), (.4, 1.75), (-.75, 2.35, 1), (-.42, 1.6), (-.5, .9)]), back, None),
         (curve([(-4.3, .1), (-5.0, .75), (-6.1, 1.25, 1), (-5.55, .1), (-5.95, -1.0, 1), (-4.9, -.55)]), back, None),
         (body, back, None)]
    s.append((curve([(5.2, -.3), (4.2, -.10), (3.0, .22), (1.2, .42), (-1.0, .30), (-3.2, .10), (-4.8, .0), (-4.8, -.6), (-1.2, -1.6), (2.6, -1.7), (5.2, -.8)]), side, 2))
    s.append((curve([(5.2, -.34), (3.9, -.40), (2.6, -.45), (1.0, -.62), (-1.2, -.62), (-3.2, -.32), (-4.8, -.25), (-4.8, -.8), (-1.2, -1.9), (2.6, -1.9), (5.2, -.9)]), belly, 2))
    s.append((curve([(2.2, -.45), (1.4, -1.25), (.2, -2.15, 1), (.55, -1.2), (.95, -.50)]), back, None))
    if patch:
        s.append((disc(2.75, .52, .52, .25, turn=-.15), belly, 2))
        s.append((curve([(.2, 1.0), (-.6, .62), (-1.7, .55), (-1.0, .95)]), "#9fb2c4", 2))
    s.append((ribbon(curve([(5.0, -.31), (4.2, -.30), (3.6, -.22), (3.25, -.02)], False), .07, .05), INK, 2))
    return s + (eye(3.35, .30, .19) if not patch else [(disc(3.15, .20, .13), FOAM, None), (disc(3.18, .21, .09), INK, None)])


def whale(back="#2457a0", side="#3a7cc8", belly="#dff1f7"):
    body = curve([(5.05, .10), (4.75, .85), (3.9, 1.45), (2.6, 1.85), (1.0, 1.95), (-.8, 1.55), (-2.4, .95), (-3.6, .60), (-4.4, .70), (-4.55, .35), (-3.6, .02), (-2.2, -.45), (-.8, -1.15),
                  (.8, -1.75), (2.6, -1.80), (4.0, -1.35), (4.8, -.65)])
    s = [(curve([(-4.2, .35), (-4.6, 1.2), (-5.6, 2.15), (-6.6, 2.35, 1), (-6.2, 1.6), (-5.35, .95), (-6.0, .75), (-6.9, .15, 1), (-5.8, -.05), (-4.8, .10)]), back, None),
         (curve([(-1.2, 1.35), (-1.75, 1.85), (-2.35, 1.95, 1), (-2.1, 1.35), (-2.0, 1.0)]), back, None),
         (body, back, None),
         (curve([(5.4, .35), (3.9, .45), (2.2, .55), (.2, .50), (-1.8, .30), (-3.4, .22), (-4.8, .45), (-4.8, -.8), (-.8, -2.2), (3.0, -2.6), (5.6, -1.4)]), side, 2),
         (curve([(5.4, -.10), (4.2, -.12), (3.1, -.32), (2.1, -.62), (.9, -.82), (-.8, -.72), (-2.3, -.28), (-3.4, -.05), (-3.4, -.9), (-.8, -2.3), (3.0, -2.7), (5.6, -1.6)]), belly, 2)]
    for k in range(6):                                                     # the grooves under the chin
        o = .24 * k
        s.append((ribbon(curve([(4.75 - o * .5, -.32 - o), (3.4, -.66 - o * .88), (2.0, -1.0 - o * .62), (.4, -1.02 - o * .5), (-.9 + o * .2, -.90 - o * .28)], False), .055, .02), "#a9cfe0", 4))
    s.append((ribbon(curve([(5.2, -.08), (4.2, -.10), (3.1, -.30), (2.45, -.48), (2.2, -.36)], False), .09, .07), INK, 2))
    s.append((curve([(1.35, -.75), (.7, -1.7), (-.6, -2.75), (-1.75, -3.05, 1), (-1.25, -2.1), (-.35, -1.15), (.05, -.72)]), back, None))
    s.append((curve([(.9, -1.0), (.35, -1.75), (-.65, -2.55), (-1.45, -2.80, 1), (-.9, -2.0), (-.05, -1.15)]), side, 12))
    for x, y, r in ((4.1, .95, .09), (3.7, 1.15, .07), (3.25, 1.35, .10), (4.35, .68, .06), (2.7, 1.45, .06), (-.4, 1.12, .09), (-.8, .95, .06), (.1, 1.3, .06)):
        s.append((disc(x, y, r, n=12), "#a8d6ee", 2))
    return s + eye(2.55, .10, .21)


def fluke(col="#2457a0", light="#3a7cc8"):
    """The tail of a whale that dives, ten wide, standing on v = 0."""
    s = [(curve([(-.95, -1.5), (-.62, 1.2), (-.55, 2.5), (-1.6, 3.35), (-3.4, 3.75), (-5.0, 4.9, 1), (-4.4, 5.6), (-2.6, 5.75), (-.9, 5.15), (0, 4.45, 1), (.9, 5.15), (2.6, 5.75), (4.4, 5.6),
                 (5.0, 4.9, 1), (3.4, 3.75), (1.6, 3.35), (.55, 2.5), (.62, 1.2), (.95, -1.5)]), col, None),
         (curve([(-4.5, 5.05), (-2.6, 5.2), (-.9, 4.55), (-.3, 3.6), (-1.6, 3.95), (-3.2, 4.25)]), light, 0), (curve([(4.5, 5.05), (2.6, 5.2), (.9, 4.55), (.3, 3.6), (1.6, 3.95), (3.2, 4.25)]), light, 0)]
    for x, y, h in ((-3.9, 3.0, .5), (-3.0, 2.1, .42), (3.6, 2.9, .5), (2.7, 2.0, .42), (4.4, 1.9, .34), (-4.6, 1.8, .34)):
        s.append((drop(x, y, h), AQUA, None))
    return s


def drop(x, y, h):
    return curve([(x, y + h, 1), (x + h * .42, y - h * .15), (x, y - h * .62), (x - h * .42, y - h * .15)])


def turtle(shell="#2f9a57", skin="#a8d86a", line="#1f6b3d"):
    s = [(curve([(-3.0, .15), (-4.0, .55), (-4.7, .30, 1), (-4.0, -.15), (-3.0, -.35)]), skin, None),
         (curve([(-1.9, -.5), (-3.2, -1.5), (-4.1, -1.85, 1), (-3.2, -.6)]), skin, None),
         (curve([(3.0, .2), (3.5, .85), (4.3, 1.15), (5.0, .75), (5.05, .1), (4.5, -.35), (3.6, -.45), (2.8, -.55)]), skin, None),
         (curve([(2.0, -.4), (1.9, -1.9), (.9, -3.3), (-.3, -3.75, 1), (.05, -2.4), (.6, -.9)]), skin, None),
         (curve([(3.35, .05), (2.7, 1.2), (1.2, 2.05), (-.6, 2.10), (-2.2, 1.35), (-3.35, .05), (-3.1, -.45), (-1.5, -.85), (1.0, -.95), (2.9, -.60)]), shell, None),
         (curve([(3.4, -.02), (1.6, -.12), (-1.2, -.12), (-3.4, -.02), (-3.6, -1.2), (3.6, -1.4)]), "#f0dc96", 4)]
    for x, y, r in ((.05, 1.02, .66), (1.55, .75, .52), (-1.5, .75, .52), (2.62, .33, .33), (-2.62, .33, .33), (.8, 1.82, .28), (-.75, 1.82, .28)):
        s.append((disc(x, y, r, r * .88, 6), line, 4)); s.append((disc(x, y, r * .78, r * .66, 6), "#58c277", 4))
    for x, y in ((1.5, -1.6), (1.15, -2.3), (.65, -2.8), (1.0, -1.35)):
        s.append((disc(x, y, .16, n=8), "#7fb84c", 3))
    s.append((ribbon(curve([(5.02, .05), (4.6, .0), (4.25, .14)], False), .08, .06), INK, 2))
    return s + eye(4.35, .55, .23)


def octopus(col="#f2662c", light="#ffa564"):
    s = []
    arms = [(-1.6, -.6, [(-3.4, -1.0), (-4.7, .1), (-5.3, 1.6)], 1), (-1.2, -1.0, [(-2.6, -2.3), (-4.4, -2.4), (-6.0, -1.5)], 1), (-.5, -1.2, [(-1.0, -2.8), (-2.4, -3.8), (-4.2, -3.9)], 1),
            (.5, -1.2, [(1.0, -2.8), (2.4, -3.8), (4.2, -3.9)], -1), (1.2, -1.0, [(2.6, -2.3), (4.4, -2.4), (6.0, -1.5)], -1), (1.6, -.6, [(3.4, -1.0), (4.7, .1), (5.3, 1.6)], -1)]
    for x, y, pts, way in arms:
        l = curve([(x * .5, y + .6), (x, y)] + pts, False, 8)
        d = l[-1] - l[-3]
        a = math.atan2(d[1], d[0])
        r = .85
        c = l[-1] + r * np.array([math.cos(a - way * PI / 2), math.sin(a - way * PI / 2)])
        q = spiral(r, 1.35, a + way * PI / 2, -way, 30) + c
        l = np.concatenate([l, q[1:]])
        s.append((ribbon(l, 1.15, .16), col, None))
        k = len(l)
        n = np.gradient(l, axis=0); n = np.stack([-n[:, 1], n[:, 0]], 1) / np.maximum(1e-9, np.linalg.norm(n, axis=1))[:, None]
        for i in range(8, k - 12, 4):
            w = 1.15 + (.16 - 1.15) * i / k
            s.append((disc(*(l[i] + n[i] * way * -.22 * w), .17 * w, n=9), light, None))
    head = len(s)
    s.append((curve([(1.9, -.7), (2.15, .6), (2.35, 2.2), (1.7, 3.8), (0, 4.5), (-1.7, 3.8), (-2.35, 2.2), (-2.15, .6), (-1.9, -.7), (0, -1.35)]), col, None))
    s.append((curve([(1.5, 3.35), (.6, 4.05), (-.4, 4.1), (.5, 3.5)]), light, head))
    for x, y, r in ((-1.35, 3.1, .26), (-1.75, 2.45, .18), (-.85, 3.6, .15), (1.8, 1.9, .16)):
        s.append((disc(x, y, r, n=12), light, head))
    s.append((ribbon(curve([(-.75, .15), (0, -.22), (.75, .15)], False), .13, .13), INK, None))
    s += [(disc(-1.45, .38, .27, .17), "#ff8f9c", None), (disc(1.45, .38, .27, .17), "#ff8f9c", None)]
    return s + eye(-.85, 1.15, .55) + eye(.85, 1.15, .55, (-.1, .1))


def fish(col="#f58a1f", stripe="#fff6e6", fin="#e0601a", tall=1.):
    """Four long."""
    s = [(curve([(-1.3, .0), (-2.0, .95), (-2.55, .85, 1), (-2.2, .0), (-2.55, -.85, 1), (-2.0, -.95)]), fin, None),
         (curve([(.7, .75 * tall), (.0, 1.35 * tall), (-.9, 1.15 * tall, 1), (-.8, .5 * tall)]), fin, None),
         (curve([(.3, -.75 * tall), (-.3, -1.25 * tall), (-.9, -1.0 * tall, 1), (-.6, -.5 * tall)]), fin, None),
         (curve([(2.0, .0), (1.35, .68 * tall), (.2, .95 * tall), (-1.0, .52 * tall), (-1.6, .16), (-1.6, -.16), (-1.0, -.52 * tall), (.2, -.95 * tall), (1.35, -.68 * tall)]), col, None)]
    for x, w in ((.72, .36), (-.42, .32)):
        s.append((curve([(x + w / 2, 1.2 * tall), (x + w / 2 + .12, 0), (x + w / 2, -1.2 * tall), (x - w / 2, -1.2 * tall), (x - w / 2 + .12, 0), (x - w / 2, 1.2 * tall)]), stripe, 3))
    s.append((curve([(.35, -.05), (-.05, .28), (-.42, .10, 1), (-.10, -.28)]), fin, None))
    s.append((ribbon(curve([(1.86, -.16), (1.62, -.24), (1.45, -.16)], False), .06, .05), INK, 3))
    return s + eye(1.38, .16, .20)


def jelly(col="#e76bb0", light="#ffc0e0"):
    """Four wide, seven high."""
    s = []
    for i, x in enumerate((-1.5, -.95, -.35, .3, .9, 1.5)):
        t = np.linspace(0, 1, 26)
        k = 4.2 + (i % 3) * .7
        s.append((ribbon(np.stack([x + .30 * np.sin(t * 9 + i) * (t + .2), -.1 - t * k], 1), .26 if i % 2 else .42, .05), light if i % 2 else col, None))
    b = len(s)
    s.append((curve([(2.1, -.1), (1.85, 1.2), (.95, 2.1), (-.95, 2.1), (-1.85, 1.2), (-2.1, -.1), (-1.4, .18, 1), (-.7, -.2), (0, .18, 1), (.7, -.2), (1.4, .18, 1)]), col, None))
    s.append((curve([(-1.35, .95), (-.95, 1.6), (-.3, 1.8), (-.85, 1.25)]), light, b))
    s.append((ribbon(curve([(-.38, .52), (0, .34), (.38, .52)], False), .09, .09), INK, None))
    return s + eye(-.62, .92, .25) + eye(.62, .92, .25, (-.1, .1))


def puffer(col="#ffd23c", light="#fff2b8"):
    """Five across."""
    s = []
    for a in np.arange(18) / 18 * 2 * PI + .1:
        c, d = math.cos(a), math.sin(a)
        s.append((np.array([(1.85 * c - .22 * d, 1.75 * d + .22 * c), (2.55 * c, 2.42 * d), (1.85 * c + .22 * d, 1.75 * d - .22 * c)]), "#f0a92a", None))
    b = len(s)
    s.append((curve([(-1.9, 0), (-2.9, .75, 1), (-2.7, 0), (-2.9, -.75, 1)]), "#f0a92a", None))
    s.append((disc(0, 0, 2.05, 1.95, 36), col, None))
    s.append((curve([(2.3, -.5), (.6, -.75), (-1.0, -.65), (-2.3, -.3), (-1.8, -2.4), (1.8, -2.4)]), light, b + 1))
    for x, y in ((-.9, 1.15), (-.2, 1.4), (-1.3, .55), (-.4, .75), (.45, 1.25)):
        s.append((disc(x, y, .17, n=9), "#f0a92a", None))
    s.append((curve([(-.1, -.1), (-.6, .3), (-1.05, .15, 1), (-.75, -.45)]), "#f0a92a", None))
    s += [(disc(1.62, -.38, .24, .17), "#d8573c", None)]
    return s + eye(1.05, .42, .46)


def star(col="#ff7a4d", light="#ffc39c", n=5):
    a = np.arange(2 * n) / (2 * n) * 2 * PI + PI / 2
    p = [((1.0 if i % 2 == 0 else .46) * math.cos(t), (1.0 if i % 2 == 0 else .46) * math.sin(t)) for i, t in enumerate(a)]
    s = [(curve(p, n=5), col, None)]
    for i in range(0, 2 * n, 2):
        for k in (.42, .68):
            s.append((disc(k * math.cos(a[i]), k * math.sin(a[i]), .075, n=8), light, None))
    return s + eye(-.17, .10, .12) + eye(.17, .10, .12, (-.1, .1))


# --------------------------------------------------------------- the picture
def crest(y, l, a, o):
    """Pointed at the top, round below; 0 to a."""
    return a * (1 - np.abs(np.sin(PI * (y + o) / l))) ** .8


def swell(y):
    """The whole sea rises a little towards bow and stern."""
    s = lambda a, b: np.clip((y - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((y - a) / (b - a), 0, 1))
    return np.where(y < 0, 3.6 * s(-105., -172.), 2.0 * s(105., 178.))


def waves():
    """(line over y, colour under it), from the highest to the lowest."""
    k = lambda y: swell(y)
    return [(lambda y: 7.55 + k(y) + crest(y, 26., 1.55, 4.), FOAM), (lambda y: 7.10 + k(y) + crest(y, 26., 1.55, 4.), AQUA),
            (lambda y: 5.95 + k(y) * .9 + crest(y, 19., 1.5, 9.), FOAM), (lambda y: 5.70 + k(y) * .9 + crest(y, 19., 1.5, 9.), SEA),
            (lambda y: 4.15 + k(y) * .7 + crest(y, 15., 1.35, 2.), AQUA), (lambda y: 3.95 + k(y) * .7 + crest(y, 15., 1.35, 2.), ROYAL),
            (lambda y: 2.35 + k(y) * .35 + crest(y, 11., 1.1, 6.), SEA), (lambda y: 2.20 + k(y) * .35 + crest(y, 11., 1.1, 6.), NAVY)]


def animals():
    """All of them, back to front. u is minus y: the animals swim towards the bow on both sides."""
    out = []
    def put(shapes, y, v, size, turn=0.):
        out.append(place(shapes, -y, v, size, turn))
    curl = lambda col, w=.22: [(ribbon(spiral(1., 1.5, PI * .9, -1), w, .05), col, None)]
    # curls in the waves
    for y in np.arange(-150, 170, 13.):
        put(curl(FOAM, .26), y + 1.5, 6.35 + swell(np.float64(y)) * .95, .62)
    for y in np.arange(-154, 170, 9.5):
        put(curl(AQUA, .24), y, 4.75 + swell(np.float64(y)) * .8, .48)
    # bubbles between them
    r = np.random.default_rng(12)
    for y in np.arange(-128, 176, 5.3):
        for k in range(2):
            q = r.uniform(.12, .34)
            yy, v = y + r.uniform(-2, 2), r.uniform(5.4, 8.4) + float(swell(np.float64(y)))
            out.append([(disc(-yy, v, q, n=16), "#d9f5fa", None), (disc(-yy, v, q * .74, n=16), "#59c3da", None), (disc(-yy + q * .3, v + q * .3, q * .2, n=8), FOAM, None)])
    # the bow: the great whale with a shoal behind it
    put(whale(), -146.5, 7.9, 2.55, .05)
    kinds = [fish(), fish("#ffd23c", "#ffffff", "#f0a92a"), fish("#e8468f", "#ffd4e6", "#b82c6c"), fish("#7a4fc0", "#e2d2ff", "#5a3496"), fish("#35b36a", "#e6ffd9", "#1f8a4c")]
    shoal = lambda y, v, n, k0, s: [put(kinds[(i + k0) % len(kinds)], y + (i % 4) * 4.0 * s + (i // 4) * 2.1, v + (i // 4) * -2.1 * s + .5 * math.sin(i * 2.1), s * (.62 + .10 * (i % 3)), .12 * math.sin(i * 1.7)) for i in range(n)]
    shoal(-121, 8.7, 8, 0, 1.15)
    # leaping dolphins
    for y, v, s, t in ((-92, 9.0, 1.02, .18), (-80, 9.7, 1.15, .02), (-67.5, 8.8, 1.0, -.10)):
        put(bend(dolphin(), 6.2), y, v, s, t)
    put(turtle(), -48.5, 7.6, 1.18, .10)
    for y, v, s in ((-36.5, 8.1, .82), (-31.5, 6.6, .62), (-27.2, 8.4, .70)):
        put(jelly(*(("#e76bb0", "#ffc0e0"), ("#9a63d8", "#dcc4ff"), ("#ff8a5c", "#ffd4b8"))[int(-y) % 3]), y, v, s)
    put(octopus(), 1.5, 7.6, 1.12)
    put(puffer(), 18.5, 8.6, .95, .10)
    shoal(24, 7.0, 7, 2, 1.0)
    put(bend(dolphin("#1b2433", "#1b2433", "#f7fafb", True), 7.5), 47.5, 9.0, 1.45, .06)
    put(star(), 60.5, 8.6, 1.3, .3)
    put(turtle("#2a86b8", "#8fd8c8", "#1a5c86"), 70, 7.2, .92, -.06)
    put(star("#ffd23c", "#fff2b8"), 77.5, 9.0, 1.0, -.2)
    for y, v, s, t in ((86.5, 9.3, 1.0, .12), (97.5, 8.8, .92, -.08)):
        put(bend(dolphin("#1f9aa8", "#58c8c8"), 6.2), y, v, s, t)
    put(fluke(), 119, 6.4, 1.05)
    shoal(132, 8.8, 7, 1, 1.05)
    put(octopus("#8a55cc", "#d2b4ff"), 158, 8.6, .82)
    put(star("#e8468f", "#ffd4e6"), 171, 11.2, 1.1, .1)
    return out


def preview(file, y0, y1, z0=1., z1=15., k=24):
    from PIL import Image, ImageDraw, ImageChops
    S = 2
    im = Image.new("RGB", (int((y1 - y0) * k * S), int((z1 - z0) * k * S)), "#f1f4f5")
    d = ImageDraw.Draw(im)
    X = lambda p: [((-a + 0 - y0) * k * S, (z1 - b) * k * S) for a, b in p]
    ys = np.arange(y0, y1 + .5, .5)
    for f, c in waves():
        d.polygon([((y - y0) * k * S, (z1 - f(y)) * k * S) for y in ys] + [(im.width, im.height), (0, im.height)], fill=c)
    for a in animals():
        if max(-p[:, 0].min() for p, _, _ in a) < y0 or min(-p[:, 0].max() for p, _, _ in a) > y1:
            continue
        for p, c, w in a:
            m = Image.new("L", im.size, 0); ImageDraw.Draw(m).polygon(X(p), fill=255)
            while w is not None:
                m2 = Image.new("L", im.size, 0); ImageDraw.Draw(m2).polygon(X(a[w][0]), fill=255); m = ImageChops.multiply(m, m2)
                w = a[w][2]
            im.paste(c, (0, 0), m)
    for y in np.arange(-152, 150, 2.9):
        for z in (4.0, 6.6):
            x, h = (y - y0) * k * S, (z1 - z) * k * S
            d.ellipse([x - .38 * k * S, h - .38 * k * S, x + .38 * k * S, h + .38 * k * S], fill="#33424e", outline="#dfe6ea", width=3)
    for y in np.arange(-96.5, 97, 3.):
        d.rectangle([(y - 1.05 - y0) * k * S, (z1 - 12.1) * k * S, (y + 1.05 - y0) * k * S, (z1 - 10.) * k * S], fill="#4a5a66", outline="#dfe6ea", width=4)
    im.resize((im.width // S, im.height // S), Image.LANCZOS).transpose(Image.FLIP_LEFT_RIGHT).save(file, quality=88)


if __name__ == "__main__":
    import sys
    preview(sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), k=float(sys.argv[4]) if len(sys.argv) > 4 else 24)
