"""The rails of the mine train: a round trip of 1267 m (IslandTochtHol.h: Rails), in pieces: steel, sleepers, and what carries them in the hall: arms
from the wall, pillars of basalt out of the lava, or chains from the vault where neither fits. Round the middle of the crater."""
from basis import *
from hal import gewelf, ROTS, ROTS2, VLOER, LAVA, POORT
from gang import ruimte, LIJNEN
B = np.asarray(MAAT["rails"], float)[:-1]                # x, y, z, lean; a closed line, a point every metre
N_ = len(B)
STUKKEN = 10
SPOOR = .42                                              # half between the rails
STAAL, HOUT = "#9aa3a6", ("#7a5233", "#8a5d3a", "#6d482c")


def assen():
    d = np.roll(B[:, :3], -1, 0) - np.roll(B[:, :3], 1, 0); d = unit(d); r = unit(np.column_stack([-d[:, 1], d[:, 0], 0 * d[:, 0]])); u = np.cross(d, r) * 1.
    u = np.where(u[:, 2:3] < 0, -u, u); c, s = np.cos(B[:, 3])[:, None], np.sin(B[:, 3])[:, None]
    return d, r * c - u * s, u * c + r * s               # ahead, to the right, up; lean above zero: the right side goes down


D, R, U = assen()


def punt(s, x=0., y=0.):
    """A point beside the line: x to the right, y up."""
    i = int(math.floor(s)) % N_; j = (i + 1) % N_; t = s - math.floor(s); m = lambda A: A[i] * (1 - t) + A[j] * t
    return m(B[:, :3]) + m(R) * x + m(U) * y


def vloer_(x, y):
    r, g = math.hypot(x, y), math.degrees(math.atan2(y, x)); o, e = float(tabel("oever", g)), float(tabel("eiland", g))
    if r > o - 1.5: return VLOER + .045 * max(0., r - o - 4.)
    return VLOER + .45 if r < e + 1. else LAVA


def vrij(x, y, z, i):
    """Does a pillar down from here miss the other rails, the bridge, the island and the dragon?"""
    r, g = math.hypot(x, y), math.degrees(math.atan2(y, x)) % 360.
    if r < 19.: return False
    q = np.hypot(B[:, 0] - x, B[:, 1] - y); ver = np.minimum((np.arange(N_) - i) % N_, (i - np.arange(N_)) % N_)
    if ((q < 2.9) & (B[:, 2] < z + 2.) & (ver > 9)).any(): return False
    zij = abs((g - POORT + 180.) % 360. - 180.) * PI / 180. * r
    if zij < 5.: return False
    u = ((g - 257.) % 360.) * PI / 180. * 61.5
    if (u < 162. or u > 379.) and abs(r - 61.5) < 11.: return False
    return True


def stuk(k):
    p = Part(); g = np.random.default_rng(300 + k); a, b = k * N_ // STUKKEN, (k + 1) * N_ // STUKKEN
    s = np.arange(a, b + 1.01, 1.); s = s[s <= b]
    prof = np.array([(-.055, 0), (.055, 0), (.055, .025), (.016, .045), (.016, .10), (.036, .115), (.036, .15), (-.036, .15), (-.036, .115), (-.016, .10), (-.016, .045), (-.055, .025)])
    i = s.astype(int) % N_
    for e in (-1, 1): p.sweep(B[i, :3] + R[i] * SPOOR * e - U[i] * .15, prof, "metaal", rgb(STAAL), True, False, False, up=U[i], hard=30)
    p.sweep(B[i, :3] - U[i] * .20, np.array([(-.05, -.04), (.05, -.04), (.05, .04), (-.05, .04)]), "metaal", rgb("#5d5a58"), True, False, False, up=U[i], hard=30) if a < MAAT["klim1"] and b > MAAT["klim0"] else None
    for q in np.arange(a, b, .85):
        o = punt(q, g.uniform(-.03, .03), -.21); j = int(q) % N_; M = np.stack([R[j], D[j], U[j]], 1) @ rotz(g.uniform(-.03, .03)); w = g.uniform(.70, .80)
        t = Part(); t.box(-w, w, -.11, .11, -.08, .055, "hout", np.array([*np.clip(kleur(HOUT[g.integers(0, 3)]) * g.uniform(.8, 1.15), 0, 1), 1.], np.float32), .015); p.put(t, [o], R=M)
    # In the hall it hangs in the air.
    if b < MAAT["zaal0"] or a > MAAT["uit"]: return p
    for q in np.arange(math.ceil(a / 6.) * 6., b, 6.):
        if q < MAAT["zaal0"] + 3 or q > MAAT["uit"] - 2: continue
        i = int(q) % N_; x, y, z = B[i, :3]; r = math.hypot(x, y); h = math.degrees(math.atan2(y, x)); onder = vloer_(x, y); muur = float(tabel("wand", h))
        if z - onder < .75: continue
        balk = lambda c=HOUT: np.array([*np.clip(kleur(c[g.integers(0, 3)]) * g.uniform(.85, 1.1), 0, 1), 1.], np.float32)
        M = np.stack([R[i], D[i], U[i]], 1); t = Part(); t.box(-1.0, 1.0, -.16, .16, -.52, -.28, "hout", balk(), .03); t.boxes([[e * .5 - .13, e * .5 + .13, -3.1, 3.1, -.30, -.29 + .02] for e in (-1, 1)], "hout", balk(), .0); p.put(t, [(x, y, z)], R=M)
        q0 = np.array([x, y, z]) - U[i] * .45
        if z - onder < 7.:                               # low: a trestle of timber
            for e in (-1, 1): p.cyl(q0 + R[i] * .75 * e, np.array([x, y, onder - .4]) + np.array([R[i][0], R[i][1], 0]) * (.75 + .16 * (z - onder)) * e, .15, "hout", balk(), 8)
            m_ = (q0[2] + onder) / 2; p.cyl(np.array([x, y, m_]) - np.array([R[i][0], R[i][1], 0]) * 1.2, np.array([x, y, m_]) + np.array([R[i][0], R[i][1], 0]) * 1.2, .09, "hout", balk(), 6)
        elif muur - r < 15.:                             # near the wall: an arm with a strut under it
            uit_ = np.array([math.cos(math.radians(h)), math.sin(math.radians(h)), 0.]); w = q0 + uit_ * (muur - r + 2.5)
            p.cyl(q0 - uit_ * .9, w, .20, "hout", balk(), 8); p.cyl(q0 - uit_ * .2 - (0, 0, .1), w - (0, 0, min(8., (muur - r) * .8 + 1.5)), .16, "hout", balk(), 8)
        elif int(round(q / 6.)) % 2 == 0:
            if vrij(x, y, z, i):
                n = 7 + int(g.integers(0, 4)); hoogte = z - .55 - (LAVA - 1.5)
                for m in range(n):                       # pillars of basalt that stand together, the middle one highest
                    f = 0. if m == 0 else 1.; w = m * 2.4; at = np.array([x + math.cos(w) * 1.05 * f, y + math.sin(w) * 1.05 * f]); top = z - .55 - (0. if m == 0 else g.uniform(.8, 2.) + hoogte * g.uniform(.0, .55))
                    hk = np.arange(6) / 6 * 2 * PI + .3; o_ = np.column_stack([at[0] + np.cos(hk) * .62, at[1] + np.sin(hk) * .62]); zs = np.array([LAVA - 1.5, LAVA + 1.2, LAVA + 4., top - .3, top]); P = np.stack([np.column_stack([at[0] + (o_[:, 0] - at[0]) * sc, at[1] + (o_[:, 1] - at[1]) * sc, np.full(6, zz)]) for zz, sc in zip(zs, (1.12, 1.04, 1., 1., .9))])
                    c = kleur(ROTS) * g.uniform(.8, 1.15); C = np.ones((4, 6, 4), np.float32); C[..., :3] = np.clip(c, 0, 1); C[0, :, :3] = kleur("#ff6a1c"); C[0, :, 3] = .2; C[1, :, :3] = meng(c, kleur("#c05020"), .35)
                    p.sheet(np.swapaxes(P, 0, 1), "rots", np.swapaxes(C, 0, 1), None, False, True, False); p.plate(o_ * 1. , (), top, 0., "rots", np.array([*np.clip(c * 1.25, 0, 1), 1.], np.float32), under=False)
            else:                                        # chains up to the vault
                for e in (-1, 1):
                    c0 = q0 + R[i] * .95 * e; top = float(gewelf(r / muur)) + 1.; p.cyl(c0, (c0[0], c0[1], top), .05, "metaal", rgb("#4a4d50"), 6)
                    for zz in np.arange(c0[2] + .3, min(top, c0[2] + 9.), .5): p.box(c0[0] - .11, c0[0] + .11, c0[1] - .05, c0[1] + .05, zz, zz + .3, "metaal", rgb("#5b5f62"), .02)
    return p


def blok():
    """The buffer beside the halt in the cave: a lantern on a post and a bell; and the platform of planks at both halts."""
    p = Part(); g = np.random.default_rng(12)
    for h, kant in ((0., 1), (MAAT["hal"], 1)):
        for j, q in enumerate(np.arange(-5.2, 4.2, .42)):
            for e in ((-1, 1) if h == 0. else (kant,)):
                a, b_ = punt((h + q) % N_, e * .92, -.02), punt((h + q) % N_, e * 2.7, -.02); c, d_ = punt((h + q + .39) % N_, e * .92, -.02), punt((h + q + .39) % N_, e * 2.7, -.02)
                P = np.array([a, b_, d_, c]); P[:, 2] = P[:, 2].mean() + g.uniform(-.01, .01); L = P - (0, 0, .09); k = np.array([*np.clip(kleur(HOUT[g.integers(0, 3)]) * g.uniform(.95, 1.35), 0, 1), 1.], np.float32)
                T = [[0, 1, 2], [0, 2, 3]] + [t for i in range(4) for t in ([i, i + 4, (i + 1) % 4], [(i + 1) % 4, i + 4, (i + 1) % 4 + 4])]; T = np.array(T); T = T if np.cross(P[1] - P[0], P[2] - P[0])[2] > 0 else T[:, ::-1]; p.add("hout", np.concatenate([P, L]), T, None, None, k)
    return p


def maak():
    uit = {"Spoor%d" % k: (lambda k=k: stuk(k)) for k in range(STUKKEN)}; uit["Perron"] = blok
    return uit
