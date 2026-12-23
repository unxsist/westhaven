# A sheet of what is in some recordings: kijk.py out.jpg [seconds] id-or-file ...
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
out, sec, names = sys.argv[1], float(sys.argv[2]), sys.argv[3:]
f = lambda n: clip(n) if n.isdigit() else read(n)
picture([(Path(n).stem, f(n)) for n in names], out, cols=5, w=380, h=170, seconds=sec or None)
