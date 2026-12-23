"""Does anybody do what no body does? Measures every movement of every figure on the skeleton itself, frame by frame, and fails on what is wrong.

    python Tools/hero/check.py [--all] [--only hero,kees,man] [--clip wave,talk]        (numpy is enough; it also runs in Blender, from build.py)

Per hand: how far the wrist is bent and the forearm wrung, how far the upper arm is turned in its shoulder, whether it is inside the trunk, the
head, a thigh or the other hand. Per leg: which way the knee points, how the foot stands on the shin, whether it hangs above the ground,
sinks into it or slides over it, and how deep he stands in his knees. For all: a jerk in the middle or where the loop closes.
And what a gesture means: who waves shows his palm to whoever he waves at.
"""
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import clips as C  # noqa: E402
import rig as R  # noqa: E402
from geo import align, unit  # noqa: E402
from rig import BI, DOWN, SIDES  # noqa: E402

FRONT = np.array([0, -1.0, 0])                 # the way a figure looks
D = math.degrees

# what a body can do, in degrees (a little wider than the books: these are children and cartoons)
LIMIT = dict(flex=76, extend=68, radial=28, ulnar=38, pronate=96, supinate=96, outward=118, inward=100, knee=48, footyaw=46, dorsi=42, plantar=72, headyaw=88, headnod=72, elbow=150)
DEEP = 0.012                                   # metres (of a child) a hand may be in the cloth of something
KNEES = 26                                     # degrees: who only stands there stands nearly straight
# clips in which nobody stands on the ground, or in which the feet move on purpose
FLY = {"air", "fall", "chute", "tread", "crawl", "dive", "drive", "steer", "ride", "pedal", "sit", "sittalk", "seatdrive", "seatride"}
STEPS = {"dance", "hop", "cheer", "kick", "jump", "land", "skid", "stretch", "wipe", "pockets"}
STAND = {"idle", "stand", "talk", "phone", "photo", "eat", "wave", "point", "hips", "clap", "whistle", "scatter"}
LOOSE = {("photo", "knees"), ("cheer", "knees"), ("pockets", "trunk"), ("pockets", "thigh")}      # he kneels a little for the picture; hands in pockets are in his trousers


def figures(only=None):
    """(name, rig, clips) of everybody whose movements are made here."""
    import hero
    import more
    import people
    import town
    want = lambda n: not only or n in only  # noqa: E731
    if want("hero"):
        yield "hero", hero.rig()[0], C.HERO + more.HERO
    for n in people.PEOPLE:
        if want(n):
            yield n, people.rig(n)[0], people.clips_of(n)
    for n in ("man", "woman", "child"):
        if want(n):
            yield n, town.rig(n)[0], more.TOWN


TOUCH = {("hips", "trunk"), ("wipe", "head"), ("whistle", "head"), ("eat", "head")}      # hands that belong on his face (the round of the head is fuller than his cheeks)


class Body:
    """The shape of the trunk and the head, to feel whether a hand is inside."""

    def __init__(self, rig):
        import wear
        self.T, self.rig = wear.Tailor(rig), rig

    def trunk(self, M, p):
        J, best = self.rig.J, 9.0
        z = [-1, J["spine"][2], J["chest"][2], self.T.zn]
        for i, b in enumerate(("pelvis", "spine", "chest")):
            m = M[BI[b]]
            q = m[:, :3].T @ (p - m[:, 3])
            if z[i] - 0.03 * self.rig.k < q[2] < z[i + 1] + 0.03 * self.rig.k and q[2] > self.T.tz[0]:
                best = min(best, float(self.T.trunk(q[None], 0.010 * self.rig.k)[0]))
        return best

    def head(self, M, p):
        m = M[BI["head"]]
        q = (m[:, :3].T @ (p - m[:, 3]) - self.rig.H0) / self.rig.head_k - np.array([0, -0.024, 0.235])
        r = np.array([0.108, 0.136, 0.139])
        n = np.linalg.norm(q / r)
        return (n - 1) * float(np.linalg.norm(q)) / max(n, 1e-6) * self.rig.head_k


def round_(a, b, axis):
    """From a to b, about an axis, in degrees (both are laid flat on it first)."""
    a, b = a - (a @ axis) * axis, b - (b @ axis) * axis
    return D(math.atan2(np.cross(a, b) @ axis, a @ b))


def capsule(p, a, b, ra, rb):
    h = float(np.clip((p - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1))
    return float(np.linalg.norm(p - a - h * (b - a))) - (ra + (rb - ra) * h)


def measure(rig, body, S, P, c):
    """One pose: the numbers. Lengths in metres of a child."""
    M = S.solve(P)
    at, G, k, o = S.at, rig, rig.reach, {}
    skin = lambda b, q: M[BI[b], :, :3] @ q + M[BI[b], :, 3]  # noqa: E731
    for e, s in SIDES:
        sh, el, wr, U = at["shoulder_" + e], at["elbow_" + e], at["wrist_" + e], at["Uh_" + e]
        ud, fd = unit(el - sh), unit(wr - el)
        d = U.T @ fd
        flex, side = D(math.asin(np.clip(s * d[0], -1, 1))), D(math.atan2(d[1], -d[2]))
        bend = D(math.acos(np.clip(ud @ fd, -1, 1)))
        o["wrist_" + e], o["side_" + e], o["bend_" + e] = flex, side, bend
        palm, fing = U @ np.array([-s, 0, 0.0]), U @ np.array([0, 0, -1.0])
        o["palm_" + e], o["fing_" + e], o["thumbdir_" + e] = palm, fing, U @ np.array([0, -1.0, 0])
        if bend > 14:
            hinge = -(ud - (ud @ fd) * fd)
            th = U @ R.rx(side) @ R.ry(-s * flex) @ np.array([0, -1.0, 0])
            o["twist_" + e] = s * round_(hinge, th, fd)
            Rc = at["Rc"]
            q = Rc.T @ ud
            if q[2] < 0.35:                                              # with the arm up every turn is possible
                o["turn_" + e] = -s * round_(Rc @ align(DOWN, q) @ FRONT, fd - (fd @ ud) * ud, ud)
        kn, tip = skin("hand_" + e, G.J["knuckle_" + e]), skin("mi2_" + e, G.J["mid_" + e])
        o["at_" + e], o["tip_" + e], o["wr_" + e], o["el_" + e] = 0.4 * wr + 0.6 * kn, tip, wr, el
        hr = G.r["hand"]
        pts = [(0.5 * (wr + kn), 0.013 * hr), (kn, 0.010 * hr), (tip, 0.007 * hr)]
        o["trunk_" + e] = max(r - body.trunk(M, p) for p, r in pts) / k
        o["head_" + e] = max(r - body.head(M, p) for p, r in pts) / k
        o["thigh_" + e] = max(r - capsule(p, at["hip_" + f], at["knee_" + f], G.r["thigh"], G.r["knee"]) for p, r in pts for f in "lr") / k
        o["elbowin_" + e] = (0.020 * G.k - body.trunk(M, el)) / k
        # the legs
        hp, kn_, an, Rf = at["hip_" + e], at["knee_" + e], at["ankle_" + e], at["Rfoot_" + e]
        td, sd = unit(kn_ - hp), unit(an - kn_)
        kb = D(math.acos(np.clip(td @ sd, -1, 1)))
        o["kneebend_" + e] = kb
        ahead = kn_ - (hp + (an - hp) * float((kn_ - hp) @ (an - hp)) / max(float((an - hp) @ (an - hp)), 1e-9))
        ff = Rf @ FRONT
        if kb > 14:
            o["knee_" + e] = s * round_(at["Rp"] @ align(DOWN, at["Rp"].T @ td) @ FRONT, unit(ahead), td)
            o["footyaw_" + e] = round_(unit(ahead), ff, sd)
        o["ankle_" + e] = D(math.asin(np.clip(ff @ sd, -1, 1)))          # plus: the toes point down
        o["sole_" + e] = np.stack([skin("foot_" + e, G.J["heel_" + e]), skin("foot_" + e, G.J["ball_" + e] * [1, 1, 0]), skin("toe_" + e, G.J["tip_" + e])])
    Q = at["Rc"].T @ at["Rh"]
    f = Q @ FRONT
    o["headyaw"], o["headnod"] = D(math.atan2(f[0], -f[1])), D(math.asin(np.clip(-f[2], -1, 1)))
    o["hands"] = float(np.linalg.norm(o["at_l"] - o["at_r"])) / k
    o["hd"], o["pelvis"] = at["head"].copy(), at["pelvis"].copy()
    return o


def curve(X, loop):
    """Second differences (m/s2) at every frame; for a loop round the corner as well."""
    n = len(X)
    if loop:
        return np.linalg.norm(np.roll(X, -1, 0) - 2 * X + np.roll(X, 1, 0), axis=-1) * C.FPS ** 2
    a = np.zeros(n)
    a[1:-1] = np.linalg.norm(X[2:] - 2 * X[1:-1] + X[:-2], axis=-1) * C.FPS ** 2
    return a


def look(name, rig, table, clips=None):
    """All faults of one figure: [(clip, what, how much, limit, frame)] and per clip a line of numbers."""
    S, body, bad, lines = R.Solver(rig), Body(rig), [], []
    k = rig.reach
    for clip, make in table:
        if clips and clip not in clips:
            continue
        c = make(rig)
        n, loop = c["n"], c["loop"]
        S.over = 0.0
        O = [measure(rig, body, S, c["fn"](t), c) for t in range(n)]
        get = lambda q: np.array([o.get(q, np.nan) for o in O], float)  # noqa: E731

        def most(what, a, limit, unit_="deg"):
            a = np.where(np.isnan(a), -1e9, a)
            f = int(np.argmax(a))
            if a[f] > limit and (clip, what.split(" ")[0]) not in LOOSE:
                bad.append((clip, what, float(a[f]), limit, f, unit_))
        num = {}
        for e, s in SIDES:
            w, z = get("wrist_" + e), get("side_" + e)
            most("flex " + e, w, LIMIT["flex"]), most("extend " + e, -w, LIMIT["extend"])
            most("radial " + e, z, LIMIT["radial"]), most("ulnar " + e, -z, LIMIT["ulnar"])
            t = get("twist_" + e)
            most("pronate " + e, t, LIMIT["pronate"]), most("supinate " + e, -t, LIMIT["supinate"])
            t = get("turn_" + e)
            most("outward " + e, t, LIMIT["outward"]), most("inward " + e, -t, LIMIT["inward"])
            most("elbow " + e, get("bend_" + e), LIMIT["elbow"])
            for w_ in ("trunk", "head"):
                most(f"{w_} {e}", get(f"{w_}_{e}") * 100, 3.6 if (clip, w_) in TOUCH or (name in ("pim", "rikkie") and (clip, w_) == ("idle", "trunk")) else DEEP * 100, "cm")
            most("thigh " + e, get("thigh_" + e) * 100, DEEP * 100 + 2.5, "cm")           # (the round of the leg is wider than his trousers: a hand that lies on them is 3 cm and more inside)
            most("elbowin " + e, get("elbowin_" + e) * 100, 3.0, "cm")
            most("knee " + e, np.abs(get("knee_" + e)), LIMIT["knee"]), most("footyaw " + e, np.abs(get("footyaw_" + e)), LIMIT["footyaw"])
            most("dorsi " + e, -get("ankle_" + e), LIMIT["dorsi"]), most("plantar " + e, get("ankle_" + e), LIMIT["plantar"])
        most("headyaw", np.abs(get("headyaw")), LIMIT["headyaw"]), most("headnod", np.abs(get("headnod")), LIMIT["headnod"])
        most("hands", (0.030 - get("hands")) * 100, 0.0, "cm")
        num["knees"] = float(np.median([max(o["kneebend_l"], o["kneebend_r"]) for o in O]))
        if clip in STAND and num["knees"] > KNEES and (clip, "knees") not in LOOSE:
            bad.append((clip, "knees", num["knees"], KNEES, 0, "deg"))
        # ---- the feet on the ground, which runs under him at the speed of the clip
        if clip not in FLY:
            go = np.array([0, c.get("speed", 0.0) / C.FPS, 0])
            low = np.array([[o["sole_" + e][:, 2].min() for e in "lr"] for o in O])
            aloft = np.zeros(n, bool)
            if "air_frames" in c:                                    # (first and last frame off the ground, in every jump)
                a, b = c["air_frames"]
                m = c.get("beat", n // 2)
                aloft = np.array([a <= t % m <= b for t in range(n)])
            if clip in ("run", "sprint", "jog", "hop", "jump", "kick"):
                aloft = low.min(1) > 0.004 * k if clip != "kick" else aloft
                if clip == "jump":                                      # his pivot goes up with him from here on
                    aloft[7:] = True
            most("floats", np.where(aloft, 0, low.min(1)) * 100, 1.0 * k, "cm"), most("sinks", np.where(aloft, 0, -low.min(1)) * 100, 0.9 * k, "cm")
            # how far a foot slips in all from where it is put down to where it is lifted
            slip = (0.0, 0)
            for e in "lr":
                m, sofar = n if loop else n - 1, 0.0
                for t in range(2 * m if loop else m):                     # (twice round a loop: the step over the seam counts too)
                    a, b = O[t % n]["sole_" + e], O[(t + 1) % n]["sole_" + e]
                    j = [q for q in range(3) if a[q, 2] < 0.005 * k and b[q, 2] < 0.005 * k]
                    sofar = sofar + min(float(np.linalg.norm((b[q] - a[q] - go)[:2])) for q in j) if j else 0.0
                    slip = max(slip, (sofar, t % n)) if not (loop and t >= n and clip in STAND) else slip
            num["slip"] = slip[0] / k * 100
            if clip not in STEPS and num["slip"] > 1.6:
                bad.append((clip, "slips", num["slip"], 1.6, slip[1], "cm in one step"))
        # ---- jerks
        worst = (0, "", 0)
        for w_ in ("at_l", "at_r", "el_l", "el_r", "hd", "pelvis", "tip_l", "tip_r"):
            X = np.stack([o[w_] for o in O]) / k
            a = curve(X, loop)
            if n < 8:
                continue
            ends = [0, n - 1] if loop else []
            rest = np.delete(a, ends) if loop else a
            calm = float(np.percentile(rest, 90)) + 4.0
            f = int(np.argmax(a))
            # a jerk: one frame that stands out against the frames round it
            near = np.sort(a[[(f + q) % n for q in range(-4, 5) if q and (loop or 0 <= f + q < n)]])
            ratio = a[f] / (float(np.median(near)) + 5.0)
            if a[f] > 30 and ratio > (3.6 if clip == "wipe" else 2.6) and ratio > worst[0]:        # (wipe: he shakes the water off himself)
                worst = (ratio, w_, f, a[f])
            if loop and max(a[0], a[-1]) > 3.0 * calm:
                bad.append((clip, "seam " + w_, float(max(a[0], a[-1])), 3.0 * calm, 0, "m/s2"))
        if worst[0]:
            bad.append((clip, "jerk " + worst[1], float(worst[3]), 30.0, worst[2], f"m/s2, {worst[0]:.1f} times its neighbours"))
        for what, a, limit in MEANS.get(clip, lambda O: [])(O):
            a = np.asarray(a, float)
            f = int(np.argmin(a))
            if a[f] < limit:
                bad.append((clip, what, float(a[f]), limit, f, "(1 = exactly, 0 = sideways, -1 = the wrong way)"))
        if S.over / k > (0.028 if clip in ("run", "sprint", "jog") else 0.012) and clip not in ("fall",):      # (who runs pushes off with a leg that is stretched)
            bad.append((clip, "short", S.over / k * 100, 1.2, 0, "cm that a hand or foot does not get where it is asked"))
        lines.append((clip, n, num))
    return bad, lines


# ---------------------------------------------------------------- what a gesture means
UP = np.array([0, 0, 1.0])


def _dot(O, what, v):
    return [o[what] @ v for o in O]


def _facing(O):
    """The palms against each other."""
    out = []
    for o in O:
        d = unit(o["at_r"] - o["at_l"])
        out.append(min(o["palm_l"] @ d, -(o["palm_r"] @ d)))
    return out


def _wheel(O):
    """Both hands lie on the wheel: the palms look at it, and not at the ceiling or the driver."""
    return [min(o["palm_l"] @ unit(np.array([-0.35, -0.75, -0.55])), o["palm_r"] @ unit(np.array([0.35, -0.75, -0.55]))) for o in O]


MEANS = {
    "wave": lambda O: [("palm to who he waves at", _dot(O, "palm_r", FRONT), 0.62), ("fingers up", _dot(O, "fing_r", UP), 0.60)],
    "clap": lambda O: [("palms together", _facing(O), 0.80)],
    "swing": lambda O: [("palms against the swing", np.minimum(_dot(O, "palm_l", FRONT), _dot(O, "palm_r", FRONT)), 0.60)],
    "tread": lambda O: [("palms down in the water", np.minimum(_dot(O, "palm_l", -UP), _dot(O, "palm_r", -UP)), 0.45)],
    "balance": lambda O: [("palms down", np.minimum(_dot(O, "palm_l", -UP), _dot(O, "palm_r", -UP)), 0.40)],
    "skate": lambda O: [("palms down", np.minimum(_dot(O, "palm_l", -UP), _dot(O, "palm_r", -UP)), 0.40)],
    "push": lambda O: [("palms on the bar", np.minimum(_dot(O, "palm_l", unit(FRONT - UP)), _dot(O, "palm_r", unit(FRONT - UP))), 0.45)],
    "pedal": lambda O: [("palms on the bars", np.minimum(_dot(O, "palm_l", unit(FRONT - UP)), _dot(O, "palm_r", unit(FRONT - UP))), 0.45)],
    "drive": lambda O: [("palms on the wheel", _wheel(O), 0.45)],
    "steer": lambda O: [("palms on the wheel", _wheel(O), 0.25)],
    "point": lambda O: [("not with the palm up", [-(o["palm_r"] @ UP) if o["fing_r"] @ FRONT > 0.8 else 1.0 for o in O], -0.35)],
}


def _one(job):
    name, clips = job
    for n, rig, table in figures([name]):
        return (n, *look(n, rig, table, clips))


def main(out=None, root=None):
    av = sys.argv[1:] if "--" not in sys.argv else sys.argv[sys.argv.index("--") + 1:]
    arg = lambda k: av[av.index(k) + 1].split(",") if k in av else None  # noqa: E731
    total = count = 0
    if __name__ == "__main__":                                       # every figure by itself, a few side by side
        import multiprocessing as mp
        import people
        names = arg("--only") or ["hero", *people.PEOPLE, "man", "woman", "child"]
        with mp.Pool(min(len(names), 6)) as pool:
            done = pool.map(_one, [(n, arg("--clip")) for n in names], chunksize=1)
    else:
        done = [(name, *look(name, rig, table)) for name, rig, table in figures()]
    for name, bad, lines in done:
        count += len(lines)
        total += len(bad)
        if "--all" in av:
            for clip, n, num in lines:
                print(f"     {name:7s} {clip:9s} {n:4d} frames, " + ", ".join(f"{a} {b:.2f}" for a, b in num.items()))
        for clip, what, much, limit, f, unit_ in bad:
            print(f"BAD  {name:7s} {clip:9s} {what:26s} {much:7.2f} (limit {limit:.2f}) {unit_} at frame {f}")
    print(f"HERO CHECK {'PASS' if not total else 'FAIL'}: {count} movements, {total} faults", flush=True)
    if total and out is not None:
        raise RuntimeError("somebody does what no body does: see the lines above")
    return total


if __name__ == "__main__":
    sys.exit(1 if main() else 0)
