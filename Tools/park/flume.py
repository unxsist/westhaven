"""The line of the log ride: round points that a smooth curve goes through, and a height that never swings past its marks.
Writes Source/Eiland/IslandFlumeLine.inl (the surface of the water every half metre), which the simulation and
Tools/park/build.py both read.   usage: python flume.py   (needs numpy)"""
import re
import sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
FILE = ROOT / "Source" / "Eiland" / "IslandFlumeLine.inl"
# x, y, height of the water, name of what begins there
MARKS = [(-543.4, 97.5, 3.62, "station"), (-543.4, 101.5, 3.62, ""), (-543.4, 106, 3.60, "away"), (-543.2, 111.0, 3.60, ""), (-540.4, 116.6, 3.58, ""), (-535.6, 119.6, 3.58, ""),
         (-530.5, 120.3, 3.70, "lift"), (-524.5, 120.4, 6.7, ""), (-518.5, 120.4, 9.7, ""), (-513.4, 119.8, 12.05, ""), (-509.6, 116.8, 12.35, "high"), (-508.9, 112.2, 12.25, ""), (-511.2, 107.6, 12.15, ""), (-515.4, 104.4, 12.05, ""),
         (-516.4, 100.6, 11.95, ""), (-514.2, 96.8, 11.85, ""), (-511.7, 92.8, 11.75, ""), (-513.0, 88.9, 11.65, ""), (-517.8, 87.9, 11.5, "drop"), (-522.5, 88.2, 8.6, ""), (-527.0, 88.2, 5.0, ""), (-530.6, 88.2, 3.66, "pool"),
         (-535.0, 88.3, 3.62, ""), (-539.2, 89.4, 3.62, ""), (-542.4, 92.8, 3.62, "")]


def line(step=.5):
    m = np.array([q[:3] for q in MARKS], float)
    n = len(m)
    # A closed Catmull-Rom through the points (centripetal), densely; the height goes by a monotone cubic over the way walked.
    P = np.concatenate([m[-3:], m, m[:3]])[:, :2]
    out, at = [], []
    for i in range(3, 3 + n):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[(i + 2)]
        t1 = np.linalg.norm(p1 - p0) ** .5; t2 = t1 + np.linalg.norm(p2 - p1) ** .5; t3 = t2 + np.linalg.norm(p3 - p2) ** .5
        at.append(len(out))
        for t in np.linspace(t1, t2, 41)[:-1]:
            a1 = (t1 - t) / t1 * p0 + t / t1 * p1; a2 = (t2 - t) / (t2 - t1) * p1 + (t - t1) / (t2 - t1) * p2; a3 = (t3 - t) / (t3 - t2) * p2 + (t - t2) / (t3 - t2) * p3
            b1 = (t2 - t) / t2 * a1 + t / t2 * a2; b2 = (t3 - t) / (t3 - t1) * a2 + (t - t1) / (t3 - t1) * a3
            out.append((t2 - t) / (t2 - t1) * b1 + (t - t1) / (t2 - t1) * b2)
    q = np.array(out + out[:1])
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    ks = np.array([s[k] for k in at] + [s[-1]])
    kz = np.concatenate([m[:, 2], m[:1, 2]])
    d = np.diff(kz) / np.diff(ks)
    g = np.zeros(n + 1)
    for i in range(n + 1):
        a, b = d[(i - 1) % n], d[i % n]
        g[i] = 0 if a * b <= 0 else 2 * a * b / (a + b)
    count = int(round(s[-1] / step))
    u = np.arange(count) / count * s[-1]
    x, y = np.interp(u, s, q[:, 0]), np.interp(u, s, q[:, 1])
    for _ in range(4):                     # and the bends: a log is four metres long
        x = sum(np.roll(x, j) for j in range(-3, 4)) / 7; y = sum(np.roll(y, j) for j in range(-3, 4)) / 7
    k = np.clip(np.searchsorted(ks, u, side="right") - 1, 0, n - 1)
    h = ks[k + 1] - ks[k]; t = (u - ks[k]) / h
    z = kz[k] * (1 + 2 * t) * (1 - t) ** 2 + g[k] * h * t * (1 - t) ** 2 + kz[k + 1] * t * t * (3 - 2 * t) + g[k + 1] * h * t * t * (t - 1)
    for _ in range(3):                     # round off the last corners of the height
        z = (np.roll(z, 1) + 2 * z + np.roll(z, -1)) / 4
    names = {q[3]: ks[i] for i, q in enumerate(MARKS) if q[3]}
    return np.stack([x, y, z], 1), s[-1], names


def read():
    t = FILE.read_text()
    v = np.array([[float(a) for a in r.split(",")] for r in re.findall(r"\{(-?[\d.]+,-?[\d.]+,-?[\d.]+)\}", t)])
    return v


if __name__ == "__main__":
    p, length, names = line()
    d = np.roll(p, -1, 0) - p
    flat = np.hypot(d[:, 0], d[:, 1]); yaw = np.arctan2(d[:, 1], d[:, 0])
    bend = np.abs((np.roll(yaw, -1) - yaw + np.pi) % (2 * np.pi) - np.pi) / (length / len(p))
    print("%d points, %.1f m, steepest %.0f / %.0f degrees, tightest bend %.1f m" % (len(p), length, np.degrees(np.arctan2(d[:, 2], flat)).max(), np.degrees(np.arctan2(d[:, 2], flat)).min(), 1 / bend.max()))
    print({k: round(float(v), 1) for k, v in names.items()})
    text = ["// Made by Tools/park/flume.py: the water of the log ride, every half metre. Do not edit.", "constexpr double FlumeLong=%.4f;" % length,
            "constexpr double " + ",".join("F_%s=%.2f" % (k, v) for k, v in names.items()) + ";", "constexpr double FlumeLine[][3]={"]
    text += ["    " + ",".join("{%.3f,%.3f,%.3f}" % tuple(q) for q in p[i:i + 6]) + "," for i in range(0, len(p), 6)] + ["};", ""]
    FILE.write_text("\n".join(text))
