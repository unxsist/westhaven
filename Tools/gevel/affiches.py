"""Six posters for the cinema and the theatre in one sheet, three across and two down: T_GevelAffiche_D. Plain Python with Pillow."""
import math
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter
ROOT = Path(__file__).resolve().parents[2]
FONT = next(p for p in (ROOT / "Art/Fonts/Barlow-ExtraBold.ttf", ROOT.parents[2] / "Art/Fonts/Barlow-ExtraBold.ttf") if p.exists())
W, H, S = 683, 1024, 2
random.seed(4)


def doek(boven, onder):
    im = Image.new("RGB", (W * S, H * S))
    d = ImageDraw.Draw(im)
    a, b = [tuple(int(c[i:i + 2], 16) for i in (1, 3, 5)) for c in (boven, onder)]
    for y in range(H * S):
        t = y / (H * S)
        d.line([(0, y), (W * S, y)], fill=tuple(int(p + (q - p) * t) for p, q in zip(a, b)))
    return im, d


def e(d, x, y, r, s, c):
    d.ellipse([(x - r) * S, (y - s) * S, (x + r) * S, (y + s) * S], fill=c)


def v(d, pts, c):
    d.polygon([(x * S, y * S) for x, y in pts], fill=c)


def t(d, tekst, y, size, c, rand=None, b=W - 70):
    f = ImageFont.truetype(str(FONT), size * S)
    w = d.textlength(tekst, font=f)
    if w > b * S:
        f = ImageFont.truetype(str(FONT), int(size * S * b * S / w))
    d.text((W * S / 2, y * S), tekst, font=f, fill=c, anchor="mm", stroke_width=9 * S if rand else 0, stroke_fill=rand)


def lijnen(d, x, y, n, c, r=1500):
    for k in range(n):
        a, b = 2 * math.pi * k / n, 2 * math.pi * (k + .5) / n
        v(d, [(x, y), (x + r * math.cos(a), y + r * math.sin(a)), (x + r * math.cos(b), y + r * math.sin(b))], c)


def raket():
    im, d = doek("#101a4a", "#5a2f8a")
    for _ in range(120):
        r = random.choice((1.5, 2, 3))
        e(d, random.uniform(0, W), random.uniform(0, 760), r, r, "#ffffff")
    e(d, 500, 230, 170, 170, "#ffe48a")
    for x, y, r in ((440, 180, 30), (560, 270, 40), (500, 330, 22), (580, 150, 18)):
        e(d, x, y, r, r, "#f0c860")
    for x, y, r, c in ((250, 900, 150, "#ffffff"), (120, 960, 170, "#e8e0f8"), (420, 970, 180, "#ffffff"), (600, 940, 150, "#e8e0f8")):
        e(d, x, y, r, r * .7, c)
    v(d, [(230, 620), (330, 620), (300, 800), (260, 800)], "#ff9a2e")
    v(d, [(250, 620), (310, 620), (290, 740), (270, 740)], "#ffe48a")
    v(d, [(200, 480), (150, 640), (220, 600)], "#e8362f"); v(d, [(360, 480), (410, 640), (340, 600)], "#e8362f")
    d.rounded_rectangle([200 * S, 300 * S, 360 * S, 630 * S], 70 * S, fill="#f6f7fa")
    v(d, [(202, 350), (358, 350), (280, 180)], "#e8362f")
    e(d, 280, 430, 56, 56, "#2f64c0"); e(d, 280, 430, 44, 44, "#ffd9b0")
    e(d, 264, 424, 6, 8, "#1c1c20"); e(d, 296, 424, 6, 8, "#1c1c20"); d.arc([262 * S, 428 * S, 298 * S, 456 * S], 10, 170, fill="#a8332a", width=5 * S)
    t(d, "NAAR DE MAAN", 60, 92, "#ffd23f", "#101a4a"); t(d, "EN TERUG", 940, 90, "#e8362f", "#ffffff")
    return im


def dino():
    im, d = doek("#ffd98a", "#ff8a5a")
    lijnen(d, 340, 480, 18, "#ffe6a8")
    e(d, 340, 980, 520, 200, "#3f8a4a")
    c, l = "#4fb86a", "#c8f0a8"
    v(d, [(180, 640), (60, 820), (250, 800)], c)
    e(d, 330, 690, 170, 210, c); e(d, 350, 720, 105, 150, l)
    e(d, 370, 400, 190, 150, c); e(d, 480, 440, 130, 90, c)
    d.pieslice([350 * S, 380 * S, 610 * S, 570 * S], 10, 120, fill="#a8332a")
    for k in range(6):
        v(d, [(420 + k * 30, 478), (440 + k * 30, 478), (430 + k * 30, 506)], "#ffffff")
    e(d, 380, 340, 42, 48, "#ffffff"); e(d, 392, 344, 20, 26, "#1c1c20"); e(d, 398, 334, 7, 8, "#ffffff")
    for k in range(5):
        v(d, [(230 - k * 22, 330 + k * 70), (270 - k * 22, 290 + k * 70), (270 - k * 18, 370 + k * 70)], "#e8862e")
    e(d, 270, 870, 60, 60, c); e(d, 410, 870, 60, 60, c)
    e(d, 545, 760, 46, 52, "#f1c7a5"); e(d, 545, 730, 52, 34, "#6b3f1f"); d.rounded_rectangle([500 * S, 805 * S, 590 * S, 920 * S], 30 * S, fill="#2f7fd0")
    e(d, 530, 762, 6, 8, "#1c1c20"); e(d, 562, 762, 6, 8, "#1c1c20"); d.arc([528 * S, 765 * S, 562 * S, 790 * S], 10, 170, fill="#a8332a", width=4 * S)
    t(d, "REX EN IK", 90, 130, "#e8362f", "#ffffff"); t(d, "BESTE VRIENDEN", 968, 62, "#ffffff", "#1f5a34")
    return im


def walvis():
    im, d = doek("#8fe0ee", "#1f5fa8")
    lijnen(d, 340, -60, 20, "#a8ecf4")
    e(d, 340, 520, 250, 180, "#2f6fd0")
    v(d, [(560, 480), (650, 330), (680, 470), (690, 400), (640, 560)], "#2f6fd0")
    d.chord([95 * S, 400 * S, 585 * S, 702 * S], 15, 165, fill="#e6f4ff")
    e(d, 210, 480, 24, 30, "#ffffff"); e(d, 206, 484, 12, 17, "#10203a")
    d.arc([130 * S, 500 * S, 260 * S, 590 * S], 20, 120, fill="#10203a", width=8 * S)
    for x, y, r in ((310, 230, 26), (350, 180, 34), (390, 240, 22), (345, 270, 16)):
        e(d, x, y, r, r, "#ffffff")
    for x, y, c in ((120, 780, "#ff9a2e"), (300, 830, "#ffd23f"), (520, 770, "#ff5f8f"), (420, 700, "#ffd23f")):
        e(d, x, y, 44, 28, c); v(d, [(x + 36, y), (x + 76, y - 28), (x + 76, y + 28)], c); e(d, x - 20, y - 6, 7, 8, "#10203a")
    for k in range(9):
        x = 30 + k * 78
        d.line([(x * S, H * S), ((x + 14 * (-1) ** k) * S, (900 - 30 * (k % 3)) * S)], fill="#2f9f6a", width=16 * S)
    t(d, "BOEBOE", 90, 140, "#ffffff", "#1f5fa8"); t(d, "DE KLEINE WALVIS", 950, 70, "#ffd23f", "#10305a")
    return im


def auto():
    im, d = doek("#ff5f3a", "#ffc52e")
    for k in range(12):
        y = 200 + k * 56
        d.line([(random.uniform(-60, 200) * S, y * S), (random.uniform(300, 700) * S, y * S)], fill="#ffe08a", width=random.choice((6, 10, 16)) * S)
    v(d, [(0, 1024), (683, 1024), (683, 760), (0, 820)], "#3a3f4a")
    v(d, [(60, 700), (110, 560), (260, 530), (330, 420), (500, 420), (580, 540), (650, 570), (650, 730), (60, 760)], "#e8182a")
    v(d, [(300, 532), (350, 446), (420, 446), (420, 532)], "#bfe8ff"); v(d, [(440, 532), (440, 446), (490, 446), (545, 532)], "#bfe8ff")
    e(d, 392, 500, 30, 32, "#ffd23f"); d.rounded_rectangle([366 * S, 492 * S, 420 * S, 512 * S], 8 * S, fill="#1c1c20")
    v(d, [(60, 700), (650, 660), (650, 690), (60, 730)], "#ffffff")
    for x in (190, 530):
        e(d, x, 740, 84, 84, "#1c1c20"); e(d, x, 740, 44, 44, "#e8ecef"); e(d, x, 740, 16, 16, "#e8182a")
    e(d, 110, 640, 26, 22, "#fff6c0")
    for k in range(16):
        for j in range(2):
            if (k + j) % 2 == 0:
                d.rectangle([k * 43 * S, (960 + j * 32) * S, (k * 43 + 43) * S, (992 + j * 32) * S], fill="#ffffff")
    t(d, "VROEM!", 150, 190, "#ffffff", "#a8182a"); t(d, "DE GROTE RACE", 300, 72, "#ffe48a", "#a8182a")
    return im


def beer():
    im, d = doek("#7a1f3a", "#3a1030")
    lijnen(d, 340, 560, 24, "#8f2a48")
    e(d, 340, 930, 300, 70, "#ffd23f"); d.rectangle([40 * S, 930 * S, 640 * S, 1024 * S], fill="#e8a02e")
    c, l = "#b8723a", "#f3cf9a"
    e(d, 340, 700, 150, 180, c); e(d, 340, 720, 95, 125, l)
    for s in (-1, 1):
        e(d, 340 + s * 110, 330, 52, 52, c); e(d, 340 + s * 110, 330, 28, 28, l); e(d, 340 + s * 190, 600, 48, 100, c); e(d, 340 + s * 80, 880, 62, 50, c)
        e(d, 340 + s * 52, 430, 14, 18, "#1c1c20")
    e(d, 340, 440, 140, 130, c); e(d, 340, 490, 72, 56, l); e(d, 340, 462, 26, 18, "#3a2018")
    d.arc([300 * S, 470 * S, 380 * S, 530 * S], 20, 160, fill="#3a2018", width=7 * S)
    v(d, [(140, 660), (540, 660), (620, 780), (60, 780)], "#ff8fb0")
    for k in range(9):
        e(d, 90 + k * 62, 782, 34, 22, "#ffb8d0")
    e(d, 340, 262, 60, 16, "#ffd23f"); v(d, [(290, 262), (300, 190), (322, 235), (340, 170), (358, 235), (380, 190), (390, 262)], "#ffd23f")
    t(d, "HET BERENBALLET", 90, 96, "#ffe48a", "#3a1030"); t(d, "VANAVOND 19 UUR", 980, 58, "#7a1f3a")
    return im


def poes():
    im, d = doek("#2f9fd8", "#a8ecff")
    lijnen(d, 340, 420, 20, "#58b8e4")
    v(d, [(200, 420), (90, 860), (330, 800), (590, 880), (480, 420)], "#e8362f")
    c, l = "#ff9a2e", "#fff0d8"
    e(d, 340, 660, 120, 170, "#2f64c0"); e(d, 270, 830, 46, 70, c); e(d, 410, 830, 46, 70, c)
    v(d, [(210, 300), (220, 150), (320, 240)], c); v(d, [(470, 300), (460, 150), (360, 240)], c)
    e(d, 340, 340, 150, 130, c); e(d, 340, 390, 74, 54, l)
    v(d, [(196, 290), (484, 290), (470, 370), (380, 360), (340, 340), (300, 360), (210, 370)], "#1f3a8a")
    for s in (-1, 1):
        e(d, 340 + s * 66, 322, 30, 26, "#ffffff"); e(d, 340 + s * 62, 324, 11, 19, "#1c1c20")
        for k in (-1, 0, 1):
            d.line([((340 + s * 50) * S, 398 * S), ((340 + s * 170) * S, (398 + k * 22) * S)], fill="#ffffff", width=4 * S)
    v(d, [(326, 378), (354, 378), (340, 394)], "#ff5f8f")
    d.arc([306 * S, 380 * S, 340 * S, 416 * S], 10, 170, fill="#7a3a10", width=5 * S); d.arc([340 * S, 380 * S, 374 * S, 416 * S], 10, 170, fill="#7a3a10", width=5 * S)
    e(d, 340, 610, 60, 60, "#ffd23f"); t(d, "P", 610, 86, "#e8362f")
    v(d, [(440, 560), (560, 440), (600, 480), (480, 620)], "#2f64c0"); e(d, 594, 446, 40, 40, c)
    t(d, "SUPERPOES", 80, 130, "#ffd23f", "#1f3a8a"); t(d, "MIAUW!", 962, 100, "#ffffff", "#e8362f")
    return im


vel = Image.new("RGB", (W * 3 * S, H * 2 * S))
for k, f in enumerate((raket, dino, walvis, auto, beer, poes)):
    vel.paste(f(), ((k % 3) * W * S, (k // 3) * H * S))
out = ROOT / "Art/Gevel/Tex/T_GevelAffiche_D.jpg"
vel.resize((2048, 2048), Image.LANCZOS).save(out, quality=92)
print("AFFICHES", out)
