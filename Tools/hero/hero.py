"""The hero: the one skeleton every head, outfit and hat is made on."""
import numpy as np

import body
import face
import heads
import rig as R

SHAPE = {}                    # the face the hats and the shared clips are measured on
_h = {}


def rig():
    if not _h:
        r = R.Rig("child", 1.30)
        _h["B"] = body.body(r)
        heads.seat(r, SHAPE)
        n = r.J["neck"][2]
        r.cape = {                      # where the cape hangs: five points down its middle and its edges
            "m": np.array([(0, 0.098, n - 0.010), (0, 0.128, n - 0.110), (0, 0.146, n - 0.230), (0, 0.162, n - 0.350), (0, 0.182, n - 0.470)]),
            "l": np.array([(0.092, 0.052, n - 0.012), (0.138, 0.088, n - 0.110), (0.158, 0.104, n - 0.230), (0.176, 0.118, n - 0.350), (0.196, 0.136, n - 0.458)])}
        r.cape["r"] = r.cape["l"] * [-1, 1, 1]
        _h["rig"] = r
    return _h["rig"], _h["B"]
