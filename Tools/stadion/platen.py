"""Two pictures for the stadium, no engine, no Blender:  python Tools/stadion/platen.py
T_StadionLed    the strip that runs along the pitch and round the ring of light: 16 m long and 1 m high, 256 dots a metre, it joins its own end.
T_StadionKeus   the pictures of the evenings on the board by the lever, four by two, in the order of Stadion::Show (IslandStadion.h)."""
import math
import os

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "Art", "Stadion", "Bouw", "Tex")
FONT = next(p for p in (os.path.join(ROOT, "Art", "Fonts", "BarlowCondensed-BlackItalic.ttf"), os.path.join(ROOT, "..", "..", "..", "Art", "Fonts", "BarlowCondensed-BlackItalic.ttf")) if os.path.exists(p))
EMOJI = "/usr/share/fonts/noto/NotoColorEmoji.ttf"
BLACK, WHITE, GOLD = (14, 15, 18), (246, 248, 248), (246, 190, 34)


def star(d, x, y, r, col, turn=-math.pi / 2, k=.45):
    d.polygon([(x + (r if i % 2 == 0 else r * k) * math.cos(turn + i * math.pi / 5), y + (r if i % 2 == 0 else r * k) * math.sin(turn + i * math.pi / 5)) for i in range(10)], fill=col)


def ball(size, turn=0.):
    """A football, drawn as it is: twelve black corners on a white ball."""
    im = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    px = im.load()
    g = (1 + 5 ** .5) / 2
    V = [(0, a, b * g) for a in (-1, 1) for b in (-1, 1)] + [(a, b * g, 0) for a in (-1, 1) for b in (-1, 1)] + [(b * g, 0, a) for a in (-1, 1) for b in (-1, 1)]
    n = math.sqrt(1 + g * g)
    V = [(x / n, y / n, z / n) for x, y, z in V]
    r = size / 2 - 1
    c, s = math.cos(turn), math.sin(turn)
    for j in range(size):
        for i in range(size):
            x, y = (i - size / 2 + .5) / r, (j - size / 2 + .5) / r
            q = x * x + y * y
            if q > 1:
                continue
            z = math.sqrt(1 - q)
            u, v = x * c - y * s, x * s + y * c
            a, b = v * .8 - z * .6, v * .6 + z * .8           # a little tilted, so that no corner looks straight at us
            m = max(u * p[0] + a * p[1] + b * p[2] for p in V)
            li = .62 + .38 * max(0., z * .8 - y * .45 - x * .2)
            col = BLACK if m > math.cos(math.radians(21.5)) else WHITE
            px[i, j] = tuple(int(k * li) for k in col) + (255,)
    return im


def cup(d, x, y, s, col=GOLD):
    d.pieslice((x - s * .36, y - s * .95, x + s * .36, y + s * .15), 0, 180, fill=col)
    d.rectangle((x - s * .36, y - s * .52, x + s * .36, y - s * .38), fill=col)
    for k in (-1, 1):
        d.arc((x + k * s * .36 - s * .20, y - s * .50, x + k * s * .36 + s * .20, y - s * .08), 0, 360, fill=col, width=max(2, int(s * .07)))
    d.rectangle((x - s * .06, y + s * .1, x + s * .06, y + s * .32), fill=col)
    d.polygon([(x - s * .24, y + s * .46), (x + s * .24, y + s * .46), (x + s * .16, y + s * .30), (x - s * .16, y + s * .30)], fill=col)
    star(d, x, y - s * .22, s * .15, BLACK)


def led():
    k = 2
    W, H = 4096 * k, 256 * k
    im = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(im)
    m = 256 * k

    def words(text, x0, x1):
        size = int(H * 1.02)
        f = ImageFont.truetype(FONT, size)
        while d.textlength(text, font=f) > (x1 - x0) * .94:
            size -= 4
            f = ImageFont.truetype(FONT, size)
        d.text(((x0 + x1) / 2, H * .52), text, font=f, fill=WHITE, anchor="mm")

    words("WESTHAVEN", 0, int(3.2 * m))
    for i in range(6):                                          # arrows that run along
        x = int((3.35 + i * .42) * m)
        w = int(.21 * m)
        d.polygon([(x, 0), (x + w, 0), (x + w + H * .28, H / 2), (x + w, H), (x, H), (x + H * .28, H / 2)], fill=WHITE if i % 2 == 0 else GOLD)
    x0 = 6.2 * m                                                # a ball that flies into a net
    d.rectangle((x0, 0, x0 + 2.6 * m, H), fill=(26, 122, 52))
    for i in range(5):
        d.rectangle((x0 + i * .52 * m, 0, x0 + (i * .52 + .26) * m, H), fill=(34, 142, 62))
    for i in range(1, 12):
        d.line((x0 + (1.75 + i * .07) * m, 0, x0 + (1.75 + i * .07) * m, H), fill=(214, 226, 218), width=3 * k)
    for i in range(1, 12):
        d.line((x0 + 1.75 * m, i * H / 12, x0 + 2.6 * m, i * H / 12), fill=(214, 226, 218), width=3 * k)
    d.rectangle((x0 + 1.70 * m, 0, x0 + 1.78 * m, H), fill=WHITE)
    for i in range(4):
        d.rounded_rectangle((x0 + (.10 + .05 * (i % 2)) * m, H * (.25 + i * .15), x0 + (.82 - .06 * abs(i - 1.5)) * m, H * (.29 + i * .15)), H * .02, fill=(206, 240, 212))
    b = ball(int(H * .74), .4)
    im.paste(b, (int(x0 + .86 * m), int(H * .13)), b)
    words("STADION", int(8.9 * m), int(11.5 * m))
    x0 = 11.6 * m                                               # cups and stars on black and white
    for i in range(4):
        a, b_ = x0 + i * .62 * m, x0 + (i + 1) * .62 * m
        d.rectangle((a, 0, b_, H), fill=WHITE if i % 2 else BLACK)
        if i % 2:
            star(d, (a + b_) / 2, H * .53, H * .36, GOLD)
        else:
            cup(d, (a + b_) / 2, H * .62, H * .78)
    x0 = 14.15 * m                                              # leaning stripes until the end
    i = 0
    while x0 + i * .30 * m < W + m:
        x = x0 + i * .30 * m
        d.polygon([(x, H), (x + .15 * m, H), (x + .15 * m + H * .5, 0), (x + H * .5, 0)], fill=WHITE)
        i += 1
    d.rectangle((0, 0, 2 * k, H), fill=BLACK)
    return im.resize((4096, 256), Image.LANCZOS)


def keus():
    C, k = 256, 4
    f = ImageFont.truetype(EMOJI, 109)

    def emoji(ch, size, flip=False, turn=0):
        im = Image.new("RGBA", (160, 160), (0, 0, 0, 0))
        ImageDraw.Draw(im).text((80, 80), ch, font=f, embedded_color=True, anchor="mm")
        im = im.crop(im.getbbox())
        s = size / max(im.size)
        im = im.resize((int(im.width * s), int(im.height * s)), Image.LANCZOS)
        if flip:
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        return im.rotate(turn, Image.BICUBIC, expand=True) if turn else im

    def cell(top, low, ground, things, night=False):
        im = Image.new("RGB", (C * k, C * k))
        d = ImageDraw.Draw(im)
        for y in range(C * k):
            t = y / (C * k)
            d.line((0, y, C * k, y), fill=tuple(int(a + (b - a) * t) for a, b in zip(top, low)))
        if night:                                               # beams of light
            for x, a in ((40, .32), (216, -.32), (128, 0.)):
                lay = Image.new("RGBA", im.size, (0, 0, 0, 0))
                ImageDraw.Draw(lay).polygon([((x - 5) * k, -10), ((x + 5) * k, -10), ((x + a * 230 + 44) * k, 220 * k), ((x + a * 230 - 44) * k, 220 * k)], fill=(255, 246, 205, 80))
                im.paste(lay.filter(ImageFilter.GaussianBlur(5 * k)), (0, 0), lay.filter(ImageFilter.GaussianBlur(5 * k)))
        d = ImageDraw.Draw(im)
        y0 = 178 * k
        for i in range(8):                                      # ground in lanes
            c = ground[i % 2]
            d.polygon([(C * k * (i / 8 * 1.6 - .3), C * k), (C * k * ((i + 1) / 8 * 1.6 - .3), C * k), (C * k * (i + 1) / 8, y0), (C * k * i / 8, y0)], fill=c)
        for ch, x, y, s, *more in things:
            e = ball(int(s * k), .4) if ch == "bal" else emoji(ch, s * k, *more)
            sh = Image.new("RGBA", im.size, (0, 0, 0, 0))
            ImageDraw.Draw(sh).ellipse(((x - s * .42) * k, (y + s * .5 - 6) * k, (x + s * .42) * k, (y + s * .5 + 8) * k), fill=(0, 0, 0, 90))
            sh = sh.filter(ImageFilter.GaussianBlur(4 * k))
            if y > 120:
                im.paste(sh, (0, 0), sh)
            im.paste(e, (int(x * k - e.width / 2), int(y * k - e.height / 2)), e)
        return im.resize((C, C), Image.LANCZOS)

    gras, zand, ijs, vloer = ((38, 140, 58), (50, 160, 70)), ((158, 104, 58), (172, 116, 66)), ((196, 226, 242), (214, 238, 250)), ((58, 40, 92), (74, 52, 116))
    dag, avond = ((92, 176, 236), (204, 232, 248)), ((26, 24, 70), (112, 60, 140))
    cells = [
        cell(*dag, gras, [("\U0001F945", 128, 108, 176), ("bal", 128, 188, 92)]),
        cell(*dag, gras, [("\U0001F9E4", 128, 92, 150), ("bal", 128, 200, 78)]),
        cell(*avond, zand, [("\U0001F697", 172, 206, 74, True, 8), ("\U0001F69A", 118, 138, 176)], True),
        cell(*dag, gras, [("bal", 172, 108, 146), ("\U0001F699", 78, 190, 122, True)]),
        cell(*avond, vloer, [("\U0001F941", 96, 170, 138), ("\U0001F3B8", 186, 132, 150)], True),
        cell((250, 170, 90), (255, 226, 160), zand, [("\U0001F996", 104, 138, 178, True), ("bal", 214, 204, 62)]),
        cell((40, 70, 140), (150, 196, 236), ijs, [("❄️", 206, 58, 66), ("❄️", 48, 70, 46), ("⛸️", 124, 160, 158)], True),
        cell(*avond, zand, [("\U0001F69C", 116, 150, 186)], True),
    ]
    im = Image.new("RGB", (C * 4, C * 2))
    for i, c in enumerate(cells):
        im.paste(c, (i % 4 * C, i // 4 * C))
    return im


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    led().save(os.path.join(OUT, "T_StadionLed.png"))
    keus().save(os.path.join(OUT, "T_StadionKeus.png"))
    print(OUT)
