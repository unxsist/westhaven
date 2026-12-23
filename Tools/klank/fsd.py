"""Single CC0 clips out of FSD50K (Fonseca et al., Music Technology Group, UPF; https://zenodo.org/records/4060432).

  fsd.py index                     read the tables of contents of the two split archives (two requests)
  fsd.py find "regex" [max] [min_s max_s]   CC0 clips whose title, tags or description match
  fsd.py queue key id [id ...]     put clips on the list for a sound
  fsd.py run                       fetch what is on the list and not here yet, one request per 10 s (their robots.txt)

Only clips whose own licence is CC0 can be listed or fetched. Everything fetched is untrusted data in bron/fsd/wav.
"""
import csv, json, re, struct, subprocess, sys, time, zlib
from pathlib import Path
HERE = Path(__file__).resolve().parents[2] / "bron" / "fsd"
URL = "https://zenodo.org/api/records/4060432/files/%s/content"
SETS = {"dev": ("FSD50K.dev_audio", 5, 2306663327), "eval": ("FSD50K.eval_audio", 1, 3037675767)}
WAIT = 10.


def ranged(name, a, b, out):
    r = subprocess.run(["curl", "-sS", "-f", "-L", "-m", "240", "-A", "sound-fetch/1.0", "-r", "%d-%d" % (a, b), "-o", str(out), URL % name])
    return r.returncode == 0 and out.stat().st_size == b - a + 1


def index():
    table = {}
    for which, (stem, parts, size) in SETS.items():
        tail = HERE / "tail.tmp"
        want = 6_000_000 if which == "dev" else 2_000_000
        assert ranged(stem + ".zip", size - want, size - 1, tail)
        raw = tail.read_bytes()
        end = raw.rfind(b"PK\x05\x06")
        disk, cd_disk, here, total, cd_size, cd_off = struct.unpack("<HHHHII", raw[end + 4:end + 20])
        if cd_off == 0xffffffff or total == 0xffff:
            z = raw.rfind(b"PK\x06\x06")
            total, cd_size, cd_off = struct.unpack("<QQQ", raw[z + 32:z + 56])
        at = cd_off - (size - want)
        assert at >= 0, "table of contents is larger than what was read: %d" % at
        n = 0
        while raw[at:at + 4] == b"PK\x01\x02":
            how, = struct.unpack("<H", raw[at + 10:at + 12])
            crc, packed, plain, nl, xl, cl, dsk = struct.unpack("<IIIHHHH", raw[at + 16:at + 36])
            off, = struct.unpack("<I", raw[at + 42:at + 46])
            name = raw[at + 46:at + 46 + nl].decode()
            extra = raw[at + 46 + nl:at + 46 + nl + xl]
            while len(extra) >= 4:
                kind, ln = struct.unpack("<HH", extra[:4]); body = extra[4:4 + ln]; extra = extra[4 + ln:]
                if kind == 1:
                    if plain == 0xffffffff: plain, = struct.unpack("<Q", body[:8]); body = body[8:]
                    if packed == 0xffffffff: packed, = struct.unpack("<Q", body[:8]); body = body[8:]
                    if off == 0xffffffff: off, = struct.unpack("<Q", body[:8]); body = body[8:]
            at += 46 + nl + xl + cl
            if name.endswith(".wav") and plain:
                table[Path(name).stem] = [which, dsk, off, packed, plain, how, crc, nl]; n += 1
        print(which, n, "of", total); time.sleep(WAIT)
    (HERE / "index.json").write_text(json.dumps(table))


def clips():
    slim = HERE / "cc0.json"                            # the big tables only once
    if slim.exists(): return json.loads(slim.read_text())
    info = {}
    for s in ("dev", "eval"):
        info.update(json.load(open(HERE / f"meta/FSD50K.metadata/{s}_clips_info_FSD50K.json")))
    labels = {}
    for s in ("dev", "eval"):
        for row in csv.reader(open(HERE / f"meta/FSD50K.ground_truth/{s}.csv")):
            labels[row[0]] = row[1]
    free = {k: {"title": v["title"], "tags": v["tags"], "labels": labels.get(k, ""), "license": v["license"], "uploader": v["uploader"],
                "description": re.sub(r"\s+", " ", re.sub("<[^>]+>", "", v["description"]))[:160]} for k, v in info.items() if "publicdomain/zero" in v["license"]}
    slim.write_text(json.dumps(free))
    return free


def find(expr, most=30, lo=0., hi=99.):
    table = json.loads((HERE / "index.json").read_text()); r = re.compile(expr, re.I); hits = []
    for k, v in clips().items():
        text = v["title"] + " | " + " ".join(v["tags"]) + " | " + v["labels"]
        s = table.get(k, [0] * 5)[4] / 88200.
        if r.search(text) and lo <= s <= hi:
            hits.append((0 if r.search(v["title"]) else 1, k, s, v))
    hits.sort(key=lambda h: (h[0], h[1]))
    print(len(hits), "clips")
    for _, k, s, v in hits[:most]:
        print("%7s %5.1fs  %-46.46s | %-60.60s | %s" % (k, s, v["title"], v["labels"], re.sub(r"\s+", " ", re.sub("<[^>]+>", "", v["description"]))[:90]))


def run():
    table = json.loads((HERE / "index.json").read_text()); free = clips(); (HERE / "wav").mkdir(exist_ok=True); tmp = HERE / "part.tmp"
    idle = 0
    while idle < 40:                                    # goes on listening for a while: the list grows as I read
        todo = []
        for line in (HERE / "queue.txt").read_text().split("\n"):
            w = line.split()
            todo += [(w[0], k) for k in w[1:] if not (HERE / "wav" / (k + ".wav")).exists()]
        todo = [t for t in todo if t[1] in free and t[1] in table]
        if not todo:
            idle += 1; time.sleep(15); continue
        idle = 0
        key, k = todo[0]; which, dsk, off, packed, plain, how, crc, nl = table[k]; stem, parts, size = SETS[which]
        length = 30 + nl + 64 + packed; got = b""; d = dsk; ok = True; began = time.time()
        while length > 0 and ok:                       # a clip can run over the edge of a part
            whole = size if d == parts else 3221225472
            b = min(whole, off + length) - 1
            ok = ranged(stem + (".zip" if d == parts else ".z%02d" % (d + 1)), off, b, tmp)
            if ok: got += tmp.read_bytes(); length -= b - off + 1
            d += 1; off = 0
            if d > parts: break
            if length > 0: time.sleep(WAIT)
        try:
            n, x = struct.unpack("<HH", got[26:30]); body = got[30 + n + x:30 + n + x + packed]
            data = body if how == 0 else zlib.decompress(body, -15)
            assert got[:4] == b"PK\x03\x04" and zlib.crc32(data) == crc and data[:4] == b"RIFF"
            (HERE / "wav" / (k + ".wav")).write_bytes(data); print(key, k, "%.1f s" % (plain / 88200.), flush=True)
        except Exception as e:
            print("FAILED", key, k, e, flush=True); table.pop(k)
        time.sleep(max(0., WAIT - (time.time() - began) * 0.))


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[0] == "index": index()
    elif a[0] == "find": find(a[1], int(a[2]) if len(a) > 2 else 30, float(a[3]) if len(a) > 3 else 0., float(a[4]) if len(a) > 4 else 99.)
    elif a[0] == "queue":
        with open(HERE / "queue.txt", "a") as f: f.write(" ".join(a[1:]) + "\n")
    elif a[0] == "run": run()
