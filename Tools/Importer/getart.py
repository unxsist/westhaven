"""The art of the game: islands, houses, people, animals, sounds. Too big for the code, so it stands beside it, in the releases of this repository.

    python Tools/Importer/getart.py        fetches what is missing or new. Tools/GetArt.ps1 finds a Python for you; the importer has a button for it.

art.json says which parts there are and what every part is to the last letter. A broken download goes on where it stopped. Nothing lands
outside Art/. A file you made or changed yourself isn't lost: it moves to Saved/Importer/gone/art before ours takes its place."""
import json, os, sys, time, zipfile, zlib
from pathlib import Path, PurePosixPath
import pc
from unpack import Trouble, far, move

ART, PLACED, LAID_ASIDE = pc.ROOT / "Art", pc.HOME / "art.json", pc.HOME / "gone" / "art"
LIST = Path(__file__).with_name("art.json")


def read(path, otherwise):
    try: return json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError): return otherwise


def keep(placed):
    PLACED.parent.mkdir(parents=True, exist_ok=True)
    fresh = PLACED.with_name(PLACED.name + ".new")
    fresh.write_text(json.dumps(placed), encoding="utf-8")
    move(fresh, PLACED)


def parts(): return read(LIST, {}).get("parts", [])
def missing(): return (lambda have: [p for p in parts() if have.get(p["name"]) != p["sha256"]])(read(PLACED, {}).get("parts", {}))
def whole(): return bool(parts()) and not missing()
def gigabytes(): return round(sum(p["bytes"] for p in missing()) / 1e9, 1)


def crc(path):
    n = 0
    with open(far(path), "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""): n = zlib.crc32(block, n)
    return n


def inside(name):
    """Only a plain path in Art/, whatever the zip says."""
    p = PurePosixPath(name)
    if p.is_absolute() or "\\" in name or ":" in name or ".." in p.parts or not p.parts: raise Trouble("unsafe")
    return ART.joinpath(*p.parts)


def place(pack, part, placed, say=lambda done: None):
    """Unpacks one part. placed["files"] remembers what is ours: [checksum, size, time]."""
    ours, now, done = placed.setdefault("files", {}), set(), 0

    def untouched(name, to):
        if name not in ours: return False
        s = os.stat(far(to))
        return [s.st_size, s.st_mtime_ns] == ours[name][1:3]

    def aside(name, to):
        gone = LAID_ASIDE.joinpath(*PurePosixPath(name).parts)
        os.makedirs(far(gone.parent), exist_ok=True)
        move(to, gone)

    with zipfile.ZipFile(pack) as z:
        for e in z.infolist():
            if e.is_dir(): continue
            to = inside(e.filename)
            now.add(e.filename)
            done += e.file_size
            if os.path.exists(far(to)):
                mine = untouched(e.filename, to)
                if (ours[e.filename][0] if mine else crc(to)) == e.CRC:
                    s = os.stat(far(to))
                    ours[e.filename] = [e.CRC, s.st_size, s.st_mtime_ns, part["name"]]
                    continue
                if not mine: aside(e.filename, to)
            os.makedirs(far(to.parent), exist_ok=True)
            fresh = to.with_name(to.name + ".new")
            with z.open(e) as a, open(far(fresh), "wb") as b:
                for block in iter(lambda: a.read(1 << 20), b""): b.write(block)
            move(fresh, to)
            s = os.stat(far(to))
            ours[e.filename] = [e.CRC, s.st_size, s.st_mtime_ns, part["name"]]
            say(done)
    for name in [n for n, f in ours.items() if f[3] == part["name"] and n not in now]:          # what the game no longer uses
        to = inside(name)
        if os.path.exists(far(to)):
            if untouched(name, to): os.unlink(far(to))
        del ours[name]


def get(say=lambda done, whole: None):
    """Everything that is missing or new. say hears how far it is; unpacking counts as a fifth of the way."""
    todo, base = missing(), read(LIST, {}).get("from", "")
    if not parts(): raise Trouble("noart")
    need = sum(p["unpacked"] for p in todo) + max((p["bytes"] for p in todo), default=0) + 2 * pc.GB
    pc.HOME.mkdir(parents=True, exist_ok=True)
    if pc.free(pc.HOME) < need: raise Trouble("disk", need=round(need / pc.GB + .5))
    placed, before, all_of_it = read(PLACED, {}), 0, sum(p["bytes"] for p in todo) * 1.25 or 1
    keep(placed)                                                  # from now on it counts what we placed, not that there is a folder
    for p in todo:
        pack = pc.download("%s/%s/%s" % (base, p["release"], p["file"]), pc.HELPERS_AT / "down" / p["file"], p["bytes"], p["sha256"], lambda done, _: say(before + min(done, p["bytes"]), all_of_it), "art", room=1.2)
        try: place(pack, p, placed, lambda done: say(before + p["bytes"] * (1 + .25 * done / max(1, p["unpacked"])), all_of_it))
        finally: keep(placed)
        placed.setdefault("parts", {})[p["name"]] = p["sha256"]
        keep(placed)
        pack.unlink()
        before += p["bytes"] * 1.25


def main():
    if not parts(): return print("There is no art to fetch yet. See the README.")
    if whole(): return print("Everything is there.")
    print("%.1f GB to fetch. You can stop at any moment: the next time it goes on." % gigabytes(), flush=True)
    seen = [0.]

    def say(done, whole):
        if time.time() - seen[0] > 2: seen[0] = time.time(); print("  %3d%%" % (100 * done / whole), flush=True)
    try: get(say)
    except Trouble as t:
        print({"disk": "The disk is too full: make %s GB free and start this again." % t.words.get("need"), "internet": "The internet gave up. Start this again, it goes on where it was."}.get(t.key, "That went wrong (%s). Start this again." % t.key))
        return 1
    print("Done. Everything is in Art.")


if __name__ == "__main__": sys.exit(main())
