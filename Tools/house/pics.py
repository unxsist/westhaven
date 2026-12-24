"""All pictures in the house, drawn with Pillow: posters, photos, crayon drawings, game screens, the play carpet.
usage: python pics.py     writes Art/House/Textures/T_Pics.jpg, T_RoadRug.jpg, T_Screen.jpg, T_Aquarium.jpg and Art/House/pics.json (uv rectangles)"""
import json, math, random
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops, ImageOps

ROOT = Path(__file__).resolve().parents[2]; ART = ROOT / "Art"; OUT = ART / "House" / "Textures"
F1, F2 = str(ART / "Fonts/Barlow-ExtraBold.ttf"), str(ART / "Fonts/BarlowCondensed-BlackItalic.ttf")
R = random.Random(7); N = np.random.default_rng(7)
ITEMS = {}


def font(px, slant=False):
    return ImageFont.truetype(F2 if slant else F1, int(px))


def text(d, x, y, s, px, col, slant=False, anchor="mm", edge=0, edgecol="#000"):
    d.text((x, y), s, font=font(px, slant), fill=col, anchor=anchor, stroke_width=int(edge), stroke_fill=edgecol)


def grad(w, h, a, b, bend=1., radial=None):
    a, b = [np.array(ImageColor(c), float) for c in (a, b)]
    if radial:
        yy, xx = np.mgrid[0:h, 0:w]; t = np.clip(np.hypot((xx / w - radial[0]) * w / h, yy / h - radial[1]) / radial[2], 0, 1) ** bend
    else:
        t = np.repeat((np.linspace(0, 1, h) ** bend)[:, None], w, 1)
    return Image.fromarray((a + (b - a) * t[..., None]).astype(np.uint8))


def ImageColor(c):
    from PIL import ImageColor as I
    return I.getrgb(c)[:3]


def keep(name, im):
    ITEMS[name] = im.convert("RGB")


# ------------------------------------------------------------------ photos and posters
def photos():
    """Travel pictures: photographs out of the game (Art/Interface/Trip*.png); without those the paintings of the billboards, the fair and the story book."""
    if not (ART / "Interface" / "Trip27.png").exists():
        from_ = [("Stad/Tex/T_StadBord_D.jpg", 2, 5, 0., 1.), ("Park/T_ParkPictures.jpg", 3, 1, .5, .945), ("Wonder/boekje/muur_0.png", 1, 1, 0., 1.), ("Wonder/boekje/muur_1.png", 1, 1, 0., 1.), ("Wonder/boekje/muur_2.png", 1, 1, 0., 1.), ("Stadion/Bouw/Tex/T_StadionKeus.png", 4, 2, 0., 1.)]; got = []
        for file, nx, ny, top, low in from_:
            im = Image.open(ART / file).convert("RGB"); im = im.crop((0, int(im.height * top), im.width, int(im.height * low))); w, h = im.width / nx, im.height / ny
            got += [im.crop((int(x * w), int(y * h), int((x + 1) * w), int((y + 1) * h))) for y in range(ny) for x in range(nx)]
        for i in range(28):
            keep("trip%d" % i, ImageOps.fit(got[(i * 11) % len(got)], (384, 256), Image.LANCZOS))
        return
    for i in range(28):
        im = Image.open(ART / "Interface" / ("Trip%d.png" % i)).convert("RGB"); im = ImageOps.autocontrast(im, cutoff=.4)
        keep("trip%d" % i, im.crop((30, 0, 396, 244)).resize((384, 256), Image.LANCZOS))


POST = [("Chiron", "SNELHEID", "#1d4f8f", "#0b1c33"), ("Boeing747", "REUS VAN DE LUCHT", "#8fd0ee", "#2d7fb5"), ("Brandweer", "TATUU TATAA!", "#f5b63d", "#d8641e"), ("AW139", "REDDING!", "#f2e6cc", "#d9a25c"),
        ("MonsterTruck", "MONSTERKRACHT", "#b7d95a", "#4f8a2f"), ("SeaRay", "AHOI!", "#9fe3dc", "#1d8a94"), ("RedBullF1", "POLE POSITION", "#f4d8d2", "#c43a30"), ("LaFerrari", "VROEM", "#ffd75e", "#e89a1c"),
        ("Tractor", "OP DE BOERDERIJ", "#e9f0c5", "#9fb95b"), ("Cessna172", "VLIEG MEE", "#fbd3b0", "#ef7d57")]


OWN = [("SNELHEID", "#22385c", "#101a2e"), ("REUS VAN DE LUCHT", "#8fd0ee", "#2f7fa8"), ("TATUU TATAA!", "#f6c33c", "#d9641e"), ("DRAAI MEE!", "#efe3c8", "#cf9a52"), ("MONSTERKRACHT", "#b7d95a", "#4f8a2f"),
       ("AHOI!", "#9fe3dc", "#1d8a94"), ("POLE POSITION", "#f4d8d2", "#c43a30"), ("VROEM", "#ffd75e", "#e89a1c"), ("OP DE BOERDERIJ", "#e9f0c5", "#9fb95b"), ("VLIEG MEE", "#fbd3b0", "#ef7d57")]      # with owntoys.py


def posters():
    own = next((d for d in (ART / "House" / "posters", ROOT / "poster") if d.exists()), None)            # studio pictures of our own rides, no background (owntoys.py)
    for i, (m, t, a, b) in enumerate(POST if not own else [("", *o) for o in OWN]):
        w, h = 480, 680; im = grad(w, h, a, b); d = ImageDraw.Draw(im, "RGBA")
        if i % 3 == 0:
            for q in range(-6, 12):
                d.polygon([(q * 70, h), (q * 70 + 34, h), (q * 70 + 34 + 360, 0), (q * 70 + 360, 0)], fill=(255, 255, 255, 16))
        elif i % 3 == 1:
            for q in range(26):
                an = math.tau * q / 26; d.polygon([(w / 2, 400), (w / 2 + 900 * math.cos(an), 400 + 900 * math.sin(an)), (w / 2 + 900 * math.cos(an + .12), 400 + 900 * math.sin(an + .12))], fill=(255, 255, 255, 24))
        else:
            d.ellipse((40, 200, 440, 600), fill=(255, 255, 255, 60)); d.ellipse((80, 240, 400, 560), fill=(255, 255, 255, 40))
        if own:
            p = Image.open(own / ("poster%d.png" % i)).convert("RGBA"); p = p.crop(p.getchannel("A").getbbox()); q = min(452 / p.width, 356 / p.height); p = p.resize((int(p.width * q), int(p.height * q)), Image.LANCZOS)
            im.paste(grad(w, 400, "#ffffff", a if sum(ImageColor(a)) > 420 else "#8fb4dd", .8), (0, 165)); d.ellipse((60, 500, w - 60, 552), fill=(20, 30, 45, 60)); im.paste(p, ((w - p.width) // 2, 540 - p.height - max(0, (330 - p.height) // 3)), p); d.rectangle((0, 159, w, 165), fill="#ffffff"); d.rectangle((0, 565, w, 571), fill="#ffffff")
        else:
            # the studio photo runs from edge to edge; its light grey backdrop takes the colour of the poster
            p = Image.open(ART / "Mods" / m / "preview.png").convert("RGB"); g = np.asarray(p, float); c = np.median(np.concatenate([g[:40, :40].reshape(-1, 3), g[:40, -40:].reshape(-1, 3)]), 0)
            df = np.abs(g - c).max(-1); cx = np.average(np.arange(1280), weights=(df > 60).sum(0) + 1e-6); ph = 620; pw = int(ph * w / 400); bx = int(min(max(cx - pw / 2, 0), 1280 - pw)); p = ImageOps.autocontrast(p.crop((bx, 60, bx + pw, 60 + ph)).resize((w, 400), Image.LANCZOS), cutoff=.3)
            tint = np.array(ImageColor(a if sum(ImageColor(a)) > 420 else "#a9c8ee"), float) * .75 + 64; q = np.asarray(p, float); sat = (q.max(-1) - q.min(-1))[..., None] / 255; q = q * (tint / 255 * (1 - sat) + sat)
            im.paste(Image.fromarray(np.clip(q, 0, 255).astype(np.uint8)), (0, 165)); d.rectangle((0, 159, w, 165), fill="#ffffff"); d.rectangle((0, 565, w, 571), fill="#ffffff")
        px = 92
        while font(px, True).getlength(t) > 420:
            px -= 4
        light = sum(ImageColor(a)) > 420
        text(d, w / 2, 86, t, px, "#1b2a3d" if light else "#ffffff", True); text(d, w / 2, h - 50, "WESTHAVEN", 30, "#ffffff")
        keep("poster%d" % i, im)


# ------------------------------------------------------------------ crayons
GR = None


def crayon(im, pts, col, w=7, wob=1.6):
    global GR
    if GR is None:
        GR = Image.fromarray(np.clip(N.normal(205, 62, (900, 900)), 40, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(.7))
    m = Image.new("L", im.size, 0); d = ImageDraw.Draw(m)
    for q in range(2):
        out = []
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            n = max(1, int(math.hypot(x1 - x0, y1 - y0) / 14))
            for i in range(n):
                t = i / n; out.append((x0 + (x1 - x0) * t + R.gauss(0, wob), y0 + (y1 - y0) * t + R.gauss(0, wob)))
        out.append(pts[-1]); d.line(out, fill=235, width=w - q * 2, joint="curve")
    m = ImageChops.multiply(m, GR.crop((0, 0, *im.size))); im.paste(Image.new("RGB", im.size, col), (0, 0), m)


def scribble(im, box, col, w=8, step=9, tilt=.35):
    x0, y0, x1, y1 = box; pts = []; x = x0 - (y1 - y0) * tilt; up = False
    while x < x1:
        a, b = (x, y1), (x + (y1 - y0) * tilt, y0); pts += [a, b] if up else [b, a]; up = not up; x += step
    crayon(im, [(min(max(p[0], x0), x1), p[1]) for p in pts], col, w, 2.2)


def ring(cx, cy, r, n=22, r2=None):
    return [(cx + r * math.cos(math.tau * i / n), cy + (r2 or r) * math.sin(math.tau * i / n)) for i in range(n + 1)]


def person(im, x, y, h, col, hair="#5b3a22", skirt=False):
    crayon(im, ring(x, y - h * .82, h * .15), "#c98a5e", 5); scribble(im, (x - h * .1, y - h * .93, x + h * .1, y - h * .75), "#f2c29b", 5, 7); crayon(im, [(x - h * .14, y - h * .9), (x - h * .06, y - h), (x + h * .06, y - h), (x + h * .14, y - h * .9)], hair, 7)
    for s in (-1, 1):
        crayon(im, [(x + s * h * .05, y - h * .3), (x + s * h * .09, y)], "#2a3f66", 7); crayon(im, [(x + s * h * .1, y - h * .6), (x + s * h * .3, y - h * .45)], col, 6)
        crayon(im, [(x + s * h * .05, y - h * .84), (x + s * h * .05, y - h * .83)], "#111", 5)
    scribble(im, (x - h * (.17 if skirt else .12), y - h * .66, x + h * (.17 if skirt else .12), y - h * .28), col, 8, 8); crayon(im, [(x - h * .06, y - h * .76), (x, y - h * .73), (x + h * .06, y - h * .76)], "#c8342b", 3)


def sun(im, x=40, y=36):
    crayon(im, ring(x, y, 24), "#f2a81d", 6); scribble(im, (x - 18, y - 18, x + 18, y + 18), "#f8c93a", 7, 8)
    for i in range(10):
        a = math.tau * i / 10; crayon(im, [(x + 32 * math.cos(a), y + 32 * math.sin(a)), (x + 48 * math.cos(a), y + 48 * math.sin(a))], "#f2a81d", 5)


def drawings():
    def paper(w=330, h=240, c="#fbf8f0"):
        im = Image.new("RGB", (w, h), c); return im
    im = paper(); sun(im); scribble(im, (0, 200, 330, 238), "#5fae46", 10, 10)                       # the house with the slide
    crayon(im, [(95, 200), (95, 110), (205, 110), (205, 200)], "#333", 6); crayon(im, [(82, 112), (150, 60), (218, 112)], "#c8342b", 8); scribble(im, (100, 75, 200, 108), "#e05a45", 8)
    crayon(im, [(140, 200), (140, 160), (165, 160), (165, 200)], "#7a4a26", 6)
    for x in (110, 178):
        crayon(im, [(x, 125), (x + 20, 125), (x + 20, 145), (x, 145), (x, 125)], "#2f7fc4", 5)
    crayon(im, [(205, 120), (245, 130), (230, 160), (262, 175), (300, 205)], "#2f9fd6", 9); scribble(im, (270, 205, 328, 225), "#2f9fd6", 8); person(im, 50, 215, 70, "#c8342b"); keep("draw0", im)
    im = paper(); crayon(im, [(0, 190), (330, 190)], "#555", 8)                                     # racing car
    crayon(im, [(40, 180), (45, 140), (110, 130), (140, 95), (205, 95), (230, 130), (290, 145), (295, 180), (40, 180)], "#b3201a", 8); scribble(im, (50, 138, 285, 178), "#e0392c", 10, 9); crayon(im, [(125, 128), (148, 102), (172, 102), (172, 128), (125, 128)], "#2f7fc4", 5)
    for x in (95, 238):
        crayon(im, ring(x, 185, 24), "#222", 9); crayon(im, ring(x, 185, 9), "#777", 6)
    for i in range(4):
        crayon(im, [(5, 110 + i * 14), (32, 108 + i * 14)], "#f2a81d", 5)
    text(ImageDraw.Draw(im), 190, 155, "7", 40, "#fff"); sun(im, 290, 40); keep("draw1", im)
    im = paper(c="#eef4fa"); scribble(im, (0, 190, 330, 238), "#2f7fc4", 10, 9)                       # the biggest ship
    crayon(im, [(30, 190), (15, 140), (315, 140), (290, 190), (30, 190)], "#223", 7); scribble(im, (30, 145, 295, 188), "#3b4b63", 10, 9)
    for j in range(3):
        crayon(im, [(50 + j * 22, 138 - j * 26), (50 + j * 22, 112 - j * 26), (270 - j * 22, 112 - j * 26), (270 - j * 22, 138 - j * 26)], "#333", 5)
        for x in range(62 + j * 22, 262 - j * 22, 20):
            crayon(im, ring(x, 126 - j * 26, 5, 8), "#f2a81d", 4)
    scribble(im, (140, 25, 172, 60), "#c8342b", 8); person(im, 250, 60, 36, "#4f8a4b"); keep("draw2", im)
    im = paper(); sun(im, 285, 40)                                                                    # family and dog
    for x, h, c, s in ((60, 140, "#2f7fc4", False), (120, 130, "#b04a9a", True), (180, 92, "#c8342b", False), (228, 76, "#f2a81d", True)):
        person(im, x, 215, h, c, skirt=s)
    crayon(im, [(262, 215), (262, 190), (304, 190), (304, 215)], "#7a4a26", 8); scribble(im, (262, 178, 304, 196), "#9a6234", 8); crayon(im, ring(308, 172, 13), "#7a4a26", 7); scribble(im, (0, 216, 330, 238), "#5fae46", 9, 10); keep("draw3", im)
    im = paper(c="#1d2a4d")                                                                           # rocket to the moon
    for i in range(26):
        x, y = R.randrange(8, 322), R.randrange(8, 230); crayon(im, [(x - 4, y), (x + 4, y)], "#f8e27a", 4); crayon(im, [(x, y - 4), (x, y + 4)], "#f8e27a", 4)
    crayon(im, ring(268, 56, 36), "#e8e6da", 7); scribble(im, (240, 30, 296, 84), "#d9d6c5", 9, 10); crayon(im, [(130, 190), (130, 90), (155, 45), (180, 90), (180, 190), (130, 190)], "#f4f4f4", 8); scribble(im, (134, 92, 176, 188), "#eeeeee", 9, 8)
    crayon(im, [(128, 92), (155, 44), (182, 92)], "#e0392c", 10); crayon(im, ring(155, 115, 13), "#2f9fd6", 8); crayon(im, [(130, 160), (105, 200), (130, 192)], "#e0392c", 9); crayon(im, [(180, 160), (205, 200), (180, 192)], "#e0392c", 9); scribble(im, (138, 194, 172, 232), "#f2a81d", 8, 7); keep("draw4", im)
    im = paper(); g = "#5c9a3c"                                                                       # dinosaur
    crayon(im, [(30, 180), (90, 150), (120, 100), (190, 92), (225, 50), (285, 52), (292, 78), (240, 88), (228, 130), (215, 200), (190, 200), (186, 160), (140, 160), (134, 200), (108, 200), (104, 170), (30, 180)], g, 8); scribble(im, (112, 104, 222, 156), "#7dbd55", 10, 9); crayon(im, ring(262, 62, 4, 8), "#111", 6)
    for i in range(6):
        crayon(im, [(118 + i * 18, 98 - i * 2), (128 + i * 18, 78 - i * 3), (136 + i * 18, 96 - i * 4)], "#e8822e", 7)
    text(ImageDraw.Draw(im), 70, 45, "RRROAR", 34, "#c8342b", True); scribble(im, (0, 205, 330, 236), "#caa25a", 9, 11); keep("draw5", im)
    im = paper()                                                                                      # rainbow
    for i, c in enumerate(("#d8322b", "#ef8a2a", "#f5cf3a", "#5fae46", "#2f7fc4", "#7b4fa6")):
        crayon(im, [(165 + (135 - i * 13) * math.cos(math.pi + math.pi * t / 16), 190 + (150 - i * 13) * math.sin(math.pi + math.pi * t / 16)) for t in range(17)], c, 12)
    for x in (34, 296):
        crayon(im, ring(x, 196, 24, 14, 15), "#8fb9d8", 9)
    person(im, 165, 226, 70, "#e8822e"); keep("draw6", im)
    im = paper(c="#eaf6fb"); crayon(im, [(40, 120), (90, 96), (250, 92), (296, 112), (250, 134), (90, 136), (40, 120)], "#445", 7); scribble(im, (70, 100, 280, 132), "#f4f4f4", 9, 8); crayon(im, [(150, 130), (112, 190), (136, 190), (196, 130)], "#c8342b", 9); crayon(im, [(60, 108), (34, 66), (58, 66), (84, 100)], "#c8342b", 9)
    for x in range(112, 250, 20):
        crayon(im, ring(x, 110, 5, 8), "#2f7fc4", 5)
    crayon(im, ring(60, 200, 26, 14, 12), "#aac6d8", 8); crayon(im, ring(262, 40, 30, 14, 13), "#aac6d8", 8); keep("draw7", im)


# ------------------------------------------------------------------ screens
def arcade():
    w, h = 480, 400
    im = grad(w, h, "#6a35c9", "#ff9a5c"); d = ImageDraw.Draw(im)                                    # race
    d.ellipse((180, 90, 300, 210), fill="#ffe27a"); [d.rectangle((180, 150 + i * 14, 300, 154 + i * 14), fill="#f5856a") for i in range(5)]
    d.polygon([(0, 190), (90, 130), (170, 190), (260, 140), (350, 190), (430, 145), (480, 180), (480, 230), (0, 230)], fill="#3d1f7a"); d.rectangle((0, 215, w, h), fill="#2c9c6a")
    for i in range(9):
        y0, y1 = 215 + i * i * 2.4, 215 + (i + 1) ** 2 * 2.4; f = lambda y: 14 + (y - 215) * 1.25
        d.polygon([(240 - f(y0), y0), (240 + f(y0), y0), (240 + f(y1), y1), (240 - f(y1), y1)], fill="#3a3a46" if i % 2 else "#44444f")
        for s in (-1, 1):
            d.polygon([(240 + s * f(y0), y0), (240 + s * f(y0) * 1.12, y0), (240 + s * f(y1) * 1.12, y1), (240 + s * f(y1), y1)], fill="#ffffff" if i % 2 else "#e0392c")
        if i % 2:
            d.polygon([(240 - f(y0) * .03, y0), (240 + f(y0) * .03, y0), (240 + f(y1) * .03, y1), (240 - f(y1) * .03, y1)], fill="#fff")
    d.rounded_rectangle((185, 300, 295, 362), 14, fill="#e0392c"); d.rounded_rectangle((203, 272, 277, 312), 12, fill="#b3201a"); d.rectangle((211, 280, 269, 300), fill="#9fdcf5"); d.rectangle((176, 340, 204, 376), fill="#15151b"); d.rectangle((276, 340, 304, 376), fill="#15151b"); d.rectangle((196, 326, 218, 338), fill="#ffe27a"); d.rectangle((262, 326, 284, 338), fill="#ffe27a")
    text(d, 16, 12, "TIJD 42", 30, "#fff", True, "la", 2); text(d, w - 16, 12, "PLAATS 1", 30, "#ffe27a", True, "ra", 2); keep("arcade0", im)
    im = grad(w, h, "#070b22", "#1c2c66"); d = ImageDraw.Draw(im)                                    # rocket
    for i in range(90):
        x, y, r = R.randrange(w), R.randrange(h), R.choice((1, 1, 2)); d.ellipse((x - r, y - r, x + r, y + r), fill=R.choice(("#fff", "#9fd4ff", "#ffe9a8")))
    for x, y, r, c in ((90, 110, 34, "#8d7b6a"), (360, 80, 24, "#a08a73"), (310, 190, 40, "#7c6c5c"), (150, 230, 22, "#93816d")):
        d.polygon([(x + r * R.uniform(.8, 1.1) * math.cos(math.tau * i / 11), y + r * R.uniform(.8, 1.1) * math.sin(math.tau * i / 11)) for i in range(11)], fill=c); d.ellipse((x - r * .3, y - r * .2, x + r * .1, y + r * .2), fill="#5f5245")
    d.polygon([(240, 262), (270, 330), (240, 318), (210, 330)], fill="#e8eef5"); d.polygon([(210, 330), (190, 356), (222, 340)], fill="#e0392c"); d.polygon([(270, 330), (290, 356), (258, 340)], fill="#e0392c"); d.ellipse((231, 288, 249, 306), fill="#2f9fd6"); d.polygon([(226, 334), (254, 334), (240, 382)], fill="#ffb03a")
    for y in (120, 170, 220):
        d.rectangle((237, y, 243, y + 24), fill="#5cf29a")
    text(d, 16, 12, "STERREN 27", 30, "#ffe27a", True, "la", 2); keep("arcade1", im)
    im = Image.new("RGB", (w, h), "#101626"); d = ImageDraw.Draw(im); cols = ("#e0392c", "#ef8a2a", "#f5cf3a", "#5cc46a", "#39a6e8", "#8a5cd6")   # falling blocks
    s = 24; gx, gy = 120, 40; d.rectangle((gx - 6, gy - 6, gx + 10 * s + 6, gy + 14 * s + 6), outline="#39a6e8", width=4)

    def cell(i, j, c):
        x, y = gx + i * s, gy + j * s; d.rectangle((x + 1, y + 1, x + s - 2, y + s - 2), fill=c); d.rectangle((x + 4, y + 4, x + s - 8, y + 7), fill="#ffffff")
    for j in range(8, 14):
        for i in range(10):
            if R.random() < .78 and not (i == 6 and j < 13):
                cell(i, j, cols[(i // 2 + j) % 6])
    for i, j in ((5, 2), (6, 2), (6, 3), (6, 4)):
        cell(i, j, "#f5cf3a")
    text(d, 60, 70, "LEVEL", 26, "#fff", True); text(d, 60, 110, "3", 54, "#5cf29a", True); text(d, 424, 70, "PUNTEN", 26, "#fff", True); text(d, 424, 108, "1280", 40, "#f5cf3a", True); keep("arcade2", im)
    im = grad(w, h, "#79d0f5", "#d9f4ff"); d = ImageDraw.Draw(im)                                    # jump and run
    for x, y in ((80, 80), (300, 60), (420, 120)):
        d.ellipse((x - 40, y - 14, x + 40, y + 16), fill="#fff"); d.ellipse((x - 20, y - 30, x + 24, y + 12), fill="#fff")
    d.polygon([(0, 320), (110, 190), (220, 320)], fill="#8fcf83"); d.polygon([(170, 320), (330, 150), (480, 320)], fill="#79be70")
    for i in range(20):
        d.rectangle((i * 24, 330, i * 24 + 22, 352), fill="#63b34a"); d.rectangle((i * 24, 353, i * 24 + 22, 374), fill="#a0693c"); d.rectangle((i * 24, 376, i * 24 + 22, 399), fill="#8d5a32")
    for i in range(4):
        d.rectangle((250 + i * 34, 220, 282 + i * 34, 252), fill="#e8a33a", outline="#9a5f17", width=3); text(d, 266 + i * 34, 236, "★" if 0 else "?", 24, "#fff") if i % 2 else None
    for i in range(3):
        d.ellipse((262 + i * 46, 170, 284 + i * 46, 196), fill="#ffd23a", outline="#c98a12", width=3)
    d.rectangle((132, 270, 164, 306), fill="#c8342b"); d.rectangle((136, 244, 162, 272), fill="#f2c29b"); d.rectangle((130, 236, 168, 250), fill="#c8342b"); d.rectangle((134, 306, 146, 330), fill="#2a3f66"); d.rectangle((152, 300, 168, 312), fill="#2a3f66")
    text(d, 16, 12, "WERELD 2", 30, "#fff", True, "la", 3, "#27587a"); keep("arcade3", im)
    for i, (t, a, b, c) in enumerate((("TURBO RACE", "#5a1fb5", "#e0392c", "#ffe27a"), ("RAKET 3000", "#0c1a55", "#1c74c9", "#8ff0ff"), ("BLOKKEN", "#0f6b4a", "#28b47a", "#ffffff"), ("SPRING!", "#e88a1c", "#f5cf3a", "#ffffff"))):
        im = grad(480, 120, a, b); d = ImageDraw.Draw(im, "RGBA")
        for q in range(12):
            d.polygon([(q * 60 - 60, 120), (q * 60 - 34, 120), (q * 60 + 26, 0), (q * 60, 0)], fill=(255, 255, 255, 26))
        text(d, 240, 60, t, 84, c, True, edge=4, edgecol="#10131f"); keep("marquee%d" % i, im)
        im = grad(240, 480, a, b); d = ImageDraw.Draw(im, "RGBA")
        for q in range(9):
            d.arc((-200 + q * 26, 40 + q * 30, 330 + q * 10, 560 + q * 10), 190, 320, fill=(255, 255, 255, 60 if q % 2 else 130), width=9)
        if i == 1:
            [d.ellipse((x, y, x + 5, y + 5), fill="#fff") for x, y in ((R.randrange(230), R.randrange(470)) for _ in range(40))]
        keep("side%d" % i, im)


def race():
    w, h = 1024, 432; im = grad(w, h, "#5aa9e6", "#d6eefb"); d = ImageDraw.Draw(im, "RGBA"); hz = 190
    d.polygon([(0, hz), (120, 120), (260, 170), (420, 96), (600, 176), (760, 118), (1024, 172), (1024, hz + 10), (0, hz + 10)], fill="#6f94a8"); d.rectangle((0, hz, w, h), fill="#5aa348")
    for i in range(14):
        a, b = (i / 14) ** 2, ((i + 1) / 14) ** 2; y0, y1 = hz + a * (h - hz), hz + b * (h - hz); c = lambda t: 512 + 190 * (1 - t) ** 3; f = lambda t: 10 + 560 * t
        d.polygon([(c(a) - f(a) * 1.14, y0), (c(a) + f(a) * 1.14, y0), (c(b) + f(b) * 1.14, y1), (c(b) - f(b) * 1.14, y1)], fill="#e0392c" if i % 2 else "#f4f4f4")
        d.polygon([(c(a) - f(a), y0), (c(a) + f(a), y0), (c(b) + f(b), y1), (c(b) - f(b), y1)], fill="#4a4c52" if i % 2 else "#505259")
    for x in (60, 190, 760, 880, 980):
        d.rectangle((x, hz - 52, x + 80, hz + 6), fill="#7d8a94"); [d.rectangle((x + 5 + q * 12, hz - 46, x + 12 + q * 12, hz - 12), fill=R.choice(("#e0392c", "#f5cf3a", "#39a6e8", "#fff"))) for q in range(6)]
    d.rounded_rectangle((590, 214, 668, 262), 10, fill="#f5cf3a"); d.rectangle((604, 218, 654, 234), fill="#22303c"); d.rectangle((586, 250, 602, 268), fill="#111"); d.rectangle((656, 250, 672, 268), fill="#111")
    d.polygon([(250, 432), (330, 372), (694, 372), (774, 432)], fill="#b3201a"); d.rectangle((420, 378, 604, 386), fill="#f4f4f4")
    d.rounded_rectangle((20, 18, 220, 92), 12, fill=(10, 16, 28, 190)); text(d, 120, 55, "RONDE 2/3", 36, "#fff", True); d.rounded_rectangle((804, 18, 1004, 92), 12, fill=(10, 16, 28, 190)); text(d, 904, 55, "218 KM/U", 38, "#f5cf3a", True)
    text(d, 512, 56, "1", 80, "#fff", True, edge=5); keep("race", im)


def cave():
    w, h = 800, 640; m = Image.open(ROOT / "work/map/full.png").convert("L").resize((w, h), Image.LANCZOS); m = ImageOps.autocontrast(m); a = np.asarray(m, float) / 255
    im = Image.fromarray(np.stack([a * 30 + 4, a * 170 + 18, a * 225 + 40], -1).clip(0, 255).astype(np.uint8)); d = ImageDraw.Draw(im, "RGBA")
    for x in range(0, w, 80):
        d.line((x, 0, x, h), fill=(90, 220, 255, 60))
    for y in range(0, h, 80):
        d.line((0, y, w, y), fill=(90, 220, 255, 60))
    for x, y, c in ((300, 290, "#ffcf3a"), (520, 200, "#ff5a4a"), (410, 420, "#5cf29a"), (610, 360, "#ffcf3a"), (220, 180, "#5cf29a")):
        d.ellipse((x - 9, y - 9, x + 9, y + 9), fill=c); d.ellipse((x - 22, y - 22, x + 22, y + 22), outline=c, width=3)
    d.rectangle((0, 0, w, 46), fill=(4, 20, 34, 220)); text(d, 16, 23, "WESTHAVEN  -  KAART", 28, "#8ff0ff", anchor="lm"); keep("cavemap", im)
    im = Image.new("RGB", (420, 420), "#03140f"); d = ImageDraw.Draw(im, "RGBA")
    for i in range(50):
        an = -math.pi / 2 - i * .016; d.pieslice((30, 30, 390, 390), math.degrees(an) - 1.2, math.degrees(an) + .2, fill=(60, 255, 150, int(150 * (1 - i / 50) ** 1.5)))
    for r in (45, 90, 135, 180):
        d.ellipse((210 - r, 210 - r, 210 + r, 210 + r), outline="#2bd98a", width=3)
    d.line((30, 210, 390, 210), fill="#1c8f5c", width=2); d.line((210, 30, 210, 390), fill="#1c8f5c", width=2)
    for x, y in ((150, 120), (280, 160), (250, 290), (110, 250)):
        d.ellipse((x - 8, y - 8, x + 8, y + 8), fill="#c9ffe2")
    keep("radar", im)
    im = Image.new("RGB", (480, 320), "#071226"); d = ImageDraw.Draw(im, "RGBA")
    for j, c in enumerate(("#39a6e8", "#5cf29a", "#ffcf3a")):
        p = [(20 + i * 11, 90 + j * 60 + 24 * math.sin(i * .34 + j) + R.gauss(0, 6)) for i in range(41)]; d.line(p, fill=c, width=4)
    for i in range(18):
        v = R.uniform(10, 60); d.rectangle((24 + i * 25, 300 - v, 42 + i * 25, 300), fill="#39a6e8" if i % 4 else "#ff5a4a")
    text(d, 240, 28, "SYSTEMEN OK", 28, "#5cf29a"); keep("graph", im)
    im = Image.new("RGB", (480, 640), "#12386b"); d = ImageDraw.Draw(im, "RGBA")                     # blueprint of the rocket car
    for x in range(0, 480, 24):
        d.line((x, 0, x, 640), fill=(255, 255, 255, 28))
    for y in range(0, 640, 24):
        d.line((0, y, 480, y), fill=(255, 255, 255, 28))
    L = dict(fill="#eaf4ff", width=4)
    d.line([(190, 480), (190, 230), (240, 110), (290, 230), (290, 480), (190, 480)], **L); d.ellipse((212, 230, 268, 286), outline="#eaf4ff", width=4); d.line([(190, 400), (120, 510), (190, 480)], **L); d.line([(290, 400), (360, 510), (290, 480)], **L); d.line([(206, 480), (196, 540), (284, 540), (274, 480)], **L); d.line([(190, 340), (290, 340)], **L)
    d.line([(60, 110), (60, 540)], fill="#9fd0ff", width=2); text(d, 92, 330, "12 M", 26, "#9fd0ff"); d.line([(190, 575), (290, 575)], fill="#9fd0ff", width=2); text(d, 240, 600, "2 M", 24, "#9fd0ff"); text(d, 240, 56, "GEHEIM PLAN", 48, "#fff", True); keep("plan", im)
    im = Image.new("RGB", (480, 270), "#0a1830"); d = ImageDraw.Draw(im, "RGBA")
    for i, (t, c) in enumerate((("RAKET", "#ff5a4a"), ("BOOT", "#39a6e8"), ("AUTO", "#ffcf3a"), ("HELI", "#5cf29a"))):
        x, y = 12 + (i % 2) * 234, 12 + (i // 2) * 128; d.rounded_rectangle((x, y, x + 222, y + 118), 14, outline=c, width=5); text(d, x + 111, y + 46, t, 46, c, True); d.rectangle((x + 30, y + 84, x + 192, y + 98), fill="#1f3a5c"); d.rectangle((x + 30, y + 84, x + 30 + 162 * R.uniform(.5, 1), y + 98), fill=c)
    keep("ready", im)


# ------------------------------------------------------------------ the rest
def wallart():
    im = grad(520, 700, "#0b1434", "#1e2f6b"); d = ImageDraw.Draw(im, "RGBA"); W = "#f4e9c8"          # star chart
    d.ellipse((40, 110, 480, 550), outline=W, width=4); d.ellipse((52, 122, 468, 538), outline=W, width=1)
    for r in (70, 140):
        d.ellipse((260 - r, 330 - r, 260 + r, 330 + r), outline=(244, 233, 200, 90), width=1)
    for i in range(12):
        a = math.tau * i / 12; d.line((260, 330, 260 + 208 * math.cos(a), 330 + 208 * math.sin(a)), fill=(244, 233, 200, 60))
    for con in ([(150, 250), (185, 238), (214, 252), (240, 262), (250, 300), (300, 306), (306, 262)], [(330, 400), (352, 372), (380, 396), (406, 366), (428, 392)], [(170, 420), (192, 452), (214, 440), (206, 480), (240, 476)], [(300, 180), (330, 200), (352, 178), (340, 220)]):
        con = [(x, y) if math.hypot(x - 260, y - 330) < 200 else (260 + (x - 260) * .9, 330 + (y - 330) * .9) for x, y in con]
        d.line(con, fill=W, width=2)
        for x, y in con:
            d.ellipse((x - 5, y - 5, x + 5, y + 5), fill="#fff")
    for i in range(160):
        a, r = R.uniform(0, 6.28), 204 * math.sqrt(R.random()); x, y = 260 + r * math.cos(a), 330 + r * math.sin(a); d.ellipse((x - 1, y - 1, x + 1, y + 1), fill="#fff")
    text(d, 260, 58, "STERRENKAART", 52, W, True); text(d, 260, 610, "NOORD", 26, W); d.polygon([(260, 560), (250, 584), (270, 584)], fill=W); keep("stars", im)
    im = Image.new("RGB", (150, 1000), "#f5d06a"); d = ImageDraw.Draw(im)                              # growth ruler, 60 to 160 cm
    for i in range(101):
        y = 1000 - i * 10; l = 70 if i % 10 == 0 else 44 if i % 5 == 0 else 26; d.rectangle((0, y - 1, l, y + 1), fill="#5b3a22")
        if i % 10 == 0 and 0 < i < 100:
            text(d, 110, y, str(60 + i), 34, "#5b3a22")
    for y, t in ((462, "EERST"), (366, "NU")):
        d.line((0, y, 150, y), fill="#c8342b", width=5); text(d, 108, y - 18, t, 20, "#c8342b")
    keep("ruler", im)
    # abstract canvases in the colours of the house
    pal = [("#e9dcc3", "#22385c", "#d9772e", "#8fc3dc", "#f2b933"), ("#f1ebdd", "#2f7fa8", "#e8a08a", "#4f8a4b", "#cfae84"), ("#22385c", "#8fc3dc", "#f2b933", "#e9dcc3", "#c8342b"), ("#efe6d4", "#b4552d", "#6d4a31", "#d9a441", "#5b5f61"), ("#dfe9ea", "#1e5c78", "#7fb9c4", "#f4f1e6", "#e8822e")]
    for i, p in enumerate(pal):
        w, h = (640, 420) if i % 2 == 0 else (440, 560); im = Image.new("RGB", (w, h), p[0]); d = ImageDraw.Draw(im)
        if i == 0:
            for q in range(5):
                y = 120 + q * 62; d.polygon([(0, h), *[(x, y + 34 * math.sin(x * .011 + q * 1.7) + 12 * math.sin(x * .031 + q)) for x in range(0, w + 20, 20)], (w, h)], fill=p[1 + q % 4])
            d.ellipse((440, 40, 530, 130), fill=p[2])
        elif i == 1:
            for q in range(9):
                x, y, r = R.uniform(60, 380), R.uniform(60, 500), R.uniform(40, 110); d.pieslice((x - r, y - r, x + r, y + r), q * 90, q * 90 + 180, fill=p[1 + q % 4])
        elif i == 2:
            d.ellipse((360, 70, 560, 270), fill=p[2])
            for q in range(4):
                d.polygon([(0, h), (0, 260 + q * 40), (160 + q * 40, 190 + q * 46), (380, 300 + q * 26), (w, 230 + q * 46), (w, h)], fill=[p[1], "#5f9dbb", "#3d7396", "#162743"][q])
        elif i == 3:
            for q in range(6):
                d.rounded_rectangle((60 + q * 12, 60 + q * 74, 380 - q * 26, 120 + q * 74), 30, fill=p[1 + q % 4])
        else:
            for q in range(7):
                d.arc((w / 2 - 60 - q * 46, 90 - q * 10, w / 2 + 60 + q * 46, 330 + q * 60), 180, 360, fill=p[1 + q % 4], width=30)
        a = np.asarray(im, float) * (1 + N.normal(0, .035, (h, w, 1))); s = np.asarray(Image.fromarray(N.integers(0, 255, (h // 3, w // 3), np.uint8)).resize((w, h), Image.BICUBIC), float)[..., None] / 255
        keep("art%d" % i, Image.fromarray(np.clip(a * (.93 + .12 * s), 0, 255).astype(np.uint8)))
    # books (front covers) and comics
    for i, (t, a, b) in enumerate((("BOTEN", "#1d6f9c", "#f4e9c8"), ("DINO'S", "#4f8a2f", "#ffe27a"), ("RUIMTE", "#1b2350", "#ff9a5c"), ("RACEN", "#c8342b", "#ffffff"), ("DIEREN", "#e8a33a", "#3a2413"), ("KOKEN", "#f1ebdd", "#c8342b"), ("OCEAAN", "#0f6b74", "#9ff0e6"), ("STRIP 12", "#f5cf3a", "#22385c"))):
        im = grad(180, 240, a, a); d = ImageDraw.Draw(im, "RGBA"); d.rectangle((0, 0, 14, 240), fill=(0, 0, 0, 40)); d.ellipse((40, 96, 150, 206), fill=b); d.ellipse((64, 116, 170, 222), fill=(*ImageColor(a), 160)); px = 46
        while font(px, True).getlength(t) > 150:
            px -= 3
        text(d, 97, 48, t, px, b, True); keep("book%d" % i, im)
    im = Image.new("RGB", (360, 260), "#fffdf6"); d = ImageDraw.Draw(im)                                # sheet music
    d.line((180, 0, 180, 260), fill="#d8d4c8", width=3)
    for pg in (0, 180):
        for j in range(4):
            for q in range(5):
                d.line((pg + 14, 30 + j * 56 + q * 7, pg + 166, 30 + j * 56 + q * 7), fill="#444")
            for q in range(9):
                x, y = pg + 30 + q * 15, 30 + j * 56 + R.randrange(0, 6) * 5; d.ellipse((x - 4, y - 3, x + 4, y + 3), fill="#111"); d.line((x + 4, y, x + 4, y - 20), fill="#111", width=2)
    keep("music", im)
    im = Image.new("RGB", (260, 340), "#ffffff"); d = ImageDraw.Draw(im); d.rectangle((0, 0, 260, 60), fill="#c8342b"); text(d, 130, 30, "DECEMBER", 40, "#fff", True)   # calendar
    for i in range(31):
        x, y = 30 + (i + 1) % 7 * 34, 92 + (i + 1) // 7 * 48; text(d, x, y, str(i + 1), 18, "#333")
        if i in (4, 24):
            d.ellipse((x - 16, y - 16, x + 16, y + 16), outline="#e0392c", width=3)
    keep("calendar", im)
    # stickers for the racing car bed
    im = Image.new("RGB", (256, 256), "#c8342b"); d = ImageDraw.Draw(im); d.ellipse((18, 18, 238, 238), fill="#ffffff"); text(d, 126, 130, "7", 210, "#14171c", True); keep("seven", im)
    im = Image.new("RGB", (480, 110), "#14171c"); d = ImageDraw.Draw(im); text(d, 240, 55, "SUPER RACER", 84, "#f2b933", True); keep("racer", im)
    im = Image.new("RGB", (256, 64), "#ffffff"); d = ImageDraw.Draw(im); [d.rectangle((i * 16, j * 16, i * 16 + 15, j * 16 + 15), fill="#111" if (i + j) % 2 else "#fff") for i in range(16) for j in range(4)]; keep("check", im)
    for n, (t, a, b) in dict(sign_wc=("WC", "#2f7fa8", "#fff"), sign_garage=("GARAGE", "#22272b", "#f2b933"), sign_trophy=("PRIJZEN", "#22385c", "#f2b933"), sign_game=("SPEELHAL", "#5a1fb5", "#8ff0ff"), sign_heli=("HELI", "#f2b933", "#22272b"), plate=("WH-007-X", "#f5c518", "#14171c"), sign_tree=("BOOMHUT", "#7a4a26", "#ffe9b0")).items():
        im = Image.new("RGB", (320, 120), a); d = ImageDraw.Draw(im); d.rounded_rectangle((6, 6, 313, 113), 16, outline=b, width=5); px = 84
        while font(px).getlength(t) > 270:
            px -= 4
        text(d, 160, 60, t, px, b); keep(n, im)
    im = Image.new("RGB", (320, 200), "#10151c"); d = ImageDraw.Draw(im)                                # dashboard dials
    for x in (90, 230):
        d.ellipse((x - 70, 30, x + 70, 170), fill="#1b222c", outline="#8f9498", width=5)
        for i in range(11):
            a = math.radians(140 + i * 26); d.line((x + 52 * math.cos(a), 100 + 52 * math.sin(a), x + 64 * math.cos(a), 100 + 64 * math.sin(a)), fill="#fff" if i < 8 else "#e0392c", width=4)
        d.line((x, 100, x + 50 * math.cos(math.radians(300)), 100 + 50 * math.sin(math.radians(300))), fill="#ff5a3a", width=5); d.ellipse((x - 8, 92, x + 8, 108), fill="#ccc")
    keep("dials", im)
    im = grad(320, 440, "#2f7fa8", "#f2b933"); d = ImageDraw.Draw(im); text(d, 160, 80, "KNAK", 100, "#fff", True, edge=5, edgecol="#22385c"); d.ellipse((50, 180, 270, 400), fill="#f4f1e6"); [d.ellipse((x - 18, y - 18, x + 18, y + 18), outline=c, width=11) for x, y, c in ((R.randrange(100, 220), R.randrange(230, 350), R.choice(("#e0392c", "#f5cf3a", "#5cc46a", "#8a5cd6"))) for _ in range(16))]; keep("cereal", im)
    im = Image.new("RGB", (64, 64), "#ffffff"); keep("white", im)
    # periodic little things: spines of books as a strip of colours with bars and titles
    im = Image.new("RGB", (1024, 256), "#333"); d = ImageDraw.Draw(im); x = 0; cs = ["#c8342b", "#22385c", "#e8822e", "#2f7fa8", "#4f8a4b", "#f2b933", "#6d4a31", "#efe6d4", "#8a5cd6", "#14171c", "#b4552d", "#1e5c78"]
    while x < 1024:
        w = R.randrange(18, 46); c = R.choice(cs); h = R.randrange(0, 40); d.rectangle((x, h, x + w - 2, 255), fill=c); d.rectangle((x, h, x + 2, 255), fill="#00000033" if 0 else "#222"); e = R.choice(("#f4e9c8", "#ffffff", "#f2b933")); d.rectangle((x + 4, h + 22, x + w - 6, h + 26), fill=e); d.rectangle((x + 4, 226, x + w - 6, 230), fill=e); d.rectangle((x + w // 2 - 3, h + 50, x + w // 2 + 3, 190 - R.randrange(60)), fill=e); x += w
    keep("spines", im)


def pack(size=4096, pad=6):
    sheet = Image.new("RGB", (size, size), "#808080"); rects = {}; sky = np.zeros(size // 4, int); top = 0
    print("area", sum(i.width * i.height for i in ITEMS.values()) / size / size)
    for n, im in sorted(ITEMS.items(), key=lambda q: (-q[1].height * q[1].width, q[0])):
        w, h = im.width + 2 * pad, im.height + 2 * pad; c = -(-w // 4)
        # lowest place on the skyline
        best = min(((int(sky[i:i + c].max()), i) for i in range(0, len(sky) - c + 1)), key=lambda q: (q[0], q[1]))
        y, x = best[0], best[1] * 4
        if y + h > size:
            raise SystemExit("atlas full at " + n)
        sky[best[1]:best[1] + c] = y + h; top = max(top, y + h)
        sheet.paste(im.resize((w, h), Image.NEAREST), (x, y))                                        # bleed
        sheet.paste(im, (x + pad, y + pad)); a, b = x + pad, y + pad
        rects[n] = [round((a + .5) / size, 6), round(1 - (b + im.height - .5) / size, 6), round((a + im.width - .5) / size, 6), round(1 - (b + .5) / size, 6), im.width, im.height]
    print("atlas used", top, "of", size); return sheet, rects


# ------------------------------------------------------------------ carpet with roads, 5.4 x 3.9 m
def rug():
    s = 2; w, h = 2048 * s // 2 * 1, 1480 * s // 2 * 1; im = Image.new("RGB", (w, h), "#7fb35a"); d = ImageDraw.Draw(im)
    for _ in range(26):
        x, y, r = R.randrange(w), R.randrange(h), R.randrange(60, 190); d.ellipse((x - r, y - r * .7, x + r, y + r * .7), fill=R.choice(("#88bd62", "#76a952", "#82b75d")))
    RW = 124; road = "#5d6268"
    xs = (170, 780, 1380, 1880); ys = (150, 720, 1330)

    def seg(a, b, w_=RW, c=road):
        d.line((*a, *b), fill=c, width=w_)
        for p in (a, b):
            d.ellipse((p[0] - w_ / 2, p[1] - w_ / 2, p[0] + w_ / 2, p[1] + w_ / 2), fill=c)
    roads = [((xs[0], y), (xs[3], y)) for y in ys] + [((x, ys[0]), (x, ys[2])) for x in xs]
    for a, b in roads:
        seg(a, b, RW + 26, "#d9d4c6")
    d.ellipse((xs[1] - 190, ys[1] - 190, xs[1] + 190, ys[1] + 190), fill="#d9d4c6"); d.ellipse((xs[1] - 177, ys[1] - 177, xs[1] + 177, ys[1] + 177), fill=road)
    for a, b in roads:
        seg(a, b)
    for a, b in roads:
        L = math.hypot(b[0] - a[0], b[1] - a[1]); n = int(L / 62)
        for i in range(n):
            t0, t1 = (i + .25) / n, (i + .75) / n; p, q = [(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t) for t in (t0, t1)]
            if any(abs(p[0] - x) < 92 and abs(p[1] - y) < 92 for x in xs for y in ys) or math.hypot(p[0] - xs[1], p[1] - ys[1]) < 200:
                continue
            d.line((*p, *q), fill="#f4f1e6", width=8)
    for x in xs:
        for y in ys:
            if (x, y) == (xs[1], ys[1]):
                continue
            for s1, s2 in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                cx, cy = x + s1 * 92, y + s2 * 92
                if not (xs[0] - 10 < cx < xs[3] + 10 and ys[0] - 10 < cy < ys[2] + 10):
                    continue
                for i in range(6):
                    o = -50 + i * 20; d.rectangle((cx - 12, cy + o - 5, cx + 12, cy + o + 5) if s1 else (cx + o - 5, cy - 12, cx + o + 5, cy + 12), fill="#f4f1e6")
    x, y = xs[1], ys[1]; d.ellipse((x - 70, y - 70, x + 70, y + 70), fill="#d9d4c6"); d.ellipse((x - 60, y - 60, x + 60, y + 60), fill="#88bd62"); d.ellipse((x - 30, y - 30, x + 30, y + 30), fill="#5db5dd"); d.ellipse((x - 12, y - 12, x + 12, y + 12), fill="#e6f6fb")

    def house(cx, cy, w_, h_, roof, sign=None, sc="#fff"):
        d.rectangle((cx - w_ / 2 + 8, cy - h_ / 2 + 10, cx + w_ / 2 + 8, cy + h_ / 2 + 10), fill="#5d8a42"); d.rectangle((cx - w_ / 2, cy - h_ / 2, cx + w_ / 2, cy + h_ / 2), fill=roof)
        c = [int(v * .82) for v in ImageColor(roof)]; d.polygon([(cx - w_ / 2, cy + h_ / 2), (cx - w_ / 2 + h_ * .3, cy), (cx + w_ / 2 - h_ * .3, cy), (cx + w_ / 2, cy + h_ / 2)], fill=tuple(c))
        if sign:
            text(d, cx, cy - h_ * .02, sign, min(60 if len(sign) > 1 else 110, h_ * (.4 if len(sign) > 1 else .8), w_ * .86 / max(1, len(sign)) / .6), sc)

    def tree(cx, cy, r=34):
        d.ellipse((cx - r + 8, cy - r + 10, cx + r + 8, cy + r + 10), fill="#5d8a42"); d.ellipse((cx - r, cy - r, cx + r, cy + r), fill="#3f7d3a"); d.ellipse((cx - r * .6, cy - r * .7, cx + r * .4, cy + r * .3), fill="#549a4a")
    house(340, 330, 170, 120, "#d2583f"); house(580, 330, 160, 130, "#e0a03a"); house(350, 520, 180, 120, "#4d86b8"); house(590, 540, 150, 120, "#b8574f"); [tree(*p) for p in ((470, 300), (470, 420), (290, 430), (660, 430), (460, 570), (690, 250))]
    house(1080, 330, 380, 190, "#f1ece0", "SCHOOL", "#c8342b"); d.rectangle((900, 470, 1260, 620), fill="#c9c2b0"); [d.rectangle((920 + i * 56, 486, 960 + i * 56, 604), fill="#f1ece0") for i in range(6)]; [tree(*p, 28) for p in ((900, 250), (1260, 250), (900, 420), (1260, 420))]
    house(1640, 320, 260, 170, "#f4f4f0", "+", "#e0392c"); d.ellipse((1500, 460, 1660, 620), fill="#8f969c"); text(d, 1580, 540, "H", 110, "#f4f1e6"); d.ellipse((1506, 466, 1654, 614), outline="#f4f1e6", width=8); house(1740, 540, 130, 110, "#e0a03a"); tree(1480, 260, 30)
    d.ellipse((260, 830, 690, 1210), fill="#e6d19a"); d.ellipse((286, 852, 664, 1188), fill="#4fadd8"); d.ellipse((330, 890, 560, 1060), fill="#63bde4")
    d.polygon([(430, 1010), (540, 1010), (520, 1044), (450, 1044)], fill="#c8342b"); d.polygon([(484, 1004), (484, 920), (540, 1000)], fill="#fffdf4"); [tree(*p) for p in ((280, 860), (680, 860), (280, 1200), (690, 1180))]
    d.rounded_rectangle((890, 840, 1270, 1210), 30, fill="#8f969c"); d.rectangle((920, 870, 1240, 1180), fill="#7d848a")
    for i in range(5):
        d.line((930 + i * 75, 880, 930 + i * 75, 990), fill="#f4f1e6", width=6); d.line((930 + i * 75, 1060, 930 + i * 75, 1170), fill="#f4f1e6", width=6)
    text(d, 1080, 1026, "P", 80, "#f4f1e6")
    house(1630, 900, 330, 130, "#d8322b", "BRANDWEER", "#fff"); house(1560, 1130, 170, 140, "#3f6fb0", "POLITIE"); house(1770, 1130, 120, 140, "#8a5cd6", "WINKEL"); tree(1660, 1030, 26); tree(1480, 1020, 26)
    d.rectangle((0, 0, w - 1, h - 1), outline="#2f5f86", width=34); d.rectangle((34, 34, w - 35, h - 35), outline="#f4f1e6", width=8)
    a = np.asarray(im, float); tuft = np.asarray(Image.fromarray(N.integers(0, 255, (h // 2, w // 2), np.uint8)).resize((w, h), Image.BICUBIC), float)[..., None] / 255; a = a * (.84 + .26 * tuft) * (1 + N.normal(0, .03, (h, w, 1)))
    Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(OUT / "T_RoadRug.jpg", quality=92); print("rug", w, h)


def screen():
    trip, title = ART / "Interface/Trip16.png", "HET PIRATENSCHIP"
    if trip.exists():
        im = Image.open(trip).convert("RGB").resize((1024, 520), Image.LANCZOS)
    else:                                                                                    # no photographs: the rocket of the billboards, with its own title
        im = Image.open(ART / "Stad/Tex/T_StadBord_D.jpg").convert("RGB"); w, h = im.width // 2, im.height // 5; im = ImageOps.fit(im.crop((w, h, w * 2, h * 2)), (1024, 520), Image.LANCZOS); title = "NAAR DE RUIMTE"
    im = ImageOps.autocontrast(im, cutoff=.3); f = Image.new("RGB", (1024, 576), "#0a1626"); f.paste(im, (0, 0)); d = ImageDraw.Draw(f, "RGBA")
    d.rectangle((0, 500, 1024, 576), fill="#c8342b"); text(d, 30, 538, title, 52, "#fff", True, "lm"); text(d, 994, 538, "WESTHAVEN TV", 34, "#ffe27a", False, "rm")
    d.ellipse((452, 190, 572, 310), fill=(255, 255, 255, 215)); d.polygon([(492, 218), (492, 282), (546, 250)], fill="#c8342b"); f.save(OUT / "T_Screen.jpg", quality=92)


def aquarium():
    w, h = 2048, 1024; im = np.asarray(grad(w, h, "#3fb8e0", "#0b3f78", .9), float); yy, xx = np.mgrid[0:h, 0:w]; u = xx / w + yy / h * .28; ray = np.zeros((h, w))
    for i in range(26):
        c, s = N.uniform(0, 1.3), N.uniform(.008, .04); ray += np.exp(-((u - c) / s) ** 2) * N.uniform(.3, 1.)
    im += (ray * (1 - yy / h) ** 1.3)[..., None] * np.array([46, 62, 58]); im = Image.fromarray(np.clip(im, 0, 255).astype(np.uint8))
    for j, (c, b, y0) in enumerate((("#1c6ea6", 9, 720), ("#16588c", 5, 790), ("#0f4470", 2, 860))):          # far rocks and weed
        l = Image.new("L", (w, h), 0); d = ImageDraw.Draw(l); p = [(0, h)]
        for x in range(0, w + 64, 64):
            p.append((x, y0 + 60 * math.sin(x * .004 + j * 2) + R.uniform(-50, 50)))
        d.polygon(p + [(w, h)], fill=255)
        for _ in range(16 + j * 6):
            x = R.randrange(w); t = R.randrange(120, 340); pts = [(x + 16 * math.sin(i * .7 + x), y0 + 60 - t * i / 12) for i in range(13)]; d.line(pts, fill=255, width=R.randrange(7, 16), joint="curve")
        im.paste(Image.new("RGB", (w, h), c), (0, 0), l.filter(ImageFilter.GaussianBlur(b)))
    s = np.asarray(im, float); f = np.clip((yy - 930) / 60, 0, 1)[..., None]; sand = np.array([214, 190, 140]) * (.86 + .1 * np.sin(yy * .05 + 2 * np.sin(xx * .004))[..., None]); s = s * (1 - f) + sand * f
    Image.fromarray(np.clip(s, 0, 255).astype(np.uint8)).save(OUT / "T_Aquarium.jpg", quality=92)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for f in (photos, posters, drawings, arcade, race, cave, wallart):
        f(); print(f.__name__, len(ITEMS))
    sh, rects = pack(); sh.save(OUT / "T_Pics.jpg", quality=92); (ART / "House" / "pics.json").write_text(json.dumps(rects, indent=0, sort_keys=True), encoding="ascii")
    sh.resize((1600, 1600), Image.LANCZOS).save(ROOT / "work/house/sheet.jpg", quality=88); rug(); screen(); aquarium()
