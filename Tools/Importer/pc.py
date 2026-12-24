"""What this PC has and what it still needs. Finds Unreal, Visual Studio and Blender by itself, and fetches the small helpers.

Fetched is only what stands in HELPERS: from the site of its own makers, one exact version, and thrown away when it isn't to the letter
what it was when we looked at it. Nothing is installed: everything lands in Saved/Importer/helpers and goes when that folder goes."""
import hashlib, http.client, json, os, re, shutil, string, subprocess, time, urllib.request, zipfile
from pathlib import Path
from unpack import HIDDEN, Trouble, far, move

ROOT = Path(os.environ.get("WESTHAVEN_ROOT") or Path(__file__).resolve().parents[2])          # another tree: only for the tests
HOME = Path(os.environ.get("WESTHAVEN_IMPORTER") or ROOT / "Saved" / "Importer")
HELPERS_AT = HOME / "helpers"
UNREAL = "5.8"
GB = 1 << 30

HELPERS = {
    # The small 7zr can open the big installer without installing it; the big one can also read .rar.
    "7zr": ("https://github.com/ip7z/7zip/releases/download/26.06/7zr.exe", "e80db2dad715a6c5adabe292d31ed54e11f4e9b99ca349827b50573b175891bc", 600064),
    "7z": ("https://github.com/ip7z/7zip/releases/download/26.06/7z2606-x64.exe", "9b697f65ecc2d9b0152f5ee96d72dde522a7827690349d9307935dacf40f42ec", 1659704),
    # Reads the files a vehicle mod is made of. Not ours and not in this repository: it comes from the page of its maker.
    "codewalker": ("https://codeload.github.com/dexyfex/CodeWalker/zip/485d56bec00262ed7fa472261cce7bbc6202b96e", None, 3749305),
    "blender": ("https://download.blender.org/release/Blender5.2/blender-5.2.6-windows-x64.zip", "005457c5228eb777adadc3587a8d8eef864cac730b92001f6cffd1918c1f033e", 405737032),
}
# GitHub packs the source anew whenever it likes, so not the zip but what is in it has to be right.
CODEWALKER_CORE = "3b6454794e8d021cdc183308306c2722461e2282951a4d1654db8bb6b52243fd"


def drives():
    if os.name != "nt": return []
    return [d + ":\\" for d in string.ascii_uppercase if os.path.exists(d + ":\\")]


def unreal():
    """The folder of Unreal Engine 5.8, or None. First where Epic's own launcher says it is."""
    tries = []
    try:
        listed = Path(os.environ.get("ProgramData", r"C:\ProgramData")) / "Epic" / "UnrealEngineLauncher" / "LauncherInstalled.dat"
        for item in json.loads(listed.read_text(encoding="utf-8-sig")).get("InstallationList", []):
            if item.get("AppName") == "UE_" + UNREAL: tries.append(item["InstallLocation"])
    except (OSError, ValueError, KeyError): pass
    if os.name == "nt":
        import winreg
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\EpicGames\Unreal Engine\%s" % UNREAL) as k: tries.append(winreg.QueryValueEx(k, "InstalledDirectory")[0])
        except OSError: pass
    tries += [d + p for d in drives() for p in (r"Program Files\Epic Games\UE_" + UNREAL, r"Epic Games\UE_" + UNREAL, r"Epic\UE_" + UNREAL, r"Games\UE_" + UNREAL, "UE_" + UNREAL)]
    return next((Path(t) for t in tries if (Path(t) / "Engine" / "Build" / "BatchFiles" / "Build.bat").exists()), None)


def studio():
    """Visual Studio with the C++ tools that the game is compiled with."""
    where = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
    if not where.exists(): return None
    try:
        r = subprocess.run([str(where), "-latest", "-products", "*", "-version", "[17.0,", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                           capture_output=True, text=True, timeout=30, **HIDDEN)
    except (OSError, subprocess.TimeoutExpired): return None
    return Path(r.stdout.strip().splitlines()[0]) if r.stdout.strip() else None


def blender():
    """A Blender from 4.5 on. The one we fetched ourselves goes first: with that one it was tried."""
    own = sorted(HELPERS_AT.glob("blender-*/blender.exe"))
    if own: return own[-1]
    found = []
    for d in drives():
        for base in (r"Program Files\Blender Foundation", r"Program Files (x86)\Steam\steamapps\common", r"SteamLibrary\steamapps\common", "Blender"):
            for exe in Path(d + base).glob("Blender*/blender.exe") if Path(d + base).is_dir() else ():
                m = re.search(r"(\d+)\.(\d+)", exe.parent.name)
                version = (int(m[1]), int(m[2])) if m else next(((int(v[1]), int(v[2])) for p in exe.parent.iterdir() if (v := re.fullmatch(r"(\d+)\.(\d+)", p.name))), (0, 0))
                if (4, 5) <= version < (6, 0): found.append((version, exe))
    if os.environ.get("WESTHAVEN_BLENDER"): return Path(os.environ["WESTHAVEN_BLENDER"])
    return max(found)[1] if found else None


def dotnet():
    """The .NET that Unreal brings along can compile the decoder; otherwise one that is on this PC."""
    engine = unreal()
    if engine:
        for exe in sorted((engine / "Engine" / "Binaries" / "ThirdParty" / "DotNet").glob("*/win-x64/dotnet.exe"), reverse=True):
            if (exe.parent / "sdk").is_dir(): return exe
    exe = shutil.which("dotnet")
    if exe:
        try: said = subprocess.run([exe, "--list-sdks"], capture_output=True, text=True, timeout=30, **HIDDEN).stdout
        except (OSError, subprocess.TimeoutExpired): said = ""
        if any(int(v) >= 8 for v in re.findall(r"^(\d+)\.", said, re.M)): return Path(exe)
    return None


def seven():
    for exe in (HELPERS_AT / "7z" / "7z.exe", Path(os.environ.get("ProgramFiles", r"C:\Program Files")) / "7-Zip" / "7z.exe"):
        if exe.exists(): return exe
    return None


def art():
    """Is the art of the game here? Without it there is nothing to put a ride into. Whoever made it himself doesn't need ours."""
    import getart
    return getart.whole() if getart.PLACED.exists() else all((ROOT / "Art" / part).is_dir() for part in ("Ready", "Hero", "Stad"))


def built():
    return (ROOT / "Builds" / "Windows" / "Eiland.exe").exists()


def running(exe):
    """Is this very program running? Windows refuses to open it for writing then (32: somebody else is using it)."""
    if os.name != "nt" or not exe.exists(): return False
    import ctypes
    from ctypes import wintypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateFileW.restype = wintypes.HANDLE
    k.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, wintypes.LPVOID, wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
    k.CloseHandle.argtypes = [wintypes.HANDLE]
    h = k.CreateFileW(far(exe), 0x40000000, 7, None, 3, 0, None)          # to write, sharing everything, only when it exists; nothing is written
    if h != wintypes.HANDLE(-1).value:
        k.CloseHandle(h)
        return False
    return ctypes.get_last_error() == 32


def free(path):
    """What the disk still has room for, in bytes."""
    return shutil.disk_usage(str(path)).free


def look():
    """Everything the page has to know. Only facts; the page has the words."""
    import getart
    room = free(HOME if HOME.exists() else ROOT)
    return {"unreal": bool(unreal()), "studio": bool(studio()), "blender": bool(blender()), "dotnet": bool(dotnet()), "decoder": (HELPERS_AT / "modx" / "modx.dll").exists(),
            "art": art(), "art_gb": getart.gigabytes(), "built": built(), "free": round(room / GB, 1)}


# ---- fetching
def fetch(what, say=lambda done, whole: None):
    """One file, checked to the last letter. Goes on where a broken download stopped."""
    url, sha, size = HELPERS[what]
    return download(url, HELPERS_AT / "down" / (what + "-" + url.rsplit("/", 1)[-1][:60]), size, sha, say, what)


def download(url, to, size, sha, say=lambda done, whole: None, what="", room=4):
    """A file to the last letter, going on where it stopped. room: how many times its size the disk must have free."""
    part = to.with_name(to.name + ".part")
    to.parent.mkdir(parents=True, exist_ok=True)
    if to.exists() and (not sha or total(to) == sha): return to
    if free(to.parent) < size * room + GB: raise Trouble("disk", need=round(size * room / GB + 1))
    tries, reached = 0, 0
    while tries < 4:
        have = part.stat().st_size if part.exists() else 0
        tries, reached = 0 if have > reached + min(8 << 20, size // 100) else tries + 1, max(have, reached)          # as long as it gets further it isn't in vain
        ask = urllib.request.Request(url, headers={"User-Agent": "importer", **({"Range": "bytes=%d-" % have} if have else {})})
        try:
            if not (sha and have >= size):        # else it was all there already, only not looked at yet
                with urllib.request.urlopen(ask, timeout=40) as r:
                    if have and r.status != 206: have = 0
                    with open(part, "ab" if have else "wb") as f:
                        while True:
                            block = r.read(1 << 18)
                            if not block: break
                            f.write(block)
                            have += len(block)
                            if have > size * 1.5 + (1 << 20): raise Trouble("helper", what=what)
                            say(have, size)
        except (OSError, ValueError, http.client.HTTPException):
            time.sleep(min(6, tries * 2))
            continue
        if have < size and sha: continue          # the line was cut without a word
        if sha and total(part) != sha:
            part.unlink()                         # not what it should be: from the start once more
            reached = 0
            continue
        move(part, to)
        return to
    raise Trouble("internet", what=what)


def total(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""): h.update(block)
    return h.hexdigest()


def get_seven(say=lambda done, whole: None):
    if seven(): return seven()
    if os.name != "nt": raise Trouble("helper", what="7z")
    small, big = fetch("7zr", say), fetch("7z", say)
    to = HELPERS_AT / "7z"
    subprocess.run([str(small), "x", "-y", "-bd", "-o" + str(to), str(big), "7z.exe", "7z.dll", "License.txt"], capture_output=True, stdin=subprocess.DEVNULL, timeout=120, **HIDDEN)
    if not seven(): raise Trouble("helper", what="7z")
    return seven()


def get_blender(say=lambda done, whole: None):
    if blender(): return blender()
    pack = fetch("blender", say)
    fresh = HELPERS_AT / "fresh"
    shutil.rmtree(far(fresh), ignore_errors=True)
    with zipfile.ZipFile(pack) as z:
        for e in z.infolist():                    # the checksum was right, so the names are Blender's own
            z.extract(e, far(fresh))
    folder = next(fresh.glob("blender-*"))
    move(folder, HELPERS_AT / folder.name)
    shutil.rmtree(far(fresh), ignore_errors=True)
    pack.unlink()
    return blender()


def get_decoder(say=lambda done, whole: None):
    """The small program that reads vehicle files: ours (Tools/Mods/modx) on top of CodeWalker, compiled here."""
    source = ROOT / "Tools" / "Mods" / "modx"
    mark = hashlib.sha256((source / "Program.cs").read_bytes() + (source / "modx.csproj").read_bytes()).hexdigest()
    out, note = HELPERS_AT / "modx", HELPERS_AT / "modx" / "from.txt"
    net = dotnet()
    if not net: raise Trouble("unreal")
    if (out / "modx.dll").exists() and note.exists() and note.read_text() == mark: return [str(net), str(out / "modx.dll")]
    core = HELPERS_AT / "src" / "CodeWalker" / "CodeWalker.Core"
    if not (core / "checked.txt").exists():
        with zipfile.ZipFile(fetch("codewalker", say)) as z:
            top = z.namelist()[0].split("/")[0] + "/CodeWalker.Core/"
            names = sorted(n for n in z.namelist() if n.startswith(top) and not n.endswith(("/", "magic.dat")))
            h = hashlib.sha256()
            for n in names: h.update(n[len(top):].encode() + b"\0" + hashlib.sha256(z.read(n).replace(b"\r\n", b"\n")).digest())
            if h.hexdigest() != CODEWALKER_CORE or any(".." in n for n in names): raise Trouble("helper", what="codewalker")
            for n in names:
                to = core / n[len(top):]
                os.makedirs(far(to.parent), exist_ok=True)
                Path(far(to)).write_bytes(z.read(n))
        # It can also work with the other game's own locked files. We don't want that, so what it needs for it stays out.
        (core / "Resources").mkdir(exist_ok=True)
        (core / "Resources" / "magic.dat").write_bytes(b"")
        (core / "checked.txt").write_text(CODEWALKER_CORE)
    work = HELPERS_AT / "src" / "modx"
    work.mkdir(parents=True, exist_ok=True)
    for f in ("Program.cs", "modx.csproj"): shutil.copy(source / f, work / f)
    env = {**os.environ, "DOTNET_CLI_TELEMETRY_OPTOUT": "1", "DOTNET_NOLOGO": "1", "DOTNET_CLI_HOME": str(HELPERS_AT / "net"), "NUGET_PACKAGES": str(HELPERS_AT / "net" / "packages"), "DOTNET_ROOT": str(net.parent)}
    major = re.findall(r"^(\d+)\.", subprocess.run([str(net), "--list-sdks"], capture_output=True, text=True, timeout=60, env=env, **HIDDEN).stdout, re.M)
    fresh = HELPERS_AT / "modx.new"
    shutil.rmtree(far(fresh), ignore_errors=True)
    r = subprocess.run([str(net), "build", str(work / "modx.csproj"), "-c", "Release", "-o", str(fresh), "--nologo", "-v", "q", "-p:TargetFramework=net%s.0" % (major or ["10"])[-1]],
                       capture_output=True, text=True, encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL, timeout=900, env=env, cwd=str(work), **HIDDEN)
    if r.returncode or not (fresh / "modx.dll").exists():
        (HOME / "decoder.txt").write_text(r.stdout + r.stderr, encoding="utf-8")
        raise Trouble("internet" if re.search(r"NU1301|NU1101|unable to load the service index", r.stdout, re.I) else "helper", what="codewalker")
    (fresh / "from.txt").write_text(mark)
    shutil.rmtree(far(out), ignore_errors=True)
    move(fresh, out)
    return [str(net), str(out / "modx.dll")]
