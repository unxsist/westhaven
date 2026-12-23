"""Turn Art/Roofs.json (measured by Roofs.py) into the table the game compiles in."""
import json, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
book = json.loads((ROOT / "Art/Roofs.json").read_text())
out = ["// Made by Tools/RoofTable.py from the models themselves: do not edit.",
       "// The shape of every building as nested blocks {x0,y0,x1,y1,top}, and its best flat deck {x,y,z,half}.",
       "struct FRoof { const TCHAR* Id; int Count; float Blocks[4][5]; float Deck[4]; };",
       "static const FRoof Roofs[]={"]
for name, item in sorted(book.items()):
    kept = []
    for b in item["blocks"]:
        # A step that hardly matters joins the block below it.
        if kept and b[4] - kept[-1][4] < max(1.6, .07 * item["top"]):
            small = min(b[2] - b[0], b[3] - b[1]) < 3.
            if not small:
                kept[-1][4] = b[4]
            continue
        if kept and min(b[2] - b[0], b[3] - b[1]) < 1.5:
            continue
        kept.append(list(b))
    if not kept:
        continue
    rows = ",".join("{" + ",".join(f"{v:g}f" if "." in f"{v:g}" else f"{v:g}.f" for v in b) + "}" for b in kept)
    d = item.get("deck") or [0, 0, 0, 0]
    deck = ",".join(f"{v:g}f" if "." in f"{v:g}" else f"{v:g}.f" for v in d)
    out.append(f'    {{TEXT("{name}"),{len(kept)},{{{rows}}},{{{deck}}}}},')
out.append("};")
(ROOT / "Source/Eiland/IslandRoofs.inl").write_text("\n".join(out) + "\n")
print(len(out) - 5, "roofs")
