"""Reads the marks of a .c3d (metres), by name. Missing ones are nan."""
import struct
import numpy as np


def read(path):
    b = open(path, "rb").read(); pb = (b[0] - 1) * 512; par = {}; groups = {}
    n_pts, _, first, last = struct.unpack("<HHHH", b[2:10]); scale, = struct.unpack("<f", b[12:16]); data, aper = struct.unpack("<HH", b[16:20]); rate, = struct.unpack("<f", b[20:24]); analog, = struct.unpack("<H", b[4:6])
    p = pb + 4; items = []
    while p < len(b):
        nl = struct.unpack("b", b[p:p + 1])[0]; gid = struct.unpack("b", b[p + 1:p + 2])[0]
        if nl == 0 or gid == 0: break
        nl = abs(nl); name = b[p + 2:p + 2 + nl].decode("latin1"); q = p + 2 + nl; nxt, = struct.unpack("<h", b[q:q + 2])
        if gid < 0: groups[-gid] = name
        else:
            t, nd = struct.unpack("bB", b[q + 2:q + 4]); dims = list(b[q + 4:q + 4 + nd]); d = q + 4 + nd; cnt = int(np.prod(dims)) if dims else 1
            if t == -1: v = [b[d + k * dims[0]:d + (k + 1) * dims[0]].decode("latin1").strip() for k in range(cnt // max(1, dims[0]))] if len(dims) > 1 else b[d:d + cnt].decode("latin1").strip()
            else: v = np.frombuffer(b, {1: "i1", 2: "<i2", 4: "<f4"}[t], cnt, d).tolist()
            items.append((gid, name, v))
        if nxt == 0: break
        p = q + nxt
    for g, n, v in items: par[(groups.get(g, "?") + ":" + n).upper()] = v
    N = last - first + 1; o = (data - 1) * 512; f = scale < 0; row = n_pts * 4 + analog
    A = np.frombuffer(b, "<f4" if f else "<i2", min(N * row, (len(b) - o) // (4 if f else 2)), o); N = len(A) // row; A = A[:N * row].reshape(N, row)[:, :n_pts * 4].reshape(N, n_pts, 4).astype(float)
    X = A[..., :3] * (1 if f else scale); X[A[..., 3] < 0] = np.nan; X[np.all(X == 0, -1)] = np.nan
    lab = par.get("POINT:LABELS", []) + par.get("POINT:LABELS2", []); u = par.get("POINT:UNITS", ["mm"]); k = .001 if "mm" in str(u) else 1.
    return dict(rate=rate, names=lab, X=X * k, i={n: j for j, n in enumerate(lab)})
