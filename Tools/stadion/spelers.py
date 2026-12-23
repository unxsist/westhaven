"""The two teams of the stadium: children like him, in a football kit whose two colours the game chooses, on the skeleton and with the faces of
Tools/hero; and his own match shirt. All of it goes to Art/Stadion:

    blender -b --python Tools/stadion/spelers.py -- [--only s_noor,passen,tabel] [--jobs 4] [--draft] [--look] [--hero <folder of Tools/hero>]

Each child is made in a Blender of its own; then the movements (passen.py) and the table for the game (Source/Eiland/IslandStadionSpelers.inl).
Tools/StadionArt.py puts them in the project.
"""
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def arg(name, default=None, flag=False):
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if flag:
        return name in av
    return av[av.index(name) + 1] if name in av else default


LEVEN = os.path.join(ROOT, "Tools", "hero_leven")            # leven's newer runs, until they are in Tools/hero itself
HERO = arg("--hero", LEVEN if os.path.isdir(LEVEN) else os.path.join(ROOT, "Tools", "hero"))
sys.path[:0] = [HERE, HERO]
OUT = arg("--out", os.path.join(ROOT, "Art", "Stadion"))
DRAFT = arg("--draft", flag=True)


def kit(T, A, B, rig, keeper=False):
    """Shirt with broad stripes from top to bottom, shorts, long socks and boots. A: the first colour, B: the second. A calm field on the back for the number."""
    import numpy as np

    import geo
    import outfits as O
    from geo import capsule, smax, smin
    from paint import Mat, dab
    from rig import SIDES
    from wear import WHITE, cotton, drape, kneefolds, line, plus, ribs, weave
    K, J, F = T.k, T.J, T.F
    nylon = O.nylon

    def sd(P, N, o):
        for e, s in SIDES:
            d, out = O.legline(T, P, N, e)
            line(o, np.where(out, d, 1), 0.0085 * K, (1, 1, 1), region="B")
            O.seam(o, np.where(P[:, 0] * s > 0, P[:, 2] - (J["knee_" + e][2] + 0.062 * K), 1), 0.0014 * K, 0.35)
    T.legs(nylon("A", detail=sd, rough=0.62), grow=0.0175 * K, end="short", disp=lambda e: plus(kneefolds(rig, e, stack=False, h=0.0034), drape(0.0020 * K, 22, 4)), hollow=0.014 * K, endz=J["knee_l"][2] + 0.052 * K)

    def shirt(P, N, o):
        # The stripes, the band of a goalkeeper and the calm field on the back are not painted here: M_Speler draws them from the place on the body, sharp from any distance.
        for e, s in SIDES:
            t, dy, out, near = O.sleeve(T, P, N, e)
            line(o, np.where(near & O.armside(T, P, e), t - (0.086 if not keeper else 0.200) * K, 1), 0.0060 * K, (1, 1, 1), region="B")
        O.armseams(T, P, o)
    m = nylon("A", detail=shirt, rough=0.66, bump=weave(0.0040, 0.0001))
    t = T.top(m, grow=0.0135 * K, hem=T.zh - 0.016 * K, sleeve="long" if keeper else "short", disp=plus(O.trunkfolds(T, T.zh, 1.0), drape(0.0024 * K, 16, 7)), sdisp=lambda e: drape((0.0020 if keeper else 0.0013) * K, 30, 3), sleeve_end=0.0 if keeper else 0.100 * K,
              sgrow=0.0135 * K if keeper else 0.0200 * K, wall=0.0085)
    O.collar(T, nylon("B"), h=0.011, r=0.0535, lean=14, thick=0.0042, zoff=-0.006)
    O.neckhole(T, 0.046)
    A.sculpt(F, 0.0028 * K, 6400)
    T.field()

    def shoe(P, N, o):
        for e, s in SIDES:
            an = J["ankle_" + e]
            for c in (0.0, 0.012, 0.024):
                d = (P[:, 1] - an[1] + 0.030 * K + c * K) + 0.6 * (P[:, 2] - 0.035 * K)
                line(o, np.where((P[:, 0] * s > 0) & (np.abs(N[:, 0]) > 0.35) & (P[:, 2] < 0.066 * K), d, 1), 0.0030 * K, WHITE, region=None)
    m = Mat((1, 1, 1), 0.40, 0.0, "C", detail=shoe, grain=0.03)
    T.shoes(m, Mat((0.95, 0.95, 0.94), 0.5), cap=None, lace=Mat((0.95, 0.95, 0.93), 0.85), trim=m.but(rgb=(0.85, 0.85, 0.85), detail=None), sole_h=0.015)
    for e, s in SIDES:
        an, kn = J["ankle_" + e], J["knee_" + e]
        cf = kn + (an - kn) * 0.30 + [0, 0.006 * K, 0]

        def sk(P, N, o, an=an, kn=kn):
            for c in (0.034, 0.050):
                line(o, P[:, 2] - (kn[2] - c * K), 0.0048 * K, (1, 1, 1), region="B")
        r = rig.r
        top = kn[2] - 0.020 * K
        T.F.add(lambda P, an=an, cf=cf, kn=kn: smax(smin(capsule(P, kn + [0, 0.004 * K, 0], cf + [0, 0.005 * K, 0], r["knee"] + 0.0075 * K, r["calf"] + 0.0085 * K), capsule(P, cf + [0, 0.005 * K, 0], an, r["calf"] + 0.0085 * K, r["ankle"] + 0.0090 * K), 0.012 * K), P[:, 2] - top, 0.006 * K),
                np.minimum(an, kn) - 0.07 * K, np.maximum(an, kn) + 0.07 * K, cotton(region="A", detail=sk, bump=ribs(an, kn, 0.005, 0.0004)), tag="sock", bias=0.0005)
    if keeper:
        O.gloves(A, B, rig, region=None, rgb=(0.96, 0.96, 0.95), F=T.F, line_=(0.95, 0.40, 0.08))
    A.sculpt(T.F, 0.0021 * K, 3800, density=1.05)
    if not keeper:
        O.hands(A, B, rig, O.skin_mat(), cut=0.050, what="arm", dens=0.95)
    O.bare_legs(A, B, rig, O.skin_mat(), cut=0.165, dens=0.7, low=0.205, hem=0.052)
    return [round(float(x) * 100, 3) for x in (0.066 * K, T.zn - 0.168 * K, 0.072 * K)]              # centimetres: half as wide, the middle above the ground, half as high


def team():
    """Who they are: name, hair, skin, colour of the hair, eyes, freckles. The goalkeeper is the last one."""
    import heads
    import town as W
    boy, girl = W.BOYL, W.GIRLL
    return {
        "s_noor": dict(hair=heads.ponytail, tints=(W.L1, W.BLOND, (.20, .42, .62)), look=dict(girl, freckles=1, seed=131), shoe=(.98, .32, .10)),
        "s_sami": dict(hair=heads.curly, tints=(W.M1, W.BLACK, (.26, .16, .09)), look=dict(boy, seed=132), shoe=(.12, .62, .95)),
        "s_jayden": dict(hair=heads.buzz, tints=(W.D1, W.BLACK, (.22, .12, .07)), look=dict(boy, lips=0.6, seed=133), shoe=(.96, .85, .10)),
        "s_lisa": dict(hair=heads.plaits, tints=(W.L2, W.BROWN, (.24, .40, .24)), look=dict(girl, seed=134), shoe=(.95, .30, .62)),
        "s_teun": dict(hair=heads.spiky, tints=(W.L1, W.RED, (.25, .45, .35)), look=dict(boy, freckles=1, seed=135), shoe=(.30, .82, .28)),
        "s_kim": dict(hair=heads.bob, tints=(W.M1, W.BLACK, (.22, .12, .07)), look=dict(girl, seed=136), shoe=(.94, .94, .92)),
        "s_zoe": dict(hair=heads.afro, tints=(W.D2, W.BLACK, (.22, .12, .07)), look=dict(girl, lips=0.9, seed=137), shoe=(.98, .50, .08)),
        "s_daan": dict(hair=heads.short, tints=(W.L2, W.BLOND, (.22, .44, .62)), look=dict(boy, seed=138), shoe=(.10, .10, .12)),
        "s_keep": dict(hair=heads.short, tints=(W.L1, W.DARKB, (.24, .40, .24)), look=dict(boy, seed=139), shoe=(.10, .10, .12), keeper=True),
        "s_keepster": dict(hair=heads.wavy, tints=(W.M2, W.DARKB, (.26, .16, .09)), look=dict(girl, seed=140), shoe=(.95, .95, .93), keeper=True),
    }


LODS = (0.42, 0.14)


def make(name):
    import asset
    import paint
    import people as Pe
    import studio
    from wear import Tailor
    studio.reset()
    lods = () if DRAFT else LODS
    if name == "o_shirt":                                  # his own, on the bones of the hero
        import hero
        import outfits as O
        r, B = hero.rig()
        A = asset.Asset(name, r, 512 if DRAFT else 2048)
        back = kit(Tailor(r), A, B, r)
        A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=0.008)
        A.build().write(OUT, lods, dict(kind="child", back=back, tints=[(.05, .05, .055), (.95, .95, .94), (.12, .13, .15), O.SKIN]))
        return
    import town
    if name == "o_zebra":                                  # the mascot (zebra.py): its own colours, nothing is dyed
        import hero
        import zebra
        r, _ = hero.rig()                                  # on the bones of the hero: then it can do all he can, also together with him (EnlivenMate, IslandDuo.h)
        A = asset.Asset(name, r, 512 if DRAFT else 1024)
        zebra.build(A, r, DRAFT)
        A.build().write(OUT, lods, dict(kind="child", back=[6.6, -50.0, 1.0], tints=[(.05, .05, .055), (.95, .95, .94), (.5, .5, .5), (.9, .7, .6)]))
        print(f"SPELER {name}: {A.tris()} triangles", flush=True)
        return
    p = team()[name]
    r, B = town.rig("child")
    A = asset.Asset(name, r, 512 if DRAFT else 1024)
    tints = (*p["tints"], (.9, .9, .9))
    Pe.headed(A, r, dict(shape={}, look=p["look"], tints=tints, hair=p["hair"], hairvox=0.0030, strands=dict(per=2, longer=(0.0, 0.12))))
    A.dye = [None, None, p["shoe"], p["tints"][0]]
    back = kit(Tailor(r), A, B, r, bool(p.get("keeper")))
    A.shade = paint.Shade([q["field"] for q in A.pieces if q["field"]], voxel=0.010)
    A.build()
    A.write(OUT, lods, dict(kind="child", back=back, tints=[(.05, .05, .055), (.95, .95, .94), (.5, .5, .5), p["tints"][0]], hairtint=p["tints"][1], keeper=bool(p.get("keeper"))))
    print(f"SPELER {name}: {A.tris()} triangles", flush=True)


def mirrored(M, info, names):
    """The same with the other foot: every bone does what its opposite did, seen in a mirror. The figures at rest are the same left and right."""
    import numpy as np

    import rig as R
    other = [R.BI.get(b[:-2] + ("_r" if b.endswith("_l") else "_l") if b[-2:] in ("_l", "_r") else b, i) for i, b in enumerate(R.BONES)]
    S = np.diag([-1.0, 1.0, 1.0])
    at, rows = len(M), [M]
    for n in names:
        c = next(x for x in info if x["name"] == n)
        A = M[c["first"]:c["first"] + c["frames"] + 1][:, other]
        B = np.empty_like(A)
        B[..., :3] = S @ A[..., :3] @ S
        B[..., 3] = A[..., 3] * [-1.0, 1.0, 1.0]
        rows.append(B)
        info.append(dict(c, name=n + "l", first=at))
        at += len(B)
    return np.concatenate(rows), info


def moves():
    """The table of movements, once for the children of the teams and once, row for row the same, on the bones of the hero himself."""
    import hero
    import town
    bake_for("speler", town.rig("child")[0])
    bake_for("held", hero.rig()[0])


def bake_for(who, r):
    import clips as C
    import numpy as np

    import asset
    import passen
    M, info = C.bake(r, passen.PASSEN)
    M = C.tuck(M, r)
    M, info = mirrored(M, info, ("pass", "schot"))
    e = C.write_exr(os.path.join(OUT, who + "_bones.exr"), C.to_unreal(M))
    np.save(os.path.join(asset.work(OUT), who + "_bones.npy"), M.astype(np.float32))
    for c in info:
        c.pop("marks", None)
        if c["over"] > 0.03:
            print(f"SPELER {c['name']}: a hand or foot falls {c['over'] * 100:.1f} cm short", flush=True)
    with open(os.path.join(OUT, who + "_clips.json"), "w") as f:
        json.dump(dict(clips=info, rows=len(M)), f, indent=1)
    print(f"SPELER {who}: {len(info)} movements, {len(M)} rows, off by {e:.2g}", flush=True)


def tabel():
    import numpy as np

    import rig as R
    import table
    with open(os.path.join(OUT, "speler_clips.json")) as f:
        J = json.load(f)
    M = np.load(os.path.join(OUT, "work", "speler_bones.npy"))
    parts = []
    for n in list(team()) + ["o_shirt", "o_zebra"]:
        if not os.path.exists(os.path.join(OUT, n + ".json")):
            print("SPELER not there yet: " + n, flush=True)
            continue
        s = table.read(OUT, n)
        lo, hi = table.moving(OUT, n, M[::3])
        low, high = table.unreal(lo, hi)
        parts.append(dict(id=n, bones="hero" if n.startswith("o_") else "speler", back=s["back"], tints=s["tints"], hairtint=s.get("hairtint"), keeper=bool(s.get("keeper")), neck=[round(float(x) * q, 3) for x, q in zip(s["neck"], (100, -100, 100))] if s.get("neck") else None,
                          lods=[x["mesh"] for x in s["lods"]], glass=s["glass"], strands=s.get("strands", False), low=low, high=high, tris=s["tris"]))
    with open(os.path.join(OUT, "spelers.json"), "w") as f:
        json.dump(dict(parts=parts, head_bone=R.BI["head"], neck_bone=R.BI["neck"], clips=J["clips"], rows=J["rows"]), f, indent=1)
    cam = lambda s: s[:1].upper() + s[1:]  # noqa: E731
    L = ["// Made by Tools/stadion/spelers.py. Do not edit by hand.", "// The two teams of the stadium: who there are, and the rows of their movements (30 a second).", "#pragma once", '#include "CoreMinimal.h"', "", "namespace IslandSpelers", "{",
         "enum class EPas : uint8 { " + ", ".join(cam(c["name"]) for c in J["clips"]) + ", Count };", "struct FRows { int16 First,Frames; bool Loop; float Speed; };                 // metres a second", "static const FRows Rows[int(EPas::Count)]={"]
    for c in J["clips"]:
        L.append("    {%d,%d,%s,%s},          // %s" % (c["first"], c["frames"], "true" if c["loop"] else "false", table.num(c["speed"] or 0), c["name"]))
    L += ["};", "struct FKind { const TCHAR* Mesh; bool bKeeper; };", "static const FKind Kinds[]={"]
    for p in parts:
        if p["id"].startswith("s_"):
            L.append(f'    {{TEXT("/Game/Stadion/Meshes/SM_{p["id"]}.SM_{p["id"]}"),{"true" if p["keeper"] else "false"}}},')
    L += ["};", "}"]
    with open(os.path.join(ROOT, "Source", "Eiland", "IslandStadionSpelers.inl"), "w", newline="\n") as f:
        f.write("\n".join(L) + "\n")
    print(f"SPELER table: {len(parts)} parts", flush=True)


def look(names):
    """Pictures: every movement as a row, and everybody from two sides. Art/Stadion/kijk."""
    import json as js

    import numpy as np

    import proof
    import studio
    P = os.path.join(OUT, "kijk")
    os.makedirs(P, exist_ok=True)
    J = js.load(open(os.path.join(OUT, "speler_clips.json")))
    M = np.load(os.path.join(OUT, "work", "speler_bones.npy")).astype(float)
    who = [n for n in team() if os.path.exists(os.path.join(OUT, n + ".json"))]
    if not names or "wie" in names:
        studio.reset()
        studio.gpu()
        q = [w for w in who]
        for i, n in enumerate(q):
            for j, y in enumerate((-24, 158)):
                proof.show(OUT, n, [(.05, .05, .055), (.95, .95, .94), (.5, .5, .5), (.9, .7, .6)] if i % 2 == 0 else [(.95, .40, .05), (.10, .16, .42), (.5, .5, .5), (.9, .7, .6)], M=M[20], at=((i - (len(q) - 1) / 2) * 0.85, 0, -1.5 * j), yaw=y)
        proof.sheet(os.path.join(P, "wie.png"), 0.86 * len(q), 1.45, -1.6, res=300 * len(q), samples=24)
    want = [c for c in J["clips"] if not names or c["name"] in names]
    for s in range(0, len(want), 6):
        studio.reset()
        studio.gpu()
        z = 0.0
        for c in want[s:s + 6]:
            z -= 1.75
            for i in range(9):
                t = round(i * c["frames"] / 9) if c["loop"] else round(i * (c["frames"] - 1) / 8)
                proof.show(OUT, who[(s + i) % len(who)] if len(who) > 3 else who[0], None, M=M[c["first"] + t], at=((i - 4) * 1.15, 0, z), yaw=-68 if c["name"] not in ("zwaai", "klap", "kring", "wijs", "dans", "sta", "keeper", "beker") else -20)
            proof.label(f"{c['name']}  ({c['frames']})", (-4.4, 0, z + 1.55), 0.09)
        proof.sheet(os.path.join(P, f"passen_{s // 6 + 1}.png"), 10.6, 0.05, z - 0.15, res=2400, samples=12)
    print("SPELER pictures in " + P, flush=True)


def run(names, jobs):
    import threading

    import bpy
    env = dict(os.environ, OMP_NUM_THREADS="2", OPENBLAS_NUM_THREADS="2")
    keep = [x for x in ("--draft",) if x in sys.argv] + ["--hero", HERO, "--out", OUT]
    q, live, bad, t0 = list(names), [], [], time.time()
    while q or live:
        while q and len(live) < jobs:
            n = q.pop(0)
            p = subprocess.Popen([bpy.app.binary_path, "-b", "--factory-startup", "-t", "2", "--python", os.path.abspath(__file__), "--", "--worker", n] + keep, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env, encoding="utf8", errors="replace",
                                 creationflags=getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
            p.name, p.t, p.buf = n, time.time(), []
            p.th = threading.Thread(target=lambda p=p: p.buf.extend(p.stdout))
            p.th.start()
            live.append(p)
        for p in list(live):
            if p.poll() is not None:
                p.th.join()
                txt = "".join(p.buf)
                ok = "SPELER DONE" in txt
                print(f"SPELER {'ok ' if ok else 'BAD'} {p.name} {time.time() - p.t:.0f} s", flush=True)
                if not ok:
                    bad.append(p.name)
                    print(txt[-2500:], flush=True)
                live.remove(p)
        time.sleep(0.2)
    print(f"SPELER parts in {time.time() - t0:.0f} s, failed: {bad or 'none'}", flush=True)
    return bad


def main():
    os.makedirs(OUT, exist_ok=True)
    w = arg("--worker")
    if w:
        make(w)
        print("SPELER DONE", flush=True)
        return
    only = (arg("--only") or "").split(",") if arg("--only") else None
    names = [n for n in list(team()) + ["o_shirt", "o_zebra"] if not only or n in only]
    bad = run(names, int(arg("--jobs", 2))) if names else []
    if not only or "passen" in only:
        moves()
    if not only or "tabel" in only:
        tabel()
    if only and "o_zebra" in only:
        import numpy as np

        import zebra
        with open(os.path.join(OUT, "speler_clips.json")) as f:
            zebra.look(OUT, np.load(os.path.join(OUT, "work", "held_bones.npy")).astype(float), json.load(f)["clips"])
    if arg("--look", flag=True):
        look([x for x in only or [] if x not in ("passen", "tabel", "look") and not x.startswith(("s_", "o_"))])
    print("SPELERS READY" if not bad else "SPELERS FAILED", flush=True)


if __name__ == "__main__":
    main()
