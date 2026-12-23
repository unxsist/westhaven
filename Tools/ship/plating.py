"""The painted steel of the hull: 8 x 8 m of riveted plates, thick paint, chips along the edges and rust that has run down.
Plain numpy and Pillow, no downloads:  python Tools/ship/plating.py   (writes Art/Ship/textures/T_ShipHull_D/N/M.jpg)"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[2] / "Art" / "Ship" / "textures"
N = 4096
M = 8.0                                   # metres in the picture
px = N / M
g = np.random.default_rng(41)


def noise(n, beta, seed, stretch=(1., 1.)):
    """Tiling noise with a spectrum of f^-beta, mean 0 and spread 1."""
    r = np.random.default_rng(seed)
    f = np.fft.rfft2(r.standard_normal((n, n)).astype(np.float32))
    y = np.fft.fftfreq(n)[:, None] * n * stretch[0]; x = np.fft.rfftfreq(n)[None] * n * stretch[1]
    k = np.sqrt(x * x + y * y); k[0, 0] = 1e9
    a = np.fft.irfft2(f * k ** -beta, s=(n, n)).astype(np.float32)
    return (a - a.mean()) / a.std()


def big(a):
    """From a small tiling field to the full size, still tiling."""
    n = a.shape[0]; k = N // n
    if k == 1:
        return a
    b = np.pad(a, 2, mode="wrap")
    im = Image.fromarray(b).resize(((n + 4) * k, (n + 4) * k), Image.BICUBIC)
    return np.asarray(im)[2 * k:-2 * k, 2 * k:-2 * k]


def step(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


Y, X = np.mgrid[0:N, 0:N].astype(np.float32)
X /= px; Y /= px                          # Y runs down the picture, and down the ship
h = np.zeros((N, N), np.float32)          # height in millimetres
tone = np.zeros((N, N), np.float32)
edge = np.full((N, N), 9., np.float32)    # metres to the nearest seam
under = np.zeros((N, N), np.float32)      # how far below a horizontal seam
source = np.zeros(N, np.float32)
ROWS = [0., 2., 4., 6., 8.]
bolts = []
for i, (a, b) in enumerate(zip(ROWS, ROWS[1:])):
    m = (Y >= a) & (Y < b)
    d = np.minimum(Y - a, b - Y)
    edge = np.where(m, np.minimum(edge, d), edge)
    under = np.where(m, Y - a, under)
    x0 = (.9, 2.7, .1, 1.8)[i]
    for k in range(2):
        xs = (x0 + k * 4.) % M
        dx = np.abs((X - xs + M / 2) % M - M / 2)
        edge = np.where(m, np.minimum(edge, dx), edge)
        tone[m & (((X - xs) % M) < 4.)] = g.normal()
        for s in (-1, 1):                  # a double row of rivets on both sides of the joint
            for q in np.arange(a + .16, b - .1, .21):
                bolts.append(((xs + s * .085) % M, q))
    # one plate lies over the next: the lower edge of the upper one stands out 9 mm
    h += np.where(m, 5. * step(0, .10, Y - a) * 0 + 8. * step(b - .16, b - .10, Y), 0)
    for q in np.arange(.105, M, .21):
        bolts.append((q, b - .075)); bolts.append(((q + .105) % M, a + .10))
# frames behind the plating: it has dented in a little between them
ripple = .5 - .5 * np.cos(X / .8 * 2 * np.pi)
soft = big(noise(512, 1.9, 11))
h += -3.2 * ripple * (.55 + .30 * soft) * step(0, .35, edge) + 1.6 * soft
# the seams
weld = np.exp(-(edge / .011) ** 2)
h += weld * (1.8 + .8 * big(noise(1024, .3, 12)))
# rivets: round heads of 5 cm
rivet = np.zeros((N, N), np.float32); r = .024
q = int(r * px * 1.7)
yy, xx = np.mgrid[-q:q + 1, -q:q + 1].astype(np.float32) / px
dome = np.sqrt(np.clip(1 - (np.hypot(xx, yy) / r) ** 2, 0, 1)).astype(np.float32)
ring = np.exp(-((np.hypot(xx, yy) - r * 1.12) / .0045) ** 2).astype(np.float32)
dirt = np.zeros((N, N), np.float32)
for bx, by in bolts:
    iy, ix = int(round(by * px)), int(round(bx * px))
    ys, xs = np.arange(iy - q, iy + q + 1) % N, np.arange(ix - q, ix + q + 1) % N
    rivet[np.ix_(ys, xs)] = np.maximum(rivet[np.ix_(ys, xs)], dome); dirt[np.ix_(ys, xs)] = np.maximum(dirt[np.ix_(ys, xs)], ring)
h += rivet * 11.
# paint: brush and roller, orange peel
peel = noise(N, .55, 13); fine = big(noise(1024, .9, 14))
h += peel * .05 + fine * .10
# chips, where water stands: along the seams and round the rivets
wear = big(noise(1024, 1.1, 15)) + .55 * peel * .4
near = np.exp(-(edge / .05) ** 2) * .9 + dirt * .55 + np.exp(-((Y % 2. - 1.93) / .05) ** 2) * .5
chip = step(2.75, 3.05, wear + near * 1.55)
h -= chip * .55
# rust has run down: every column starts at a chip or a rivet and fades below
start = np.clip(chip * .9 + dirt * (big(noise(256, .8, 16)) > 1.25) * .8 + weld * (big(noise(256, 1., 17)) > 1.2) * .6, 0, 1)
run = np.zeros((N, N), np.float32); acc = np.zeros(N, np.float32)
fade = np.exp(-1 / (px * np.clip(.42 + .24 * noise(N, .9, 18)[0], .08, 1.2)))
for lap in range(2):                        # twice round, so that it tiles
    for y in range(N):
        acc = np.maximum(acc * fade, start[y])
        run[y] = acc
s = np.pad(run, ((0, 0), (6, 6)), mode="wrap")
run = sum(s[:, 6 + o:N + 6 + o] * w for o, w in ((-4, .08), (-2, .18), (-1, .16), (0, .16), (1, .16), (2, .18), (4, .08)))
streak = run * step(-.9, 1.4, big(noise(1024, .7, 19, (1., .05))))
grime = np.clip(big(noise(1024, .9, 20, (1., .04))) - .5, 0, 3) / 3
# ---- colour: white, the ship's own colours lie over it
c = .93 + tone * .016 + .012 * soft + .010 * fine - .10 * weld - .10 * dirt + .03 * rivet
c = c - .05 * np.exp(-under / .10)
rgb = np.repeat(c[..., None], 3, 2)
mixed = lambda rgb, col, k: rgb * (1 - k[..., None]) + np.array(col, np.float32) * k[..., None]
rgb = mixed(rgb, (.55, .56, .52), np.clip(grime * .34, 0, .5))
rgb = mixed(rgb, (.60, .36, .20), np.clip(streak * .62, 0, .8))
rgb = mixed(rgb, (.40, .19, .10), chip * (.65 + .15 * np.clip(peel, -1, 1)))
rough = .33 + .03 * fine + .28 * np.clip(streak + chip, 0, 1) + .10 * grime + .05 * dirt
ao = 1 - .35 * dirt - .25 * weld


def save(name, a, size=N):
    im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))
    if size != N:
        im = im.resize((size, size), Image.LANCZOS)
    im.save(OUT / ("T_ShipHull_%s.jpg" % name), quality=92, subsampling=0); print("TEXTURE", name, size)


dy, dx = np.roll(h, -1, 0) - np.roll(h, 1, 0), np.roll(h, -1, 1) - np.roll(h, 1, 1)
k = .001 * px / 2 * 1.35                   # millimetres, a little stronger than it is
n = np.dstack([-dx * k, -dy * k, np.ones_like(h)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
save("D", rgb); save("N", n * .5 + .5); save("M", np.dstack([ao, np.clip(rough, .15, .95), np.zeros_like(h)]), 2048)
