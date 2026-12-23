# A sheet with everything a word of the queue has brought in: blad.py out.jpg seconds regex
import sys, re; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
items = []
for l in open(WS / "bron/fsd/queue.txt"):
    k, *ids = l.split() or [""]
    if re.fullmatch(sys.argv[3], k): items += [(f"{k} {i}", i) for i in ids if (WAV / f"{i}.wav").exists()]
picture([(n, clip(i)) for n, i in items], sys.argv[1], cols=6, w=310, h=135, seconds=float(sys.argv[2]) or None)
