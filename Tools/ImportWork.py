"""Import the work machines (Art/Work) into /Game/Work. See ImportKit.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit
ImportKit.run("Work")
