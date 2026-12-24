"""The plan of the container ship at the quay: measures that the model (schip.py) and the game (IslandSchip.inl) share.
Metres round the middle of the ship: x east (the quay is at +13), y south (the bow points north, -y), z above the sea. python3 schipplan.py writes IslandSchip.inl."""
import math
import sys
from pathlib import Path
PI = math.pi
DECK, HATCH, FORE, HALF = 3.6, 4.5, 6.2, 11.0
BOW, STERN, BREAK = -92.0, 98.0, -70.0
HOLDS = ((-65.0, -51.0), (-13.0, 1.0))
HX = 8.5                                       # half the width of holds and hatches
FLOOR = .2
HOUSE = (76.0, 90.0, 8.6)                      # y from, to, half the width
UP = [DECK + 2.7 * k for k in range(5)]        # the storeys; the last is the bridge
ROOM = (74.6, 83.0, 7.5)
ROOF = UP[4] + 2.75
GANG = (7.6, 10.4)                             # the gap in the bulwark for the gangway
LANES, SW, SOUT = (10.20, 9.16), .47, 10.70    # the outside stairs: flights side by side, the first beside the quay; half the width; the edge of the landings
DOOR = (75.9, 77.5)


def clip(v, a=0., b=1.):
    return max(a, min(b, v))


def half(y, z):
    """Half the width of the hull at y and height z."""
    d = HALF * (1 - clip((-62 - y) / 30.) ** 2.3)
    w = HALF * (1 - clip((-55 - y) / 33.5) ** 1.65)
    f = clip((z + 1) / 7.2) ** 1.3
    r = w + (d - w) * f
    if y > 84:
        r -= 1.7 * clip((y - 84) / 14.) ** 2.2 * (1 + .6 * (1 - f))
    if z < -1:
        r *= 1 - .30 * clip((-1 - z) / 5.) ** 2.5
    return max(0.04, r)


def top(y):
    return DECK + 1.05 if y > BREAK + .5 else FORE + 1.05


slabs, stairs, pieces, doors, lamps, nooks = [], [], [], [], [], []


def s(a, b, c, d, low, t):
    slabs.append(tuple(round(v, 3) for v in ((a + b) / 2, (c + d) / 2, (b - a) / 2, (d - c) / 2, low, t)))


def plan():
    n = 9                                                                                  # the bow in strips
    for k in range(n):
        a, b = BOW + (BREAK - BOW) * k / n, BOW + (BREAK - BOW) * (k + 1) / n
        r = half((a + b) / 2, FORE)
        s(-r, r, a, b, -6, FORE)
        for q in (-1, 1):
            e = half(b, FORE)
            s(min(q * r, q * e) - .08, max(q * r, q * e) + .08, a, b, FORE - .1, FORE + 1.05)
    s(-10.6, 10.6, BREAK, HOLDS[0][0], -6, DECK)
    for q in (-1, 1):
        x0, x1 = sorted((q * HX, q * 10.95))
        s(x0, x1, HOLDS[0][0], 88, -6, DECK)
        x0, x1 = sorted((q * 10.8, q * 11.02))
        if q > 0:
            s(x0, x1, BREAK, GANG[0], DECK, DECK + 1.05)
            s(x0, x1, GANG[1], 88, DECK, DECK + 1.05)
        else:
            s(x0, x1, BREAK, 88, DECK, DECK + 1.05)
        x0, x1 = sorted((q * 9.3, q * 10.75))
        s(x0, x1, 88, STERN, DECK, DECK + 1.05) if False else None
        s(min(q * 9.9, q * 10.6), max(q * 9.9, q * 10.6), 88, STERN, -6, DECK + 1.05)
        stairs.append((q * 9.7, HOLDS[0][0] + .9, DECK, q * 9.7, BREAK - .1, FORE, .85))
    s(-9.9, 9.9, 74, STERN, -6, DECK)
    s(-9.9, 9.9, STERN - .15, STERN + .05, DECK, DECK + 1.05)
    s(-HX, HX, HOLDS[0][1], HOLDS[1][0], -6, HATCH)
    s(-HX, HX, HOLDS[1][1], 74, -6, HATCH)
    for a, b in HOLDS:
        s(-HX, HX, a, b, -6, FLOOR)
        for q in (-1, 1):
            s(min(q * HX, q * (HX - .14)), max(q * HX, q * (HX - .14)), a, b, -1, HATCH)
        s(-HX, HX, a - .02, a + .14, -1, HATCH)
        s(-HX, HX, b - .14, b + .02, -1, HATCH)
        stairs.append((-7.65, a + 1.0, FLOOR, -7.65, b - 1.6, HATCH, .62))
        s(-8.36, -7.03, b - 1.6, b + .05, HATCH - .15, HATCH)                                  # onto the hatch without a gap
        for k in (1, 2, 3):                                                                # closed below, as far as he could get stuck
            y0, y1 = a + 1.0 + (b - a - 2.6) * k / 4, a + 1.0 + (b - a - 2.6) * (k + 1) / 4
            s(-8.36, -7.03, y0, y1, -1, FLOOR + (HATCH - FLOOR) * k / 4 - .1)
    # steps from the deck up to the hatches, beside the gangway and at the far side
    stairs.append((10.1, 13.6, DECK, 8.2, 13.6, HATCH, .8))
    stairs.append((-10.1, 13.6, DECK, -8.2, 13.6, HATCH, .8))
    stairs.append((10.1, 72.0, DECK, 8.2, 72.0, HATCH, .8))
    stairs.append((13.55, 9.0, 3.09, 10.75, 9.0, DECK, .85))                                # the gangway
    for q in (-1, 1):                                                                      # its rails, as they are drawn
        s(10.75, 13.55, 9 + q * .80 - .04, 9 + q * .80 + .04, 3.0, DECK + .95)
    s(-HOUSE[2], HOUSE[2], HOUSE[0], HOUSE[1], DECK - .1, UP[4])
    s(-11.4, 11.4, 74.4, 78.25, UP[4] - .25, UP[4])                                        # up to the last step, without a gap
    s(-11.4, -HOUSE[2], 78.0, 84.0, UP[4] - .25, UP[4])
    mid = (LANES[0] + LANES[1]) / 2
    for k in range(4):                                                                     # the zigzag at the side of the quay, up and down side by side
        a, b = (78.2, 83.0) if k % 2 == 0 else (83.0, 78.2)
        x = LANES[k % 2]
        stairs.append((x, a, UP[k], x, b, UP[k + 1], SW))
        if k < 3:
            y0, y1 = (83.0, 84.7) if k % 2 == 0 else (76.5, 78.2)
            s(HOUSE[2], SOUT, y0, y1, UP[k + 1] - .14, UP[k + 1])
            s(HOUSE[2], SOUT, *((y1 - .06, y1) if k % 2 == 0 else (y0, y0 + .06)), UP[k + 1], UP[k + 1] + 1.05)
            s(SOUT, SOUT + .06, y0, y1, UP[k + 1] - .1, UP[k + 1] + 1.05)
        n = 5                                                                              # the rails of a flight rise with it
        for i in range(n):
            y0, y1 = sorted((a + (b - a) * i / n, a + (b - a) * (i + 1) / n))
            low, high = (UP[k] + (UP[k + 1] - UP[k]) * (i + q) / n for q in (0, 1))
            for c in ((mid, SOUT + .03) if k % 2 == 0 else (mid,)):
                s(c - .03, c + .03, y0, y1, low - .1, high + .95)
    s(mid, SOUT - .04, 81.90, 83.05, DECK, DECK + 1.75)                                    # a locker fills the low corner under the first flight and its landing: nobody gets caught there
    s(HOUSE[2], SOUT - .04, 83.05, 84.65, DECK, UP[1] - .26)
    # rails round the bridge deck
    s(-11.4, 11.4, 74.36, 74.44, UP[4], UP[4] + 1.05)
    s(11.36, 11.44, 74.4, 78.0, UP[4], UP[4] + 1.05)
    s(mid, 11.4, 77.96, 78.04, UP[4], UP[4] + 1.05)
    s(-11.44, -11.36, 74.4, 84.0, UP[4], UP[4] + 1.05)
    s(-11.4, -HOUSE[2], 83.96, 84.04, UP[4], UP[4] + 1.05)
    s(-HOUSE[2], HOUSE[2], 89.92, 90.0, UP[4], UP[4] + 1.05)
    s(-HOUSE[2], -HOUSE[2] + .08, 84.0, 90.0, UP[4], UP[4] + 1.05)
    s(HOUSE[2] - .08, HOUSE[2], 78.4, 90.0, UP[4], UP[4] + 1.05)
    # the bridge: walls with windows that go all round, a door on either side
    y0, y1, w = ROOM
    s(-w, w, y0 - .08, y0 + .08, UP[4], ROOF)
    s(-w, w, y1 - .08, y1 + .08, UP[4], ROOF)
    for q in (-1, 1):
        for a, b in ((y0, DOOR[0]), (DOOR[1], y1)):
            s(q * w - .08, q * w + .08, a, b, UP[4], ROOF)
        s(q * w - .08, q * w + .08, *DOOR, UP[4] + 2.15, ROOF)
        doors.append(("SM_WerfSchipDeur", q * w, DOOR[0] if q > 0 else DOOR[1], UP[4], PI / 2 if False else (0 if q > 0 else PI), DOOR[1] - DOOR[0], 1))
    s(-w - .5, w + .5, y0 - .5, y1 + .5, ROOF, ROOF + .2)
    s(-5.2, 5.2, y0 + .5, y0 + 1.25, UP[4], UP[4] + .95)                                    # the desk below the windows
    s(-6.9, -4.6, y1 - 1.3, y1 - .4, UP[4], UP[4] + .85)                                    # the table with the chart
    s(-2.1, 2.1, 86.0, 89.4, UP[4], 21.6)                                                   # the funnel
    s(-.35, .35, 80.6, 81.3, ROOF, 25.5)
    pieces.extend([("SM_WerfSchip", False, 0, 0, 0, 0), ("SM_WerfSchipHuis", False, 0, 0, 0, 0), ("SM_WerfSchipGlas", False, 0, 0, 0, 0), ("SM_WerfSchipBrug", True, 0, 0, 0, 0)])
    lamps.extend([(0, 79, ROOF - .3, 13, 1, .82, .58, 90), (0, -58, 3.9, 14, 1, .86, .66, 60), (0, -6, 3.9, 14, 1, .86, .66, 60)])
    nooks.extend([("schiptoeter", 0, 76.9, UP[4], -PI / 2, 1.3), ("schipkijker", 4.4, 76.8, UP[4], -PI / 2, 1.2)])


plan()
if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "plek"))
    from schrijf import schrijf
    schrijf("schipplan.py", "IslandSchip.inl", "The container ship De Dikke Dolfijn: decks, holds, stairs up to the bridge, its horn.", "schip_",
            ["inline constexpr double Deck=%g,Hatch=%g,HoldFloor=%g,HoldWide=%g,BridgeZ=%g,FunnelY=87.7,FunnelZ=21.8;" % (DECK, HATCH, FLOOR, HX, UP[4])],
            [("Slab", "Slabs", slabs), ("Stair", "Stairs", stairs), ("Piece", "Pieces", pieces), ("Door", "Doors", doors), ("Lamp", "Lamps", lamps), ("Nook", "Nooks", nooks)],
            "inline constexpr Inside SchipInside{\"dolfijn\",PortEdge-13.,PortY,0.,schip_::Slabs,%d,schip_::Stairs,%d,nullptr,0,nullptr,0,schip_::Pieces,%d,schip_::Doors,%d,schip_::Lamps,%d,schip_::Nooks,%d};" % (len(slabs), len(stairs), len(pieces), len(doors), len(lamps), len(nooks)))
    text = Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandSchip.inl"
    text.write_text(text.read_text().replace("Tools/plek/", "Tools/werf/"))
