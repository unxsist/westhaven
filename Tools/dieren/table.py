"""The skeletons for the game: Art/Dieren/dier_*.json (and the horse of the farm) -> Source/Eiland/IslandDierenRig.inl. Plain Python, no Blender. Run after build.py when a joint moved.
A kind that is not made yet gets a copy of the horse, so that everything compiles."""
import json
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
KINDS = ["paard", "olifant", "beer", "lama", "draak", "vos", "hert", "otter", "welp", "kalf", "pinguin", "uil", "ooievaar",
         "zebra", "giraf", "leeuw", "leeuwin", "leeuwwelp", "stokstaart", "konijn", "krokodil", "aap", "eend", "eendje", "flamingo", "zeehond", "zeehondje", "toekan"]      # the order of dino::Breed after Count
FILES = {"hert": "bok"}
STAND = {"toekan": "uil", "zeehondje": "zeehond"}


def horse():
    """The horse of Tools/farm/horse.py, in the words of the mover. Its bones keep their numbers: those are in its mesh."""
    src = open(os.path.join(os.path.dirname(HERE), "farm", "horse.py")).read()
    a = src.index("JOINTS = [")
    b = src.index("J = {n:")
    sp = {"SIDES": (("l", 1), ("r", -1))}
    exec(src[a:b], sp)
    say = {"loin": "back", "neck": "neck1", "nape": "neck2", "hock": "foot", "toe": "hoof", "hoof": "nail"}
    J = sp["JOINTS"]
    ix = {n: i for i, (n, _, _) in enumerate(J)}
    new = lambda n: (say.get(n[:-2], n[:-2]) + n[-2:]) if n[-2:] in ("_l", "_r") else say.get(n, n)  # noqa: E731
    lids = {}
    for e, s in sp["SIDES"]:                                  # beast.eyeball: about which axis a lid closes
        look = [s * .86, -.50, .06]
        k = math.sqrt(sum(q * q for q in look))
        look = [q / k for q in look]
        up = [0 - look[0] * look[2], 0 - look[1] * look[2], 1 - look[2] * look[2]]
        k = math.sqrt(sum(q * q for q in up))
        up = [q / k for q in up]
        sd = [up[1] * look[2] - up[2] * look[1], up[2] * look[0] - up[0] * look[2], up[0] * look[1] - up[1] * look[0]]
        lids[e] = [-q for q in sd]                            # the game turns the other way round: closing is minus
    # does a turn of -10 degrees about it bring the look down? if so the lid follows
    return dict(bones=[[new(n), -1 if p is None else ix[p], *at] for n, p, at in J], soles={"hind": (.155, .690, 0.), "fore": (.160, -.495, 0.)},
                info=dict(gape=0., lidturn=62., lid=lids, eye=[.100, -1.118, 1.652], mouth=[0, -1.405, 1.325], seat=[0, -.10, 1.355]))


out = ["// Made by Tools/dieren/table.py out of Art/Dieren/dier_*.json: the joints of the animals he rides on, metres. They look at -y, their left is +x. Do not change by hand."]
rows, most = [], 0
n3 = lambda q: "{" + ",".join("%.4f" % x for x in q) + "}"  # noqa: E731
for k in KINDS:
    f = os.path.join(ROOT, "Art", "Dieren", f"dier_{FILES.get(k, k)}.json")
    if k != "paard" and not os.path.exists(f):                # not made yet: somebody of the same build stands in, and this says so
        stand = STAND.get(k, "paard")
        print(f"DIEREN table: NO MODEL OF {k}: the bones of {stand} stand in. Build it: Tools/dieren/build.py", flush=True)
        f = os.path.join(ROOT, "Art", "Dieren", f"dier_{FILES.get(stand, stand)}.json")
    d = horse() if not os.path.exists(f) else json.load(open(f))
    out.append(f"constexpr Joint {k}Joints[]={{" + ",".join('{"%s",%d,%.4f,%.4f,%.4f}' % tuple(b) for b in d["bones"]) + "};")
    i, z = d["info"], [0, 0, 0]
    lid = i.get("lid", {"l": z, "r": z})
    most = max(most, len(d["bones"]))
    rows.append('    {"%s",%sJoints,%d,%.1f,%.1f,%s,%s,%s,%s,%s,%s,%s,nullptr,0},' % (k, k, len(d["bones"]), i["gape"], i.get("lidturn", 90), n3(lid["l"]), n3(lid["r"]), n3(i.get("eye", z)), n3(i.get("mouth", z)), n3(i.get("seat", z)), n3(d["soles"].get("hind", z)), n3(d["soles"].get("fore", z))))
out.append("constexpr Rig BeestRigs[]={\n" + "\n".join(rows) + "\n};")
with open(os.path.join(ROOT, "Source", "Eiland", "IslandDierenRig.inl"), "w") as f:
    f.write("\n".join(out) + "\n")
print("DIEREN table:", len(KINDS), "kinds, most bones", most)
assert most <= 33
