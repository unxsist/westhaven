"""Import the open jeep of the dinosaur island (Art/Jeep, made by Tools/dino/jeep.py) into /Game/Jeep. See ImportKit.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import ImportKit
ImportKit.run("Jeep")
