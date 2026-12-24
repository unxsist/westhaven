"""What the scanner of the suitcases shows (signs.py puts these on the sheet of signs): he himself as a grinning skeleton, two of them who give each other a high five,
his dog, and what people take along on a cruise: a duck, a dinosaur, a teddy bear, an octopus with a hat. Drawn in light on dark blue, like a real one."""
import math
from PIL import Image, ImageDraw, ImageFilter

PI = math.pi
SOFT, BONE, HOT, BACK = (40, 120, 170), (214, 248, 255), (120, 220, 255), "#06182c"


class Ray:
    """Draws in units of the height of the picture: x to the right from the middle, y up from the floor. Soft: the body round the bones."""

    def __init__(self, im):
        self.im, (self.w, self.h) = im, im.size
        self.soft, self.bone = Image.new("L", im.size, 0), Image.new("L", im.size, 0)
        self.s, self.b = ImageDraw.Draw(self.soft), ImageDraw.Draw(self.bone)

    def p(self, x, y):
        return self.w / 2 + x * self.h, self.h * (1 - y)

    def line(self, d, pts, r, fill=255):
        q = [self.p(*a) for a in pts]
        d.line(q, fill=fill, width=max(1, int(2 * r * self.h)), joint="curve")
        for a in q:
            k = r * self.h
            d.ellipse([a[0] - k, a[1] - k, a[0] + k, a[1] + k], fill=fill)

    def ball(self, d, x, y, rx, ry=None, fill=255):
        a, b = self.p(x, y)
        ry = rx if ry is None else ry
        d.ellipse([a - rx * self.h, b - ry * self.h, a + rx * self.h, b + ry * self.h], fill=fill)

    def poly(self, d, pts, fill=255):
        d.polygon([self.p(*a) for a in pts], fill=fill)

    def limb(self, a, b, r=.014, flesh=.045):
        """A bone with knobs, and flesh round it."""
        self.line(self.s, [a, b], flesh, 150)
        self.line(self.b, [a, b], r)
        dx, dy = b[0] - a[0], b[1] - a[1]
        l = math.hypot(dx, dy) or 1
        for (x, y) in (a, b):
            for s in (-1, 1):
                self.ball(self.b, x - dy / l * r * .8 * s, y + dx / l * r * .8 * s, r * 1.15)

    def done(self):
        w, h = self.im.size
        self.im.paste(BACK, (0, 0, w, h))
        d = ImageDraw.Draw(self.im)
        for i in range(1, 12):                               # the faint grid of the machine
            d.line([(w * i / 12, 0), (w * i / 12, h)], fill="#0b2743", width=2)
        for i in range(1, 9):
            d.line([(0, h * i / 9), (w, h * i / 9)], fill="#0b2743", width=2)
        glow = self.bone.filter(ImageFilter.GaussianBlur(h * .02)).point(lambda v: min(255, int(v * .9)))
        self.im.paste(SOFT, (0, 0), self.soft.filter(ImageFilter.GaussianBlur(h * .008)).point(lambda v: int(v * .75)))
        self.im.paste(HOT, (0, 0), glow.point(lambda v: int(v * .7)))
        self.im.paste(BONE, (0, 0), self.bone.filter(ImageFilter.GaussianBlur(h * .0015)))


def skull(r, x, y, k=1., look=0.):
    r.ball(r.s, x, y, .135 * k, .15 * k, 150)
    r.ball(r.b, x, y + .02 * k, .105 * k, .10 * k)
    r.poly(r.b, [(x - .07 * k, y - .03 * k), (x + .07 * k, y - .03 * k), (x + .06 * k, y - .115 * k), (x - .06 * k, y - .115 * k)])
    for s in (-1, 1):
        r.ball(r.b, x + s * .043 * k + look * .01, y + .012 * k, .032 * k, .036 * k, 0)
        r.ball(r.b, x + s * .043 * k + look * .022, y + .018 * k, .011 * k, None, 255)
    r.poly(r.b, [(x, y - .02 * k), (x - .014 * k, y - .045 * k), (x + .014 * k, y - .045 * k)], 0)
    r.line(r.b, [(x + .062 * k * math.sin(a), y - .058 * k - .026 * k * math.cos(a)) for a in [(-1.1 + 2.2 * i / 10) for i in range(11)]], .013 * k, 0)
    for i in range(-2, 3):
        r.line(r.b, [(x + i * .021 * k, y - .070 * k), (x + i * .021 * k, y - .094 * k)], .0022 * k, 255)


def child(r, x, y, k=1., arms=((-.16, .02), (.17, .20)), turn=1, legs=((-.07, 0), (.07, 0))):
    """Stands with its feet on y. arms: where the hands are, from the shoulders."""
    hip, chest, head = y + .30 * k, y + .50 * k, y + .69 * k
    r.poly(r.s, [(x - .10 * k, hip - .02 * k), (x + .10 * k, hip - .02 * k), (x + .13 * k, chest + .05 * k), (x - .13 * k, chest + .05 * k)], 150)
    for i in range(7):
        r.ball(r.b, x, hip + .02 * k + i * .038 * k, .016 * k, .013 * k)
    for i in range(4):                                       # ribs
        yy, ww = chest + .03 * k - i * .042 * k, (.098 - .010 * i) * k
        for s in (-1, 1):
            r.line(r.b, [(x, yy + .010 * k), (x + s * ww * .7, yy + .012 * k), (x + s * ww, yy - .016 * k), (x + s * ww * .55, yy - .032 * k)], .0068 * k)
    r.line(r.b, [(x - .11 * k, chest + .062 * k), (x + .11 * k, chest + .062 * k)], .009 * k)
    r.ball(r.b, x - .038 * k, hip, .040 * k, .034 * k); r.ball(r.b, x + .038 * k, hip, .040 * k, .034 * k)
    r.ball(r.b, x - .040 * k, hip, .017 * k, None, 0); r.ball(r.b, x + .040 * k, hip, .017 * k, None, 0)
    for (dx, dy), s in zip(legs, (-1, 1)):
        a, c = (x + s * .05 * k, hip - .02 * k), (x + dx * k * 1.2, y + dy * k + .03 * k)
        m = ((a[0] + c[0]) / 2 + s * .018 * k, (a[1] + c[1]) / 2 + .01 * k)
        r.limb(a, m, .012 * k, .042 * k); r.limb(m, c, .010 * k, .034 * k)
        r.line(r.b, [c, (c[0] + s * .05 * k, y + dy * k + .014 * k)], .012 * k)
    for (dx, dy), s in zip(arms, (-1, 1)):
        a = (x + s * .115 * k, chest + .055 * k)
        c = (a[0] + dx * k, a[1] + dy * k)
        m = ((a[0] + c[0]) / 2 + s * .03 * k, (a[1] + c[1]) / 2 - .035 * k)
        r.limb(a, m, .010 * k, .034 * k); r.limb(m, c, .008 * k, .028 * k)
        b = math.atan2(c[1] - m[1], c[0] - m[0])
        for f in range(-2, 3):
            r.line(r.b, [c, (c[0] + .058 * k * math.cos(b + f * .34), c[1] + .058 * k * math.sin(b + f * .34))], .0052 * k)
    skull(r, x, head + .02 * k, k, turn)


def case(r, x=0., w=1.0, h=.62, y=.10):
    """The suitcase itself: only its edge, handle, wheels and zip."""
    for k, f in ((0, 255), (.022, 0)):
        a, b = r.p(x - w / 2 + k, y + h - k), r.p(x + w / 2 - k, y + k)
        r.b.rounded_rectangle([a[0], a[1], b[0], b[1]], (.07 - k * .8) * r.h, fill=f)
    a, b = r.p(x - w / 2, y + h), r.p(x + w / 2, y)
    r.s.rounded_rectangle([a[0], a[1], b[0], b[1]], .07 * r.h, fill=70)
    r.line(r.b, [(x - .13, y + h), (x - .13, y + h + .07), (x + .13, y + h + .07), (x + .13, y + h)], .012)
    for s in (-1, 1):
        r.ball(r.b, x + s * w * .38, y - .03, .036); r.ball(r.b, x + s * w * .38, y - .03, .014, None, 0)
    for i in range(int(w / .035)):
        r.line(r.b, [(x - w / 2 + .05 + i * .035, y + .052), (x - w / 2 + .062 + i * .035, y + .052)], .003, 130)


def me(im):
    r = Ray(im); child(r, 0, .06, 1.08, ((-.15, -.16), (.17, .20)))
    r.line(r.b, [(.40, .82), (.44, .90)], .008); r.line(r.b, [(.46, .74), (.55, .78)], .008); r.line(r.b, [(.47, .64), (.56, .63)], .008)
    r.done()


def two(im):
    r = Ray(im); child(r, -.30, .06, .96, ((-.15, -.10), (.145, .235)), 1); child(r, .30, .06, .96, ((-.145, .235), (.15, -.10)), -1)
    for a in (-.9, -.45, 0, .45, .9):
        r.line(r.b, [(math.sin(a) * .11, .87 + math.cos(a) * .05), (math.sin(a) * .16, .87 + math.cos(a) * .09)], .007)
    r.done()


def dog(im):
    r = Ray(im)
    back = [(-.36, .52), (-.22, .56), (-.05, .55), (.12, .56), (.24, .60)]
    r.line(r.s, back, .13, 150); r.line(r.b, back, .013)
    for i in range(6):
        x = -.02 + i * .038
        r.line(r.b, [(x, .56), (x + .03, .48), (x + .005, .40)], .0065)
    for i in range(12):
        r.ball(r.b, -.36 + i * .054, .52 + .05 * math.sin(i * .30), .015)
    r.line(r.b, [(-.36, .52), (-.46, .60), (-.52, .72), (-.50, .80)], .010); r.line(r.s, [(-.36, .52), (-.46, .60), (-.52, .72)], .03, 150)
    for x, s in ((-.33, -1), (-.27, 1), (.13, -1), (.20, 1)):
        r.limb((x, .48), (x - .02 + s * .015, .30), .012, .036); r.limb((x - .02 + s * .015, .30), (x + s * .02, .12), .010, .028); r.line(r.b, [(x + s * .02, .11), (x + s * .02 + .05, .11)], .012)
    r.line(r.s, [(.24, .60), (.33, .70)], .06, 150); r.line(r.b, [(.24, .60), (.33, .70)], .014)
    r.ball(r.s, .40, .74, .13, .11, 150); r.ball(r.b, .38, .76, .085, .075); r.poly(r.b, [(.42, .80), (.57, .73), (.56, .68), (.40, .68)]); r.ball(r.b, .40, .775, .022, None, 0); r.ball(r.b, .405, .778, .008)
    r.line(r.b, [(.44, .665), (.55, .655)], .010); r.ball(r.b, .565, .735, .020)
    r.line(r.s, [(.33, .82), (.28, .70)], .035, 190)
    r.line(r.b, [(-.02, .88), (.12, .88)], .014)              # the bone he dreams of
    for x in (-.02, .12):
        for s in (-1, 1):
            r.ball(r.b, x, .88 + s * .018, .020)
    r.done()


def duck(im):
    r = Ray(im); case(r, 0, 1.06, .64)
    r.ball(r.s, -.24, .32, .16, .11, 255); r.ball(r.s, -.12, .47, .09, None, 255); r.poly(r.s, [(-.38, .36), (-.44, .46), (-.32, .40)], 255); r.poly(r.b, [(-.05, .49), (.04, .46), (-.05, .43)]); r.ball(r.b, -.10, .50, .016)
    r.line(r.b, [(-.34, .30), (-.24, .24), (-.14, .30)], .006)
    r.line(r.b, [(.12, .22), (.12, .56)], .012); r.poly(r.b, [(.10, .56), (.10, .66), (.16, .66), (.16, .56)]);                 # tooth brush
    for i in range(5):
        r.line(r.b, [(.165, .575 + i * .018), (.20, .575 + i * .018)], .004)
    for x in (.27, .37):                                    # socks
        r.line(r.s, [(x, .60), (x, .36), (x + .08, .30)], .034, 220); r.line(r.b, [(x - .034, .60), (x + .034, .60)], .007); r.line(r.b, [(x - .034, .55), (x + .034, .55)], .004)
    r.done()


def dino(im):
    r = Ray(im); case(r, 0, 1.10, .74, .08)
    spine = [(-.46, .30), (-.36, .24), (-.22, .30), (-.08, .42), (.06, .52), (.16, .62)]
    r.line(r.s, spine, .075, 200); r.line(r.b, spine, .012)
    for a, b in zip(spine, spine[1:]):
        for t in (0, .33, .66):
            r.ball(r.b, a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, .019)
    for i in range(5):
        x, y = -.12 + i * .045, .40 + i * .037
        r.line(r.b, [(x, y), (x + .055, y - .05), (x + .035, y - .115)], .007)
    r.ball(r.s, .30, .66, .17, .12, 200)
    r.poly(r.b, [(.15, .74), (.24, .78), (.44, .72), (.47, .64), (.17, .63)]); r.ball(r.b, .25, .71, .030, None, 0); r.ball(r.b, .257, .715, .011); r.ball(r.b, .41, .69, .012, None, 0)
    r.poly(r.b, [(.17, .585), (.44, .565), (.42, .535), (.19, .545)])
    for i in range(7):
        r.poly(r.b, [(.20 + i * .037, .632), (.232 + i * .037, .632), (.216 + i * .037, .597)])
    for s in (0, .07):
        r.limb((-.14 + s, .34), (-.05 + s, .23), .015, .05); r.limb((-.05 + s, .23), (-.12 + s, .15), .012, .035); r.line(r.b, [(-.12 + s, .14), (-.03 + s, .13)], .013)
    r.limb((.08, .47), (.15, .42), .008, .02); r.line(r.b, [(.15, .42), (.18, .44)], .006); r.line(r.b, [(.15, .42), (.18, .40)], .006)
    r.done()


def teddy(im):
    r = Ray(im); case(r, 0, 1.06, .64)
    x = -.26
    r.ball(r.s, x, .29, .11, .12, 230); r.ball(r.s, x, .47, .10, None, 230)
    for s in (-1, 1):
        r.ball(r.s, x + s * .078, .555, .040, None, 230); r.ball(r.s, x + s * .12, .31, .052, None, 230); r.ball(r.s, x + s * .08, .18, .052, None, 230); r.ball(r.b, x + s * .035, .49, .014)
    r.ball(r.b, x, .455, .016); r.line(r.b, [(x - .025, .43), (x, .42), (x + .025, .43)], .005); r.poly(r.b, [(x, .28), (x - .038, .325), (x - .02, .345), (x, .33), (x + .02, .345), (x + .038, .325)])
    a = [(-.01 + .155 * math.sin(t), .27 + .155 * math.cos(t)) for t in [2.0 + i * .16 for i in range(12)]]      # a banana
    r.line(r.s, [(p[0] + .10, p[1] + .10) for p in a], .032, 240); r.line(r.b, [(p[0] + .10, p[1] + .10) for p in a], .004)
    r.ball(r.b, .31, .38, .135); r.ball(r.b, .31, .38, .122, None, 0); r.ball(r.s, .31, .38, .13, None, 200)      # a football
    for i in range(5):
        b = i * 2 * PI / 5 + PI / 2
        r.line(r.b, [(.31 + .045 * math.cos(b), .38 + .045 * math.sin(b)), (.31 + .125 * math.cos(b), .38 + .125 * math.sin(b))], .005)
    r.poly(r.b, [(.31 + .045 * math.cos(i * 2 * PI / 5 + PI / 2), .38 + .045 * math.sin(i * 2 * PI / 5 + PI / 2)) for i in range(5)])
    r.done()


def octopus(im):
    r = Ray(im); case(r, 0, 1.06, .74, .08)
    r.ball(r.s, 0, .50, .17, .16, 235)
    for i in range(8):
        x = -.15 + i * .043
        s = -1 if i < 4 else 1
        pts = [(x + s * .05 * (abs(i - 3.5) / 3.5) * t * 2.6 + .018 * math.sin(t * 7 + i), .40 - .24 * t + (.10 * t * t if i in (0, 7) else 0)) for t in [k / 8 for k in range(9)]]
        r.line(r.s, pts, .023, 235)
        for q in pts[2::2]:
            r.ball(r.b, q[0], q[1], .008)
    for s in (-1, 1):
        r.ball(r.b, s * .06, .50, .038); r.ball(r.b, s * .06 + .01, .505, .020, None, 0)
    r.line(r.b, [(-.05, .43), (0, .415), (.05, .43)], .007)
    r.poly(r.b, [(-.10, .64), (.10, .64), (.085, .80), (-.085, .80)]); r.poly(r.b, [(-.085, .665), (.085, .665), (.082, .69), (-.082, .69)], 0); r.line(r.b, [(-.16, .64), (.16, .64)], .012)      # a top hat
    r.done()


ALL = [("v_rontgen0", me), ("v_rontgen1", two), ("v_rontgen2", duck), ("v_rontgen3", dino), ("v_rontgen4", teddy), ("v_rontgen5", octopus), ("v_rontgen6", dog)]

if __name__ == "__main__":
    s = Image.new("RGB", (640 * 4, 480 * 2))
    for i, (n, f) in enumerate(ALL):
        im = Image.new("RGB", (1280, 960)); f(im); s.paste(im.resize((640, 480), Image.LANCZOS), (640 * (i % 4), 480 * (i // 4)))
    s.save("tmp/rontgen.png")
