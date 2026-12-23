"""Our own paintwork over the adverts, company names and number plates of converted vehicles.
Run after convert.py, any number of times:  python3 Tools/Mods/livery.py [Id ...]
Each entry paints in fractions of the picture, so another size of the same picture works too. Needs Pillow."""
import json, math, sys
import numpy as np
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ART = Path(__file__).resolve().parents[2] / "Art" / "Mods"
FONT = next((p for p in ("/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
                         "/usr/share/fonts/noto/NotoSans-Bold.ttf") if Path(p).exists()), None)
NAVY, SUN, SEA, FOAM, SAND = (16, 34, 74), (255, 205, 40), (24, 138, 198), (232, 246, 250), (244, 222, 168)


def words(size):
    return ImageFont.truetype(FONT, max(6, int(size))) if FONT else ImageFont.load_default()


def fit(draw, box, text, fill, share=.8):
    """The text as large as the box allows, in the middle."""
    x0, y0, x1, y1 = box
    size = (y1 - y0) * share
    while size > 6:
        l, t, r, b = draw.textbbox((0, 0), text, font=words(size))
        if r - l <= (x1 - x0) * .94 and b - t <= (y1 - y0) * share:
            break
        size *= .93
    draw.text(((x0 + x1 - (r - l)) / 2 - l, (y0 + y1 - (b - t)) / 2 - t), text, font=words(size), fill=fill)


def beach(size, text):
    """A long banner: a low sun with rays over three rows of waves, and the name of the town."""
    w, h = size
    im = Image.new("RGB", (w * 2, h * 2), NAVY)
    d = ImageDraw.Draw(im)
    W, H = im.size
    cx, cy, r = H * 1.05, H * .66, H * .36
    for k in range(9):
        a = math.pi + math.pi * k / 8
        d.line([(cx + math.cos(a) * r * 1.2, cy + math.sin(a) * r * 1.2), (cx + math.cos(a) * r * 1.62, cy + math.sin(a) * r * 1.62)], fill=SUN, width=max(2, H // 22))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=SUN)
    for row, tone in enumerate((SEA, (52, 170, 218), FOAM)):
        y, step = H * (.70 + .12 * row), H * .42
        d.polygon([(0, H)] + [(x, y + math.sin(x / step * math.tau / 2 + row * 1.9) * H * .05) for x in range(0, W + 8, 8)] + [(W, H)], fill=tone)
    fit(d, (H * 2.1, H * .06, W - H * .3, H * .70), text, FOAM, .84)
    return im.resize((w, h), Image.LANCZOS)


def badge(size):
    """A round badge: the sun going down in the sea."""
    im = Image.new("RGBA", (size * 4, size * 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    s = size * 4
    d.ellipse([0, 0, s - 1, s - 1], fill=FOAM); d.ellipse([s * .08, s * .08, s * .92, s * .92], fill=NAVY)
    d.ellipse([s * .28, s * .24, s * .72, s * .68], fill=SUN)
    d.chord([s * .08, s * .08, s * .92, s * .92], 14, 166, fill=SEA)
    return im.resize((size, size), Image.LANCZOS)


def plate(draw, box, text):
    x0, y0, x1, y1 = box
    draw.rectangle(box, fill=(246, 184, 10)); draw.rectangle([x0, y0, x0 + (x1 - x0) * .09, y1], fill=(20, 60, 160))
    fit(draw, (x0 + (x1 - x0) * .10, y0, x1, y1), text, (16, 16, 18), .72)


def area(im, box):
    return tuple(int(v * s) for v, s in zip(box, im.size * 2))


def borismaster(folder):
    f = folder / "car_sign_1.png"; im = fresh(folder, f.name); d = ImageDraw.Draw(im)
    red = im.getpixel(area(im, (.10, .27, 0, 0))[:2])
    for box in ((.665, .085, .775, .162), (.015, .392, .125, .465), (.605, .550, .0, .0)):
        if box[2] > box[0]: d.rectangle(area(im, box), fill=red)
    for box, text in (((.133, .092, .667, .145), "WESTHAVEN"), ((.270, .403, .668, .460), "NAAR HET STRAND")):
        x0, y0, x1, y1 = area(im, box); im.paste(beach((x1 - x0, y1 - y0), text), (x0, y0))
    for x, y in ((.270, .267), (.453, .577)):
        s = int(im.width * .056); mark = badge(s); at = area(im, (x, y, 0, 0)); at = (at[0] - s // 2, at[1] - s // 2)
        d.rectangle([at[0] - 2, at[1] - 2, at[0] + s + 2, at[1] + s + 2], fill=red); im.paste(mark, at, mark)
    x0, y0, x1, y1 = area(im, (.822, .068, .962, .180)); d.rectangle([x0, y0, x1, y1], fill=(255, 255, 255))
    top = Image.new("RGB", (x1 - x0, y1 - y0), (255, 255, 255)); fit(ImageDraw.Draw(top), (0, 0, x1 - x0, y1 - y0), "ZON 7", NAVY, .6); im.paste(top.rotate(180), (x0, y0))
    im.save(f); tintable(folder, f.name, red, "#C8102E", 40., 90.)
    f = folder / "busplate.png"; im = Image.open(f).convert("RGB"); d = ImageDraw.Draw(im); half = int(im.height * .57)
    plate(d, (0, 0, im.width, half), "ZON-7-ZEE"); plate(d, (0, half, im.width, im.height), "ZON-7-ZEE"); im.save(f)
    f = folder / "buslights.png"; im = Image.open(f).convert("RGB"); d = ImageDraw.Draw(im)
    d.rectangle(area(im, (.0, .36, 1., .85)), fill=(0, 0, 0))
    fit(d, area(im, (.12, .38, .88, .56)), "VOLGENDE HALTE: STRAND", (255, 150, 20), .5)
    fit(d, area(im, (.05, .65, .97, .80)), "Strand      7", (255, 190, 60), .9)
    plate(d, area(im, (.02, .92, .355, .992)), "ZON-7-ZEE"); im.save(f)


def star(draw, cx, cy, r, fill=SUN, edge=NAVY):
    """The star of Westhaven, with a dark edge."""
    def points(k):
        return [(cx + math.sin(i * math.pi / 5) * r * k * (1 if i % 2 == 0 else .46), cy - math.cos(i * math.pi / 5) * r * k * (1 if i % 2 == 0 else .46)) for i in range(10)]
    draw.polygon(points(1.28), fill=edge); draw.polygon(points(1.), fill=fill)


def tintable(folder, name, base, paint, near=60., far=130., region=(0., 0., 1., 1.)):
    """Everything in the colour `base` becomes the paint he picks in the garage; what was painted on it stays.
    Alpha says which is which, and the manifest tells the importer to look at it."""
    f = folder / name
    rgb = np.asarray(Image.open(f).convert("RGB"), float)
    base = np.asarray(base, float)
    gap = np.sqrt(((rgb - base) ** 2).sum(2))
    share = np.clip((far - gap) / (far - near), 0., 1.)
    x0, y0, x1, y1 = (int(v * k) for v, k in zip(region, (rgb.shape[1], rgb.shape[0]) * 2))
    inside = np.zeros_like(share); inside[y0:y1, x0:x1] = 1.; share = share * inside
    shade = np.clip(rgb.sum(2) / base.sum(), 0., 1.)[..., None] * 255.
    out = rgb * (1 - share[..., None]) + shade * share[..., None]
    Image.fromarray(np.dstack([out, share * 255.]).round().astype(np.uint8), "RGBA").save(f)
    m = json.loads((folder / "manifest.json").read_text(encoding="utf8"))
    for spec in m["materials"]:
        if spec.get("texture") == name and spec["kind"] in ("textured", "paint"):
            spec["kind"], spec["tint_mask"] = "paint", True
    m["default_paint"] = paint
    (folder / "manifest.json").write_text(json.dumps(m, indent=1) + "\n", encoding="utf8")


def fresh(folder, name):
    """The picture as it was converted, whatever was painted since."""
    keep = folder / "origineel" / name
    if not keep.exists():
        keep.parent.mkdir(exist_ok=True); Image.open(folder / name).save(keep)
    return Image.open(keep).convert("RGB")


def yellowcab(folder):
    f = folder / "cvpi_sign_1.png"; im = fresh(folder, f.name); d = ImageDraw.Draw(im)
    yellow = im.getpixel(area(im, (.30, .30, 0, 0))[:2])
    for box in ((.37, .02, .62, .09), (.37, .35, .66, .49), (.05, .58, .78, .69), (.23, .82, .94, .93)):
        d.rectangle(area(im, box), fill=yellow)
    # Both sides: a row of blocks, the word and a star.
    for y, name, mark, blocks in ((.640, (.33, .47), .565, (.10, .74)), (.880, (.53, .67), .425, (.26, .90))):
        w = im.width; step = w * .016
        x = w * blocks[0]
        while x < w * blocks[1]:
            for k in range(2):
                top = im.height * (y + .034) + k * step
                d.rectangle([x + (step if k else 0), top, x + (2 * step if k else step), top + step], fill=NAVY)
            x += step * 2
        fit(d, area(im, (name[0], y - .035, name[1], y + .030)), "TAXI", NAVY, .95)
        star(d, w * mark, im.height * (y - .003), w * .021, FOAM)
    fit(d, area(im, (.41, .44, .61, .48)), "WESTHAVEN", NAVY, .9)
    for x in (.700, .846): plate(d, area(im, (x, .392, x + .126, .454)), "TA-X1-NL")
    im.save(f); tintable(folder, f.name, yellow, "#F9B020", 12., 30.)


def bell407(folder):
    im = fresh(folder, "fuselage_t.png"); d = ImageDraw.Draw(im); blue = (34, 154, 206); blue = im.getpixel(area(im, (.40, .20, 0, 0))[:2])
    for x, y, badge_x, badge_y in ((.075, .130, .588, .275), (.655, .515, .388, .655)):
        d.rectangle(area(im, (x, y, x + .252, y + .122)), fill=blue)
        fit(d, area(im, (x, y + .01, x + .252, y + .10)), "WESTHAVEN", FOAM, .9)
        star(d, im.width * badge_x, im.height * badge_y, im.width * .034, SUN, NAVY)
    im.save(folder / "fuselage_t.png"); tintable(folder, "fuselage_t.png", blue, "#E82118")
    fresh(folder, "fuselage_tail_t.png").save(folder / "fuselage_tail_t.png"); tintable(folder, "fuselage_tail_t.png", blue, "#E82118")


def luchtballon(folder):
    f = folder / "balloon_sign_1.png"; im = fresh(folder, f.name); w, h = im.size; d = ImageDraw.Draw(im)
    # The canvas runs round the balloon from left to right, the mouth at the bottom of the picture.
    top, gores, tones = int(h * .30), 24, ((232, 33, 24), SUN, (232, 33, 24), (250, 250, 246))
    for k in range(gores): d.rectangle([w * k / gores, top, w * (k + 1) / gores, h], fill=tones[k % 4])
    d.rectangle([0, h * .60, w, h * .78], fill=NAVY)
    d.rectangle([0, h * .595, w, h * .605], fill=FOAM); d.rectangle([0, h * .775, w, h * .785], fill=FOAM)
    for k in range(8): star(d, w * (k + .5) / 8, h * .69, h * .062, SUN, FOAM)
    im.save(f)


def erase(im, box, whole=False):
    """Lettering out of the paint: yellow and white pixels (or all of them) become the colour around them."""
    x0, y0, x1, y1 = area(im, box)
    part = np.asarray(im.crop((x0, y0, x1, y1)), float)
    plain = part[..., 2] > part[..., 0] * 1.25                 # the blue of the jet
    tone = np.median(part[plain], axis=0) if plain.any() else np.median(part.reshape(-1, 3), axis=0)
    soft = np.ones(plain.shape) if whole else np.clip((part[..., 0] - tone[0] - 6.) / 22., 0., 1.)
    out = part * (1 - soft[..., None]) + tone * soft[..., None]
    im.paste(Image.fromarray(out.round().astype(np.uint8)), (x0, y0))


def hornet(folder):
    im = fresh(folder, "hornet_sign_1.png")
    for box in ((.108, .030, .130, .072), (.108, .348, .130, .388)): erase(im, box, True)
    for box in ((.155, .028, .212, .068), (.155, .356, .212, .392), (.303, .026, .360, .062), (.303, .360, .360, .396),
                (.415, .028, .446, .056), (.415, .366, .446, .392), (.620, .018, .686, .262), (.620, .520, .686, .762)): erase(im, box)
    d = ImageDraw.Draw(im); w, h = im.size
    for y, turn in ((.047, True), (.374, False)):
        x0, y0, x1, y1 = area(im, (.140, y - .022, .216, y + .022))
        patch = im.crop((x0, y0, x1, y1)); patch = patch.rotate(180) if turn else patch
        fit(ImageDraw.Draw(patch), (0, 0, x1 - x0, y1 - y0), "WESTHAVEN", SUN, .9)
        im.paste(patch.rotate(180) if turn else patch, (x0, y0))
        star(d, w * .119, h * y, h * .022, SUN, FOAM)
        star(d, w * .331, h * y, h * .024, SUN, FOAM)
    for y in (.150, .640): star(d, w * .655, h * y, h * .062, SUN, FOAM)
    im.save(folder / "hornet_sign_1.png"); tintable(folder, "hornet_sign_1.png", (36, 66, 122), "#24427A", 44., 92., (0., 0., .75, 1.))


def sprinter(folder):
    im = fresh(folder, "car_sign_1.png"); d = ImageDraw.Draw(im); cream = im.getpixel(area(im, (.5, .5, 0, 0))[:2])
    for y in (.008, .098): plate(d, area(im, (.048, y, .436, y + .082)), "BE-ZORG-1")
    im.save(folder / "car_sign_1.png"); tintable(folder, "car_sign_1.png", cream, "#E7E6DC", 24., 60.)


def crossmotor(folder):
    im = fresh(folder, "diffuse.png"); d = ImageDraw.Draw(im); w, h = im.size
    at = lambda x, y: im.getpixel((int(x * w), int(y * h)))
    grey, seat, arm = at(.07, .60), at(.125, .58), at(.60, .435)
    for box in ((0., 0., .236, .400), (.325, .02, .362, .112), (.396, .015, .416, .052), (.326, .770, .348, .812), (.370, .785, .407, .882),
                (.036, .440, .064, .478), (.232, .585, .318, .800), (.247, .800, .300, .868)): d.rectangle(area(im, box), fill=grey)
    for box in ((.106, .665, .1395, .862), (.179, .665, .212, .862)): d.rectangle(area(im, box), fill=seat)
    for box in ((.254, .215, .291, .430), (.309, .215, .346, .415)): d.rectangle(area(im, box), fill=(22, 22, 24))
    for box in ((.572, .452, .684, .499), (.772, .452, .874, .499)): d.rectangle(area(im, box), fill=arm)
    # Our own drawing: a dark flash with a yellow edge and the star of the town.
    for side in (1, -1):
        x = lambda v: w * (.1175 + side * v)
        d.polygon([(x(.118), h * .02), (x(.060), h * .02), (x(.018), h * .30), (x(.045), h * .34)], fill=NAVY)
        d.polygon([(x(.060), h * .02), (x(.050), h * .02), (x(.012), h * .29), (x(.018), h * .30)], fill=SUN)
        star(d, x(.072), h * .145, h * .062, SUN, FOAM)
    star(d, w * .275, h * .68, h * .055, SUN, NAVY)
    for x, y in ((.343, .065), (.388, .833)): star(d, w * x, h * y, h * .036, SUN, NAVY)
    im.save(folder / "diffuse.png"); tintable(folder, "diffuse.png", grey, "#1E88FF", 26., 60., (0., 0., .545, 1.))
    im = fresh(folder, "hitter.png"); d = ImageDraw.Draw(im); red = im.getpixel(area(im, (.50, .30, 0, 0))[:2])
    for box in ((.585, .085, .885, .172), (.13, .678, .43, .778)): d.rectangle(area(im, box), fill=red)
    im.save(folder / "hitter.png"); tintable(folder, "hitter.png", red, "#1E88FF", 50., 110.)
    im = fresh(folder, "handlehit.png"); ImageDraw.Draw(im).rectangle(area(im, (.14, .03, .88, .63)), fill=(26, 26, 28)); im.save(folder / "handlehit.png")
    im = fresh(folder, "mask.png"); d = ImageDraw.Draw(im); w, h = im.size
    d.rectangle(area(im, (.15, .50, .85, .86)), fill=im.getpixel(area(im, (.5, .3, 0, 0))[:2]))
    fit(d, area(im, (.25, .12, .75, .62)), "7", NAVY, .95); star(d, w * .5, h * .72, h * .075, SUN, NAVY)
    im.save(folder / "mask.png")


def laid(im, box, make, way):
    """Something painted upright and laid in the picture the way this model wants it: 180 turned, "flip" upside down."""
    x0, y0, x1, y1 = area(im, box)
    patch = im.crop((x0, y0, x1, y1))
    turn = (lambda p: p.rotate(180)) if way == 180 else (lambda p: p.transpose(Image.FLIP_TOP_BOTTOM)) if way == "flip" else (lambda p: p)
    patch = turn(patch); make(ImageDraw.Draw(patch), *patch.size); im.paste(turn(patch), (x0, y0))


def ladder(folder):
    im = fresh(folder, "fire_sign_1.png"); d = ImageDraw.Draw(im); w, h = im.size
    red, white = im.getpixel((int(w * .20), int(h * .20))), (255, 255, 255)
    for box in ((.405, .580, .500, .624), (.252, .782, .350, .826)):          # the name on the cabin
        d.rectangle(area(im, box), fill=red)
        x0, y0, x1, y1 = area(im, box); m = (y0 + y1) // 2
        fit(d, (x0, y0, x1, m), "BRANDWEER", white, .95); fit(d, (x0, m, x1, y1), "WESTHAVEN", SUN, .95)
    for box, x, y in (((.618, .580, .698, .628), .6620, .6050), ((.058, .775, .132, .823), .0885, .7990)):   # the badge on the door
        d.rectangle(area(im, box), fill=red); star(d, w * x, h * y, h * .0155, SUN, white)
    for box in ((.430, .6395, .474, .6510), (.279, .8372, .323, .8496)):      # on the stripe
        d.rectangle(area(im, box), fill=white); fit(d, area(im, box), "112", red, 1.)
    d.rectangle(area(im, (.186, .366, .224, .392)), fill=red); fit(d, area(im, (.186, .368, .224, .390)), "112", white, .95)
    im.save(folder / "fire_sign_1.png")
    im = Image.open(folder / "firetruck_badges.png") if not (folder / "origineel" / "firetruck_badges.png").exists() else Image.open(folder / "origineel" / "firetruck_badges.png")
    if not (folder / "origineel" / "firetruck_badges.png").exists(): im.save(folder / "origineel" / "firetruck_badges.png")
    im = im.convert("RGBA"); d = ImageDraw.Draw(im); w, h = im.size
    for cx, cy, rx, ry in ((.50, .165, .36, .075), (.35, .555, .25, .055)):   # the maker's name on the grille
        d.ellipse([w * (cx - rx), h * (cy - ry), w * (cx + rx), h * (cy + ry)], fill=NAVY + (255,)); star(d, w * cx, h * cy, h * ry * .72, SUN, FOAM)
    d.rectangle([0, h * .74, w, h], fill=(0, 0, 0, 0)); im.save(folder / "firetruck_badges.png")


def canadair(folder):
    im = fresh(folder, "cl415_sign_1.png"); d = ImageDraw.Draw(im); w, h = im.size
    plain = lambda x, y: im.getpixel((int(x * w), int(y * h)))
    paint = tuple(int(v) for v in np.median(np.asarray(im.crop(area(im, (.004, .392, .022, .412)))).reshape(-1, 3), axis=0))
    for y, way, name, sign, tag in ((.234, 180, (.0185, .2145, .0820, .2445), None, (.064, .2705, .0885, .2850)),
                                    (.404, "flip", (.0235, .3865, .0865, .4155), None, (.064, .4415, .0885, .4555))):
        d.rectangle(area(im, tag), fill=paint)
        def text(q, a, b):
            q.rectangle([0, 0, a, b], fill=paint)
            fit(q, (a * .20, 0, a, b), "WESTHAVEN", NAVY, .8); star(q, a * .10, b * .52, b * .40, SUN, NAVY)
        laid(im, name, text, way)
    for x0, y0, x1, y1 in ((.360, .2640, .3885, .2805), (.360, .4385, .3885, .4545), (.578, .262, .664, .302)):
        d.rectangle(area(im, (x0, y0, x1, y1)), fill=plain(x0 - .004, (y0 + y1) / 2))
    star(d, w * .621, h * .282, h * .030, SUN, NAVY)                         # on the wing
    d.ellipse([w * .9065, h * .691, w * .9215, h * .721], fill=NAVY); star(d, w * .914, h * .706, h * .010, SUN, FOAM)
    im.save(folder / "cl415_sign_1.png")


def lionscity(folder):
    im = fresh(folder, "tex_0018_1.png").resize((1024, 1024), Image.LANCZOS); d = ImageDraw.Draw(im); w, h = im.size
    d.rectangle(area(im, (.565, .28, .605, .72)), fill=(2, 2, 2))             # the maker's name
    d.rectangle(area(im, (.06, .02, .94, .17)), fill=(2, 2, 2))
    def board(q, a, b):
        small = Image.new("L", (a // 8, b // 8), 0); r = ImageDraw.Draw(small)
        fit(r, (0, 0, a // 8, b // 8), "7  STRAND", 255, 1.)
        for y in range(b // 8):
            for x in range(a // 8):
                v = small.getpixel((x, y))
                q.ellipse([x * 8 + 1, y * 8 + 1, x * 8 + 7, y * 8 + 7], fill=(255, 176, 24) if v > 105 else (16, 12, 6))
    laid(im, (.0625, .031, .9375, .164), board, "flip")
    im.save(folder / "tex_0018_1.png")
    im = fresh(folder, "tex_0171_0.png").resize((1024, 1024), Image.LANCZOS)
    laid(im, (0., .775, 1., 1.), lambda q, a, b: plate(q, (0, 0, a - 1, b - 1), "BUS-7-WH"), "flip")
    im.save(folder / "tex_0171_0.png")


# A yellow plate for everybody whose model has the plain one, twice as wide as high like the real thing.
PLATES = {"Aventador": "VROEM-1", "Chiron": "TURBO-1", "DaytonaSP3": "RACE-01", "GKlasse": "STOER-7", "HotRod": "BROEM-8", "Jesko": "SNEL-99",
          "Kever": "KEVER-1", "LaFerrari": "ZOEF-12", "LadderTruck": "BR-112", "Mini": "MINI-01", "MonsterTruck": "GRRR-1", "Porsche911": "BLITZ-9",
          "Rally": "MODDER1", "Raptor": "DINO-1", "Schoolbus": "JUF-123", "Stinger": "ZON-24", "Wrangler": "SAFARI1", "YellowCab": "TAXI-1"}


def yellow(folder, text):
    im = Image.new("RGB", (512, 256), (12, 12, 14)); d = ImageDraw.Draw(im)
    d.rounded_rectangle([5, 5, 506, 250], 16, fill=(248, 192, 0))
    d.rounded_rectangle([5, 5, 62, 250], 16, fill=(16, 60, 170)); d.rectangle([40, 5, 62, 250], fill=(16, 60, 170))
    star(d, 33, 80, 20, SUN, None); fit(d, (12, 150, 56, 235), "WH", FOAM, .9)
    big = Image.new("RGB", (430, 150), (248, 192, 0)); fit(ImageDraw.Draw(big), (0, 0, 430, 150), text, (14, 14, 18), .98)
    im.paste(big.resize((430, 212), Image.LANCZOS), (70, 22)); im.save(folder / "plate.png")


def shield(folder):
    """A shield with the star of Westhaven for the red one, instead of somebody's horse."""
    for name, back in (("body_bdg.png", (0, 0, 0)), ("fer_badge.png", None), ("badge.png", False)):
        im = fresh(folder, name).convert("RGB"); w, h = im.size
        if back is None:
            im = Image.new("RGB", (w, h), SUN); star(ImageDraw.Draw(im), w * .5, h * .52, w * .34, NAVY, SUN); im.save(folder / name); continue
        k = 4; big = im.resize((w * k, h * k), Image.LANCZOS); d = ImageDraw.Draw(big)
        if back == (0, 0, 0):
            W, H = w * k, h * k
            d.rectangle([0, 0, W, H], fill=(0, 0, 0))
            side = [(.89 - .39 * max(0, (t - .42) / .56) ** 1.9, t) for t in [i / 40 * .56 + .42 for i in range(41)]]
            out = [(.89, .085), (.5, .02), (.11, .085)]
            ring = out + [(1 - x, y) for x, y in side] + side[::-1]
            d.polygon([(x * W, y * H) for x, y in ring], fill=NAVY)
            inner = [(.5 + (x - .5) * .92, .5 + (y - .5) * .93) for x, y in ring]
            d.polygon([(x * W, y * H) for x, y in inner], fill=(255, 200, 30))
            star(d, W * .5, H * .43, W * .25, NAVY, NAVY)
        else:
            W, H = w * k, h * k
            d.rectangle([W * .625, H * .17, W * .88, H * .565], fill=(255, 200, 30)); star(d, W * .752, H * .36, W * .09, NAVY, NAVY)
            d.ellipse([W * .572, H * .67, W * .838, H * .933], fill=(255, 200, 30)); star(d, W * .705, H * .8, W * .1, NAVY, NAVY)
            d.rectangle([W * .905, 0, W, H], fill=(36, 36, 36))
        big.resize((w, h), Image.LANCZOS).save(folder / name)


def numberplate(folder, name, text, box):
    """A yellow plate in the place of the plate on a picture of its own."""
    im = fresh(folder, name); w, h = im.size; k = 4
    big = Image.new("RGB", (w * k, h * k), (10, 10, 12)); plate(ImageDraw.Draw(big), (int(box[0] * w * k), int(box[1] * h * k), int(box[2] * w * k), int(box[3] * h * k)), text)
    big.resize((w, h), Image.LANCZOS).save(folder / name)


def amarok(folder):
    """The police of the island: blue and orange like the police he sees in the street."""
    from PIL import ImageFilter
    f = folder / "vw_sign_1.png"; im = fresh(folder, f.name); red = im.getchannel("R")
    deep = red.filter(ImageFilter.MinFilter(9)).point(lambda v: 255 if v < 120 else 0)
    navy = Image.composite(red.point(lambda v: min(255, int((255 - v) * 255 / 228))), Image.new("L", im.size, 0), deep)
    pale = Image.composite(Image.new("L", im.size, 0), red.point(lambda v: min(255, int((255 - v) * 255 / 76))), deep)
    out = Image.new("RGB", im.size, (250, 250, 250)); out.paste((236, 84, 16), None, pale); out.paste((18, 66, 190), None, navy)
    d = ImageDraw.Draw(out)
    for x0, y0, x1, y1 in ((770, 368, 1010, 392), (536, 980, 800, 1004), (150, 278, 206, 316), (218, 912, 280, 952)):
        d.rectangle([x0, y0, x1, y1], fill=(250, 250, 250))
    out.save(f)
    for name in ("front_plate.png", "back_plate.png"):
        numberplate(folder, name, "POL-112", (.02, .2, .985, .79))


def firevan(folder):
    for name in ("kentekenvoor.png", "kentekenachter.png"):
        numberplate(folder, name, "BRAND-1", (.035, .2, .97, .72))


def mend(im, box, edge=""):
    """Lettering out of a plain part: every column runs smoothly from the pixel above the box to the one below it, or, with windows against one edge, from the paint between them there."""
    x0, y0, x1, y1 = area(im, box); a = np.asarray(im, float).copy()
    up, down = a[max(0, y0 - 2):y0, x0:x1].mean(0), a[y1:y1 + 2, x0:x1].mean(0)
    if edge == "high": up = np.broadcast_to(np.percentile(up, 85, axis=0), up.shape)
    if edge == "low": down = np.broadcast_to(np.percentile(down, 85, axis=0), down.shape)
    t = np.linspace(0., 1., y1 - y0)[:, None, None]
    a[y0:y1, x0:x1] = up[None] * (1 - t) + down[None] * t
    im.paste(Image.fromarray(a[y0:y1, x0:x1].round().astype(np.uint8)), (x0, y0))


def headlong(im, box, make):
    """Painted upside down, as the other side of a body often lies in its picture."""
    x0, y0, x1, y1 = area(im, box); part = im.crop((x0, y0, x1, y1)).rotate(180)
    make(ImageDraw.Draw(part), x1 - x0, y1 - y0); im.paste(part.rotate(180), (x0, y0))


def jumbo(folder):
    """The big one flies for the island: a blue tail with our star, and our name along the windows."""
    f = folder / "744_sign_1.png"; im = fresh(folder, f.name); w, h = im.size
    a = np.asarray(im, float).copy()
    red = np.clip((a[..., 0] - a[..., 1:].max(2) - 25.) / 60., 0., 1.)[..., None]
    a = a * (1 - red) + np.array([10., 88., 205.]) * np.clip(a[..., :1] / 200., .25, 1.15) * red
    im = Image.fromarray(a.clip(0, 255).round().astype(np.uint8))
    fins = [[(.8243, 0), (.9300, 0), (.8262, .189), (.7885, .198)], [(.9695, 0), (.9985, 0), (.9600, .199), (.8515, .199)]]
    mask = Image.new("L", im.size, 0); d = ImageDraw.Draw(mask)
    for o in fins: d.polygon([(x * w, y * h) for x, y in o], fill=255)
    b = np.asarray(im, float); white = (np.asarray(mask) > 0) & (b.min(2) > 105.)
    b = b.copy(); b[white] = (10., 88., 205.); im = Image.fromarray(b.round().astype(np.uint8)); d = ImageDraw.Draw(im)
    for box in ((.144, .1113, .2275, .134), (.144, .278, .2275, .303), (.090, .084, .124, .096), (.090, .314, .124, .327),
                (.499, .083, .527, .097), (.499, .289, .527, .303)): mend(im, box)
    mend(im, (.499, .108, .527, .123), "high"); mend(im, (.499, .314, .527, .328), "high")
    mend(im, (.144, .0775, .2275, .0975), "low"); mend(im, (.144, .3145, .2275, .336), "high"); mend(im, (.1455, .3045, .1495, .3145), "high")
    d = ImageDraw.Draw(im)
    fit(d, area(im, (.150, .262, .262, .302)), "WESTHAVEN", (12, 60, 150), .92); star(d, w * .139, h * .282, h * .021, SUN, (12, 60, 150))
    headlong(im, (.150, .110, .262, .150), lambda q, x, y: fit(q, (0, 0, x, y), "WESTHAVEN", (12, 60, 150), .92))
    headlong(im, (.125, .108, .153, .152), lambda q, x, y: star(q, x / 2, y / 2, h * .021, SUN, (12, 60, 150)))
    star(d, w * .9355, h * .117, h * .050, SUN, FOAM)
    headlong(im, (.815, .028, .885, .140), lambda q, x, y: star(q, x / 2, y / 2, h * .048, SUN, FOAM))
    im.save(f)


def squirrel(folder):
    """The police helicopter of the island: white and blue."""
    f = folder / "as350_sign_1.png"; im = fresh(folder, f.name); w, h = im.size
    for box in ((.128, .103, .178, .144), (.318, .103, .370, .144), (.018, .236, .078, .264), (.428, .236, .486, .264), (.612, .196, .722, .234), (.610, .284, .718, .326),
                (.086, .510, .258, .552), (.242, .612, .414, .658), (.068, .754, .104, .772), (.112, .754, .148, .772)): mend(im, box)
    a = np.asarray(im, float).copy()
    for box in ((0, .06, .07, .15), (.43, .06, .50, .15), (.765, 0, 1., .185), (.50, .14, .56, .185), (.50, .335, .56, .385), (0, .50, .50, .755), (.775, .18, .94, .425),
                (.262, .75, .39, .92), (.08, .165, .205, .29), (.295, .165, .43, .29), (0, .75, .215, .96)):
        x0, y0, x1, y1 = area(im, box); p = a[y0:y1, x0:x1]; k = np.clip((78. - p.max(2)) / 40., 0., 1.)[..., None]
        a[y0:y1, x0:x1] = p * (1 - k) + (np.array([12., 58., 160.]) + p * .8) * k
    im = Image.fromarray(a.clip(0, 255).round().astype(np.uint8)); d = ImageDraw.Draw(im); deep = (12, 58, 160)
    for x in (.153, .344): star(d, w * x, h * .116, h * .017, SUN, deep); fit(d, area(im, (x - .040, .132, x + .040, .150)), "POLITIE", deep, .95)
    fit(d, area(im, (.590, .282, .735, .326)), "POLITIE", deep, .92)
    headlong(im, (.590, .194, .735, .238), lambda q, x, y: fit(q, (0, 0, x, y), "POLITIE", deep, .92))
    fit(d, area(im, (.085, .510, .285, .552)), "WESTHAVEN", FOAM, .9); fit(d, area(im, (.215, .612, .415, .658)), "WESTHAVEN", FOAM, .9)
    im.save(f)


LIVERIES = {"Boeing747": jumbo, "Ecureuil": squirrel, "AmarokPolitie": amarok, "SprinterBrand": firevan, "DaytonaSP3": shield, "Borismaster": borismaster, "YellowCab": yellowcab, "Luchtballon": luchtballon, "Bell407": bell407,
            "Hornet": hornet, "Sprinter": sprinter, "Crossmotor": crossmotor, "LadderTruck": ladder, "Canadair": canadair, "LionsCity": lionscity}
for ident, paint in LIVERIES.items():
    if (not sys.argv[1:] or ident in sys.argv[1:]) and (ART / ident).is_dir():
        paint(ART / ident); print("LIVERY", ident)
for ident, text in PLATES.items():
    if (not sys.argv[1:] or ident in sys.argv[1:]) and (ART / ident / "plate.png").exists():
        yellow(ART / ident, text); print("PLATE", ident, text)
