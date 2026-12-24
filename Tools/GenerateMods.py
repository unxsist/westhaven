"""Write the tables of imported rides from the converted vehicles in Art/Mods.
Plain Python, no Unreal needed:  python3 Tools/GenerateMods.py [more folders like Art/Mods]
Handling is chosen here so every ride feels like what it is.
  IslandMods.inl      the first series, alphabetical. A save counts on the places: nothing may be added there.
  IslandNewMods.inl   everything that came later, in the order of NEW. Only ever add at the end.
  IslandOwnMods.inl   rides of whoever plays, that are not on our list (Tools/Mods/own.json, written by the importer). At the very end of the table.
  IslandFittings.inl  where wheels, lamps, seats, doors and exhausts sit in each model, metres.
  IslandParts.inl     the meshes that exist.
A model that is not there is no hole: its ride keeps its place with a guessed size, and wears one of our own bodies (IslandStandIn.h).
--mine: for whoever has the game from GitHub. Writes into Source/Eiland/Mine and Art/Mods/ModScales.json, which git leaves alone, and which
the game takes instead of the tables that come with it (Tools/Importer)."""
import json, sys
MINE = "--mine" in sys.argv
sys.argv = [a for a in sys.argv if a != "--mine"]
from pathlib import Path

root = Path(__file__).resolve().parents[1]
mods = root / "Art" / "Mods"

# top speed (m/s), power, grip, agility.
STYLES = {
    "hyper":   (84., 24., 12.2, 1.04),
    "super":   (76., 21.5, 11.6, 1.06),
    "sport":   (64., 18., 10.2, 1.05),
    "formula": (92., 27., 14.5, 1.16),
    "rally":   (58., 17., 9.2, 1.12),
    "police":  (62., 16.5, 9.8, 1.06),
    "family":  (47., 11., 8.8, 1.05),
    "suv":     (48., 12.5, 8., 1.02),
    "pickup":  (46., 12., 7.8, 1.),
    "van":     (41., 10., 7.5, .95),
    "truck":   (36., 8.6, 7.2, .84),
    "bus":     (31., 6.8, 7., .8),
    "monster": (42., 14., 6.6, 1.1),
    "tractor": (22., 8., 7.4, 1.1),
    "kart":    (34., 12., 9.8, 1.32),
    "quad":    (36., 13., 7.6, 1.3),
    "mini":    (50., 13., 9.4, 1.2),
    "classic": (43., 10., 8.6, 1.08),
    "fire":    (42., 10.5, 7.4, .86),
    "medic":   (52., 12.5, 8.2, .98),
    "cruiser": (24., 10., 0., .8),
    "bike":    (58., 17., 9., 1.2),
    "plane":   (60., 14., 0., 1.),
    "jet":     (118., 26., 0., .95),
    "fighter": (150., 34., 0., 1.12),
    "airliner": (96., 19., 0., .82),
    "heli":    (52., 18., 0., 1.),
    "rescue":  (58., 19., 0., .94),
    "powerboat": (39., 19., 0., .96),
    "boat":    (30., 16., 0., 1.),
    "jetski":  (33., 19., 0., 1.25),
    "yacht":   (20., 8., 0., .72),
}
DEFAULT = {"car": "sport", "truck": "truck", "plane": "plane", "heli": "heli", "boat": "boat", "bike": "bike"}
KINDS = {"car": "Car", "truck": "Car", "bike": "Car", "plane": "Plane", "heli": "Heli", "boat": "Boat"}
# id -> (style, trick). Anything not listed takes the default of its class.
CHOICES = {
    "Aventador": ("super", "Horn"),
    "Chiron": ("hyper", "Horn"),
    "McLarenP1": ("hyper", "Horn"),
    "Porsche911": ("sport", "Horn"),
    "RedBullF1": ("formula", "Horn"),
    "Rally": ("rally", "Horn"),
    "Mini": ("mini", "Horn"),
    "Kever": ("classic", "Horn"),
    "GKlasse": ("suv", "Horn"),
    "Raptor": ("pickup", "Horn"),
    "MonsterTruck": ("monster", "Hop"),
    "Tractor": ("tractor", "Horn"),
    "Kart": ("kart", "Horn"),
    "Quad": ("quad", "Hop"),
    "Scania": ("truck", "Horn"),
    "Schoolbus": ("bus", "Horn"),
    "Brandweer": ("fire", "Hose"),
    "Ambulance": ("medic", "Siren"),
    "Politie": ("police", "Siren"),
    "Ecureuil": ("heli", "Siren"),
    "SeaRay": ("cruiser", "Horn"),
    "Waverunner": ("jetski", "Horn"),
    "LaFerrari": ("hyper", "Horn"),
    "Cessna172": ("plane", "Horn"),
    "Gulfstream": ("jet", "Horn"),
    "F16": ("fighter", "Horn"),
    "Boeing747": ("airliner", "Horn"),
    "AW139": ("rescue", "Siren"),
    "Tecnomar": ("powerboat", "Horn"),
    "LadderTruck": ("fire", "Hose"),
    "Borismaster": ("bus", "Horn"),
    "HotRod": ("classic", "Horn"),
    "Canadair": ("plane", "Hose"),
    "Crossmotor": ("quad", "Hop"),
}
# Where the flashing lights sit: ahead of the middle, half their spacing, height. Metres.
BEACONS = {
    "Politie": (-.2, .4, 1.6),
    "Ambulance": (1.35, .62, 2.72),
    "Brandweer": (2.75, .72, 3.02),
    "Ecureuil": (1.3, .55, .62),
    "AW139": (2.4, .8, .7),
}
# Conversions that are not ready for the game. The F-16 came with missiles under its wings.
SKIP = {"F16"}
# Models that are too big for the island at their true size. ImportMods.py reads the same file.
SCALES = json.loads((root / "Tools" / "ModScales.json").read_text(encoding="utf8"))
BUILT_IN = {"Walker", "Sport", "SportGT", "Buggy", "Rio", "Taxi", "Suv", "Van", "Bus", "FireVan", "PoliceSuv",
            "Plane", "Liner", "Chopper", "Balloon", "Boat", "Yacht", "Ferry", "Sail", "Mod"}


# A better body for a ride that was there already: it keeps its place, name, handling and measures.
# body -> (ride, which measure of the ride it is made to fit, metres)
REPLACES = {
    "DaytonaSP3": ("Sport", "wheelbase", 2.82),
    "Jesko": ("SportGT", "wheelbase", 2.82),
    "Stinger": ("Rio", "wheelbase", 2.66),
    "YellowCab": ("Taxi", "wheelbase", 2.66),
    "Wrangler": ("Suv", "wheelbase", 2.98),
    "Sprinter": ("Van", "wheelbase", 3.58),
    "LionsCity": ("Bus", "wheelbase", 5.41),
    "SprinterBrand": ("FireVan", "wheelbase", 3.58),
    "AmarokPolitie": ("PoliceSuv", "wheelbase", 2.98),
    "Cirrus": ("Plane", "length", 7.6),
    "Hornet": ("Liner", "length", 17.),
    "Bell407": ("Chopper", "length", 10.4),
    "Luchtballon": ("Balloon", None, 0.),
    "Niniette": ("Boat", "length", 7.2),
    "SeaRay510": ("Yacht", "length", 14.),
}
# Another colour in the garage than the model came with.
PAINT = {"Kart": "#1FE02F", "Crossmotor": "#1E88FF"}
# The first series, in the order of the table.
FIRST = ("AW139 Ambulance Aventador Boeing747 Brandweer Cessna172 Chiron Ecureuil GKlasse Gulfstream Kart Kever LaFerrari McLarenP1 Mini MonsterTruck Politie "
         "Porsche911 Quad Rally Raptor RedBullF1 Scania Schoolbus SeaRay Tecnomar Tractor Waverunner").split()
# Rides that came after the first series. The order is the order in the saves: add at the end, never in between.
NEW = ["LadderTruck", "Borismaster", "HotRod", "Canadair", "Crossmotor"]


def number(value):
    text = ("%.3f" % value).rstrip("0")
    return text if not text.endswith(".") else text


def triple(values):
    return "{" + ",".join(number(v) for v in values) + "}"


def entry(info):
    ident = info["id"]
    if ident in BUILT_IN or not ident.isalnum():
        raise SystemExit("Vehicle id %r clashes with a built-in name" % ident)
    cls = info.get("class", "car")
    size = float(SCALES.get(ident, 1.))
    style, trick = CHOICES.get(ident, (info.get("style") or DEFAULT.get(cls, "sport"), info.get("trick", "Horn")))
    top, power, grip, agility = STYLES[style]
    wheels = info.get("wheels") or []
    wheelbase = track = radius = rear = third = 0.
    if len(wheels) >= 4:
        xs = sorted((w[0] for w in wheels), reverse=True)
        front, back = xs[0], xs[-1]
        # The model's origin is midway between the first and last axle.
        wheelbase = (front - back) * size
        track = sum(abs(w[1]) for w in wheels) / len(wheels) * 2. * size
        radius = float(info.get("wheel_radius", .34)) * size
        rear = float(info.get("wheel_radius_rear", 0.)) * size
        if abs(rear - radius) < .012:
            rear = 0.
        middle = [x for x in xs if back + .5 < x < front - .5]
        if len(wheels) >= 6 and middle:
            third = sum(middle) / len(middle) * size
    elif len(wheels) == 2 and cls == "bike":
        # Two wheels behind each other. The ride itself knows nothing of balancing: for it they stand half a metre apart.
        wheelbase = abs(wheels[0][0] - wheels[1][0]) * size
        track, radius, rear = .5, float(info["wheel_radius"]) * size, float(info["wheel_radius_rear"]) * size
    # The converter's frame has +Y to the left. The game's +Y is to the right.
    def spot(*names):
        for name in names:
            value = info.get(name)
            if isinstance(value, dict):
                value = value.get("hub") or (value.get("hubs") or [None])[0]
            if value:
                return [value[0] * size, -value[1] * size, value[2] * size]
        return [0., 0., 0.]
    rotor = spot("rotor", "main_rotor", "prop", "propeller")
    tail = spot("tail_rotor", "tailrotor")
    paint = (PAINT.get(info["id"]) or info.get("default_paint") or "#C0C0C0").lstrip("#").lower()
    title = info.get("title", ident).encode("ascii", "ignore").decode().replace('"', "'")
    beacon = BEACONS.get(ident, (.25, .42, min(float(info.get("height", 2.)) * size, 2.6) + .05))
    return '        {"%s","%s","Mod",K::%s,{%s,%s,%s,%s},%s,%s,%s,%s,%s,T::%s,0x%s,true,%s,%s,%s,%s,%s},' % (
        ident, title, KINDS.get(cls, "Car"), number(top), number(power), number(grip), number(agility),
        number(info["length"] * size), number(info["width"] * size), number(wheelbase), number(track), number(radius),
        trick, paint, triple(rotor), triple(tail), number(third), number(rear), triple(beacon))


# The size of a model that is not here, by kind: length, width, wheelbase, track, wheel.
GUESS = {"Car": "4.5,1.9,2.7,1.6,0.34", "Truck": "8.,2.55,5.,2.1,0.5", "Plane": "9.,11.,0.,0.,0.", "Heli": "11.,2.6,0.,0.,0.", "Boat": "7.,2.5,0.,0.,0."}


def absent(ident, listed):
    """The place of a ride whose model nobody has imported here yet: not in the garage."""
    cls = listed.get("class", "car")
    style, trick = CHOICES.get(ident, (DEFAULT.get(cls, "sport"), "Horn"))
    top, power, grip, agility = STYLES[style]
    title = listed.get("title", ident).encode("ascii", "ignore").decode().replace('"', "'")
    return '        {"%s","%s","Mod",K::%s,{%s,%s,%s,%s},%s,T::%s,0x%s,false},' % (
        ident, title, KINDS.get(cls, "Car"), number(top), number(power), number(grip), number(agility),
        GUESS["Truck" if cls == "truck" else KINDS.get(cls, "Car")], trick, (PAINT.get(ident) or listed.get("paint", "#C0C0C0")).lstrip("#").lower())


def read(file):
    return json.loads(file.read_text(encoding="utf8")) if file.exists() else []


HEAD = "// Generated by Tools/GenerateMods.py from Art/Mods/*/manifest.json. Do not edit."
LISTED = {v["id"]: v for v in read(root / "Tools" / "Mods" / "vehicles.json")}
# Rides that are not on our list. The order is the order in which they came: a save counts on it.
OWN = [v["id"] for v in read(root / "Tools" / "Mods" / "own.json")]
found = {}
for folder in [Path(a) for a in sys.argv[1:]] + [mods]:      # what lies here goes before what lies elsewhere
    for manifest in sorted(folder.glob("*/manifest.json")):
        info = json.loads(manifest.read_text(encoding="utf8"))
        if info["id"] not in SKIP:
            # What was put right by hand in the importer goes before what the converter measured.
            spots = manifest.parent / "place.json"
            if spots.exists():
                info.update(json.loads(spots.read_text(encoding="utf8")))
            found[info["id"]] = info

# A replacement gets the size that puts its wheels where the old ones stood.
for ident, (ride, measure, want) in REPLACES.items():
    if ident not in found or not measure:
        continue
    info = found[ident]
    if measure == "wheelbase":
        xs = [w[0] for w in info["wheels"]]
        have = max(xs) - min(xs)
    else:
        have = info["length"]
    SCALES[ident] = round(want / have, 4)
(mods if MINE else root / "Tools").joinpath("ModScales.json").write_text(json.dumps(dict(sorted(SCALES.items())), indent=2) + "\n", encoding="utf8", newline="\n")


def fitting(info):
    """The places in the model, in the frame of the game: ahead, right, up."""
    size = float(SCALES.get(info["id"], 1.))
    spots = info.get("spots") or {}
    def at(*names):
        for name in names:
            v = spots.get(name)
            if v:
                return [v[0] * size, -v[1] * size, v[2] * size]
        return None
    def field(name, *names):
        v = at(*names)
        return ".%s=%s" % (name, triple(v)) if v else None
    out = ['.id="%s"' % info["id"], ".low=" + triple([info["bounds_min"][0] * size, -info["bounds_max"][1] * size, info["bounds_min"][2] * size]),
           ".high=" + triple([info["bounds_max"][0] * size, -info["bounds_min"][1] * size, info["bounds_max"][2] * size])]
    wheels = info.get("wheels") or []
    if len(wheels) >= 2 and info.get("class") in ("car", "truck", "bike"):
        xs = sorted((w[0] for w in wheels), reverse=True)
        front = [w for w in wheels if w[0] > xs[0] - .5]
        back = [w for w in wheels if w[0] < xs[-1] + .5]
        half = lambda ws: sum(abs(w[1]) for w in ws) / len(ws) * size
        radius = float(info["wheel_radius"]) * size
        rear = float(info.get("wheel_radius_rear") or info["wheel_radius"]) * size
        out.append(".axle={%s,%s},.half={%s,%s},.round={%s,%s}" % tuple(number(v) for v in (xs[0] * size, xs[-1] * size, half(front), half(back), radius, rear)))
    for name, names in (("seat", ("seat_dside_f", "seat_f")), ("guest", ("seat_pside_f",)), ("wheel", ("steeringwheel",)), ("head", ("headlight_r", "headlight_l")),
                        ("tail", ("taillight_r", "brakelight_r", "taillight_l")), ("siren", ("siren1", "siren_1"))):
        out.append(field(name, *names))
    pipes = [v for k, v in sorted(spots.items()) if k.startswith("exhaust")][:4]
    if pipes:
        out.append(".pipes=%d,.pipe={%s}" % (len(pipes), ",".join(triple([v[0] * size, -v[1] * size, v[2] * size]) for v in pipes)))
    hubs = (info.get("prop") or {}).get("hubs") or []
    if hubs:
        out.append(".props=%d,.prop={%s}" % (min(4, len(hubs)), ",".join(triple([v[0] * size, -v[1] * size, v[2] * size]) for v in hubs[:4])))
    for name, key in (("rotor", "rotor"), ("fan", "tail_rotor")):
        hub = (info.get(key) or {}).get("hub")
        if hub:
            out.append(".%s=%s" % (name, triple([hub[0] * size, -hub[1] * size, hub[2] * size])))
    doors = info.get("doors") or {}
    for name, key in (("left", "left"), ("right", "right"), ("steer", "steer")):
        if key in doors:
            v = doors[key]["hinge"]
            out.append(".%s=%s" % (name, triple([v[0] * size, -v[1] * size, v[2] * size])))
    if doors:
        out.append(".opens=%d" % {"swing": 1, "scissor": 2, "gull": 3, "slide": 4}.get(info.get("door_style", "swing"), 1))
    return "    {" + ",".join(o for o in out if o) + "},"


lines, later, own, fits, parts, names = [HEAD], [HEAD], [HEAD], [HEAD], [HEAD], []
for ident, info in sorted(found.items()):
    if ident not in FIRST and ident not in NEW and ident not in REPLACES and ident not in OWN:
        raise SystemExit("%s is not in FIRST, REPLACES, NEW or Tools/Mods/own.json: a new ride has to come at the end, or every save shifts" % ident)
    fits.append(fitting(info))
    names.append(ident)
    # The converted set differs per vehicle. A declared mesh must exist in the cook.
    for file in sorted(info["files"].values()):
        stem = Path(file).stem
        if not stem.startswith("SM_" + ident):
            raise ValueError(f"{ident} has an unexpected mesh {file}")
        parts.append(f'    TEXT("{stem}"),')
for order, table in ((FIRST, lines), (NEW, later), (OWN, own)):
    for ident in order:
        if ident in found:
            table.append(entry(found[ident]))
        elif table is own:                               # taken away again: its place stays, so that the rides behind it keep theirs
            table.append(absent(ident, next(v for v in read(root / "Tools" / "Mods" / "own.json") if v["id"] == ident)))
        else:
            table.append(absent(ident, LISTED.get(ident, {})))
            print("note: %s has not been imported here" % ident)
source = root / "Source" / "Eiland"
if MINE:
    source = source / "Mine"
    source.mkdir(exist_ok=True)
for file, text in (("IslandMods.inl", lines), ("IslandNewMods.inl", later), ("IslandOwnMods.inl", own), ("IslandFittings.inl", fits), ("IslandParts.inl", parts)):
    text = "\n".join(text) + "\n"
    if not (source / file).exists() or (source / file).read_text(encoding="utf8") != text:      # the same again: nothing has to be compiled anew
        (source / file).write_text(text, encoding="utf8", newline="\n")
print("MODS", len(names), " ".join(names))
print("still the old body:", " ".join(ride for body, (ride, _, _) in REPLACES.items() if body not in found) or "none")
