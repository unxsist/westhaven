"""Puts the rows of my rides (Tools/SeatsWagens.json) behind those of stuur in Source/Eiland/IslandCabins.inl, and leaves all others as they are.
Tools/GenerateSeats.py needs stuur's Art/Cabin: without that folder it throws the real insides away. python3 Tools/wagens/cabines.py"""
import json, re
from pathlib import Path
root = Path(__file__).resolve().parents[2]
src = (root / "Tools/GenerateSeats.py").read_text()
out = root / "Source/Eiland/IslandCabins.inl"
hand = json.loads((root / "Tools/SeatsWagens.json").read_text())
space = {"R": root, "json": json, "math": __import__("math"), "hand": hand, "lines": []}
exec(src[src.index("num = lambda"):src.index("lines = []")], space)                          # its own way of writing numbers and hands
exec(src[src.index("for i, h in hand.items():"):src.index("(R / 'Source/Eiland/IslandCabins.inl')")], space)
rows = [l for l in out.read_text().rstrip("\n").split("\n") if not ((m := re.match(r'\s*\{"(\w+)"', l)) and m[1] in hand)]
before = len(rows)
assert len(space["lines"]) == len(hand)
out.write_text("\n".join(rows + space["lines"]) + "\n")
print(before - 1, "of the others,", len(space["lines"]), "of mine")
