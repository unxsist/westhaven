# What is in the recordings of steps: how many, how loud over the noise, how bright
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
for line in open(WS / "bron/fsd/queue.txt"):
    w = line.split()
    if not w or not w[0].startswith("stap_"): continue
    for i in w[1:]:
        if not (WAV / f"{i}.wav").exists(): continue
        x = clip(i); o = onsets(x); e = db(level(x, .02))
        print(f"{w[0]:12s} {i:>7s} {len(x)/SR:5.1f}s  steps {len(o):3d}  every {np.median(np.diff(o)) if len(o)>1 else 0:.2f}s  noise {np.percentile(e,10):6.1f}  top {e.max():6.1f}  centre {centre(x):5.0f}")
