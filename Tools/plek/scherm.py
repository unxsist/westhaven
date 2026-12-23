"""What the big screen of the stadium shows, and its letters (Pillow, on a Linux PC). usage: python scherm.py <folder with p10.png ...>
Writes Art/Plek/Tex/T_PlekScherm.png (six pictures of 1024 x 324 below each other in two columns), T_PlekLetters.png and Source/Eiland/IslandPlekLetters.inl (where each letter lies)."""
import math
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter
ROOT = Path(__file__).resolve().parents[2]
FONT = str(next(p for p in (ROOT / "Art/Fonts/Barlow-ExtraBold.ttf", ROOT.parents[2] / "Art/Fonts/Barlow-ExtraBold.ttf") if p.exists()))
OUT = ROOT / "Art/Plek/Tex"
OUT.mkdir(parents=True, exist_ok=True)
S = 3
W, H = 1024, 324
BLACK, WHITE, GOLD = (16, 18, 22), (246, 247, 246), (247, 190, 30)


def page(fill=BLACK):
    im = Image.new("RGB", (W * S, H * S), fill)
    return im, ImageDraw.Draw(im)


def stripes(d, a=(26, 29, 35), n=16):
    for i in range(n):
        if i % 2:
            d.rectangle([W * S * i / n, 0, W * S * (i + 1) / n, H * S], fill=a)


def rays(d, cx, cy, a, b, n=28):
    for i in range(n):
        t = i * 2 * math.pi / n
        u = t + math.pi / n
        R = 3000 * S
        d.polygon([(cx, cy), (cx + R * math.cos(t), cy + R * math.sin(t)), (cx + R * math.cos(u), cy + R * math.sin(u))], fill=a if i % 2 else b)


def star(d, cx, cy, r, fill, k=.45, turn=-math.pi / 2):
    d.polygon([(cx + (r if i % 2 == 0 else r * k) * math.cos(turn + i * math.pi / 5), cy + (r if i % 2 == 0 else r * k) * math.sin(turn + i * math.pi / 5)) for i in range(10)], fill=fill)


def ball(d, cx, cy, r, line=BLACK):
    d.ellipse([cx - r * 1.06, cy - r * 1.06, cx + r * 1.06, cy + r * 1.06], fill=line)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=WHITE)
    five = lambda x, y, s, t: [(x + s * math.cos(t + k * 2 * math.pi / 5), y + s * math.sin(t + k * 2 * math.pi / 5)) for k in range(5)]
    mid = five(cx, cy, r * .36, -math.pi / 2)
    d.polygon(mid, fill=line)
    for k in range(5):
        t = -math.pi / 2 + k * 2 * math.pi / 5
        d.line([mid[k], (cx + r * .72 * math.cos(t), cy + r * .72 * math.sin(t))], fill=line, width=int(r * .07))
        q = [(cx + r * .985 * math.cos(t + s), cy + r * .985 * math.sin(t + s)) for s in (-.34, -.2, 0, .2, .34)]
        d.polygon(q + [(cx + r * .70 * math.cos(t + .22), cy + r * .70 * math.sin(t + .22)), (cx + r * .70 * math.cos(t - .22), cy + r * .70 * math.sin(t - .22))], fill=line)


def glove(d, cx, cy, r, fill=GOLD, line=BLACK):
    """A big keeper's glove, palm open."""
    for grow, c in ((r * .10, line), (0, fill)):
        for i, (dx, top) in enumerate(((-.48, -.62), (-.16, -.86), (.16, -.84), (.46, -.60))):
            x = cx + dx * r
            d.rounded_rectangle([x - r * .155 - grow, cy + top * r - grow, x + r * .155 + grow, cy + r * .25 + grow], r * .16, fill=c)
        d.rounded_rectangle([cx - r * .64 - grow, cy - r * .16 - grow, cx + r * .62 + grow, cy + r * .62 + grow], r * .26, fill=c)
        d.polygon([(cx + r * .45, cy + r * .40), (cx + r * 1.0 + grow, cy - r * .12 - grow), (cx + r * .80, cy - r * .32 - grow), (cx + r * .38 - grow, cy - r * .02)], fill=c)
        d.rounded_rectangle([cx - r * .50 - grow, cy + r * .58 - grow, cx + r * .48 + grow, cy + r * .92 + grow], r * .10, fill=c)
    d.rounded_rectangle([cx - r * .36, cy + r * .02, cx + r * .34, cy + r * .46], r * .16, fill=WHITE)
    star(d, cx - r * .01, cy + r * .25, r * .17, fill)


def say(im, text, cx, cy, size, fill, edge=None, wide=None):
    f = ImageFont.truetype(FONT, int(size * S))
    b = f.getbbox(text)
    w = b[2] - b[0]
    if wide and w > wide * S:
        f = ImageFont.truetype(FONT, int(size * S * wide * S / w))
        b = f.getbbox(text)
    x, y = cx * S - (b[0] + b[2]) / 2, cy * S - (b[1] + b[3]) / 2
    d = ImageDraw.Draw(im)
    if edge:
        d.text((x + 5 * S, y + 6 * S), text, font=f, fill=(0, 0, 0), stroke_width=int(7 * S), stroke_fill=(0, 0, 0))
        d.text((x, y), text, font=f, fill=fill, stroke_width=int(6 * S), stroke_fill=edge)
    else:
        d.text((x, y), text, font=f, fill=fill)


pages = []
# 0 the club, with a painting
im, d = page(); stripes(d)
art = Image.open(Path(sys.argv[1]) / "p10.png").convert("RGB")
aw = int(H * S * art.width / art.height)
art = art.resize((aw, H * S), Image.LANCZOS)
im.paste(art, (0, 0))
d.rectangle([aw, 0, aw + 8 * S, H * S], fill=GOLD)
cx = (aw / S + 8 + W) / 2
star(d, cx * S, 52 * S, 34 * S, GOLD)
say(im, "WESTHAVEN", cx, 130, 96, WHITE, None, W - aw / S - 40); say(im, "STADION", cx, 208, 74, GOLD, None, W - aw / S - 70)
for i in range(5):
    ball(d, (cx - 64 + i * 32) * S, 280 * S, 11 * S)
pages.append(im)
# 1 goal
im, d = page(); rays(d, W * S / 2, H * S / 2, (250, 200, 40), (246, 150, 20))
ball(d, 98 * S, 162 * S, 78 * S); ball(d, (W - 98) * S, 162 * S, 78 * S)
say(im, "DOELPUNT!", W / 2, 158, 190, WHITE, BLACK, 610)
pages.append(im)
# 2 welcome (his name comes below it)
im, d = page(); rays(d, W * S / 2, H * S * 1.1, (30, 34, 42), (18, 20, 25))
say(im, "WELKOM", W / 2, 76, 96, GOLD, None)
for i in range(4):
    star(d, (70 + i * 62) * S, 76 * S, 24 * S, GOLD); star(d, (W - 70 - i * 62) * S, 76 * S, 24 * S, GOLD)
pages.append(im)
# 3 the score: footballs against gloves; the game writes the numbers
im, d = page(); stripes(d)
d.rectangle([W * S / 2 - 5 * S, 40 * S, W * S / 2 + 5 * S, 284 * S], fill=GOLD)
ball(d, 130 * S, 162 * S, 92 * S, (6, 7, 9)); glove(d, (W - 128) * S, 158 * S, 104 * S)
pages.append(im)
# 4 a save
im, d = page(); rays(d, W * S / 2, H * S / 2, (32, 120, 214), (24, 98, 186))
glove(d, 120 * S, 158 * S, 118 * S); glove(d, (W - 120) * S, 158 * S, 118 * S)
say(im, "GERED!", W / 2, 158, 190, WHITE, BLACK, 520)
pages.append(im)
# 5 clap along
im, d = page(); rays(d, W * S / 2, H * S / 2, (236, 70, 52), (214, 50, 40))
say(im, "HUP HUP HUP!", W / 2, 158, 170, WHITE, BLACK, 900)
pages.append(im)
sheet = Image.new("RGB", (2048, 1024), BLACK)
for i, im in enumerate(pages):
    sheet.paste(im.resize((W, H), Image.LANCZOS), ((i % 2) * W, (i // 2) * H))
sheet.save(OUT / "T_PlekScherm.png")
# the letters: white, on a grid of ten by five
SET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!-.'ÉËÈÏÖÜÁÓÇ&"
C = 128
f = ImageFont.truetype(FONT, 112)
let = Image.new("RGBA", (1280, 640), (255, 255, 255, 0))
d = ImageDraw.Draw(let)
rows = []
for i, ch in enumerate(SET):
    x, y = (i % 10) * C, (i // 10) * C
    w = f.getlength(ch)
    d.text((x + (C - w) / 2, y + 112), ch, font=f, fill=(255, 255, 255, 255), anchor="ls")
    rows.append((ord(ch), round(w / C, 3)))
let.save(OUT / "T_PlekLetters.png")
(ROOT / "Source/Eiland/IslandPlekLetters.inl").write_text("// Made by Tools/plek/scherm.py: the letters of the big screen in T_PlekLetters, ten in a row, five rows, and how wide each is (parts of a cell).\n"
    "static const struct { int Code; float Wide; } PlekLetters[]={" + ",".join("{%d,%sf}" % r for r in rows) + "};\n")
print(len(SET), "letters")
