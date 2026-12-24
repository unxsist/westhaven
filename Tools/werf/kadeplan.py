"""The plan of what he can walk and climb on in the container port: the box with toys, the steps up the stacks, the chute down.
Metres from the edge of the quay (x) and the middle of the port (y, south), z above the quay. python3 kadeplan.py writes IslandKade.inl."""
import math
import sys
from pathlib import Path
PI = math.pi
BH = 2.59
TOY = (73.4, 150.0)                            # the hollow box: its middle; the door end looks west, to the road
CLIMB = ((78.0, 118.8, 1), (78.0, 106.45, 2), (78.0, 94.1, 3))      # stacks to climb: x, y, how high
RUN, WIDE = 3.78, .60                          # a flight that climbs one box: its length, half its width
CHUTE = [(77.3, 90.6, 3 * BH + .30), (76.0, 90.3, 3 * BH + .12), (74.4, 90.4, 7.15), (72.9, 91.4, 6.35), (72.0, 93.3, 5.45), (71.9, 95.8, 4.55), (72.7, 98.4, 3.70), (73.6, 101.0, 2.85), (73.7, 103.9, 2.0), (72.8, 106.6, 1.25), (71.7, 109.2, .72), (71.2, 112.0, .45), (71.2, 114.4, .36)]
# The rails of the two lower stacks: open where the steps arrive and where the next flight ends on them. kade.py (koker) draws them.
RAILS = (((76.82, 118.42, BH), (76.82, 112.72, BH)), ((76.82, 119.72, BH), (76.82, 124.96, BH), (79.18, 124.96, BH), (79.18, 112.72, BH)),
         ((76.82, 112.6, 2 * BH), (76.82, 100.42, 2 * BH)), ((78.16, 112.6, 2 * BH), (79.18, 112.6, 2 * BH), (79.18, 100.42, 2 * BH)),
         ((78.16, 100.24, 3 * BH), (79.18, 100.24, 3 * BH)),
         ((78.16, 116.4, BH), (79.18, 116.4, BH)), ((78.16, 104.05, 2 * BH), (79.18, 104.05, 2 * BH)))        # and across the blind way beside a flight
slabs, stairs, pieces, doors, lamps, nooks = [], [], [], [], [], []


def s(a, b, c, d, low, t):
    slabs.append(tuple(round(v, 3) for v in ((a + b) / 2, (c + d) / 2, (b - a) / 2, (d - c) / 2, low, t)))


def plan():
    x, y = TOY
    a, w = 6.095, 1.22
    s(x - a, x + a, y - w, y + w, -1, .165)
    for q in (-1, 1):
        s(x - a, x + a, y + q * w - .05, y + q * w + .05, 0, BH)
    s(x + a - .15, x + a, y - w, y + w, 0, BH)
    s(x - a, x + a, y - w, y + w, BH - .1, BH)
    for q in (-1, 1):                                                                      # leaves of the door: hinge at the corner, swung out they lie along the box
        doors.append(("SM_WerfBakDeur", x - a + .012, y + q * 1.095, 0, PI, 2.2, 0) if q > 0 else ("SM_WerfBakDeurL", x - a + .012, y + q * 1.095, 0, PI, 2.2, 0))
    nooks.append(("bakeend", x - 3.6, y, .165, 0, 1.6))
    lamps.append((x + 1.0, y, BH - .35, 8, 1, .82, .55, 45))
    for cx, cy, n in CLIMB:
        s(cx - 1.22, cx + 1.22, cy - 6.1, cy + 6.2, -1, n * BH)                              # up to the last step of the flight that ends there
    # flight one stands in the street beside the first box; two and three on the boxes
    x0, y0 = CLIMB[0][0] - 1.22 - .64, CLIMB[0][1] + 4.6
    stairs.append((x0, y0, 0, x0, y0 - RUN, BH, WIDE))
    s(x0 - WIDE, x0 + WIDE + .10, y0 - RUN - 1.1, y0 - RUN, BH - .12, BH)                     # against the box, without a gap
    s(x0 - WIDE - .06, x0 - WIDE, y0 - RUN - 1.1, y0 - RUN, BH - .05, BH + 1.0)                 # the rails of its landing, as they are drawn
    s(x0 - WIDE, x0 + WIDE - .02, y0 - RUN - 1.13, y0 - RUN - 1.07, BH - .05, BH + 1.0)
    pieces.append(("SM_WerfKadeTrap", False, x0, y0, 0, -PI / 2))
    for k in (0, 1):
        cx, cy, n = CLIMB[k]
        top = cy - 6.18
        stairs.append((cx - .5, top + RUN, n * BH, cx - .5, top, (n + 1) * BH, WIDE))
        pieces.append(("SM_WerfKadeTrapKort", False, cx - .5, top + RUN, n * BH, -PI / 2))
    # The handrails of the flights hold him, and nobody walks in under the steps: beside them it is closed to the floor below.
    for fx, fy, fz, wall in ((x0, y0, 0, (-1,)), *((CLIMB[k][0] - .5, CLIMB[k][1] - 6.18 + RUN, CLIMB[k][2] * BH, (-1, 1)) for k in (0, 1))):
        for k in range(5):
            for q in wall:
                s(fx + q * (WIDE + .03) - .03, fx + q * (WIDE + .03) + .03, fy - RUN * (k + 1) / 5, fy - RUN * k / 5, fz - .05, fz + BH * (k + 1) / 5 + .95)
    s(x0 - WIDE, x0 + WIDE, y0 - 2.80, y0 - 2.74, 0, 1.70)
    for path in RAILS:
        for p, q in zip(path, path[1:]):
            s(min(p[0], q[0]) - .04, max(p[0], q[0]) + .04, min(p[1], q[1]) - .04, max(p[1], q[1]) + .04, p[2] - .05, p[2] + 1.05)
    for p, q in list(zip(CHUTE, CHUTE[1:]))[2:]:                                              # the chute itself, closed to the ground where he would walk through it; its end stays free
        if math.dist(q, CHUTE[-1]) < 1.0:
            continue
        n = max(1, round(math.dist(p, q) / 1.1))
        for k in range(n):
            e, f = [[p[i] + (q[i] - p[i]) * (k + o) / n for i in range(3)] for o in (0, 1)]
            d = math.dist(e[:2], f[:2]) or 1.0
            u, v = abs(f[0] - e[0]) / d, abs(f[1] - e[1]) / d
            hx, hy, top = d / 2 * u + .78 * v, d / 2 * v + .78 * u, min(e[2], f[2]) - .06
            low = top - .3 if top - .3 > .55 else -.1
            if top > .1:
                s((e[0] + f[0]) / 2 - hx, (e[0] + f[0]) / 2 + hx, (e[1] + f[1]) / 2 - hy, (e[1] + f[1]) / 2 + hy, low, top)
    pieces.extend([("SM_WerfBakHol", False, x, y, 0, PI), ("SM_WerfKoker", False, 0, 0, 0, 0)])
    # rails on the highest box, open at the chute and at the steps
    cx, cy, n = CLIMB[2]
    s(cx + 1.16, cx + 1.24, cy - 6.1, cy + 6.1, n * BH, n * BH + 1.05)
    s(cx - 1.22, cx + 1.22, cy - 6.14, cy - 6.06, n * BH, n * BH + 1.05)
    s(cx - 1.24, cx - 1.16, cy - 2.6, cy + 6.1, n * BH, n * BH + 1.05)
    s(cx - 1.24, cx - 1.16, cy - 6.1, cy - 4.5, n * BH, n * BH + 1.05)
    nooks.append(("schipkijker", cx + .2, cy - 1.0, n * BH, PI, 1.2))


plan()
if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "plek"))
    from schrijf import schrijf
    schrijf("kadeplan.py", "IslandKade.inl", "The container port: the box full of toys, the steps up the stacks and the chute down.", "kade_",
            ["inline constexpr Glide Glides[]={{\"havenkoker\",Koker,%d,7.5,false}};" % len(CHUTE), "inline constexpr double ToyX=%g,ToyY=%g,TopX=%g,TopY=%g,TopZ=%g;" % (*TOY, CLIMB[2][0], CLIMB[2][1], 3 * BH)],
            [("Slab", "Slabs", slabs), ("Stair", "Stairs", stairs), ("Waypoint", "Koker", CHUTE), ("Piece", "Pieces", pieces), ("Door", "Doors", doors), ("Lamp", "Lamps", lamps), ("Nook", "Nooks", nooks)],
            "inline constexpr Inside KadeInside{\"havenspel\",PortEdge,PortY,3.09,kade_::Slabs,%d,kade_::Stairs,%d,nullptr,0,kade_::Glides,1,kade_::Pieces,%d,kade_::Doors,%d,kade_::Lamps,%d,kade_::Nooks,%d};" % (len(slabs), len(stairs), len(pieces), len(doors), len(lamps), len(nooks)))
    text = Path(__file__).resolve().parents[2] / "Source" / "Eiland" / "IslandKade.inl"
    text.write_text(text.read_text().replace("Tools/plek/", "Tools/werf/"))
