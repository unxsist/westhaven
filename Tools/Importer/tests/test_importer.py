"""Tests of the importer: python Tools/Importer/tests/test_importer.py [name of a test]. Half a minute, no Unreal and no Blender needed.
Every archive in here is made on the spot. There is nothing of anybody's vehicles in it."""
import hashlib, http.client, http.server, io, json, os, re, shutil, stat, subprocess, sys, tempfile, threading, time, unittest, zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pretend

BASE = Path(tempfile.mkdtemp(prefix="importer-test-", dir=os.environ.get("WESTHAVEN_TEST")))
ROOT = BASE / "game"
SEVEN = pretend.REPO / "Saved" / "Importer" / "helpers" / "7z" / "7z.exe"          # the one the importer fetched, if it did
SEVEN = SEVEN if SEVEN.exists() else None
pc, known, shopfile = pretend.ready(ROOT, 0.)
import getart, importer, unpack                                        # noqa: E402  (after the folder is known)

real_sleep = time.sleep
Shop, MODS, HOME = shopfile.Shop, shopfile.MODS, pc.HOME


def tearDownModule(): shutil.rmtree(BASE, ignore_errors=True)


def zipped(*entries, mode=zipfile.ZIP_DEFLATED):
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", mode) as z:
        for name, data in entries: z.writestr(name, data)
    return out.getvalue()


class Unpacking(unittest.TestCase):
    """What comes from the internet is not to be trusted."""
    def setUp(self):
        self.box = Path(tempfile.mkdtemp(dir=BASE))
        self.out = self.box / "out"

    def open(self, data, name="ride.zip", seven=None):
        (self.box / "drop").write_bytes(data)
        return unpack.unpack([(name, self.box / "drop")], self.out, seven or (lambda: self.fail("asked for 7-Zip")))

    def refused(self, key, data, name="ride.zip"):
        with self.assertRaises(unpack.Trouble) as t: self.open(data, name)
        self.assertEqual(t.exception.key, key)
        self.assertFalse([p for p in self.box.rglob("*") if p.is_file() and p.name != "drop" and self.out not in p.parents], "something landed outside")

    def test_only_what_a_vehicle_is_made_of(self):
        got = self.open(zipped(("a/car.yft", "x"), ("a/car.ytd", "y"), ("a/vehicles.meta", "z"), ("run.exe", "MZ"), ("a/do.bat", "del"), ("readme.txt", "hi"), ("x.dll", "MZ")))
        self.assertEqual(sorted(n for n, _ in got), ["a/car.yft", "a/car.ytd", "a/vehicles.meta"])
        self.assertEqual({p.suffix for p in self.out.rglob("*") if p.is_file()}, {".yft", ".ytd", ".meta"})

    def test_archive_in_archive(self):
        deep = zipped(("car.yft", "x"))
        for i in range(2): deep = zipped(("more.zip", deep))
        self.assertEqual([n for n, _ in self.open(deep)], ["car.yft"])
        self.assertFalse(list(self.out.rglob("*.zip")), "the archives inside are gone again")

    def test_endless_dolls(self):
        deep = zipped(("car.yft", "x"))
        for i in range(9): deep = zipped(("more.zip", deep))
        self.refused("empty", deep)

    def test_names_that_point_outside(self):
        for name in ("../car.yft", "a/../../car.yft", "/etc/car.yft", "C:/Windows/car.yft", "c:car.yft", "..\\..\\car.yft", "a\\..\\..\\car.yft", "\\\\server\\share\\car.yft"):
            with self.subTest(name): self.refused("unsafe", zipped(("ok.yft", "x"), (name, "x")))

    def test_names_that_windows_reads_otherwise(self):
        got = self.open(zipped(("car.yft", "x"), ("car.yft:hidden.yft", "x"), ("con.yft", "x"), ("nul", "x"), ("dots.yft. ", "x")))
        self.assertEqual([n for n, _ in got], ["car.yft"])

    def test_link(self):
        e = zipfile.ZipInfo("car.yft")
        e.external_attr = (stat.S_IFLNK | 0o777) << 16
        self.refused("unsafe", zipped((e, "/etc/passwd")))

    def test_bomb(self):
        was = unpack.MB, unpack.MAX_ALL
        try:
            unpack.MB, unpack.MAX_ALL = 1 << 10, 6 << 30           # "200 MB" becomes 200 kB, the rule stays
            self.refused("toobig", zipped(("car.yft", b"\0" * (3 << 20))))
        finally: unpack.MB, unpack.MAX_ALL = was

    def test_more_than_it_may_be(self):
        was = unpack.MAX_ALL
        try:
            unpack.MAX_ALL = 100000
            self.refused("toobig", zipped(("a.yft", os.urandom(60000)), ("b.yft", os.urandom(60000))))
        finally: unpack.MAX_ALL = was

    def test_a_million_files(self):
        was = unpack.MAX_FILES
        try:
            unpack.MAX_FILES = 50
            self.refused("toobig", zipped(*(("%d.yft" % i, "x") for i in range(60))))
        finally: unpack.MAX_FILES = was

    def test_password(self):
        data = bytearray(zipped(("car.yft", "x" * 100)))
        for sign, at in ((b"PK\x03\x04", 6), (b"PK\x01\x02", 8)): data[data.index(sign) + at] |= 1
        self.refused("password", bytes(data))

    def test_download_that_stopped(self):
        whole = pretend.make_mod("car", ["a"])
        for part in (3, 40, len(whole) // 2, len(whole) - 8):
            with self.subTest(part): self.refused("broken" if part > 4 else "empty", whole[:part])
        self.refused("broken", b"")

    def test_damaged_inside(self):
        data = bytearray(zipped(("car.yft", os.urandom(5000)), mode=zipfile.ZIP_STORED))
        data[2000] ^= 255
        self.refused("broken", bytes(data))

    def test_the_wrong_file(self):
        self.refused("page", b"\n<!DOCTYPE html><html><body>Download", "cooper.html")
        self.refused("page", b"<html>", "cooper.zip")
        self.refused("program", b"MZ" + b"\0" * 100, "setup.exe")
        self.refused("empty", zipped(("readme.txt", "x")))
        self.refused("empty", b"some words", "notes.txt")

    def test_folder_with_loose_files(self):
        for n in ("car.yft", "car.ytd", "photo.jpg"): (self.box / n).write_text("x")
        got = unpack.unpack([("my car/" + n, self.box / n) for n in ("car.yft", "car.ytd", "photo.jpg")], self.out, None)
        self.assertEqual([n for n, _ in got], ["my car/car.yft", "my car/car.ytd"])

    @unittest.skipUnless(SEVEN or pc.seven(), "7-Zip is not on this PC")
    def test_seven_zip(self):
        import subprocess
        find = lambda: SEVEN or pc.seven()
        inside = self.box / "inside"
        inside.mkdir()
        (inside / "car.yft").write_text("x" * 100)
        (inside / "setup.exe").write_text("MZ")
        make = lambda name, *more: subprocess.run([str(find()), "a", *more, str(self.box / name), "."], cwd=inside, capture_output=True, check=True)
        make("good.7z")
        self.assertEqual([n for n, _ in self.open((self.box / "good.7z").read_bytes(), "good.7z", find)], ["car.yft"])
        self.assertFalse(list(self.out.rglob("*.exe")))
        for name, more in (("locked.7z", ["-psecret"]), ("shut.7z", ["-psecret", "-mhe=on"])):
            make(name, *more)
            with self.assertRaises(unpack.Trouble) as t: self.open((self.box / name).read_bytes(), name, find)
            self.assertEqual(t.exception.key, "password")
        with self.assertRaises(unpack.Trouble) as t: self.open((self.box / "good.7z").read_bytes()[:-40], "half.7z", find)
        self.assertEqual(t.exception.key, "broken")


class Knowing(unittest.TestCase):
    def test_names_out_of_file_names(self):
        for file, want in (("1981-DeLorean-DMC12-addon-1.0.zip", "1981 DeLorean DMC12"), ("0a12bf-mini_cooper [Add-On].rar", "Mini Cooper"), ("big red tractor v2.1.zip", "Big Red Tractor"), ("My Car/car.yft", "My Car"), ("", "")):
            with self.subTest(file): self.assertEqual(known.named([file]), want)

    def test_every_ride_of_the_list(self):
        for r in known.RIDES:
            index = {"models": [{"name": "whatever", "bytes": 9}], "textures": {"x/whatever/tex": [{"name": n.upper()} for n in pretend.textures_of(r["id"])]}}
            self.assertEqual(known.recognise(index), ([(r["id"], "whatever")], []))

    def test_something_else(self):
        self.assertEqual(known.recognise({"models": [{"name": "mini", "bytes": 9}], "textures": {"x/mini/tex": [{"name": "nobody_knows"}]}}), ([], []))

    def test_every_kind_is_whole(self):
        self.assertEqual(set(known.KINDS), set(known.LONG))
        styles = (pretend.REPO / "Tools" / "GenerateMods.py").read_text(encoding="utf-8")
        for k, (cls, style, trick) in known.KINDS.items(): self.assertRegex(styles, r'"%s":' % style, k)


class Words(unittest.TestCase):
    """Every trouble has a sentence that says what to do, in both languages."""
    def test_all(self):
        page = (pretend.HERE.parent / "web" / "words.js").read_text(encoding="utf-8")
        en, nl = (re.search(r"const %s = \{(.*?)\n\};" % l, page, re.S)[1] for l in ("EN", "NL"))
        keys = lambda t: re.findall(r"(?:^|[{,(])\s*([a-zA-Z0-9]+): ", re.sub(r"'(?:[^'\\]|\\.)*'|`[^`]*`", "''", t))
        self.assertEqual(keys(en), keys(nl))
        used = set()
        for f in ("shop.py", "pc.py", "unpack.py", "importer.py"):
            text = (pretend.HERE.parent / f).read_text(encoding="utf-8")
            for call in re.findall(r"Trouble\(((?:[^()]|\([^()]*\))*)\)", text): used |= set(re.findall(r'"([a-z]+)"', re.sub(r'\bif [^"]*"[^"]*" in \w+(\.\w+\(\))?|what="\w+"', "", call)))
            used |= set(re.findall(r'(?:key=|"key": )"([a-z]+)"', text))
        used -= {"yft", "ride"}
        self.assertGreater(len(used), 14)
        for t in (en, nl):
            have = set(re.findall(r"^    ([a-z]+): |, ([a-z]+): (?:'|w =>)", re.search(r"trouble: \{(.*)\n  \}", t, re.S)[1], re.M))
            self.assertFalse(used - {a or b for a, b in have}, "no sentence for these")


class Art(unittest.TestCase):
    """The art comes in parts from the releases. Here from a small server that hangs up halfway."""
    @classmethod
    def setUpClass(cls):
        class Hand(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                data, begin = Art.shelf.get(self.path), int((self.headers.get("Range") or "bytes=0-")[6:-1])
                Art.asked.append((self.path, begin))
                if data is None: return self.send_error(404)
                self.send_response(206 if begin else 200)
                self.send_header("Content-Length", str(len(data) - begin))
                self.end_headers()
                try: self.wfile.write(data[begin:begin + 700000] if Art.weak else data[begin:])
                except OSError: pass
                self.close_connection = True

            def log_message(self, *a): pass
        cls.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Hand)
        threading.Thread(target=cls.server.serve_forever, daemon=True).start()

    @classmethod
    def tearDownClass(cls): cls.server.shutdown(); cls.server.server_close()

    def setUp(self):
        for p in (ROOT / "Art", ROOT / "Saved"): shutil.rmtree(p, ignore_errors=True)
        Art.shelf, Art.asked, Art.weak = {}, [], False
        getart.LIST = BASE / "art.json"

    def tearDown(self):
        shutil.rmtree(ROOT / "Art", ignore_errors=True)

    def shelve(self, release="art-1", **parts):
        out = []
        for name, files in parts.items():
            data = zipped(*files.items(), mode=zipfile.ZIP_STORED)
            sha = hashlib.sha256(data).hexdigest()
            Art.shelf["/%s/%s.zip" % (release, name)] = data
            out.append({"name": name, "release": release, "file": name + ".zip", "bytes": len(data), "sha256": sha, "unpacked": sum(map(len, files.values())), "files": len(files)})
        getart.LIST.write_text(json.dumps({"from": "http://127.0.0.1:%d" % self.server.server_port, "parts": out}))

    def test_everything_arrives(self):
        self.shelve(land={"Land/a.png": b"hill", "Land/deep/b.fbx": b"tree"}, sound={"Sounds/c.wav": b"moo"})
        self.assertFalse(getart.whole())
        said = []
        getart.really_get(lambda done, whole: said.append(done / whole))
        self.assertTrue(getart.whole() and pc.art())
        self.assertEqual((ROOT / "Art" / "Land" / "deep" / "b.fbx").read_bytes(), b"tree")
        self.assertEqual(said, sorted(said))
        self.assertLessEqual(said[-1], 1.)
        self.assertEqual(list((pc.HELPERS_AT / "down").iterdir()), [])                     # what is unpacked doesn't stay lying

    def test_goes_on_where_it_stopped(self):
        big = os.urandom(3 << 20)
        self.shelve(land={"Land/big.bin": big})
        Art.weak, pc.time.sleep = True, lambda s: None
        try: getart.really_get()
        finally: pc.time.sleep = real_sleep
        self.assertEqual((ROOT / "Art" / "Land" / "big.bin").read_bytes(), big)
        self.assertEqual([b for _, b in Art.asked], sorted({b for _, b in Art.asked}))      # never the same piece twice
        self.assertGreater(len(Art.asked), 3)

    def test_what_is_not_right_is_not_unpacked(self):
        self.shelve(land={"Land/a.png": b"hill"})
        Art.shelf["/art-1/land.zip"] = zipped(("Land/a.png", b"evil"), mode=zipfile.ZIP_STORED)
        pc.time.sleep = lambda s: None
        try:
            with self.assertRaises(unpack.Trouble): getart.really_get()
        finally: pc.time.sleep = real_sleep
        self.assertFalse((ROOT / "Art" / "Land").exists())
        self.assertFalse(getart.whole())

    def test_nothing_lands_outside(self):
        for name in ("../out.txt", "/out.txt", "a/../../out.txt", "C:/out.txt", "..\\out.txt"):
            with self.assertRaises(unpack.Trouble): getart.inside(name)

    def test_a_new_version(self):
        self.shelve(land={"Land/a.png": b"hill", "Land/b.png": b"tree", "Land/gone.png": b"old", "Land/mine.png": b"theirs"}, sound={"Sounds/c.wav": b"moo"})
        getart.really_get()
        time.sleep(.02)
        (ROOT / "Art" / "Land" / "mine.png").write_bytes(b"I painted this myself")
        Art.asked.clear()
        self.shelve("art-2", land={"Land/a.png": b"hill", "Land/b.png": b"a better tree", "Land/mine.png": b"new"})
        listed = json.loads(getart.LIST.read_text())
        self.shelve("art-1", sound={"Sounds/c.wav": b"moo"})
        listed["parts"] += json.loads(getart.LIST.read_text())["parts"]
        getart.LIST.write_text(json.dumps(listed))
        self.assertFalse(pc.art())
        getart.really_get()
        art = ROOT / "Art"
        self.assertEqual([p for p, _ in Art.asked], ["/art-2/land.zip"])                    # only the part that changed
        self.assertEqual((art / "Land" / "b.png").read_bytes(), b"a better tree")
        self.assertFalse((art / "Land" / "gone.png").exists())
        self.assertEqual((art / "Land" / "mine.png").read_bytes(), b"new")
        self.assertEqual((getart.LAID_ASIDE / "Land" / "mine.png").read_bytes(), b"I painted this myself")

    def test_art_of_his_own(self):
        for d in ("Ready", "Hero", "Stad"): (ROOT / "Art" / d).mkdir(parents=True)
        self.shelve(land={"Land/a.png": b"hill"})
        self.assertTrue(pc.art())                                                           # made it himself: nothing to fetch


class Workshop(unittest.TestCase):
    """From a dropped file to a ride in the game, with everything heavy pretended."""
    def setUp(self):
        for p in (ROOT / "Saved", MODS, ROOT / "Builds", ROOT / "Source" / "Eiland" / "Mine", ROOT / "in"): shutil.rmtree(p, ignore_errors=True)
        for p in (shopfile.OWN, ROOT / "fail-the-build"): p.unlink(missing_ok=True)
        (ROOT / "in").mkdir()
        self.shop = None
        self.begin()

    def begin(self):
        if self.shop: self.shop.close(); time.sleep(.05)
        self.shop = Shop()
        self.shop.start()

    def tearDown(self): self.shop.close()

    def drop(self, name, data, shop=None):
        self.k = getattr(self, "k", 0) + 1
        box = HOME / "in" / ("box%d" % self.k)
        box.mkdir(parents=True)
        (box / "f").write_bytes(data)
        return (shop or self.shop).dropped([(name, box / "f")])

    def mod(self, ident): return pretend.make_mod(ident.lower(), pretend.textures_of(ident))

    def until(self, what, seconds=20):
        end = time.time() + seconds
        while time.time() < end:
            if what(): return
            time.sleep(.02)
        self.fail("waited in vain; drops %s, round %s, failed %s\n%s" % (self.shop.drops, self.shop.round, self.shop.failed_round, "\n".join(self.shop.log[-30:])))

    def at(self, n, state): self.until(lambda: self.shop.find(n)["state"] == state)

    def build(self):
        self.shop.go()
        self.until(lambda: self.shop.round.get("done") is not None or self.shop.failed_round)

    def game(self, ident): return next((r["game"] for r in self.shop.rides() if r["id"] == ident), None)

    def table(self, name): return (ROOT / "Source" / "Eiland" / "Mine" / name).read_text(encoding="utf-8")

    def test_from_drop_to_game(self):
        n = self.drop("some name.zip", self.mod("Mini"))
        self.at(n, "done")
        self.assertEqual(self.game("Mini"), "new")
        self.assertFalse((HOME / "work" / str(n)).exists() or list((HOME / "in").glob("*")), "what was needed on the way is gone")
        self.build()
        self.assertIsNone(self.shop.failed_round)
        self.assertEqual(self.game("Mini"), "in")
        self.assertTrue((ROOT / "Builds" / "Windows" / "Eiland" / "Content" / "Rides" / "Mini.png").exists())
        self.assertIn('{"Mini",', self.table("IslandMods.inl"))
        self.assertIn("SM_Mini", self.table("IslandParts.inl"))
        self.assertNotIn("SM_Chiron", self.table("IslandParts.inl"))
        self.assertTrue((MODS / "ModScales.json").exists())

    def test_the_repository_stays_as_it_is(self):
        before = {f: f.read_bytes() for f in (ROOT / "Tools").rglob("*") if f.is_file()} | {f: f.read_bytes() for f in (ROOT / "Source" / "Eiland").glob("*") if f.is_file()}
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.build()
        self.assertEqual(before, {f: f.read_bytes() for f in before})

    def test_goes_in_by_itself_when_it_is_quiet(self):
        was, shopfile.REST = shopfile.REST, .3
        try:
            self.drop("a.zip", self.mod("Mini"))
            self.until(lambda: self.shop.round.get("done") == ["Mini"])
        finally: shopfile.REST = was

    def test_waits_when_asked(self):
        was, shopfile.REST = shopfile.REST, .1
        try:
            n = self.drop("a.zip", self.mod("Mini"))
            self.shop.pause()
            self.at(n, "done")
            time.sleep(1.8)
            self.assertEqual(self.shop.round, {"state": "rest"})
        finally: shopfile.REST = was

    def test_waits_for_somebody_who_went_to_fetch_another(self):
        was, shopfile.REST = shopfile.REST, .1
        try:
            n = self.drop("a.zip", self.mod("Mini"))
            self.shop.fetching_one()
            self.at(n, "done")
            time.sleep(1.8)
            self.assertEqual((self.shop.round, self.shop.state()["left"]), ({"state": "rest"}, None))
            self.drop("b.zip", self.mod("Tractor"))
            self.until(lambda: sorted(self.shop.round.get("done") or []) == ["Mini", "Tractor"])
        finally: shopfile.REST = was

    def test_waits_while_somebody_looks(self):
        was, shopfile.REST = shopfile.REST, 1.
        try:
            self.at(self.drop("a.zip", self.mod("Mini")), "done")
            for i in range(16): self.shop.stay(); time.sleep(.15)
            self.assertEqual(self.shop.round, {"state": "rest"})
            self.until(lambda: self.shop.round.get("done") == ["Mini"])
        finally: shopfile.REST = was

    def test_a_folder_full(self):
        numbers = [self.drop(i + ".zip", self.mod(i)) for i in ("Mini", "Tractor", "Boeing747", "Bell407")]
        for n in numbers: self.at(n, "done")
        self.build()
        self.assertEqual(sorted(self.shop.ingame), ["Bell407", "Boeing747", "Mini", "Tractor"])

    def test_two_rides_in_one_file(self):
        both = zipped(("a/mini.yft", "PRETEND"), ("a/mini.ytd", json.dumps(pretend.textures_of("Mini"))), ("b/raptor.yft", "PRETEND"), ("b/raptor.ytd", json.dumps(pretend.textures_of("Raptor"))))
        self.at(self.drop("pack.zip", both), "done")
        self.assertEqual({self.game("Mini"), self.game("Raptor")}, {"new"})

    def test_the_same_file_twice(self):
        a, b = self.drop("a.zip", self.mod("Mini")), self.drop("a (1).zip", self.mod("Mini"))
        self.at(a, "done")
        self.assertIn(self.shop.find(b)["state"], ("done",))
        if a != b: self.fail("made twice")

    def test_never_overwrites_without_asking(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        first = (MODS / "Mini" / "manifest.json").read_bytes()
        (MODS / "Mini" / "place.json").write_text('{"doubt": []}')
        n = self.drop("b.zip", pretend.make_mod("other", pretend.textures_of("Mini")))
        self.at(n, "ask")
        self.assertEqual((MODS / "Mini" / "manifest.json").read_bytes(), first)
        self.shop.answer(n, {"replace": False})
        self.assertEqual(self.shop.find(n)["state"], "done")
        self.assertEqual((MODS / "Mini" / "manifest.json").read_bytes(), first)
        n = self.drop("c.zip", pretend.make_mod("third", pretend.textures_of("Mini")))
        self.at(n, "ask")
        self.shop.answer(n, {"replace": True})
        self.at(n, "done")
        self.assertIn(b'"third"', (MODS / "Mini" / "manifest.json").read_bytes())
        self.assertEqual((HOME / "gone" / "Mini" / "manifest.json").read_bytes(), first, "the old one is kept")

    def own(self, name="Old Bus", kind="bus", paint="#1ba7b8", model="odd"):
        n = self.drop("x.zip", pretend.make_mod(model, ["nobody_%d" % getattr(self, "k", 0)]))
        self.at(n, "ask")
        self.shop.answer(n, {"new": {"name": name, "kind": kind, "paint": paint}})
        self.at(n, "done")
        return shopfile.read(shopfile.OWN, [])[-1]["id"]

    def test_the_colour_of_its_maker(self):
        meta = '<Item><modelName>%s</modelName>\n<colors><Item><indices content="char_array">\n 88 0 0 156 </indices></Item></colors></Item>'
        n = self.drop("a.zip", pretend.make_mod("odd", ["nobody_1"], meta % "other" + meta.replace("88", "111") % "odd"))
        self.at(n, "ask")
        self.assertEqual(self.shop.find(n)["paint_guess"], "#f7f7f2")
        self.shop.answer(n, {"new": {"name": "White", "kind": "car", "paint": ""}})
        self.at(n, "done")
        n = self.drop("b.zip", pretend.make_mod("plain", ["nobody_2"]))      # nothing written down: it stays as it came
        self.at(n, "ask")
        self.assertEqual(self.shop.find(n)["paint_guess"], "")
        self.shop.answer(n, {"new": {"name": "Plain", "kind": "car", "paint": ""}})
        self.at(n, "done")
        self.assertEqual([r["paint"] for r in self.shop.rides() if r["group"] == "own"], ["#f7f7f2", "#C8CDD0"])

    def test_a_question_holds_the_clock(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.until(lambda: self.shop.state()["left"] is not None)
        n = self.drop("b.zip", pretend.make_mod("odd", ["nobody"]))
        self.at(n, "ask")
        self.assertIsNone(self.shop.state()["left"])
        self.shop.forget(n)
        self.assertIsNotNone(self.shop.state()["left"])

    def test_a_ride_that_is_not_on_the_list(self):
        self.assertEqual(self.own(), "OldBus")
        mine = next(r for r in self.shop.rides() if r["id"] == "OldBus")
        self.assertEqual((mine["en"], mine["group"], mine["look"]), ("Old Bus", "own", "bus"))
        self.assertIn("size", mine["doubt"], "a bus of 4.4 metres is doubtful")
        self.build()
        row = next(l for l in self.table("IslandOwnMods.inl").splitlines() if '"OldBus"' in l)
        self.assertIn("0x1ba7b8,true", row)
        self.assertIn('"OldBus"', self.table("IslandFittings.inl"))

    def test_names_that_are_taken_or_strange(self):
        self.assertEqual(self.own("Mini"), "Mini2")                         # a ride of the list
        self.assertEqual(self.own("Sport"), "Sport2")                       # a ride of the game itself
        self.assertEqual(self.own("sport"), "Sport3")
        self.assertEqual(self.own('9"};\n#include <x> ../..'), "R9includeX")
        self.assertEqual(self.own("北京"), "MyRide")
        self.assertEqual(self.own("", "no such kind", "red; drop"), "MyRide2")
        self.build()
        self.assertEqual(self.table("IslandOwnMods.inl").count("\n"), 7)
        self.assertNotIn("#include", self.table("IslandOwnMods.inl"))

    def test_a_place_stays_when_a_ride_goes(self):
        self.own("One")
        self.own("Two")
        self.shop.take_out("One")
        self.build()
        rows = self.table("IslandOwnMods.inl").splitlines()[1:]
        self.assertTrue('"One"' in rows[0] and rows[0].endswith("false},") and '"Two"' in rows[1] and ",true" in rows[1], rows)

    def test_put_right_by_hand(self):
        ident = self.own("Mine", "car")
        wheels = [[1.5, .8, .3], [1.5, -.8, .3], [-1.5, .8, .3], [-1.5, -.8, .3]]
        self.shop.place(ident, {"wheels": wheels, "seat": [.2, .4, .7]})
        place = shopfile.read(MODS / ident / "place.json", {})
        self.assertEqual((place["wheels"], place["spots"]["seat_dside_f"], place["doubt"]), (wheels, [.2, .4, .7], []))
        for bad in ({"wheels": wheels[:2]}, {"wheels": [["a", 0, 0]] * 4}, {"seat": [1e9, 0, 0]}, {"seat": "x"}):
            self.shop.place(ident, bad)
            got = shopfile.read(MODS / ident / "place.json", {})
            self.assertFalse({"wheels", "spots"} & set(got), bad)
        self.shop.place(ident, {"wheels": wheels, "seat": [.2, .4, .7]})
        self.build()
        self.assertIn("1.5", next(l for l in self.table("IslandFittings.inl").splitlines() if ident in l))

    def test_turned_round_and_larger(self):
        ident = self.own("Mine", "car")
        self.shop.turn_round(ident, {"back": True})
        self.until(lambda: self.shop.drops[-1]["state"] == "done")
        self.shop.turn_round(ident, {"size": 1.25})
        self.until(lambda: self.shop.drops[-1]["state"] == "done")
        man = shopfile.read(MODS / ident / "manifest.json", {})
        self.assertEqual((man["options"]["yaw"], man["options"]["scale"], man["length"]), (180, 1.25, 5.5))

    def test_out_and_back(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.build()
        self.shop.take_out("Mini")
        self.assertEqual(self.game("Mini"), "out")
        self.shop.put_back("Mini")
        self.assertEqual(self.game("Mini"), "in")
        self.shop.take_out("Mini")
        self.shop.round = {"state": "rest"}
        self.build()
        self.assertEqual((self.game("Mini"), self.shop.ingame), ("", {}))
        self.assertFalse((ROOT / "Builds" / "Windows" / "Eiland" / "Content" / "Rides" / "Mini.png").exists())
        for bad in ("../..", "", "Nothing", "Mini/../Mini"): self.shop.take_out(bad); self.shop.put_back(bad)

    def test_troubles_have_a_name(self):
        for data, key in ((self.mod("Mini")[:300], "broken"), (b"<html>", "page"), (b"MZ12", "program"), (zipped(("a.txt", "x")), "empty"), (zipped(("car.yft", "LOCKED")), "locked"), (zipped(("car.yft", "garbage")), "broken")):
            with self.subTest(key):
                n = self.drop("x.zip", data)
                self.at(n, "trouble")
                self.assertEqual(self.shop.find(n)["key"], key)
                self.shop.forget(n)
                self.assertIsNone(self.shop.find(n))
        self.assertFalse(list((HOME / "in").glob("*")))

    def test_shape_nobody_understands_then_again(self):
        n = self.drop("x.zip", pretend.make_mod("impossible", pretend.textures_of("Mini")))
        self.at(n, "trouble")
        self.assertEqual(self.shop.find(n)["key"], "shape")
        self.assertFalse((MODS / "Mini").exists())
        self.shop.again(n)
        self.at(n, "trouble")

    def test_a_game_that_cannot_be_made(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.build()
        exe = ROOT / "Builds" / "Windows" / "Eiland.exe"
        exe.write_text("the old one")
        (ROOT / "fail-the-build").write_text("")
        self.at(self.drop("b.zip", self.mod("Tractor")), "done")
        self.shop.round = {"state": "rest"}
        self.build()
        self.assertEqual(self.shop.failed_round["key"], "build")
        self.assertEqual(exe.read_text(), "the old one")
        self.assertEqual(self.game("Tractor"), "new")
        (ROOT / "fail-the-build").unlink()
        self.build()
        self.assertEqual((self.shop.failed_round, self.game("Tractor"), exe.read_text()), (None, "in", "new game"))

    def test_saves_go_along(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.build()
        saved = ROOT / "Builds" / "Windows" / "Eiland" / "Saved" / "SaveGames" / "one.sav"
        saved.parent.mkdir(parents=True)
        saved.write_text("all my stars")
        self.at(self.drop("b.zip", self.mod("Tractor")), "done")
        self.shop.round = {"state": "rest"}
        self.build()
        self.assertEqual(saved.read_text(), "all my stars")
        self.assertEqual((ROOT / "Builds" / "Before" / "Eiland" / "Saved" / "SaveGames" / "one.sav").read_text(), "all my stars")

    def test_nothing_is_taken_away_while_somebody_plays(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.shop.playing = lambda: True
        self.build()
        self.assertEqual(self.shop.failed_round["key"], "playing")

    @unittest.skipUnless(os.name == "nt", "only Windows holds on to a program that runs")
    def test_sees_only_its_own_game_running(self):
        exe, other = ROOT / "Builds" / "Windows" / "Eiland.exe", ROOT / "in" / "Eiland.exe"
        ping = Path(os.environ["SystemRoot"]) / "System32" / "PING.EXE"
        exe.parent.mkdir(parents=True)
        for f in (exe, other): shutil.copyfile(ping, f)
        self.assertFalse(self.shop.playing())
        for f, there in ((other, False), (exe, True)):
            game = subprocess.Popen([f, "-n", "60", "127.0.0.1"], stdout=subprocess.DEVNULL)
            try: self.assertEqual(self.shop.playing(), there)
            finally: game.kill(); game.wait()
        end = time.time() + 5
        while self.shop.playing() and time.time() < end: time.sleep(.1)     # Windows lets go a moment later
        self.assertFalse(self.shop.playing())

    def test_somebody_else_holds_a_file(self):
        real, held = os.replace, []                                         # a virus scanner looks at everything that is new, three times as long as we would like

        def busy(a, b):
            held.append(str(b))
            if held.count(str(b)) % 4: raise PermissionError(13, "in use", str(b))
            return real(a, b)
        unpack.os.replace = busy
        try: self.at(self.drop("a.zip", self.mod("Mini")), "done")
        finally: unpack.os.replace = real
        self.assertGreater(len(held), 8)

    def test_a_fault_nobody_thought_of(self):
        clean, once = self.shop.clean, []

        def broken(d):
            if not once: once.append(1); raise RuntimeError("nobody thought of this")
            return clean(d)
        self.shop.clean = broken
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.at(self.drop("b.zip", self.mod("Tractor")), "done")
        self.assertEqual(once, [1])

    def test_goes_on_after_a_power_cut(self):
        stopped = Shop()                                                    # nobody works in this one: what is dropped stays lying
        self.shop.close()
        time.sleep(.1)
        n = self.drop("a.zip", self.mod("Mini"), stopped)
        stopped.find(n)["state"] = "opening"
        stopped.keep()
        self.shop = None
        self.begin()
        self.at(n, "done")

    def test_a_question_survives_too(self):
        n = self.drop("x.zip", pretend.make_mod("odd", ["nobody"]))
        self.at(n, "ask")
        self.begin()
        self.assertEqual(self.shop.find(n)["state"], "ask")
        self.shop.answer(n, {"new": {"name": "Odd", "kind": "car", "paint": "#112233"}})
        self.at(n, "done")

    def test_without_blender(self):
        there = pc.blender
        try:
            pc.blender = lambda: None
            self.shop.pc["blender"] = False
            n = self.drop("a.zip", self.mod("Mini"))
            self.at(n, "ready")
            time.sleep(.3)
            self.assertEqual(self.shop.find(n)["state"], "ready", "it waits, it is no trouble")
        finally: pc.blender = there
        self.shop.helper("blender")
        self.at(n, "done")

    def test_a_game_from_before_the_importer(self):
        self.at(self.drop("a.zip", self.mod("Mini")), "done")
        self.shop.close()
        (HOME / "shop.json").unlink()
        exe = ROOT / "Builds" / "Windows" / "Eiland.exe"
        exe.parent.mkdir(parents=True)
        exe.write_text("built by hand")
        self.begin()
        self.assertEqual(self.game("Mini"), "in")


class Door(unittest.TestCase):
    """Only this PC, only our own page."""
    @classmethod
    def setUpClass(cls):
        cls.server = importer.Server(("127.0.0.1", 0), importer.Page)
        cls.port = cls.server.server_address[1]
        threading.Thread(target=cls.server.serve_forever, daemon=True).start()
        cls.good = {"Cookie": "westhaven=" + importer.KEY, "X-Key": importer.KEY}

    @classmethod
    def tearDownClass(cls): cls.server.shutdown(); cls.server.server_close()

    def ask(self, method, path, body=None, host=None, **headers):
        c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        self.addCleanup(c.close)
        c.request(method, path, body, {"Host": host or "127.0.0.1:%d" % self.port, **{k.replace("_", "-"): v for k, v in headers.items()}})
        r = c.getresponse()
        out = r.status, r.read(), r
        c.close()
        return out

    def test_listens_only_here(self): self.assertEqual(self.server.server_address[0], "127.0.0.1")

    def test_with_the_key(self):
        code, _, r = self.ask("GET", "/?key=" + importer.KEY)
        self.assertEqual((code, r.getheader("Location")), (303, "/"))
        self.assertIn("HttpOnly; SameSite=Strict", r.getheader("Set-Cookie"))
        code, body, r = self.ask("GET", "/", **self.good)
        self.assertEqual(code, 200)
        self.assertIn("default-src 'self'", r.getheader("Content-Security-Policy"))
        for f in ("app.js", "look.css", "words.js", "draw.js", "turn.js", "cooper.woff2", "icon.svg"): self.assertEqual(self.ask("GET", "/" + f, **self.good)[0], 200, f)
        self.assertEqual(json.loads(self.ask("GET", "/state?since=-1", **self.good)[1])["kinds"], list(known.KINDS))

    def test_without(self):
        for path in ("/", "/state", "/log", "/app.js", "/?key=wrong", "/?key="): self.assertEqual(self.ask("GET", path)[0], 403, path)
        for path in ("/go", "/drop?box=aaaaaaaaaa&name=a.zip", "/out"):
            self.assertEqual(self.ask("POST", path, b"{}")[0], 403)
            self.assertEqual(self.ask("POST", path, b"{}", Cookie=self.good["Cookie"])[0], 403, "the cookie alone is not enough to do something")

    def test_from_another_page(self):
        self.assertEqual(self.ask("GET", "/state", host="evil.example", **self.good)[0], 403)
        self.assertEqual(self.ask("GET", "/?key=" + importer.KEY, host="evil.example")[0], 403)
        self.assertEqual(self.ask("POST", "/go", b"{}", Origin="https://evil.example", **self.good)[0], 403)

    def test_ways_out_of_the_folder(self):
        for path in ("/../shop.py", "/%2e%2e/shop.py", "/..%5cshop.py", "/../../../etc/passwd", "/ride/../manifest.json", "/ride/Mini/shop.json", "/ride/Mini/..%2f..%2fshop.json", "//etc/passwd", "/web/index.html"):
            self.assertEqual(self.ask("GET", path, **self.good)[0], 404, path)

    def test_strange_words(self):
        for path, body in (("/answer", b"[1]"), ("/answer", b"not json"), ("/nothing", b"{}"), ("/dropped", b'{"box":"none"}')):
            self.assertIn(self.ask("POST", path, body, **self.good)[0], (400, 404), path)
        for path, body in (("/answer", b'{"n":99}'), ("/again", b'{"n":"x"}'), ("/out", b'{"id":"../.."}'), ("/back", b"{}"), ("/place", b'{"id":"Nope"}'), ("/turn", b'{"id":null}'), ("/site", b'{"what":"file:///c:/"}'), ("/helper", b'{"what":"rm"}')):
            self.assertEqual(self.ask("POST", path, body, **self.good)[0], 200, path)

    def test_a_whole_book(self):
        try: self.assertEqual(self.ask("POST", "/answer", b"x" * (2 << 20), **self.good)[0], 400)
        except ConnectionError: pass                            # it hung up before the end: as good

    def test_drop(self):
        importer.shop.drops.clear()
        box = "abcdefghij"
        self.assertEqual(self.ask("POST", "/drop?box=%s&name=..%%2F..%%2Fcar.zip" % box, b"hello", **self.good)[0], 200)
        lies = list((HOME / "in" / box).glob("*"))
        self.assertEqual([p.name for p in lies], ["0000-car.zip"])
        self.assertEqual(json.loads(self.ask("POST", "/dropped", json.dumps({"box": box}), **self.good)[1])["numbers"], [importer.shop.count])
        self.assertEqual(self.ask("POST", "/drop?box=../../x&name=a", b"x", **self.good)[0], 413)

    def test_drop_too_big(self):
        c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        c.putrequest("POST", "/drop?box=abcdefghij&name=a.zip")
        for k, v in {**self.good, "Content-Length": str(9 << 30)}.items(): c.putheader(k, v)
        c.endheaders()
        r = c.getresponse()
        self.assertEqual((r.status, json.loads(r.read())["key"]), (413, "toobig"))
        c.close()


if __name__ == "__main__":
    unittest.main(verbosity=1)
