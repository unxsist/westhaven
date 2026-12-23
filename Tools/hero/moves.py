"""Only the movements again: the bones of the hero, his friends and the town, without making a single model.

    blender -b --python Tools/hero/moves.py -- [--only hero,kees,man] [--art <folder with the models>] [--out <folder>]

About a minute. For whoever changed clips.py, more.py, the clips in people.py, or how the solver in rig.py bends an arm. It writes
hero_bones.exr, char_<n>_bones.exr, town_<kind>_bones.exr and Source/Eiland/IslandPoses.inl, and checks first that every clip still has the
same rows and speed as the tables of the game (IslandHero.inl, IslandTownsfolk.inl). When that is not so: build.py --only clips,poses,table,town.
"""
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.dirname(os.path.dirname(HERE))


def arg(name, default=None):
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    return av[av.index(name) + 1] if name in av else default


OUT = arg("--out", os.path.join(ROOT, "Art", "Hero"))
ART = arg("--art", OUT)


def same(who, info, old):
    a, b = [{k: c.get(k) for k in ("name", "first", "frames", "loop", "speed")} for c in info], [{k: c.get(k) for k in ("name", "first", "frames", "loop", "speed")} for c in old]
    if len(a) > len(b) and a[:len(b)] == b:
        print(f"{who}: new at the end: {[(c['name'], c['first'], c['frames'], c['loop'], c['speed']) for c in a[len(b):]]}", flush=True)
        return
    if a != b:
        n = [(x, y) for x, y in zip(a, b) if x != y][:3]
        raise RuntimeError(f"{who}: the clips are no longer as long as the game thinks: {n or (len(a), len(b))}. Use build.py")


def main():
    import clips as C
    import hero
    import more
    import people
    import poses
    import town
    only = (arg("--only") or "").split(",") if arg("--only") else None
    want = lambda n: not only or n in only  # noqa: E731
    os.makedirs(os.path.join(OUT, "work"), exist_ok=True)
    read = lambda n: json.load(open(os.path.join(ART, n)))  # noqa: E731
    done = []
    if want("hero"):
        M, info = C.bake(hero.rig()[0], C.HERO + more.HERO)
        old = read("hero_clips.json")
        same("hero", info, old["clips"])
        e = C.write_exr(os.path.join(OUT, "hero_bones.exr"), C.to_unreal(M))
        np.save(os.path.join(OUT, "work", "hero_bones.npy"), M.astype(np.float32))
        poses.main(OUT, ROOT)
        done.append(("hero", e))
    for n in people.PEOPLE:
        if want(n):
            r = people.rig(n)[0]
            M, info = C.bake(r, people.clips_of(n))
            same(n, info, read(f"char_{n}_clips.json")["clips"])
            done.append((n, C.write_exr(os.path.join(OUT, f"char_{n}_bones.exr"), C.to_unreal(C.tuck(M, r)))))
    for n in ("man", "woman", "child"):
        if want(n):
            r = town.rig(n)[0]
            M, info = C.bake(r, more.TOWN)
            same(n, info, read("town.json")["clips"][n])
            done.append((n, C.write_exr(os.path.join(OUT, f"town_{n}_bones.exr"), C.to_unreal(C.tuck(M, r)))))
    print("HERO MOVES READY: " + ", ".join(f"{n} (off by {e:.1g})" for n, e in done), flush=True)


if __name__ == "__main__":
    main()
