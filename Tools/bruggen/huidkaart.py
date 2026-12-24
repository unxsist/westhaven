"""The skin of the big river animals: two relief pictures that repeat, made of nothing but numbers (Python with numpy and pillow, no Blender).
  python Tools/bruggen/huidkaart.py        writes Art/Bruggen/Tex/T_BrugSchub_N.png (the scales of the crocodile) and T_BrugVacht_N.png (the fur of the beaver and the otter)
Red and green: how the skin leans, away from what is high (red: to the right, green: down in the picture). Tools/BruggenArt.py lays them on from three sides (M_BrugHuid)."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

UIT = Path(__file__).resolve().parents[2] / "Art" / "Bruggen" / "Tex"
N = 1024 if "klein" not in sys.argv else 384              # klein: a quick small one, to look at
M = N / 1024
rng = np.random.default_rng(11)


def zeef(sx, sy, seed):
    """Noise that repeats: soft over sx points across and sy points down, between about -2 and 2."""
    w = np.fft.rfft2(np.random.default_rng(seed).standard_normal((N, N)))
    fy, fx = np.fft.fftfreq(N)[:, None], np.fft.rfftfreq(N)[None]
    q = np.fft.irfft2(w * np.exp(-2 * np.pi ** 2 * ((fx * sx * M) ** 2 + (fy * sy * M) ** 2)), (N, N))
    q -= q.mean()
    return q / q.std()


def zacht(h, s):
    """The picture h, softer over s points."""
    fy, fx = np.fft.fftfreq(N)[:, None], np.fft.rfftfreq(N)[None]
    return np.fft.irfft2(np.fft.rfft2(h) * np.exp(-2 * np.pi ** 2 * (fx ** 2 + fy ** 2) * (s * M) ** 2), (N, N))


def schuif(h, dx, dy):
    """The picture h, every point fetched dx, dy further; round the edges."""
    y, x = np.mgrid[0:N, 0:N].astype(float)
    x, y = (x + dx * M) % N, (y + dy * M) % N
    i, j = np.floor(x).astype(int), np.floor(y).astype(int)
    a, b = x - i, y - j
    i1, j1 = (i + 1) % N, (j + 1) % N
    i, j = i % N, j % N
    return (h[j, i] * (1 - a) + h[j, i1] * a) * (1 - b) + (h[j1, i] * (1 - a) + h[j1, i1] * a) * b


def schubben(rijen=12):
    """Round scales that push against each other: big and small ones, each a little cushion with a groove round it."""
    c = N / rijen
    J, I = np.mgrid[0:rijen, 0:rijen]
    px = (I + .5 * (J % 2) + .5 + rng.uniform(-.24, .24, I.shape)) * c
    py = (J + .5 + rng.uniform(-.24, .24, I.shape)) * c
    maat = rng.uniform(-.16, .16, I.shape) * c
    y, x = np.mgrid[0:N, 0:N].astype(float)
    x, y = x + 5 * M * zeef(26, 26, 3), y + 5 * M * zeef(26, 26, 4)
    d1, d2 = np.full((N, N), 1e9), np.full((N, N), 1e9)
    bol = np.zeros((N, N))
    hoog = rng.uniform(.75, 1.15, I.shape)
    for j in range(rijen):
        for i in range(rijen):
            dx = (x - px[j, i] + N / 2) % N - N / 2
            dy = (y - py[j, i] + N / 2) % N - N / 2
            d = np.hypot(dx, dy) - maat[j, i]
            eerst = d < d1
            d2 = np.where(eerst, d1, np.minimum(d2, d))
            bol = np.where(eerst, hoog[j, i], bol)
            d1 = np.where(eerst, d, d1)
    rand = np.clip((d2 - d1) / (.70 * c), 0, 1)                      # 0 in the groove, 1 well inside
    h = bol * (1 - (1 - rand) ** 2.4) * .30 * c - .10 * d1 ** 2 / c
    return zacht(h, 4) + .30 * M * zeef(6, 6, 5)


def vacht():
    """Locks of hair that lie over each other and curl, combed downwards."""
    h = 8. * zeef(17, 46, 21) + 3.6 * zeef(7, 40, 22) + 1.1 * zeef(3., 26, 23)
    return schuif(h, 22 * zeef(60, 70, 24) + 7 * zeef(26, 38, 25), 40 * zeef(34, 90, 26))


def reken(h, steil):
    """The lean of a height; the steepest two in a hundred lean `steil`."""
    gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / 2
    g = np.hypot(gx, gy)
    f = steil / np.quantile(g, .98)
    n = np.stack([-gx * f, -gy * f, np.ones_like(h)], 2)
    return n / np.linalg.norm(n, axis=2, keepdims=True)


if __name__ == "__main__":
    UIT = UIT if "klein" not in sys.argv else Path("tmp/huid")
    UIT.mkdir(parents=True, exist_ok=True)
    for naam, h, steil in (("Schub", schubben(), .95), ("Vacht", vacht(), .70)):
        n = reken(h, steil)
        Image.fromarray(np.clip(n * 127.5 + 128, 0, 255).astype(np.uint8)).save(UIT / f"T_Brug{naam}_N.png", optimize=True)
        naad = max(np.abs(n[0] - n[-1]).max(), np.abs(n[:, 0] - n[:, -1]).max())
        gewoon = max(np.abs(n[1:] - n[:-1]).max(), np.abs(n[:, 1:] - n[:, :-1]).max())
        licht = np.clip(n @ np.array([-.5, -.6, .62]), 0, 1)              # to look at: two by two, lit from the top left
        Image.fromarray((np.tile(licht, (2, 2)) * 255).astype(np.uint8)).resize((1024, 1024)).save(UIT / f"kijk_{naam}.png") if "kijk" in sys.argv else None
        print("HUID", naam, "edge", round(float(naad), 3), "ordinary step", round(float(gewoon), 3), "mean", np.round(n.mean((0, 1)), 3))
