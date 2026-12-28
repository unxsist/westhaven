"""Writes Tools/SeatsWagens.json for the view from the seat (stuur, notes/stuur-wiel.md 01:25) out of Art/Wagens/parts.json. python3 Tools/wagens/stoelen.py
Metres in the ride: ahead, right, up. eye: his eyes; dials: middle, the way they face, width, height; beside: the second; tilt: how far down he looks by himself."""
import json, math
from pathlib import Path
root = Path(__file__).resolve().parent.parent.parent
known = json.loads((root / "Art" / "Wagens" / "parts.json").read_text())
ROOM = dict(Car="Kampeerbus Tuktuk Dragster Zilverpijl", Truck="Roadtrain Mijntruck Maaidorser Popcornwagen Hotdogwagen Pistenbully Rupsauto Treintje Spuitwagen Harmonicabus", Plane="Stuntjet Zweefvliegtuig", Boat="Sleepboot",
            Heli="Luchtschip Schotel", Bars="Motor Sneeuwscooter Scooter Bakfiets Tandem Ballonquad Zijspan")
ROOM["Truck"] += " Blokkenwagen"
ROOM["Heli"] += " Blokkenrobot"
ROOM = {i: r for r, l in ROOM.items() for i in l.split()}
OPEN = {"Spuitwagen", "Dragster", "Zilverpijl", "Treintje", "Tuktuk"}                # no roof over his head, or an open side: the rain does not drum
TILT = dict(Spuitwagen=-10, Harmonicabus=-9, Skateboard=-13, Surfplank=-13, Rolschaatsen=-10, Jetpack=-12, Tapijt=-13, Monowiel=-5, Luchtschip=-10, Sleepboot=-9, Mijntruck=-12, Roadtrain=-9, Drone=-12, Schotel=-12, Deltavlieger=-14, Gyrocopter=-12, Dubbeldekker=-6, Stuntjet=-7, Vikingschip=-6)
out, r3 = {}, lambda v: [round(float(a), 3) for a in v]
for id, k in known.items():
    if "|" in id:
        continue
    p = k["places"]
    x, y, z, back, wheel, stands = p["seat"][:6]
    room = ROOM.get(id, "Open")
    if id in OPEN:
        room = "Open"
    one = dict(own=False, room=room, eye=r3((x + .06 - .010 * back * .5, y, z + (1.22 if stands else .72))), tilt=TILT.get(id, dict(Bars=-14, Truck=-9, Car=-8, Plane=-7, Boat=-8, Heli=-9).get(room, -10)))
    # The two or three biggest dials in front of him become one lit panel.
    D = [d for d in p.get("dials", []) if d[0][0] > x and abs(d[0][1] - y) < .6]
    if D:
        big = max(d[2] for d in D)
        D = [d for d in D if d[2] > big * .8]
        n = len(D)
        mid = [sum(d[0][i] for d in D) / n for i in range(3)]
        way = [sum(d[1][i] for d in D) / n for i in range(3)]
        l = math.sqrt(sum(a * a for a in way))
        way = [a / l for a in way]
        wide = min(.34, max(.13, max(d[0][1] for d in D) - min(d[0][1] for d in D) + 2.2 * big))
        one["dials"] = r3([m + w * .012 for m, w in zip(mid, way)]) + r3(way) + [round(wide, 3), round(wide * .42, 3)]
        one["pod"] = 1
    g = p.get("guests")
    if g:
        one["beside"] = r3((g[0][0], g[0][1], g[0][2] + (1.22 if "Stand" in str(g[0][4]) else .72)))
    out[id] = one
# Where his drawn head is only Tests/Oog.cpp knows: eyes that ogen.py put there stay. After a seat has moved: ogen.py again.
have = root / "Tools" / "SeatsWagens.json"
for i, v in (json.loads(have.read_text()) if have.exists() else {}).items():
    if i in out and "eye" in v: out[i]["eye"] = v["eye"]
(root / "Tools" / "SeatsWagens.json").write_text("{\n" + ",\n".join(' %s: %s' % (json.dumps(i), json.dumps(v)) for i, v in out.items()) + "\n}\n")
print(len(out), "rides", sum("dials" in v for v in out.values()), "with dials", sum("beside" in v for v in out.values()), "with a second place")
# ---- And the same places as rows for the tables of leven (IslandSeats.inl, IslandGrips.inl, IslandGuests.inl): one #include line at the end of each.
f = lambda v: ("%.3f" % float(v)).rstrip("0").rstrip(".").replace("-0.", "-.").replace("0.", ".", 1) if abs(float(v)) < 1 and abs(float(v)) > .0005 else ("%.3f" % float(v)).rstrip("0") if abs(float(v)) > .0005 else "0."
g_ = lambda v: f(v) + "f"
seats, grips, guests = [], [], []
# Where he really sits (Tests/Zit.cpp nearer, seat): a boy of 1.30 reaches 45 cm. Place, how far he leans back, stands. Take a row out when the wheel of that model comes nearer to its seat.
SIT = dict(Motor=(-0.195, 0, 0.785, 4, 0), Badkuip=(-0.1, 0, 0.4, 14, 0), Bed=(-0.03, 0, 0.665, 6, 0), Hovercraft=(-0.36, -0.34, 0.965, 8, 0), Scooter=(-0.235, 0, 0.795, 2, 0), Hondenslee=(-2.57, 0, 0.062, 0, 1), Zwaan=(-0.25, -0.22, 0.4, 8, 0), Kajak=(-0.06, 0, 0.08, 6, 0), Sleepboot=(1.15, 0, 2.31, 0, 1), Deltavlieger=(0.3, 0, 0.72, 10, 0), Luchtschip=(1.62, 0, 1.63, 0, 1), Schotel=(-0.14, 0, 1, 14, 0), Zijspan=(-0.24, -0.46, 0.83, 3, 0), Tuktuk=(0.1, 0, 0.63, 6, 0), Monowiel=(-0.06, 0, 0.82, 4, 0), Bakfiets=(-0.5, 0, 0.755, 0, 0), Tandem=(0.23, 0, 0.795, 0, 0))
# The balls of his feet, in the frame of the ride (some of the models gave them from the seat): ahead, half the distance between them, up, knees out.
# Where a hand closes round it: a paddle and the rope of a sledge are bars that lie, the ears of the hopping ball are held from outside.
HAND = dict(Kajak=("Bars", 0.24, 0, 0.52, 0.31), Slee=("Bars", 0.115, 0, 0.635, 0.07), Skippybal=("Levers", 0.265, 0, 1.08, 0.215))
FOOT = dict(Luchtschip=(0, 0, 0, 0), Sleepboot=(0, 0, 0, 0), Hondenslee=(-2.55, 0.27, 0.062, 0.3), Monowiel=(0.18, 0.22, 0.42, 0.8), Skippybal=(0.1, 0.44, 0.68, 1.3), Bakfiets=(-0.36, 0.14, 0.27, 0.9), Badeend=(1.1, 0.2, 2.2, 0.7), Dragster=(-0.58, 0.1, 0.4, 0), Zilverpijl=(-0.2, 0.1, 0.42, 0), Kampeerbus=(1.6, 0.1, 0.61, 0), Treintje=(-0.84, 0.1, 0.87, 0), Roadtrain=(0.66, 0.1, 1.44, 0), Mijntruck=(2.96, 0.1, 3.61, 0), Maaidorser=(1.91, 0.1, 1.94, 0), Popcornwagen=(1.05, 0.1, 0.63, 0), Hotdogwagen=(1.02, 0.1, 0.82, 0), Bank=(0.48, 0.1, 0.63, 0.4), Winkelwagen=(0.24, 0.09, 0.56, 0.6), Schoen=(-0.16, 0.1, 0.54, 0), Zeilwagen=(0.1, 0.08, 0.3, 0.7), Bobslee=(0.36, 0.12, 0.28, 0.5), Pistenbully=(1.18, 0.1, 1.49, 0), Rupsauto=(1.17, 0.1, 0.87, 0), Zwaan=(0.3, 0.1, 0.3, 0), Kajak=(0.36, 0.1, 0, 0.8), Catamaran=(-0.46, 0.12, 0.45, 0.5), Vleugelboot=(0.45, 0.1, 0.61, 0), Moerasboot=(0.36, 0.1, 1, 0.5), Vikingschip=(-4.14, 0.12, 1.34, 0.5), Zweefvliegtuig=(1.48, 0.1, 0.5, 0.4), Deltavlieger=(0.76, 0.12, 0.4, 0.6), Gyrocopter=(0.92, 0.11, 0.46, 0.4), Stuntjet=(2.08, 0.12, 1.42, 0.4), Drone=(0.38, 0.1, 0.42, 0.5), Schotel=(0.36, 0.1, 0.74, 0.5), Tandem=(0.36, 0.134, 0.3, 0.8), Spuitwagen=(0.9, 0.1, 1.11, 0), Harmonicabus=(3.82, 0.1, 0.94, 0))
for id, k in known.items():
    if "|" in id:
        continue
    p = k["places"]
    x, y, z, back, wheel, stands = p["seat"][:6]
    b = lambda v: "true" if v else "false"
    if id in SIT:
        x, y, z, back, stands = SIT[id]
    seats.append('{"%s",%s,%s,%s,%s,%s,%s}' % (id, f(x), f(y), f(z), b(wheel or bool(p.get("grasp"))), b(stands), f(back)))
    h = p.get("grasp")
    if h:
        kind, hx, hy, hz, half, tilt, fx, fy, fz, out_ = h
        fx, fy, fz, out_ = FOOT.get(id, (fx, fy, fz, out_))
        kind, hx, hy, hz, half = HAND.get(id, (kind, hx, hy, hz, half))
        if id == "Catamaran":
            kind, hx, hy, hz, half = "Stick", -.70, -.14, .83, .03      # the sheet in his right hand (its end in vier.py has to come to (-.72, -.15, .82))
        grips.append('    {"%s",EGrasp::%s,%s},' % (id, kind, ",".join(g_(v) for v in (hx, hy, hz, half, tilt, fx, fy, fz, out_))))
    for n, g in enumerate(p.get("guests", [])[:3], 1):
        how = {"Sits": "Sits", "Stands": "Stands", "Behind": "Behind"}.get(g[4], "Perch")
        row = '{"%s",%d,%s,EGuest::%s}' % (id, n, ",".join(f(v) for v in g[:4]), how)
        guests.append("SatAside(%s,%s)" % (row, f(g[5])) if abs(g[5]) > .1 else row)
src = root / "Source" / "Eiland"
note = "// Written by Tools/wagens/stoelen.py out of the models of round six: %s\n"
(src / "IslandWagensSeats.inl").write_text(note % "where he sits. Included at the end of IslandSeats.inl." + ",\n".join(seats) + "\n")
(src / "IslandWagensGrips.inl").write_text(note % "what he holds. Included at the end of IslandGrips.inl." + "\n".join(grips) + "\n")
(src / "IslandWagensGuests.inl").write_text(note % "the second, third and fourth. Included at the end of IslandGuests.inl." + ",\n".join(guests) + "\n")
print(len(seats), "seats", len(grips), "grips", len(guests), "guests")
