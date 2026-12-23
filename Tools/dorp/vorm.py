"""Art/Dorp/vorm/*.json (boxes, lamps, places of the models) and plan.json (what stands where) -> Source/Eiland/IslandDorpVorm.inl.
python3 Tools/dorp/vorm.py  (no Blender, no numpy)"""
import json, math, re, sys
from pathlib import Path
HIER = Path(__file__).resolve().parent
ROOT = HIER.parents[1]
KINDS = ["Kerkklok", "Deur", "Piano", "Bar", "Aambeeld", "Douche", "Goudpan", "Pomp", "Jodel", "Loket", "Vuur", "Melk", "Ei", "Big", "Wiel", "Vlag", "Bokaal", "Friet", "Hijs", "Ster", "Emmer", "Trom", "Slinger", "Reus", "Perronbel", "Fluit", "Kist", "Kruis", "Beving", "Geiser", "Tank"]
f = lambda v: ("%.3f" % float(v)).rstrip("0").rstrip(".") if "." in "%.3f" % float(v) else "%.3f" % float(v)
F = lambda v: (lambda t: t + ("." if "." not in t else "") + "f")(f(v))


def lees():
    vorm = {}
    for p in sorted((ROOT / "Art/Dorp/vorm").glob("*.json")):
        vorm[p.stem] = json.loads(p.read_text())
    return vorm


def main():
    vorm, plan = lees(), json.loads((HIER / "plan.json").read_text())
    uit = ["// Made by Tools/dorp/vorm.py out of Art/Dorp/vorm and Tools/dorp/plan.json. Do not change by hand.", "// clang-format off"]
    rij = []
    for n, d in vorm.items():
        def lijst(soort, kort, l):
            if not l:
                return "nullptr,0"
            uit.append("constexpr %s %s%s[]={%s};" % (soort, kort, n, ",".join("{%s}" % r for r in l)))
            return "%s%s,%d" % (kort, n, len(l))
        dz = lijst("Doos", "D", [",".join([*(F(v) for v in b[:6]), "true" if b[6] else "false"]) for b in d["dozen"]])
        la = lijst("Licht", "L", [",".join(F(v) for v in b[:8]) for b in d["lampen"]])
        pl = lijst("Plek", "P", ['"%s",%s' % (k, ",".join(F(x) for x in v[:3])) for k, v in d["plek"].items()])
        bl = lijst("Blad", "B", [",".join([*(F(v) for v in b[:9]), str(int(b[9])), str(int(b[10]))]) for b in d.get("bladen", [])])
        rij.append('{"%s",%s,%s,%s,%s,%s,%s}' % (n, F(d["front"]), F(d["diep"]), dz, la, pl, bl))
    uit.append("constexpr Vorm Vormen[]={\n    %s};" % ",\n    ".join(rij or ['{"",0.f,0.f,nullptr,0,nullptr,0,nullptr,0,nullptr,0}']))
    uit.append("struct Plaats { const char* naam; double x,y,z,yaw; int gebied; };")
    pr, dr, mist = [], [], set()
    for g, d in plan.items():
        if g == "_":
            continue
        mx, my, mz = d["midden"]
        for h in d["huizen"]:
            if h[0] not in vorm:
                mist.add(h[0])
            z = "+%s" % f(h[4]) if len(h) > 4 else ""
            pr.append('{"%s",%s+(%s),%s+(%s),%s%s,%.5f,%s}' % (h[0], mx, f(h[1]), my, f(h[2]), mz, z, math.radians(h[3]), d.get("gebied", g.capitalize())))
        for t in d.get("dingen", []):
            dr.append("{%d,%s+(%s),%s+(%s),%s+(%s),%.5f,%s}" % (KINDS.index(t[0]), mx, f(t[1]), my, f(t[2]), mz, f(t[3]), math.radians(t[4]), f(t[5])))
    uit.append("const Plaats Plaatsen[]={\n    %s};" % ",\n    ".join(pr))
    uit.append("struct Dingetje { int kind; double x,y,z,yaw,reach; };")
    uit.append("const Dingetje Dingetjes[]={\n    %s};" % ",\n    ".join(dr or ["{0,0.,0.,-1000.,0.,0.}"]))
    # what is cut into pieces along a line, with the middle of each; and the red rock as blocks
    st = ROOT / "Art/Dorp/ruw/stukken.json"
    st = json.loads(st.read_text()) if st.exists() else {}
    uit.append("constexpr Stuk StukkenRij[]={\n    %s};" % ",\n    ".join('{"%s",%s,%s,%s}' % (n, *(F(v) for v in p)) for n, p in sorted(st.items())) if st else 'constexpr Stuk StukkenRij[]={{"",0.f,0.f,0.f}};')
    ro = ROOT / "Art/Dorp/ruw/rots.json"
    ro = json.loads(ro.read_text()) if ro.exists() else []
    uit.append("struct Klomp { float x,y,hx,hy,top; };")
    uit.append("constexpr Klomp Rots[]={%s};" % (",".join("{%s}" % ",".join(F(v) for v in b) for b in ro) or "{0.f,0.f,0.f,0.f,-99.f}"))
    # seat walls and rails along the sea (kust.py): from, to, half as thick, foot and top above Ground
    hk = []
    for f_, half, laag, hoog, sleutel in (("boulevard", .24, -.5, .48, "muur"), ("pier", .08, -.1, 1.08, "hek")):
        r_ = ROOT / "Art/Dorp/ruw" / (f_ + ".json")
        for l in (json.loads(r_.read_text())[sleutel] if r_.exists() else []):
            for (x0, y0), (x1, y1) in zip(l[:-1], l[1:]):
                hk.append("{BeachX+%s,BeachY+%s,BeachX+%s,BeachY+%s,%s,%s,%s}" % (F(x0), F(y0), F(x1), F(y1), F(half), F(laag), F(hoog)))
    uit.append("const Hekje HekkenRij[]={\n    %s};" % ",\n    ".join(hk or ["{0.,0.,1.,0.,.1f,-99.f,-98.f}"]))
    # the winding path between the sunflowers, from the middle of the village
    bp = ["{%s,%s,%s,%s}" % (F(q[0]), F(q[1]), F(r_[0]), F(r_[1])) for br, l in plan["zon"]["paden"] if br == 2.2 for q, r_ in zip(l[:-1], l[1:])]
    uit.append("constexpr float BloemPad[][4]={%s};" % ",".join(bp))
    # lamp posts along the paths of the winter village: in turn on both sides, never in a house or on another path
    pp = []
    for g in ("winter",):
        d = plan[g]
        mx, my, mz = d["midden"]
        dicht = []
        for h in d["huizen"]:
            v = vorm.get(h[0])
            if v:
                a = math.radians(h[3])
                dicht.append((h[1] - math.cos(a) * v["diep"] / 2 * .7, h[2] - math.sin(a) * v["diep"] / 2 * .7, a, v["front"] / 2 + .9, v["diep"] / 2 + 1.4))

        def op_pad(x, y, ruim):
            for br, l in d["paden"]:
                for (x0, y0), (x1, y1) in zip(l[:-1], l[1:]):
                    q = max(0, min(1, ((x - x0) * (x1 - x0) + (y - y0) * (y1 - y0)) / max(1e-9, (x1 - x0) ** 2 + (y1 - y0) ** 2)))
                    if math.hypot(x - x0 - (x1 - x0) * q, y - y0 - (y1 - y0) * q) < br / 2 + ruim:
                        return True
            return any(abs(x - a) < c + ruim and abs(y - b) < e + ruim for a, b, c, e in d["pleinen"]) or any(abs(x - a) < c + ruim and abs(y - b) < e + ruim for a, b, c, e in d["vast"])
        for br, l in d["paden"]:
            s_, kant = 7., 1
            for (x0, y0), (x1, y1) in zip(l[:-1], l[1:]):
                L = math.hypot(x1 - x0, y1 - y0)
                ux, uy = (x1 - x0) / L, (y1 - y0) / L
                while s_ < L:
                    for k in (kant, -kant):
                        x, y = x0 + ux * s_ - uy * k * (br / 2 + .42), y0 + uy * s_ + ux * k * (br / 2 + .42)
                        vrij = not op_pad(x, y, .25) and all(math.hypot(x - a, y - b) > 9. for a, b, _ in pp)
                        for a, b, w, hf, hd in dicht:
                            dx, dy = x - a, y - b
                            if abs(dx * math.cos(w) + dy * math.sin(w)) < hd and abs(dx * math.sin(w) - dy * math.cos(w)) < hf:
                                vrij = False
                        if vrij:
                            pp.append((x, y, math.degrees(math.atan2(-ux * k, uy * k))))
                            kant = -k
                            break
                    s_ += 13.
                s_ -= L
        gp = []
        for h, e in plan.items():
            if h == "_":
                continue
            ex, ey, _ = e["midden"]
            geb = e.get("gebied", h.capitalize())
            for br, l in e["paden"]:
                for (x0, y0), (x1, y1) in zip(l[:-1], l[1:]):
                    gp.append("{%s+%s,%s+%s,%s,%s,%s,%s}" % (ex, F((x0 + x1) / 2), ey, F((y0 + y1) / 2), F(math.hypot(x1 - x0, y1 - y0) / 2 + 1), F(br / 2 + 1), F(math.degrees(math.atan2(y1 - y0, x1 - x0))), geb))
            for q in e.get("vlakken", ()):
                x0, x1, y0, y1 = min(v[0] for v in q), max(v[0] for v in q), min(v[1] for v in q), max(v[1] for v in q)
                gp.append("{%s+%s,%s+%s,%s,%s,0.f,%s}" % (ex, F((x0 + x1) / 2), ey, F((y0 + y1) / 2), F((x1 - x0) / 2), F((y1 - y0) / 2), geb))
            for x, y, a, b in e["pleinen"]:
                gp.append("{%s+%s,%s+%s,%s,%s,0.f,%s}" % (ex, F(x), ey, F(y), F(a), F(b), geb))
        uit.append("const Pad Paden[]={%s};" % ",".join(gp))
        uit.append("constexpr Paal Palen[]={%s};" % ",".join("{%s,%s,%s}" % (F(x), F(y), F(h)) for x, y, h in pp))
        print(len(pp), "lamp posts")
    doel = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Source/Eiland/IslandDorpVorm.inl"
    t = "\n".join(uit) + "\n"
    if not doel.exists() or doel.read_text() != t:
        doel.write_text(t)
    print(len(vorm), "vormen,", len(pr), "huizen,", len(dr), "dingen", "| no model yet: " + ", ".join(sorted(mist)) if mist else "")


main()
