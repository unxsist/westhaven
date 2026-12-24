"""The plan of the airport hall: every measure that the model (terminal.py) and the game (IslandHal.inl) share.
Metres around the middle of the floor: x east, y south (the runway side), z above the apron. Plain python: python3 hal.py writes IslandHal.inl."""
import math
import sys
from pathlib import Path
PI = math.pi
WX, WY = 32.0, 11.0                          # half the length, half the depth
FL = .06                                     # the floor
DECK, DX = 2.40, 14.0                        # height of the gate, where it begins
STREET = ((-13.0, -9.0), (3.0, 7.0))         # doors on the street side
FIELD = (-21.0, -17.0)                       # door to the apron
GATE = (-1.2, 1.2)                           # opening to the bridge in the east wall (y)
STEPS = (8.75, DX, -.5, 4.0)                 # x from, to, y from, to
RAMP = (-3.0, DX, 7.2, 10.2)
BELT, BZ, BX, BW = -9.0, .50, 22.0, .62      # the belt: its line behind the desks, its height, where it turns to the apron, half its width
SCAN = (-3.0, .6)                            # the machine that looks into the cases
OUT = 17.2                                   # where the belt ends outside (y)
DESKS = (-28.0, -24.6, -21.2, -17.8)
COLUMNS = [(x, y) for x in (-25.0, -12.5, 0.0, 12.0, 25.0) for y in (-5.6, 5.8)]


def roof(y):
    return 8.2 + 1.6 * math.sin((y + 14) / 29 * PI * 1.1 - .6) + .09 * (y + 14)


def belt_line():
    q = [(-11.6, BELT, BZ + .02)] + [(x, BELT, BZ + .02) for x in range(-10, 20, 3)]
    q += [(BX - 1.4 + 1.4 * math.sin(a), BELT + 1.4 - 1.4 * math.cos(a), BZ + .02) for a in (.3, .7, 1.1, 1.4)]
    q += [(BX, y, BZ + .02) for y in (-7, -4, -1, 2, 5, 8, 10.5, 12.0)] + [(BX, 14.2, .98), (BX, 15.8, 1.0), (BX, OUT, .55)]
    return q


slabs, stairs, pieces, doors, lamps, nooks = [], [], [], [], [], []


def s(a, b, c, d, low, top):
    slabs.append(tuple(round(v, 3) for v in ((a + b) / 2, (c + d) / 2, (b - a) / 2, (d - c) / 2, low, top)))


def plan():
    s(-WX - .6, WX + .6, -WY - 2.4, WY + .6, -1, FL)                                       # the floor
    t = .16
    low = lambda y: roof(y) + .3
    # street side, field side: walls with their doors left open, and what is over the doors
    xs = [-WX] + [v for d in STREET for v in d] + [WX]
    for a, b in zip(xs[::2], xs[1::2]):
        s(a, b, -WY - t, -WY + t, -1, low(-WY))
    for a, b in STREET:
        s(a, b, -WY - t, -WY + t, 2.9, low(-WY))
    for a, b in ((-WX, FIELD[0]), (FIELD[1], BX - .95), (BX + .95, WX)):
        s(a, b, WY - t, WY + t, -1, low(WY))
    s(*FIELD, WY - t, WY + t, 2.9, low(WY))
    s(BX - .95, BX + .95, WY - t, WY + t, 2.3, low(WY))
    s(-WX - t, -WX + t, -WY, WY, -1, 11)
    s(WX - t, WX + t, -WY, GATE[0], -1, 11)
    s(WX - t, WX + t, GATE[1], WY, -1, 11)
    s(WX - t, WX + t, *GATE, -1, DECK)
    s(WX - t, WX + t, *GATE, DECK + 2.35, 11)
    for k in range(8):                                                                    # the roof, in strips
        a, b = -14 + k * 29 / 8, -14 + (k + 1) * 29 / 8
        z = roof((a + b) / 2)
        s(-34, 34, a, b, z, z + .5)
    # the gate: its deck, the walls below it with a way for the belt
    s(DX, WX, -WY, WY, DECK - .22, DECK)
    s(DX, DX + .3, -WY, BELT - .85, -1, DECK)
    s(DX, DX + .3, BELT + .85, WY, -1, DECK)
    s(DX, BX - .95, BELT + .85, BELT + 1.05, -1, DECK)
    s(BX - 1.1, BX - .95, BELT + .85, WY, -1, DECK)
    s(BX + .95, BX + 1.1, -WY, WY, -1, DECK)
    # glass rails along the edge of the gate
    s(DX - .06, DX + .06, -WY, STEPS[2], DECK, DECK + 1.05)
    s(DX - .06, DX + .06, STEPS[3], RAMP[2], DECK, DECK + 1.05)
    stairs.append((STEPS[0], (STEPS[2] + STEPS[3]) / 2, FL, STEPS[1], (STEPS[2] + STEPS[3]) / 2, DECK, (STEPS[3] - STEPS[2]) / 2))
    stairs.append((RAMP[0], (RAMP[2] + RAMP[3]) / 2, FL, RAMP[1], (RAMP[2] + RAMP[3]) / 2, DECK, (RAMP[3] - RAMP[2]) / 2))
    n = 6                                                                                 # below the ramp it is closed, step by step
    for k in range(1, n):
        a, b = RAMP[0] + (RAMP[1] - RAMP[0]) * k / n, RAMP[0] + (RAMP[1] - RAMP[0]) * (k + 1) / n
        z = FL + (DECK - FL) * k / n
        s(a, b, RAMP[2], RAMP[3], -1, z - .05)
        s(a, b, RAMP[2] - .06, RAMP[2] + .02, z, z + 1.2)
        s(a, b, RAMP[3] - .02, RAMP[3] + .06, z, z + 1.2)                                  # the rail on the far side is drawn as well: it holds him
    for k in range(1, 8):                                                                 # and so is it below the steps
        a, b = STEPS[0] + (STEPS[1] - STEPS[0]) * k / 8, STEPS[0] + (STEPS[1] - STEPS[0]) * (k + 1) / 8
        s(a, b, STEPS[2], STEPS[3], -1, FL + (DECK - FL) * k / 8 - .05)
    for x, y in COLUMNS:
        s(x - .28, x + .28, y - .28, y + .28, -1 if x < DX else DECK, 8.5)
    # the bridge to the plane, as far as it does not move: a tube, and the round room where the rest slides in
    a, b, m = WX + .16, WX + 5.4, WX + 7.06
    s(a, b, -1.25, 1.25, DECK - .2, DECK)
    s(b, m + 2.05, -2.05, 2.05, DECK - .2, DECK)
    for k in (-1, 1):
        s(a, b, min(k * 1.12, k * 1.28), max(k * 1.12, k * 1.28), DECK - .2, DECK + 2.4)
        s(b - .1, m + 2.05, min(k * 1.95, k * 2.15), max(k * 1.95, k * 2.15), DECK - .2, DECK + 2.4)
        s(b - .1, b + .1, min(k * 1.12, k * 2.1), max(k * 1.12, k * 2.1), DECK - .2, DECK + 2.4)
        s(m + 1.85, m + 2.05, min(k * 1.12, k * 2.1), max(k * 1.12, k * 2.1), DECK - .2, DECK + 2.4)
    s(a, m + 2.1, -2.2, 2.2, DECK + 2.35, DECK + 2.6)
    s(m - .7, m + .7, -.7, .7, -1, DECK - .2)
    for x in DESKS:
        s(x - .95, x + .95, -6.3, -5.4, -1, 1.15)
    s(-30.5, DX, BELT - .8, BELT - .6, -1, .72)                                            # the belt between its rails; it can be climbed
    s(-30.5, -12.4, BELT + .6, BELT + .75, -1, .72)
    s(-10.4, SCAN[0], BELT + .6, BELT + .75, -1, .72)
    s(SCAN[1], DX, BELT + .6, BELT + .75, -1, .72)
    s(-30.5, BX - .7, BELT - .6, BELT + .6, -1, BZ)
    s(BX - .6, BX + .6, BELT, 13.0, -1, BZ)
    s(BX - .6, BX + .6, 13.0, 16.2, .55, .92)
    s(-12.3, -10.5, BELT + .75, BELT + 1.5, -1, .27)                                       # a step up to it
    s(SCAN[0], SCAN[1], BELT - 1.25, BELT - .75, -1, 2.5)
    s(SCAN[0], SCAN[1], BELT + .75, BELT + 1.3, -1, 2.5)
    s(SCAN[0], SCAN[1], BELT - .75, BELT + .75, 2.05, 2.5)
    s(-5.6, -3.4, 1.4, 3.6, -1, 1.12)                                                      # information
    s(-30.6, -23.6, 8.0, 8.8, -1, 1.12)                                                    # ice and cocoa
    s(-30.6, -23.6, 10.2, 10.8, -1, 2.2)
    for x in (-16.0, -7.5, 4.2):                                                           # trees in their tubs, a bench round each
        s(x - 1.1, x + 1.1, 4.6 - 1.1 if x < 0 else -4.4 - 1.1, 4.6 + 1.1 if x < 0 else -4.4 + 1.1, -1, .52)
    for x in (18.0, 21.0, 24.0, 27.0):                                                     # seats at the gate
        s(x - .95, x + .95, 5.2, 6.0, DECK - .1, DECK + .46)
    s(28.4, 29.9, -3.4, -2.6, DECK - .1, DECK + 1.1)                                       # the desk at the gate
    for a, b in ((-13, -9), (3, 7)):
        for k, m in ((-1, (a + a + 2) / 2), (1, (b + b - 2) / 2)):
            doors.append(("SM_WerfHalDeur", m, -WY - .22, FL, -PI / 2 if k > 0 else PI / 2, 4.0, 1))
    for k, m in ((-1, FIELD[0] + 1), (1, FIELD[1] - 1)):
        doors.append(("SM_WerfHalDeur", m, WY + .22, FL, -PI / 2 if k > 0 else PI / 2, 4.0, 1))
    pieces.extend([("SM_WerfHal", False, 0, 0, 0, 0), ("SM_WerfHalGlas", False, 0, 0, 0, 0), ("SM_WerfHalBinnen", True, 0, 0, 0, 0)])
    for x in (-24, -8, 8, 24):
        lamps.append((x, 0, 7.4, 26, 1, .90, .76, 260))
    lamps.extend([(18, BELT + .4, 1.9, 9, .35, .75, 1, 40), (BX, 2, 1.9, 9, 1, .45, .8, 40)])
    nooks.extend([("halbalie", -4.5, 4.3, FL, -PI / 2, 1.5), ("halkijker", 23.0, 9.6, DECK, PI / 2, 1.4), ("halijs", -27.0, 7.2, FL, PI / 2, 1.8), ("halband", -11.4, BELT + 1.7, FL, -PI / 2, 1.3)])


plan()
if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "plek"))
    from schrijf import schrijf
    line = belt_line()
    schrijf("hal.py", "IslandHal.inl", "The hall of the airport: walls, stairs, the belt for the cases that he may ride on, doors and lamps.", "hal_",
            ["inline constexpr Glide Glides[]={{\"kofferband\",Band,%d,2.1,false}};" % len(line), "inline constexpr double BeltTurn=%g,BeltEnd=%g,ScanFrom=%g,ScanTo=%g,BeltY=%g,GateZ=%g,EastWall=%g;" % (BX, OUT, SCAN[0], SCAN[1], BELT, DECK, WX)],
            [("Slab", "Slabs", slabs), ("Stair", "Stairs", stairs), ("Waypoint", "Band", line), ("Piece", "Pieces", pieces), ("Door", "Doors", doors), ("Lamp", "Lamps", lamps), ("Nook", "Nooks", nooks)],
            "inline constexpr Inside HalInside{\"vlieghal\",440.,-64.,3.,hal_::Slabs,%d,hal_::Stairs,%d,nullptr,0,hal_::Glides,1,hal_::Pieces,%d,hal_::Doors,%d,hal_::Lamps,%d,hal_::Nooks,%d};" % (len(slabs), len(stairs), len(pieces), len(doors), len(lamps), len(nooks)))
    text = Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandHal.inl"
    text.write_text(text.read_text().replace("Tools/plek/", "Tools/werf/"))
