"""Which points lie inside an outline."""
import numpy as np


def binnen(outline, x, y):
    x, y = np.broadcast_arrays(np.asarray(x, float), np.asarray(y, float))
    inside = np.zeros(x.shape, bool)
    q = np.asarray(outline, float)
    for (x0, y0), (x1, y1) in zip(q, np.roll(q, -1, 0)):
        cut = (y0 > y) != (y1 > y)
        inside ^= cut & (x < (x1 - x0) * (y - y0) / ((y1 - y0) or 1e-9) + x0)
    return inside
