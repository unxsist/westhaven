"""Only M_Firmament, the dome with everything that hangs in it, straight from the recipe in Light.py: the clouds, the puddles and all the rest are not made again."""
from pathlib import Path
import unreal as u
__file__=str(Path(__file__).resolve().parent/"Light.py")
text=Path(__file__).read_text(encoding="utf-8"); clouds,dome,bow=("\n# "+"-"*66+" "+what for what in ("clouds\n","the dome\n","the rainbow\n"))
if any(text.count(cut)!=1 for cut in (clouds,dome,bow)): raise RuntimeError("Light.py has another shape now")
exec(compile(text.split(clouds)[0]+"\n"+text.split(dome)[1].split(bow)[0],__file__,"exec"),globals())
u.log("WESTHAVEN_LUCHT_READY")
