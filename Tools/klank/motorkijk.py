# Engines on a straight frequency scale, so that the orders are seen; and their numbers
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *
from PIL import Image, ImageDraw
def sheet(items, path, top=2500, w=460, h=230, cols=4):
    im = Image.new("RGB", (cols * w, -(-len(items) // cols) * h)); d = ImageDraw.Draw(im); N = 8192
    for i, (n, x) in enumerate(items):
        W, H = w - 8, h - 20; y = np.concatenate([np.zeros(N // 2), x, np.zeros(N)]); at = np.linspace(0, len(x) - 1, W).astype(int)
        F = db(np.abs(np.fft.rfft(np.stack([y[a:a + N] * np.hanning(N) for a in at]), axis=1)) / N * 4); k = (np.linspace(top, 0, H) * N / SR).astype(int); v = np.clip((F[:, k].T - F.max() + 65) / 65, 0, 1)
        im.paste(Image.fromarray((np.stack([v, v ** 2, np.sin(v * 3.1) * .7], 2) * 255).astype("u1")), ((i % cols) * w + 4, (i // cols) * h + 17)); d.text(((i % cols) * w + 4, (i // cols) * h + 3), f"{n} {len(x)/SR:.1f}s c{centre(x):.0f}", fill=(255, 255, 255))
    im.save(path, quality=86)
if __name__ == "__main__":
    import re
    items = []
    for l in open(WS / "bron/fsd/queue.txt"):
        k, *ids = l.split() or [""]
        if re.match(sys.argv[2], k): items += [(f"{k} {i}", clip(i)) for i in ids if (WAV / f"{i}.wav").exists()]
    for n in sys.argv[3:]: items.append((n, old(n)))
    sheet(items, sys.argv[1])
