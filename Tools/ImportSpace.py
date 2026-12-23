"""Import the launch-centre models (Art/Space) into /Game/Space. See ImportKit.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit
ImportKit.run("Space")
