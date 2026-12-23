"""Painting: what a surface is made of (Mat) and the textures of a mesh, worked out texel by texel from the sculpt itself.

Every texel of the game mesh knows its place in the sculpt. There the field says which part it belongs to, which way the fine surface
faces (the normal map) and how deep it lies in a fold (the shading); the part's material says the rest. So a seam, a stripe or a
stitch is as sharp as the texture, whatever the triangles do.

Regions that can be dyed (mask R, G, B, A = TintA .. TintD in the material) hold no colour of their own but how light the dye comes
out there: 0.8 is the dye itself, less is a fold, more a worn edge.
"""
import numpy as np

import geo
from geo import ramp

DYE = 0.8
REGION = {"A": 0, "B": 1, "C": 2, "D": 3}


def lin(c):
    c = np.asarray(c, np.float32)
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4).astype(np.float32)


def srgb(c):
    c = np.clip(np.asarray(c, np.float32), 0, 1)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055).astype(np.float32)


class Mat:
    """rgb: sRGB; for a region that is dyed, (1, 1, 1) is the dye as it is. detail(P, N, o): changes the arrays in o (rgb linear, rough, metal,
    mask) for its own texels. bump(P): height in metres. wash: how dark folds get. grain: unevenness of the colour."""

    def __init__(self, rgb=(1, 1, 1), rough=0.8, metal=0.0, region=None, detail=None, bump=None, wash=1.0, grain=0.04, name=""):
        self.rgb = lin(rgb) * (DYE if region else 1.0)
        self.rough, self.metal, self.region, self.detail, self.bump, self.wash, self.grain, self.name = rough, metal, region, detail, bump, wash, grain, name

    def but(self, **kw):
        m = Mat.__new__(Mat)
        m.__dict__ = dict(self.__dict__)
        for k, v in kw.items():
            if k == "rgb":
                v = lin(v) * (DYE if kw.get("region", self.region) else 1.0)
            setattr(m, k, v)
        return m


def dab(o, i, rgb=None, rough=None, metal=None, region=False, k=1.0):
    """Paints texels i (index or boolean) of the arrays o: a colour (sRGB), or a dyed region ("A".."D"; None = not dyed)."""
    k = np.asarray(k, np.float32)
    kk = k[..., None] if k.ndim else k
    if rgb is not None:
        c = lin(rgb) * (DYE if region else 1.0)
        o["rgb"][i] = o["rgb"][i] * (1 - kk) + c * kk
    if rough is not None:
        o["rough"][i] = o["rough"][i] * (1 - k) + rough * k
    if metal is not None:
        o["metal"][i] = o["metal"][i] * (1 - k) + metal * k
    if region is not False:
        m = np.zeros(4, np.float32)
        if region:
            m[REGION[region]] = 1
        o["mask"][i] = o["mask"][i] * (1 - kk) + m * kk


# ---------------------------------------------------------------- rasterising
def raster(uv, size):
    """uv (tris, 3, 2) -> (rows, cols, triangle, barycentric) of every covered texel (row 0 = top)."""
    R, C, T, B = [], [], [], []
    X = uv[:, :, 0] * size
    Y = (1 - uv[:, :, 1]) * size
    x0 = np.maximum(np.floor(X.min(1) - 0.5), 0).astype(int)
    x1 = np.minimum(np.ceil(X.max(1) + 0.5), size - 1).astype(int)
    y0 = np.maximum(np.floor(Y.min(1) - 0.5), 0).astype(int)
    y1 = np.minimum(np.ceil(Y.max(1) + 0.5), size - 1).astype(int)
    den = (Y[:, 1] - Y[:, 2]) * (X[:, 0] - X[:, 2]) + (X[:, 2] - X[:, 1]) * (Y[:, 0] - Y[:, 2])
    owner = np.full((size, size), -1, np.int32)
    for t in np.flatnonzero(np.abs(den) > 1e-12):
        gx = np.arange(x0[t], x1[t] + 1) + 0.5
        gy = (np.arange(y0[t], y1[t] + 1) + 0.5)[:, None]
        x, y = X[t], Y[t]
        a = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / den[t]
        b = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / den[t]
        ins = (a > -1e-3) & (b > -1e-3) & (a + b < 1.001)
        if not ins.any():
            continue
        r, c = np.nonzero(ins)
        rr, cc = r + y0[t], c + x0[t]
        free = owner[rr, cc] < 0
        r, c, rr, cc = r[free], c[free], rr[free], cc[free]
        owner[rr, cc] = t
        R.append(rr)
        C.append(cc)
        T.append(np.full(len(rr), t))
        B.append(np.stack([a[r, c], b[r, c]], 1))
    B = np.concatenate(B).astype(np.float32)
    return np.concatenate(R), np.concatenate(C), np.concatenate(T), np.concatenate([B, 1 - B.sum(1, keepdims=True)], 1)


def bleed(img, cov, steps=14):
    """Grows the painted islands outwards over the gaps, and fills what is left with the mean."""
    a = img.astype(np.float32).copy()
    w = cov.astype(np.float32).copy()
    for s in range(steps):
        if w.min() > 0:
            break
        acc = np.zeros_like(a)
        ww = np.zeros_like(w)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)):
            sh = np.roll(np.roll(w, dy, 0), dx, 1)
            acc += np.roll(np.roll(a, dy, 0), dx, 1) * sh[..., None]
            ww += sh
        new = (w == 0) & (ww > 0)
        a[new] = acc[new] / ww[new][:, None]
        w[new] = 1
    if w.min() == 0:
        a[w == 0] = img[cov > 0].mean(0)
    return a


def trilinear(D, lo, vox, P):
    q = (P - lo) / vox
    n = np.array(D.shape)
    q = np.clip(q, 0, n - 1.001)
    i = q.astype(np.int32)
    f = (q - i).astype(np.float32)
    x, y, z = i.T
    fx, fy, fz = f.T
    c00 = D[x, y, z] * (1 - fx) + D[x + 1, y, z] * fx
    c10 = D[x, y + 1, z] * (1 - fx) + D[x + 1, y + 1, z] * fx
    c01 = D[x, y, z + 1] * (1 - fx) + D[x + 1, y, z + 1] * fx
    c11 = D[x, y + 1, z + 1] * (1 - fx) + D[x + 1, y + 1, z + 1] * fx
    return (c00 * (1 - fy) + c10 * fy) * (1 - fz) + (c01 * (1 - fy) + c11 * fy) * fz


class Shade:
    """How much open sky a place sees, from a coarse distance grid of everything around it."""

    def __init__(self, fields, voxel=0.008, reach=0.12):
        lo = np.min([f.bounds(0.13)[0] for f in fields], 0)
        hi = np.max([f.bounds(0.13)[1] for f in fields], 0)
        D = None
        for f in fields:
            d, lo2 = f.grid(voxel, band=reach + 0.02, lo=lo, hi=hi)
            D = d if D is None else np.minimum(D, d)
        self.D, self.lo, self.v = D, lo2, voxel

    def __call__(self, P, N, strength=1.0):
        up = np.array([0, 0, 1.0], np.float32)
        occ = np.zeros(len(P), np.float32)
        for dirk, w in ((0.0, 0.5), (0.8, 0.5)):           # straight out, and towards the sky
            d = N + up * dirk
            d = d / np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-6)
            o = np.zeros(len(P), np.float32)
            for h, a in ((0.012, 0.30), (0.025, 0.28), (0.05, 0.24), (0.10, 0.18)):
                o += a * np.clip((h - trilinear(self.D, self.lo, self.v, P + d * h + N * 0.003)) / h, 0, 1)
            occ += w * o
        return np.clip(1 - strength * occ, 0.0, 1.0)


def tangent_plane(N):
    a = np.where(np.abs(N[:, 2:3]) < 0.9, np.array([[0, 0, 1.0]]), np.array([[1.0, 0, 0]]))
    u = np.cross(a, N)
    u /= np.maximum(np.linalg.norm(u, axis=1, keepdims=True), 1e-9)
    return u, np.cross(N, u)


def bumped(P, N, fn, e=0.0005):
    u, v = tangent_plane(N)
    h0 = fn(P)
    du = (fn((P + u * e).astype(np.float32)) - h0) / e
    dv = (fn((P + v * e).astype(np.float32)) - h0) / e
    n = N - u * du[:, None] - v * dv[:, None]
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)


def surface(field, P, N, snap=True):
    """Where texels really lie on a sculpt: (point, fine normal, owner part, small-scale openness)."""
    P = P.astype(np.float32).copy()
    n = N.astype(np.float32).copy()
    e = 0.0007

    def grad(Q, d):
        g = np.stack([field.eval(Q + np.array(v, np.float32) * e) - d for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1))], 1) / e
        return g
    d = field.eval(P)
    if snap:
        for _ in range(2):
            g = grad(P, d)
            gl = np.einsum("ij,ij->i", g, g)
            step = np.clip(d / np.maximum(gl, 0.25), -0.008, 0.008)
            P -= g * step[:, None]
            d = field.eval(P)
    d, own = field.eval(P, True)
    g = grad(P, d)
    l = np.linalg.norm(g, axis=1, keepdims=True)
    ok = l[:, 0] > 0.2
    n[ok] = (g / np.maximum(l, 1e-6))[ok]
    # a surface that looks the other way belongs to another layer: keep the mesh's own normal there
    bad = np.einsum("ij,ij->i", n, N) < -0.1
    n[bad] = N[bad]
    o1 = np.clip((0.004 - field.eval(P + n * 0.004)) / 0.004, 0, 1)
    o2 = np.clip((0.010 - field.eval(P + n * 0.010)) / 0.010, 0, 1)
    return P, n, own, np.clip(1 - 0.45 * o1 - 0.55 * o2, 0, 1)


def paint_field(field, P, N, shade=None):
    """Colour, roughness, metal, mask, normal and openness of texels on a sculpt."""
    n = len(P)
    out = dict(rgb=np.zeros((n, 3), np.float32), rough=np.zeros(n, np.float32), metal=np.zeros(n, np.float32), mask=np.zeros((n, 4), np.float32),
               nrm=np.zeros((n, 3), np.float32), ao=np.ones(n, np.float32))
    for idx in geo.chunks(P):
        Q, nn, own, ao = surface(field, P[idx], N[idx])
        o = dict(rgb=np.zeros((len(Q), 3), np.float32), rough=np.zeros(len(Q), np.float32), metal=np.zeros(len(Q), np.float32), mask=np.zeros((len(Q), 4), np.float32), nrm=nn, ao=ao)
        for pi in np.unique(own):
            i = np.flatnonzero(own == pi)
            part = field.parts[pi]
            apply_mat(part["mat"], Q[i], nn[i], o, i, part.get("bump"))
        lost = ~(np.isfinite(nn).all(1) & np.isfinite(Q).all(1) & np.isfinite(o["rgb"]).all(1))          # a pattern that breaks down in a single point
        if lost.any():
            nn[lost], Q[lost] = np.nan_to_num(N[idx][lost]), P[idx][lost]
            o["rgb"][lost] = np.nan_to_num(o["rgb"][lost], nan=0.5)
            print(f"HERO   {int(lost.sum())} texels mended", flush=True)
        big = shade(Q, nn) if shade is not None else 1.0
        o["ao"] = ao * big
        for k in out:
            out[k][idx] = o[k]
    return out


def apply_mat(m, P, N, o, i, bump=None):
    s = dict(rgb=np.repeat(m.rgb[None], len(P), 0).astype(np.float32), rough=np.full(len(P), m.rough, np.float32), metal=np.full(len(P), m.metal, np.float32),
             mask=np.zeros((len(P), 4), np.float32))
    if m.region:
        s["mask"][:, REGION[m.region]] = 1
    if m.grain:
        g = geo.NOISE.fbm(P * 55.0, 2) * m.grain + geo.NOISE(P * 7.0) * m.grain * 0.6
        s["rgb"] *= (1 + g)[:, None]
    if getattr(m, "fibre", 0):                       # threads that did not take the dye the same way
        g = geo.NOISE(P * np.float32((420, 420, 210))) + 0.7 * geo.NOISE(P * np.float32((190, 190, 420)) + 5)
        s["rgb"] *= (1 + m.fibre * g)[:, None]
    if m.detail:
        m.detail(P, N, s)
    if m.wash:
        a = o["ao"][i] if np.ndim(o["ao"]) else 1.0
        k = 1 - (1 - a) * 0.55 * m.wash
        s["rgb"] *= k[:, None] if np.ndim(k) else k
    b = bump or m.bump
    if b is not None:
        o["nrm"][i] = bumped(P, N, b)
    for k in ("rgb", "rough", "metal", "mask"):
        o[k][i] = s[k]


def paint_skin(mat, P, N, shade=None):
    n = len(P)
    ao = np.ones(n, np.float32) if shade is None else shade(P, N)
    if getattr(mat, "lift", None):
        ao = ao + (1 - ao) * mat.lift(P.astype(np.float32))
    o = dict(rgb=np.zeros((n, 3), np.float32), rough=np.zeros(n, np.float32), metal=np.zeros(n, np.float32), mask=np.zeros((n, 4), np.float32), nrm=N.astype(np.float32).copy(), ao=ao)
    apply_mat(mat, P.astype(np.float32), N.astype(np.float32), o, np.arange(n))
    return o


def compose(rgb, mask, tints):
    """What the material shows: the dyes put on the albedo (linear). tints: four sRGB colours. The same sum as in M_Hero."""
    s = rgb / DYE
    t = np.stack([lin(c) for c in tints]).astype(np.float32)
    m = mask.reshape(-1, 4)
    cov = np.clip(m.sum(1, keepdims=True), 0, 1)
    dye = (m @ t) / np.maximum(m.sum(1, keepdims=True), 1e-4)
    sv = s.reshape(-1, 3)
    l = np.clip(sv.mean(1, keepdims=True), 0.05, 1.0)
    dyed = np.maximum(dye, 1e-4) ** (1 + 0.28 * (1 - l)) * sv        # in the folds a dye is deeper, not greyer
    return (rgb.reshape(-1, 3) * (1 - cov) + dyed * cov).reshape(rgb.shape)
