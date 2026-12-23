"""The importer with everything heavy pretended: no Unreal, no Blender, no download. For the tests, and to look at the page on any PC:

    python Tools/Importer/tests/pretend.py [--slow 1.0] [--without blender,unreal] [--port 8912]

It works in a folder of its own that goes away again. The downloads it understands are made by make_mod() below; there is nothing in
them but a few words. What the pretended Blender gives back is a box on wheels."""
import io, json, os, re, shutil, struct, sys, tempfile, time, webbrowser, zipfile, zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]


def flag(name, other):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else other


# ---- downloads
def make_mod(model, textures, meta="", folder="addon/"):
    """A zip like the ones people share, with invented files in it."""
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(folder + model + ".yft", "PRETEND " + model + " " * 4000)
        z.writestr(folder + model + ".ytd", json.dumps(textures))
        if meta: z.writestr(folder + "vehicles.meta", meta)
        z.writestr(folder + "readme.txt", "hello")
        z.writestr(folder + "setup.exe", b"MZ never started")
    return out.getvalue()


def textures_of(ident):
    return ["pretend_%s_%d" % (ident.lower(), i) for i in range(8)]


# ---- pretended programs: python pretend.py --as <decoder|blender|build> ...
def png(path, w, h, pixel):
    rows = b"".join(b"\0" + b"".join(bytes(pixel(x, y)) for x in range(w)) for y in range(h))
    chunk = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def block(low, high, colour):
    """Six sides, twelve triangles, twenty bytes a corner."""
    out = bytearray()
    for axis in range(3):
        for end in (0, 1):
            a, b = (axis + 1) % 3, (axis + 2) % 3
            corner = []
            for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
                p = [0., 0., 0.]
                p[axis], p[a], p[b] = (low, high)[end][axis], (low, high)[u][a], (low, high)[v][b]
                corner.append(p)
            n = [0, 0, 0]
            n[axis] = 127 if end else -127
            for i in (0, 1, 2, 0, 2, 3): out += struct.pack("<3f4B4b", *corner[i], *colour, 255, *n, 0)
    return bytes(out)


def pretend_decoder(source, out):
    models, textures = {}, {}
    for f in sorted(Path(source).rglob("*")):
        if f.suffix == ".yft":
            text = f.read_bytes()
            if text.startswith(b"LOCKED"): print("RPF-LOCKED", f.name)
            elif text.startswith(b"PRETEND"): models[f.stem] = len(text)
            else: print("YFT-ERROR", f.name)
        if f.suffix == ".meta":
            (Path(out) / "_meta").mkdir(parents=True, exist_ok=True)
            shutil.copy(f, Path(out) / "_meta" / ("00_" + f.name))
    for f in Path(source).rglob("*.ytd"):
        if f.stem in models: textures[str(Path(out) / f.stem / "tex").replace("\\", "/")] = [{"name": n} for n in json.loads(f.read_text())]
    Path(out).mkdir(parents=True, exist_ok=True)
    (Path(out) / "index.json").write_text(json.dumps({"models": [{"name": m, "bytes": n, "files": []} for m, n in models.items()], "textures": textures, "log": []}))
    time.sleep(SLOW * 1.5)
    print("models:", *models)


def pretend_blender(args):
    script = next(a for a in args if a.endswith(".py"))
    rest = args[args.index("--") + 1:]
    if script.endswith("build_vehicle.py"):
        c = json.loads(Path(rest[0]).read_text(encoding="utf-8"))
        if c["model"] == "impossible": print("Traceback: a shape nobody understands"); return 3
        out = Path(c["out"])
        out.mkdir(parents=True)
        for i in range(10):
            print("[build %5.1fs] step %d" % (i, i), flush=True)
            time.sleep(SLOW * .5)
        long = 4.4 * c["options"].get("scale", 1.)
        wheels = [[1.3, .75, .32], [1.3, -.75, .32], [-1.3, .75, .32], [-1.3, -.75, .32]] if c["class"] in ("car", "truck") else []
        man = {"id": c["id"], "title": c["title"], "class": c["class"], "source_url": c["source_url"], "author": c["author"], "model": c["model"], "length": long, "width": 1.8, "height": 1.5, "bounds_min": [-long / 2, -.9, .1], "bounds_max": [long / 2, .9, 1.6],
               "default_paint": c["default_paint"], "default_paint2": c["default_paint2"], "wheel_radius": .32, "wheels": wheels, "wheel_names": ["lf", "rf", "lr", "rr"][:len(wheels)], "spots": {} if c["model"].startswith("odd") else {"seat_dside_f": [.1, .35, .6]}, "materials": [],
               "files": {"body": "SM_%s.fbx" % c["id"], "low": "SM_%s_Low.fbx" % c["id"]}, "triangles": {"body": 24}, "options": c["options"]}
        (out / "manifest.json").write_text(json.dumps(man))
        print("[build  10.0s] done", c["id"])
    elif script.endswith("picture.py"):
        out = Path(rest[0])
        man = json.loads((out / "manifest.json").read_text())
        c = [int(man["default_paint"].lstrip("#")[i:i + 2], 16) for i in (0, 2, 4)]
        parts = {"body": block(man["bounds_min"], [man["bounds_max"][0], .9, .95], c) + block([-1.2, -.75, .95], [.8, .75, 1.6], [40, 70, 90]), "wheel": block([-.3, -.1, -.3], [.3, .1, .3], [25, 30, 34])}
        head = {"id": man["id"], "size": [man["length"], 1.8, 1.5], "low": man["bounds_min"], "high": man["bounds_max"], "class": man["class"], "parts": [{"name": n, "corners": len(b) // 20} for n, b in parts.items()],
                "at": [{"part": "body", "at": [0, 0, 0], "turned": False}] + [{"part": "wheel", "at": w, "turned": w[1] < 0} for w in man["wheels"]]}
        text = json.dumps(head).encode()
        text += b" " * (-(len(text) + 4) % 4)
        (out / "turn.bin").write_bytes(struct.pack("<I", len(text)) + text + b"".join(parts.values()))
        inside = lambda x, y: 8 < x < 292 and 70 < y < 140 or 70 < x < 220 and 22 < y < 80
        white = lambda x, y: 0 < x < 299 and 62 < y < 148 or 62 < x < 228 and 14 < y < 80
        png(out / "card.png", 300, 150, lambda x, y: (*c, 255) if inside(x, y) else (255, 255, 255, 255) if white(x, y) else (255, 255, 255, 0))
        time.sleep(SLOW)
    elif script.endswith("Outline.py"):
        Path(rest[1]).write_text("// outline of %s\n" % " ".join(sorted(p.parent.name for p in Path(rest[0]).glob("*/manifest.json"))))
        print("WROTE")
    return 0


def pretend_build(root, archive):
    say = lambda *w: (print(*w, flush=True), time.sleep(SLOW * .12))
    say("Building EilandEditor...")
    for i in range(1, 9): say("[%d/8] Compile Module.Eiland.%d.cpp" % (i, i))
    say("LogPython: importing")
    for i in range(8): say("LogPython: MODS")
    say("Building Eiland...")
    for i in range(1, 9): say("[%d/8] Compile Module.Eiland.%d.cpp" % (i, i))
    for i in range(1, 25): say("LogCook: Display: Cooked packages %d Packages Remain %d Total 24" % (i, 24 - i))
    say("********** STAGE COMMAND STARTED **********")
    if (Path(root) / "fail-the-build").exists(): print("LogStaticMesh: Error: /Game/Island/Mods/Mini/SM_Mini is broken"); return 1
    to = Path(root) / archive.replace("\\", "/") / "Windows"
    (to / "Eiland").mkdir(parents=True)
    (to / "Eiland.exe").write_text("new game")
    return 0


# ---- the pretended PC
def ready(root, slow=0., without=()):
    """A folder that looks like the repository, and the importer's own modules pointed at it. Gives (pc, known, shop) back."""
    global SLOW
    SLOW = slow
    root = Path(root)
    for d in ("Tools/Mods", "Source/Eiland", "Art/Ready", "Art/Hero", "Art/Stad", "Art/Mods", "Tools/Importer"): (root / d).mkdir(parents=True, exist_ok=True)
    for f in ("Tools/GenerateMods.py", "Tools/ModScales.json", "Tools/Mods/vehicles.json"): shutil.copy(REPO / f, root / f)
    for f in ("IslandSim.cpp", "IslandWorld.cpp", "IslandOutline.cpp", "IslandWagens.inl"): (root / "Source" / "Eiland" / f).write_text('{"Sport","Sportwagen"}\n', encoding="utf-8")
    os.environ["WESTHAVEN_ROOT"] = str(root)
    os.environ["PRETEND_SLOW"] = str(slow)
    sys.path.insert(0, str(HERE.parent))
    import pc, known, shop
    me = [sys.executable, str(HERE / "pretend.py"), "--as"]
    there = {"unreal": True, "studio": True, "blender": True, "dotnet": True, "decoder": True, "art": True, "built": False, "free": 200., **{w: False for w in without if w}}
    pc.look = lambda: dict(there)
    pc.free = lambda path: 200 << 30
    pc.unreal = lambda: root / "UE" if there["unreal"] else None
    pc.blender = lambda: root / "blender" if there["blender"] else None

    def get_blender(say=lambda a, b: None):
        for i in range(20): say(i * 20, 390); time.sleep(slow * .4)
        there["blender"] = True
    pc.get_blender = get_blender

    def get_art(say=lambda a, b: None):
        for i in range(40): say(i, 40); time.sleep(slow * .4)
        there["art"], there["art_gb"] = True, 0
    import getart
    if "art-" in without: there["art"], there["art_gb"] = False, 2.6             # "art-": not there, but it can be fetched
    getart.really_get, getart.get = getart.get, get_art
    pc.get_decoder = lambda say=None: [*me, "decoder"]
    for r in known.RIDES: r["marks"] = [known.mark(t) for t in textures_of(r["id"])]
    real = shop.Shop.run

    def run(self, command, **more):
        c = [str(x) for x in command]
        if c[0] == str(root / "blender"): c = [*me, "blender", *c[1:]]
        elif c[0] == "powershell": c = [*me, "build", str(root), c[c.index("-Archive") + 1]]
        return real(self, c, **more)
    shop.Shop.run = run
    shop.Shop.play = lambda self: print("would start the game", flush=True)
    webbrowser.open = lambda url: print("would open", url, flush=True)
    return pc, known, shop


if __name__ == "__main__":
    SLOW = float(os.environ.get("PRETEND_SLOW", "0"))
    if "--as" in sys.argv:
        what, rest = sys.argv[sys.argv.index("--as") + 1], sys.argv[sys.argv.index("--as") + 2:]
        sys.exit(pretend_decoder(*rest) if what == "decoder" else pretend_blender(rest) if what == "blender" else pretend_build(*rest))
    folder = tempfile.mkdtemp(prefix="pretend-")
    try:
        os.environ["WESTHAVEN_PORT"] = flag("--port", "8912")
        ready(folder, float(flag("--slow", "1")), flag("--without", "").split(","))
        for i, r in enumerate(("Mini", "LaFerrari", "Boeing747")): (Path(folder) / ("%s.zip" % r)).write_bytes(make_mod(r.lower(), textures_of(r)))
        print("downloads to drop:", folder, flush=True)
        home = Path(folder) / "Saved" / "Importer"            # the bars know how long it takes
        home.mkdir(parents=True)
        (home / "shop.json").write_text(json.dumps({"times": {"make": 8 * SLOW, "first": 7 * SLOW, "round": 7 * SLOW}}))
        sys.argv += ["--no-window"]
        import importer
        importer.main()
    finally: shutil.rmtree(folder, ignore_errors=True)
