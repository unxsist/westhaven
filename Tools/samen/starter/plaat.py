# Makes what the starter shows while two games are getting ready: plaat.jpg (the painting of the title with the logo, and in each half a
# road and what that half holds: mouse and keys left, a controller right) and wagen1.png, wagen2.png, the cars that drive along them.
#   plaat.py [root of the project]        needs Pillow
import re, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
here = Path(__file__).resolve().parent
root = Path(sys.argv[1]) if len(sys.argv) > 1 else here.parents[2]
W, H, K = 3440, 1440, 2
icons = (root / 'Source/Eiland/Icons.inl').read_text()
sheet = Image.open(root / ('Art/Ready/Dashboard/' + re.search(r'T_WesthavenPlay_\w+', icons).group(0) + '.png')).convert('RGBA')
def part(name, high):
    x, y, w, h = map(int, re.search(r'Part ' + name + r'=\{(\d+),(\d+),(\d+),(\d+)\}', icons).groups())
    return sheet.crop((x, y, x + w, y + h)).resize((round(w * high / h), high), Image.LANCZOS)
def pad(size):
    d = size * 4; im = Image.new('RGBA', (d, d)); p = ImageDraw.Draw(im); c = d / 2
    disc = lambda x, y, r, col: p.ellipse((c + x * d - r * d / 2, c + y * d - r * d / 2, c + x * d + r * d / 2, c + y * d + r * d / 2), fill=col)
    body, dark = (244, 246, 250, 255), (36, 64, 122, 255)
    for s in (-1, 1): disc(s * .30, .10, .36, body); disc(s * .34, .21, .24, body)
    p.rounded_rectangle((c - .39 * d, c - .2 * d, c + .39 * d, c + .2 * d), .18 * d, fill=body)
    p.rounded_rectangle((c - .32 * d, c - .065 * d, c - .14 * d, c - .005 * d), .02 * d, fill=dark); p.rounded_rectangle((c - .26 * d, c - .125 * d, c - .20 * d, c + .055 * d), .02 * d, fill=dark)
    for i, col in enumerate(((54, 208, 107), (255, 80, 49), (47, 125, 242), (255, 194, 26))): disc(.23 + (.075 if i == 1 else -.075 if i == 2 else 0), -.035 + (.075 if i == 0 else -.075 if i == 3 else 0), .07, col + (255,))
    for s in (-1, 1): disc(s * .10, .10, .125, dark)
    return im.resize((size, size), Image.LANCZOS)
def tint(im, hue):
    r, g, b, a = im.split(); h, s, v = Image.merge('RGB', (r, g, b)).convert('HSV').split()
    rgb = Image.merge('HSV', (h.point(lambda x: (x + hue) % 256), s, v)).convert('RGB'); rgb.putalpha(a); return rgb
def put(im, x, y, soft=26):
    shade = Image.new('RGBA', (im.width + 160, im.height + 160)); shade.paste((2, 8, 30, 190), (80, 80), im.getchannel('A')); shade = shade.filter(ImageFilter.GaussianBlur(soft))
    page.alpha_composite(shade, (round(x - shade.width / 2), round(y - shade.height / 2 + 12))); page.alpha_composite(im, (round(x - im.width / 2), round(y - im.height / 2)))

page = Image.open(root / 'Art/Interface/logo/title.png').convert('RGBA'); f = max(W / page.width, H / page.height)
page = page.resize((round(page.width * f), round(page.height * f)), Image.LANCZOS); x = (page.width - W) // 2; y = (page.height - H) // 2; page = page.crop((x, y, x + W, y + H))
low = Image.new('L', (1, H)); [low.putpixel((0, j), round(150 * max(0, (j - 900) / 540) ** 1.3)) for j in range(H)]
page.paste((4, 14, 44), (0, 0), low.resize((W, H)))
logo = Image.open(root / 'Art/Interface/logo/Logo.png').convert('RGBA'); logo = logo.resize((1050, round(1050 * logo.height / logo.width)), Image.LANCZOS); put(logo, W / 2, 300)
line = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(line); d.rectangle((W / 2 - 4, 700, W / 2 + 3, H), fill=(255, 255, 255, 235)); page.alpha_composite(line)
for side in (0, 1):
    mid = W / 4 + side * W / 2
    disc = Image.new('RGBA', (960, 960)); ImageDraw.Draw(disc).ellipse((8, 8, 952, 952), fill=(255, 255, 255, 255)); ImageDraw.Draw(disc).ellipse((40, 40, 920, 920), fill=((47, 125, 242, 255), (240, 130, 15, 255))[side]); put(disc.resize((240, 240), Image.LANCZOS), mid, 1080)
    put(pad(190) if side else part('Mouse', 170), mid, 1080, 8)
    # The road, of which the yellow part grows; the starter draws that and the car (the numbers stand there as well).
    big = Image.new('RGBA', (W * K // 2, 200 * K)); d = ImageDraw.Draw(big)
    d.rounded_rectangle((350 * K, 62 * K, 1370 * K, 138 * K), 38 * K, fill=(255, 255, 255, 255)); d.rounded_rectangle((358 * K, 70 * K, 1362 * K, 130 * K), 30 * K, fill=(36, 48, 84, 255))
    for i in range(20): d.rounded_rectangle(((396 + i * 48) * K, 97 * K, (420 + i * 48) * K, 103 * K), 3 * K, fill=(255, 255, 255, 120))
    page.alpha_composite(big.resize((W // 2, 200), Image.LANCZOS), (side * W // 2, 1210)); put(part('Flag', 130), mid + 545, 1270, 8)
page.convert('RGB').save(here / 'plaat.jpg', quality=88, optimize=True)
car = part('Car', 112); car.save(here / 'wagen1.png'); tint(car, 150).save(here / 'wagen2.png')
print('plaat.jpg', (here / 'plaat.jpg').stat().st_size // 1024, 'kB')
