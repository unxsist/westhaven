"""Your own rides in Westhaven: a page on this PC, and the workshop behind it (shop.py).

    Import cars.bat                      what everybody uses
    python Tools/Importer/importer.py    the same, by hand        --no-window   prints the address and opens nothing

It listens on 127.0.0.1 only: no other computer can reach it. A key in the address keeps other pages in the browser out as well.
It stops by itself when the page has been closed for a while and there is nothing left to do."""
import http.server, json, mimetypes, os, re, secrets, shutil, socket, subprocess, sys, threading, time, urllib.request, webbrowser
from pathlib import Path
from urllib.parse import parse_qs, unquote, urlsplit

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import known, pc, unpack                                       # noqa: E402
from shop import MODS, Shop                                    # noqa: E402
from unpack import move                                         # noqa: E402

KEY = secrets.token_urlsafe(24)
WEB = HERE / "web"
MAX_DROP = 3 * pc.GB
KINDS = {".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8", ".js": "text/javascript; charset=utf-8", ".svg": "image/svg+xml", ".png": "image/png", ".webp": "image/webp", ".woff2": "font/woff2", ".bin": "application/octet-stream"}
shop = Shop()
seen = [time.time()]
drops = {}                                                     # box -> {"files": [...], "bytes": n}, while it is coming in


class Page(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server_version, sys_version = "Westhaven", ""

    def log_message(self, *_): pass

    def reply(self, code, body=b"", kind="application/json", **more):
        if not isinstance(body, (bytes, bytearray)): body = json.dumps(body, ensure_ascii=False).encode()
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("Content-Security-Policy", "default-src 'self'; img-src 'self' data: blob:; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'")
        for k, v in more.items(): self.send_header(k.replace("_", "-"), v)
        self.end_headers()
        if self.command != "HEAD": self.wfile.write(body)

    def allowed(self):
        """Only this PC, only by this address, and only our own page."""
        port = self.server.server_address[1]
        if self.headers.get("Host") not in ("127.0.0.1:%d" % port, "localhost:%d" % port): return False
        origin = self.headers.get("Origin")
        if origin and origin not in ("http://127.0.0.1:%d" % port, "http://localhost:%d" % port): return False
        if self.command == "POST" and self.headers.get("X-Key") != KEY: return False
        m = re.search(r"(?:^|;\s*)westhaven=([\w-]+)", self.headers.get("Cookie") or "")
        return bool(m) and secrets.compare_digest(m[1], KEY)

    def careful(self, what):
        try: what()
        except (ConnectionError, TimeoutError): pass
        except Exception as e:                                 # a fault of ours is no reason to leave the page waiting
            shop.say("page", self.command, self.path.split("?")[0], repr(e))
            self.close_connection = True
            try: self.reply(500, {"key": "disk" if getattr(e, "errno", 0) == 28 else "strange", "words": {}})
            except (ConnectionError, TimeoutError): pass

    def do_GET(self): self.careful(self.get)

    do_HEAD = do_GET

    def do_POST(self): self.careful(self.post)

    def get(self):
        url = urlsplit(self.path)
        path, asked = unquote(url.path), parse_qs(url.query)
        if path == "/" and secrets.compare_digest((asked.get("key") or [""])[0], KEY) and self.headers.get("Host", "").split(":")[0] in ("127.0.0.1", "localhost"):
            return self.reply(303, b"", Location="/", Set_Cookie="westhaven=%s; HttpOnly; SameSite=Strict; Path=/" % KEY)
        if path == "/alive": return self.reply(200, b"westhaven", "text/plain")
        if not self.allowed(): return self.reply(403, (WEB / "again.html").read_bytes(), KINDS[".html"])
        seen[0] = time.time()
        if path == "/": return self.reply(200, (WEB / "index.html").read_bytes().replace(b"{{KEY}}", KEY.encode()), KINDS[".html"])
        if path == "/state": return self.reply(200, shop.wait(int((asked.get("since") or ["-1"])[0] or -1)))
        if path == "/log": return self.reply(200, "\n".join(shop.log).encode(), "text/plain; charset=utf-8")
        m = re.fullmatch(r"/ride/([A-Za-z0-9]+)/(card\.png|turn\.bin|manifest\.json|place\.json)", path)
        file = MODS / m[1] / m[2] if m else WEB / path.lstrip("/")
        if m or re.fullmatch(r"/([a-z0-9-]+/)*[a-z0-9-]+\.(html|css|js|svg|png|webp|woff2)", path):
            if file.is_file(): return self.reply(200, file.read_bytes(), KINDS.get(file.suffix, "application/json"))
        if m and m[2] == "place.json": return self.reply(200, b"{}")          # nothing was put right by hand
        self.reply(404, b"{}")

    def body(self, most=1 << 20):
        n = int(self.headers.get("Content-Length") or 0)
        if n > most:
            self.close_connection = True
            raise ValueError
        return self.rfile.read(n)

    def post(self):
        url = urlsplit(self.path)
        path, asked = url.path, {k: v[0] for k, v in parse_qs(url.query).items()}
        if not self.allowed():
            self.close_connection = True
            return self.reply(403, b"{}")
        seen[0] = time.time()
        if path == "/drop": return self.drop(asked)
        try: what = json.loads(self.body() or b"{}")
        except ValueError: return self.reply(400, b"{}")
        if not isinstance(what, dict): return self.reply(400, b"{}")
        if path == "/dropped":
            got = drops.pop(what.get("box"), None)
            if not got or not got["files"]: return self.reply(400, b"{}")
            # Every archive on its own; loose files that came together belong together.
            loose = [f for f in got["files"] if unpack.wanted(f[0]) and not f[0].lower().endswith(".rpf")]
            packs = [f for f in got["files"] if f not in loose]
            if loose and packs and not any(unpack.inside(n) for n, _ in packs): loose, packs = got["files"], []
            numbers = [shop.dropped(self.apart(f)) for f in packs] + ([shop.dropped(loose)] if loose else [])
            return self.reply(200, {"numbers": numbers})
        n, ident = what.get("n"), str(what.get("id") or "")
        if path == "/get":                                     # the page of the maker, in the browser of whoever sits here
            item = known.LISTED.get(ident)
            page = (item or {}).get("source_url") or (item or {}).get("url", "")
            if page.startswith("https://"):
                shop.fetching_one()
                webbrowser.open(page)
        elif path == "/site": self.site(what.get("what"))
        elif path == "/answer": shop.answer(n, what)
        elif path == "/again": shop.again(n)
        elif path == "/forget": shop.forget(n)
        elif path == "/out": shop.take_out(ident)
        elif path == "/back": shop.put_back(ident)
        elif path == "/place": shop.place(ident, what)
        elif path == "/turn": shop.turn_round(ident, what)
        elif path == "/helper": shop.helper(what.get("what"))
        elif path == "/look": shop.look()
        elif path == "/go": shop.go()
        elif path == "/pause": shop.pause()
        elif path == "/stay": shop.stay()
        elif path == "/play": shop.play()
        elif path == "/bye": seen[0] = time.time() - 570
        else: return self.reply(404, b"{}")
        self.reply(200, b"{}")

    @staticmethod
    def site(what):
        page = {"unreal": "https://www.unrealengine.com/download", "studio": "https://visualstudio.microsoft.com/vs/community/", "help": "https://github.com/unxsist/westhaven#bring-your-own-cars", "art": "https://github.com/unxsist/westhaven#build-it"}.get(what)
        if page: webbrowser.open(page)

    @staticmethod
    def apart(file):
        """A box of its own for each archive, so that one can go while the others stay."""
        name, path = file
        box = pc.HOME / "in" / secrets.token_hex(6)
        box.mkdir(parents=True)
        move(path, box / Path(path).name)
        return [(name, box / Path(path).name)]

    def drop(self, asked):
        """One file of what was dropped, straight to the disk."""
        size, name, box = int(self.headers.get("Content-Length") or 0), asked.get("name", "file")[:300], asked.get("box", "")
        if not re.fullmatch(r"[a-z0-9]{8,24}", box) or size > MAX_DROP:
            self.close_connection = True
            return self.reply(413, {"key": "toobig"})
        pc.HOME.mkdir(parents=True, exist_ok=True)
        if pc.free(pc.HOME) < size + 4 * pc.GB:
            self.close_connection = True
            return self.reply(507, {"key": "disk", "words": {"need": round(size / pc.GB) + 6}})
        got = drops.setdefault(box, {"files": []})
        folder = pc.HOME / "in" / box
        folder.mkdir(parents=True, exist_ok=True)
        to = folder / ("%04d-%s" % (len(got["files"]), unpack.plain(name)))
        left = size
        with open(unpack.far(to), "wb") as f:
            while left:
                part = self.rfile.read(min(left, 1 << 20))
                if not part: break
                f.write(part)
                left -= len(part)
                seen[0] = time.time()
        if left:
            to.unlink()
            return self.reply(400, b"{}")
        got["files"].append((name, str(to)))
        self.reply(200, b"{}")


class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = False

    def handle_error(self, *_): pass


def window(address):
    """In a window of its own when that can (Edge is on every Windows), otherwise in the browser."""
    if "--no-window" in sys.argv or os.environ.get("WESTHAVEN_NO_WINDOW"): return print(address, flush=True)
    if os.name == "nt":
        for base in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles")):
            edge = Path(base or "", "Microsoft", "Edge", "Application", "msedge.exe")
            if base and edge.exists():
                subprocess.Popen([str(edge), "--app=" + address, "--window-size=1360,900"])
                return
    webbrowser.open(address)


def main():
    pc.HOME.mkdir(parents=True, exist_ok=True)
    note = pc.HOME / "open.json"
    try:                                                       # it is open already: show that one
        old = json.loads(note.read_text())
        with urllib.request.urlopen("http://127.0.0.1:%d/alive" % old["port"], timeout=2) as r:
            if r.read() == b"westhaven": return window("http://127.0.0.1:%d/?key=%s" % (old["port"], old["key"]))
    except (OSError, ValueError, KeyError): pass
    server = Server(("127.0.0.1", int(os.environ.get("WESTHAVEN_PORT") or 0)), Page)
    note.write_text(json.dumps({"port": server.server_address[1], "key": KEY}))
    # What an interrupted drop left behind.
    kept = {Path(p).parent.name for d in shop.drops for _, p in d["files"]}
    for box in (pc.HOME / "in").glob("*"):
        if box.name not in kept: shutil.rmtree(unpack.far(box), ignore_errors=True)
    shop.start()
    threading.Thread(target=server.serve_forever, daemon=True).start()
    window("http://127.0.0.1:%d/?key=%s" % (server.server_address[1], KEY))
    try:
        while True:                                            # as long as somebody looks, or something is being made
            time.sleep(5)
            busy = shop.round["state"] == "busy" or shop.fetching and "part" in shop.fetching or any(d["state"] in ("waiting", "opening", "making") for d in shop.drops)
            if time.time() - seen[0] > 600 and not busy: break
    except KeyboardInterrupt: pass
    shop.close()
    note.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
