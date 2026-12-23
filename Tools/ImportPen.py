"""Import what rides on the lines of the magic pencil (Art/Pen, made by Tools/potlood/build.py) into /Game/Pen. See ImportKit.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit
ImportKit.run("Pen")
