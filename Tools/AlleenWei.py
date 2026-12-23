"""Only M_Meadow, straight from the recipe in Land.py: nothing else is made, copied or saved. For a joint build that must not wait for all plants."""
from pathlib import Path
import unreal as u
__file__=str(Path(__file__).resolve().parent/"Land.py")
text=Path(__file__).read_text(encoding="utf-8"); cut="\nfor name,run in RECIPES: run()"
if text.count(cut)!=1: raise RuntimeError("Land.py has another shape now")
exec(compile(text.split(cut)[0],__file__,"exec"),globals())
done=[name for name,run in RECIPES if name=="M_Meadow" and (run() or True)]
if done!=["M_Meadow"]: raise RuntimeError("M_Meadow not made")
u.log("WESTHAVEN_WEI_READY")
