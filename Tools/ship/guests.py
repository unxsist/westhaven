"""The passengers at the rail: three figures of some 600 triangles that the material dresses and moves (ImportShip.py: guest), and the list of
where they stand (Source/Eiland/IslandShipGuests.inl), read by IslandThuis.inl.

A figure looks along -y with its feet on z 0. Red says which part a corner is (0 skin, .2 hair, .4 shirt, .5 stripes, .6 trousers or skirt,
.8 hat, .9 dark, 1 white), green how far it sways, blue 1 on an arm. On an arm U runs from the shoulder (0) to the hand (1) and V is the
side (0 left, 1 right). Shoulder and hand at rest must be what the material thinks they are: SHOULDER and HAND below."""
from pathlib import Path
import layout as L
import super as sup
from kit import *

SHOULDER, HAND = (.205, -.01, 1.40), (.17, -.33, 1.13)            # x is mirrored for the other side; the hands lie on the rail


def figure(kind):
    p = Part()

    def bit(q, part, arm=None):
        q.pack()
        for l in q.mats.values():
            for P, T, N, U, C in l:
                z = P[T][..., 2]
                if arm is None:
                    uv = np.stack([P[T][..., 0], z], 2)
                else:
                    a, b = np.array(SHOULDER) * [arm, 1, 1], np.array(HAND) * [arm, 1, 1]
                    uv = np.stack([np.clip((P[T] - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1.15), np.full(z.shape, float(arm > 0))], 2)
                c = np.stack([np.full_like(z, part), np.clip(z / 1.7, 0, 1), np.full_like(z, 0. if arm is None else 1.), np.ones_like(z)], 2)
                p.add("guest", P, T, N, uv, c)
    dress = kind == 1
    # chest, hips, neck, head
    bit(Part().lathe([(.115, .93), (.150, 1.02), (.165, 1.25), (.175, 1.38), (.07, 1.46)], "g", WHITE, 10, hard=70, squash=.66), .5 if kind == 2 else .4)
    if dress:
        bit(Part().lathe([(.27, .52), (.20, .80), (.135, .98)], "g", WHITE, 12, hard=70, squash=.8), .6)
        for s in (-1, 1):
            bit(Part().cyl((s * .08, 0, .04), (s * .08, 0, .56), .042, "g", WHITE, 7, caps=False), 0.)
    else:
        bit(Part().lathe([(.13, .80), (.155, .88), (.14, .99)], "g", WHITE, 10, hard=70, squash=.72), .6)
        for s in (-1, 1):
            bit(Part().cyl((s * .085, 0, .07), (s * .08, 0, .86), .060, "g", WHITE, 8, r2=.078, caps=False), .6)
    for s in (-1, 1):
        bit(Part().boxes([[s * .085 - .05, s * .085 + .05, -.16, .07, 0, .075]], "g", WHITE, 0), 1. if kind != 1 else .9)
    bit(Part().cyl((0, 0, 1.42), (0, -.005, 1.52), .05, "g", WHITE, 7, caps=False), 0.)
    bit(Part().ball((0, -.012, 1.60), .118, "g", WHITE, 14, 9), 0.)
    for s in (-1, 1):
        bit(Part().ball((s * .042, -.121, 1.615), .015, "g", WHITE, 6, 4), .9)
    bit(Part().boxes([[-.038, .038, -.128, -.117, 1.555, 1.567]], "g", WHITE, 0), .9)
    if kind == 0:
        bit(Part().lathe([(.126, 1.60), (.130, 1.67), (.088, 1.735), (.001, 1.75)], "g", WHITE, 12, (0, .012, 0), hard=80), .2)
    elif kind == 1:         # long hair under a sun hat
        bit(Part().lathe([(.128, 1.40), (.140, 1.55), (.10, 1.70)], "g", WHITE, 10, (0, .022, 0), hard=80, turn=(PI * -.12, PI * 1.12)), .2)
        bit(Part().lathe([(.27, 1.672), (.275, 1.685), (.128, 1.70), (.118, 1.78), (.06, 1.80), (.001, 1.80)], "g", WHITE, 16, hard=50), .8)
        bit(Part().lathe([(.128, 1.70), (.13, 1.735), (.122, 1.737)], "g", WHITE, 14, hard=50), .4)
    else:                   # a cap with its peak
        bit(Part().lathe([(.127, 1.61), (.130, 1.66), (.090, 1.735), (.001, 1.75)], "g", WHITE, 12, hard=80), .8)
        bit(Part().lathe([(.10, 1.640), (.21, 1.632), (.10, 1.655)], "g", WHITE, 8, hard=50, turn=(PI * 1.15, PI * 1.85)), .8)
        bit(Part().ball((0, 0, 1.75), .016, "g", WHITE, 6, 4), .4)
    for s in (-1, 1):
        a, b = np.array(SHOULDER) * [s, 1, 1], np.array(HAND) * [s, 1, 1]
        e = a * .5 + b * .5
        bit(Part().ball(a, .062, "g", WHITE, 8, 5), .4)
        bit(Part().cyl(a, e, .056, "g", WHITE, 7, r2=.047, caps=False), .4, s)
        bit(Part().cyl(e, a * .1 + b * .9, .038, "g", WHITE, 7, r2=.032, caps=False), 0., s)
        bit(Part().ball(b, .048, "g", WHITE, 8, 5), 0., s)
    return p


def places():
    """(x, y, z, which way they look: -1 west, 1 east) of everybody at a rail."""
    rng = np.random.default_rng(606)
    out = []

    def couple(x, y, z, side, share):
        if rng.random() > share:
            return
        n = rng.choice([1, 2, 2, 3])
        for i in range(n):
            out.append((x, y + (i - (n - 1) / 2) * .72 + rng.uniform(-.1, .1), z, side))
    for side in (-1, 1):
        share = .23 if side > 0 else .15
        for k in range(8):
            cuts = [-119.0] + [b + s * 2.1 for b in (-98.0, -38.0, 38.0, 100.0) for s in (-1, 1)] + [L.stern_end(k)]
            for a, b in zip(cuts[::2], cuts[1::2]):
                for s0, s1 in sup.SECT.values():
                    p0, p1 = max(a, s0), min(b, s1)
                    if p1 - p0 > sup.BAY:
                        for y in sup.bays(p0, p1)[0]:
                            couple(side * (sup.EDGE - .32), y, L.DECKS[k], side, share)
        # along the lifeboats, where the boats leave them room
        ys = L.BOATS_Y if side > 0 else [-80, -60, -40, -20, 0, 20, 40, 60, 80]
        for y in np.arange(-97., 98., 2.6):
            if min(abs(y - b) for b in ys) > 8.7 and not (side > 0 and -28 < y < -11):
                couple(side * (L.HB - .45), y, L.Z_BOAT, side, .8)
        # and in the park, on the balconies that look inward
        for k in range(8):
            for a, b in ((-36., 0.), (0., 36.)):
                for y in sup.bays(a, b)[0]:
                    couple(side * (sup.CAN_EDGE + .32), y, L.DECKS[k], -side, .13)
    return out


def make(parts, origins):
    for k in range(3):
        parts["Gast%d" % k].merge(figure(k))
    all_ = places()
    rows = ["{%d,%d,%d,%d}" % (round(x * 100), round(y * 100), round(z * 100), s) for x, y, z, s in all_]
    text = "// Generated by Tools/ship/guests.py. Do not edit: change it there.\n#pragma once\n\n// Who stands at a rail of the ship: centimetres from her middle, and the way they look (1 east, -1 west).\n"
    text += "namespace shipkit\n{\nstruct FRailGuest { short X,Y,Z,Side; };\ninline constexpr FRailGuest RailGuests[]={\n"
    text += "".join("    " + ",".join(rows[i:i + 12]) + ",\n" for i in range(0, len(rows), 12)) + "};\n}\n"
    (Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandShipGuests.inl").write_text(text, encoding="ascii")
    print("GUESTS %d at the rails, %d triangles each" % (len(all_), parts["Gast0"].tris()))
