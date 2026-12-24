"""From steps to a stride that goes round: every step of a recording (those of the right foot in the mirror) laid on top of each other from one
foot coming down to the other, and the end joined to the beginning. With it the way of the feet: where they come down, how they roll, how they swing."""
import numpy as np

import lijf as L
import pas

ROWS, SWING, STAND = 48, 25, 17                                    # pictures in a stride, points in a swing, points in a stand
S = np.diag([-1., 1, 1])


def mirror(G, shift):
    o = {}
    for b, g in G.items(): c = b[:-1] + dict(l="r", r="l")[b[-1]] if b[-2:] in ("_l", "_r") else b; o[c] = S @ g @ S
    return o, shift * [-1, 1, 1]


def stride(F, takes, stat=1., note=""):
    """takes: [(name, from, to, [steps to take, or None])]. The loop: phase 0 = the left foot comes down."""
    steps = []; ways = []
    for name, a, b in takes:
        T = pas.Take(F, name, a, b); C = T.contacts(); C = [c for c in C if (c[2] - c[1]) / T.fps > .06]
        for i in range(len(C) - 1):
            (e, i0, j0), (e2, i1, _) = C[i], C[i + 1]
            if e2 == e or i0 < 3: continue
            # the way he goes at this moment: from a step before to a step after
            p, q = max(0, i0 - (i1 - i0) // 2), min(T.n - 1, i1 + (i1 - i0) // 2); w = T.hips[q, :2] - T.hips[p, :2]; deg = -np.degrees(np.arctan2(w[0], -w[1])); R = L.axisturn("z", deg)
            idx = np.linspace(i0, i1, ROWS // 2 + 1); h = L.spline(T.hips, idx) @ R.T; root = h[0] + (h[-1] - h[0]) * np.linspace(0, 1, len(idx))[:, None]
            half = 2 * (i1 - i0); lo, hi = max(0, (i0 + i1 - half) // 2), min(T.n - 1, (i0 + i1 + half) // 2); mid = (T.hips[lo:hi + 1] @ R.T)[:, 0].mean()
            shift = h - root; shift[:, 0] = h[:, 0] - mid; shift[:, 2] = h[:, 2]; G = {k: R @ L.mat(L.unit(L.spline(L.smooth(L.quat(g)), idx))) for k, g in T.G.items()}
            if e: G, shift = mirror(G, shift)
            steps.append((G, shift, np.linalg.norm(w) / ((q - p) / T.fps), (i1 - i0) / T.fps))
            # the way of this foot from here until it comes down again
            nxt = next((c for c in C[i + 1:] if c[0] == e), None)
            if nxt is None: continue
            k = nxt[1]; f = T.flat[e] @ R.T; r0 = (T.hips @ R.T); sg = -1. if e else 1.; yaw = (T.yaw[e] + np.radians(deg)) * sg; yaw -= 2 * np.pi * np.round(np.median(yaw[i0:j0 + 1]) / 2 / np.pi)
            v = -(r0[k, 1] - r0[i0, 1]) / (k - i0); front = -(f[i0 + 2, 1] - r0[i0, 1]); back = -(f[j0, 1] - r0[j0, 1])
            sw = np.linspace(j0, k, SWING); fs = L.spline(f, sw); a0, a1 = fs[0], fs[-1]; far = a1[1] - a0[1]; prog = (fs[:, 1] - a0[1]) / far; ys = L.spline(yaw[:, None], sw)[:, 0]
            ways.append(dict(duty=(j0 - i0) / (k - i0), front=front, back=back, side=sg * (f[i0:j0 + 1, 0].mean() - mid), yaw=np.median(yaw[i0:j0 + 1]), time=(k - i0) / T.fps, long=v * (k - i0), go=prog, high=np.maximum(0, fs[:, 2] - np.linspace(a0[2], a1[2], SWING)), out=sg * (fs[:, 0] - (a0[0] + (a1[0] - a0[0]) * prog)), tip=L.spline(T.tip[e][:, None], sw)[:, 0], turn=ys - np.linspace(ys[0], ys[-1], SWING), roll=L.spline(T.tip[e][:, None], np.linspace(i0, j0, STAND))[:, 0]))
    # the average, and the end joined to the beginning (which is its own mirror image)
    G = {b: L.unit(np.mean([same(L.smooth(L.quat(s[0][b])), L.smooth(L.quat(steps[0][0][b]))) for s in steps], 0)) for b in L.KEEP}; shift = np.mean([s[1] for s in steps], 0); G = {b: L.mat(q) for b, q in G.items()}
    m, ms = mirror({b: g[0] for b, g in G.items()}, shift[0]); part = L.np.linspace(0, 1, ROWS // 2 + 1); ease = part * part * (3 - 2 * part)
    err = 0.
    for b in L.KEEP:
        d = m[b] @ G[b][-1].T; r = rotvec(d); err = max(err, np.degrees(np.linalg.norm(r))); G[b] = np.einsum("nij,njk->nik", rot((ease - .5)[:, None] * r), G[b])
    # half of the difference at either end: now the last is the mirror image of the first
    shift = shift + (ease - .5)[:, None] * (ms - shift[-1]); o, os = mirror(G, shift); out = {b: np.concatenate([G[b][:-1], o[b][:-1]]) for b in L.KEEP}; shift = np.concatenate([shift[:-1], os[:-1]])
    W = {k: np.mean([w[k] for w in ways], 0) for k in ways[0]}; W["go"][0], W["go"][-1] = 0, 1; W["n"] = (len(steps), len(ways)); W["seam"] = err; W["speed"] = float(np.mean([s[2] for s in steps])); W["step"] = float(np.mean([s[3] for s in steps]))
    return out, shift, W


def same(q, like): return q * np.where(np.sum(q * like, -1, keepdims=True) < 0, -1, 1)


def rotvec(M):
    q = L.quat(M); q = q * (1 if q[3] >= 0 else -1); s = np.linalg.norm(q[:3]); return q[:3] * (2 if s < 1e-9 else 2 * np.arctan2(s, q[3]) / s)


def rot(v):
    a = np.linalg.norm(v, axis=-1, keepdims=True); k = np.where(a < 1e-9, .5, np.sin(a / 2) / np.maximum(a, 1e-9)); return L.mat(np.concatenate([v * k, np.cos(a / 2)], -1))


LOOPS = dict(
    stap=[("Female1_B03_Walk1", 0, 7.6)],
    vrolijk=[("Elated_FW", 20, 25)],
    haast=[("Rushed_FW", 20, 26)],
    draf=[("Female1_C17_RunTurnAround", 0, 1.35)],
    drafE=[("Elated_FR", 20, 26)],
    ren=[("Female1_C03_Run", 0, 1.2)],
    weg=[("ericrun", .2, 1.5)],
    spurt=[("ericrun", .9, 1.8)],
    rem=[("Female1_C02_RunToStand", 0, 1.6)],
)
if __name__ == "__main__":
    import sys, hero
    F = L.Figure(hero.rig()[0])
    for n in sys.argv[1:] or LOOPS:
        G, sh, W = stride(F, LOOPS[n]); print(f"{n:8} steps {W['n']} {W['speed']:.2f} m/s step {W['step']:.2f} s stride {W['long']:.2f} m duty {W['duty']:.2f} front {W['front']:.2f} back {W['back']:.2f} side {W['side']*100:.1f} cm yaw {np.degrees(W['yaw']):.0f} high {W['high'].max()*100:.0f} cm tip {np.degrees(W['tip'].min()):.0f}..{np.degrees(W['tip'].max()):.0f} roll {np.degrees(W['roll'][0]):.0f}..{np.degrees(W['roll'][-1]):.0f} seam {W['seam']:.0f} deg hips {sh[:,2].min():.3f}-{sh[:,2].max():.3f} sway {np.abs(sh[:,0]).max()*100:.1f}")
