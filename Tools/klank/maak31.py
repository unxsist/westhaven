# One nylon string of the guitar player on the square (leven), 23 December. Calculated; nothing bought.
from maak28 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def snaar():
    # Three ways to pluck it: soft thumb, nail, nearer the bridge. Every overtone exactly on its place (whole songs are played with it), the high ones gone first; the box answers low and short. No room.
    s = 2.5; t = T(s); out = []
    for i, (place, bright, soft, tipd) in enumerate(((.24, 1350, .0035, -27), (.19, 2300, .0018, -21), (.125, 2000, .0022, -23))):
        q = rng(f"snr{i}"); y = np.zeros(len(t))
        for k in range(1, 13):
            g = np.sin(np.pi * k * place) / np.sin(np.pi * place) / k ** 1.1 / (1 + (k * C(0) / bright) ** 2); r = 3.1 / (1 + .36 * (k - 1))
            y += g * np.sin(2 * np.pi * C(0) * k * t + q.uniform(-.3, .3)) * (.75 * 10 ** (-3 * t / r) + .25 * 10 ** (-3 * t / (r * .3)))
        y *= np.minimum(1, t / soft); box = mix(*[(modes(.25, f, ((1, 0, d),), .002, f"bx{f}"), 0, g) for f, d, g in ((105, .08, 0), (201, .06, -3))]); tip = peak(tooth(.016, 300, 1700, f"tip{i}", (0, -8), (.003, 0), (.016, -34)))
        x = low(mix((peak(y), 0, 0), (peak(box), 0, -17), (tip, 0, tipd)), 3200, 1)[:len(t)]; out.append(x * np.interp(t, (0, 2.2, s), (1, 1, 0)))
    return give("straat_snaar", out, -21)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
