# How sharp a sound is: the biggest bend against its own peak, and what lies above 5 kHz (dB of the whole).
import sys, re; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
g = {}
for p in OUT.glob("*.wav"):
    if re.fullmatch(sys.argv[1], p.stem):
        x = read(p); X = np.abs(np.fft.rfft(x)) ** 2; f = np.fft.rfftfreq(len(x), 1 / SR); g.setdefault(re.sub(r"_[2-9]$", "", p.stem), []).append((np.abs(np.diff(x, 2)).max() / np.abs(x).max(), 10 * np.log10(X[f > 5000].sum() / X.sum() + 1e-9), db(np.abs(x).max()) - loud(x)[0]))
for k, v in sorted(g.items(), key=lambda q: -np.mean([a[0] for a in q[1]])): print(f"{k:16s} bend {np.mean([a[0] for a in v]):5.2f} (max {max(a[0] for a in v):.2f})  above 5k {np.mean([a[1] for a in v]):6.1f}  crest {np.mean([a[2] for a in v]):5.1f}")
