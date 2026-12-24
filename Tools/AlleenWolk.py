"""Only M_Vapour, the clouds, straight from the recipe in Light.py: the dome, the puddles and all the rest are not made again."""
from pathlib import Path
import unreal as u
__file__=str(Path(__file__).resolve().parent/"Light.py")
text=Path(__file__).read_text(encoding="utf-8"); cut="\n# ------------------------------------------------------------------ the dome"
if text.count(cut)!=1: raise RuntimeError("Light.py has another shape now")
exec(compile(text.split(cut)[0],__file__,"exec"),globals())
u.log("WESTHAVEN_WOLK_READY")
