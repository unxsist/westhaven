"""The second train of every kind wears other colours, so that he can tell the eight apart: a red express, a blue steam engine with blue
coaches, a turquoise sun train and a green diesel. Same models, other paint; the glass and the wheels are those of the first."""
import goederen
import panorama
import snel
import stoom
from werk import *

PAINT = ((snel, dict(YEL="#d4242c", BLU="#22304e")), (stoom, dict(GREEN="#1f57ab", DARK_="#163f80", NUMBER="2")), (panorama, dict(RED="#0f8f98")), (goederen, dict(ORA="#2f9a48", NUMBER="6401")))
OURS = ("Snel", "SnelRijtuig", "SnelDeur", "Stoom", "Rijtuig", "Zon", "ZonTuin", "ZonIJs", "ZonSpeel", "ZonDeur", "Diesel")


def make(parts, seats):
    kept = [(m, {k: getattr(m, k) for k in d}) for m, d in PAINT]
    for m, d in PAINT:
        for k, v in d.items():
            setattr(m, k, v)
    q = Parts()
    snel.engine(q, []); snel.carriage(q, []); snel.leaf(q["SnelDeur"])
    stoom.engine(q); stoom.coach(q, wall="#1d4a94", seat="#8a2a2a")
    whole = Parts(); panorama.make(whole, {})
    goederen.engine(q)
    for name in OURS:
        parts[name + "2"] = whole[name] if name.startswith("Zon") else q[name]
    for m, d in kept:
        for k, v in d.items():
            setattr(m, k, v)


def views(parts, out):
    ax = Part(); axle(ax, snel.WHEEL, "disc", brake=True)
    w = lambda bog, half: [(ax, (x + d, 0, snel.WHEEL)) for x in bog for d in (-half, half)]
    look_at(scene([(parts["Snel2"], (0, 0, 0))] + w((-8.5, 8.5), 1.25)), {"tw_snel": ((20, 8.5, 2.6), (6.0, 0, 1.9), 48)}, out, ground=-.2)
    look_at(scene([(parts["SnelRijtuig2"], (0, 0, 0))] + w((-8.75, 8.75), 1.25)), {"tw_snelr": ((14, 9.0, 3.2), (2, 0, 2.0), 55)}, out, ground=-.2)
    look_at(scene([(parts["Stoom2"], (0, 0, 0))]), {"tw_stoom": ((17.5, 9.5, 3.2), (3.0, 0, 1.9), 42)}, out, ground=-.2)
    look_at(scene([(parts["Rijtuig2"], (0, 0, 0))]), {"tw_rijtuig": ((10.5, 9.5, 3.4), (0.5, 0, 2.0), 50)}, out, ground=-.2)
    look_at(scene([(parts["Zon2"], (0, 0, 0)), (parts["ZonTuin2"], (-24, 0, 0))] + w((-8.5, 8.5), 1.25)), {"tw_zon": ((20, 8.5, 3.0), (6.0, 0, 1.9), 48)}, out, ground=-.2)
    look_at(scene([(parts["Diesel2"], (0, 0, 0))]), {"tw_diesel": ((18, 8.0, 3.2), (4.5, 0, 1.9), 48)}, out, ground=-.2)
