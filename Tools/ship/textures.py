"""Draws and mixes the tiling textures of the ship into Art/Ship/textures (colour _D, normal _N in
DirectX style, occlusion/roughness/metal _M). Needs numpy and Pillow. The photographs are CC0 from Poly Haven.
usage: python textures.py <folder with the downloads> [name ...]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

DL = Path(sys.argv[1])
OUT = Path(__file__).resolve().parents[2] / "Art" / "Ship" / "textures"
OUT.mkdir(parents=True, exist_ok=True)
N = 2048
rng = np.random.default_rng(7)


def photo(name, kind, size=N):
    im = Image.open(DL / name / (kind + ".jpg")).convert("RGB")
    if im.size != (size, size):
        im = im.resize((size, size), Image.LANCZOS)
    return np.asarray(im, np.float32) / 255


def save(name, kind, a, size=None):
    a = np.clip(a, 0, 1)
    im = Image.fromarray((a * 255 + .5).astype(np.uint8))
    if size:
        im = im.resize((size, size), Image.LANCZOS)
    im.save(OUT / ("T_Ship%s_%s.jpg" % (name, kind)), quality=94, subsampling=0)


def noise(n=N, beta=1.6, seed=0, stretch=(1, 1)):
    """Tiling noise with a 1/f^beta spectrum, mean 0, deviation 1."""
    g = np.random.default_rng(seed)
    fy = np.fft.fftfreq(n)[:, None] * n * stretch[1]
    fx = np.fft.rfftfreq(n)[None] * n * stretch[0]
    f = np.sqrt(fx * fx + fy * fy)
    f[0, 0] = 1
    s = (g.normal(size=f.shape) + 1j * g.normal(size=f.shape)) / f ** beta
    s[0, 0] = 0
    a = np.fft.irfft2(s, (n, n)).astype(np.float32)
    return (a - a.mean()) / a.std()


def blur(a, r):
    """Tiling gaussian blur."""
    n, m = a.shape[:2]
    fy, fx = np.fft.fftfreq(n)[:, None], np.fft.rfftfreq(m)[None]
    k = np.exp(-2 * (np.pi * r) ** 2 * (fx * fx + fy * fy))
    return np.fft.irfft2(np.fft.rfft2(a) * k, (n, m)).astype(np.float32)


def normal(h, strength):
    """Height (in texels) to a DirectX normal map."""
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .5 * strength
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .5 * strength       # image y runs down
    n = np.dstack([-dx, -dy, np.ones_like(h)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    # DirectX: green grows downwards in the picture
    return n * .5 + .5


def orm(rough, ao=1., metal=0.):
    b = np.ones((N, N), np.float32)
    return np.dstack([b * ao, b * rough, b * metal])


def grey(a, mean=.85, contrast=1., limit=.98):
    """A photograph as a light grey map, so that the colour can come from the model."""
    l = a @ np.array([.3, .59, .11], np.float32)
    l = blur(l, 0.01)
    l = l / blur(l, 180).clip(.02)            # take out the large patches
    l = 1 + (l - 1) * contrast
    return np.repeat(np.clip(l * mean, 0, limit)[..., None], 3, 2)


def paint():
    h = noise(beta=.9, seed=1) * .10 + noise(beta=1.7, seed=2) * .5
    g = noise(beta=1.4, seed=3)
    fine = noise(beta=.5, seed=4)
    c = .955 + .012 * g + .006 * fine
    spots = np.clip(noise(beta=1.1, seed=5) - 2.6, 0, 1)
    c = c - spots * .10
    save("Paint", "D", np.dstack([c, c, c * .995]))
    save("Paint", "N", normal(h, .22), 1024)
    save("Paint", "M", orm(np.clip(.36 + .045 * noise(beta=1.5, seed=6) + .02 * fine + spots * .2, .2, .8)), 1024)


def plate(name="Plate", wet=False):
    # 12 x 12 m of hull: three rows of plates, welded, with the frames just showing through
    px = N / 12.
    Y, X = np.mgrid[0:N, 0:N].astype(np.float32) / px
    h = np.zeros((N, N), np.float32)
    tone = np.zeros((N, N), np.float32)
    bead = np.zeros((N, N), np.float32)
    rows = [0, 2.5, 5.0, 7.4, 9.7, 12]
    g = np.random.default_rng(3)
    for i, (a, b) in enumerate(zip(rows, rows[1:])):
        m = (Y >= a) & (Y < b)
        bead = np.maximum(bead, np.exp(-((Y - a + 6) % 12 - 6) ** 2 / (2 * .012 ** 2)))
        x0 = g.uniform(0, 12)
        for k in range(2):
            xs = (x0 + k * 6) % 12
            d = (X - xs + 6) % 12 - 6
            bead = np.maximum(bead, np.where(m, np.exp(-d * d / (2 * .012 ** 2)), 0))
            inside = m & (((X - xs) % 12) < 6)
            tone[inside] = g.normal()
    ripple = .5 + .5 * np.cos(X / .8 * 2 * np.pi)                       # frames behind the plating
    soft = blur(noise(beta=1.9, seed=11), 14)
    h = bead * 1.4 * (1 + .3 * noise(beta=.4, seed=12)) + (ripple ** 3) * -1.1 * (.6 + .4 * soft) + soft * 2.2 + noise(beta=1., seed=13) * .05
    streak = blur(noise(beta=1., seed=14, stretch=(.035, 1)), 1.2)
    streak = streak - blur(streak, 45)
    streak = np.clip(streak / streak.std() - 1.1, 0, 3) / 3 * np.clip(.5 + .6 * soft, 0, 1)
    c = .94 + tone * .010 + .010 * noise(beta=1.6, seed=15) - bead * .05
    rgb = np.dstack([c, c, c])
    rust = np.array([.62, .42, .27], np.float32)
    k = (streak * (.16 if not wet else .7))[..., None]
    rgb = rgb * (1 - k) + rgb * rust * k
    if wet:
        alg = np.clip(.35 + .5 * noise(beta=1.3, seed=16) + .35 * noise(beta=1.2, seed=17, stretch=(1.4, .25)), 0, 1)[..., None]
        rgb = rgb * (1 - .55 * alg) + np.array([.42, .47, .36], np.float32) * .55 * alg
        sp = np.clip(noise(beta=.8, seed=18) - 1.7, 0, 1)[..., None]
        rgb = rgb * (1 - sp) + np.array([.75, .74, .66], np.float32) * sp
    save(name, "D", rgb)
    save(name, "N", normal(h, .55 if not wet else .8))
    rough = .34 + .04 * noise(beta=1.5, seed=19) + streak * .25 + (0 if not wet else .22)
    save(name, "M", orm(np.clip(rough, .18, .95), ao=1 - bead * .25), 1024)


def teak():
    # 2.4 x 2.4 m: twenty boards of 12 cm running up the picture, with black caulking
    src, sn, sm = photo("teak_veneer", "Diffuse"), photo("teak_veneer", "nor_dx"), photo("teak_veneer", "arm")
    if True:        # the grain should run up the picture
        src, sm = np.rot90(src), np.rot90(sm)
    n = 20
    out, rough, gap = np.zeros((N, N, 3), np.float32), np.zeros((N, N), np.float32), np.zeros((N, N), np.float32)
    g = np.random.default_rng(5)
    edges = np.round(np.linspace(0, N, n + 1)).astype(int)
    rise = np.zeros((N, N), np.float32)
    for i in range(n):
        a, b = edges[i], edges[i + 1]
        cut = sorted(((i * .37 + .13) % 1 * N, ((i * .37 + .13) % 1 * N + N * .55) % N))
        for j in range(2):
            y0, y1 = int(cut[j]), int(cut[(j + 1) % 2]) + (N if j else 0)
            ys = np.arange(y0, y1) % N
            ox, oy = g.integers(0, N - (b - a)), g.integers(0, N)
            piece = src[(np.arange(len(ys)) + oy) % N][:, ox:ox + b - a]
            tint = np.array([1, .985, .96]) ** g.normal(0, 1.4) * np.exp(g.normal(0, .075))
            out[ys, a:b] = piece * tint
            rough[ys, a:b] = sm[(np.arange(len(ys)) + oy) % N][:, ox:ox + b - a, 1]
            rise[ys, a:b] = g.normal(0, .5)
            for q in (-2, -1, 0, 1, 2):
                gap[(y0 + q) % N, a:b] = 1
        for q in range(-3, 4):
            gap[:, (a + q) % N] = 1
    gap = blur(gap, .8)
    lum = out.mean(2, keepdims=True)
    out = lum + (out - lum) * .62                                    # washed by sun and salt
    out = out / out.mean() * .46 * np.array([1.05, 1, .93])
    out *= (1 + .035 * noise(beta=1.5, seed=8))[..., None]
    out = out * (1 - gap[..., None]) + np.array([.035, .035, .038]) * gap[..., None]
    fine = out.mean(2)
    h = -gap * 3.0 + rise * (1 - gap) + (fine - blur(fine, 3)) * 14 * (1 - gap)
    save("Teak", "D", out)
    save("Teak", "N", normal(blur(h, .7), .55))
    save("Teak", "M", orm(np.clip(.62 + (rough - rough.mean()) * .5 + gap * .1, .3, .95), ao=1 - gap * .35), 1024)


def tinted(name, src, mean, contrast, rough=None, size=1024):
    save(name, "D", grey(photo(src, "Diffuse"), mean, contrast), size)
    save(name, "N", photo(src, "nor_dx"), size)
    m = photo(src, "arm")
    if rough is not None:
        m[..., 1] = np.clip(m[..., 1] - m[..., 1].mean() + rough, .05, 1)
    m[..., 2] = 0
    save(name, "M", m, size)


def whole(name, src, gain=1., sat=1., rough=None, size=2048, tint=(1, 1, 1)):
    a = photo(src, "Diffuse")
    l = a.mean(2, keepdims=True)
    save(name, "D", (l + (a - l) * sat) * gain * np.array(tint, np.float32), size)
    save(name, "N", photo(src, "nor_dx"), size)
    m = photo(src, "arm")
    if rough is not None:
        m[..., 1] = np.clip(m[..., 1] - m[..., 1].mean() + rough, .03, 1)
    save(name, "M", m, 1024)


def mosaic():
    # 2 x 2 m, tiles of 5 cm
    n, t = 40, N / 40
    Y, X = np.mgrid[0:N, 0:N].astype(np.float32)
    u, v = (X / t) % 1, (Y / t) % 1
    i, j = (X / t).astype(int), (Y / t).astype(int)
    g = np.random.default_rng(9)
    tone = np.clip(g.normal(0, 1, (n, n)), -2, 2).astype(np.float32)[j, i]
    hue = g.normal(0, 1, (n, n)).astype(np.float32)[j, i]
    tx, ty = g.normal(0, 1, (n, n)).astype(np.float32)[j, i], g.normal(0, 1, (n, n)).astype(np.float32)[j, i]
    d = np.minimum(np.minimum(u, 1 - u), np.minimum(v, 1 - v)) * t
    tile = np.clip((d - 1.6) / 1.6, 0, 1)
    c = .87 + .055 * tone
    rgb = np.dstack([c * (1 + .03 * hue), c, c * (1 - .02 * hue)])
    grout = .80 + .03 * noise(beta=.8, seed=21)
    rgb = rgb * tile[..., None] + np.dstack([grout] * 3) * (1 - tile[..., None])
    h = np.clip((d - 1.2) / 4., 0, 1) * 2.4 + (u - .5) * tx * .5 + (v - .5) * ty * .5
    save("Mosaic", "D", rgb)
    save("Mosaic", "N", normal(h, .5))
    save("Mosaic", "M", orm(.12 + .6 * (1 - tile), ao=.85 + .15 * tile), 1024)


def turf():
    # 2 x 2 m artificial grass, drawn blade by blade, in light grey-green so that it can be tinted
    im = Image.new("L", (N, N), 70)
    hm = Image.new("L", (N, N), 40)
    d, dh = ImageDraw.Draw(im), ImageDraw.Draw(hm)
    g = np.random.default_rng(12)
    for k in range(150000):
        x, y = g.uniform(0, N, 2)
        a = g.uniform(0, 2 * np.pi)
        L = g.uniform(9, 26)
        t = int(np.clip(95 + 150 * (k / 150000) ** 1.4 + g.normal(0, 16), 40, 255))
        q = int(40 + 200 * k / 150000)
        p = [(x, y), (x + L * np.cos(a), y + L * np.sin(a))]
        for ox in ((0, -N) if x > N - 30 else (0, N) if x < 30 else (0,)):
            for oy in ((0, -N) if y > N - 30 else (0, N) if y < 30 else (0,)):
                s = [(u + ox, v + oy) for u, v in p]
                d.line(s, fill=t, width=2)
                dh.line(s, fill=q, width=2)
    c = np.asarray(im, np.float32) / 255
    h = blur(np.asarray(hm, np.float32) / 255, .8)
    c = c * (.86 + .14 * h) * (1 + .03 * noise(beta=1.6, seed=22))
    save("Turf", "D", np.dstack([c * .97, c, c * .9]))
    save("Turf", "N", normal(h * 5, .6))
    save("Turf", "M", orm(.82, ao=.6 + .4 * np.clip(h * 1.5, 0, 1)), 1024)


def steel():
    s = blur(noise(beta=.35, seed=31, stretch=(.02, 1)), .5)
    s /= s.std()
    c = .80 + .018 * s + .012 * noise(beta=1.6, seed=32)
    save("Steel", "D", np.dstack([c, c, c * 1.01]), 1024)
    save("Steel", "N", normal(s * .12, .35), 1024)
    save("Steel", "M", orm(np.clip(.24 + .03 * s + .03 * noise(beta=1.5, seed=33), .1, .6), metal=1.), 1024)


def rock():
    a = photo("rock_face_03", "Diffuse")
    l = a.mean(2, keepdims=True)
    save("Rock", "D", (l + (a - l) * .55) * 1.25 * np.array([1.0, .98, .93]))
    save("Rock", "N", photo("rock_face_03", "nor_dx"))
    save("Rock", "M", photo("rock_face_03", "arm"), 1024)


def sheet(size, names, kind, out):
    """Four plant textures of 1K in one of 2K."""
    im = Image.new("RGB", (2048, 2048))
    for i, (folder, stem) in enumerate(names):
        f = DL / folder / "textures" / ("%s_%s_1k.jpg" % (stem, kind))
        a = Image.open(f).convert("RGB").resize((1024, 1024))
        if kind == "nor_gl":
            r, g, b = a.split()
            a = Image.merge("RGB", (r, g.point(lambda v: 255 - v), b))
        im.paste(a, (i % 2 * 1024, i // 2 * 1024))
    if kind == "diff":
        al = Image.new("L", (2048, 2048))
        for i, (folder, stem) in enumerate(names):
            a = Image.open(DL / folder / "textures" / (folder + "_alpha.png"))
            al.paste((a.convert("I").point(lambda v: v / 257.) if a.mode.startswith("I") else a).convert("L").resize((1024, 1024)), (i % 2 * 1024, i // 2 * 1024))
        im.putalpha(al)
        im.save(OUT / "T_ShipFlora_D.png")
        return
    im.save(OUT / ("T_ShipFlora_%s.jpg" % out), quality=94, subsampling=0)


def flora():
    names = [("fern_02", "fern_02"), ("calathea_orbifolia_01", "calathea_orbifolia_01"), ("anthurium_botany_01", "anthurium_botany_01"),
             ("pachira_aquatica_01", "pachira_aquatica_01_leaves")]
    for kind, out in (("diff", "D"), ("nor_gl", "N"), ("arm", "M")):
        sheet(2048, names, kind, out)


def net():
    """A knotted net and, in the second half, a wire mesh: white with alpha."""
    n = 512
    im = Image.new("RGBA", (n, n), (255, 255, 255, 0))
    d = ImageDraw.Draw(im)
    for k in range(0, n + 1, 64):
        for o in (0,):
            d.line([(k, 0), (k, n)], fill=(255, 255, 255, 255), width=7)
            d.line([(0, k), (n, k)], fill=(255, 255, 255, 255), width=7)
    im.save(OUT / "T_ShipNet_D.png")


def fall():
    """Falling water: streaks in alpha, tiling both ways."""
    a = blur(noise(1024 * 2, beta=1.0, seed=41, stretch=(.06, 1)), 1.)
    a = a / a.std()
    b = noise(2048, beta=1.3, seed=42, stretch=(.25, 1))
    v = np.clip(.42 + .24 * a + .12 * b, 0, 1)
    save("Fall", "D", np.dstack([v, v, v]), 1024)


JOBS = dict(paint=paint, plate=plate, wet=lambda: plate("Wet", True), teak=teak, rubber=lambda: tinted("Rubber", "rubberized_track", .80, .55, .82),
            fabric=lambda: tinted("Fabric", "rough_linen", .86, .6, .85), mosaic=mosaic, turf=turf, steel=steel, rock=rock,
            stone=lambda: whole("Stone", "terrazzo_tiles", 1.9, .22, .16, 2048, (1.0, .985, .95)), bark=lambda: whole("Bark", "palm_tree_bark", 1.0, .8),
            paving=lambda: whole("Paving", "concrete_tiles_02", 1.95, .5, None, 2048), concrete=lambda: whole("Concrete", "concrete_wall_008", 1., .6),
            asphalt=lambda: whole("Asphalt", "clean_asphalt", .8, .5), wood=lambda: whole("Wood", "oak_veneer_01", 1., .9, .38),
            flora=flora, net=net, fall=fall)
for job in (sys.argv[2:] or JOBS):
    JOBS[job]()
    print("TEXTURE", job, flush=True)
