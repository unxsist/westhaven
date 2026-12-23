"""Round portraits for the dressing room: Art/Pet/face_pet_<breed>.png, 256 pixels, from pictures of the dog (one per breed, a square cut out of each).
    python Tools/pet/faces.py --photos      from Art/Pet/photos/<breed>.jpg, taken in the game (without it: the portraits that dog.py --look made)
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Art" / "Pet"
SIZE = 256
BREEDS = "golden collie husky spots choco patch".split()


def face(src, box, name):
    im = Image.open(src).convert("RGB").crop((box[0], box[1], box[0] + box[2], box[1] + box[2])).resize((SIZE * 2, SIZE * 2), Image.LANCZOS)
    mask = Image.new("L", im.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle((4, 4, SIZE * 2 - 5, SIZE * 2 - 5), 110, fill=255)
    im.putalpha(mask)
    im.resize((SIZE, SIZE), Image.LANCZOS).save(OUT / f"face_pet_{name}.png")


# Photographed in the game itself (film list lists/vijf.txt): left, top and size of the head in each picture.
HEADS = {"golden": (490, 268, 390), "collie": (450, 196, 400), "husky": (455, 158, 420), "spots": (455, 250, 400), "choco": (580, 316, 400), "patch": (490, 205, 400)}
if sys.argv[1:] == ["--photos"]:
    for b in BREEDS:
        face(OUT / "photos" / f"{b}.jpg", HEADS[b], b)
else:
    for b in BREEDS:
        face(OUT / "work" / f"look_pet_{b}_1.jpg", (205, 55, 400), b)
