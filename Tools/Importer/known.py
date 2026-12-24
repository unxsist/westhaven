"""Which ride is in a download? By what is in it, not by how it is called: many mods carry the name of the car they replace."""
import hashlib, json, re
from pathlib import Path

HERE = Path(__file__).resolve().parent
RIDES = json.loads((HERE / "rides.json").read_text(encoding="utf-8"))
LISTED = {v["id"]: v for v in json.loads((HERE.parent / "Mods" / "vehicles.json").read_text(encoding="utf-8"))}
BY_ID = {r["id"]: r for r in RIDES}

# What a new ride can be: the picture somebody points at -> how it is converted (class), how it drives (style, GenerateMods.py) and what its horn button does.
KINDS = {
    "car": ("car", "family", "Horn"), "fast": ("car", "super", "Horn"), "racing": ("car", "formula", "Horn"), "jeep": ("car", "suv", "Horn"), "police": ("car", "police", "Siren"),
    "kart": ("car", "kart", "Horn"), "quad": ("car", "quad", "Hop"), "motorbike": ("bike", "bike", "Hop"), "van": ("truck", "van", "Horn"), "lorry": ("truck", "truck", "Horn"), "bus": ("truck", "bus", "Horn"),
    "fire": ("truck", "fire", "Hose"), "ambulance": ("truck", "medic", "Siren"), "tractor": ("truck", "tractor", "Horn"), "monster": ("truck", "monster", "Hop"),
    "plane": ("plane", "plane", "Horn"), "airliner": ("plane", "airliner", "Horn"), "fighter": ("plane", "fighter", "Horn"), "heli": ("heli", "heli", "Horn"), "rescueheli": ("heli", "rescue", "Siren"),
    "speedboat": ("boat", "powerboat", "Horn"), "yacht": ("boat", "yacht", "Horn"), "jetski": ("boat", "jetski", "Horn"),
}
# How long such a thing is, in metres. Outside it something went wrong with the measure, or it is another kind.
LONG = {"car": (2.8, 6.5), "fast": (3.6, 5.6), "racing": (3.6, 6.2), "jeep": (3., 6.5), "police": (3.5, 6.5), "kart": (1.2, 3.2), "quad": (1.2, 3.2), "motorbike": (1.4, 3.), "van": (4., 8.), "lorry": (4.5, 20.),
        "bus": (6., 20.), "fire": (5., 15.), "ambulance": (4.5, 8.5), "tractor": (2.5, 8.), "monster": (4., 9.), "plane": (5., 25.), "airliner": (20., 80.), "fighter": (9., 25.), "heli": (6., 22.),
        "rescueheli": (8., 22.), "speedboat": (3.5, 18.), "yacht": (9., 40.), "jetski": (2., 4.5)}


def mark(name):
    return hashlib.sha1(name.lower().encode()).hexdigest()[:8]


def dressed(index):
    """model -> the marks of its own pictures."""
    out = {}
    for folder, items in (index.get("textures") or {}).items():
        bits = folder.replace("\\", "/").rstrip("/").split("/")
        if len(bits) > 1 and bits[-1] == "tex": out.setdefault(bits[-2], set()).update(mark(t["name"]) for t in items if t.get("name"))
    return out


def recognise(index, sums=()):
    """(sure, maybe): [(id, model)] of rides of our list that are certainly in it, and the ids it looks a bit like, best first."""
    have, models = dressed(index), {m["name"]: m for m in index.get("models", [])}
    sure, maybe = [], []
    for ride in RIDES:
        want = set(ride["marks"])
        best = max(((len(want & got) / len(want), name == ride["model"], models.get(name, {}).get("bytes", 0), name) for name, got in have.items() if name in models), default=(0, False, 0, ""))
        told = ride["sum"] in {s[:16] for s in sums}
        if told and ride["model"] in models: sure.append((ride["id"], ride["model"]))
        elif best[0] >= .5: sure.append((ride["id"], best[3]))
        elif best[0] >= .2 or (best[0] > 0 and best[1]): maybe.append((best[0] + .1 * best[1], ride["id"]))
    return sure, [i for _, i in sorted(maybe, reverse=True)][:3]


# A few names that stand for a make in the folder of a mod, and that nobody wants to read as the name of a ride.
NOISE = re.compile(r"(?i)\b(add[- ]?on|replace|fivem|sp|template|unlocked|tuning|hq|els|v?\d+(\.\d+)+|v\d+|(?<!\d)\d \d(?!\d)|final|update|lods?|liver(y|ies)|dlc(packs?)?|by|mod|gta ?v?5?|\d{5,})\b")


def named(files):
    """A first try at a name, from the name of the archive."""
    if not files: return ""
    name = re.sub(r"\.[A-Za-z0-9]{1,4}$", "", files[0].replace("\\", "/").split("/")[0] if "/" in files[0] else files[0])
    name = re.sub(r"^[0-9a-f]{6}[-_]", "", name)          # the site puts a few letters in front
    name = NOISE.sub(" ", re.sub(r"[\[\](){}+_|~-]+", " ", name))
    words = [w for w in name.split() if w]
    return " ".join(w if any(c.isupper() for c in w) or w.isdigit() else w.capitalize() for w in words)[:32].strip()


TYPES = {"PLANE": "plane", "HELI": "heli", "BLIMP": "airliner", "BOAT": "speedboat", "SUBMARINE": "speedboat", "AMPHIBIOUS_AUTOMOBILE": "jeep", "BIKE": "motorbike", "BICYCLE": "motorbike", "QUADBIKE": "quad", "AMPHIBIOUS_QUADBIKE": "quad"}
CLASSES = {"SUPER": "fast", "SPORT": "fast", "OPEN_WHEEL": "racing", "OFF_ROAD": "jeep", "SUV": "jeep", "VAN": "van", "COMMERCIAL": "lorry", "INDUSTRIAL": "lorry", "UTILITY": "lorry", "SERVICE": "bus", "MOTORCYCLE": "motorbike", "MILITARY": "lorry"}


# The colour a maker picked is a number between 0 and 159. Which number is which broad colour, first number of every stretch:
COLOURS = [(0, "#20282d"), (3, "#aeb9bf"), (7, "#59646b"), (11, "#20282d"), (14, "#aeb9bf"), (15, "#20282d"), (17, "#aeb9bf"), (19, "#59646b"), (21, "#20282d"), (23, "#aeb9bf"), (27, "#e2261c"), (36, "#ff8a1f"), (37, "#ffc917"), (38, "#ff8a1f"),
           (39, "#e2261c"), (41, "#ff8a1f"), (42, "#ffc917"), (43, "#e2261c"), (49, "#2fa84f"), (61, "#1f56c4"), (68, "#1ba7b8"), (69, "#1f56c4"), (74, "#1ba7b8"), (75, "#1f56c4"), (78, "#1ba7b8"), (81, "#1f56c4"), (87, "#1ba7b8"), (88, "#ffc917"), (90, "#7b4a24"),
           (91, "#ffc917"), (92, "#2fa84f"), (93, "#f7f7f2"), (94, "#7b4a24"), (106, "#f7f7f2"), (108, "#7b4a24"), (111, "#f7f7f2"), (113, "#7b4a24"), (117, "#aeb9bf"), (118, "#59646b"), (119, "#aeb9bf"), (121, "#f7f7f2"), (123, "#ff8a1f"), (125, "#2fa84f"),
           (126, "#ffc917"), (127, "#1f56c4"), (128, "#2fa84f"), (129, "#7b4a24"), (130, "#ff8a1f"), (131, "#f7f7f2"), (133, "#2fa84f"), (134, "#f7f7f2"), (135, "#ff7fb2"), (138, "#ff8a1f"), (139, "#2fa84f"), (140, "#1f56c4"), (141, "#20282d"), (144, "#2fa84f"),
           (145, "#6b3fc4"), (146, "#1f56c4"), (147, "#20282d"), (148, "#6b3fc4"), (150, "#e2261c"), (151, "#2fa84f"), (153, "#7b4a24"), (155, "#2fa84f"), (156, "#aeb9bf"), (157, "#1f56c4"), (158, "#ffc917"), (160, "")]


def written(raw):
    """Everything the maker wrote down with it."""
    text = ""
    for f in sorted(Path(raw, "_meta").glob("*.meta")) if Path(raw, "_meta").is_dir() else ():
        if f.stat().st_size < 8 << 20: text += f.read_text(encoding="utf-8", errors="replace")
    return text


def colour(model, raw):
    """The colour its maker gave it, or nothing: then it stays as it came."""
    m = re.search(r"(?is)<modelName>\s*%s\s*</modelName>\s*<colors>\s*<Item>\s*<indices[^>]*>\s*(\d{1,3})\b" % re.escape(model), written(raw))
    return [c for first, c in COLOURS if first <= int(m[1])][-1] if m else ""


def guess(index, model, raw, files):
    """Name and kind for a ride that isn't on the list, out of what the maker wrote down with it."""
    text = written(raw)
    here = next((t for t in re.findall(r"(?is)<item>(?:(?!</item>\s*<item>).)*?<modelName>[^<]*</modelName>.*?(?=<modelName>|\Z)", text) if re.search(r"(?i)<modelName>\s*%s\s*<" % re.escape(model), t)), text)
    sort = re.search(r"VEHICLE_TYPE_([A-Z_]+)", here)
    group = re.search(r"\bVC_([A-Z_]+)", here)
    kind = TYPES.get(sort[1]) if sort else None
    words = " ".join([*files, model, here[:0]]).lower()
    if not kind and group: kind = CLASSES.get(group[1])
    if group and group[1] == "EMERGENCY" and kind in (None, "car"):
        kind = "ambulance" if re.search(r"ambu", words) else "fire" if re.search(r"fire|brand|pomp", words) else "police"
    for sign, what in ((r"jet ?ski|waverunner|seadoo", "jetski"), (r"yacht|jacht", "yacht"), (r"tractor|deere|fendt", "tractor"), (r"monster", "monster"), (r"\bkart|gokart", "kart"), (r"\bbus\b|coach", "bus"),
                       (r"ambulan", "ambulance"), (r"fire ?truck|fire ?engine|brandweer", "fire"), (r"police|politie|polizei", "police"), (r"boeing|airbus|a3\d\d", "airliner"), (r"\bf-?\d\d\b|fighter|jet", "fighter")):
        if re.search(sign, words) and (not kind or KINDS[what][0] == KINDS[kind][0] or kind in ("car", "fast", "lorry", "van", "jeep")): kind = what; break
    return named(files), kind or "car"
