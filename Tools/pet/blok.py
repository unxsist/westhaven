"""His dog out of blocks, for the island of blocks: the same six coats on the same bones (IslandPaws.cpp), in lumps. The dog of dog.py asks itself what colour it is there; here
every little square asks it once.

    blender -b --factory-startup --python Tools/pet/blok.py -- [--only golden] [--look] [--out Art/Pet]        writes pet_blok_<breed>_*; Tools/ImportPet.py takes them along"""
import json
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE]
import dog  # noqa: E402  (puts Tools/hero on the path)

HERO = os.path.join(os.path.dirname(HERE), "hero")
import importlib.util  # noqa: E402

_s = importlib.util.spec_from_file_location("heroblok", os.path.join(HERO, "blok.py"))
hb = importlib.util.module_from_spec(_s)
_s.loader.exec_module(hb)
from geo import align, rx, ry, rz, unit  # noqa: E402

Verf, VOOR, BOVEN = hb.Verf, hb.VOOR, hb.BOVEN
J = dog.J


def maak(ras, OUT):
    import asset
    import studio
    studio.reset()
    asset.unwrap = hb.uitslaan
    C, R_ = dog.skeleton(), dog.BREEDS[ras]
    A = asset.Asset("pet_blok_" + ras, C, 512)
    B = hb.Blokker(A, C)
    B.BI, B.NB = C.i, len(C.names)
    vacht = Verf(None, ruis=.10, rand=.06, rough=.86, vacht=dog.coat(ras))
    vol = .5 + .5 * min(1, R_["fur"])                        # how thick its coat is

    def d(x0, x1, y0, y1, z0, z1, bot, verf=vacht, **k):
        a, b = np.array([x0, y0, z0], float), np.array([x1, y1, z1], float)
        return B.doos((a + b) / 2, b - a, bot, verf, **k)

    def staaf(a, b, dik, bot, verf=vacht, uit=.0, **k):
        """A block along a bone."""
        a, b = np.asarray(a, float), np.asarray(b, float)
        w = dik if isinstance(dik, tuple) else (dik, dik)
        return B.doos((a + b) / 2, (*w, np.linalg.norm(b - a) + uit), bot, verf, R=align((0, 0, 1.), unit(b - a)), **k)
    g = .014 * vol
    d(-.092 - g, .092 + g, .120, .300, .350, .545, "hips", rand=.016)
    d(-.086 - g, .086 + g, -.010, .140, .355, .540, "loin", rand=.016)
    d(-.104 - g, .104 + g, -.215, .010, .325, .560, "chest", rand=.020)
    if R_["fur"] > .4:
        d(-.076, .076, -.250, -.190, .335, .520, "chest", rand=.018)
    staaf((0, -.170, .500), (0, -.262, .610), (.140 + g, .150 + g), "neck", rand=.016)
    staaf((0, -.225, .575), (0, -.310, .660), (.128 + g, .130 + g), "nape", rand=.014)
    # Its collar, in the colour he chose, with a little plate.
    R = align((0, 0, 1.), unit((0, -.62, .74)))
    B.doos((0, -.222, .560), (.166 + g, .176 + g, .034), "neck", Verf("A", ruis=.03), R=R, rand=.008)
    B.doos(np.array([0, -.222, .560]) + R @ np.array([0, -.092 - g / 2, -.022]), (.034, .012, .034), "neck", Verf(None, (.98, .80, .26), .03, rough=.3, metal=.7), R=R, rand=.004)
    # The head: a block with a snout before it, a jaw that opens, a tongue.
    d(-.098, .098, -.424, -.262, .640, .806, "head", rand=.020)
    d(-.056, .056, -.546, -.408, .664, .728, "head", rand=.014)
    d(-.050, .050, -.530, -.400, .632, .666, "jaw", rand=.010)
    d(-.046, .046, -.520, -.405, .660, .668, "head", Verf(None, (.30, .07, .08), .0, rand=0.), rand=.002)
    d(-.028, .028, -.538, -.420, .655, .668, "tongue", Verf(None, (.93, .45, .48), .04, rand=0.), rand=.004)
    d(-.028, .028, -.562, -.536, .702, .738, "head", Verf(None, (.06, .055, .06), .03, rough=.25), rand=.007)
    for e, s in dog.SIDES:
        oog = Verf(None, tuple(.35 * c + .02 for c in R_["eye"]) if R_["eye"][2] < .3 else R_["eye"], .0, rand=0., rough=.12)
        x = s * .054
        B.doos((x, -.4255, .744), (.036, .008, .042), "head", Verf(None, (.05, .045, .05), .0, rand=0., rough=.12), rand=.003)
        B.doos((x, -.4275, .741), (.026, .008, .028), "head", oog, rand=.002)
        B.doos((x + .007, -.4300, .753), (.011, .007, .011), "head", Verf(None, (1, 1, 1), .0, rand=0., rough=.1), rand=.001)
        # Ears: hanging, upright, or upright with the tip folded over.
        E, T = J["ear_" + e], J["tip_" + e]
        if R_["ear"] == "flop":
            B.doos(E + [s * .040, .010, .030], (.036, .086, .070), "ear_" + e, vacht, R=ry(-s * 14), rand=.010)
            B.doos(T + [s * .022, .008, -.040], (.032, .092, .100), "tip_" + e, vacht, R=ry(-s * 6), rand=.012)
        else:
            B.doos(E + [s * .012, .016, .085], (.064, .044, .066), "ear_" + e, vacht, rand=.010)
            B.doos(E + [s * .012, -.008, .082], (.032, .010, .044), "ear_" + e, Verf(None, (.90, .62, .58), .04, rand=0.), rand=.003)
            if R_["ear"] == "prick":
                B.doos(E + [s * .012, .018, .140], (.040, .034, .050), "ear_" + e, vacht, rand=.009)
            else:
                B.doos(E + [s * .014, -.012, .122], (.054, .070, .030), "ear_" + e, vacht, R=rx(20), rand=.009)
        # Its legs: a thick upper piece, a straight lower one, and a paw with toes.
        p = lambda n, e=e: J[n + "_" + e]  # noqa: E731
        staaf(p("blade") + [s * .006, .010, -.010], p("arm") + [s * .004, .012, .000], (.074, .100), "blade_" + e, rand=.012)
        staaf(p("arm") + [0, 0, .014], p("fore"), (.066, .078), "arm_" + e, uit=.03, rand=.011)
        staaf(p("fore"), p("hand"), .060, "fore_" + e, uit=.034, rand=.010)
        x, y = p("hand")[0], p("hand")[1]
        tenen = vacht.met((lambda k, i, j, n, m: (k == VOOR) & (j == 0) & (i % 2 == 1), (.10, .09, .09), None))
        d(x - .037, x + .037, y - .070, y + .034, .000, .072, "hand_" + e, tenen, rand=.012)
        staaf(p("thigh") + [s * .010, .000, .020], p("shin") + [s * .002, .010, .010], (.084, .130), "thigh_" + e, uit=.02, rand=.014)
        staaf(p("shin"), p("hock"), (.062, .068), "shin_" + e, uit=.024, rand=.010)
        staaf(p("hock"), p("toes"), .054, "hock_" + e, uit=.030, rand=.009)
        x, y = p("toes")[0], p("toes")[1]
        d(x - .036, x + .036, y - .074, y + .030, .000, .058, "toes_" + e, tenen, rand=.012)
    # The tail: five lumps, fuller towards the end when its coat is long.
    S = [J[f"tail{k}"] for k in range(1, 6)] + [np.array([0, .520, .715])]
    for k in range(5):
        dik = .046 + .050 * min(1.1, R_["plume"]) * (.45, .75, 1., 1., .72)[k]
        staaf(S[k], S[k + 1], dik, f"tail{k + 1}", uit=.020, rand=.012)
    A.build(margin=.006)
    A.write(OUT, (), dict(kind="dog", tints=[(.85, .12, .10)]))
    # The row ImportPet.py reads.
    p = os.path.join(OUT, f"pet_blok_{ras}.json")
    r = json.load(open(p))
    json.dump(dict(id="pet_blok_" + ras, tris=r["tris"], fur=0, strands=0, size=512, lods=[], low=r["rest"]["min"] if "min" in r.get("rest", {}) else [0, 0, 0], high=r["rest"].get("max", [0, 0, 0]), kind="dog", tints=r["tints"]), open(p, "w"))


if __name__ == "__main__":
    av = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    OUT = os.path.abspath(av[av.index("--out") + 1] if "--out" in av else os.path.join(ROOT, "Art", "Pet"))
    os.makedirs(OUT, exist_ok=True)
    rassen = av[av.index("--only") + 1].split(",") if "--only" in av else list(dog.BREEDS)
    for n in rassen:
        maak(n, OUT)
    if "--look" in av:
        import proof
        import rig
        import studio
        studio.reset()
        proof._parts.clear()
        M = dog.rest()
        for k, n in enumerate(rassen):
            z = np.load(os.path.join(OUT, "work", f"pet_blok_{n}_mesh.npz"))
            V = rig.skin(z["V"], z["W"], M)
            V = V[0] if V.ndim == 3 else V
            V = V @ rz(-28).T + [(k - (len(rassen) - 1) / 2) * 1.02, 0, 0]
            ob = studio.mesh("a%d" % k, V, z["tri"], uv=z["UV"].reshape(-1, 2), mats=[proof.material(OUT, "pet_blok_" + n, [(.85, .12, .10)] * 4)])
            Nn = z["N"] @ rz(-28).T
            ob.data.normals_split_custom_set_from_vertices([tuple(x) for x in Nn.tolist()])
        studio.shoot(os.path.join(OUT, "work", "blok.png"), (0, 0, .40), 3.4 + 2.0 * len(rassen), az=-8, el=10, lens=95, res=(1500, 420), samples=24)
    print("PET BLOK READY", flush=True)
