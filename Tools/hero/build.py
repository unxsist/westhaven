"""Rebuilds everything the hero needs: the one command.

    blender -b --python Tools/hero/build.py                         all of it (about 15 minutes on 16 threads)
    blender -b --python Tools/hero/build.py -- --only hat_cap,clips a few things
    options: --jobs N (processes side by side), --draft (half-size textures, no lower levels), --out <folder>, --look (a picture of each part)

Parts are made in their own Blender processes; then the bone textures (clips), the table for the game and the proof sheets.
"""
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.dirname(os.path.dirname(HERE))


def arg(name, default=None, flag=False):
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if flag:
        return name in av
    return av[av.index(name) + 1] if name in av else default


OUT = arg("--out", os.path.join(ROOT, "Art", "Hero"))
DRAFT = arg("--draft", flag=True)


def parts():
    import heads
    import outfits
    out = ["head_" + n for n in heads.HEADS] + ["outfit_" + n for n in outfits.OUTFITS]
    for mod, pre, tab in (("hats", "hat_", "HATS"), ("people", "char_", "PEOPLE"), ("sea", "sea_", "SEA"), ("town", "town_", "TOWN"), ("town", "hold_", "PROPS"), ("gear", "gear_", "GEAR"), ("pak", "pak_", "PAK")):
        try:
            m = __import__(mod)
        except ImportError:
            continue
        out += [pre + (n if isinstance(n, str) else "-".join(n)) for n in getattr(m, tab)]
    return out


def make(name):
    """One part, in this process."""
    import asset
    import paint
    import studio
    studio.reset()
    kind, n = name.split("_", 1)
    size = lambda s: s // 2 if DRAFT else s  # noqa: E731
    lods = () if DRAFT else (0.45, 0.16)
    if kind in ("head", "outfit", "hat"):
        import hero
        rig, B = hero.rig()
        if kind == "head":
            import heads
            A = asset.Asset(name, rig, size(2048))
            heads.head(A, rig, n)
            info = dict(tints=heads.HEADS[n][3])
            vox = 0.006
        elif kind == "outfit":
            import outfits
            A = asset.Asset(name, rig, size(2048))
            info = outfits.OUTFITS[n][0](rig, B, A) or {}
            info["tints"] = outfits.OUTFITS[n][1]
            vox = 0.008
        else:
            import hats
            A = asset.Asset(name, rig, size(hats.HATS[n].get("size", 2048)))
            hats.hat(A, rig, n)
            info = dict(tints=hats.HATS[n]["tints"], hide=hats.HATS[n]["hide"])
            vox = 0.006
        A.shade = paint.Shade([p["field"] for p in A.pieces if p["field"]], voxel=vox)
        A.build().write(OUT, lods, info)
    elif kind == "char":
        import people
        people.make(n, OUT, size, lods)
    elif kind in ("town", "hold"):
        import town
        (town.make if kind == "town" else town.makeprop)(n, OUT, size, lods)
    elif kind == "gear":
        import gear
        gear.make(n, OUT, size, lods)
    elif kind == "pak":                              # his three suits
        import pak
        pak.make(n, OUT, size, lods)
    else:
        import sea
        sea.make(n, OUT, size, lods)
    if arg("--look", flag=True):
        import proof
        proof.look(OUT, name)


def run(jobs, names):
    import bpy
    extra = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    keep = [x for x in extra if x in ("--draft", "--look")]
    q, live, bad, t0 = list(names), [], [], time.time()
    env = dict(os.environ, OMP_NUM_THREADS="2", OPENBLAS_NUM_THREADS="2")
    while q or live:
        while q and len(live) < jobs:
            n = q.pop(0)
            p = subprocess.Popen([bpy.app.binary_path, "-b", "--factory-startup", "-t", "2", "--python", os.path.abspath(__file__), "--", "--worker", n, "--out", OUT] + keep, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, text=True, env=env, encoding="utf8", errors="replace", creationflags=getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
            p.name, p.t = n, time.time()
            import threading
            p.buf = []
            p.th = threading.Thread(target=lambda p=p: p.buf.extend(p.stdout))
            p.th.start()
            live.append(p)
        for p in list(live):
            if p.poll() is not None:
                p.th.join()
                txt = "".join(p.buf)
                ok = "HERO DONE" in txt
                print(f"HERO {'ok ' if ok else 'BAD'} {p.name} {time.time() - p.t:.0f} s", flush=True)
                if not ok:
                    bad.append(p.name)
                    print(txt[-2500:], flush=True)
                live.remove(p)
        time.sleep(0.2)
    print(f"HERO parts finished in {time.time() - t0:.0f} s, failed: {bad or 'none'}", flush=True)
    return bad


def main():
    os.makedirs(OUT, exist_ok=True)
    w = arg("--worker")
    if w:
        make(w)
        print("HERO DONE", flush=True)
        return
    only = arg("--only")
    names = parts()
    late = ["strands", "clips", "poses", "table", "town", "pak", "proof"]
    if only:
        want = only.split(",")
        names = [n for n in names if n in want or n.split("_")[0] in want]
        late = [x for x in late if x in want]
    if "--late" in sys.argv:                          # only the steps after the parts
        names = []
    bad = run(int(arg("--jobs", max(2, (os.cpu_count() or 4) // 2))), names) if names else []
    for x in late:
        __import__(x).main(OUT, ROOT)
    if bad:
        sys.exit(1)


if __name__ == "__main__":
    main()
