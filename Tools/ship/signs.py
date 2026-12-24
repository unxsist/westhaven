"""Draws every sign, screen and pictogram of the ship on one sheet: Art/Ship/textures/T_ShipSign_D.png
and the places on it in Art/Ship/signs.json. Needs Pillow."""
import json
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
BOLD, SLIM = ROOT / "Art/Fonts/Barlow-ExtraBold.ttf", ROOT / "Art/Fonts/BarlowCondensed-BlackItalic.ttf"
W = H = 4096
S = 2                            # drawn at double size
PI = math.pi
items = []
NAVY, WHITE, YEL, AQUA, RED, GREEN, PINK, ORANGE, PURPLE = "#12305e", "#ffffff", "#ffc91f", "#25b3dc", "#e3262e", "#2fa84c", "#ee4a94", "#f5821f", "#7443ae"


def item(name, w, h):
    def deco(f):
        im = Image.new("RGB", (w * S, h * S), NAVY)
        f(im, ImageDraw.Draw(im), w * S, h * S)
        items.append((name, im.resize((w, h), Image.LANCZOS)))
        return f
    return deco


def font(path, size):
    return ImageFont.truetype(str(path), int(size))


def words(d, text, x, y, size, fill=WHITE, path=BOLD, anchor="mm", room=None):
    f = font(path, size)
    if room:
        while d.textlength(text, f) > room:
            size *= .96
            f = font(path, size)
    d.text((x, y), text, fill=fill, font=f, anchor=anchor)


def grad(im, a, b, vertical=True):
    a, b = [tuple(int(c.lstrip("#")[i:i + 2], 16) for i in (0, 2, 4)) for c in (a, b)]
    w, h = im.size
    n = h if vertical else w
    strip = Image.new("RGB", (1, n) if vertical else (n, 1))
    for i in range(n):
        t = i / max(1, n - 1)
        strip.putpixel((0, i) if vertical else (i, 0), tuple(int(a[k] + (b[k] - a[k]) * t) for k in range(3)))
    im.paste(strip.resize((w, h)))


def waves(d, x0, x1, y, amp, n, fill, width):
    p = [(x0 + (x1 - x0) * i / 60, y + amp * math.sin(2 * PI * n * i / 60)) for i in range(61)]
    d.line(p, fill=fill, width=int(width), joint="curve")
    for q in (p[0], p[-1]):
        d.ellipse([q[0] - width / 2, q[1] - width / 2, q[0] + width / 2, q[1] + width / 2], fill=fill)


def bar(d, p, fill, width):
    d.line(p, fill=fill, width=int(width), joint="curve")
    for q in (p[0], p[-1]):
        d.ellipse([q[0] - width / 2, q[1] - width / 2, q[0] + width / 2, q[1] + width / 2], fill=fill)


# ---------------------------------------------------------------- pictograms, 224 px each, unit square coordinates
PICS = {}


def pic(name, back):
    def deco(f):
        PICS[name] = (f, back)

        @item("p_" + name, 224, 224)
        def draw(im, d, w, h):
            d.rectangle([0, 0, w, h], fill=back)
            d.rounded_rectangle([w * .04, h * .04, w * .96, h * .96], w * .12, outline=WHITE, width=int(w * .022))
            f(d, w, lambda *p: [(x * w, y * w) for x, y in p])
        return f
    return deco


def man(d, w, x, y, s, fill=WHITE, arms=((-.16, .16), (.16, .16)), legs=((-.08, .42), (.08, .42))):
    """A little figure: head at x,y."""
    d.ellipse([(x - .062 * s) * w, (y - .062 * s) * w, (x + .062 * s) * w, (y + .062 * s) * w], fill=fill)
    bar(d, [(x * w, (y + .12 * s) * w), (x * w, (y + .25 * s) * w)], fill, .085 * s * w)
    for a, b in arms:
        bar(d, [(x * w, (y + .10 * s) * w), ((x + a * s) * w, (y + b * s) * w)], fill, .042 * s * w)
    for a, b in legs:
        bar(d, [(x * w, (y + .25 * s) * w), ((x + a * s) * w, (y + b * s) * w)], fill, .052 * s * w)


@pic("lift", "#1f6fd0")
def _(d, w, q):
    d.rounded_rectangle([.24 * w, .40 * w, .76 * w, .88 * w], .03 * w, outline=WHITE, width=int(.03 * w))
    man(d, w, .41, .50, .72)
    man(d, w, .60, .50, .72)
    d.polygon(q((.36, .34), (.48, .34), (.42, .18)), fill=WHITE)
    d.polygon(q((.52, .18), (.64, .18), (.58, .34)), fill=WHITE)


@pic("zwemmen", "#159ac4")
def _(d, w, q):
    d.ellipse([.60 * w, .30 * w, .74 * w, .44 * w], fill=WHITE)
    bar(d, q((.22, .52), (.42, .40), (.60, .53)), WHITE, .07 * w)
    bar(d, q((.42, .40), (.32, .30)), WHITE, .05 * w)
    for y in (.64, .77):
        waves(d, .14 * w, .86 * w, y * w, .028 * w, 2.5, WHITE, .042 * w)


@pic("glijbaan", "#f5821f")
def _(d, w, q):
    bar(d, [(x * w, y * w) for x, y in ((.26, .24), (.38, .28), (.46, .46), (.54, .62), (.68, .70), (.86, .71))], WHITE, .05 * w)
    bar(d, q((.22, .24), (.22, .84)), WHITE, .04 * w)
    for y in (.38, .52, .66, .80):
        bar(d, q((.14, y), (.22, y)), WHITE, .03 * w)
    d.ellipse([.46 * w, .22 * w, .58 * w, .34 * w], fill=WHITE)
    bar(d, q((.53, .38), (.60, .52), (.74, .58)), WHITE, .06 * w)
    waves(d, .40 * w, .88 * w, .85 * w, .022 * w, 2, WHITE, .035 * w)


@pic("duiken", "#1b5fa8")
def _(d, w, q):
    bar(d, q((.14, .26), (.42, .26)), WHITE, .05 * w)
    bar(d, q((.20, .26), (.20, .86)), WHITE, .04 * w)
    d.ellipse([.60 * w, .52 * w, .71 * w, .63 * w], fill=WHITE)
    bar(d, q((.44, .30), (.54, .42), (.63, .52)), WHITE, .07 * w)
    bar(d, q((.60, .46), (.74, .66)), WHITE, .04 * w)
    for y in (.74, .86):
        waves(d, .36 * w, .88 * w, y * w, .022 * w, 2, WHITE, .035 * w)


@pic("sport", "#2fa84c")
def _(d, w, q):
    d.ellipse([.20 * w, .20 * w, .80 * w, .80 * w], fill=WHITE)
    c = (.5, .5)
    pent = [(c[0] + .11 * math.sin(2 * PI * k / 5), c[1] - .11 * math.cos(2 * PI * k / 5)) for k in range(5)]
    d.polygon(q(*pent), fill="#17212b")
    for k in range(5):
        a = 2 * PI * k / 5
        x, y = c[0] + .11 * math.sin(a), c[1] - .11 * math.cos(a)
        d.line(q((x, y), (c[0] + .20 * math.sin(a), c[1] - .20 * math.cos(a))), fill="#17212b", width=int(.02 * w))
        p = [(c[0] + r * math.sin(a + da), c[1] - r * math.cos(a + da)) for r, da in ((.20, 0), (.25, .30), (.296, .22), (.296, -.22), (.25, -.30))]
        d.polygon(q(*p), fill="#17212b")


@pic("heli", "#247a6c")
def _(d, w, q):
    d.ellipse([.14 * w, .14 * w, .86 * w, .86 * w], outline=YEL, width=int(.05 * w))
    for x in (.37, .63):
        d.rectangle([(x - .045) * w, .28 * w, (x + .045) * w, .72 * w], fill=WHITE)
    d.rectangle([.37 * w, .455 * w, .63 * w, .545 * w], fill=WHITE)


def wheel_(d, w, fill, n, r0, r1, rim, hub):
    for k in range(n):
        a = 2 * PI * k / n + PI / n * 0
        bar(d, [(.5 * w, .5 * w), ((.5 + r1 * math.sin(a)) * w, (.5 - r1 * math.cos(a)) * w)], fill, rim * .8 * w)
    d.ellipse([(.5 - r0) * w, (.5 - r0) * w, (.5 + r0) * w, (.5 + r0) * w], outline=fill, width=int(rim * w))
    d.ellipse([(.5 - hub) * w, (.5 - hub) * w, (.5 + hub) * w, (.5 + hub) * w], fill=fill)


@pic("brug", "#12305e")
def _(d, w, q):
    wheel_(d, w, WHITE, 8, .245, .37, .05, .07)


@pic("reuzenrad", "#7443ae")
def _(d, w, q):
    wheel_(d, w, WHITE, 8, .28, .27, .022, .035)
    for k in range(8):
        a = 2 * PI * k / 8
        x, y = .5 + .30 * math.sin(a), .5 - .30 * math.cos(a)
        d.ellipse([(x - .052) * w, (y - .04) * w, (x + .052) * w, (y + .064) * w], fill=(YEL, RED, AQUA, GREEN)[k % 4])
    bar(d, q((.5, .5), (.32, .88)), WHITE, .035 * w)
    bar(d, q((.5, .5), (.68, .88)), WHITE, .035 * w)


@pic("ijs", "#ee4a94")
def _(d, w, q):
    d.polygon(q((.34, .50), (.66, .50), (.50, .88)), fill="#e8b36a")
    for k in range(1, 4):
        d.line(q((.34 + .05 * k, .50), (.44 + .05 * k, .72 - .02 * k)), fill="#b9803c", width=int(.012 * w))
    for x, y, c in ((.40, .42, "#fff3d9"), (.60, .42, "#8d5638"), (.50, .28, "#ff9dc4")):
        d.ellipse([(x - .125) * w, (y - .12) * w, (x + .125) * w, (y + .12) * w], fill=c)


@pic("draaimolen", "#e3262e")
def _(d, w, q):
    d.polygon(q((.14, .38), (.50, .14), (.86, .38)), fill=WHITE)
    for k in range(4):
        d.pieslice([(.14 + .18 * k) * w, .33 * w, (.32 + .18 * k) * w, .46 * w], 0, 180, fill=(YEL, WHITE)[k % 2])
    bar(d, q((.50, .40), (.50, .82)), WHITE, .05 * w)
    for x in (.28, .72):
        bar(d, q((x, .44), (x, .80)), WHITE, .02 * w)
        d.ellipse([(x - .10) * w, .54 * w, (x + .08) * w, .66 * w], fill=WHITE)
        bar(d, q((x + .05, .58), (x + .10, .50)), WHITE, .05 * w)
        for k in (-.07, .04):
            bar(d, q((x + k, .62), (x + k - .02, .73)), WHITE, .025 * w)
    d.rectangle([.16 * w, .80 * w, .84 * w, .87 * w], fill=WHITE)


@pic("theater", "#8a1538")
def _(d, w, q):
    for x, y, c, smile in ((.37, .42, WHITE, 1), (.63, .54, YEL, 1)):
        d.pieslice([(x - .18) * w, (y - .36) * w, (x + .18) * w, (y + .27) * w], 0, 180, fill=c)
        d.rectangle([(x - .18) * w, (y - .15) * w, (x + .18) * w, (y - .03) * w], fill=c)
        for s in (-1, 1):
            d.ellipse([(x + s * .08 - .035) * w, (y - .06) * w, (x + s * .08 + .035) * w, (y - .015) * w], fill="#8a1538")
        d.chord([(x - .09) * w, (y - .02) * w, (x + .09) * w, (y + .15) * w], 0, 180, fill="#8a1538")


@pic("golf", "#1f8f4e")
def _(d, w, q):
    bar(d, q((.54, .18), (.54, .78)), WHITE, .035 * w)
    d.polygon(q((.55, .18), (.82, .29), (.55, .40)), fill=RED)
    d.ellipse([.26 * w, .72 * w, .84 * w, .86 * w], fill="#7fd08f")
    d.ellipse([.22 * w, .64 * w, .36 * w, .78 * w], fill=WHITE)


@pic("surf", "#0d86b8")
def _(d, w, q):
    man(d, w, .46, .26, .9, WHITE, ((-.22, .04), (.22, .13)), ((-.12, .42), (.14, .40)))
    d.polygon(q((.20, .60), (.70, .72), (.74, .77), (.66, .78), (.24, .66)), fill=YEL)
    waves(d, .14 * w, .86 * w, .84 * w, .028 * w, 2.5, WHITE, .042 * w)


@pic("klimmen", "#b5541c")
def _(d, w, q):
    d.polygon(q((.56, .10), (.88, .10), (.88, .88), (.46, .88), (.60, .62), (.52, .38)), fill=WHITE)
    man(d, w, .36, .30, 1.0, WHITE, ((.20, -.04), (.20, .18)), ((.14, .36), (-.02, .44)))


@pic("park", "#2c7a3f")
def _(d, w, q):
    d.rectangle([.46 * w, .55 * w, .54 * w, .86 * w], fill=WHITE)
    for x, y, r in ((.5, .32, .17), (.36, .46, .14), (.64, .46, .14)):
        d.ellipse([(x - r) * w, (y - r) * w, (x + r) * w, (y + r) * w], fill=WHITE)


@pic("uitkijk", "#1f6fd0")
def _(d, w, q):
    d.polygon(q((.24, .34), (.74, .22), (.80, .40), (.28, .50)), fill=WHITE)
    d.rectangle([.16 * w, .36 * w, .26 * w, .50 * w], fill=WHITE)
    for x in (.36, .50, .64):
        bar(d, q((.50, .46), (x, .86)), WHITE, .03 * w)


@pic("speelgoed", "#ffb400")
def _(d, w, q):
    d.ellipse([.30 * w, .34 * w, .70 * w, .74 * w], fill=WHITE)
    d.ellipse([.34 * w, .14 * w, .66 * w, .44 * w], fill=WHITE)
    for s in (-1, 1):
        d.ellipse([(.5 + s * .16 - .06) * w, .12 * w, (.5 + s * .16 + .06) * w, .24 * w], fill=WHITE)
        d.ellipse([(.5 + s * .21 - .07) * w, .42 * w, (.5 + s * .21 + .07) * w, .58 * w], fill=WHITE)
        d.ellipse([(.5 + s * .13 - .08) * w, .68 * w, (.5 + s * .13 + .08) * w, .84 * w], fill=WHITE)
        d.ellipse([(.5 + s * .06 - .02) * w, .24 * w, (.5 + s * .06 + .02) * w, .28 * w], fill="#3a2a10")
    d.ellipse([.465 * w, .30 * w, .535 * w, .35 * w], fill="#3a2a10")


@pic("muziek", "#c2308a")
def _(d, w, q):
    bar(d, q((.40, .30), (.40, .70)), WHITE, .035 * w)
    bar(d, q((.70, .22), (.70, .62)), WHITE, .035 * w)
    bar(d, q((.40, .30), (.70, .22)), WHITE, .075 * w)
    for x, y in ((.33, .71), (.63, .63)):
        d.ellipse([(x - .10) * w, (y - .075) * w, (x + .09) * w, (y + .075) * w], fill=WHITE)


@pic("parkeren", "#1553b0")
def _(d, w, q):
    words(d, "P", .51 * w, .50 * w, .74 * w)


@pic("kade", "#2b3b4b")
def _(d, w, q):
    d.polygon(q((.10, .56), (.62, .56), (.56, .74), (.18, .74)), fill=WHITE)
    d.rectangle([.20 * w, .42 * w, .48 * w, .55 * w], fill=WHITE)
    d.rectangle([.27 * w, .30 * w, .40 * w, .41 * w], fill=WHITE)
    bar(d, q((.58, .50), (.88, .70)), YEL, .04 * w)
    waves(d, .12 * w, .60 * w, .83 * w, .02 * w, 2, AQUA, .035 * w)


@pic("bus", "#1553b0")
def _(d, w, q):
    d.rounded_rectangle([.22 * w, .20 * w, .78 * w, .76 * w], .07 * w, fill=WHITE)
    d.rounded_rectangle([.28 * w, .30 * w, .72 * w, .52 * w], .03 * w, fill="#1553b0")
    for x in (.32, .68):
        d.ellipse([(x - .045) * w, .60 * w, (x + .045) * w, .69 * w], fill="#1553b0")
        d.rectangle([(x - .05) * w, .74 * w, (x + .05) * w, .84 * w], fill=WHITE)


@pic("taxi", "#17212b")
def _(d, w, q):
    d.rounded_rectangle([.40 * w, .16 * w, .60 * w, .27 * w], .02 * w, fill=YEL)
    d.polygon(q((.30, .48), (.37, .29), (.63, .29), (.70, .48)), fill=YEL)
    d.rounded_rectangle([.18 * w, .46 * w, .82 * w, .70 * w], .06 * w, fill=YEL)
    for x in (.30, .70):
        d.ellipse([(x - .045) * w, .53 * w, (x + .045) * w, .62 * w], fill="#17212b")
        d.rectangle([(x - .05) * w, .68 * w, (x + .05) * w, .80 * w], fill=YEL)


@pic("welp", "#25b3dc")
def _(d, w, q):
    d.ellipse([.16 * w, .30 * w, .80 * w, .78 * w], fill=WHITE)
    d.polygon(q((.72, .50), (.92, .28), (.90, .56)), fill=WHITE)
    d.ellipse([.28 * w, .46 * w, .35 * w, .53 * w], fill=NAVY)
    d.arc([.22 * w, .46 * w, .46 * w, .68 * w], 30, 120, fill=NAVY, width=int(.02 * w))
    bar(d, q((.46, .26), (.44, .14)), WHITE, .025 * w)
    bar(d, q((.46, .20), (.54, .12)), WHITE, .025 * w)


# ---------------------------------------------------------------- signs with words
def plain(name, text, w, h, back, fill=WHITE, icon=None, path=BOLD, size=.62, second=None):
    @item(name, w, h)
    def _(im, d, W_, H_):
        if isinstance(back, tuple):
            grad(im, back[0], back[1])
            d = ImageDraw.Draw(im)
        else:
            d.rectangle([0, 0, W_, H_], fill=back)
        x0 = 0
        if icon:
            f, b = PICS[icon]
            t = Image.new("RGB", (H_, H_), b)
            f(ImageDraw.Draw(t), H_, lambda *p: [(x * H_, y * H_) for x, y in p])
            im.paste(t, (0, 0))
            x0 = H_
        words(d, text, x0 + (W_ - x0) / 2, H_ * (.5 if not second else .40), H_ * size, fill, path, room=(W_ - x0) * .90)
        if second:
            words(d, second, x0 + (W_ - x0) / 2, H_ * .80, H_ * .22, fill, path, room=(W_ - x0) * .86)


plain("s_ijs", "IJSSALON", 900, 180, ("#ff8fbf", "#ee4a94"), WHITE, "ijs")
plain("s_speelgoed", "SPEELGOED", 900, 180, ("#ffc93b", "#f59a00"), "#5b2d00", "speelgoed")
plain("s_theater", "THEATER DE ZEESTER", 1400, 180, ("#7c1030", "#4d0a1f"), "#ffd98a", None)
plain("s_boeken", "BOEKEN", 620, 130, "#1c5c53", "#f7ead0")
plain("s_bakker", "BAKKERIJ", 620, 130, "#b9733a", "#fff4df")
plain("s_cadeau", "CADEAUTJES", 620, 130, "#6d3fa4", WHITE)
plain("s_kleding", "KLEDING", 620, 130, "#1b2733", WHITE)
plain("s_pizza", "PIZZA", 620, 130, "#b3261e", "#fff2d6")
plain("s_snoep", "SNOEP", 620, 130, ("#ff6fae", "#ff9a5a"), WHITE)
plain("s_sap", "SAP & IJS", 900, 180, ("#35c2c9", "#0f8f9d"), WHITE, "ijs", SLIM, .8)
plain("s_welkom", "WELKOM AAN BOORD", 1400, 180, ("#1b5fa8", "#12305e"), WHITE, "welp")
plain("s_surf", "SURFGOLF", 700, 150, ("#14a3cf", "#0b6d96"), WHITE, "surf", SLIM, .85)
plain("s_sport", "SPORTVELD", 700, 150, "#23833c", WHITE, "sport", SLIM, .85)
plain("s_golf", "MINIGOLF", 700, 150, "#1f8f4e", WHITE, "golf", SLIM, .85)
plain("s_koepel", "DE KOEPEL", 900, 180, ("#1b5fa8", "#12305e"), WHITE, "zwemmen")
plain("s_brug", "DE BRUG", 700, 150, NAVY, WHITE, "brug")
plain("s_podium", "PODIUM", 700, 150, ("#c2308a", "#7c1f6a"), WHITE, "muziek")
plain("s_taxi", "TAXI", 500, 150, "#17212b", YEL, "taxi")
plain("s_bus", "BUS", 500, 150, "#1553b0", WHITE, "bus")
plain("s_aan", "AAN BOORD", 900, 180, ("#1f9f5a", "#11713c"), WHITE, "kade")
plain("s_balie", "WELKOM", 620, 130, "#f2f4f5", NAVY)
plain("s_groot", "DUIKTOREN", 700, 150, "#1b5fa8", WHITE, "duiken", SLIM, .85)
plain("s_rad", "REUZENRAD", 700, 150, "#7443ae", WHITE, "reuzenrad", SLIM, .85)
plain("s_naam", "ICOON VAN DE ZEE", 1400, 180, "#f4f6f7", "#123f7a")


@item("s_terminal", 2000, 220)
def _(im, d, w, h):
    d.rectangle([0, 0, w, h], fill="#0f3f78")
    words(d, "CRUISETERMINAL", w / 2, h / 2, h * .78, WHITE, room=w * .95)


# numbers for decks and diving boards
for n, c in (("3", GREEN), ("6", ORANGE), ("10", RED)):
    @item("n_" + n, 200, 200)
    def _(im, d, w, h, n=n, c=c):
        d.rectangle([0, 0, w, h], fill=c)
        words(d, n, w / 2, h * .42, h * .62)
        words(d, "METER", w / 2, h * .84, h * .17)


def fishes(d, x, y, s, c, left=False):
    m = -1 if left else 1
    d.ellipse([x - s, y - s * .55, x + s, y + s * .55], fill=c)
    d.polygon([(x - m * s * .8, y), (x - m * s * 1.5, y - s * .5), (x - m * s * 1.5, y + s * .5)], fill=c)
    d.ellipse([x + m * s * .5 - s * .13, y - s * .25, x + m * s * .5 + s * .13, y + s * .01], fill=WHITE)
    d.ellipse([x + m * s * .55 - s * .06, y - s * .18, x + m * s * .55 + s * .06, y - s * .06], fill="#101820")


@item("v_film", 1280, 800)
def _(im, d, w, h):
    """The film on the large screen at the pool: a whale, a little boat and the sun."""
    grad(im, "#ffb36b", "#ff7aa0")
    d = ImageDraw.Draw(im)
    d.ellipse([w * .62, h * .10, w * .82, h * .10 + w * .20], fill="#fff0b8")
    for k in range(3):
        d.ellipse([w * (.10 + .16 * k), h * (.12 + .05 * (k % 2)), w * (.30 + .16 * k), h * (.22 + .05 * (k % 2))], fill="#ffd9c9")
    for k, c in enumerate(("#2aa7d6", "#1b8fc4", "#1274a8", "#0c5a88")):
        y = h * (.50 + .12 * k)
        p = [(w * i / 80, y + h * .022 * math.sin(i * .42 + k * 1.4)) for i in range(81)]
        if k == 1:
            x, yy, s = w * .30, h * .62, h * .24
            d.ellipse([x - s * 1.25, yy - s * .72, x + s * 1.15, yy + s * .9], fill="#20406b")
            d.pieslice([x - s * 1.25, yy - s * .62, x + s * 1.05, yy + s * .95], 20, 160, fill="#e6eef4")
            d.polygon([(x + s * .9, yy), (x + s * 1.75, yy - s * .95), (x + s * 1.9, yy - s * .35), (x + s * 2.4, yy - s * .55), (x + s * 1.5, yy + s * .35)], fill="#20406b")
            d.ellipse([x - s * .85, yy - s * .12, x - s * .68, yy + s * .05], fill=WHITE)
            d.ellipse([x - s * .81, yy - s * .07, x - s * .73, yy + s * .01], fill="#0b1626")
            for a in (-.5, -.2, .2, .5):
                d.line([(x - s * .2, yy - s * .7), (x - s * .2 + a * s * .6, yy - s * 1.25), (x - s * .2 + a * s * 1.2, yy - s * 1.05)], fill="#dff6ff", width=int(h * .016), joint="curve")
        if k == 2:
            x, yy, s = w * .72, h * .66, h * .16
            d.polygon([(x - s, yy), (x + s * 1.1, yy), (x + s * .75, yy + s * .5), (x - s * .75, yy + s * .5)], fill=RED)
            d.rectangle([x - s * .06, yy - s * 1.5, x + s * .03, yy], fill="#5b3a22")
            d.polygon([(x + s * .08, yy - s * 1.45), (x + s * .95, yy - s * .15), (x + s * .08, yy - s * .15)], fill=WHITE)
            d.polygon([(x - s * .12, yy - s * 1.2), (x - s * .7, yy - s * .15), (x - s * .12, yy - s * .15)], fill=YEL)
        d.polygon(p + [(w, h), (0, h)], fill=c)
    fishes(d, w * .16, h * .92, h * .05, ORANGE)
    fishes(d, w * .48, h * .94, h * .04, YEL, True)
    fishes(d, w * .86, h * .92, h * .05, PINK, True)


@item("v_radar", 512, 512)
def _(im, d, w, h):
    d.rectangle([0, 0, w, h], fill="#04140f")
    for r in (.15, .28, .41, .48):
        d.ellipse([(.5 - r) * w, (.5 - r) * h, (.5 + r) * w, (.5 + r) * h], outline="#16a36a", width=int(.006 * w))
    for k in range(12):
        a = PI * k / 6
        d.line([(.5 * w, .5 * h), ((.5 + .48 * math.sin(a)) * w, (.5 - .48 * math.cos(a)) * h)], fill="#0d5a3b", width=int(.003 * w))
    for k in range(40):
        a = -k * .02 + .7
        d.line([(.5 * w, .5 * h), ((.5 + .48 * math.sin(a)) * w, (.5 - .48 * math.cos(a)) * h)], fill=(int(60 * (1 - k / 40)), int(255 - 5 * k), int(150 - 2 * k)), width=int(.008 * w))
    for x, y, r in ((.34, .30, .02), (.66, .62, .016), (.70, .36, .012), (.28, .66, .014)):
        d.ellipse([(x - r) * w, (y - r) * h, (x + r) * w, (y + r) * h], fill="#b7ffd8")
    d.polygon([(.08 * w, .2 * h), (.2 * w, .1 * h), (.24 * w, .22 * h), (.14 * w, .34 * h)], fill="#1f8a5a")


@item("v_kaart", 820, 512)
def _(im, d, w, h):
    d.rectangle([0, 0, w, h], fill="#0f4f7c")
    for k in range(1, 8):
        d.line([(w * k / 8, 0), (w * k / 8, h)], fill="#1b6492", width=2)
        d.line([(0, h * k / 8), (w, h * k / 8)], fill="#1b6492", width=2)
    for c, g in (("#2f7aa8", 16), ("#e8d79a", 8), ("#7fb765", 0)):
        for pts in (((.62, .0), (.70, .30), (.66, .52), (.74, .78), (.70, 1.0), (1.02, 1.0), (1.02, .0)), ((.0, .30), (.16, .36), (.22, .56), (.12, .80), (.0, .86)),
                    ((.36, .10), (.46, .12), (.44, .24), (.34, .22))):
            p = [(x * w, y * h) for x, y in pts]
            d.polygon(p, fill=c)
            if g:
                d.line(p + [p[0]], fill=c, width=g * 3, joint="curve")
    p = [(.20, .98), (.34, .78), (.46, .58), (.52, .36), (.56, .12)]
    for a, b in zip(p, p[1:]):
        for k in range(0, 10, 2):
            q = [((a[0] + (b[0] - a[0]) * t) * w, (a[1] + (b[1] - a[1]) * t) * h) for t in (k / 10, (k + 1) / 10)]
            d.line(q, fill="#ff5a4e", width=7)
    d.polygon([(.46 * w, .52 * h), (.495 * w, .64 * h), (.425 * w, .64 * h)], fill=WHITE)


@item("v_motor", 512, 512)
def _(im, d, w, h):
    d.rectangle([0, 0, w, h], fill="#0a1420")
    for i, (x, y, v, c) in enumerate(((.27, .28, .7, AQUA), (.73, .28, .55, GREEN))):
        r = .19
        d.arc([(x - r) * w, (y - r) * h, (x + r) * w, (y + r) * h], 140, 400, fill="#22384e", width=int(.035 * w))
        d.arc([(x - r) * w, (y - r) * h, (x + r) * w, (y + r) * h], 140, 140 + 260 * v, fill=c, width=int(.035 * w))
        a = math.radians(140 + 260 * v)
        bar(d, [(x * w, y * h), ((x + .13 * math.cos(a)) * w, (y + .13 * math.sin(a)) * h)], WHITE, .016 * w)
    for k in range(8):
        v = (.6, .75, .68, .8, .5, .9, .7, .62)[k]
        x = .10 + .105 * k
        d.rectangle([x * w, .58 * h, (x + .065) * w, .92 * h], fill="#16273a")
        d.rectangle([x * w, (.92 - .34 * v) * h, (x + .065) * w, .92 * h], fill=(AQUA, GREEN, YEL, ORANGE)[k % 4])


@item("v_schip", 820, 512)
def _(im, d, w, h):
    """The ship on a screen, with all doors green."""
    d.rectangle([0, 0, w, h], fill="#081726")
    words(d, "ICOON VAN DE ZEE", w / 2, h * .12, h * .10, "#9fdcff")
    d.polygon([(.05 * w, .56 * h), (.95 * w, .56 * h), (.95 * w, .72 * h), (.11 * w, .72 * h)], outline="#5fd0ff", fill="#0e3350")
    for k in range(4):
        d.rectangle([(.14 + .03 * k) * w, (.50 - .06 * k) * h, (.90 - .02 * k) * w, (.55 - .06 * k) * h], outline="#5fd0ff", fill="#0f2c44")
    d.pieslice([.16 * w, .20 * h, .34 * w, .46 * h], 180, 360, outline="#5fd0ff", fill="#14506e")
    for k in range(12):
        d.ellipse([(.13 + .065 * k) * w, .62 * h, (.145 + .065 * k) * w, .645 * h], fill="#4dff8f")
    for k in range(3):
        d.rounded_rectangle([(.10 + .28 * k) * w, .80 * h, (.34 + .28 * k) * w, .92 * h], 10, fill=("#1d8a4e", "#1d8a4e", "#b88a10")[k])


@item("v_vertrek", 820, 512)
def _(im, d, w, h):
    d.rectangle([0, 0, w, h], fill="#0b1a2c")
    d.rectangle([0, 0, w, h * .18], fill=YEL)
    words(d, "VERTREK", w * .04, h * .09, h * .13, "#0b1a2c", anchor="lm")
    for k, (t, n, g) in enumerate((("10:00", "ICOON VAN DE ZEE", "1"), ("11:30", "VEERBOOT", "2"), ("13:00", "EILANDEN", "3"), ("15:15", "VUURTOREN", "2"))):
        y = h * (.30 + .175 * k)
        words(d, t, w * .04, y, h * .10, YEL, SLIM, "lm")
        words(d, n, w * .25, y, h * .10, WHITE, SLIM, "lm")
        words(d, g, w * .92, y, h * .10, "#63e08e", SLIM, "mm")


@item("v_menu", 900, 420)
def _(im, d, w, h):
    """The board above the ice cream counter, in pictures."""
    grad(im, "#fff1f7", "#ffd3e6")
    d = ImageDraw.Draw(im)
    cones = ((("#fff3d9",), "#e8b36a"), (("#ff9dc4", "#fff3d9"), "#e8b36a"), (("#8d5638", "#9fe3c4", "#ff9dc4"), "#e8b36a"), (("#ffd24a", "#ff7a4a"), "#e8b36a"), (("#7fc8ff", "#b28cff", "#fff3d9"), "#e8b36a"))
    for k, (balls, cone) in enumerate(cones):
        x = w * (.12 + .19 * k)
        y = h * .56
        r = h * .105
        d.polygon([(x - r * .95, y), (x + r * .95, y), (x, h * .92)], fill=cone)
        for j, c in enumerate(balls):
            yy = y - r * .5 - j * r * 1.25
            d.ellipse([x - r, yy - r, x + r, yy + r], fill=c)
            d.ellipse([x - r * .55, yy - r * .6, x - r * .15, yy - r * .25], fill=WHITE)


for i, (a, b, c) in enumerate((("#12305e", "#25b3dc", "sterren"), ("#5a1a7a", "#ee4a94", "circus"), ("#0f5a3c", "#ffc91f", "draak"))):
    @item("v_poster%d" % i, 300, 440)
    def _(im, d, w, h, a=a, b=b, c=c):
        grad(im, a, b)
        d = ImageDraw.Draw(im)
        if c == "sterren":
            for k in range(22):
                x, y, r = (k * 37 % 100) / 100 * w, (k * 61 % 70) / 100 * h, w * (.012 + .012 * (k % 3))
                d.ellipse([x - r, y - r, x + r, y + r], fill="#fff6c8")
            d.ellipse([w * .25, h * .30, w * .75, h * .30 + w * .5], fill="#ffe9a0")
            d.polygon([(w * .46, h * .62), (w * .54, h * .62), (w * .58, h * .30), (w * .5, h * .16), (w * .42, h * .30)], fill=RED)
        elif c == "circus":
            d.polygon([(w * .1, h * .62), (w * .5, h * .22), (w * .9, h * .62)], fill=WHITE)
            for k in range(0, 8, 2):
                d.polygon([(w * .5, h * .22), (w * (.1 + .1 * k), h * .62), (w * (.2 + .1 * k), h * .62)], fill=RED)
            d.ellipse([w * .38, h * .62, w * .62, h * .62 + w * .24], fill=YEL)
        else:
            d.ellipse([w * .22, h * .30, w * .72, h * .66], fill="#57c26a")
            d.ellipse([w * .52, h * .16, w * .88, h * .38], fill="#57c26a")
            for k in range(5):
                d.polygon([(w * (.24 + .08 * k), h * .33), (w * (.28 + .08 * k), h * .22), (w * (.32 + .08 * k), h * .33)], fill=ORANGE)
            d.ellipse([w * .72, h * .21, w * .78, h * .25], fill=WHITE)
            d.ellipse([w * .745, h * .225, w * .77, h * .245], fill="#102010")
        d.rectangle([0, h * .80, w, h], fill="#101820")
        words(d, {"sterren": "NAAR DE MAAN", "circus": "ZEECIRCUS", "draak": "DRAAKJE DAAN"}[c], w / 2, h * .90, h * .07, WHITE, SLIM, room=w * .9)


@item("v_dek", 1280, 420)
def _(im, d, w, h):
    """The ship with pictures of where everything is."""
    grad(im, "#dff3fb", "#b8e2f2")
    d = ImageDraw.Draw(im)
    d.rectangle([0, h * .80, w, h], fill="#2a9ac6")
    d.polygon([(.03 * w, .60 * h), (.97 * w, .60 * h), (.97 * w, .84 * h), (.09 * w, .84 * h)], fill=WHITE)
    d.polygon([(.055 * w, .72 * h), (.97 * w, .72 * h), (.97 * w, .84 * h), (.09 * w, .84 * h)], fill="#8fc6dd")
    d.rectangle([.13 * w, .42 * h, .92 * w, .60 * h], fill="#f7fafb")
    for k in range(48):
        for j in range(3):
            d.rectangle([(.15 + .0158 * k) * w, (.44 + .053 * j) * h, (.158 + .0158 * k) * w, (.475 + .053 * j) * h], fill="#4a7fa5")
    d.pieslice([.13 * w, .24 * h, .28 * w, .62 * h], 180, 360, fill="#8ed3ee", outline=WHITE, width=5)
    for n, x, y in (("heli", .065, .46), ("brug", .155, .31), ("zwemmen", .30, .27), ("park", .44, .27), ("lift", .515, .27), ("duiken", .585, .27), ("glijbaan", .66, .18), ("sport", .76, .27),
                    ("muziek", .90, .31), ("draaimolen", .46, .70), ("ijs", .53, .70), ("kade", .38, .70)):
        s = int(h * .20)
        f, b = PICS[n]
        t = Image.new("RGB", (s, s), b)
        f(ImageDraw.Draw(t), s, lambda *p, s=s: [(a * s, c * s) for a, c in p])
        m = Image.new("L", (s, s), 0)
        ImageDraw.Draw(m).rounded_rectangle([0, 0, s - 1, s - 1], s // 6, fill=255)
        im.paste(t, (int(x * w - s / 2), int(y * h - s / 2)), m)


@item("v_lucht", 1400, 512)
def _(im, d, w, h):
    """Evening sky for the ceiling of the promenade."""
    grad(im, "#3b6fd0", "#ff9fb0")
    d = ImageDraw.Draw(im)
    import random
    r = random.Random(4)
    for k in range(70):
        x, y, s = r.uniform(-.05, 1.0) * w, r.uniform(.05, .95) * h, r.uniform(.03, .10) * w
        for j in range(6):
            a, b = x + r.uniform(-1, 1) * s, y + r.uniform(-.25, .25) * s
            t = s * r.uniform(.25, .5)
            d.ellipse([a - t, b - t * .5, a + t, b + t * .5], fill=("#ffe3d6", "#ffd0cf", "#f7c6e0")[k % 3])
    im.paste(im.filter(ImageFilter.GaussianBlur(22)))


# What came later lies below the rest, so that everything else stays where it is and no model has to be made again.
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
import rontgen
LATER = {n for n, _ in rontgen.ALL}
for n, f in rontgen.ALL:
    big = Image.new("RGB", (640 * S, 480 * S)); f(big); items.append((n, big.resize((640, 480), Image.LANCZOS)))


def pack():
    sheet = Image.new("RGB", (W, H), "#808890")
    where, x, y, row = {}, 0, 0, 0
    for name, im in sorted(items, key=lambda t: (t[0] in LATER, -t[1].size[1], -t[1].size[0])):
        w, h = im.size
        if x + w + 8 > W:
            x, y = 0, y + row + 8
            row = 0
        assert y + h <= H, "the sheet is full: " + name
        # a margin of its own edge, so that small mip levels do not mix the neighbours
        sheet.paste(im.resize((w + 8, h + 8)), (x, y))
        sheet.paste(im, (x + 4, y + 4))
        where[name] = [(x + 5) / W, 1 - (y + h + 3) / H, (x + w + 3) / W, 1 - (y + 5) / H, w / h]
        x += w + 8
        row = max(row, h)
    print("SIGNS", len(items), "used to row", y + row)
    sheet.save(ROOT / "Art/Ship/textures/T_ShipSign_D.png")
    (ROOT / "Art/Ship/signs.json").write_text(json.dumps(where, indent=0))


pack()
