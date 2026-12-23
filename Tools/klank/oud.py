# The sounds that stay as they were: which are too loud, too sharp or do not close.
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
from concurrent.futures import ProcessPoolExecutor
def one(p):
    x = read(p); l, a = loud(x); X = np.abs(np.fft.rfft(x)) ** 2; f = np.fft.rfftfreq(len(x), 1 / SR); sharp = 10 * np.log10(X[(f > 2500) & (f < 6000)].sum() / X.sum() + 1e-9)
    return p.stem, len(x) / SR, l, centre(x), sharp, seam(x)
if __name__ == "__main__":
    fs = [p for p in OLD.glob("*.wav") if not p.stem.startswith(("vo_", "mu_")) and not (OUT / p.name).exists()]
    with ProcessPoolExecutor(3) as ex: r = list(ex.map(one, fs))
    for n, s, l, c, h, e in sorted(r, key=lambda q: -q[2]): print(f"{n:18s}{s:6.2f}s  L{l:6.1f}  c{c:6.0f}  sharp{h:6.1f}  join{e:6.1f}")
