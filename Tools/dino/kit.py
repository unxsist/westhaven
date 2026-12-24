"""What every dinosaur is made with: a trunk swept along its spine, legs, a head with a mouth that opens, eyes with lids, scales.

Sculpted in units of its own (a beast is two to three units long, so the tools of Tools/hero see something of the size of a person) and written in metres:
one unit is `S` metres. It looks at -Y, its left is +X, the ground is z = 0. The joints go to Source/Eiland/IslandDinoRig.inl (table.py).
"""
import json
import math
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), "hero"), os.path.join(os.path.dirname(HERE), "pet")]
ROOT = os.path.dirname(os.path.dirname(HERE))
import asset  # noqa: E402
import geo  # noqa: E402
import paint  # noqa: E402
import studio  # noqa: E402
from geo import NOISE, ramp, smax, smin  # noqa: E402
from paint import Mat, lin  # noqa: E402
from sea import Critter, ball, mixc  # noqa: E402

F = np.float32
SIDES = (("l", 1), ("r", -1))


def v(*a):
    return np.array(a, float)


# ================================================================ scales
class Cells:
    """Scales: every point belongs to the nearest of a jittered grid of points. Gives how far inside its scale it is (0 at the groove, 1 in the middle) and a number for the scale."""

    def __init__(self, seed=3):
        r = np.random.RandomState(seed)
        self.j = r.uniform(-.33, .33, (32, 32, 32, 3)).astype(F)
        self.id = r.uniform(0, 1, (32, 32, 32)).astype(F)

    def __call__(self, Q):
        b = np.floor(Q - F(.5)).astype(np.int32)
        d1 = np.full(len(Q), 9., F)
        d2 = np.full(len(Q), 9., F)
        num = np.zeros(len(Q), F)
        for dx in (0, 1):
            for dy in (0, 1):
                for dz in (0, 1):
                    c = b + np.array((dx, dy, dz), np.int32)
                    m = c & 31
                    p = c + F(.5) + self.j[m[:, 0], m[:, 1], m[:, 2]]
                    q = Q - p
                    d = np.sqrt(np.einsum("ij,ij->i", q, q))
                    near = d < d1
                    d2 = np.where(near, d1, np.minimum(d2, d))
                    num = np.where(near, self.id[m[:, 0], m[:, 1], m[:, 2]], num)
                    d1 = np.where(near, d, d1)
        return np.clip((d2 - d1) * 1.7, 0, 1), num


CELLS = Cells()


# ================================================================ the trunk
class Trunk:
    """Rows from the tip of the tail to the back of the head: (y, z, half width, height above the line, depth below it)."""

    def __init__(self, rows, n=260, smooth=6, cell=.005, pad=.42):
        t = np.asarray(rows, float)
        seg = np.concatenate([[0], np.cumsum(np.hypot(np.diff(t[:, 0]), np.diff(t[:, 1])))])
        s = np.linspace(0, seg[-1], n)
        # Catmull-Rom through the rows, then a little smoother
        tab = []
        for k in range(5):
            m = np.gradient(t[:, k], seg)
            i = np.clip(np.searchsorted(seg, s, "right") - 1, 0, len(t) - 2)
            h = seg[i + 1] - seg[i]
            u = (s - seg[i]) / h
            a = (2 * u ** 3 - 3 * u ** 2 + 1) * t[i, k] + (u ** 3 - 2 * u ** 2 + u) * h * m[i] + (-2 * u ** 3 + 3 * u ** 2) * t[i + 1, k] + (u ** 3 - u ** 2) * h * m[i + 1]
            for _ in range(smooth):
                a[1:-1] = .25 * a[:-2] + .5 * a[1:-1] + .25 * a[2:]
            tab.append(a)
        self.s, self.n = s, n
        self.y, self.z, self.a, self.up, self.dn = tab
        self.a, self.up, self.dn = (np.maximum(q, .004) for q in (self.a, self.up, self.dn))
        ty, tz = np.gradient(self.y, s), np.gradient(self.z, s)
        l = np.hypot(ty, tz)
        self.ty, self.tz = ty / l, tz / l
        slope = np.maximum(np.abs(np.gradient(self.a, s)), np.maximum(np.abs(np.gradient(self.up, s)), np.abs(np.gradient(self.dn, s))))
        self.slow = 1 / np.sqrt(1 + np.minimum(slope, 1.6) ** 2)
        # the plane of the spine, worked out beforehand: which place along it, and how far above it
        self.lo = np.array([self.y.min() - pad, self.z.min() - pad])
        hi = np.array([self.y.max() + pad, self.z.max() + pad])
        self.cell = cell
        g = np.ceil((hi - self.lo) / cell).astype(int) + 2
        gy, gz = np.meshgrid(self.lo[0] + np.arange(g[0]) * cell, self.lo[1] + np.arange(g[1]) * cell, indexing="ij")
        T, N, E = np.zeros(gy.shape, F), np.zeros(gy.shape, F), np.zeros(gy.shape, F)
        C = np.stack([self.y, self.z], 1)
        for i in range(0, g[0], 64):
            q = np.stack([gy[i:i + 64], gz[i:i + 64]], -1).reshape(-1, 2)
            best, bt = np.full(len(q), 1e9), np.zeros(len(q))
            for k in range(0, n - 1):
                a, b = C[k], C[k + 1] - C[k]
                h = np.clip(((q - a) @ b) / (b @ b), 0, 1)
                d = ((q - a - h[:, None] * b) ** 2).sum(1)
                m = d < best
                best[m], bt[m] = d[m], k + h[m]
            cy, cz = np.interp(bt, np.arange(n), self.y), np.interp(bt, np.arange(n), self.z)
            uy, uz = np.interp(bt, np.arange(n), self.ty), np.interp(bt, np.arange(n), self.tz)
            dy, dz = q[:, 0] - cy, q[:, 1] - cz
            # forward is towards -y, so "above" is the spine's direction turned to the top
            N[i:i + 64] = (dy * uz - dz * uy).reshape(gy[i:i + 64].shape)
            E[i:i + 64] = np.abs(dy * uy + dz * uz).reshape(gy[i:i + 64].shape)
            T[i:i + 64] = bt.reshape(gy[i:i + 64].shape)
        self.T, self.N, self.E = T, N, E
        self.box = (np.array([-self.a.max(), (self.y - np.maximum(self.up, self.dn)).min(), (self.z - self.dn).min()]), np.array([self.a.max(), (self.y + np.maximum(self.up, self.dn)).max(), (self.z + self.up).max()]))

    def flat(self, P):
        """(place along the spine 0..n-1, height above it, how far past its ends)"""
        q = (P[:, 1:3] - self.lo.astype(F)) / F(self.cell)
        q = np.clip(q, 0, np.array(self.T.shape, F) - F(1.001))
        i = q.astype(np.int32)
        f = q - i
        a, b, fy, fz = i[:, 0], i[:, 1], f[:, 0], f[:, 1]
        out = []
        for G in (self.T, self.N, self.E):
            out.append((G[a, b] * (1 - fy) + G[a + 1, b] * fy) * (1 - fz) + (G[a, b + 1] * (1 - fy) + G[a + 1, b + 1] * fy) * fz)
        return out

    def __call__(self, P, grow=0.):
        t, h, e = self.flat(P)
        ix = np.arange(self.n)
        a = np.interp(t, ix, self.a).astype(F) + grow
        b = np.where(h > 0, np.interp(t, ix, self.up), np.interp(t, ix, self.dn)).astype(F) + grow
        x, z = P[:, 0] / a, h / b
        k0 = np.sqrt(x * x + z * z)
        k1 = np.sqrt((x / a) ** 2 + (z / b) ** 2)
        d = np.where(k0 < 1e-4, -np.minimum(a, b), k0 * (k0 - 1) / np.maximum(k1, 1e-6)) * np.interp(t, ix, self.slow).astype(F)
        return np.where(e > .002, np.hypot(np.maximum(d, 0), e) + np.minimum(d, 0) * .0, d).astype(F)

    def place(self, y, z):
        """The place along the spine nearest to a point."""
        return float(np.argmin((self.y - y) ** 2 + (self.z - z) ** 2))

    def point(self, t):
        ix = np.arange(self.n)
        return v(0, np.interp(t, ix, self.y), np.interp(t, ix, self.z))

    def rim(self, t, ang, lift=0.):
        """A point of the skin: angle from the top of the back in degrees, to its left positive; and which way it faces."""
        ix = np.arange(self.n)
        a, up, dn, ty, tz = (np.interp(t, ix, q) for q in (self.a, self.up, self.dn, self.ty, self.tz))
        r = math.radians(ang)
        b = up if math.cos(r) > 0 else dn
        top = v(0, tz, -ty)
        top = top if top[2] > -.2 else -top
        o = v(math.sin(r) / a, 0, 0) + top * math.cos(r) / b
        o /= np.linalg.norm(o)
        return self.point(t) + v(a * math.sin(r), 0, 0) + top * b * math.cos(r) + o * lift, o


# ================================================================ the head
class Head:
    """Rows from the back of the skull to the tip of the snout: (s, half width, top, bottom); `at` the joint, `pitch` how far the nose points up (degrees). `sq`: 2 round, 3 like a loaf."""

    def __init__(self, at, rows, pitch=0., sq=2.5):
        self.at, self.sq = np.asarray(at, float), sq
        a = math.radians(pitch)
        self.f, self.u = v(0, -math.cos(a), math.sin(a)), v(0, math.sin(a), math.cos(a))
        t = np.asarray(rows, float)
        self.s = np.linspace(t[0, 0], t[-1, 0], 120)
        tab = []
        for k in (1, 2, 3):
            q = np.interp(self.s, t[:, 0], t[:, k])
            for _ in range(10):
                q[1:-1] = .25 * q[:-2] + .5 * q[1:-1] + .25 * q[2:]
            tab.append(q)
        self.w, self.top, self.bot = tab
        g = np.maximum(np.abs(np.gradient(self.w, self.s)), np.abs(np.gradient(self.top, self.s)))
        self.slow = 1 / np.sqrt(1 + np.minimum(g, 1.8) ** 2)

    def local(self, P):
        """(along the head, up in the head)"""
        q = P - self.at.astype(F)
        return q @ self.f.astype(F), q @ self.u.astype(F)

    def world(self, x, s, z):
        return self.at + self.f * s + self.u * z + v(x, 0, 0)

    def way(self, x, s, z):
        d = self.f * s + self.u * z + v(x, 0, 0)
        return d / np.linalg.norm(d)

    def __call__(self, P):
        s, z = self.local(P)
        w, t, b = (np.interp(s, self.s, q).astype(F) for q in (self.w, self.top, self.bot))
        c, h = (t + b) / 2, np.maximum((t - b) / 2, .004)
        w = np.maximum(w, .004)
        x, y = np.abs(P[:, 0]) / w, np.abs(z - c) / h
        k = (x ** self.sq + y ** self.sq) ** (1 / self.sq)
        d = (k - 1) * np.minimum(w, h) * np.interp(s, self.s, self.slow).astype(F)
        e = np.maximum(self.s[0] - s, s - self.s[-1])
        d = np.where(e > 0, np.hypot(np.maximum(d, 0), e), d).astype(F)
        # never less than the way to the box round it: seen from afar the loaf above reckons itself too near
        q = np.maximum(np.maximum(np.abs(P[:, 0]) - F(self.w.max()), np.maximum(z - F(self.top.max()), F(self.bot.min()) - z)), e)
        return np.maximum(d, q).astype(F)

    def box(self, pad=.02):
        c = np.array([self.world(x, s, z) for x in (-self.w.max(), self.w.max()) for s in (self.s[0], self.s[-1]) for z in (self.bot.min(), self.top.max())])
        return c.min(0) - pad, c.max(0) + pad


class Mouth:
    """The head cut along its lips, the lower jaw turned open: as it is sculpted the mouth stands open, the game closes it.
    line: rows (s, z) of the lips in the space of the head; hinge (s, z)."""

    def __init__(self, head, hinge, line, gape=18., lip=.010):
        self.h, self.hinge, self.lip = head, np.asarray(hinge, float), lip
        t = np.asarray(line, float)
        self.ls = np.linspace(t[0, 0], t[-1, 0], 60)
        q = np.interp(self.ls, t[:, 0], t[:, 1])
        for _ in range(6):
            q[1:-1] = .25 * q[:-2] + .5 * q[1:-1] + .25 * q[2:]
        self.lz = q
        self.joint = head.world(0, *hinge)
        self.gape = gape
        self.R = geo.rx(gape)

    def shut(self, P):
        """Where a point of the open jaw was with the mouth shut."""
        return ((P - self.joint.astype(F)) @ self.R.astype(F)).astype(F) + self.joint.astype(F)

    def open(self, p):
        return self.R @ (np.asarray(p, float) - self.joint) + self.joint

    def turn(self, d):
        return self.R @ np.asarray(d, float)

    def above(self, P):
        s, z = self.h.local(P)
        return z - np.interp(s, self.ls, self.lz).astype(F)

    def parts(self, P, both=False):
        Q = self.shut(P)
        hu, hl = self.h(P), self.h(Q)
        u = smax(hu, -self.above(P), self.lip)
        l = smax(smax(hl, self.above(Q), self.lip), F(self.hinge[0] - .035) - self.h.local(Q)[0], .02)      # behind the hinge there is no jaw
        return (u, l, hu, hl) if both else (u, l)

    def __call__(self, P):
        u, l = self.parts(P)
        return smin(u, l, .012)

    def box(self, pad=.02):
        lo, hi = self.h.box(pad)
        c = np.array([self.open(self.h.world(x, s, z)) for x in (-.2, .2) for s in (self.hinge[0] - .06, self.h.s[-1]) for z in (self.h.bot.min(), 0)])
        return np.minimum(lo, c.min(0) - pad), np.maximum(hi, c.max(0) + pad)

    def jaw(self, P, soft=.012):
        """How much a point follows the lower jaw."""
        u, l = self.parts(P)
        s, z = self.h.local(P)
        r = np.maximum(s - F(self.hinge[0]), 0)
        soft = soft + .30 * np.maximum(.07 - r, 0)
        return ramp(u - l, -soft, soft) * ramp(s, self.hinge[0] - .05, self.hinge[0] + .05)

    def inside(self, P):
        """How deep in the mouth a point of the skin lies (0 at the lips)."""
        u, l, hu, hl = self.parts(P, True)
        s, _ = self.h.local(P)
        return np.where(l < u, -hl, -hu) * (s > self.hinge[0] - .01), s


# ================================================================ a beast
class Beast:
    def __init__(self, name, S, trunk, size=2048):
        self.name, self.S, self.trunk = name, S, trunk
        self.C = Critter()
        self.limbs = []
        self.size = size
        self.head = None
        self.mouth = None
        self.special = []         # (fn(P) -> weight 0..1, bone)
        self.info = {}

    # ---- the skeleton
    def spine(self, back, front, head_at, soft=.5):
        """back, front: names with the point (y, z) near which their joint lies; the first of back is the root."""
        T = self.trunk
        self.root = back[0][0]
        self.rootT = T.place(*back[0][1])
        self.C.bone(self.root, None, T.point(self.rootT))
        self.frontT, self.backT = [], []
        p = self.root
        for n, at in front:
            t = T.place(*at)
            self.C.bone(n, p, T.point(t))
            self.frontT.append((n, t))
            p = n
        self.C.bone("head", p, head_at)
        self.headT = T.place(head_at[1], head_at[2])
        p = self.root
        for n, at in back[1:]:
            t = T.place(*at)
            self.C.bone(n, p, T.point(t))
            self.backT.append((n, t))
            p = n
        self.soft = soft

    def limb(self, names, parent, pts, radii, reach=.05, tau=.016):
        """A leg or an arm: bone names with their joints, the last point is its end. Bones on both sides: names without _l/_r."""
        for e, q in SIDES:
            P = [np.asarray(p, float) * v(q, 1, 1) for p in pts]
            up = parent
            for n, a in zip(names, P):
                self.C.bone(f"{n}_{e}", up, a)
                up = f"{n}_{e}"
            self.limbs.append(dict(names=[f"{n}_{e}" for n in names], P=P, r=radii, side=q, reach=reach, tau=tau))

    def bone(self, name, parent, at):
        self.C.bone(name, parent, at)

    def weights(self, V):
        P = np.asarray(V, F)
        ix = self.C.i
        t = self.trunk.flat(P)[0].astype(float)
        W = np.zeros((len(P), len(self.C.names)))
        fr = self.frontT + [("head", self.headT)]
        # forward of the root, then behind it
        prev, last = self.root, self.rootT
        cum = np.ones(len(P))
        for k, (n, a) in enumerate(fr):
            nxt = fr[k + 1][1] if k + 1 < len(fr) else a + (a - last)
            s = self.soft * min(a - last, nxt - a)
            c = ramp(t, a - s, a + s)
            W[:, ix[prev]] += cum - c
            cum, prev, last = c, n, a
        W[:, ix[prev]] += cum
        prev, last, cum = self.root, self.rootT, np.ones(len(P))
        back = np.zeros((len(P), len(self.C.names)))
        for k, (n, a) in enumerate(self.backT):
            nxt = self.backT[k + 1][1] if k + 1 < len(self.backT) else 0.
            s = self.soft * min(last - a, max(a - nxt, 4.))
            c = ramp(-t, -a - s, -a + s)
            back[:, ix[prev]] += cum - c
            cum, prev, last = c, n, a
        back[:, ix[prev]] += cum
        W = np.where((t < self.rootT)[:, None], back, W)
        if self.head is not None:
            # all of the skull goes with the head, the throat bends
            s, z = self.head.local(P)
            k = ramp(s, self.headin[0], self.headin[1]) * (self.head(P) < .06)
            W *= (1 - k)[:, None]
            W[:, ix["head"]] += k
        if self.mouth is not None:
            j = self.mouth.jaw(P) * W[:, ix["head"]] * (np.abs(P[:, 0]) < .4)
            W[:, ix["head"]] -= j
            W[:, ix["jaw"]] += j
        d0 = self.trunk(P)
        near = [np.min([geo.capsule(P, a, b, ra, rb) for a, b, ra, rb in zip(L["P"][:-1], L["P"][1:], L["r"][:-1], L["r"][1:])], 0) for L in self.limbs]
        for li, L in enumerate(self.limbs):
            D = np.stack([geo.capsule(P, a, b, ra, rb) for a, b, ra, rb in zip(L["P"][:-1], L["P"][1:], L["r"][:-1], L["r"][1:])], 1)
            k = ramp(d0 - D.min(1), -L["reach"], L["reach"] * .7) * ramp(P[:, 0] * L["side"], -.01, .03)
            low = L["P"][0][2] - .02
            k = np.maximum(k, ramp(-P[:, 2], -low + .10, -low + .20) * (D.min(1) < .07) * (P[:, 0] * L["side"] > 0)) if L.get("all", True) else k
            # a hind foot does not go along with the arm
            for lj, M in enumerate(self.limbs):
                if lj != li and M["side"] == L["side"]:
                    k = k * ramp(near[lj] - near[li], -.02, .03)
            s = np.exp(-(D - D.min(1, keepdims=True)) / L["tau"])
            s /= s.sum(1, keepdims=True)
            W *= (1 - k)[:, None]
            for j, n in enumerate(L["names"]):
                W[:, ix[n]] += k * s[:, j]
        for fn, n in self.special:
            k = fn(P)
            W *= (1 - k)[:, None]
            W[:, ix[n]] += k
        W = np.maximum(W, 0)
        return W / np.maximum(W.sum(1, keepdims=True), 1e-9)

    def legs(self, P):
        """1 on the legs and the arms, 0 on the trunk; for the colours."""
        d0 = self.trunk(P)
        k = np.zeros(len(P), F)
        for L in self.limbs:
            d = np.full(len(P), 9., F)
            for a, b, ra, rb in zip(L["P"][:-1], L["P"][1:], L["r"][:-1], L["r"][1:]):
                d = np.minimum(d, geo.capsule(P, a, b, ra, rb))
            k = np.maximum(k, ramp(d0 - d, -.03, .05))
        return k

    # ---- eyes
    def eyes(self, A, x, s, z, R, look=55., up=6., iris=(.93, .60, .10), rim=(.30, .14, .03), lid=None, pupil=.50, slit=1., gap=22., roll=12., disc=.70):
        """Both eyes with an upper lid. look: how far to the side they look (degrees from straight ahead)."""
        H = self.head
        self.info["eye"] = [round(float(q) * self.S, 4) for q in H.world(x, s, z)]
        for e, q in SIDES:
            self.bone(f"eye_{e}", "head", H.world(q * x, s, z))
            self.bone(f"lid_{e}", "head", H.world(q * x, s, z))
        for e, q in SIDES:
            c = H.world(q * x, s, z)
            g = math.radians(look)
            d = H.way(q * math.sin(g), math.cos(g) * math.cos(math.radians(up)), math.sin(math.radians(up)))
            side = np.cross(d, H.u)
            side /= np.linalg.norm(side)
            top = np.cross(side, d)
            r_ = math.radians(roll) * q          # the lid hangs lower at the outside: a friendly look
            lside, ltop = side * math.cos(r_) - top * math.sin(r_), top * math.cos(r_) + side * math.sin(r_)

            self.info.setdefault("lid", {})[e] = [round(float(q_), 5) for q_ in lside]
            self.info["lidturn"] = gap + 38.

            def ball_paint(P, N, o, c=c, d=d, side=side, top=top):
                n = (P - c.astype(F)) / F(R)
                a, b, f = n @ side.astype(F), n @ top.astype(F), n @ d.astype(F)
                a, b = a * F(.70 / disc), b * F(.70 / disc)              # disc: how much of the ball the iris fills; animals with fur hardly show any white
                r = np.hypot(a, b)
                o["rgb"][:] = lin((.90, .88, .82))
                mixc(o, (.80, .62, .50), ramp(r, .72, .98) * .5)
                spokes = NOISE(np.stack([np.arctan2(a, b) * 9, r * 3, r * 0], 1).astype(F))
                k = 1 - ramp(r, .70, .735)
                mixc(o, iris, k * (f > 0))
                o["rgb"] *= (1 + .35 * spokes * k * (r > .3))[:, None]
                mixc(o, tuple(min(1., i * 1.25 + .10) for i in iris), np.exp(-((r - .50) / .07) ** 2) * .5 * (f > 0))
                mixc(o, rim, np.exp(-((r - .71) / .05) ** 2) * .9 * (f > 0))
                pr = np.hypot(a / slit, b)
                mixc(o, (.015, .012, .02), (1 - ramp(pr, pupil - .03, pupil + .03)) * (f > 0))
                hl = np.exp(-(((a * q + .20) / .13) ** 2 + ((b - .30) / .13) ** 2) ** 2)
                mixc(o, (1., 1., 1.), hl * (f > 0))
                hl = np.exp(-(((a * q - .22) / .07) ** 2 + ((b + .26) / .07) ** 2) ** 2)
                mixc(o, (1., 1., 1.), hl * .5 * (f > 0))
                o["rough"][:] = .07
            V, Q = ball(c, R, 36, 24)
            A.skin(V, Q, self.C.one(V, f"eye_{e}"), Mat((1, 1, 1), .07, detail=ball_paint, grain=0., wash=0.), density=2.4)
            # the lid: a piece of a slightly larger ball that lies under the brow and comes down over the eye
            nu, nv = 26, 14
            u_, v_ = np.meshgrid(np.linspace(-1.62, 1.62, nu), np.linspace(math.radians(gap), math.radians(gap + 92), nv), indexing="ij")
            def shell(rad):
                D_ = np.cos(v_)[..., None] * (np.cos(u_)[..., None] * d + np.sin(u_)[..., None] * lside) + np.sin(v_)[..., None] * ltop
                return (c + rad * D_).reshape(-1, 3)
            Vo, Vi = shell(R * 1.10), shell(R * 1.03)
            idx = np.arange(nu * nv).reshape(nu, nv)
            Qo = np.stack([idx[:-1, :-1].ravel(), idx[1:, :-1].ravel(), idx[1:, 1:].ravel(), idx[:-1, 1:].ravel()], 1)
            n0 = np.cross(Vo[Qo[0, 1]] - Vo[Qo[0, 0]], Vo[Qo[0, 2]] - Vo[Qo[0, 0]])
            if n0 @ (Vo[Qo[0, 0]] - c) < 0:
                Qo = Qo[:, ::-1]
            m = nu * nv
            edge = [(idx[i, 0], idx[i + 1, 0]) for i in range(nu - 1)] + [(idx[nu - 1, j], idx[nu - 1, j + 1]) for j in range(nv - 1)] + [(idx[i + 1, nv - 1], idx[i, nv - 1]) for i in range(nu - 1)] + [(idx[0, j + 1], idx[0, j]) for j in range(nv - 1)]
            rimq = np.array([(a, b, b + m, a + m) for a, b in edge])
            n1 = np.cross(Vo[rimq[0, 1]] - Vo[rimq[0, 0]], np.concatenate([Vo, Vi])[rimq[0, 2]] - Vo[rimq[0, 0]])
            out = (Vo[rimq[0, 0]] - (c + R * d * .9))
            if n1 @ out > 0 and True:
                pass
            V = np.concatenate([Vo, Vi])
            Q = np.concatenate([Qo, Qo[:, ::-1] + m, rimq, rimq[:, ::-1]])
            A.skin(V, Q, self.C.one(V, f"lid_{e}"), lid, density=1.1)

    # ---- hard, round things: horns, claws, teeth, plates
    def hard(self, A, field, bone, voxel, tris, density=1., keep=0.):
        A.sculpt(field, voxel, tris, density=density, weights=(lambda P: self.C.one(P, bone)) if isinstance(bone, str) else bone, keep=keep)

    # ---- out of the workshop
    def write(self, A, out, lods=(.42, .15, .05)):
        S = self.S
        for m in (A.mesh,):
            m["V"] = m["V"] * S
        os.makedirs(out, exist_ok=True)
        f = lambda s: os.path.join(out, A.name + s)  # noqa: E731
        asset.save_image(f("_col.jpg"), paint.srgb(A.img["rgb"]), q=93)
        asset.save_image(f("_orm.jpg"), A.img["orm"], q=92)
        asset.save_image(f("_nrm.png"), A.img["nrm"])
        asset.save_image(f("_mask.png"), np.zeros((16, 16, 4), F))
        m = A.mesh
        asset.write_glb(f(".glb"), m, None)
        files = []
        for i, k in enumerate(lods, 1):
            asset.write_glb(f(f"_lod{i}.glb"), asset.lod(m, int(len(m["tri"]) * k)), None)
            files.append(A.name + f"_lod{i}.glb")
        lo, hi = m["V"].min(0), m["V"].max(0)
        C = self.C
        side = dict(id=A.name, kind="dino", tris=len(m["tri"]), size=A.size, lods=files, low=lo.round(4).tolist(), high=hi.round(4).tolist(),
                    bones=[[n, -1 if C.parent[n] is None else C.i[C.parent[n]], *[round(float(q) * S, 5) for q in C.J[n]]] for n in C.names], soles={k: [round(float(q) * S, 5) for q in w] for k, w in self.info.get("soles", {}).items()},
                    info={k: w for k, w in self.info.items() if k != "soles"})
        with open(f(".json"), "w") as fh:
            json.dump(side, fh, indent=1)
        np.savez_compressed(os.path.join(asset.work(out), A.name + "_mesh.npz"), V=m["V"], tri=m["tri"], UV=m["UV"], N=m["N"], W=m["W"])
        print(f"DINO {A.name}: {len(m['tri'])} triangles, {len(C.names)} bones, {(hi - lo).round(2)} m", flush=True)


# ================================================================ parts that every beast has
def socket(fld, B, m, x, s, z, R, look=50., brow=(.026, .046, .016), browat=(-.018, .0, .042), browturn=(-10, 14), ringr=.0080):
    """The hollow for the eye, its rim, and a brow over it."""
    H = B.head
    for q in (1, -1):
        e = H.world(q * x, s, z)
        if brow:
            fld.ell(H.world(q * (x + browat[0]), s + browat[1], z + browat[2]), brow, m, R=geo.rx(browturn[0]) @ geo.rz(q * browturn[1]), k=.030)
        fld.add(lambda P, e=e: geo.sphere(P, e, R * .97), e - R * 1.2, e + R * 1.2, m, k=.010, cut=True)
        g = math.radians(look)
        d = H.way(q * math.sin(g), math.cos(g), .08)
        x_ = np.cross((0, 0, 1), d)
        x_ /= np.linalg.norm(x_)
        fld.ring(e + d * R * .24, R * 1.09, ringr, m, R=np.stack([x_, np.cross(d, x_), d], 1), k=.012)


def pillar(A, B, fld, m, limb, radii, foot=.085, toes=3, bulge=None, nail=((.80, .74, .60), (.52, .44, .34)), bone="foot", voxel=.0045, spread=.85, nails=360):
    """A leg like a pillar, with nails: elephants' feet."""
    for e, q in SIDES:
        L = [np.array(p, float) * (q, 1, 1) for p in limb]
        for i in range(len(L) - 2):
            fld.cap(L[i], L[i + 1], radii[i], radii[i + 1], m, k=.05)
        if bulge:
            c, r, turn = bulge
            fld.ell(np.array(c) * (q, 1, 1), r, m, R=geo.rx(turn), k=.06)
        f = L[-1]
        fld.cap(L[-2], f + (0, 0, foot * .30), radii[-2], foot * .92, m, k=.03)
        fld.add(lambda P, f=f: np.maximum(geo.ellipsoid(P, f + (0, -foot * .18, foot * .10), (foot * 1.10, foot * 1.28, foot * 1.00)), .004 - P[:, 2]), f - foot * 1.5, f + foot * 1.6, m, k=.025)
        N = geo.Field()
        for i in range(toes):
            a = (i - (toes - 1) / 2) * spread * 1.5 / max(toes - 1, 1)
            d = np.array([math.sin(a), -math.cos(a), 0])
            c = f + d * (foot * 1.15, foot * 1.33, 0) + (0, -foot * .10, foot * .22)
            nm = horn(nail[0], nail[1], (0, 0, -1), c + (0, 0, foot * .3), foot * .6)
            N.add(lambda P, c=c, a=a: np.maximum(geo.ellipsoid(P, c, (foot * .34, foot * .22, foot * .36), R=geo.rz(math.degrees(a))), .003 - P[:, 2]), c - foot * .5, c + foot * .5, nm)
        B.hard(A, N, f"{bone}_{e}", voxel, nails)


# ================================================================ skin
def hide(beast, colour, size=.018, fine=.008, belly=None, groove=.42, depth=.0016, rough=.62, wrinkle=.0016, face=None):
    """The skin of a beast. colour(P, N, o, t, h): paints o['rgb']; t the place along the spine (0..1), h the height above it as a part of its own half.
    size, fine: scales on the back and on the belly, the face and the feet."""
    T = beast.trunk
    q1, q2 = F(1 / size), F(1 / fine)

    def place(P):
        t, h, _ = T.flat(P)
        ix = np.arange(T.n)
        k = h / np.where(h > 0, np.interp(t, ix, T.up), np.interp(t, ix, T.dn)).astype(F)
        return t / T.n, np.clip(k, -1.6, 1.6)

    def coarse(P):
        """1 where the scales are large: the back and the flanks, not the belly, the face and the feet."""
        t, h = place(P)
        k = ramp(h, -.35, .25) * ramp(P[:, 2], .06, .22)
        if beast.head is not None:
            s, _ = beast.head.local(P)
            k = k * (1 - ramp(s, -.10, .03))
        return k

    def warp(P):
        return P + F(.35 * size) * np.stack([NOISE(P * F(.6 / size) + 3), NOISE(P * F(.6 / size) + 11), NOISE(P * F(.6 / size) + 23)], 1)

    def bump(P):
        k = coarse(P)
        out = np.zeros(len(P), F)
        big, small = k > .02, k < .98
        if big.any():
            d, _ = CELLS(P[big] * q1)
            out[big] += k[big] * F(depth) * np.minimum(d * 2.2, 1.) ** F(.6)
        if small.any():
            d, _ = CELLS(P[small] * q2)
            out[small] += (1 - k[small]) * F(depth * fine / size * 1.1) * np.minimum(d * 2.2, 1.) ** F(.6)
        # folds: long and soft, across the neck and the joints
        w = NOISE(P * F((7, 26, 11)) + 4 + NOISE(P * F(5))[:, None])
        out -= F(wrinkle) * np.exp(-(w / F(.16)) ** 2) * (.4 + .6 * NOISE.fbm(P * F(3.1), 2) ** 2)
        return out

    def skin(P, N, o):
        t, h = place(P)
        colour(P, N, o, t, h)
        k = coarse(P)
        d1, n1 = CELLS(P * q1)
        d2, n2 = CELLS(P * q2)
        num, d = np.where(k > .5, n1, n2), np.where(k > .5, d1, d2)
        gr = ramp(d, .0, .30)
        o["rgb"] *= (1 - groove * (1 - gr) * (.22 + .78 * k))[:, None] * (1 + (num - .5) * (.07 + .29 * k))[:, None]
        big = NOISE.fbm(P * F(4.3) + 9, 3)
        o["rgb"] *= (1 + .13 * big)[:, None]
        o["rough"][:] = rough + .10 * (1 - gr) + .06 * big - .05 * num
    m = Mat((1, 1, 1), rough, detail=skin, bump=bump, grain=.02, wash=1.0)
    m.place, m.warp = place, warp
    return m


def mouthy(beast, m, inner=(.86, .44, .42), deep=(.45, .12, .14)):
    """Paints the inside of the mouth over a skin."""
    M = beast.mouth
    old, b = m.detail, m.bump

    def paint_(P, N, o):
        old(P, N, o)
        near = np.flatnonzero((np.abs(P - M.joint.astype(F)) < .8).all(1))
        if not len(near):
            return
        d, s = M.inside(P[near])
        k = np.zeros(len(P), F)
        k[near] = ramp(d, .009, .020)
        mixc(o, inner, k)
        k[near] *= ramp(-(s - F(M.hinge[0])), -.16, -.03)
        mixc(o, deep, k)
        k[near] = ramp(d, .009, .020)
        o["rough"][:] = o["rough"] * (1 - k) + .26 * k
    m.detail = paint_
    m.bump = lambda P: b(P) * (1 - ramp(M.inside(P)[0], .003, .010)).astype(F)
    return m


def horn(rgb=(.93, .86, .70), tip=(.55, .42, .30), axis=None, a=None, L=.1, rough=.42):
    """Horn, claw or beak: rings across it, darker to the tip."""
    a, axis = np.asarray(a, F), np.asarray(axis, F) / max(np.linalg.norm(axis), 1e-9)

    def p(P, N, o):
        s = (P - a) @ axis.astype(F) / F(L)
        o["rgb"][:] = lin(rgb)
        mixc(o, tip, ramp(s, .45, 1.05) * .85)
        g = NOISE(np.stack([s * 26 + NOISE(P * F(14)), P[:, 0] * 0, P[:, 0] * 0], 1).astype(F))
        o["rgb"] *= (1 + .10 * g + .06 * NOISE.fbm(P * F((60, 60, 60)), 2))[:, None]
        o["rough"][:] = rough + .08 * g
    return Mat((1, 1, 1), rough, detail=p, bump=lambda P: F(.0012) * NOISE(np.stack([(P - a) @ axis.astype(F) / F(L) * 26 + NOISE(P * F(14)), P[:, 0] * 0, P[:, 0] * 0], 1).astype(F)), grain=.02, wash=.8)


def wrap(A, reach=.06, voxel=.012):
    """Shade from everything around it."""
    fs = [p["field"] for p in A.pieces if p["field"]]
    S = paint.Shade(fs, voxel=voxel, reach=reach)
    A.shade = lambda P, N: .42 + .58 * S(P, N)


# ================================================================ pictures
def pose(z, bones, turn, S=1.):
    """The mesh bent: turn {bone: (pitch, roll, yaw) degrees}."""
    import rig
    C = Critter()
    for n, p, x, y, q in bones:
        C.bone(n, None if p < 0 else bones[p][0], (x, y, q))
    return rig.skin(z["V"], z["W"], C.pose(turn))


def look(out, name, shots, turn=None, res=(900, 600), tag="", samples=24, boy=None, floor=True):
    """The finished mesh with its textures; boy: where a boy of 1.30 m stands beside it."""
    import bpy
    import proof
    studio.reset()
    proof._parts.clear()
    z = np.load(os.path.join(out, "work", name + "_mesh.npz"))
    side = json.load(open(os.path.join(out, name + ".json")))
    V = z["V"] if not turn else pose(z, side["bones"], turn)
    ob = studio.mesh("a", V, z["tri"], uv=z["UV"].reshape(-1, 2), mats=[proof.material(out, name, [(.5, .5, .5)] * 4)])
    if not turn:
        ob.data.normals_split_custom_set_from_vertices([tuple(x) for x in z["N"].tolist()])
    if boy is not None:
        for c, r, col in (((0, 0, .35), (.12, .10, .35), (.1, .2, .5)), ((0, 0, .82), (.16, .11, .24), (.8, .1, .08)), ((0, 0, 1.17), (.12, .13, .14), (.8, .55, .4))):
            B, Q = ball(np.zeros(3), 1., 20, 14)
            studio.mesh("b", B * r + c + np.asarray(boy), Q, mats=[studio.clay(col)])
    files = []
    for i, (target, dist, az, el) in enumerate(shots):
        p = os.path.join(out, "work", f"look_{name}{tag}_{i}.jpg")
        studio.shoot(p, target, dist, az=az, el=el, lens=50, res=res, samples=samples, bg=(.62, .76, .95), ground=floor)
        files.append(p)
    del bpy
    return files
