"""The one description of the house: what is drawn and what he bumps into come from the same calls.

Local metres: x east (bay), y south, z up. Ground floor 0, first floor 5.0, roof 9.8."""
import math
from kit import Mesh, lin, minus, mix, shade

Z1, Z2 = 5.0, 9.8                  # finished floors
C0, C1 = 4.5, 9.3                  # undersides of the slabs above
# ---------------------------------------------------------------- colours (linear conversion in lin)
WALL = "#f1eee8"; WARM = "#e9e2d6"; OAK = "#b98d5f"; OAKL = "#cfae84"; WALNUT = "#6d4a31"; TEAK = "#a8713f"
FRAME = "#24272a"; STEEL = "#b9bec2"; BRASS = "#c9a35a"; SAND = "#cfc5b4"; LIME = "#d6cfc2"; ROCKC = "#b7a78f"; SLATE = "#5b5f61"
NAVY = "#22385c"; SEA = "#2f7fa8"; SKY = "#8fc3dc"; RED = "#c8342b"; ORANGE = "#e8822e"; SUN = "#f2b933"; GREEN = "#4f8a4b"; CREAM = "#efe6d4"
WARMLAMP = (1., .74, .46)


class Plan:
    def __init__(self):
        self.slabs, self.stairs, self.basins, self.glides = [], [], [], []
        self.pieces, self.doors, self.lamps, self.nooks, self.softs = [], [], [], [], []
        self.meshes = {}
        self.inside = {}

    # meshes by name: the first call decides whether it is seen from afar
    def mesh(self, name, inside=None):
        if name not in self.meshes:
            self.meshes[name] = Mesh(name)
            self.inside[name] = bool(inside)
            self.pieces.append((name, bool(inside), 0., 0., 0., 0.))
        return self.meshes[name]

    def part(self, name):
        """A mesh that is placed as a door or several times, not as a piece at the origin."""
        if name not in self.meshes:
            self.meshes[name] = Mesh(name)
        return self.meshes[name]

    def slab(self, x0, x1, y0, y1, low, top, what=""):
        x0, x1 = min(x0, x1), max(x0, x1); y0, y1 = min(y0, y1), max(y0, y1)
        self.slabs.append(((x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, low, top, what))

    # what a landing gives back, what his jump adds, how fast up at most (m/s), number for the sound
    SOFT = dict(trampoline=(.84, 2.4, 13., 0), bed=(.55, 1.5, 8.4, 1), sofa=(.5, 1.1, 7.8, 2), pouf=(.6, 1.9, 9., 3), ballen=(.3, .4, 5.4, 4), paddo=(.62, 1.3, 8.6, 5))

    def soft(self, x0, x1, y0, y1, top, kind):
        """Something he bounces on (IslandInside.h, Soft): the top of a slab that is already there."""
        self.softs.append(((x0 + x1) / 2, (y0 + y1) / 2, abs(x1 - x0) / 2, abs(y1 - y0) / 2, top, *self.SOFT[kind]))

    def couch(self, x0, x1, y0, y1, z, back="", seat=.5, high=.85, kind="sofa"):
        """A seat to bounce on, with backs on the sides named in `back` (w e n s)."""
        d = .3
        s = [x0 + (d if "w" in back else 0), x1 - (d if "e" in back else 0), y0 + (d if "n" in back else 0), y1 - (d if "s" in back else 0)]
        self.slab(*s, z, z + seat, kind)
        for side, box in (("w", (x0, x0 + d, y0, y1)), ("e", (x1 - d, x1, y0, y1)), ("n", (x0, x1, y0, y0 + d)), ("s", (x0, x1, y1 - d, y1))):
            if side in back:
                self.slab(*box, z, z + high, "back")
        self.soft(*s, z + seat, kind)

    def block(self, k, x, y, sx, sy, low, top, yaw=0., what=""):
        """Furniture: a box at a place in a room; a turned one gets its outline."""
        c, s = abs(math.cos(yaw)), abs(math.sin(yaw))
        hx, hy = (sx * c + sy * s) / 2, (sx * s + sy * c) / 2
        self.slab(x - hx, x + hx, y - hy, y + hy, low, top, what)

    def stair(self, x0, y0, z0, x1, y1, z1, half):
        self.stairs.append((x0, y0, z0, x1, y1, z1, half))

    def lamp(self, x, y, z, reach=9., power=60., col=WARMLAMP):
        self.lamps.append((x, y, z, reach, *col, power))

    def nook(self, ident, x, y, z, yaw_deg, reach=1.6):
        self.nooks.append((ident, x, y, z, math.radians(yaw_deg), reach))

    def door(self, mesh, x, y, z, yaw_deg, width, sort):
        self.doors.append((mesh, x, y, z, math.radians(yaw_deg), width, sort))

    def glide(self, ident, line, speed, lift):
        self.glides.append((ident, line, speed, lift))

    # ---------------------------------------------------------------- walls
    def wall(self, k, axis, n0, n1, a0, a1, z0, z1, opens=(), mat="Plaster", col=WALL, solid=True, b=0.):
        """Wall from a0 to a1 along the axis. opens: (a0, a1, z0, z1, 'door' or 'window')."""
        for r in minus((a0, a1, z0, z1), [o[:4] for o in opens]):
            k.ax(axis, r[0], r[1], n0, n1, r[2], r[3], mat, col, b)
        if not solid:
            return
        gaps = sorted(o for o in opens if o[4] == "door")
        cuts, at = [], a0
        for o in gaps:
            if o[0] > at + .02:
                cuts.append((at, o[0], z0))
            if o[3] < z1 - .02:
                cuts.append((o[0], o[1], o[3]))
            at = o[1]
        if at < a1 - .02:
            cuts.append((at, a1, z0))
        for c in cuts:
            if axis == "x":
                self.slab(c[0], c[1], n0, n1, c[2], z1, "wall")
            else:
                self.slab(n0, n1, c[0], c[1], c[2], z1, "wall")

    def glazing(self, k, g, axis, n, a0, a1, z0, z1, mull=0, trans=(), depth=.12, w=.055, skip=(), col=FRAME, glass="Glass", head=True):
        """Big window: dark frame, posts, rails and panes. mull: number of fields or a list of places. skip: fields left open."""
        pos = list(mull) if isinstance(mull, (list, tuple)) else [a0 + (a1 - a0) * i / max(1, mull) for i in range(1, mull)]
        edge = [a0, *pos, a1]
        h = depth / 2
        for i, a in enumerate(edge):
            q = w if 0 < i < len(edge) - 1 else w * 1.2
            c = a + (q / 2 if i == 0 else -q / 2 if i == len(edge) - 1 else 0)
            k.ax(axis, c - q / 2, c + q / 2, n - h, n + h, z0, z1, "Frame", col, .004)
        for i in range(len(edge) - 1):
            if i in skip:
                if head:
                    k.ax(axis, edge[i], edge[i + 1], n - h, n + h, z1 - w * 1.2, z1, "Frame", col, .004)
                continue
            for z, t in [(z0, 0), (z1 - w * 1.2, 0), *[(t - w / 2, 1) for t in trans]]:
                k.ax(axis, edge[i], edge[i + 1], n - h * .92, n + h * .92, z, z + (w if t else w * 1.2), "Frame", col, .004)
            zz = [z0, *trans, z1]
            for lo, hi in zip(zz, zz[1:]):
                pane(g, axis, n, edge[i], edge[i + 1], lo, hi, glass)

    def railing(self, k, g, axis, n, a0, a1, z, h=1.1, solid=True, posts=True, glass="Glass"):
        """Glass balustrade with a slim steel rail on top."""
        L = a1 - a0; c = max(1, round(L / 1.6))
        k.ax(axis, a0, a1, n - .03, n + .03, z, z + .09, "Metal", "#3a3d40", .006)
        k.ax(axis, a0, a1, n - .028, n + .028, z + h - .045, z + h, "Metal", "#8f9498", .012)
        for i in range(c):
            pane(g, axis, n, a0 + L * i / c + .012, a0 + L * (i + 1) / c - .012, z + .06, z + h - .03, glass)
        if solid:
            if axis == "x":
                self.slab(a0, a1, n - .06, n + .06, z - .1, z + h, "rail")
            else:
                self.slab(n - .06, n + .06, a0, a1, z - .1, z + h, "rail")

    # ---------------------------------------------------------------- out
    ROOMLIGHT = .7

    def game_lamps(self):
        """Lamps as the game gets them. Under a roof (the same test as IslandHome.inl) they burn by day too, and the game's night
        exposure (+.6 EV) is not taken off them: a little less power keeps white rooms from glaring at night."""
        out = []
        for L in self.lamps:
            x, y, z = L[:3]
            roof = any(s[4] > z - .4 and abs(x - s[0]) < s[2] and abs(y - s[1]) < s[3] for s in self.slabs)
            out.append((*L[:7], L[7] * (self.ROOMLIGHT if roof else 1.)))
        return out

    def inl(self):
        f = lambda v: ("%.3f" % (v + 0.)).rstrip("0").rstrip(".").replace("-0.000", "0") + ("." if float("%.3f" % v) == int(float("%.3f" % v)) else "")
        num = lambda vs: ",".join(("-" if 0 else "") + f(v) for v in vs)
        s = ["// Generated by Tools/house/build.py. Do not edit: change the layout there.",
             "#pragma once", '#include "IslandInside.h"', "", "namespace island", "{", "namespace house", "{"]

        def table(kind, name, rows):
            if rows:
                s.append("inline constexpr %s %s[]={" % (kind, name)); s.extend("    {%s}," % r for r in rows); s.append("};")
        what = {}
        rows = []
        for r in self.slabs:
            rows.append(num(r[:6]))
        table("Slab", "slabs", rows)
        table("Stair", "stairs", [num(r) for r in self.stairs])
        table("Basin", "basins", [num(r) for r in self.basins])
        for i, g in enumerate(self.glides):
            table("Waypoint", "glide%d" % i, [num(p) for p in g[1]])
        table("Glide", "glides", ['"%s",glide%d,%d,%s,%s' % (g[0], i, len(g[1]), f(g[2]), "true" if g[3] else "false") for i, g in enumerate(self.glides)])
        table("Piece", "pieces", ['"SM_%s",%s,%s' % (p[0], "true" if p[1] else "false", num(p[2:])) for p in self.pieces if p[0] in self.meshes and self.meshes[p[0]].parts])
        table("Door", "doors", ['"SM_%s",%s,%d' % (d[0], num(d[1:6]), d[6]) for d in self.doors])
        table("Lamp", "lamps", [num(r) for r in self.game_lamps()])
        table("Nook", "nooks", ['"%s",%s' % (n[0], num(n[1:])) for n in self.nooks])
        table("Soft", "softs", ["%s,%d" % (num(r[:8]), r[8]) for r in self.softs])
        pair = lambda n, a: "%s,%d" % (n, len(a)) if a else "nullptr,0"
        live = [p for p in self.pieces if p[0] in self.meshes and self.meshes[p[0]].parts]
        s += ["}", "inline constexpr Inside HouseInside{\"house\",HomeX,HomeY,HomeZ,",
              "    " + ",".join(pair("house::" + n, a) for n, a in (("slabs", self.slabs), ("stairs", self.stairs), ("basins", self.basins), ("glides", self.glides))) + ",",
              "    " + ",".join(pair("house::" + n, a) for n, a in (("pieces", live), ("doors", self.doors), ("lamps", self.lamps), ("nooks", self.nooks))) + ",nullptr,0," + pair("house::softs", self.softs) + "};", "}", ""]
        t = "\n".join(s)
        t.encode("ascii")
        return t


def pane(g, axis, n, a0, a1, z0, z1, mat="Glass"):
    if axis == "x":
        g.quad([(a0, n, z0), (a1, n, z0), (a1, n, z1), (a0, n, z1)], mat, normal=(0, 1, 0))
    else:
        g.quad([(n, a0, z0), (n, a1, z0), (n, a1, z1), (n, a0, z1)], mat, normal=(1, 0, 0))
