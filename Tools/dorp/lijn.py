"""The lines of this kit: the sledge run from the summit to the winter village, the mine train of the gold town, the cable car. Plans them over the
real ground (tmp/*.bin from tmp/raster.cpp) and writes Source/Eiland/IslandDorpLijn.inl. python3 Tools/dorp/lijn.py [picture folder]"""
import sys, json
from pathlib import Path
import numpy as np
from scipy.interpolate import CubicSpline, RegularGridInterpolator
from scipy.optimize import linprog
from scipy.sparse import lil_matrix
HIER = Path(__file__).resolve().parents[2]


def lees(f):
    b = open(f, "rb").read()
    nx, ny = np.frombuffer(b, np.int32, 2)
    x0, y0, s = np.frombuffer(b, np.float64, 3, 8)
    z = np.frombuffer(b, np.float32, nx * ny, 32).reshape(ny, nx)
    return RegularGridInterpolator((y0 + np.arange(ny) * s, x0 + np.arange(nx) * s), z, bounds_error=False, fill_value=None)


def baan(punten, stap=2.):
    """A smooth line through (x, y), points every `stap` metres."""
    p = np.array(punten, float)
    t = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1) ** .5)])
    c = CubicSpline(t, p, bc_type="natural")
    f = c(np.linspace(0, t[-1], 6000))
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(f, axis=0), axis=1))])
    n = int(round(L[-1] / stap))
    s = np.linspace(0, L[-1], n + 1)
    return np.column_stack([np.interp(s, L, f[:, k]) for k in (0, 1)]), s


def hoogte(xy, s, grond, z0, z1, vrij=.35, steil=(-.60, -.03), bocht=.015, breed=2.2, eis=()):
    """The lowest line that stays `vrij` above the ground under its whole width, within a slope and a bend."""
    r = np.gradient(xy, axis=0)
    r /= np.linalg.norm(r, axis=1)[:, None]
    n = np.column_stack([-r[:, 1], r[:, 0]])
    g = np.max([grond(np.column_stack([(xy + n * w)[:, 1], (xy + n * w)[:, 0]])) for w in (-breed, 0, breed)], axis=0)
    N, h = len(s), s[1] - s[0]
    rows, lo = [], []
    A = lil_matrix((2 * (N - 1) + 2 * (N - 2), N))
    b = np.zeros(A.shape[0])
    k = 0
    for i in range(N - 1):
        A[k, i + 1], A[k, i], b[k] = 1, -1, steil[1] * h
        A[k + 1, i + 1], A[k + 1, i], b[k + 1] = -1, 1, -steil[0] * h
        k += 2
    for i in range(1, N - 1):
        A[k, i - 1], A[k, i], A[k, i + 1], b[k] = 1, -2, 1, bocht * h * h
        A[k + 1, i - 1], A[k + 1, i], A[k + 1, i + 1], b[k + 1] = -1, 2, -1, bocht * .62 * h * h     # over a crest it bends less, or he flies
        k += 2
    lb = g + vrij
    bounds = [(l, None) for l in lb]
    bounds[0], bounds[-1] = (z0, z0), (z1, z1)
    r_ = linprog(np.ones(N), A.tocsr(), b, bounds=bounds, method="highs")
    if r_.status:                                          # where does it pinch? the same with room to give
        from scipy.sparse import hstack, vstack, identity, csr_matrix
        A2 = vstack([hstack([A.tocsr(), csr_matrix((A.shape[0], N))]), hstack([-identity(N), -identity(N)])]).tocsr()
        q = linprog(np.concatenate([np.full(N, .001), np.ones(N)]), A2, np.concatenate([b, -lb]), bounds=[(z0, z0)] + [(None, None)] * (N - 2) + [(z1, z1)] + [(0, None)] * N, method="highs")
        if q.status:
            print("no line at all:", q.message)
        else:
            e = q.x[N:]
            print("pinches:", ["s %.0f (%.0f,%.0f) %.1f m under the ground" % (s[i], *xy[i], e[i]) for i in range(N) if e[i] > .05 and e[i] >= e[max(0, i - 1):i + 2].max()][:12])
        return None, g
    return r_.x, g


def straal(xy, s):
    d = np.gradient(xy, s, axis=0)
    e = np.gradient(d, s, axis=0)
    return np.abs(d[:, 0] * e[:, 1] - d[:, 1] * e[:, 0])


def rondbaan(P, basis, stap=1.):
    """A closed line through (x, y, z above basis)."""
    p = np.array(P, float)
    p[:, 2] += basis
    q = np.vstack([p, p[:1]])
    t = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1) ** .5)])
    c = CubicSpline(t, q, bc_type="periodic")
    f = c(np.linspace(0, t[-1], 8000))
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(f, axis=0), axis=1))])
    n = int(round(L[-1] / stap))
    s = np.linspace(0, L[-1], n + 1)
    return np.column_stack([np.interp(s, L, f[:, k]) for k in range(3)]), s


def hel(p, s, v):
    """How far a rail leans into its bends: what the speed asks for, soft."""
    d = np.gradient(p[:, :2], s, axis=0)
    e = np.gradient(d, s, axis=0)
    k = d[:, 0] * e[:, 1] - d[:, 1] * e[:, 0]
    b = np.clip(np.arctan(v * v * k / 9.81) * .8, -.62, .62)
    m = int(9 / (s[1] - s[0])) | 1
    w = np.hanning(m + 2)[1:-1]
    return np.convolve(np.concatenate([b[-m:], b, b[:m]]), w / w.sum(), "same")[m:-m]


def loop(s, z, lift, v0, wrijf, lucht, vmin):
    """The speed along a line: down it gains, up it loses, on the chain it keeps its pace."""
    v, r = v0, []
    for i in range(len(s)):
        j = min(i, len(s) - 2)
        h = s[j + 1] - s[j]
        sl = (z[j] - z[j + 1]) / h
        if lift[0] < s[i] < lift[1]:
            v += (4.2 - v) * .25
        else:
            v = max(vmin, np.sqrt(max(.5, v * v + 2 * h * (9.81 * sl / np.hypot(1, sl) - wrijf - lucht * v * v))))
        r.append(v)
    return np.array(r)


def rij(f, naam, p, extra, o):
    f.write("static const float %s[][4]={" % naam)
    f.write(",".join("{%.2ff,%.2ff,%.3ff,%.3ff}" % (x - o[0], y - o[1], z, b) for (x, y, z), b in zip(p, extra)))
    f.write("};\n")


def teken(bestand, uit, lijnen, schaal=4):
    sys.path.insert(0, str(HIER / "tmp"))
    from kaart import beeld
    from PIL import ImageDraw
    im, x0, y0, st = beeld(str(bestand), schaal)
    d = ImageDraw.Draw(im)
    for xyz, g in lijnen:
        for i in range(len(xyz) - 1):
            h = xyz[i][2] - g[i]
            d.line([((xyz[i][0] - x0) / st, (xyz[i][1] - y0) / st), ((xyz[i + 1][0] - x0) / st, (xyz[i + 1][1] - y0) / st)], fill=(230, 30, 30) if h < 3 else (255, 160, 0) if h < 12 else (160, 0, 255), width=4)
    im.save(uit)


if __name__ == "__main__":
    out = open(HIER / "Source/Eiland/IslandDorpLijn.inl", "w")
    out.write("// Made by Tools/dorp/lijn.py: the sledge run and the mine train, points every so many metres (x, y seen from their own origin, z, lean).\n")
    # ---- the sledge run
    grond = lees(HIER / "tmp/slee.bin")
    P = json.loads((HIER / "Tools/dorp/slee.json").read_text())
    xy, s = baan(P["punten"])
    z, g = hoogte(xy, s, grond, P["z0"], P["z1"], steil=(P.get("steil", -.55), -.02))
    if z is None:
        sys.exit("no sledge run")
    k = straal(xy, s)
    v = loop(s, z, (-1, -1), 2., .22, .0062, 1.5)
    print("SLEE long %.0f  radius least %.0f at %.0f  above ground mean %.1f most %.1f  on trestles %.0f m  steepest %.2f  speed most %.1f mean %.1f  %.0f s  sideways %.1f g" % (s[-1], 1 / k.max(), s[k.argmax()], (z - g).mean(), (z - g).max(), ((z - g) > 3).sum() * 2, (np.diff(z) / 2).min(), v.max(), v.mean(), (2 / v).sum(), (v ** 2 * k).max() / 9.81))
    p = np.column_stack([xy, z])
    np.save(HIER / "tmp/slee.npy", np.column_stack([p, g]))
    o = (-1000., -2034.)
    out.write("constexpr double SleeStap=%.6f; constexpr V2 SleeBegin{%.1f,%.1f};\n" % (s[1] - s[0], *o))
    rij(out, "SleePunten", p, np.zeros(len(p)), o)
    # ---- the mine train
    grond2 = lees(HIER / "tmp/goud.bin")
    M = json.loads((HIER / "Tools/dorp/mijn.json").read_text())
    q, t = rondbaan(M["punten"], M["basis"])
    top = int(q[:, 2].argmax())
    lift = (26., t[top] - 6)
    v = loop(t, q[:, 2], lift, 4., .13, .0030, 3.2)
    b = hel(q, t, v)
    g2 = grond2(q[:, 1::-1])
    k = straal(q[:, :2], t)
    print("MIJN long %.0f  radius least %.0f at %.0f  chain %.0f-%.0f  above ground least %.2f at %.0f  steepest %.2f  speed most %.1f mean %.1f  %.0f s  sideways %.1f g  end %.1f m/s" % (t[-1], 1 / k.max(), t[k.argmax()], *lift, (q[:, 2] - g2).min(), t[(q[:, 2] - g2).argmin()], np.diff(q[:, 2]).min(), v.max(), v.mean(), (1 / v).sum(), (v ** 2 * k).max() / 9.81, v[-1]))
    np.save(HIER / "tmp/mijn.npy", np.column_stack([q, g2, b, v]))
    o = (2380., -2080.)
    out.write("constexpr double MijnStap=%.6f,MijnKetting0=%.1f,MijnKetting1=%.1f; constexpr V2 MijnBegin{%.1f,%.1f};\n" % (t[1] - t[0], *lift, *o))
    rij(out, "MijnPunten", q, b, o)
    # ---- the volcano: the ash run down from the rim, and the rack railway up to it (points of the floor of its cabin)
    grond3 = lees(HIER / "tmp/vuur.bin")
    A = json.loads((HIER / "Tools/dorp/vuur.json").read_text())
    xy3, s3 = baan(A["punten"])
    z3, g3 = hoogte(xy3, s3, grond3, A["z0"], A["z1"], steil=(A["steil"], -.03), bocht=.02)
    if z3 is None:
        sys.exit("no ash run")
    k = straal(xy3, s3)
    v = loop(s3, z3, (-1, -1), 2., .36, .0075, 2.4)
    print("AS long %.0f  radius least %.0f at %.0f  above ground mean %.1f most %.1f  on trestles %.0f m  steepest %.2f  speed most %.1f mean %.1f  %.0f s  sideways %.1f g" % (s3[-1], 1 / k.max(), s3[k.argmax()], (z3 - g3).mean(), (z3 - g3).max(), ((z3 - g3) > 3).sum() * 2, (np.diff(z3) / 2).min(), v.max(), v.mean(), (2 / v).sum(), (v ** 2 * k).max() / 9.81))
    o = (890., 2230.)
    out.write("constexpr double AsStap=%.6f; constexpr V2 AsBegin{%.1f,%.1f};\n" % (s3[1] - s3[0], *o))
    rij(out, "AsPunten", np.column_stack([xy3, z3]), np.zeros(len(z3)), o)
    B = A["spoor"]
    n = int(np.hypot(B["naar"][0] - B["van"][0], B["naar"][1] - B["van"][1]) / 2)
    t4 = np.linspace(0, 1, n + 1)
    xy4 = np.column_stack([B["van"][i] + (B["naar"][i] - B["van"][i]) * t4 for i in (0, 1)])
    s4 = t4 * np.hypot(*(xy4[-1] - xy4[0]))
    z4, g4 = hoogte(xy4[::-1], s4, grond3, B["z1"], B["z0"], vrij=1.7, steil=(-2.3, 0.), bocht=.035, breed=1.7)
    if z4 is None:
        sys.exit("no rack railway")
    z4, g4 = z4[::-1], g4[::-1]
    print("VUURSPOOR long %.0f  height %.0f to %.0f  steepest %.2f  above ground mean %.1f most %.1f" % (np.hypot(np.diff(s4), np.diff(z4)).sum(), z4[0], z4[-1], (np.diff(z4) / np.diff(s4)).max(), (z4 - g4).mean(), (z4 - g4).max()))
    out.write("constexpr double VuurStap=%.6f; constexpr V2 VuurBegin{%.1f,%.1f};\n" % (s4[1] - s4[0], *o))
    rij(out, "VuurPunten", np.column_stack([xy4, z4]), np.zeros(len(z4)), o)
    out.close()
    if len(sys.argv) > 1:
        teken(HIER / "tmp/slee.bin", sys.argv[1] + "/slee.png", [(p, g)])
        teken(HIER / "tmp/goud.bin", sys.argv[1] + "/mijn.png", [(q, g2)], 5)
