"""The line of the rollercoaster De Draak: a few dozen arcs and straights, made smooth, with the bank that a body wants
in every bend. Writes Source/Eiland/IslandCoasterLine.inl (one point a metre: where the hearts of the riders pass and what
is up for them, and the pillars), which both the simulation and Tools/park/build.py read.
usage: python track.py            (needs numpy; look at the numbers it prints, then run Tests/Coaster.cpp)
Game axes in metres: x east, y as on the map, z up; yaw = atan2(dy, dx); right of travel = up x forward."""
import math
import sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
G = 9.81
HEART = 1.0                 # the hearts of the riders above the rails
GROUND = 3.0
rad = math.radians

# ---- the elements: (name, length, pitch change, yaw change, extra); pitch and yaw change evenly over the length
STATION_Y, X0 = 146., -598.
RAIL0 = GROUND + .55


def arc(dp, r):
    return abs(rad(dp)) * r


def elements(q):
    """q: the numbers that close the circuit."""
    climb, drop, cup, west, sink, wide = q
    e = []
    add = lambda n, l, p=0., y=0., **k: e.append((n, l, p, y, k))
    add("station", 26)
    add("depart", 4)
    add("turn0", math.pi * 9, 0, -180)
    add("foot", 2.5)
    add("lift", arc(32, 11), 32)
    add("lift", climb)
    add("crest", arc(32, 15), -32)
    add("crest", 3.0)
    add("drop", arc(56, 13), -56)
    add("drop", drop)
    add("drop", arc(56, 32), 56)
    add("splash", 16)
    add("climb", arc(34, 34), 34)
    add("climb", cup)
    add("over", 38, -34 + 2, 88)
    add("over", 40, -32, 92)
    add("swoop", 4)
    add("swoop", arc(30, 32), 30)
    add("hill", arc(30, 27), 30)
    add("hill", 7)
    add("hill", arc(60, 26), -60)
    add("hill", 7)
    add("hill", arc(30, 27), 30)
    add("run", 6)
    lo = -5.0
    for r, a, sh in ((17, 58, .16), (9.4, 62, .2), (6.8, 120, .28), (9.4, 62, .2), (17, 58, .16)):
        add("loop", arc(a, r), a, 0, side=lo * sh)
    add("west", 6)
    add("hop", arc(17, 34), 17)
    add("hop", arc(34, 31), -34)
    add("hop", arc(17, 34), 17)
    add("west", west)
    add("turn1", 10, 18, 12)
    add("turn1", 10, 12, 28)
    add("turn1", 22, -60, 100)
    add("turn1", 10, 12, 28)
    add("turn1", 10, 18, 12)
    add("pre", 3)
    add("cork", 57, 0, 0, cork=2.3)
    add("rise", 10, 24)
    add("rise", 6)
    add("rise", 11, -24)
    add("ledge", 8, -sink, -20)
    add("ledge", wide * rad(340), 0, -340)
    add("cave", wide * rad(170), 0, -170)
    add("cave", 9, sink, -10)
    add("brakes", 36)
    return e


def turtle(q, step=.25):
    P, UP, PHI, NAME = [], [], [], []
    x = np.array([X0, STATION_Y, RAIL0 + HEART])
    p, y, full = 0., 180., 0.
    for name, l, dp, dy, k in elements(q):
        n = max(2, int(round(l / step)))
        h = l / n
        for i in range(n):
            t = (i + .5) / n
            a, b = rad(p + dp * t), rad(y + dy * t)
            d = np.array([math.cos(a) * math.cos(b), math.cos(a) * math.sin(b), math.sin(a)])
            r = np.array([-math.sin(b), math.cos(b), 0.])
            up = np.array([-math.sin(a) * math.cos(b), -math.sin(a) * math.sin(b), math.cos(a)])
            off, phi = np.zeros(3), full
            if "cork" in k:
                f = lambda u: 2 * math.pi * (u * u * (3 - 2 * u))
                g = lambda u: k["cork"] * (-math.sin(f(u)) * r + (1 - math.cos(f(u))) * up)
                off, phi = g(t + .5 / n) - g(t - .5 / n), f(t)
            if "side" in k:
                off = off + r * k["side"] / n
            P.append(x.copy()); UP.append(up); PHI.append(phi); NAME.append(name)
            x = x + d * h + off
        p += dp
        y += dy
        full += 2 * math.pi * ("cork" in k)
    return np.array(P), np.array(UP), np.array(PHI), NAME, x, p, y


def resample(P, step=1.0, others=()):
    d = np.linalg.norm(np.roll(P, -1, 0) - P, axis=1)
    s = np.concatenate([[0], np.cumsum(d)])
    n = int(round(s[-1] / step))
    t = np.arange(n) * s[-1] / n
    Q = np.vstack([P, P[:1]])
    out = np.stack([np.interp(t, s, Q[:, k]) for k in range(3)], 1)
    ex = []
    for o in others:
        oo = np.concatenate([o, o[:1] if o.ndim > 1 else [o[-1]]])
        ex.append(np.stack([np.interp(t, s, oo[:, k]) for k in range(o.shape[1])], 1) if o.ndim > 1 else np.interp(t, s, oo))
    return out, s[-1] / n, t, ex


def fair(X, cut, order=3, hold=None):
    """A closed line without its ripples shorter than about `cut` metres (a point a metre). hold: weights."""
    n = len(X)
    k = 2 * math.pi / cut
    w = k ** (-2 * order)
    D = np.eye(n)
    for _ in range(order):
        D = np.roll(D, -1, 0) - D
    h = np.ones(n) if hold is None else hold
    return np.linalg.solve(w * D.T @ D + np.diag(h), h[:, None] * X.reshape(n, -1)).reshape(X.shape)


def solve():
    """The lengths that bring it back into the station."""
    q = np.array([70., 29., 3., 30., 5., 20.])

    def miss(q):
        P, UP, PHI, NAME, x, p, y = turtle(q, .5)
        first = {}
        for i, n in enumerate(NAME):
            first.setdefault(n, i)
        z = P[:, 2]
        g = lambda n: P[first[n]]
        return np.array([x[0] - X0, x[1] - STATION_Y, x[2] - RAIL0 - HEART, z.max() - 46., g("splash")[2] - (1.0 + HEART), g("hill")[2] - 5.5 - HEART])
    for it in range(60):
        r = miss(q)
        J = np.stack([(miss(q + np.eye(len(q))[k] * .05) - r) / .05 for k in range(len(q))], 1)
        d = np.linalg.lstsq(J.T @ J + 1e-6 * np.eye(len(q)), -J.T @ r, rcond=None)[0]
        q = q + np.clip(d, -6, 6)
    return q, miss(q)


# ---- the train on it
CARS, GAP = 6, 2.75
ROLL, AIR = .009, .00034             # rolling friction, air: against the squared speed, per metre
CHAIN, START = 3.6, 2.4


def physics(P, T, names, ds):
    """The speed at every metre, for the middle of the train, and the clock."""
    n = len(P)
    z = P[:, 2]
    v = 1.2
    s = 13.0
    V = np.zeros(n)
    t = 0.
    clock = np.zeros(n)
    dt = 1 / 120.
    slope = T[:, 2]
    off = (np.arange(CARS) - (CARS - 1) / 2) * GAP
    curv = np.linalg.norm(np.roll(T, -1, 0) - np.roll(T, 1, 0), axis=1) / (2 * ds)
    seen = -1
    while s < n * ds + 13 and t < 400:
        i = int(s / ds) % n
        idx = ((s + off) / ds).astype(int) % n
        a = -G * slope[idx].mean() - np.sign(v) * (ROLL * (G + v * v * curv[idx].mean()) + AIR * v * v)
        name = names[i]
        front = names[int((s + off[-1]) / ds) % n]
        tail = names[int((s + off[0]) / ds) % n]
        if name in ("station", "depart", "turn0", "foot") and s < n * ds * .5:
            a = max(a, 1.3) if v < 4.2 else a
        if front in ("lift", "crest") or name == "lift" or (name == "crest" and slope[idx].mean() > -.02):
            if v < CHAIN:
                a = max(a, 2.5) if v < CHAIN - .02 else 0
        if front == "splash":
            a -= 1.1
        if name == "brakes":
            a = min(a, -3.2) if v > 2.4 else (0 if v > 1.5 else 1.)
        v = max(.3, v + a * dt)
        s += v * dt
        t += dt
        if i != seen:
            V[i], clock[i], seen = v, t, i
    for i in range(n):
        if V[i] == 0:
            V[i] = V[i - 1]
    return V, clock, t


def main():
    q, r = solve()
    print("lengths", np.round(q, 2), "left over", np.round(r, 3))
    P0, UP0, PHI0, NAME0, x, p, y = turtle(q)
    P, ds, t, (UP, PHI, IDX) = resample(P0, 1., (UP0, PHI0, np.arange(len(P0), dtype=float)))
    names = [NAME0[int(min(len(NAME0) - 1, i))] for i in IDX]
    hold = np.ones(len(P))
    for i, nm in enumerate(names):
        if nm in ("station", "brakes"):
            hold[i] = 60.
    P = fair(P, 15., 3, hold)
    P, ds, t, (UP, PHI, IDX) = resample(P, 1., (UP, PHI, IDX))
    names = [NAME0[int(min(len(NAME0) - 1, round(i)))] for i in IDX]
    n = len(P)
    T = (np.roll(P, -1, 0) - np.roll(P, 1, 0))
    T /= np.linalg.norm(T, axis=1)[:, None]
    U0 = UP - (UP * T).sum(1)[:, None] * T
    U0 /= np.linalg.norm(U0, axis=1)[:, None]
    R0 = np.cross(U0, T)
    V, clock, total = physics(P, T, names, ds)
    K = (np.roll(T, -1, 0) - np.roll(T, 1, 0)) / (2 * ds)
    K = fair(K, 4., 2)
    f = K * V[:, None] ** 2 + np.array([0, 0, G])
    U1 = np.cos(PHI)[:, None] * U0 + np.sin(PHI)[:, None] * R0
    R1 = np.cross(U1, T)
    side, high = (f * R1).sum(1), (f * U1).sum(1)
    want = np.arctan2(side, np.maximum(high, 7.5)) * .97
    flat = np.array([nm in ("station", "brakes", "loop", "depart") for nm in names])
    # Just before and after the corkscrew it stands level.
    calm = np.ones(n)
    for i in range(n):
        d = min((abs((i - j + n // 2) % n - n // 2) for j in np.nonzero(flat)[0]), default=99)
        calm[i] = min(1., d / 7.)
    want *= calm
    weight = np.array([.35 if nm == "cork" else 1. for nm in names])
    bank = fair(want * weight, 13., 2)
    for _ in range(4):
        U = np.cos(bank + PHI)[:, None] * U0 + np.sin(bank + PHI)[:, None] * R0
        R = np.cross(U, T)
        left = np.arctan2((f * R).sum(1), np.maximum((f * U).sum(1), 7.5))
        bank = fair(bank + left * weight * calm * .8, 13., 2)
    turn = bank + PHI
    U = np.cos(turn)[:, None] * U0 + np.sin(turn)[:, None] * R0
    U = np.array([u - (u @ t_) * t_ for u, t_ in zip(U, T)])
    # The bank is in the table as up: smooth it once more as vectors.
    U = fair(U, 7., 2)
    U = U - (U * T).sum(1)[:, None] * T
    U /= np.linalg.norm(U, axis=1)[:, None]
    R = np.cross(U, T)
    gz, gy = (f * U).sum(1) / G, (f * R).sum(1) / G
    rail = P - U * HEART
    last = None
    print("length %.0f m, one round %.1f s, top %.1f km/h" % (n * ds, total, V.max() * 3.6))
    i = 0
    while i < n:
        j = i
        while j + 1 < n and names[j + 1] == names[i]:
            j += 1
        a = slice(i, j + 1)
        c = P[(i + j) // 2]
        print("%-8s s %4d-%4d  x %7.1f..%7.1f y %6.1f..%6.1f  rail z %5.1f..%5.1f  v %4.1f..%4.1f  g %5.2f..%4.2f  lat %5.2f..%4.2f  t %5.1f" % (
            names[i], i, j, P[a, 0].min(), P[a, 0].max(), P[a, 1].min(), P[a, 1].max(), rail[a, 2].min(), rail[a, 2].max(),
            V[a].min(), V[a].max(), gz[a].min(), gz[a].max(), gy[a].min(), gy[a].max(), clock[i]))
        i = j + 1
    return dict(P=P, T=T, U=U, R=R, V=V, names=names, ds=ds, rail=rail, gz=gz, gy=gy, clock=clock)


# ---- what holds it up
SPINE = 1.0                 # the big tube lies this far under the rails
FREE = 2.5                  # a pillar stays this far from the hearts of the riders
STAND = (-631., 137.5, -590., 150.5)       # the station: no pillars


def ground():
    """The land, from work/plan.txt (written by work/plan.cpp; the park does not change it)."""
    lines = (ROOT / "work/plan.txt").read_text().splitlines()
    x0, y0, x1, y1, st = map(float, lines[0].split()[1:])
    T = np.array([[float(v) for v in l.split()[1:]] for l in lines if l[:2] == "T "])
    def at(x, y):
        u, v = (x - x0) / st, (y - y0) / st
        i, j = int(u), int(v)
        a, b = u - i, v - j
        return (T[j, i] * (1 - a) + T[j, i + 1] * a) * (1 - b) + (T[j + 1, i] * (1 - a) + T[j + 1, i + 1] * a) * b
    return at


def apart(a, b, Q):
    """The distance of points Q to the piece of line a-b."""
    d = b - a
    t = np.clip(((Q - a) @ d) / max(1e-9, d @ d), 0, 1)
    return np.linalg.norm(Q - a - t[:, None] * d, axis=1)


def allowed(x, y):
    if STAND[0] < x < STAND[2] and STAND[1] < y < STAND[3]:
        return False
    if -472 < x < -438 and 189 < y < 203:            # the floating crates
        return False
    return 140 < y < 227 and x > -663.5


def pillars(line):
    P, T, U, rail, names = line["P"], line["T"], line["U"], line["rail"], line["names"]
    n = len(P)
    at = ground()
    beams, missed = [], []                          # (a, b, radius)
    want = {"lift": 13, "crest": 9, "drop": 11, "loop": 9, "cork": 8}
    mids = P                                         # what has to stay free: the riders' line
    s = 28.
    while s < n - 38:
        i = int(s)
        nm = names[i]
        s += want.get(nm, 10)
        root = rail[i] - U[i] * SPINE
        if nm in ("station", "brakes", "depart"):
            continue
        low = at(*root[:2])
        if root[2] - low < 1.2:
            continue
        side = np.cross([0, 0, 1.], T[i])
        side = side / max(1e-6, np.linalg.norm(side)) if np.hypot(*T[i][:2]) > .15 else np.array([0, 1., 0])
        tall = root[2] - low
        best = None
        away = np.abs((np.arange(n) - i + n // 2) % n - n // 2)
        far = mids[away > 7]
        near = mids[away <= 7]
        lean = np.array([U[i][0], U[i][1], 0.])
        for reach in (0, .9, 1.6, 2.4, 3.2, 4, 5, 6, 7.5, 9, 11, 13):
            for w in ([0] if reach == 0 else np.arange(0, 360, 15)):
                dx = reach * np.array([math.cos(rad(w)), math.sin(rad(w)), 0])
                foot = np.array([root[0] + dx[0], root[1] + dx[1], 0])
                if not allowed(*foot[:2]):
                    continue
                foot[2] = at(*foot[:2]) - .8
                # Straight up from the foot, an arm at the top. Beside a rolled track the arm comes from behind the spine.
                rise = root[2] - (0 if reach == 0 else (min(2.0, reach * .45) if U[i][2] > .3 else 0))
                top = np.array([foot[0], foot[1], max(foot[2] + 1.2, rise)])
                pole = min(apart(foot, top, far).min() if len(far) else 99, 99)
                polen = apart(foot, top, near).min()
                arm = apart(top, root, far).min()
                armn = apart(top, root, near).min()
                if pole < FREE or arm < FREE or polen < 1.9 or armn < 1.75:
                    continue
                cost = reach + (.8 if reach else 0) + (dx @ lean) * .2 + abs(dx @ T[i]) * .5 - min(pole, 4) * .2
                if best is None or cost < best[0]:
                    best = cost, foot, top, reach
        if best is None:
            missed.append((nm, i))
            continue
        _, foot, top, reach = best
        thick = .28 if tall < 9 else (.36 if tall < 20 else .46)
        # High up a pillar gets a second leg: together they make an A.
        if tall > 13:
            legs = []
            for sg in (-1, 1):
                for k in (.17, .13, .1, .07):
                    f2 = root + side * sg * k * tall
                    if not allowed(*f2[:2]):
                        continue
                    f2[2] = at(*f2[:2]) - .8
                    if apart(f2, root, far).min() >= FREE and apart(f2, root, near).min() > 1.8 - (.3 if nm in ("lift", "drop", "crest") else 0):
                        legs.append(f2)
                        break
            if len(legs) == 2:
                for f2 in legs:
                    beams.append((f2, root, thick * .8))
                for u in (.33, .6, .8):
                    if tall > 20 or u == .6:
                        a, b = (legs[k] * (1 - u) + root * u for k in (0, 1))
                        if apart(a, b, far).min() > FREE:
                            beams.append((a, b, .14))
                continue
        beams.append((foot, top, thick))
        if reach:
            beams.append((top, root, thick * .8))
    print("pillars: %d pieces, %d feet; without: %s" % (len(beams), sum(1 for a, b, r in beams if r >= .2 and min(a[2], b[2]) < at(*(a if a[2] < b[2] else b)[:2])), missed))
    return beams


def write(line, beams):
    out = ["// Made by Tools/park/track.py; do not edit. The line of De Draak, a point every %.5f metres round and round:" % line["ds"],
           "// where the hearts of the riders pass, and what is up for them. Then what holds it up: from, to, radius."]
    out.append("constexpr double DragonStep=%.6f;" % line["ds"])
    out.append("struct DragonPoint { float x,y,z,ux,uy,uz; unsigned char part; };")
    parts = ["station", "depart", "turn0", "foot", "lift", "crest", "drop", "splash", "climb", "over", "swoop", "hill", "run", "loop", "west", "hop", "turn1", "pre", "cork", "rise", "ledge", "cave", "brakes"]
    out.append("enum DragonPart : unsigned char { " + ",".join("D_" + q for q in parts) + " };")
    out.append("constexpr DragonPoint DragonLine[]={")
    row = []
    for p, u, nm in zip(line["P"], line["U"], line["names"]):
        row.append("{%.3ff,%.3ff,%.3ff,%.4ff,%.4ff,%.4ff,%d}" % (*p, *u, parts.index(nm)))
        if len(row) == 3:
            out.append(",".join(row) + ",")
            row = []
    if row:
        out.append(",".join(row) + ",")
    out.append("};")
    out.append("struct DragonBeam { float ax,ay,az,bx,by,bz,r; };")
    out.append("constexpr DragonBeam DragonBeams[]={")
    for a, b, rr in beams:
        out.append("{%.2ff,%.2ff,%.2ff,%.2ff,%.2ff,%.2ff,%.2ff}," % (*a, *b, rr))
    out.append("};")
    (ROOT / "Source/Eiland/IslandCoasterLine.inl").write_text("\n".join(out) + "\n")


def picture(line, beams):
    from PIL import Image, ImageDraw
    P, V, gz, gy = line["P"], line["V"], line["gz"], line["gy"]
    im = Image.new("RGB", (1500, 1250), "white")
    d = ImageDraw.Draw(im)
    k = 5.6
    A = lambda p: ((p[0] + 672) * k, 640 - (p[1] - 100) * k + 60)
    B = lambda p: ((p[0] + 672) * k, 1000 - p[2] * k)
    for a, b, r in beams:
        d.line([A(a), A(b)], fill=(20, 160, 160), width=3)
        d.line([B(a), B(b)], fill=(150, 210, 210), width=2)
    for i in range(len(P)):
        j = (i + 1) % len(P)
        c = (min(255, int(V[i] * 9)), 60, max(0, 255 - int(V[i] * 9)))
        d.line([A(P[i]), A(P[j])], fill=c, width=3)
        d.line([B(P[i]), B(P[j])], fill=c, width=2)
        d.line([(i * 1.5, 1130 - gz[i] * 22), (i * 1.5 + 1.5, 1130 - gz[j] * 22)], fill=(200, 0, 0))
        d.line([(i * 1.5, 1130 - gy[i] * 22), (i * 1.5 + 1.5, 1130 - gy[j] * 22)], fill=(0, 0, 200))
    d.line([(0, 1130), (1500, 1130)], fill=(180, 180, 180))
    d.line([(0, 1108), (1500, 1108)], fill=(220, 220, 220))
    for x in range(-660, -420, 20):
        d.text(A((x, 99, 0)), str(x), fill=(0, 0, 0))
    im.save(ROOT / "work/track.png")


if __name__ == "__main__":
    line = main()
    held = pillars(line)
    write(line, held)
    picture(line, held)
