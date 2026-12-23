"""Opens an archive that somebody downloaded, without trusting it.

Nothing in it is ever started. Only the few kinds of files a vehicle is made of come out, each into a numbered folder of its own, so
no name inside the archive decides where a file lands on this PC. Archives inside archives are opened the same way, three deep at most.
Whatever is wrong is a Trouble with a key; the page has a sentence for each key (web/words.js)."""
import os, re, shutil, subprocess, sys, time, zipfile
from pathlib import Path

WANTED = (".rpf", ".yft", ".ytd", ".meta")
WANTED_NAMES = ("content.xml", "setup2.xml")
INSIDE = (".zip", ".rar", ".7z", ".oiv")
MB = 1 << 20
MAX_FILES = 20000            # names in one archive
MAX_ONE = 2048 * MB          # one file, unpacked
MAX_ALL = 6144 * MB          # everything together, unpacked
MAX_RATIO = 400              # unpacked against packed, once it is more than 200 MB: a zip bomb is thousands
MAX_DEEP = 3
HIDDEN = {"creationflags": 0x08000000} if os.name == "nt" else {}      # no black window


class Trouble(Exception):
    def __init__(self, key, **words):
        super().__init__(key)
        self.key, self.words = key, words


def far(path):
    """Windows stops at 260 letters unless a path is written like this."""
    path = os.path.abspath(str(path))
    return "\\\\?\\" + path if os.name == "nt" and not path.startswith("\\\\") else path


def move(src, to, patience=8.):
    """os.replace, but patient: on Windows a virus scanner, the search index or our own page may just be looking at one of the two."""
    end, nap = time.time() + patience, .02
    while True:
        try: return os.replace(far(src), far(to))
        except PermissionError:
            if time.time() > end: raise
            time.sleep(nap)
            nap = min(.4, nap * 1.6)


def kind(path):
    """What a file is by its first bytes, whatever its name says."""
    with open(far(path), "rb") as f:
        head = f.read(512)
    if head[:4] in (b"PK\x03\x04", b"PK\x05\x06"): return "zip"
    if head[:4] == b"Rar!": return "rar"
    if head[:6] == b"7z\xbc\xaf\x27\x1c": return "7z"
    if head[:4] in (b"7FPR", b"RPF7"): return "rpf"
    if head[:4] in (b"7CSR", b"RSC7"): return "piece"
    if head[:2] == b"MZ": return "program"
    start = head.lstrip(b"\xef\xbb\xbf \r\n\t").lower()
    if start.startswith((b"<!doctype html", b"<html")): return "page"
    if not head: return "nothing"
    return "other"


def tidy(name):
    """The name of an entry with every trick taken seriously. Raises when it points out of the folder; '' when it's better left alone."""
    name = name.replace("\\", "/")
    parts = [p for p in name.split("/") if p not in ("", ".")]
    if name.startswith("/") or re.match(r"[A-Za-z]:", name) or ".." in parts:
        raise Trouble("unsafe")
    if not parts or any(ord(c) < 32 for c in name): return ""
    last = parts[-1]
    if ":" in last or last != last.rstrip(". ") or re.match(r"(?i)(con|prn|aux|nul|com\d|lpt\d)(\.|$)", last): return ""
    return "/".join(parts)


def wanted(name):
    low = name.rsplit("/", 1)[-1].lower()
    return low.endswith(WANTED) or low in WANTED_NAMES


def inside(name):
    return name.lower().endswith(INSIDE)


def plain(name):
    """A file name that is safe on every disk. The converter goes by the name, so it stays as it is where it can."""
    return re.sub(r"[^A-Za-z0-9._+() -]", "_", name.rsplit("/", 1)[-1])[-120:]


class Budget:
    """What may still come out. Shared by an archive and everything inside it."""
    def __init__(self, packed):
        self.files, self.bytes, self.packed = 0, 0, max(1, packed)

    def file(self, size):
        self.files += 1
        if self.files > MAX_FILES: raise Trouble("toobig")
        if size > MAX_ONE: raise Trouble("toobig")

    def take(self, size):
        self.bytes += size
        if self.bytes > MAX_ALL or (self.bytes > 200 * MB and self.bytes > self.packed * MAX_RATIO): raise Trouble("toobig")


def place(dest, count, name):
    folder = Path(dest) / ("%04d" % count)
    os.makedirs(far(folder), exist_ok=True)
    return folder / plain(name)


def from_zip(path, dest, budget, tick):
    out = []
    with zipfile.ZipFile(far(path)) as z:
        entries = z.infolist()
        if len(entries) > MAX_FILES: raise Trouble("toobig")
        for e in entries:
            name = tidy(e.filename)
            if (e.external_attr >> 16) & 0o170000 == 0o120000: raise Trouble("unsafe")
            if e.is_dir() or not name or not (wanted(name) or inside(name)): continue
            if e.flag_bits & 1: raise Trouble("password")
            budget.file(e.file_size)
            to = place(dest, budget.files, name)
            with z.open(e) as src, open(far(to), "wb") as f:
                while True:
                    part = src.read(MB)
                    if not part: break
                    budget.take(len(part))          # what really comes out, not what the archive says
                    f.write(part)
            out.append((name, to))
            tick()
    return out


def seven(exe, *args, timeout=900):
    return subprocess.run([str(exe), *map(str, args)], capture_output=True, stdin=subprocess.DEVNULL, timeout=timeout, **HIDDEN)


def listing(exe, path):
    """The names in a .rar or .7z, before anything comes out."""
    r = seven(exe, "l", "-slt", "-sccUTF-8", "-p-", "--", path)
    text, said = r.stdout.decode("utf-8", "replace"), (r.stdout + r.stderr).decode("utf-8", "replace").lower()
    if "wrong password" in said or "encrypted archive" in said: raise Trouble("password")
    if r.returncode > 1 or "----------" not in text: raise Trouble("broken")
    for block in text.split("----------", 1)[1].replace("\r", "").split("\n\n"):
        e = dict(l.split(" = ", 1) for l in block.split("\n") if " = " in l)
        if "Path" in e: yield e


def from_seven(exe, path, dest, budget, tick):
    names, size = [], 0
    for e in listing(exe, path):
        name = tidy(e["Path"])
        attributes = e.get("Attributes", "")
        if e.get("Symbolic Link") or e.get("Hard Link") or re.search(r"(^|\s)l[rwx-]{9}", attributes): raise Trouble("unsafe")
        if e.get("Folder") == "+" or attributes.startswith("D") or not name or not (wanted(name) or inside(name)): continue
        if e.get("Encrypted") == "+": raise Trouble("password")
        budget.file(int(e.get("Size") or 0))
        size += int(e.get("Size") or 0)
        names.append((name, e["Path"]))
    if not names: return []
    budget.take(size)
    raw = Path(dest) / ("r%d" % budget.files)
    os.makedirs(far(raw), exist_ok=True)
    chosen = Path(dest) / ("r%d.txt" % budget.files)
    chosen.write_text("\n".join(p for _, p in names) + "\n", encoding="utf-8")
    p = subprocess.Popen([str(exe), "x", "-y", "-bd", "-p-", "-scsUTF-8", "-spd", "-snl-", "-o" + far(raw), "-i@" + str(chosen), "--", str(path)],
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, **HIDDEN)
    import threading
    said = []
    reader = threading.Thread(target=lambda: said.append(p.stdout.read()), daemon=True)
    reader.start()
    began = time.time()
    while p.poll() is None:                       # what comes out may not be more than the list promised
        time.sleep(.5)
        tick()
        if weight(raw) > size + 64 * MB or time.time() - began > 1800:
            p.kill()
            raise Trouble("toobig")
    reader.join(5)
    text = (said[0] if said else b"").decode("utf-8", "replace").lower()
    if "wrong password" in text: raise Trouble("password")
    out = []
    count = budget.files - len(names)
    for name, there in names:
        count += 1
        src = raw / Path(*[x for x in there.replace("\\", "/").split("/") if x not in ("", ".")])
        if os.path.islink(far(src)) or not os.path.isfile(far(src)): continue
        to = place(dest, count, name)
        move(src, to)
        out.append((name, to))
    shutil.rmtree(far(raw), ignore_errors=True)
    chosen.unlink()
    if p.returncode > 1 and not out: raise Trouble("broken")
    if len(out) < len(names) or p.returncode > 1: raise Trouble("broken")
    return out


def weight(folder):
    return sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(far(folder)) for f in fs)


def unpack(sources, dest, find_seven, tick=lambda: None):
    """sources: [(name, path)] as they were dropped. dest: an empty folder. Returns [(name in the archive, file)] of what a vehicle is made of.
    find_seven() gives the program 7-Zip when a .rar or .7z turns up, and may fetch it first."""
    dest = Path(dest)
    os.makedirs(far(dest), exist_ok=True)
    budget = Budget(sum(os.path.getsize(far(p)) for _, p in sources))
    out, seen = [], set()

    def one(name, path, deep, given):
        what = kind(path)
        seen.add(what)
        if what in ("zip", "rar", "7z") and not wanted(name):
            if deep > MAX_DEEP: return
            try:
                if what == "zip":
                    try: parts = from_zip(path, dest, budget, tick)
                    except NotImplementedError: parts = from_seven(find_seven(), path, dest, budget, tick)      # a rare way of packing
                    except RuntimeError: raise Trouble("password")
                else: parts = from_seven(find_seven(), path, dest, budget, tick)
            except (zipfile.BadZipFile, EOFError, OSError, ValueError) as e:
                if isinstance(e, OSError) and e.errno == 28: raise Trouble("disk")
                raise Trouble("broken")
            for n, p in parts:
                if wanted(n): out.append((n, p))
                else:
                    one(n, p, deep + 1, False)
                    os.unlink(far(p))
        elif wanted(name): out.append((name, path))

    for name, path in sources: one(name, path, 1, True)
    if not any(n.lower().endswith((".rpf", ".yft")) for n, _ in out):
        if "page" in seen and len(sources) == 1: raise Trouble("page")
        if "program" in seen and len(sources) == 1: raise Trouble("program")
        if "nothing" in seen and len(sources) == 1: raise Trouble("broken")
        raise Trouble("empty")
    return out
