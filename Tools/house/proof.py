"""Contact sheet of all props, for checking their size and which way they face. python build.py --only proof"""
import json
from pathlib import Path
from kit import put, _props
from plan import *


def build(P):
    k = P.mesh("Proof"); T = json.loads((Path(__file__).resolve().parents[2] / "Art/House/props.json").read_text())["props"]
    x = y = 0.; row = 0.
    for n in sorted(T, key=lambda n: (n.startswith("toy_"), n)):
        s = T[n]["size"]; f = 1.5 / max(s); w = 1.9
        put(k, n, x, y, 0, 0., f); k.box(x - .02, x + .9, y - .01, y + .01, 0, .01, "Plain", "#ff0000"); x += 0; y += w
        if y > 25:
            y = 0; x -= 2.4
    k.box(-40, 3, -3, 28, -.1, -.01, "Plain", "#c8c8c8")
