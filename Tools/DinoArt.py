"""Put the dinosaurs and what stands on their island in the project: /Game/Generated/Dino.

Runs inside the Unreal editor, after ImportHero.py (it borrows its functions and its material M_Hero):
    UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript "-script=<project>/Tools/DinoArt.py" -nullrhi -unattended ...
It reads Art/Dino/dino_*.json and the files named there (made by Tools/dino/build.py and Tools/dino/props.py). Only what changed is imported again
(DINO_AGAIN=1: everything). The bones are not rows of a file: the game works them out in every picture (IslandDinoBody.cpp) and puts them in a texture.
Ready when the log says EILAND_DINO_READY.
"""
import json
import os
from pathlib import Path

import unreal as u

HERE = Path(__file__).resolve()
ART = HERE.parents[1] / "Art" / "Dino"
text = HERE.with_name("ImportHero.py").read_text(encoding="utf8")
text = text[:text.rindex("\nmain()")]
text = text.replace('DEST = "/Game/Generated/Hero"', 'DEST = "/Game/Generated/Dino"').replace('ART / "hero.json"', 'BEASTS / "beasts.json"')
assert "BEASTS /" in text and "/Game/Generated/Dino" in text, "ImportHero.py changed: look at DinoArt.py again"
parts = []
for f in sorted(ART.glob("dino_*.json")):
    p = json.loads(f.read_text(encoding="utf8"))
    if p.get("kind") == "dino":                            # room for every pose: neck up, head down, wings up
        lo, hi = p["low"], p["high"]
        r = max(hi[1], -lo[1], hi[0]) * 105.0
        up = hi[2] * 145.0
        p["low"], p["high"] = (-r * .8, -r, -.30 * up), (r * .8, r, up)
        if p["id"] == "dino_ptero":
            p["low"], p["high"] = (-420.0, -420.0, -120.0), (420.0, 420.0, 640.0)
    else:
        p["low"], p["high"] = (0.0, 0.0, 0.0), (0.0, 0.0, 0.0)
    p["glass"], p["bones"] = False, "dino"
    p["tints"] = (p.get("tints") or []) + [[0.5, 0.5, 0.5]] * (4 - len(p.get("tints") or []))
    parts.append(p)
(ART / "beasts.json").write_text(json.dumps({"parts": parts, "head_bone": 5}), encoding="utf8")
H = {"__file__": str(HERE.with_name("ImportHero.py")), "__name__": "hero_tools", "BEASTS": ART}
os.environ["HERO_ART"] = str(ART)
if os.environ.get("DINO_AGAIN"):
    os.environ["HERO_AGAIN"] = "1"
exec(compile(text, "ImportHero.py", "exec"), H)            # noqa: S102
del os.environ["HERO_ART"]
load, lib = H["load"], H["lib"]
plain = H["texture"]
bones = load("/Game/Generated/Hero/Textures/T_hero_bones")
solid = load("/Game/Generated/Hero/Materials/M_Hero")
if not bones or not solid:
    raise RuntimeError("ImportHero.py has to run first")
H["texture"] = lambda file, name, kind: bones if kind == "bones" else plain(file, name, kind)
for d in ("Textures", "Materials", "Meshes"):
    lib.make_directory(f"/Game/Generated/Dino/{d}")
bad = []
for p in parts:
    # A big animal keeps its fine shape longer: it fills the picture from far away.
    H["SCREEN"] = (1.0, 0.34, 0.13, 0.045) if p.get("kind") == "dino" else (1.0, 0.20, 0.07, 0.03)
    try:
        H["part"](p, solid, None, None)
    except Exception as e:  # noqa: BLE001
        if p.get("kind") != "dino" and "bones did not come through" in str(e):     # a thing has no bones: the engine leaves those empty sets out
            continue
        bad.append(p["id"])
        u.log_error(f"DINO {p['id']}: {e}")
if lib.does_directory_exist("/Game/Generated/Dino/_in"):
    lib.delete_directory("/Game/Generated/Dino/_in")
if bad:
    raise RuntimeError(f"DINO parts that failed: {bad}")
u.log(f"EILAND_DINO_READY {len(parts)} parts {H['count']}")
exec(compile(HERE.with_name("DinoLava.py").read_text(encoding="utf-8"), "DinoLava.py", "exec"), {"__name__": "lava"})      # noqa: S102
