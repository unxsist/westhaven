"""The workshop behind the page: takes what is dropped, makes rides of it, and puts them in the game.

Two hands work at the same time. One opens downloads and looks what is in them; the other makes models in Blender and, when nothing
is left to make, builds the game with everything that is new. All that has to be remembered stands in Saved/Importer/shop.json, so
closing the page, the program or the PC loses nothing: it goes on where it was."""
import hashlib, json, os, re, shutil, subprocess, threading, time, traceback
from pathlib import Path
import getart, known, pc, unpack
from unpack import HIDDEN, Trouble, far, move

ROOT, HOME = pc.ROOT, pc.HOME
MODS = ROOT / "Art" / "Mods"
TOOLS = ROOT / "Tools"
OWN = TOOLS / "Mods" / "own.json"
GAME = ROOT / "Builds" / "Windows"
MINE = ROOT / "Source" / "Eiland" / "Mine"
AWAY = 600                   # so long it waits for somebody who went to fetch another one
REST = 45                    # seconds of quiet before the new rides go into the game by themselves
# The files that take in the tables. They are compiled anew when a table changes (see `tables`).
READERS = ("IslandSim.cpp", "IslandWorld.cpp", "IslandOutline.cpp")


def read(path, other):
    try: return json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError): return other


def write(path, what):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    fresh = path.with_name(path.name + ".new")
    fresh.write_text(json.dumps(what, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    move(fresh, path)


def print_of(ident):
    """Tells one version of a converted ride from another."""
    h = hashlib.sha1()
    for name in ("manifest.json", "place.json"):
        f = MODS / ident / name
        if f.exists(): h.update(f.read_bytes())
    return h.hexdigest()[:12]


class Shop:
    def __init__(self):
        self.lock, self.news = threading.RLock(), threading.Condition()
        self.turn = 0                                         # goes up with every change: the page waits for it
        self.log = []
        self.program = None
        kept = read(HOME / "shop.json", {})
        self.drops = kept.get("drops", [])                    # what was dropped: number, files, how far it is
        self.count = kept.get("count", 0)
        self.ingame = kept.get("ingame") or self.first_look()
        self.times = kept.get("times", {})                    # how long things took the last time
        self.round = {"state": "rest"}
        self.failed_round = kept.get("failed_round")
        self.last = time.time()
        self.hold = False                                     # "wait, I have more"
        self.now = False                                      # "put them in now"
        self.away = 0.                                        # until when somebody may be out fetching a ride
        self.pc = {}
        self.fetching = None
        self.wake = threading.Event()
        self.closing = False
        for d in self.drops:
            if d["state"] in ("opening", "making"): d["state"] = "ready" if d.get("rides") else "waiting"

    def first_look(self):
        """A game that was built before the importer came: what was there then is in it."""
        exe = GAME / "Eiland.exe"
        if not exe.exists(): return {}
        built = exe.stat().st_mtime
        return {m.parent.name: print_of(m.parent.name) for m in MODS.glob("*/manifest.json") if m.stat().st_mtime < built}

    def start(self):
        HOME.mkdir(parents=True, exist_ok=True)
        for f in (self.hand_open, self.hand_make): threading.Thread(target=self.steady, args=(f,), daemon=True).start()

    def steady(self, hand):
        """A fault nobody thought of is written down, and the work goes on: somebody who drops a file must never wait for a hand that is gone."""
        while not self.closing:
            try: hand()
            except Exception:
                self.say(hand.__name__, traceback.format_exc())
                time.sleep(.5)

    # ---- what is remembered and what the page sees
    def keep(self):
        with self.lock:
            try: write(HOME / "shop.json", {"drops": self.drops, "count": self.count, "ingame": self.ingame, "times": self.times, "failed_round": self.failed_round})
            except OSError as e: self.say("could not be written down now, the next time it is:", e)
        self.changed()

    def changed(self):
        with self.news:
            self.turn += 1
            self.news.notify_all()

    def say(self, *words):
        line = time.strftime("%H:%M:%S ") + " ".join(str(w) for w in words)
        with self.lock:
            self.log.append(line[:600])
            del self.log[:-400]
        try:
            with open(HOME / "log.txt", "a", encoding="utf-8") as f: f.write(line + "\n")
        except OSError: pass

    def rides(self):
        """Every ride of the list, and what came besides it."""
        own = read(OWN, [])
        out = []
        for r in [*known.RIDES, *({"id": o["id"], "en": o["title"], "nl": o["title"], "look": o.get("look", "car"), "group": "own"} for o in own)]:
            ident = r["id"]
            here = (MODS / ident / "manifest.json").exists()
            listed = known.LISTED.get(ident) or next((o for o in own if o["id"] == ident), {})
            if r["group"] == "own" and not here and ident not in self.ingame and not (HOME / "gone" / ident).exists(): continue
            item = {"id": ident, "en": r["en"], "nl": r["nl"], **({"nl_the": r["nl_the"]} if "nl_the" in r else {}), "look": r["look"], "group": r["group"], "paint": listed.get("paint", "#C0C8D0"), "paint2": listed.get("paint2", "#2A2F36"),
                    "maker": listed.get("author", ""), "page": listed.get("source_url") or listed.get("url", ""), "here": here, "gone": not here and (HOME / "gone" / ident / "manifest.json").exists()}
            if here:
                item["version"] = print_of(ident)
                item["card"] = (MODS / ident / "card.png").exists()
                item["turn"] = (MODS / ident / "turn.bin").exists()
                item["doubt"] = read(MODS / ident / "place.json", {}).get("doubt") or read(MODS / ident / "doubt.json", [])
            item["game"] = "in" if here and self.ingame.get(ident) == item["version"] else "new" if here else "out" if ident in self.ingame else ""
            out.append(item)
        return out

    def state(self):
        with self.lock:
            rides = self.rides()
            waiting = [r["id"] for r in rides if r["game"] in ("new", "out")]
            drops = [{k: v for k, v in d.items() if k not in ("files", "sums")} | {"name": d["files"][0][0].split("/")[0] if d["files"] else "", "many": len(d["files"])} for d in self.drops if d["state"] != "done" or time.time() - d.get("end", 0) < 3600]
            own = {o["id"]: o for o in read(OWN, [])}
            for d in drops:                                   # one that isn't on the list has no place in the album yet, but it has a name
                o = own.get((d.get("rides") or [[""]])[0][0])
                if o: d["own"] = {"en": o["title"], "nl": o["title"], "look": o.get("look", "car"), "paint": o["paint"], "paint2": o.get("paint2"), "group": "own"}
            busy = any(d["state"] in ("waiting", "opening", "ready", "making") for d in self.drops)
            left = max(0, round(REST - (time.time() - self.last))) if waiting and not busy and not any(d["state"] == "ask" for d in self.drops) and not self.hold and time.time() > self.away and self.round["state"] == "rest" and not self.failed_round else None
            return {"turn": self.turn, "rides": rides, "drops": drops, "waiting": waiting, "busy": busy, "left": left, "hold": self.hold, "away": time.time() < self.away, "round": self.round, "failed": self.failed_round,
                    "pc": self.pc, "fetching": self.fetching, "ready": (GAME / "Eiland.exe").exists() and self.round["state"] == "rest", "kinds": list(known.KINDS)}

    def wait(self, since, seconds=20):
        with self.news:
            if self.turn <= since: self.news.wait(seconds)
        return self.state()

    # ---- what the page asks
    def dropped(self, files):
        """files: [(name, path)], already on this disk. One drop is one archive, or one folder with loose files."""
        with self.lock:
            sums = {s[:16] for _, p in files for s in [pc.total(p)]}
            again = next((d for d in self.drops if set(d.get("sums", [])) == sums and d["state"] in ("waiting", "opening", "ready", "making", "ask")), None)
            if again:                                         # the same thing twice in a row: once is enough
                shutil.rmtree(far(Path(files[0][1]).parent), ignore_errors=True)
                return again["n"]
            self.count += 1
            self.drops.append({"n": self.count, "files": [[n, str(p)] for n, p in files], "sums": sorted(sums), "state": "waiting", "part": 0.})
            self.last, self.hold, self.away, self.failed_round = time.time(), False, 0., None
        self.keep()
        self.wake.set()
        return self.count

    def find(self, n):
        return next((d for d in self.drops if d["n"] == n), None)

    def forget(self, n):
        with self.lock:
            d = self.find(n)
            if d and d["state"] not in ("opening", "making"):
                self.drops.remove(d)
                self.clean(d)
        self.keep()

    def clean(self, d):
        for f in (HOME / "in" / str(d.get("box", "")), HOME / "work" / str(d["n"])):
            if f.name and f.exists(): shutil.rmtree(far(f), ignore_errors=True)
        for _, p in d["files"]:
            box = Path(p).parent
            if box.parent == HOME / "in": shutil.rmtree(far(box), ignore_errors=True)

    def again(self, n):
        with self.lock:
            d = self.find(n)
            if d and d["state"] == "trouble":
                d.update(state="ready" if d.get("rides") else "waiting", part=0., key=None, words=None)
                self.last = time.time()
        self.keep()
        self.wake.set()

    def answer(self, n, what):
        """What somebody said when it couldn't know: {"ride": id} or {"new": {"name", "kind", "paint"}} or {"replace": true|false}."""
        with self.lock:
            d = self.find(n)
            if not d or d["state"] != "ask": return
            if d["ask"] == "replace":
                if what.get("replace"): d.update(state="ready", replace=True, ask=None)
                else:
                    d["rides"] = [r for r in d["rides"] if not (MODS / r[0]).exists()]
                    d.update(state="ready" if d["rides"] else "done", ask=None, end=time.time())
            elif what.get("ride") in known.BY_ID:
                d.update(rides=[[what["ride"], d["model"]]], ask=None, state="ready")
                if (MODS / what["ride"]).exists(): d.update(state="ask", ask="replace")
            elif isinstance(what.get("new"), dict):
                new = what["new"]
                kind = new.get("kind") if new.get("kind") in known.KINDS else "car"
                name = re.sub(r"[^\w .,'&+-]", "", str(new.get("name") or ""), flags=re.ASCII).strip()[:32] or "My ride"
                paint = new.get("paint") if re.fullmatch(r"#[0-9A-Fa-f]{6}", str(new.get("paint"))) else d.get("paint_guess") or "#C8CDD0"          # as it came
                own = read(OWN, [])
                ident = base = ("".join(w[:1].upper() + w[1:] for w in re.findall(r"[A-Za-z0-9]+", name)) or "Ride")[:20]
                if not ident[0].isalpha(): ident = base = "R" + ident
                taken = {o["id"].lower() for o in own} | {i.lower() for i in known.LISTED} | self.names()
                k = 2
                while ident.lower() in taken: ident, k = base + str(k), k + 1
                cls, style, trick = known.KINDS[kind]
                own.append({"id": ident, "title": name, "class": cls, "style": style, "trick": trick, "look": kind, "paint": paint, "paint2": "#1A1A1A"})
                write(OWN, own)
                d.update(rides=[[ident, d["model"]]], ask=None, state="ready", fresh=True)
            self.last = time.time()
        self.keep()
        self.wake.set()

    @staticmethod
    def names():
        """Every ride the game already knows by itself, from its own tables."""
        out = set()
        for f in ("IslandSim.cpp", "IslandWagens.inl", "IslandMods.inl", "IslandNewMods.inl"):
            p = ROOT / "Source" / "Eiland" / f
            if p.exists(): out |= {m.lower() for m in re.findall(r'^\s*\{"([A-Za-z0-9]+)","', p.read_text(encoding="utf-8", errors="replace"), re.M)}
        return out

    def place(self, ident, spots):
        """What was put right by hand: goes before what the converter measured (Tools/GenerateMods.py reads place.json)."""
        folder = MODS / ident
        if not (folder / "manifest.json").exists(): return
        man = read(folder / "manifest.json", {})
        good = lambda v: isinstance(v, list) and len(v) == 3 and all(isinstance(x, (int, float)) and abs(x) < 100 for x in v)
        out = {}
        if isinstance(spots.get("wheels"), list) and len(spots["wheels"]) == len(man.get("wheels") or []) and all(map(good, spots["wheels"])): out["wheels"] = spots["wheels"]
        if good(spots.get("seat")):
            out["spots"] = {**(man.get("spots") or {}), "seat_dside_f": spots["seat"]}
            if man.get("class") == "bike": out["spots"]["seat_f"] = spots["seat"]
        out["doubt"] = []
        write(folder / "place.json", out)
        self.last = time.time()
        self.keep()

    def turn_round(self, ident, options):
        """The nose is at the wrong end, or it is far too big: once more through Blender with that put right."""
        with self.lock:
            own = read(OWN, [])
            o = next((o for o in own if o["id"] == ident), None)
            if not o or not (HOME / "raw" / ident).exists(): return
            have = o.setdefault("options", {})
            if options.get("back"): have["yaw"] = 0 if have.get("yaw") else 180
            if isinstance(options.get("size"), (int, float)): have["scale"] = round(min(4., max(.2, have.get("scale", 1.) * options["size"])), 3)
            write(OWN, own)
            self.count += 1
            self.drops.append({"n": self.count, "files": [], "state": "ready", "part": 0., "rides": [[ident, o.get("model", "")]], "replace": True, "fresh": True, "kept": True})
            self.last = time.time()
        self.keep()
        self.wake.set()

    def take_out(self, ident):
        """Out of the game again. It isn't thrown away: one click brings it back."""
        if not re.fullmatch(r"[A-Za-z0-9]+", ident) or not (MODS / ident / "manifest.json").exists(): return
        with self.lock:
            to = HOME / "gone" / ident
            shutil.rmtree(far(to), ignore_errors=True)
            to.parent.mkdir(parents=True, exist_ok=True)
            move(MODS / ident, to)
            self.last, self.failed_round = time.time(), None
        self.keep()

    def put_back(self, ident):
        if not re.fullmatch(r"[A-Za-z0-9]+", ident) or (MODS / ident).exists() or not (HOME / "gone" / ident / "manifest.json").exists(): return
        with self.lock:
            MODS.mkdir(parents=True, exist_ok=True)
            move(HOME / "gone" / ident, MODS / ident)
            self.last, self.failed_round = time.time(), None
        self.keep()

    def go(self):
        self.now, self.hold, self.away, self.failed_round = True, False, 0., None
        self.keep()
        self.wake.set()

    def fetching_one(self):
        """Somebody went to the page of a maker. What is ready waits a while, so that it can all go in together."""
        self.away = time.time() + AWAY
        self.changed()

    def stay(self):
        """Somebody is looking at a ride or moving its wheels: the clock starts anew."""
        self.last = time.time()
        self.changed()

    def pause(self):
        self.hold = True
        self.changed()

    def helper(self, what):
        """Fetch Blender or the art of the game for somebody who hasn't got it."""
        get = {"blender": lambda say: pc.get_blender(say), "art": lambda say: getart.get(say)}.get(what)
        if not get or self.fetching and not self.fetching.get("key"): return
        def run():
            began = [0.]
            def far_on(done, whole):
                if time.time() - began[0] > .7:
                    began[0], self.fetching = time.time(), {"what": what, "part": round(done / whole, 3)}
                    self.changed()
            try: get(far_on)
            except Trouble as t: self.fetching = {"what": what, "key": t.key, "words": t.words}
            except Exception as e:
                self.say("helper", e)
                self.fetching = {"what": what, "key": "helper", "words": {}}
            else: self.fetching = None
            self.look()
            self.wake.set()
        self.fetching = {"what": what, "part": 0.}
        self.changed()
        threading.Thread(target=run, daemon=True).start()

    def look(self):
        self.pc = pc.look()
        self.changed()

    # ---- the first hand: opening and recognising
    def step(self, d, part, note=None):
        d["part"] = round(part, 3)
        if note: d["note"] = note
        self.changed()

    def hand_open(self):
        self.look()
        while not self.closing:
            d = next((d for d in self.drops if d["state"] == "waiting"), None)
            if not d:
                self.wake.wait(2)
                self.wake.clear()
                continue
            d.update(state="opening", key=None)
            try: self.open(d)
            except Trouble as t: d.update(state="trouble", key=t.key, words=t.words)
            except Exception as e:
                import traceback
                self.say("open", d["n"], traceback.format_exc())
                d.update(state="trouble", key="disk" if getattr(e, "errno", 0) == 28 else "strange", words={})
            self.last = time.time()
            self.keep()
            self.wake.set()

    def open(self, d):
        work = HOME / "work" / str(d["n"])
        shutil.rmtree(far(work), ignore_errors=True)
        work.mkdir(parents=True)
        if pc.free(work) < 6 * pc.GB: raise Trouble("disk", need=6)
        self.step(d, .05, "open")
        fetched = lambda done, whole: self.step(d, .05 + .1 * done / max(whole, 1), "helper")
        found = unpack.unpack([(n, p) for n, p in d["files"]], work / "x", lambda: pc.get_seven(fetched), lambda: self.step(d, min(.3, d["part"] + .01), "open"))
        self.say("drop", d["n"], len(found), "files")
        loose = work / "x" / "loose"                          # a folder that was dropped: the loose files next to what came out of archives
        for i, (n, p) in enumerate(found):
            if not str(p).startswith(str(work)):
                to = loose / ("%04d" % i)
                to.mkdir(parents=True, exist_ok=True)
                shutil.copy(far(p), far(to / unpack.plain(n)))
        self.step(d, .35, "helper" if not (pc.HELPERS_AT / "modx" / "modx.dll").exists() else "read")
        decoder = pc.get_decoder(fetched)
        self.step(d, .5, "read")
        raw = work / "raw"
        said = self.run(decoder + [work / "x", raw], timeout=1200)
        index = read(raw / "index.json", {})
        shutil.rmtree(far(work / "x"), ignore_errors=True)
        if not index.get("models"):
            raise Trouble("locked" if "RPF-LOCKED" in said else "broken" if "ERROR" in said else "empty")
        self.step(d, .9, "read")
        files = [n for n, _ in d["files"]]
        sure, maybe = known.recognise(index, d.get("sums", []))
        if sure:
            d["rides"] = [list(s) for s in sure]
            if any((MODS / i).exists() for i, _ in sure): d.update(state="ask", ask="replace", model=sure[0][1], names=[i for i, _ in sure if (MODS / i).exists()])
            else: d.update(state="ready", part=0.)
            return
        big = max(index["models"], key=lambda m: m.get("bytes", 0))
        name, kind = known.guess(index, big["name"], raw, files)
        d.update(state="ask", ask="which", model=big["name"], maybe=maybe, name_guess=name, kind_guess=kind, paint_guess=known.colour(big["name"], raw), part=0.)

    def run(self, command, timeout=3600, line=None, cwd=None):
        """A helper program without a window. Its words go to the log; `line` sees each of them."""
        self.say("$", " ".join(str(c) for c in command)[:300])
        p = subprocess.Popen([str(c) for c in command], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, text=True, encoding="utf-8", errors="replace", cwd=cwd, **HIDDEN)
        self.program = p
        stop = threading.Timer(timeout, p.kill)
        stop.start()
        out = []
        for l in p.stdout:
            l = l.rstrip()
            if not l: continue
            out.append(l)
            del out[:-4000]
            self.say("  ", l)
            if line: line(l)
        p.wait()
        stop.cancel()
        self.program = None
        out.append("== exit %s" % p.returncode)
        return "\n".join(out)

    # ---- the second hand: models, and the game
    def hand_make(self):
        while not self.closing:
            d = next((d for d in self.drops if d["state"] == "ready"), None)
            if d and not (self.pc.get("blender") or pc.blender()): d = None          # waits until Blender is there; the page says so
            if d:
                d.update(state="making", part=0., key=None)
                try: self.make(d)
                except Trouble as t: d.update(state="trouble", key=t.key, words=t.words)
                except Exception as e:
                    self.say("make", d["n"], traceback.format_exc())
                    d.update(state="trouble", key="disk" if getattr(e, "errno", 0) == 28 else "strange", words={})
                else:
                    d.update(state="done", end=time.time(), part=1.)
                    self.clean(d)
                self.last = time.time()
                self.keep()
                continue
            if self.may_go():
                self.now = False
                self.into_the_game()
                continue
            self.wake.wait(1.5)
            if self.wake.is_set() and not self.now: time.sleep(.2)

    def may_go(self):
        if any(d["state"] in ("waiting", "opening", "ready", "making") for d in self.drops): return False
        if self.failed_round: return False
        if not (self.pc.get("unreal") and self.pc.get("studio") and self.pc.get("art")): return False
        if not any(r["game"] in ("new", "out") for r in self.rides()): self.now = False; return False
        if self.now: return True
        if any(d["state"] == "ask" for d in self.drops) or self.hold or time.time() < self.away: return False
        return time.time() - self.last > REST

    def make(self, d):
        for k, (ident, model) in enumerate(list(d["rides"])):
            base, share = k / len(d["rides"]), 1 / len(d["rides"])
            if (MODS / ident).exists() and not d.get("replace"): continue
            d["now"] = ident
            listed = known.LISTED.get(ident) or next((o for o in read(OWN, []) if o["id"] == ident), None)
            if not listed: raise Trouble("strange")
            raw = HOME / "work" / str(d["n"]) / "raw"
            if d.get("kept") or not raw.exists(): raw = HOME / "raw" / ident
            if not raw.exists(): raise Trouble("again")
            out = HOME / "work" / str(d["n"]) / "out" / ident
            took, began = self.times.get("make", 100.), time.time()
            for attempt, more in enumerate(({}, {"body_tris": 90000, "no_livery": True, "samples": 16})):          # what fails is tried once more, plainer
                shutil.rmtree(far(out), ignore_errors=True)
                config = {"id": ident, "title": listed.get("title", ident), "class": listed.get("class", "car"), "source_url": listed.get("source_url") or listed.get("url", ""), "author": listed.get("author", ""), "mod_title": listed.get("mod_title", ""),
                          "raw": str(raw), "out": str(out), "model": model or listed.get("model"), "default_paint": listed.get("paint", "#C8C8C8"), "default_paint2": listed.get("paint2", "#1A1A1A"), "options": {"no_preview": True, **listed.get("options", {}), **more}, "notes": ""}
                if not config["model"]: del config["model"]
                write(out.parent / (ident + ".json"), config)
                far_part = lambda: (lambda x: .75 * x if x < 1 else 1 - .25 / x)((time.time() - began) / took)              # slower than last time: it slows down, it never stands full and waits
                far_on = lambda line: self.step(d, max(d["part"], base + share * far_part()), d.get("note") if d.get("note") == "picture" else "make")
                self.step(d, base, "make")
                said = self.run([pc.blender(), "-b", "--factory-startup", "--python-exit-code", "3", "--python", TOOLS / "Mods" / "build_vehicle.py", "--", out.parent / (ident + ".json")], timeout=1500, line=far_on)
                if "] done " in said and (out / "manifest.json").exists(): break
                if "No space left" in said: raise Trouble("disk", need=6)
            else: raise Trouble("shape")
            self.step(d, max(d["part"], base + share * .75), "picture")
            self.run([pc.blender(), "-b", "--factory-startup", "--python-exit-code", "3", "--python", TOOLS / "Importer" / "picture.py", "--", out], timeout=900, line=far_on)
            self.times["make"] = round(.5 * took + .5 * (time.time() - began), 1)
            man = read(out / "manifest.json", {})
            look = listed.get("look")
            write(out / "doubt.json", doubts(man, look) if d.get("fresh") else [])
            old = MODS / ident
            if old.exists():                                  # nothing is thrown away: the one that was here can come back
                shutil.rmtree(far(HOME / "gone" / ident), ignore_errors=True)
                (HOME / "gone").mkdir(parents=True, exist_ok=True)
                move(old, HOME / "gone" / ident)
            MODS.mkdir(parents=True, exist_ok=True)
            move(out, old)
            if d.get("fresh") and not d.get("kept"):          # a ride that isn't on the list may have to be turned round: keep what was read
                shutil.rmtree(far(HOME / "raw" / ident), ignore_errors=True)
                (HOME / "raw").mkdir(parents=True, exist_ok=True)
                move(raw, HOME / "raw" / ident)
                own = read(OWN, [])
                for o in own:
                    if o["id"] == ident: o["model"] = model
                write(OWN, own)

    def python(self):
        import sys
        exe = Path(sys.executable)
        return exe.with_name("python.exe") if exe.name.lower() == "pythonw.exe" and exe.with_name("python.exe").exists() else exe

    def tables(self):
        """The rows by which the game knows the rides, in Source/Eiland/Mine."""
        before = {f.name: f.read_bytes() for f in MINE.glob("*.inl")} if MINE.exists() else {}
        said = self.run([self.python(), TOOLS / "GenerateMods.py", "--mine"], timeout=120, cwd=ROOT)
        if "MODS" not in said: raise Trouble("strange")
        said = self.run([pc.blender(), "-b", "--factory-startup", "--python-exit-code", "3", "--python", TOOLS / "Outline.py", "--", MODS, MINE / "IslandOutline.new"], timeout=900)
        fresh = MINE / "IslandOutline.new"
        if "WROTE" not in said or not fresh.exists(): raise Trouble("strange")
        if before.get("IslandOutline.inl") == fresh.read_bytes(): fresh.unlink()
        else: move(fresh, MINE / "IslandOutline.inl")
        if {f.name: f.read_bytes() for f in MINE.glob("*.inl")} != before:
            for f in READERS: os.utime(ROOT / "Source" / "Eiland" / f)          # the compiler doesn't notice by itself that Mine/ has something new

    def playing(self):
        # Only this copy of the game counts, not another one on the same PC: Windows doesn't let anybody write in a program that runs.
        return any(pc.running(f) for f in (GAME / "Eiland.exe", *(GAME / "Eiland" / "Binaries" / "Win64").glob("Eiland*.exe")))

    def into_the_game(self):
        want = {r["id"]: r.get("version") for r in self.rides() if r["here"]}
        fresh = [r["id"] for r in self.rides() if r["game"] == "new"]
        first = not (GAME / "Eiland.exe").exists()
        took, began = self.times.get("first" if first else "round", 3 * 3600. if first else 1500.), time.time()
        self.round = {"state": "busy", "step": "tables", "part": 0., "rides": fresh, "first": first, "left": round(took)}
        self.changed()
        seen = {"at": 0., "step": "tables"}
        # Where Build.ps1 is, by what it says: (sign, step, from, to)
        signs = ((r"Building EilandEditor", "compile", .02, .12), (r"LogPython|run=pythonscript|-script=", "import", .12, .35), (r"Building Eiland\b", "compile", .35, .5), (r"LogCook|Cooked packages", "cook", .5, .9), (r"Stage command|UnrealPak|Copying Project", "pack", .9, .98))
        span = [.0, .02]

        def line(l):
            for sign, step, a, b in signs:
                if a >= span[0] and re.search(sign, l) and seen["step"] != step + str(a):
                    seen["step"], span[:] = step + str(a), [a, b]
                    self.round["step"] = step
            m = re.search(r"\[(\d+)/(\d+)\]", l) or re.search(r"Cooked packages (\d+) Packages Remain \d+ Total (\d+)", l)
            if m and int(m[2]): part = span[0] + (span[1] - span[0]) * min(1., int(m[1]) / int(m[2]))
            else: part = max(span[0], self.round["part"])
            if part > self.round["part"] + .002 or time.time() - seen["at"] > 5:
                gone = time.time() - began
                self.round["part"] = round(max(part, self.round["part"]), 3)
                self.round["left"] = round(max(60., took - gone if part < .15 else .5 * max(60., took - gone) + .5 * gone * (1 - part) / part))
                seen["at"] = time.time()
                self.changed()

        try:
            if self.playing(): raise Trouble("playing")
            if pc.free(ROOT) < (100 if first else 20) * pc.GB: raise Trouble("disk", need=100 if first else 20)
            self.tables()
            new = ROOT / "Builds" / "New"
            shutil.rmtree(far(new), ignore_errors=True)
            engine = pc.unreal()
            if not engine: raise Trouble("unreal")
            said = self.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", TOOLS / "Build.ps1", "-Step", "Package", "-Archive", r"Builds\New", "-Engine", engine], timeout=8 * 3600, line=line, cwd=ROOT)
            if not (new / "Windows" / "Eiland.exe").exists() or not said.endswith("exit 0"):
                bad = [i for i in fresh if re.search(r"(?i)error.*\bMods/%s\b|%s.*(?:failed|error)" % (i, i), said)]
                raise Trouble("space" if "No space left" in said or "not enough space" in said.lower() else "build", ride=bad[0] if bad else "")
            for ident in want:                                # the garage shows them as they are (Content/Rides, IslandPaint)
                card = MODS / ident / "card.png"
                if card.exists():
                    to = new / "Windows" / "Eiland" / "Content" / "Rides"
                    to.mkdir(parents=True, exist_ok=True)
                    shutil.copy(card, to / (ident + ".png"))
            while self.playing():                             # somebody began to play in the meantime: it waits, nothing is taken away
                self.round["step"] = "playing"
                self.changed()
                time.sleep(5)
            self.swap(new / "Windows")
            self.ingame = {k: v for k, v in want.items()}
            self.times["first" if first else "round"] = round(time.time() - began)
            self.times.setdefault("round", 1500.)
            self.round = {"state": "rest", "done": fresh, "at": time.time()}
        except Trouble as t:
            self.failed_round = {"key": t.key, "words": t.words, "rides": fresh}
            self.round = {"state": "rest"}
        except Exception as e:
            import traceback
            self.say("round", traceback.format_exc())
            self.failed_round = {"key": "disk" if getattr(e, "errno", 0) == 28 else "strange", "words": {}, "rides": fresh}
            self.round = {"state": "rest"}
        self.keep()

    @staticmethod
    def swap(new):
        """The new game takes the place of the old one only when it is complete. What was saved in the old one goes along."""
        old, before = GAME, GAME.with_name("Before")
        if (old / "Eiland" / "Saved").exists():
            shutil.copytree(far(old / "Eiland" / "Saved"), far(new / "Eiland" / "Saved"), dirs_exist_ok=True)
        shutil.rmtree(far(before), ignore_errors=True)
        if old.exists(): move(old, before)
        try: move(new, old)
        except OSError:
            if before.exists(): move(before, old)
            raise

    def play(self):
        exe = GAME / "Eiland.exe"
        if exe.exists() and self.round["state"] == "rest": subprocess.Popen([str(exe)], cwd=str(exe.parent))

    def close(self):
        self.closing = True
        self.keep()
        if self.program:
            try: self.program.kill()
            except OSError: pass


def doubts(man, kind):
    """What to look at when a ride was not on the list: things that may stand wrong."""
    out = []
    low, high = known.LONG.get(kind, (1., 80.))
    if not low <= man.get("length", 0) <= high: out.append("size")
    wheels = man.get("wheels") or []
    if man.get("class") in ("car", "truck") and len(wheels) < 4 or man.get("class") == "bike" and len(wheels) != 2: out.append("wheels")
    if not any(k.startswith("seat_") for k in man.get("spots") or {}): out.append("seat")
    if man.get("class") == "heli" and not man.get("rotor"): out.append("rotor")
    return out
