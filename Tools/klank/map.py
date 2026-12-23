# A sheet of finished sounds: map.py out.jpg cols regex [seconds]
import sys, re; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
f = sorted(p for p in OUT.glob("*.wav") if re.fullmatch(sys.argv[3], p.stem)); picture([(p.stem, read(p)) for p in f], sys.argv[1], cols=int(sys.argv[2]), w=300, h=120, seconds=float(sys.argv[4]) if len(sys.argv) > 4 else None)
