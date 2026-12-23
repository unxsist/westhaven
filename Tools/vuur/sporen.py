"""What wheels, shoes and paws leave behind: Art/Vuur/Sporen.png, 1024 x 1024, eight strips next to each other that repeat from top to bottom.
Red and green: how the ground leans there. Blue: how high it lies (half is the ground itself). Alpha: how far the track reaches.
0 car tyre, 1 coarse tyre, 2 rubber on the road, 3 a soft rut, 4 a narrow tyre, 5 four prints (shoe, bare foot, paw, hoof), 6 grass that lies flat, 7 wet.
Drawn here from numbers only; run: python3 sporen.py"""
import numpy as np
from pathlib import Path
from PIL import Image
W, H, C = 1024, 1024, 128
rng = np.random.default_rng(11)
out = np.zeros((H, W, 4), np.float32)
x = ((np.arange(C) + .5) / C * 2 - 1)[None, :].repeat(H, 0)      # -1..1 across
v = ((np.arange(H) + .5) / H)[:, None].repeat(C, 1)              # 0..1 along, and round again


def soft(a, b, t):
    t = np.clip((t - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def grain(sx, sy, seed):
    """Noise that repeats from top to bottom and has cells of sx by sy pixels."""
    r = np.random.default_rng(seed).standard_normal((H, C)).astype(np.float32)
    fy = np.fft.fftfreq(H)[:, None]; fx = np.fft.fftfreq(C)[None, :]
    g = np.real(np.fft.ifft2(np.fft.fft2(r) * np.exp(-2 * np.pi ** 2 * ((fx * sx) ** 2 + (fy * sy) ** 2) * .25)))
    return g / (g.std() + 1e-9)


def wave(t):
    """0..1..0, straight sides."""
    t = t - np.floor(t)
    return 1 - np.abs(2 * t - 1)


def strip(k, height, cover, lean=1., deep=9.):
    gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * .5
    gx = np.gradient(height, axis=1)
    n = np.stack([-gx * deep * lean, -gy * deep * lean, np.ones_like(gx)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)
    p = out[:, k * C:(k + 1) * C]
    p[..., 0] = n[..., 0] * .5 + .5; p[..., 1] = n[..., 1] * .5 + .5; p[..., 2] = np.clip(height * .5 + .5, 0, 1); p[..., 3] = np.clip(cover, 0, 1)


ax = np.abs(x); rough = grain(5, 5, 1) * .10 + grain(14, 18, 2) * .12
# A trough with walls: the ground that was pushed aside lies along it.
def trough(half, rim):
    return -soft(half + .05, half - .06, ax) + .55 * np.exp(-((ax - half - rim) / rim) ** 2 * 1.6)


# 0: four grooves along, and slanting cuts between them that change sides in the middle.
groove = sum(np.exp(-((x - g) / .045) ** 2) for g in (-.36, -.12, .12, .36))
cuts = soft(.62, .80, wave(v * 56 + np.sign(x) * ax * 1.3)) * soft(.10, .16, ax)
h = trough(.62, .13) * (1 + .0 * v) + (.62 * np.maximum(groove, cuts * .85)) * soft(.64, .56, ax) + rough * .5
strip(0, h, soft(.96, .70, ax + rough * .25))
# 1: thick lugs like arrows.
lug = soft(.38, .56, wave(v * 20 + ax * 1.15 + (x > 0) * .5)) * soft(.03, .12, ax)
h = trough(.66, .13) + .95 * (1 - lug) * soft(.68, .58, ax) + rough * .6
strip(1, h, soft(.97, .72, ax + rough * .25))
# 2: rubber: dark bands with the grooves of the tyre left open, thinner where it skipped.
band = soft(.74, .60, ax) * (1 - .72 * np.clip(groove, 0, 1)) * (.80 + .20 * soft(-.8, .8, grain(4, 90, 3))) * (.86 + .14 * soft(-.6, .6, grain(3, 3, 4)))
strip(2, np.zeros((H, C), np.float32) + rough * .05, band, deep=2.)
# 3: a rut without any tread, for dry sand that runs back.
h = trough(.52, .20) * (.86 + .14 * grain(40, 60, 5) * .5) + rough * 1.1
strip(3, h, soft(.99, .62, ax + rough * .2))
# 4: a narrow one with a zigzag.
z = soft(.35, .65, wave(v * 40 + .5 * wave(x * 2.2)))
h = trough(.40, .14) + .55 * z * soft(.42, .32, ax) + rough * .5
strip(4, h, soft(.88, .55, ax + rough * .25))
# 5: prints, each a quarter of the strip: 128 wide, 256 long; the toes point up.
py = np.arange(256); px = np.arange(C); X, Y = np.meshgrid((px + .5) / C * 2 - 1, 1 - (py + .5) / 256 * 2)      # Y up, -1..1, twice as long as wide
Y2 = Y * 2


def blob(cx, cy, rx, ry, turn=0., hard=.16):
    c, s = np.cos(turn), np.sin(turn); a = (X - cx) * c + (Y2 - cy) * s; b = -(X - cx) * s + (Y2 - cy) * c
    d = np.sqrt((a / rx) ** 2 + (b / ry) ** 2)
    return soft(1 + hard, 1 - hard, d)


sole = np.maximum(np.maximum(blob(.03, .62, .50, .86), blob(-.02, -1.02, .40, .62)), blob(0., -.25, .30, .75))
tread = soft(.45, .62, wave(Y2 * 3.1 + .35 * np.cos(X * 5)))
shoe = (sole, -sole * (.55 + .45 * tread))
foot = np.maximum(np.maximum(blob(-.06, .30, .44, .52), blob(.02, -1.05, .33, .50)), blob(.10, -.35, .24, .72))
toes = np.maximum.reduce([blob(-.36, 1.10, .17, .21), blob(-.10, 1.20, .12, .16), blob(.10, 1.15, .11, .15), blob(.27, 1.03, .10, .14), blob(.42, .88, .09, .13)])
bare = (np.maximum(foot, toes), -np.maximum(foot, toes))
pad = np.maximum.reduce([blob(0., -.55, .52, .44), blob(-.27, -.80, .26, .26), blob(.27, -.80, .26, .26)])
paws = np.maximum.reduce([blob(-.56, .22, .20, .30, .3), blob(-.21, .66, .20, .32, .1), blob(.21, .66, .20, .32, -.1), blob(.56, .22, .20, .30, -.3), blob(-.21, 1.10, .05, .10), blob(.21, 1.10, .05, .10)])
paw = (np.maximum(pad, paws), -np.maximum(pad, paws))
hoofs = np.maximum(blob(-.27, 0., .25, .80, -.12), blob(.27, 0., .25, .80, .12)); hoof = (hoofs, -hoofs)
h = np.zeros((H, C), np.float32); c = np.zeros((H, C), np.float32)
import PIL.ImageFilter as F
def wide(a, r): return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).filter(F.GaussianBlur(r)), np.float32) / 255
for i, (m, deep) in enumerate((shoe, bare, paw, hoof)):
    rim = np.clip(wide(m, 9) * 1.7, 0, 1) * (1 - m)
    h[i * 256:(i + 1) * 256] = deep + .5 * rim; c[i * 256:(i + 1) * 256] = np.clip(np.maximum(m, rim * 1.2), 0, 1) * soft(1., .90, np.maximum(np.abs(X), np.abs(Y)))
strip(5, h + rough * .3, c)
# 6: grass that lies down along the way he went, and a little earth that shows.
blades = grain(2.2, 46, 6) * .5 + grain(3.5, 20, 7) * .4
strip(6, blades * .35, soft(.92, .50, ax + grain(6, 22, 8) * .10) * (.62 + .38 * soft(-.7, .9, blades)), deep=5.)
# 7: wet: an even dark band with a torn edge.
strip(7, np.zeros((H, C), np.float32), soft(.80, .52, ax + grain(7, 12, 9) * .10) * (.72 + .28 * soft(-.9, .4, grain(9, 16, 10))), deep=0.)
im = np.clip(out * 255 + .5, 0, 255).astype(np.uint8)
where = Path(__file__).resolve().parents[2] / "Art" / "Vuur" / "Sporen.png"
Image.fromarray(im, "RGBA").save(where)
# To look at: lit from the left, on sand.
n = out[..., :3] * 2 - 1; light = np.clip(n[..., 0] * -.6 + n[..., 1] * -.35 + .72, 0, 1.4)
a = out[..., 3:]; dark = .75 + .5 * (out[..., 2:3] - .5)
sand = np.array([.80, .66, .46]); see = sand * (1 - a) + sand * light[..., None] * 1.25 * dark * a
see[:, 2 * C:3 * C] = .35 * (1 - a[:, 2 * C:3 * C] * .85); see[:, 7 * C:] = .5 * (1 - a[:, 7 * C:] * .6)
Image.fromarray((np.clip(see, 0, 1) * 255).astype(np.uint8)).save(where.parents[2] / "proef" / "sporen.jpg", quality=90)
print("SPOREN OK", im.shape)
