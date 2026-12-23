# The views of foto.py.
def zet_oog(p, s, open_, naar=None):
    import draak
    o = draak.oogplaats(s)
    e = draak.oog(); l = draak.lid()
    a = draak.H0 + draak.OOG[0] / draak.R0                                   # her own axes there: forwards is towards smaller u
    voor, uitz = np.array([math.sin(a), -math.cos(a), 0]), np.array([math.cos(a), math.sin(a), 0]) * s
    kijkt = unit(voor * .90 + uitz * .42 + np.array([0, 0, .05]))
    zij = unit(np.cross([0, 0, 1.], kijkt)); R = np.stack([kijkt, zij, np.cross(kijkt, zij)], 1)
    p.put(e, [o], R=R)
    p.put(l, [o], R=R @ roty(-open_ * 1.35))
def beeld_kop():
    import draak
    parts = dict(kop=draak.kop(), kam=draak.kam(), muts=draak.muts(), grond=vlak(14.))
    if not basis.KLAD or "lijf" in los: parts["lijf"] = draak.lijf()
    zet_oog(parts["kop"], 1, .75); zet_oog(parts["kop"], -1, 0.)
    schrijf(parts, fbx=False)
    q = lambda u, w, z: draak.buig(np.array([[u, w, z]], float))[0]
    zon((-.30, .75, -.75), 2.8); licht(q(-8, -14, 12), 5000, (1, .5, .2), 8)
    schiet("kop-voor", q(-15, 3, 5.5), q(8, 0, 3.4), 46)
    schiet("kop-schuin", q(-9, 13, 6.5), q(8, 0, 3.4), 50)
    schiet("kop-zij", q(6, 20, 6.), q(9, 0, 3.6), 50); schiet("kop-stap", q(-6, -9, 1.7), q(7, 0, 4.4), 62)
def beeld_lijf():
    import draak
    parts = dict(kop=draak.kop(), kam=draak.kam(), lijf=draak.lijf(), grond=vlak(14.))
    zet_oog(parts["kop"], 1, .75); zet_oog(parts["kop"], -1, 0.)
    schrijf(parts, fbx=False); zon((.4, .5, -.8), 2.6); licht((0, 0, 30), 60000, (1, .55, .25), 40)
    schiet("lijf-hoog", (20, 60, 70), (18, -40, 14), 62)
    schiet("lijf-zij", (6, -2, 20), (44, -40, 17), 62)
def beeld_spul():
    import spul
    parts = dict(grond=vlak(0., 60., (.25, .22, .2)))
    for i, (n, f) in enumerate(spul.maak().items()):
        q = Part(); k = f(); at = {"Kar": (0, -1.2), "KarKop": (0, 1.2), "Vonk0": (2.6, -.6), "Vonk1": (2.9, .1), "Vonk2": (2.6, .8), "KristalGroot": (-4, 5), "KristalKlein": (-2, 4), "Schijf": (-6, -5), "Fakkel": (3, 3), "Pijl": (0, 4)}[n]
        q.put(k, [(*at, 1.3 if n in ("Schijf", "Fakkel") else 0)]); parts[n] = q
    schrijf(parts, fbx=False); zon((-.5, .45, -.7), 3.)
    schiet("spul-karren", (5.5, 3.4, 2.6), (0, .3, .6), 45); schiet("spul-vonken", (4.6, .3, .75), (2.6, .1, .25), 36); schiet("spul-alles", (9, 6, 8), (-2, 0, 0), 60); schiet("spul-kop", (4.4, 1.5, 1.4), (1., 1.2, .8), 40)
def beeld_poort():
    import poort
    parts = dict(grond=vlak(-.05, 60., (.76, .68, .52)), poort=poort.poort(), boven=poort.boventanden(), onder=poort.ondertanden()); q = Part(); q.put(parts["boven"], [(0, 0, 3.6 if "open" in los else 0)]); parts["boven"] = q
    q = Part(); q.put(parts["onder"], [(0, 0, -3.0 if "open" in los else 0)]); parts["onder"] = q
    schrijf(parts, fbx=False); zon((-.6, .35, -.65), 3.)
    schiet("poort-ver", (62, 14, 9), (4, 0, 10), 40); schiet("poort-kind", (27, -3, 2.2), (8, 0, 9), 62); schiet("poort-zij", (22, 30, 12), (2, 0, 9), 55); schiet("poort-binnen", (-9, 0, 3), (12, 0, 5), 70)
def beeld_hal():
    # The whole hall: from the ring near the tunnel, from the train as it comes in, from the dragon's side, from above.
    import hal, spoor, spul
    parts = {n: f() for n, f in hal.maak().items() if n not in ("HalKegel", "HalGordijn", "HalPijp")}
    if "spoor" in los: parts.update({n: f() for n, f in spoor.maak().items() if n in ("Spoor3", "Spoor4", "Spoor5", "Spoor6")})
    if "draak" in los:
        import draak; parts.update(kop=draak.kop(), kam=draak.kam(), lijf=draak.lijf()); zet_oog(parts["kop"], 1, .75); zet_oog(parts["kop"], -1, 0.)
    schrijf(parts, fbx=False); regels.append("sky .35") if "snel" in los else None; zon((.1, .1, -1), 0.)
    licht((0, 0, 60), 34000, (1, .62, .34)); licht((30, -30, 18), 5000, (1, .5, .2)); licht((-34, 26, 18), 5000, (1, .5, .2)); licht((28, 30, 18), 4000, (1, .5, .2)); licht((0, 0, 118), 9000, (.7, .85, 1.))
    q = lambda r, g, z: tuple(pool(r, g, z))
    schiet("hal-in", q(76, 224, 16.6), (6, 0, 26), 78); schiet("hal-trein", q(72, 197, 61.), (20, -10, 20), 78); schiet("hal-draak", q(68, 320, 20), q(60, 262, 18), 70); schiet("hal-midden", (2, 0, 16.6), q(80, 20, 40), 80)
def beeld_kegel():
    import hal
    schrijf(dict(kegel=hal.kegel(), grond=vlak(242.3, 60., (.30, .06, .01))), fbx=False); regels.append("sky .4") if "snel" in los else None; zon((-.5, .35, -.75), 3.)
    schiet("kegel-ver", (52, -30, 262), (0, 0, 246), 50); schiet("kegel-na", (24, 14, 250), (4, 0, 247.5), 60)
def beeld_klein():
    import spul as m, lucht as l
    d = m.maak(); P = dict(grond=vlak(0., 60., (.30, .26, .20))); q = P.setdefault("alles", Part()); q.put(d["Poot"](), [(0, 0, 0)]); q.put(d["Paddo"](), [(0, 3.2, 0)]); q.put(l.maak()["GansLijf"](), [(3, 3, .6)]); q.put(d["Bril"](), [(3.665, 3, .6 + .115)])
    schrijf(P, fbx=False); zon((-.5, .35, -.75), 3.)
    schiet("klein-poot", (2.4, -2.6, 2.4), (0, 0, 0), 50); schiet("klein-paddo", (1.3, 4.4, .9), (0, 3.2, .25), 45); schiet("klein-bril", (4.5, 3.8, 1.0), (3.45, 3, .68), 32); schiet("klein-bril2", (3.9, 1.6, .9), (3.2, 3, .65), 42)
def beeld_water():
    import water as m
    d = m.maak(); parts = dict(grond=vlak(-.24, 60., (.10, .22, .26)))
    waar = {"Vlot": [(0, 0, 0)], "Kei0": [(3.4, 2.4, -.2)], "Kei1": [(4.2, -2.6, -.2)], "Kei2": [(-3.6, 3.0, -.2)], "Steiger": [(-1, -6.2, .5)], "Bal": [(-6.4, .6, .9)], "Pop": [(-5.4, 3.2, -.2)]}
    for n, at in waar.items(): q = Part(); q.put(d[n](), at); parts[n] = q
    q = Part(); q.put(d["OtterLijf"](), [(1.62, 0, .425)]); q.put(d["OtterKop"](), [(1.62, 0, .425 + .56)]); a = d["OtterArm"](); q.put(a, [(1.64, .13, .425 + .45)], R=rotz(.5) @ roty(-.7)); q.put(a, [(1.64, -.13, .425 + .45)], R=rotz(-.4) @ roty(.5)); q.put(d["Peddel"](), [(.62, -1.0, 1.02)], R=rotx(-.5)); q.put(d["Hoed"](), [(-5.4, 3.2, 1.50)]); parts["los"] = q
    schrijf(parts, fbx=False); zon((-.5, -.45, -.7), 3.)
    schiet("water-vlot", (4.4, -3.4, 2.6), (.1, .1, .5), 48); schiet("water-achter", (-4.6, 1.6, 2.4), (.4, 0, .5), 55); schiet("water-otter", (3.0, -.75, 1.35), (1.6, 0, .9), 34); schiet("water-steiger", (4.6, -9.6, 3.6), (-1.2, -6.2, .8), 50); schiet("water-sneeuw", (-2.6, 5.4, 1.9), (-5.8, 2., .8), 50); schiet("water-alles", (9, 7, 8), (-1, -.6, 0), 60)
def beeld_lucht():
    import lucht as m
    d = m.maak(); P = dict(grond=vlak(-6., 90., (.22, .34, .16))); q = P.setdefault("alles", Part())
    for n in ("VleugelR", "VleugelL", "Tuig"): q.put(d[n](), [(0, 0, 0)])
    q.put(d["Scherm"](), [(0, 9, 0)])
    for n in ("GansLijf",): q.put(d[n](), [(3, -4, 0)])
    q.put(d["GansR"](), [(3.03, -3.90, .07)], R=rotx(.35)); q.put(d["GansL"](), [(3.03, -4.10, .07)], R=rotx(-.35))
    O = np.array([-3., -16., 0]); q.put(d["VogelLijf"](), [O])
    for e, a, b in ((1, "VogelR", "VogelR2"), (-1, "VogelL", "VogelL2")):
        R = rotx(e * .22); q.put(d[a](), [O + (.55, e * .92, -.45)], R=R); q.put(d[b](), [O + (.55, e * .92, -.45) + R @ np.array([.35, e * 4.35, 0])], R=rotx(e * .02))
    K = np.array([12., 2., -6.]); q.put(d["KanonVoet"](), [K]); q.put(d["KanonLoop"](), [K + (0, 0, 1.2)], R=roty(-.9))
    schrijf(P, fbx=False); zon((-.5, .35, -.75), 3.)
    schiet("lucht-vleugels", (-3.4, 1.6, 2.2), (-.1, 0, .1), 52); schiet("lucht-scherm", (9., 13, 2.2), (0, 9, 3.6), 52); schiet("lucht-gans", (5.0, -5.6, .9), (3.0, -4, .05), 34); schiet("lucht-vogel", (8, -24, 5.5), (-3, -16, -.4), 58); schiet("lucht-vogelkop", (3.4, -12.6, 1.4), (-1.6, -16, -.3), 52); schiet("lucht-kanon", (16.4, 5.6, -3.0), (12, 2, -4.6), 46)
def beeld_boom():
    import boom as m
    d = m.maak(); P = dict(grond=vlak(-12., 90., (.22, .34, .16))); q = P.setdefault("alles", Part())
    for i, at in enumerate(((0, 0, 0), (-17, 60, 1.), (0, -22, 0), (24, 0, 0))): q.put(d["Vloer%d" % i](), [at]); q.cyl((at[0], at[1], -12), (at[0], at[1], 20), 1.1, "hout", rgb("#93816c"), 24)
    q.put(d["Grepen"](), [(0, 0, 0)], yaw=-1.2); q.put(d["Luik"](), [(0, 0, 0)], yaw=-1.2); q.put(d["Tak"](), [(-17, 60, 1.)]); q.put(d["Zitje"](), [(-1.6, 5.7, 3.3)]); q.put(d["Schommel"](), [(-17 - 5.75, 59.6, 8.4)], yaw=3.05); T = d["Touw"](); q.put(T, [(-1.6 - .272 * k, 5.7 + .962 * k, 3.3 - .02 * k) for k in range(20)], yaw=1.8469)
    schrijf(P, fbx=False); zon((-.5, .35, -.75), 3.)
    schiet("boom-vloer", (-9.5, -9, 6.5), (.6, 0, .6), 55); schiet("boom-hut", (-2.6, -1.9, 1.7), (4, .4, 1.2), 72); schiet("boom-touw", (3.4, 1.8, 2.4), (-2.4, 7.5, 2.0), 62); schiet("boom-onder", (6.0, -14, -10), (0, 0, -3), 55); schiet("boom-zwaai", (-11, 71, 5), (-19, 60, 4.5), 62); schiet("boom-hut2", (-2.5, -30, 3.2), (1.8, -21.4, 1.6), 50)
def beeld_voet():
    import boom as m
    q = Part(); k = m.rotsvoet(); q.put(k, [(0, 0, 0)]); schrijf(dict(voet=q), fbx=False); regels.append("sky .5") if "snel" in los else None; zon((-.7, .45, -.6), 3.)
    schiet("voet-voor", (17, -6, 1), (0, 0, -4), 55); schiet("voet-boven", (9, 8, 8), (0, 0, 0), 60)
def beeld_stad():
    import stad as m
    d = m.maak(); P = dict(grond=vlak(0., 90., (.62, .56, .40))); q = P.setdefault("alles", Part()); B = [r.split("},{") for r in [open(HIER.parents[1] / "Source/Eiland/IslandTochtStad.inl").read()]][0]; maat = (8.5, 15., 9., 8.6, 8., 7.5, 1.6, 12.)
    import re
    for r in re.findall(r"\{([-0-9.,]+)\}", open(HIER.parents[1] / "Source/Eiland/IslandTochtStad.inl").read()):
        x, y, hx, hy, yaw, on, top, s = [float(v) for v in r.split(",")]; s = int(s); n = "Stad%d" % s if not (s == 3 and top < 5) else "ZuilStuk"; k = Part(); k.put(d[n](), [(0, 0, 0)], scale=np.array([[hx / 3.1 if s == 1 else 1., hx / 3.1 if s == 1 else 1., top / maat[s]]])); q.put(k, [(x - 1829, y - 2350, 0)], yaw=yaw + (PI if s == 7 and x > 1829 else 0))
    q.put(d["Boogtop"](), [(0, 74, 9.)]); q.put(d["Parelpoort"](), [(0, -80, 2.6)], yaw=PI / 2); q.put(d["Lichtvis"](), [(3, -62, 4)], yaw=1.2)
    schrijf(P, fbx=False); regels.append("sky .5") if "snel" in los else None; zon((-.35, .45, -.85), 2.6)
    schiet("stad-in", (4, 104, 12), (0, 60, 5), 62); schiet("stad-plein", (-9, 62, 4), (4, 43, 4), 62); schiet("stad-schip", (10, 2, 6), (24, -25, 3), 62); schiet("stad-poort", (0, -56, 5), (0, -80, 4), 60); schiet("stad-boven", (60, 40, 60), (0, 0, 0), 60); schiet("stad-vis", (4.6, -60.6, 4.3), (3.1, -61.8, 4.1), 40)
def beeld_schat():
    import stad as m
    d = m.maak(); P = dict(zaal=d["SchatZaal"]()); q = P.setdefault("alles", Part())
    for i, b in enumerate(m.BERG): q.put(d["Goud%d" % i](), [(b[0], b[1], 0)])
    q.put(d["Kist"](), [(0, -12.4, .42)]); q.put(d["KistDeksel"](), [(0, -12.95, 1.24)], R=rotx(1.1)); q.put(d["Kwal"](), [(9, 3, 2.)]); q.put(d["KwalArm0"](), [(9, 3, 2.)]); q.put(d["KwalArm1"](), [(9, 3, 2.)])
    schrijf(P, fbx=False); regels.append("sky .45") if "snel" in los else None; zon((.1, .1, -1), 0.)
    licht((0, 0, 11), 5000, (1, .9, .75)); licht((-8, 6, 7), 1500, (1, .8, .4)); licht((0, -13, 6), 1800, (1, .7, .9)); licht((9, 3, 6), 1200, (.8, .6, 1.)); licht((0, 20, 8), 1500, (.5, .9, 1))
    schiet("schat-in", (0, 20, 2.2), (0, -6, 3), 74); schiet("schat-goud", (-1, 1.5, 2.2), (-8, 5, 1.6), 60); schiet("schat-troon", (2.4, -6, 2.4), (0, -14, 1.6), 56); schiet("schat-kwal", (1, 6, 2), (9, 3, 3), 62)
    licht((0, 33, 21), 900, (1, .85, .9)); licht((0, 26, 11), 700, (.7, .95, 1)); licht((9, 3, 17), 700, (.8, .8, 1.))
    schiet("schat-gate", (1.5, 45, 25), (0, 36, 21.5), 66); schiet("schat-schacht", (0, 38.5, 23.4), (0, 30, 15), 80); schiet("schat-uit", (0, 27, 11), (0, 12, 2), 80); schiet("schat-gat", (6, -1, 3), (9, 3, 13), 80); schiet("schat-omhoog", (8.4, 2., 11.5), (9, 3.4, 20), 84)
