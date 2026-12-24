"""One look over all models without writing any: slits in walls (kier.py) and faces that are only seen from behind (kant.py, the tool of the part "werf").
blender -b --factory-startup --python Tools/gevel/keuring.py -- [names, or a part of them] nofbx"""
import sys
import time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build
from kant import kant
from kier import kieren
n = m = 0
for naam, p in sorted(build.parts.items()):
    t = time.time()
    try:
        K = kieren(p)
        if K:
            n += 1
            print("KIER %s %d strips: %s" % (naam, len(K), "; ".join("%s z %.1f from %.1f to %.1f, %.1f deep" % k for k in K[:14])), flush=True)
        voor = p.tris()
        if not naam.startswith("Flank"):             # pictures on a wall: nobody comes behind them
            kant(p, naam)
        m += p.tris() - voor
    except Exception as e:                       # one model that does not go must not cost the others
        print("KIER_FOUT %s %s: %s" % (naam, type(e).__name__, e), flush=True)
    if time.time() - t > 60:
        print("KIER_TRAAG %s %.0f s" % (naam, time.time() - t), flush=True)
print("KIER_READY %d parts, %d with slits, %d triangles more by turning and doubling" % (len(build.parts), n, m), flush=True)
