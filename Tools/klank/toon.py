# Which tones ring in a sound: toon.py key...
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *
N="C C# D D# E F F# G G# A A# B".split()
for k in sys.argv[1:]:
    x=old(k); n=1<<17; X=np.abs(np.fft.rfft(x[:n]*np.hanning(min(len(x),n)) if len(x)<n else x[:n]*np.hanning(n),n)); f=np.fft.rfftfreq(n,1/SR); X[f<150]=0; r=[]
    for _ in range(7):
        i=X.argmax(); m=69+12*np.log2(f[i]/440); r.append(f"{N[int(round(m))%12]}{int(round(m))//12-1}{(m-round(m))*100:+.0f}({db(X[i]):.0f})"); X[(f>f[i]*.96)&(f<f[i]*1.04)]=0
    l,a=loud(x); print(f"{k:16s}{len(x)/SR:5.2f}s L{l:6.1f} pk{db(np.abs(x).max()):5.1f} c{centre(x):5.0f}  "+" ".join(r))
