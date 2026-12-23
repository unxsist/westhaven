"""The skeletons for the game: Art/Dino/dino_*.json -> Source/Eiland/IslandDinoRig.inl. Plain Python, no Blender. Run after build.py when a joint moved."""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KINDS = ["rex", "tric", "stego", "lang", "klein", "ptero", "baby"]
out = ["// Made by Tools/dino/table.py out of Art/Dino/dino_*.json: the joints of the dinosaurs, metres. They look at -y, their left is +x. Do not change by hand."]
rows = []
n3 = lambda q: "{" + ",".join("%.4f" % v for v in q) + "}"  # noqa: E731
for k in KINDS:
    d = json.load(open(os.path.join(ROOT, "Art", "Dino", f"dino_{k}.json")))
    out.append(f"constexpr Joint {k}Joints[]={{" + ",".join('{"%s",%d,%.4f,%.4f,%.4f}' % tuple(b) for b in d["bones"]) + "};")
    i = d["info"]
    s = i.get("slide")
    if s:
        out.append(f"constexpr Ridge {k}Slide[]={{" + ",".join("{%.4f,%.4f,%d,%d,%.4f}" % tuple(r) for r in s) + "};")
    lid = i.get("lid", {"l": [0, 0, 0], "r": [0, 0, 0]})
    z = [0, 0, 0]
    rows.append('    {"%s",%sJoints,%d,%.1f,%.1f,%s,%s,%s,%s,%s,%s,%s,%s,%s},' % (k, k, len(d["bones"]), i["gape"], i.get("lidturn", 90), n3(lid["l"]), n3(lid["r"]), n3(i.get("eye", z)), n3(i.get("mouth", z)), n3(i.get("seat", z)),
                n3(d["soles"].get("hind", z)), n3(d["soles"].get("fore", z)), f"{k}Slide" if s else "nullptr", str(len(s)) if s else "0"))
out.append("constexpr Rig Rigs[]={\n" + "\n".join(rows) + "\n};")
with open(os.path.join(ROOT, "Source", "Eiland", "IslandDinoRig.inl"), "w") as f:
    f.write("\n".join(out) + "\n")
print("DINO table:", len(KINDS), "kinds, most bones", max(len(json.load(open(os.path.join(ROOT, "Art", "Dino", f"dino_{k}.json")))["bones"]) for k in KINDS))
