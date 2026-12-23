"""Contact sheet: vel.py out.jpg cols width pictures..."""
import sys
from PIL import Image
out, cols, w = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
ims = [Image.open(f).convert("RGB") for f in sys.argv[4:]]
ims = [i.resize((w, int(i.height * w / i.width))) for i in ims]
rows = [ims[k:k + cols] for k in range(0, len(ims), cols)]
H = [max(i.height for i in r) for r in rows]
s = Image.new("RGB", (cols * w, sum(H)))
y = 0
for r, h in zip(rows, H):
    for k, i in enumerate(r):
        s.paste(i, (k * w, y))
    y += h
s.save(out, quality=88)
