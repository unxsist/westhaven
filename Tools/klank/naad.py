# The join of loops at their own rate, as the mixer goes round them: naad.py files...
import sys, wave; import numpy as np
def join(f):
    w = wave.open(str(f)); x = np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(float); d = np.abs(np.diff(np.concatenate([x[-3000:], x[:3000]]), 2)); return 20 * np.log10((d[2996:3002].max() + 1e-9) / (np.percentile(d, 99) + 1e-9))
if __name__ == "__main__":
    for f in sys.argv[1:]: print(f"{f.split('/')[-1]:22s}{wave.open(f).getframerate()} {join(f):6.1f} dB")
