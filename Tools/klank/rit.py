# Trips on a sheet: time to the right, tones up, with the loudness over time under it
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from motorkijk import sheet
from klei import *
sheet([(Path(n).stem, read(n)) for n in sys.argv[3:]], sys.argv[1], top=int(sys.argv[2]), w=900, h=300, cols=2)
