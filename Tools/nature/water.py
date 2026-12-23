"""The picture of falling water: Art/Land/T_Fall.png. python3 Tools/nature/water.py

Sixteen metres across, 2.4 seconds of falling down (the material turns metres into seconds, so it hurries as it falls). It repeats both ways.
R: clumps of water, blunt in front and torn behind. G: fine strands. B: how thick the water is over a wider stretch.
"""
from pathlib import Path

import numpy as np
from PIL import Image

W, H = 1024, 2048
r = np.random.RandomState(2618)


def put(img, x, y0, half, long, tall, sway, power):
    """One drop shape: the head at y0 (below), its tail above it."""
    ys = np.arange(int(y0 - long), int(y0) + 1)
    s = np.clip((y0 - ys) / long, 0, 1)
    w = np.maximum(half * (1 - .72 * s) * np.minimum(1, (s + .015) * 14) ** .5, .6)
    c = x + sway * np.sin(s * 5 + x) * half
    m = int(half * 1.3) + 2
    dx = np.arange(-m, m + 1)
    X = np.floor(x) + dx
    d = np.abs(X[None] - c[:, None]) / w[:, None]
    v = tall * np.clip(1 - d * d, 0, 1) * ((1 - s) ** power * np.minimum(1, (s + .01) * 16))[:, None]
    a, b = np.ix_(ys % H, X.astype(int) % W)
    img[a, b] = 1 - (1 - img[a, b]) * (1 - v)


def cloud(fx, fy, seed):
    """Soft noise that repeats, drawn out in the way it falls."""
    q = np.random.RandomState(seed).normal(size=(H, W))
    kx, ky = np.fft.fftfreq(W) * W, np.fft.fftfreq(H) * H
    f = np.fft.fft2(q) * np.exp(-(kx[None] / fx) ** 2 - (ky[:, None] / fy) ** 2)
    n = np.real(np.fft.ifft2(f))
    return n / n.std()


R, G = np.zeros((H, W)), np.zeros((H, W))
for _ in range(330):
    half = r.uniform(7, 34)
    put(R, r.uniform(0, W), r.uniform(0, H), half, half * r.uniform(5, 10), r.uniform(.35, .85), r.uniform(-.35, .35), 1.25)
for _ in range(900):
    half = r.uniform(3, 9)
    put(R, r.uniform(0, W), r.uniform(0, H), half, half * r.uniform(6, 16), r.uniform(.2, .6), r.uniform(-.5, .5), 1.1)
for _ in range(2600):
    half = r.uniform(1.1, 3.4)
    put(G, r.uniform(0, W), r.uniform(0, H), half, r.uniform(60, 420), r.uniform(.25, .85), r.uniform(-1, 1), .8)
R = np.clip(R * (1 + .10 * cloud(120, 60, 1)) + .05 * cloud(200, 90, 2), 0, 1)
B = np.clip(.5 + .20 * cloud(7, 5, 3) + .10 * cloud(22, 14, 4), 0, 1)
out = Path(__file__).resolve().parents[2] / "Art" / "Land"
out.mkdir(parents=True, exist_ok=True)
Image.fromarray((np.stack([R, G, B], 2) * 255).astype(np.uint8)).save(out / "T_Fall.png", optimize=True)
print("T_Fall.png", R.mean().round(3), G.mean().round(3), B.mean().round(3))
