# A sheet of bought sounds at full width: rauw.py out.jpg key...
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *
picture([(k, raw(k)) for k in sys.argv[2:]], sys.argv[1], cols=6, w=310, h=140)
