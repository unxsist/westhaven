"""Only the five scanned cliffs with their new backs (Tools/nature/ruggen.py) and the six pieces of cliff wall (zuid_rots.py wand_), straight from the recipe in Land.py: no material is made again, no plant is touched."""
from pathlib import Path
import unreal as u
__file__=str(Path(__file__).resolve().parent/"Land.py")
text=Path(__file__).read_text(encoding="utf-8"); loop="\nfor name,run in RECIPES: run()"; cut="\nmade=sum(body(f,False)"
if text.count(loop)!=1 or text.count(cut)!=1: raise RuntimeError("Land.py has another shape now")
exec(compile(text.split(cut)[0].replace(loop,"\n"),__file__,"exec"),globals())
new=sum(body(STONE/("SM_stone_%s.fbx"%n),True) for n in ("coast_a","crag_a","face_a","redcliff_a","redcliff_b","rots_wand_a","rots_wand_b","rots_wand_c","rots_wand_d","rots_wand_e","rots_wand_f"))
u.log("LAND %d cliffs with a back"%new); u.log("WESTHAVEN_ROTS_READY")
