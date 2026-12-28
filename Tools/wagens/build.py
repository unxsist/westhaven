"""Builds the rides of round six, inside Blender:
    blender -b --factory-startup --disable-autoexec --python Tools/wagens/build.py -- [--ids Motor,Bed] [--foto DIR] [--shot voor,acht]
Without --foto: Art/Wagens/SM_Wagens<Ride><Part>.fbx, stats.json, and Source/Eiland/IslandWagensParts.inl (what moves about what).
With --foto: four pictures a ride: from in front, from behind with everything turned that can turn, from the side, and out of his own eyes."""
import json
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import basis
from basis import *

ROOT_ = Path(__file__).resolve().parents[2]
SETS = ("een", "twee", "drie", "vier", "vijf", "zes", "zeven", "acht")
JOINT = .90                                                          # how far apart the halves of the long bus stand, for the photographs
WATER = {"Badeend", "Zwaan", "Kajak", "Catamaran", "Vleugelboot", "Sleepboot", "Vikingschip", "Surfplank", "Moerasboot"}


def all_rides():
    out = {}
    for name in SETS:
        if (Path(__file__).resolve().parent / (name + ".py")).exists():
            m = __import__(name)
            for id, paint in m.ALL:
                out[id] = (getattr(m, id), paint)
    return out


def model(id, fn, paint):
    r = Ride(id, paint)
    DIALS.clear()
    fn(r)
    r.places["dials"] = list(DIALS)
    for n in list(r.parts):
        if not r.parts[n].pack().mats:
            del r.parts[n]
            if r.info[n]["move"] != "wheel":
                del r.info[n]
    return r


def turn(axis, a):
    """v -> turned by a about the axis, with the plain formula: the same numbers as FQuat(axis, a) gives in the game."""
    k = np.asarray(axis, float)
    k = k / np.linalg.norm(k)
    K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]])
    return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K


def pose(info, name, act, steer, up=None):
    """(R, shift) of a part that is modelled where it is. As Turn() in IslandWagensShow.cpp."""
    i = info[name]
    at, m = np.array(i["at"]), i["move"]
    R, d = np.eye(3), np.zeros(3)
    if m == "blok":
        return blok(info, i["phase"], at)
    if m == "steer":
        R = turn(i["axis"], i["amount"] * steer)
    elif m == "act":
        R = turn(i["axis"], i["amount"] * act)
    elif m == "arm":
        d = np.array(i["axis"]) * i["amount"] * act
    elif m in ("spin", "drive"):
        R = turn(i["axis"], .4 * act)
    elif m == "boom":
        R = turn(i["axis"], i["amount"] * act * .5)
    elif m == "grow":
        R = np.eye(3) * max(1e-3, act)
    shift = at - R @ at + d
    if i["on"]:
        R2, s2 = pose(info, i["on"], act, steer)
        return R2 @ R, R2 @ shift + s2
    return R, shift


STAND = "recht"


def blok(info, k, at):
    """A piece of the block robot, or of the car that it is (acht.py): modelled round its own joint, and put where that is."""
    import acht
    stand = acht.POSES["auto" if any(i["move"] == "wheel" for i in info.values()) else STAND]
    T, q = stand[acht.VOLG[int(k)]]
    R = acht.mat3(q)
    return R, np.array(T) - R @ np.array(at)


def on_wagon(r, n):
    """The wagon that a piece hangs on, or nothing."""
    while r.info[n]["on"]:
        n = r.info[n]["on"]
        if r.info[n]["move"] == "wagon":
            return n
    return ""


def whole(r, act=0., steer=0., who=True, eyes=False):
    """The ride in one piece, for a picture."""
    out = Part()
    hook = {}
    c = np.array([rgb("#%06x" % r.paint)[:3]])
    joint = next((i for i in r.info.values() if i["move"] == "bellows"), None)
    for n, p in r.parts.items():
        i = r.info[n]
        if i["move"] == "bellows":                                   # as StretchWagen() does it, standing straight
            for k in range(int(i["rate"])):
                out.put(p, ((-(k + .5) / i["rate"] * JOINT, 0, 0),))
            continue
        if i["move"] == "wheel":
            for (x, y, z) in filter(None, i["hubs"]):
                S = turn((0, 0, 1), i["amount"] * steer * .5 if x > .2 and i.get("steers", True) else 0.) @ (np.diag([-1., -1., 1.]) if y < -.01 else np.eye(3))
                R, d = pose(r.info, i["on"], act, steer) if i["on"] else (np.eye(3), np.zeros(3))
                out.put(p, (R @ np.array([x, y, z]) + d,), R=R @ S)
            continue
        if i["move"] == "wagon":
            # One kind behind the other, each in its own place; a kind of its own (phase 1, 2, ...) only there.
            step = i["rate"] or 1.6
            tail = min(c[0][:, 0].min() for m_, q_ in r.parts.items() if r.info[m_]["move"] != "wagon" and not on_wagon(r, m_) for l in q_.mats.values() for c in l)
            head = max(c[0][:, 0].max() for l in p.mats.values() for c in l)
            hook[n] = [(tail - head + .30 - step * k, .12 * math.sin(k * 2.), 0.) for k in range(min(3, int(i["amount"]))) if not i["phase"] or int(i["phase"]) == k + 1]
            if joint:
                hook[n] = [(joint["at"][0] - JOINT - joint["amount"], 0., 0.)]
            for at_ in hook[n]:
                out.put(p, (at_,), tint={m: c for m in p.mats} if i["coat"] else None)
            continue
        if on_wagon(r, n):
            for at_ in hook.get(on_wagon(r, n), []):
                R, d = pose(r.info, n, act, steer) if i["move"] != "wheel" else (np.eye(3), np.zeros(3))
                out.put(p, (d + at_,), R=R, tint={m: c for m in p.mats} if i["coat"] else None)
            continue
        R, d = pose(r.info, n, act, steer)
        out.put(p, (d,), R=R, tint={m: c for m in p.mats} if i["coat"] else None)
        for (x, y, z, *rest) in i["more"]:
            if i["move"] == "blok":
                R, d = blok(r.info, rest[0], i["at"])
                out.put(p, (d,), R=R)
                continue
            out.put(p, (d + [x, y, z],), R=R, tint={m: c for m in p.mats} if i["coat"] else None)
    if who and "seat" in r.places:
        x, y, z, back, wheel, stands, side = r.places["seat"]
        q = Part()
        g = r.places.get("grasp")
        arms = None
        if g and not stands:
            a = math.radians(back)
            arms = [((g[1] - x) * math.cos(a) + (g[3] - z) * math.sin(a), s * g[4] * .85 + g[2] - y, (g[3] - z) * math.cos(a) - (g[1] - x) * math.sin(a)) for s in (-1, 1)]
        boy(q, x, y, z, back, stands, side, arms)
        if not eyes:
            out.merge(q)
        for g in r.places.get("guests", [])[:1]:
            if not eyes and who == 2:
                q = Part()
                boy(q, g[0], g[1], g[2], g[3], g[4] == "Stands", g[5])
                out.merge(q)
    return out


def card():
    """Cycles on the graphics card of the PC, when there is one."""
    pr = bpy.context.preferences.addons["cycles"].preferences
    try:
        pr.compute_device_type = "HIP"
        pr.get_devices()
        for d in pr.devices:
            d.use = d.type == "HIP" and "RX" in d.name
        return any(d.use for d in pr.devices)
    except TypeError:
        return False


def photos(rides, out, shots):
    fast = None
    obs = {}
    for id, r in rides.items():
        P = [c[0] for p in r.parts.values() for l in p.mats.values() for c in l]
        lo, hi = np.min([p.min(0) for p in P], 0), np.max([p.max(0) for p in P], 0)
        if any(i["move"] == "bellows" for i in r.info.values()):
            P = [c[0] for l in whole(r).pack().mats.values() for c in l]
            lo, hi = np.min([p.min(0) for p in P], 0), np.max([p.max(0) for p in P], 0)
        L, W, H = hi - lo
        n = sum(p.tris() for p in r.parts.values())
        print("RIDE %-14s %7d tris in %2d parts  box %.2f..%.2f  %.2f..%.2f  %.2f..%.2f" % (id, n, len(r.parts), lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]), flush=True)
        obs[id] = (r, lo, hi)
    for k, wet in ((0, False), (1, True)):
        batch = {i: v for i, v in obs.items() if (i in WATER) == wet}
        if not batch:
            continue
        if fast is None:
            for o in list(bpy.data.objects):             # the cube and the lamp that Blender starts with
                bpy.data.objects.remove(o, do_unlink=True)
            stage(0., 400., water=wet)
            bpy.context.scene.view_settings.exposure = -1.7
            fast = card()
        if wet:
            bpy.data.objects.remove(bpy.data.objects["ground"], do_unlink=True)
            to_blender(Part().box(-400, 400, -400, 400, -1.13, -.13, "wet", "#2d6f8f", 0), "ground", look.material)
        for id, (r, lo, hi) in batch.items():
            for shot in ("voor", "acht", "zij", "oog"):
                if shots and shot not in shots:
                    continue
                global STAND
                STAND = {"acht": "loop", "zij": "zwaai"}.get(shot, "recht")
                q = whole(r, 1. if shot == "acht" else 0., .45 if shot == "acht" else 0., 2 if shot == "acht" else True, shot == "oog")
                ob = to_blender(q.pack(), id + shot, look.material)
                hx = min(hi[0], max(-lo[0], .8) + .6)
                size = max(hi[0] - lo[0], (hi[1] - lo[1]) * 1.05, (max(hi[2], 1.6) - lo[2]) * 1.25)
                m = np.array([(lo[0] + hi[0]) / 2, 0, max(.30, (min(hi[2], 6.) + lo[2]) * .46)])
                far = size * 1.42 + .7
                if shot == "voor":
                    at, to, lens = m + far * np.array([.80, .62, .34]), m, 40
                elif shot == "acht":
                    at, to, lens = m + far * np.array([-.80, -.60, .42]), m, 40
                elif shot == "zij":
                    at, to, lens = m + far * np.array([.02, 1.12, .10]), m, 42
                else:
                    x, y, z, back, wheel, stands, side = r.places["seat"]
                    e = np.array([x + .06, y, z + (1.22 if stands else .72)])
                    at, to, lens = e, e + np.array([1., 0, -.34]), 17
                bpy.context.scene.cycles.device = "GPU" if fast else "CPU"
                shoot(out / ("%s-%s.png" % (id, shot)), at, to, lens, (720, 500) if fast else (450, 320), 28 if fast else 6)
                bpy.data.objects.remove(ob, do_unlink=True)


def f(v):
    s = ("%.4f" % float(v)).rstrip("0")
    return "0." if s in ("-0.", "0.") else s.replace("-0.", "-.", 1) if s.startswith("-0.") else s[1:] if s.startswith("0.") else s


def table(known, ids):
    """known: what parts.json holds. ids: in the order of the table of rides."""
    MOVE = {m: m.capitalize() for m in Ride.MOVES}
    L = ["// Written by Tools/wagens/build.py: the pieces of every ride of round six, what each turns about, and where hands and seats are.", "// ride, piece, how it moves, about (x,y,z), axis, amount, rate, phase, hangs on, coat, glass"]
    L.append("#ifdef WAGEN_PART")
    for id in ids:
        for p in known[id]["parts"]:
            L.append('WAGEN_PART("%s","%s",%s,%s, %s,%s, "%s",%s,%s)' % (id, p["name"], MOVE[p["move"]], ",".join(f(v) for v in p["at"]), ",".join(f(v) for v in p["axis"]), ",".join(f(p[k]) for k in ("amount", "rate", "phase")), p["on"], "true" if p["coat"] else "false", "true" if p["clear"] else "false"))
    L += ["#undef WAGEN_PART", "#endif", "// ride, ahead, right, up, leans back, has a wheel, stands, turned", "#ifdef WAGEN_SEAT"]
    for id in ids:
        s = known[id]["places"].get("seat")
        if s:
            L.append('WAGEN_SEAT("%s",%s,%s,%s,%s)' % (id, ",".join(f(v) for v in s[:4]), "true" if s[4] else "false", "true" if s[5] else "false", f(s[6])))
    L += ["#undef WAGEN_SEAT", "#endif", "// ride, what he holds, middle (x,y,z), half its width, how it leans (degrees), feet (ahead, out, up), elbows out", "#ifdef WAGEN_GRASP"]
    for id in ids:
        g = known[id]["places"].get("grasp")
        if g:
            L.append('WAGEN_GRASP("%s",%s,%s)' % (id, g[0], ",".join(f(v) for v in g[1:])))
    L += ["#undef WAGEN_GRASP", "#endif", "// ride, place of the second (x,y,z), leans back, how, turned", "#ifdef WAGEN_GUEST"]
    for id in ids:
        for g in known[id]["places"].get("guests", []):
            L.append('WAGEN_GUEST("%s",%s,%s,%s)' % (id, ",".join(f(v) for v in g[:4]), g[4], f(g[5])))
    L += ["#undef WAGEN_GUEST", "#endif", "// ride, place of the dog (x,y,z), turned, how", "#ifdef WAGEN_DOG"]
    for id in ids:
        g = known[id]["places"].get("dog")
        if g:
            L.append('WAGEN_DOG("%s",%s,%s)' % (id, ",".join(f(v) for v in g[:4]), g[4]))
    L += ["#undef WAGEN_DOG", "#endif", "// ride, how tall it is", "#ifdef WAGEN_SIZE"]
    for id in ids:
        L.append('WAGEN_SIZE("%s",%s)' % (id, f(known[id].get("high", 1.))))
    L += ["#undef WAGEN_SIZE", "#endif", ""]
    (ROOT_ / "Source" / "Eiland" / "IslandWagensParts.inl").write_text("\n".join(L))


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opt = lambda k: argv[argv.index(k) + 1] if k in argv else None
    rides = all_rides()
    want = opt("--ids").split(",") if opt("--ids") else list(rides)
    made, bad = {}, 0
    for id in want:
        try:
            made[id] = model(id, *rides[id])
        except Exception:
            import traceback
            print("Error in", id)
            traceback.print_exc()
            bad += 1
            continue
        for n, p in made[id].parts.items():
            for what, tris, vol, c in maker.shells(p.pack()) if maker._BOX_SIGN else []:
                print("SHELL %-14s %-10s %-8s %5d tris, volume %.4f, near %.2f %.2f %.2f" % (id, n, what, tris, vol, *c))
    if opt("--foto"):
        shell_check({i + n: p for i, r in made.items() for n, p in r.parts.items() if not r.info[n]["clear"]})
        photos(made, Path(opt("--foto")).resolve(), (opt("--shot") or "").split(",") if opt("--shot") else None)
        return
    assert not bad, "a ride failed"
    art = ROOT_ / "Art" / "Wagens"
    art.mkdir(parents=True, exist_ok=True)
    old = json.loads((art / "stats.json").read_text()) if (art / "stats.json").exists() else {}
    known = json.loads((art / "parts.json").read_text()) if (art / "parts.json").exists() else {}
    parts, origins = {}, {}
    for id, r in made.items():
        rows = []
        for n, p in r.parts.items():
            i = r.info[n]
            parts[id + n] = p
            origins[id + n] = i["at"]
            base = dict(name=n, move=i["move"], axis=i["axis"], amount=i["amount"], rate=i["rate"], phase=i["phase"], on=i["on"], coat=i["coat"], clear=i["clear"])
            if i["move"] == "wheel":
                origins[id + n] = (0., 0., 0.)
                rows += [dict(base, at=h, phase=float(k)) for k, h in enumerate(i["hubs"]) if h]
            else:
                rows.append(dict(base, at=i["at"]))
                rows += [dict(base, at=[a + b for a, b in zip(i["at"], m[:3])], phase=float(m[3]) if len(m) > 3 else i["phase"]) for m in i["more"]]
        high = max(float(c[0][:, 2].max()) for n, p in r.parts.items() if r.info[n]["move"] != "wheel" for l in p.mats.values() for c in l)
        known[id] = dict(parts=rows, places=r.places, paint=r.paint, high=round(high, 3))
    export("Wagens", parts, origins, True)
    new = json.loads((art / "stats.json").read_text())
    for id in made:
        # What this ride had before and has no more: only its own pieces, by the list that was kept of them.
        for n in known.get(id + "|was", []):
            if id + n not in parts:
                old.pop(id + n, None)
                q = art / ("SM_Wagens%s%s.fbx" % (id, n))
                if q.exists():
                    q.unlink()
        known[id + "|was"] = sorted(made[id].parts)
    (art / "stats.json").write_text(json.dumps({**old, **new}, indent=1))
    (art / "parts.json").write_text(json.dumps(known, indent=1))
    table(known, [i for i in rides if i in known])
    print("KLAAR", len(made), "rides", flush=True)


main()
