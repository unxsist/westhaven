"""What is left behind in the snow: a shoe, a paw, and a metre of a tyre. Each is a shallow bed, blue as shade is in snow, with the snow
that was pushed aside round it. The outer edge goes just under the ground, so nothing shows where a print ends."""
from basis import *
look.TABLE.setdefault("spoor", dict(kind="solid", tex="Paint"))
kit.TILE.update(spoor=1.0)
DEEP, WALL, EDGE, FLAT = "#8ea6cf", "#a9bddd", "#ffffff", "#fbfcff"


def kuil(p, outline, at=(0, 0), low=.006, high=.026, grow=1.0):
    """A bed inside an outline (n points round 0,0), with its rim."""
    o = np.asarray(outline, float)
    n = len(o)
    out = o / np.linalg.norm(o, axis=1)[:, None]
    rows, cols = [], []
    for k, (s, more, z, c) in enumerate(((.02, 0, low, DEEP), (.62, 0, low, DEEP), (.90, 0, low + .001, WALL), (1.0, .002, high * .62, EDGE), (1.0, .011 * grow, high, EDGE), (1.0, .024 * grow, high * .72, FLAT), (1.0, .046 * grow, -.022, FLAT))):
        q = o * s + out * more
        rows.append([(at[0] + x, at[1] + y, z) for x, y in q])
        cols.append(c)
    G = np.array(rows).transpose(1, 0, 2)
    G = np.concatenate([G, G[:1]])
    C = np.array([[rgb(cols[j + 1]) for j in range(len(cols) - 1)] for _ in range(n)], float)
    if C.shape[2] == 3: C = np.concatenate([C, np.ones(C.shape[:2] + (1,))], 2)
    p.sheet(G, "spoor", C, flip=True)


def zool(k=1.0, n=30):
    """The sole of a small boot, its nose towards +x."""
    a = np.linspace(0, 2 * PI, n, endpoint=False)
    x = np.cos(a) * .112
    w = np.interp(x, [-.112, -.08, -.02, .03, .07, .112], [.030, .037, .033, .044, .046, .030])
    return np.stack([x * k, np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .62 * w * k], 1)


def ovaal(a, b, n=14):
    t = np.linspace(0, 2 * PI, n, endpoint=False)
    return np.stack([np.cos(t) * a, np.sin(t) * b], 1)


def alle(P):
    p = P["Voetstap"]
    kuil(p, zool(1.18))
    for x in (-.090, -.062, .018, .048, .078):                     # the tread
        p.box(x - .006, x + .006, -.030, .030, -.01, .0105, "spoor", WALL, .0)
    p = P["Pootje"]
    kuil(p, ovaal(.030, .034), (-.016, 0), high=.016, grow=.55)
    for x, y in ((.030, -.030), (.046, -.011), (.046, .011), (.030, .030)): kuil(p, ovaal(.013, .010, 9), (x, y), high=.010, grow=.30)
    # A metre of tyre: the bed with a herringbone in it, a bank of snow on both sides.
    p = P["Bandspoor"]
    ys = [-.235, -.165, -.125, -.100, -.050, 0, .050, .100, .125, .165, .235]
    zs = [-.022, .024, .030, .006, .006, .008, .006, .006, .030, .024, -.022]
    n = 24
    G = np.array([[(-.51 + 1.02 * i / n, y, z + (.007 * math.sin(i * 1.9 + j) if j in (1, 2, 8, 9) and 0 < i < n else 0)) for j, (y, z) in enumerate(zip(ys, zs))] for i in range(n + 1)])
    band = [FLAT, EDGE, WALL, DEEP, DEEP, DEEP, DEEP, WALL, EDGE, FLAT]
    C = np.ones((n, len(band), 4))
    for i in range(n):
        for j, c in enumerate(band):
            if 3 <= j <= 6 and (i + (j - 3 if j < 5 else 6 - j)) % 3 == 0: c = WALL
            C[i, j, :3] = np.asarray(rgb(c), float)[:3]
    p.sheet(G, "spoor", C, flip=False)
