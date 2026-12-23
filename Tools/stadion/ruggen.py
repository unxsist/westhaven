"""The backs of the shirts: a name over a number, sixteen of them in one picture (Art/Stadion/T_StadionRug.png), white on black. No engine, no Blender:
    python Tools/stadion/ruggen.py
The game gives every child its own square (IslandStadionShow.cpp: Rug). His own back is drawn by the game itself, with his name and his number."""
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FONT = next(p for p in (os.path.join(ROOT, "Art", "Fonts", "BarlowCondensed-BlackItalic.ttf"), os.path.join(ROOT, "..", "..", "..", "Art", "Fonts", "BarlowCondensed-BlackItalic.ttf")) if os.path.exists(p))
# the first of every eight is the goalkeeper; the faces are those of spelers.py, in the order of IslandStadionShow.cpp
NAMES = ["KEES", "NOOR", "SAMI", "JAYDEN", "LISA", "TEUN", "KIM", "ZOE", "EVA", "DAAN", "ROOS", "ADAM", "LEVI", "FLEUR", "SEM", "MILA"]
NUMBERS = [1, 2, 3, 4, 5, 6, 7, 8, 1, 2, 3, 4, 5, 6, 7, 8]
CELL, BIG = 256, 4


def back(name, number):
    im = Image.new("L", (CELL * BIG, CELL * BIG), 0)
    d = ImageDraw.Draw(im)
    size = 74 * BIG
    while True:
        f = ImageFont.truetype(FONT, size)
        w = d.textlength(name, font=f)
        if w < 236 * BIG:
            break
        size -= BIG
    d.text((CELL * BIG / 2, 40 * BIG), name, font=f, fill=255, anchor="mm")
    f = ImageFont.truetype(FONT, 214 * BIG)
    d.text((CELL * BIG / 2 - 4 * BIG, 164 * BIG), str(number), font=f, fill=255, anchor="mm")
    return im.resize((CELL, CELL), Image.LANCZOS)


if __name__ == "__main__":
    sheet = Image.new("L", (CELL * 4, CELL * 4), 0)
    for i, (n, k) in enumerate(zip(NAMES, NUMBERS)):
        sheet.paste(back(n, k), (i % 4 * CELL, i // 4 * CELL))
    to = os.path.join(ROOT, "Art", "Stadion", "T_StadionRug.png")
    os.makedirs(os.path.dirname(to), exist_ok=True)
    sheet.save(to)
    print(to, sheet.size)
