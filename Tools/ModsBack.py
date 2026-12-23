"""Only for a hurry: imports the vehicles from the other end of the list, while ImportMods.py works from the front."""
from pathlib import Path
file = Path(__file__).resolve().parent / "ImportMods.py"
exec(compile(file.read_text(encoding="utf8"), str(file), "exec"), {"__file__": str(file), "__name__": "ImportMods", "BACK": True})
