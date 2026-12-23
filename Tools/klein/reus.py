"""What belongs to the giant: the little flags people wave at him. Metres, the hand at z 0."""
import math
import numpy as np
from kit import Mesh
ALL = {}


def vlag(naam, a, b, c):
    def maak():
        k = Mesh("KleinVlag" + naam); k.rod((0, 0, -.10), (0, 0, .52), .007, "Wood", "#e9d9b6", 8); k.ball(0, 0, .525, .013, .013, .013, "Gloss", "#f0b93a", 12, 8)
        # Cloth with a wave in it: three bands, seen from both sides
        n, m = 13, 7; X = np.linspace(0, .38, n); Z = np.linspace(.27, .51, m)
        for kant in (1, -1):
            for q, kleur in enumerate((c, b, a)):
                i0, i1 = q * 2, q * 2 + 3
                P = np.array([[(x, .030 * math.sin(x * 15.) * (x / .38) ** .7 + kant * .0012, z - .05 * x) for z in Z[i0:i1]] for x in X])
                nx = np.array([[(-.45 * math.cos(x * 15.) * (x / .38) ** .7 * kant, kant, 0) for z in Z[i0:i1]] for x in X]); nx = nx / np.linalg.norm(nx, axis=2, keepdims=True)
                UV = np.array([[(x, z) for z in Z[i0:i1]] for x in X])
                if kant < 0: P, nx, UV = P[::-1], nx[::-1], UV[::-1]
                k.grid(P, nx, UV, "Fabric", kleur)
        return k
    return maak


ALL["VlagRood"] = vlag("Rood", "#e3261f", "#ffffff", "#1f5fd0")
ALL["VlagGeel"] = vlag("Geel", "#ffc21a", "#ff7a2a", "#e3387f")
