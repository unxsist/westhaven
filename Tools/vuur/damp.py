"""The shapes of every puff, flame, splash and spark (IslandEffects.cpp, IslandBoom.cpp): Art/Vuur/Damp.png, four across and four down, 512 points each.
Red and green: which way the surface leans (so that light can fall on it), blue: what wears away first, alpha: how thick it is.
The clouds are real ones: a small volume full of billows, looked through from one side. Only numpy and Pillow.  damp.py [sheet.jpg to look at]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Tools"))
N = 512; rng = np.random.default_rng(2612)
y, x = np.mgrid[-1:1:complex(0, N), -1:1:complex(0, N)].astype(np.float32); r = np.sqrt(x * x + y * y)
clamp = lambda v: np.clip(v, 0, 1)
step = lambda a, b, v: (lambda t: t * t * (3 - 2 * t))(clamp((v - a) / (b - a)))


def noise(shape, freq, slope=1.8):
    """Smooth random hills, about `freq` of them from side to side; it closes on itself."""
    F = np.fft.rfftn(rng.standard_normal(shape).astype(np.float32)); k = np.sqrt(sum(np.meshgrid(*[np.fft.fftfreq(n) * n if i < len(shape) - 1 else np.fft.rfftfreq(n) * n for i, n in enumerate(shape)], indexing="ij", sparse=True)[i] ** 2 for i in range(len(shape))))
    F *= np.exp(-.5 * ((k - freq) / (freq * .45)) ** 2) if slope is None else np.where(k < freq * .5, 0, (np.maximum(k, 1) / freq) ** -(slope + (len(shape) - 1) / 2)) * np.exp(-(k / (freq * 14)) ** 2)
    a = np.fft.irfftn(F, shape, axes=range(len(shape))).astype(np.float32); return a / a.std()


def soft(a, s):
    k = np.exp(-.5 * (np.arange(-int(3 * s), int(3 * s) + 1) / s) ** 2).astype(np.float32); k /= k.sum(); q = len(k) // 2
    for ax in range(a.ndim):
        p = np.pad(a, [(q, q) if i == ax else (0, 0) for i in range(a.ndim)], mode="edge"); n = p.shape[ax]
        a = np.take(np.fft.irfft(np.fft.rfft(p, n + len(k), axis=ax) * np.fft.rfft(k, n + len(k)).reshape([-1 if i == ax else 1 for i in range(a.ndim)]), n + len(k), axis=ax), range(2 * q, 2 * q + a.shape[ax]), axis=ax).astype(np.float32)
    return a


def even(a): return clamp((a - np.percentile(a, 1)) / (np.percentile(a, 99) - np.percentile(a, 1)))
def big(a): return np.stack([np.asarray(Image.fromarray(a[..., i].astype(np.float32)).resize((N, N), Image.BICUBIC)) for i in range(a.shape[-1])], -1)


def pack(h, a, detail, k=60.):
    gy, gx = np.gradient(h); gx, gy = -gx * k, -gy * k; l = np.sqrt(gx * gx + gy * gy + 1)
    return np.stack([gx / l * .5 + .5, gy / l * .5 + .5, clamp(detail), clamp(a)], -1)


def cloud(balls=26, tight=1., thin=3.2, flat=0.):
    """Billows: balls on balls on balls, worn by fine noise, and seen through by a ray for every point."""
    M, D = 192, 96
    Z, Y, X = np.meshgrid(np.linspace(-1, 1, D, dtype=np.float32), np.linspace(-1, 1, M, dtype=np.float32), np.linspace(-1, 1, M, dtype=np.float32), indexing="ij", sparse=True)
    w = [soft(noise((D // 4, M // 4, M // 4), 3), .6) * .045 for _ in range(3)]
    up = lambda a: np.repeat(np.repeat(np.repeat(a, 4, 0), 4, 1), 4, 2)
    wx, wy, wz = (soft(up(a), 2.2) for a in w)
    f = np.full((D, M, M), -1., np.float32)
    def add(cx, cy, cz, R):
        i = [slice(max(0, int((c - R * 1.15 - .22 + 1) / 2 * n)), min(n, int((c + R * 1.15 + .22 + 1) / 2 * n) + 1)) for c, n in ((cz, D), (cy, M), (cx, M))]
        d = np.sqrt((X[:, :, i[2]] + wx[i[0], i[1], i[2]] - cx) ** 2 + (Y[:, i[1], :] + wy[i[0], i[1], i[2]] - cy) ** 2 + (Z[i[0], :, :] + wz[i[0], i[1], i[2]] - cz) ** 2)
        f[i[0], i[1], i[2]] = np.maximum(f[i[0], i[1], i[2]], 1 - d / R)
    for _ in range(balls):
        q = rng.standard_normal(3); q /= np.linalg.norm(q); t = rng.random() ** .6; R = (.44 - .22 * t) * rng.uniform(.8, 1.15) * tight; c = q * t * .66 * np.array([1, 1 - flat, 1]); add(*c, R)
        for _ in range(9):
            p = rng.standard_normal(3); p /= np.linalg.norm(p); s = R * rng.uniform(.26, .5); add(*(c + p * R * .82), s)
            for _ in range(3):
                g = rng.standard_normal(3); g /= np.linalg.norm(g); add(*(c + p * R * .82 + g * s * .8), s * rng.uniform(.3, .5))
    fine = noise((D, M, M), 11, 1.5)
    f = f + .085 * fine
    edge = 1 - np.sqrt(X ** 2 + Y ** 2)
    rho = step(-.10, .55, f) * step(.02, .30, edge + .03 * fine)
    T = np.exp(-np.cumsum(rho, 0) * thin * 6 / D)
    T0 = np.concatenate([np.ones((1, M, M), np.float32), T[:-1]], 0)
    w = T0 - T; a = 1 - T[-1]
    gz, gy, gx = np.gradient(soft(np.clip(f, -.25, .8), 1.9)); nx, ny, nz = -gx, -gy, -gz * (D / M)
    l = np.sqrt(nx * nx + ny * ny + nz * nz) + 1e-4
    lean_x, lean_y = (w * nx / l).sum(0) / (a + .02), (w * ny / l).sum(0) / (a + .02)
    deep = (w * np.linspace(0, 1, D, dtype=np.float32)[:, None, None]).sum(0) / (a + .02)
    out = big(np.stack([lean_x * .5 + .5, lean_y * .5 + .5, even(-deep) * .6 + .4 * even(fine[D // 3]), a], -1))
    grain = noise((N, N), 26, 1.4); gy, gx = np.gradient(grain)
    lean = out[..., :2] * 2 - 1; ball = np.stack([x, y], -1) * .55; lean = lean * .62 + ball * .38                      # the whole of it is round as well
    out[..., :2] = lean * .5 + .5; out[..., 0] += -gx * .10 * out[..., 3]; out[..., 1] += -gy * .10 * out[..., 3]; out[..., 2] = clamp(out[..., 2] + .07 * grain); out[..., 3] = clamp(out[..., 3] * (1 + .10 * grain))
    return clamp(out)


def fire():
    """The same billows, but the blue says where it is hottest: deep in the folds."""
    c = cloud(20, 1.05, 4.2); n = even(noise((N, N), 7, 1.3)); c[..., 2] = clamp(.30 + .55 * c[..., 2] * (1 - .35 * r) + .35 * (n - .5) + .12 * (1 - r)); return c


def jet():
    """The flame behind a pipe, from left (the pipe) to right: narrow, bright, with the knots of a real one."""
    u = (x + 1) / 2; n = noise((N, N), 9, 1.4) * .05; w = .42 * (1 - u) ** .7 * (1 - np.exp(-u * 14)) + .015; q = np.abs(y + n * u * 1.6) / w
    a = np.exp(-q * q * 1.6) * step(0., .03, u) * (1 - u) ** .8; knots = np.exp(-((np.mod(u * 5.2, 1) - .5) / .22) ** 2) * np.exp(-(q * 1.9) ** 2) * (1 - u) ** 1.4
    return pack(a * 0, clamp(a), clamp(.35 + .65 * knots + .25 * np.exp(-(q * 2.4) ** 2)))


def splash():
    """Water that is thrown up: tongues that arc outwards, a thin sheet between them that tears, and tips that let go of drops."""
    many = 46; a0 = np.sort(rng.uniform(-1, 1, many) * (.6 + .4 * rng.random(many))); v0 = (1.02 - .42 * a0 ** 2) * rng.uniform(.62, 1.04, many); dens = np.zeros((N, N), np.float32)
    def lay(px, py, weight, wide):
        i = ((px + 1) / 2 * N).astype(int); j = ((1 - py) * N).astype(int); ok = (i >= 0) & (i < N) & (j >= 0) & (j < N)
        got = np.bincount(j[ok] * N + i[ok], weights=np.broadcast_to(weight, px.shape)[ok], minlength=N * N).reshape(N, N).astype(np.float32); return soft(got, wide)
    def arc(a, v, s): return .16 * a + .80 * a * v * s, v * (1.92 * s - .96 * s * s)               # s: 0 at the water, 1 at the top of its way
    n = 9000
    for k in range(many):
        a, v = a0[k], v0[k]; s = rng.random(n) ** .8 * rng.uniform(.78, 1.); px, py = arc(a, v, s); bend = np.cumsum(rng.standard_normal(24)) * .006
        thick = (.030 * (1 - s) ** 1.2 + .0045) * rng.uniform(.7, 1.5); beads = .5 + .5 * np.sin(s * rng.uniform(26, 44) + rng.uniform(0, 6)); thick = thick * (1 - .55 * step(.45, .9, s) * beads)
        px = px + np.interp(s, np.linspace(0, 1, 24), bend) + rng.standard_normal(n) * thick; py = py + rng.standard_normal(n) * thick * .5
        dens += lay(px, py, 1 - .55 * step(.5, 1, s) * (1 - beads), 1.8)
    fingers = clamp(dens / 5.5)
    m = 420000; a = rng.uniform(-1, 1, m); v = np.interp(a, a0, v0) * rng.uniform(.25, .74, m); s = rng.random(m); px, py = arc(a, v, s); film = lay(px, py, 1., 2.4); film = clamp(film / np.percentile(film[film > .05], 80))
    torn = even(noise((N, N), 11, 1.5)); sheet = film * step(.30, .62, torn + .30 * film) * .55
    drops = np.zeros((N, N), np.float32)
    for _ in range(800):
        k = rng.integers(many); s = rng.uniform(.8, 1.35); cx, cy = arc(a0[k] + rng.normal(0, .05), v0[k] * rng.uniform(.8, 1.12), s); r = .0020 + .0080 * rng.random() ** 3; tall = rng.uniform(1., 2.1); c = (cx + 1) / 2 * N; q = (1 - cy) * N; w = int(r * tall * N) + 3
        if not (w < c < N - w and w < q < N - w): continue
        i0, j0 = int(c), int(q); Y, X = np.mgrid[j0 - w:j0 + w + 1, i0 - w:i0 + w + 1]; X = (X - c) / N * 2; Y = (Y - q) / N; X = X - Y * a0[k] * .8; e = np.sqrt(np.clip(1 - (X / (r * 1.6)) ** 2 - (Y / (r * tall)) ** 2, 0, None)); view = drops[j0 - w:j0 + w + 1, i0 - w:i0 + w + 1]; np.maximum(view, e, out=view)
    up = 1 - (y + 1) / 2; mist = soft(film, 14.) * .26 * (.5 + torn)
    body = np.maximum(np.maximum(fingers * (.80 + .2 * torn), sheet), drops * .95); a = clamp(np.maximum(body, mist)) * step(0, .05, up) * step(1., .93, np.abs(x)) * step(.995, .95, up)
    return pack(soft(fingers + .5 * sheet + .8 * drops, 1.3), a, clamp(.45 * torn + .6 * (1 - up)), 9)


def glint():
    """The twinkle on a star or a wet spot: a soft heart and four fine points."""
    a = np.exp(-r * r * 60) + .34 * np.exp(-r * 9.); beam = lambda u, v, l, w: np.exp(-np.abs(u) * l) * np.exp(-(v / (w * (1.02 - clamp(np.abs(u))))) ** 2)
    a += .95 * (beam(x, y, 3.6, .018) + beam(y, x, 3.6, .018)) + .28 * (beam((x + y) * .707, (x - y) * .707, 7.5, .014) + beam((x - y) * .707, (x + y) * .707, 7.5, .014))
    return pack(r * 0, clamp(a) * step(1., .8, r), np.ones_like(r))


def dust():
    c = cloud(34, .82, 1.5, .25); c[..., 3] = clamp(c[..., 3] * (.62 + .5 * even(noise((N, N), 5, 1.4)))); return c


CELLS = ["cloud()", "trail", "drop", "halo", "paper", "foam", "core", "spray", "cloud(18, 1.12, 2.4)", "cloud(30, .94, 2.8)", "fire()", "jet()", "splash()", "glint()", "dust()", "cloud(22, 1., 3.6, .2)"]


def cell(i):
    """One picture. Each has dice of its own and is kept (obj/damp): only what changed is made again."""
    global rng
    import hashlib, inspect, PuffArt
    what = CELLS[i]; own = "(" in what; make = globals()[what.split("(")[0]] if own else getattr(PuffArt, what)
    words = what + inspect.getsource(make) + "".join(inspect.getsource(f) for f in (noise, soft, even, big, pack, cloud)) + str(N); keep = ROOT / "obj" / "damp" / ("%02d-%s.npy" % (i, hashlib.sha1(words.encode()).hexdigest()[:12]))
    if keep.exists(): return np.load(keep)
    rng = np.random.default_rng(2612 + 77 * i); a = (eval(what) if own else make()).astype(np.float32)
    keep.parent.mkdir(parents=True, exist_ok=True); [q.unlink() for q in keep.parent.glob("%02d-*.npy" % i)]; np.save(keep, a); return a


if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(2) as pool: cells = list(pool.map(cell, range(16)))
    sheet = np.concatenate([np.concatenate(cells[i:i + 4], 1) for i in range(0, 16, 4)], 0)
    im = Image.fromarray((clamp(sheet) * 255 + .5).astype(np.uint8), "RGBA"); (ROOT / "Art" / "Vuur").mkdir(parents=True, exist_ok=True); im.save(ROOT / "Art" / "Vuur" / "Damp.png", optimize=True)
    if len(sys.argv) > 1:
        a = np.asarray(im.resize((1536, 1536), Image.LANCZOS), np.float32) / 255; n = a[..., :2] * 2 - 1; nz = np.sqrt(clamp(1 - (n ** 2).sum(-1))); f = clamp(n[..., 0] * -.5 + n[..., 1] * -.6 + nz * .6) * .8 + .2
        g = a[..., 3:] * f[..., None] * .95 + (1 - a[..., 3:]) * np.array([.16, .22, .34]); Image.fromarray((np.concatenate([g ** .6, np.repeat(a[..., 2:3], 3, -1) * a[..., 3:]], 1) * 255).astype(np.uint8)).save(sys.argv[1], quality=86)
