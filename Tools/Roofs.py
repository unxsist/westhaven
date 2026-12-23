"""Measure the roofs of the library's buildings, on the Windows PC:

  blender -b --python Tools/Roofs.py -- C:/ttd/export C:/westhaven/work/roofs.json

For every model: up to four nested blocks that follow its shape (a podium, a tower on it, a
crown), and the largest flat deck on top. Everything in metres, in the game's own axes."""
import glob, json, os, struct, sys
import numpy as np

SRC, OUT = sys.argv[-2:]
CELL = .5
KIND = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def load(path):
    raw = open(path, "rb").read()
    n = struct.unpack_from("<I", raw, 12)[0]
    head = json.loads(raw[20:20 + n])
    body = raw[20 + n + 8:]
    def read(i):
        a = head["accessors"][i]; v = head["bufferViews"][a["bufferView"]]
        t = np.dtype(KIND[a["componentType"]]); w = WIDE[a["type"]]
        at = v.get("byteOffset", 0) + a.get("byteOffset", 0); step = v.get("byteStride", 0) or t.itemsize * w
        if step == t.itemsize * w:
            return np.frombuffer(body, t, a["count"] * w, at).reshape(-1, w)
        return np.stack([np.frombuffer(body, t, w, at + k * step) for k in range(a["count"])])
    out = []
    def walk(i, m):
        node = head["nodes"][i]
        if "matrix" in node:
            m = m @ np.array(node["matrix"]).reshape(4, 4).T
        else:
            t = np.eye(4); t[:3, 3] = node.get("translation", [0, 0, 0])
            x, y, z, w = node.get("rotation", [0, 0, 0, 1])
            r = np.eye(4)
            r[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
            s = np.diag(list(node.get("scale", [1, 1, 1])) + [1])
            m = m @ t @ r @ s
        if "mesh" in node:
            for p in head["meshes"][node["mesh"]]["primitives"]:
                if "KHR_draco_mesh_compression" in p.get("extensions", {}):
                    raise RuntimeError("draco")
                v = read(p["attributes"]["POSITION"]).astype(np.float64)
                v = (m[:3, :3] @ v.T).T + m[:3, 3]
                f = read(p["indices"]).reshape(-1, 3).astype(np.int64) if "indices" in p else np.arange(len(v)).reshape(-1, 3)
                out.append(v[f][:, :, [0, 2, 1]])
        for c in node.get("children", []):
            walk(c, m)
    for i in head["scenes"][head.get("scene", 0)]["nodes"]:
        walk(i, np.eye(4))
    return np.concatenate(out)


def heights(tri):
    lo = tri.reshape(-1, 3).min(0); hi = tri.reshape(-1, 3).max(0)
    w, h = int(np.ceil((hi[0] - lo[0]) / CELL)) + 1, int(np.ceil((hi[1] - lo[1]) / CELL)) + 1
    grid = np.zeros((h, w))
    a, b, c = tri[:, 0], tri[:, 1], tri[:, 2]
    area = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (b[:, 1] - a[:, 1]) * (c[:, 0] - a[:, 0])
    for t, d in zip(tri[np.abs(area) > 1e-5], area[np.abs(area) > 1e-5]):
        p = (t[:, :2] - lo[:2]) / CELL
        x0, y0 = np.floor(p.min(0)).astype(int); x1, y1 = np.ceil(p.max(0)).astype(int)
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        qx, qy = xs + .5, ys + .5
        dd = d / CELL / CELL
        u = ((p[1, 0] - qx) * (p[2, 1] - qy) - (p[1, 1] - qy) * (p[2, 0] - qx)) / dd
        v = ((p[2, 0] - qx) * (p[0, 1] - qy) - (p[2, 1] - qy) * (p[0, 0] - qx)) / dd
        k = 1 - u - v
        ok = (u >= -1e-6) & (v >= -1e-6) & (k >= -1e-6) & (xs < w) & (ys < h)
        if not ok.any():
            continue
        z = (u * t[0, 2] + v * t[1, 2] + k * t[2, 2])[ok]
        np.maximum.at(grid, (ys[ok], xs[ok]), z)
    return grid, lo


def bounds(mask):
    # Ignore the last odd cells on each side: gutters, flagpoles and awnings.
    need = max(1, int(mask.sum() * .004))
    cols, rows = np.cumsum(mask.sum(0)), np.cumsum(mask.sum(1))
    x0, x1 = np.searchsorted(cols, need), np.searchsorted(cols, cols[-1] - need)
    y0, y1 = np.searchsorted(rows, need), np.searchsorted(rows, rows[-1] - need)
    return x0, y0, x1 + 1, y1 + 1


def blocks(grid):
    out, base, top = [], .9, grid.max()
    while len(out) < 4:
        mask = grid > base
        if mask.sum() < 8:
            break
        box = bounds(mask); size = (box[2] - box[0]) * (box[3] - box[1])
        level = base
        for z in np.arange(base + .25, top + .25, .25):
            m = grid > z
            if m.sum() < 8:
                break
            b = bounds(m)
            if (b[2] - b[0]) * (b[3] - b[1]) < .72 * size or m.sum() < .3 * mask.sum():
                break
            level = z
        # The height of this block: what most of its own roof reaches.
        own = grid[mask & (grid <= level + .3)]
        roof = np.percentile(own, 85) if own.size > 8 else level + .25
        out.append((box, float(max(min(roof, level + .3), base + .2))))
        base = level + .3
    return out


def deck(grid):
    best = (0, 0, 0, 0)
    for z in sorted(set(np.round(grid[grid > 2.5] * 5) / 5)):
        flat = np.abs(grid - z) < .28
        if flat.sum() < 30:
            continue
        # The largest square of flat roof with nothing standing in it.
        run = np.zeros(grid.shape, int)
        for j in range(grid.shape[0]):
            for i in range(grid.shape[1]):
                if flat[j, i]:
                    run[j, i] = 1 + (min(run[j - 1, i], run[j, i - 1], run[j - 1, i - 1]) if i and j else 0)
        n = run.max()
        if n * CELL >= 3. and (min(n, 30) * (1. + .5 * z / grid.max())) > best[0]:
            j, i = np.unravel_index(run.argmax(), run.shape)
            # Of equally large squares take the middle one.
            js, is_ = np.nonzero(run == n); m = len(js) // 2; j, i = js[m], is_[m]
            patch = grid[j - n + 1:j + 1, i - n + 1:i + 1]
            best = (min(n, 30) * (1. + .5 * z / grid.max()), (i + 1 - n / 2) * CELL, (j + 1 - n / 2) * CELL, float(np.median(patch)), n * CELL / 2)
    return best[1:] if best[0] else None


book = {}
for group in ("building", "airport"):
    for path in sorted(glob.glob(f"{SRC}/{group}/*.glb")):
        name = os.path.basename(path)[:-4]
        try:
            grid, lo = heights(load(path))
        except Exception as e:
            print("SKIP", name, repr(e)[:120]); continue
        item = {"blocks": [[round(float(v), 2) for v in (lo[0] + b[0] * CELL, lo[1] + b[1] * CELL, lo[0] + b[2] * CELL, lo[1] + b[3] * CELL, z)] for b, z in blocks(grid)]}
        d = deck(grid)
        if d:
            item["deck"] = [round(float(v), 2) for v in (lo[0] + d[0], lo[1] + d[1], d[2], d[3])]
        item["top"] = round(float(grid.max()), 2)
        book[f"{group}/{name}"] = item
        print(name, len(item["blocks"]), item.get("deck"), flush=True)
json.dump(book, open(OUT, "w"))
print("ROOFS", len(book))
