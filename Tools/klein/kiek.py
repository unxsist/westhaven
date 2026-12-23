"""Proof pictures of my own things:  blender -b -t 3 -P Tools/klein/kiek.py -- <out.jpg> <flessen|dieren|lus|poort|lichter|...>"""
import sys, math
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "house"))
import spul, fbx, baanspul
argv = sys.argv[sys.argv.index("--") + 1:]; A = spul.AUTO; P = []; what = argv[1]; M = {}
def m(n):
    if n not in M: M[n] = spul.OUT[n](); M[n].name = "Klein" + n
    return M[n]
def auto(n, x, y, z, yaw, wie=None):
    c, s = math.cos(yaw), math.sin(yaw); at = lambda a, b, h: (c * a - s * b + x, s * a + c * b + y, h + z); P.append((m("Auto" + n), at(0, 0, 0), yaw, 1.)); P.append((m("Sleutel"), at(-.136, 0, .066), yaw, 1.))
    for q in (A["as_voor"], A["as_achter"]):
        for t in (-1, 1): P.append((m("Wiel"), at(q, t * A["spoor"], A["wiel"]), yaw + (0 if t > 0 else math.pi), 1.))
    if wie: P.append((m(wie), at(-.014, 0, .050), yaw, 1.))
if what == "flessen":
    for i, n in enumerate(("FlesBlauw", "FlesGroen", "FlesRood")): P.append((m(n), (.36, -.30 + .20 * i, 0.), math.pi - .35, 1.))
    auto("Rood", -.02, -.02, 0, 2.5); fbx.proof(P, argv[0], (-.62, .12, .34), (.10, 0., .07), 42.)
if what == "dieren":
    def kever(n, x, y, yaw, open_=0.):
        c, s = math.cos(yaw), math.sin(yaw); P.append((m(n), (x, y, 0), yaw, 1.))
        for i, a in enumerate((.036, 0., -.036)):
            for t in (-1, 1): P.append((m("Poot"), (x + c * a - s * t * .026, y + s * a + c * t * .026, .033), yaw + (0 if t > 0 else math.pi) + (.35 - .35 * i) * t, 1.))
        if n == "Lieveheer":
            for t, d in ((-1, "DekL"), (1, "DekR")): P.append((m(d), (x + c * .048, y + s * .048, .036), yaw + t * open_, 1.))
            if open_:
                for t, d in ((-1, "VleugelL"), (1, "VleugelR")): P.append((m(d), (x + c * .012 - s * t * .012, y + s * .012 + c * t * .012, .062), yaw, 1.))
    kever("Lieveheer", 0, -.13, 2.9); kever("Neushoorn", .02, .10, 2.7); kever("Lieveheer", .30, -.03, 2.6, .75); fbx.proof(P, argv[0], (-.42, -.03, .20), (.06, 0., .045), 42.)
if what in ("lus", "poort", "rij"):
    import numpy as np, baan
    if "leeg" in argv: baan.ask = lambda pts: np.array([[5. if p[2] > 4.9 and p[0] > -2.4 else 0., 99., 1.] for p in pts])
    for n in ("Slaapkamer", "Terug", "Lus"): P.append((m("Baan" + n), (0, 0, 0), 0, 1.))
    x, y, z, yaw = baanspul.poort_plek(); P.append((m("Poort"), (x, y, z), yaw, 1.)); b = baanspul.course(); s = b["start"]
    for n, j, w, wie in (("Rood", 0, -.05, None), ("Blauw", 0, .075, "Beer"), ("Geel", -7, -.05, "Eend"), ("Groen", -7, .075, "Robot")):
        q = (s + j) % b["n"]; X = b["x"][q] + b["right"][q] * w; auto(n, float(X[0]), float(X[1]), float(X[2]), math.atan2(b["t"][q][1], b["t"][q][0]), wie)
    if what == "poort": fbx.proof(P, argv[0], (10.75, 11.30, 5.36), (8.4, 11.42, 5.12), 26., ground=5.)
    elif what == "rij": fbx.proof(P, argv[0], (9.05, 11.05, 5.17), (9.9, 11.5, 5.06), 34., ground=5.)
    else: fbx.proof(P, argv[0], (9.5, 9.0, 6.0), (6.9, 11.3, 5.6), 24., ground=5.)
if what in ("huis", "boot", "pan", "hoed"):
    import huisspul as H
    if what == "boot": P += [(m("Notendop"), (0, 0, 0), 2.5, 1.), (m("Knoop"), (.10, -.17, .02), 2.7, 1.), (m("Jojo"), (.02, .19, .075), 2.3, 1.)]; auto("Goud", .34, .02, -.05, 2.6); fbx.proof(P, argv[0], (-.50, -.10, .26), (.10, 0., .04), 42., ground=-.05)
    if what == "pan": P.append((m("Pan"), (0, 0, 0), 0, 1.)); fbx.proof(P, argv[0], (.6, -14.2, 1.45), (1.35, -15.5, .75), 45., ground=0.)
    if what == "hoed": P.append((m("Strohoed"), (0, 0, 0), 0, 1.)); fbx.proof(P, argv[0], (H.HOED[0] - .75, H.HOED[1] - .45, .28), (*H.HOED[:2], .02), 40., ground=-.1)
if what in ("dorp", "slak", "muis"):
    import tuin as T
    if what == "muis":
        def staat(x, y, yaw, op):
            P.append((m("Muisje"), (x, y, 0), yaw, 1.))
            for dx in (.012, -.018):
                for s in (-1, 1): c, d = math.cos(yaw), math.sin(yaw); P.append((m("MuisPoot"), (x + dx * c - s * .011 * d, y + dx * d + s * .011 * c, .0130), yaw, 1.))
        staat(0, 0, 2.5, 0); staat(.03, .11, 3.6, 0); P.append((m("Paddo"), (.16, -.07, 0), 0, (.07, .07, .11))); P.append((m("Knoop"), (-.03, -.07, .001), 1., 1.)); fbx.proof(P, argv[0], (-.20, -.05, .085), (0, .03, .028), 55., ground=0.)
    if what == "slak": P += [(m("Slak"), (0, 0, 0), 2.6, 1.), (m("Dauw"), (-.10, -.22, .08), 0, 1.), (m("Halm"), (-.10, -.22, .061), 1., 1.), (m("Mier"), (-.24, .10, 0), 2.2, 1.), (m("Mier"), (-.20, .06, 0), 2.4, 1.), (m("Pluis"), (.22, -.30, 0), 0, 1.), (m("Pluisbol"), (.22, -.30, .368), 0, 1.)]; fbx.proof(P, argv[0], (-.62, .12, .26), (.05, -.04, .13), 48.)
    elif what == "dorp":
        P.append((m("Paddohuis"), (0, 0, 0), 0, 1.)); C = [m("Paddo"), m("PaddoGeel")]
        P += [(C[q], (x, y, 0), x * 7, (r, r, h)) for x, y, h, r, q in T.PADDOS if abs(x) < 1.8 and abs(y) < 1.9]; P += [(m("Pluis"), (x, y, 0), x, 1.) for x, y in T.PLUIZEN[:4]] + [(m("Pluisbol"), (x, y, .368), x, 1.) for x, y in T.PLUIZEN[:4]]; fbx.proof(P, argv[0], (1.55, .55, .42), (0., .05, .28), 46.)
