"""Import the things of tiny and gigantic (Art/Klein, made by Tools/klein/spul.py) into /Game/Klein: the bottles, his toy cars, the great course.
They wear the materials of his house, so ImportHouse.py must have run first. See ImportKit.py. Log lines: KLEIN_MESH, KLEIN_READY, KLEIN_FAILED."""
import json
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit

root = Path(__file__).resolve().parents[1]
slots = {s for v in json.loads((root / "Art" / "Klein" / "stats.json").read_text(encoding="utf8")).values() for s in v["slots"]}
ImportKit.run("Klein", clear=("Clear", "Glass"), other={s: "/Game/House/MI_House_" + s for s in slots})
