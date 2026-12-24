"""Reads a .bvh: names, parents, offsets (cm) and for every picture the turn of each joint in the world and where it is."""
import numpy as np


def axis(a, d):
    r = np.radians(d); c, s = np.cos(r), np.sin(r); o, l = np.zeros_like(c), np.ones_like(c)
    m = dict(X=[l, o, o, o, c, -s, o, s, c], Y=[c, o, s, o, l, o, -s, o, c], Z=[c, -s, o, s, c, o, o, o, l])[a]
    return np.stack(m, -1).reshape(d.shape + (3, 3))


def read(path, first=0, last=None):
    names, parents, off, chan, stack = [], [], [], [], []; lines = open(path).read().split("\n"); i = 0; end = False
    while not lines[i].startswith("MOTION"):
        w = lines[i].split(); i += 1
        if not w: continue
        if w[0] in ("ROOT", "JOINT"): names.append(w[1]); parents.append(stack[-1] if stack else -1); off.append([0, 0, 0]); chan.append([]); cur = len(names) - 1
        elif w[0] == "End": names.append(names[stack[-1]] + "_end"); parents.append(stack[-1]); off.append([0, 0, 0]); chan.append([]); cur = len(names) - 1
        elif w[0] == "{": stack.append(cur)
        elif w[0] == "}": stack.pop()
        elif w[0] == "OFFSET": off[cur] = [float(x) for x in w[1:4]]
        elif w[0] == "CHANNELS": chan[cur] = w[2:]
    dt = float(lines[i + 2].split()[-1]); rows = [l for l in lines[i + 3:] if l.strip()][first:last]
    D = np.array(" ".join(rows).split(), float).reshape(len(rows), -1); n = len(D); J = len(names); off = np.array(off, float)
    G = np.zeros((n, J, 3, 3)); P = np.zeros((n, J, 3)); L = np.tile(np.eye(3), (n, J, 1, 1)); k = 0
    for j in range(J):
        t = np.tile(off[j], (n, 1)); R = np.tile(np.eye(3), (n, 1, 1))
        for c in chan[j]:
            if c.endswith("position"): 
                if parents[j] < 0: t[:, "XYZ".index(c[0])] = D[:, k]
            else: R = R @ axis(c[0], D[:, k])
            k += 1
        L[:, j] = R; p = parents[j]
        if p < 0: G[:, j] = R; P[:, j] = t
        else: G[:, j] = G[:, p] @ R; P[:, j] = P[:, p] + np.einsum("nij,nj->ni", G[:, p], t)
    return dict(names=names, parents=parents, off=off, dt=dt, G=G, P=P, L=L, n=n)
