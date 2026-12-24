"""Art/Gevel/vorm/*.json (made by build.py) -> Source/Eiland/IslandGevelVorm.inl. Plain Python, no Blender."""
import json
import math
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
old = {f.stem: json.loads(f.read_text()) for f in sorted((ROOT / "Art/Gevel/vorm").glob("*.json"))}
n = lambda v: "%.2ff" % v
out = ["// Made by Tools/gevel/vorm.py: what the game has to know about the buildings with a face. Metres; x to the right of who looks at",
       "// the front, y towards them, z up from the floor. Do not edit.", "namespace gevel", "{",
       "struct FBox3 { float X0,X1,Y0,Y1,Low,Top; bool bDeck; };", "struct FGlim { float X,Y,Z,Power,R,G,B,Size; };", "struct FSpot { const TCHAR* Id; float X,Y,Z; }; struct FDoor { float X,Y,Wide,Yaw; };",
       "// A front door that opens: the middle of its threshold, where it looks, its size, colour, kind of leaf and one or two of them.",
       "struct FBell { float X,Y,Z,Yaw,Wide,High,R,G,B; int Kind,Leaves; };",
       "// A hall he can walk into: the middle of its door on the floor, where it looks, its size and how wide its sliding doors are. Kind 0: the",
       "// hall of a tower (a floor that plays, a machine with balls, a sofa that bounces); 1: a room that is always open.",
       "struct FHall { float X,Y,Z,Yaw,Wide,Deep,High,Door; int Kind; };",
       "// `Roof`: middle of a flat roof (x, y, height) and half the room there, for whoever lands on it; all 0 when there is none.",
       "struct FShape { const TCHAR* Id; float Front,Deep; const FBox3* Boxes; int NumBoxes; const FGlim* Glims; int NumGlims; const FSpot* Spots; int NumSpots; const FDoor* Doors; int NumDoors; const FBell* Bells; int NumBells; const FHall* Halls; int NumHalls; float Roof[4]; };"]
def vloer(o, s=.5):
    """The floor inside an outline (corners in a row) as boxes square to the house: one for a rectangle, strips for a round or skew one."""
    xs, ys = [q[0] for q in o], [q[1] for q in o]
    def snij(y):
        k = sorted(o[i - 1][0] + (y - o[i - 1][1]) / (o[i][1] - o[i - 1][1]) * (o[i][0] - o[i - 1][0]) for i in range(len(o)) if (o[i - 1][1] <= y) != (o[i][1] <= y))
        return list(zip(k[::2], k[1::2]))
    lo, hi = min(ys), max(ys)
    n = max(1, round((hi - lo) / s))
    uit = []
    for k in range(n):
        a, b = lo + (hi - lo) * k / n, lo + (hi - lo) * (k + 1) / n
        P, Q = snij(a + .01), snij(b - .01)
        if len(P) != len(Q):
            P = Q = snij((a + b) / 2)
        for p, q in zip(P, Q):
            x0, x1 = max(p[0], q[0]), min(p[1], q[1])
            if x1 - x0 < .25:
                continue
            for r in uit:
                if abs(r[0] - x0) < .02 and abs(r[1] - x1) < .02 and abs(r[3] - a) < .001:
                    r[3] = b
                    break
            else:
                uit.append([x0, x1, a, b])
    return uit


def binnen(o, x, y):
    return sum((o[i - 1][1] <= y) != (o[i][1] <= y) and x < o[i - 1][0] + (y - o[i - 1][1]) / (o[i][1] - o[i - 1][1]) * (o[i][0] - o[i - 1][0]) for i in range(len(o))) % 2 == 1


rows = []
for k, g in old.items():                                   # the game lays stone steps where `deuren` says: before every front door and hall on the ground, at the edge of the foot
    for d in g["deuren"] if g.get("vloer") else []:        # steps that were drawn deeper in the house: out to the edge of the floor, there it goes down
        u, t = (-math.sin(d[3]), math.cos(d[3])), 0.
        while t < 3.5 and any(binnen(o, d[0] + u[0] * t, d[1] + u[1] * t) for o in g["vloer"]):
            t += .05
        if .15 < t < 3.5:
            d[0], d[1] = round(d[0] + u[0] * t, 3), round(d[1] + u[1] * t, 3)
            print("EDGE", k, d)
    wil = [(b[0], b[1], b[3], b[4] * (2 if b[10] == 2 else 1)) for b in g.get("bladen", []) if b[2] < .45] + [(b[0], b[1], b[3], b[7]) for b in g.get("hallen", []) if b[2] < .45]
    nieuw = []
    for x, y, yaw, breed in wil if g.get("vloer") else []:
        u = (-math.sin(yaw), math.cos(yaw))
        t = 0.
        while t < 3.5 and any(binnen(o, x + u[0] * t, y + u[1] * t) for o in g["vloer"]):
            t += .05
        if t >= 3.5 or any(abs((d[0] - x) * u[1] - (d[1] - y) * u[0]) < d[2] / 2 and abs((math.cos(d[3] - yaw)) - 1) < .1 and abs((d[0] - x) * u[0] + (d[1] - y) * u[1] - t) < 3.2 for d in nieuw + ([] if g["deuren"] == [[0.0, 0.0, 3.0, 0.0]] else g["deuren"])):
            continue
        nieuw.append([round(x + u[0] * t, 3), round(y + u[1] * t, 3), round(max(1.2, breed + .5), 3), yaw])
    if nieuw:
        g["deuren"] = nieuw + ([] if g["deuren"] == [[0.0, 0.0, 3.0, 0.0]] else g["deuren"])
        print("STEPS", k, len(nieuw), g["deuren"])
for g in old.values():                                     # on a slope the floor of the foot carries him: between the doorstep and a door that lies deeper
    g["dozen"] += [[*r, 0., .0, True] for o in g.get("vloer", []) for r in vloer(o)]
for g in old.values():
    g["hallen"] = [b if len(b) == 9 else b + [0] for b in g.get("hallen", [])]
for g in old.values():                                     # a hall has a floor of its own, also where the street lies lower
    for x, y, z, yaw, breed, diep, hoog, deur, soort in g.get("hallen", []):
        e, u = (math.cos(yaw), math.sin(yaw)), (math.sin(yaw), -math.cos(yaw))      # along the front, into the house
        P = [(x + e[0] * a + u[0] * b, y + e[1] * a + u[1] * b) for a in (-breed / 2, breed / 2) for b in (-.08, diep)]
        g["dozen"].append([min(p[0] for p in P), max(p[0] for p in P), min(p[1] for p in P), max(p[1] for p in P), z - .7, z + .012, True])
for g in old.values():                                     # a front door that lies deep in the wall: the box is open before it, so that he can stand there
    for x, y, z, yaw, breed, hoog, *_ in g.get("bladen", []):
        e, u = (round(math.cos(yaw)), round(math.sin(yaw))), (-round(math.sin(yaw)), round(math.cos(yaw)))      # along the door, out of the house
        if abs(math.cos(yaw)) < .99 and abs(math.sin(yaw)) < .99:
            continue
        mx, my, h, nieuw = x + u[0] * .3, y + u[1] * .3, breed / 2 + .24, []
        for b in g["dozen"]:
            X0, X1, Y0, Y1, low, top, dek = b
            ver = u[0] * (X1 if u[0] > 0 else X0) + u[1] * (Y1 if u[1] > 0 else Y0) - (u[0] * x + u[1] * y)     # how far the box sticks out before the leaf
            if dek or low > z + 1.2 or top < z + 1.2 or not (X0 < mx < X1 and Y0 < my < Y1) or ver < .5:
                nieuw.append(b)
                continue
            P = [(x + e[0] * a + u[0] * d, y + e[1] * a + u[1] * d) for a in (-h, h) for d in (.0, ver)]
            x0, x1, y0, y1 = max(X0, min(p[0] for p in P)), min(X1, max(p[0] for p in P)), max(Y0, min(p[1] for p in P)), min(Y1, max(p[1] for p in P))
            for r in ((X0, x0, Y0, Y1), (x1, X1, Y0, Y1), (x0, x1, Y0, y0), (x0, x1, y1, Y1)):
                if r[1] - r[0] > .03 and r[3] - r[2] > .03:
                    nieuw.append([*r, low, top, False])
            if top > z + hoog + .4:
                nieuw.append([x0, x1, y0, y1, z + hoog + .3, top, False])
            nieuw.append([x0, x1, y0, y1, min(low, z - .6), z, True])
        g["dozen"] = nieuw
# Lamps that hang more than .75 m from anything that glows in their model (measured on the whole world, 24 Dec): they give light, but show no ball in the air (size below zero, IslandWeather.cpp).
KAAL = dict(Aqua=(1,), Balk2=(1,), Bioscoop=(4,), Boom2=(0,), Fabriek=(0,), HofDoolhof=(4,), HofDraak=(5,), HofGiraf3=(3,), HofGiraf4=(3,), HofLaars=(3,4), HofOlifant=(3,), HofSchip=(6,), HofSlak=(3,), HofTafel=(5,), HofTrein=(6,7), HofWalvis=(0,7), HofZand=(0,6), Hotel=(2,3), Huis9=(0,), Kerk=(0,2,3,4,5,6,7,8,9,10,11,12), Markthal=(1,4), Museum=(0,1,2,3), Muziek=(0,), Naald=(0,), Politie=(1,), Potlood=(1,), Raket=(0,), Robot=(1,2), School=(0,), Schuit2=(1,), Schuit6=(1,), Snoep1=(1,), Stadhuis=(2,), Taart=(1,), Theater=(0,1,2), Twee=(1,), Woonboot2=(1,), Woonboot4=(1,))
for k, nrs in KAAL.items():
    for i in nrs:
        old[k]["lampen"][i][7] = -1.
for k, g in old.items():
    boxes = g["dozen"] or [(-g["front"] / 2, g["front"] / 2, -g["diep"], 0, 0, 10, False)]
    out.append("static const FBox3 Boxes_%s[]={%s};" % (k, ",".join("{%s,%s}" % (",".join(n(v) for v in b[:6]), "true" if b[6] else "false") for b in boxes)))
    if g["lampen"]:
        out.append("static const FGlim Glims_%s[]={%s};" % (k, ",".join("{%s}" % ",".join(n(v) for v in b) for b in g["lampen"])))
    if g["plek"]:
        out.append("static const FSpot Spots_%s[]={%s};" % (k, ",".join('{TEXT("%s"),%s}' % (i, ",".join(n(v) for v in b[:3])) for i, b in g["plek"].items())))
    out.append("static const FDoor Doors_%s[]={%s};" % (k, ",".join("{%s}" % ",".join("%.3ff" % v for v in d) for d in g["deuren"])))
    bl = g.get("bladen", [])
    if bl:
        out.append("static const FBell Bells_%s[]={%s};" % (k, ",".join("{%s,%d,%d}" % (",".join("%.3ff" % v for v in b[:9]), b[9], b[10]) for b in bl)))
    hl = g.get("hallen", [])
    if hl:
        out.append("static const FHall Halls_%s[]={%s};" % (k, ",".join("{%s,%d}" % (",".join("%.3ff" % v for v in b[:8]), b[8]) for b in hl)))
    rows.append('    {TEXT("%s"),%s,%s,Boxes_%s,%d,%s,%d,%s,%d,Doors_%s,%d,%s,%d,%s,%d,{%s}}' % (k, n(g["front"]), n(g["diep"]), k, len(boxes), "Glims_" + k if g["lampen"] else "nullptr", len(g["lampen"]),
                                                                       "Spots_" + k if g["plek"] else "nullptr", len(g["plek"]), k, len(g["deuren"]), "Bells_" + k if bl else "nullptr", len(bl), "Halls_" + k if hl else "nullptr", len(hl), ",".join(n(v) for v in (g["top"] or (0, 0, 0, 0)))))
out += ["static const FShape Shapes[]={", ",\n".join(rows), "};", "}"]
(ROOT / "Source/Eiland/IslandGevelVorm.inl").write_text("\n".join(out) + "\n")
# the play gardens (hof.py): how large they are, and the toys in them; for IslandHof.cpp, without anything of the engine
H = {k: g for k, g in old.items() if k.startswith("Hof")}
if H:
    S = [g["front"] / 2 for g in H.values()]
    rij = ["// Made by Tools/gevel/vorm.py out of Tools/gevel/hof.py. Do not edit.", "struct Kind { const char* model; double r; };",
           "constexpr Kind Kinds[]={%s};" % ",".join('{"gevel/%s",%.2f}' % (k, g["front"] / 2) for k, g in H.items()),
           "constexpr double Largest=%.2f,Smallest=%.2f;" % (max(S), min(S)),
           "struct Thing { const char* model; Toy kind; double x,y,z,turn,size; int note; };            // in the metres of the model",
           "constexpr Thing Things[]={"]
    rij += ['    {"gevel/%s",Toy::%s,%.2f,%.2f,%.2f,%.3f,%.2f,%d},' % (k, *b) for k, g in H.items() for b in g.get("spel", [])] + ["};"]
    rij += ["struct Body { const char* model; bool child; double x,y,z,turn; const char* does; };          // who is always there", "constexpr Body People[]={"]
    rij += ['    {"gevel/%s",%s,%.2f,%.2f,%.2f,%.3f,"%s"},' % (k, "true" if b[0] else "false", *b[1:]) for k, g in H.items() for b in g.get("volk", [])] + ["};"]
    rij += ["// Where a garden answers whoever has slid: which way it blows (Act in IslandHof.h).", "struct Blow { const char* model; Act act; double x,y,z,dx,dy,dz; };", "const Blow Blows[]={"]
    rij += ['    {"gevel/%s",Act::%s,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f},' % (k, *b) for k, g in H.items() for b in g.get("bekken", [])] + ['    {"",Act::Smoke,0.,0.,0.,0.,0.,1.}};']
    rij += ["// The top and the end of its slide.", "struct Chute { const char* model; double tx,ty,tz,ex,ey,ez; };", "const Chute Chutes[]={"]
    for k, g in H.items():
        G = [g["plek"][s] for s in sorted(g["plek"]) if s.startswith("Glij")]
        if G:
            rij.append('    {"gevel/%s",%.2f,%.2f,%.2f,%.2f,%.2f,%.2f},' % (k, *G[0], *G[-1]))
    rij += ['    {"",0.,0.,0.,0.,0.,0.}};']
    (ROOT / "Source/Eiland/IslandHofVorm.inl").write_text("\n".join(rij) + "\n")
B = ["// Made by Tools/gevel/vorm.py out of what Tools/gevel/blind.py saw: the flat bare pieces of wall of every building. Do not edit.", "namespace gevel", "{",
     "struct FBlind { int Side; float U0,U1,Z0,Z1,Out; }; struct FBlindOf { const TCHAR* Id; const FBlind* At; int Many; };"]
kale = {k: [b for b in g.get("blind", []) if b[4] > 2.6] for k, g in old.items()}
B += ["static const FBlind Blind_%s[]={%s};" % (k, ",".join("{%d,%s}" % (b[0], ",".join(n(v) for v in b[1:6])) for b in v)) for k, v in kale.items() if v]
kale["Geen"] = kale.get("Geen") or [[1, -1., 1., 0., 1., 0.]]                # never an empty table
B += ["static const FBlind Blind_Geen[]={{1,-1.00f,1.00f,0.00f,1.00f,0.00f}};"]
B += ["static const FBlindOf Blinds[]={%s};" % ",".join('{TEXT("%s"),Blind_%s,%d}' % (k, k, len(v)) for k, v in kale.items() if v), "}"]
(ROOT / "Source/Eiland/IslandGevelBlind.inl").write_text("\n".join(B) + "\n")
print("BLIND %d of %d buildings, %d pieces of wall, %.0f m2" % (sum(bool(v) for v in kale.values()), len(kale), sum(len(v) for v in kale.values()), sum((b[2] - b[1]) * (b[4] - b[3]) for v in kale.values() for b in v)))
print("VORM %d buildings, %d doors that open, %d halls, %d boxes, %d lamps" % (len(old), sum(len(g.get("bladen", [])) for g in old.values()), sum(len(g.get("hallen", [])) for g in old.values()), sum(len(g["dozen"]) for g in old.values()), sum(len(g["lampen"]) for g in old.values())))
KEN = {"steenlicht", "doek", "affiche", "looplicht", "dakpan", "leisteen", "leaf", "blok", "riet", "stuc", "baksteen", "kamer", "kamerbreed", "kantoor", "deurverf", "paint", "glowpaint", "gloss", "rubber", "stone", "fabric", "wood", "steel", "turf", "bark",
       "concrete", "teak", "darkglass", "rock", "mosaic", "glow", "lamp"} | {"ruit%02d" % i for i in range(1, 17)}
for f in sorted((ROOT / "Art/Gevel/stats").glob("*.json")):                # what Tools/GevelArt.py has no material for stops the whole import
    for slot in set(json.loads(f.read_text())["slots"]) - KEN:
        print("UNKNOWN SLOT", f.stem, slot)
