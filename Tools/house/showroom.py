"""All furniture in a row, to judge the pieces on their own:  build.py -- --only showroom --shots day:show1,show2 --noground"""
import math
import furniture as F
from kit import put
from plan import *


def build(P):
    k = P.mesh("Showroom"); k.box(-8, 12, -3, 22, -.1, 0, "Stone", "#d9d4ca", 0.); k.box(-8.2, -8, -3, 22, 0, 4, "Plaster", WALL)
    row = [(F.piano, 2.2, .3), (lambda q: F.arcade(q, 0, "#22204a", "#ff5ad1"), 1.2, 0), (lambda q: F.arcade(q, 1, "#0e2350", "#4fd8ff"), 1.2, 0), (F.pinball, 1.3, 0), (F.footballtable, 2., .8), (F.airhockey, 2., .6), (F.racesim, 2.6, PI_(150)), (F.carbed, 2.4, .5), (F.bed, 2.6, .2), (F.telescope, 1.4, .6), (F.rocketlamp, 1., 0), (F.bike, 1.2, 1.1)]
    y = -1.5
    for f, w, yaw in row:
        y += w / 2
        with k.at(0, y, 0, yaw):
            f(k)
        y += w / 2 + .1
    y = -1.5
    with k.at(4, y, 0):
        for i in range(3):
            with k.at(0, i * .95, 0):
                F.sofa_unit(k, .94)
        F.arm(k, -.58); F.arm(k, 2.48); F.pillow(k, .05, 0, .72, .45, ORANGE, pitch=1.2); F.pillow(k, .05, 1.9, .72, .45, NAVY, pitch=1.2)
    for i, (f, w) in enumerate(((F.chair, 1), (F.stool, .8), (lambda q: F.beanbag(q, 0, 0, 0), 1.3), (lambda q: F.table(q, .9, 1.6), 1.8), (lambda q: F.floorlamp(q, 0, 0, 0), .8), (lambda q: F.plant(q, "pachira_aquatica_01_d", 0, 0, 0, .22, .4, 1.), 1.2), (lambda q: [F.coral(q, -.2, j * .6, 0, .5, j, ("#e86a5c", "#e8b04a", "#8a5cd6", "#4f9a4b")[j]) for j in range(4)] + [F.fish(q, .6, .3 + j * .5, .5 + .15 * j, 0, j * .7, .3, (ORANGE, SUN, SKY, RED)[j]) for j in range(4)], 2.6), (lambda q: shelf(q), 2.4), (lambda q: F.drape(q, "y", 0, -.6, .6, 0, 2.4, "#c9d4d8"), 1.6))):
        y2 = 3.2 + sum((1, .8, 1.3, 1.8, .8, 1.2, 2.6, 2.4, 1.6)[:i]) + w / 2
        with k.at(4, y2, 0, .3 if i < 3 else 0):
            f(k)


def shelf(k):
    c = F.shelving(k, 2., 2.2, .34, 3, 5, light=True)
    for i, (a, b, z) in enumerate(c):
        if i % 4 != 3:
            F.books(k, a, a + (b - a) * (1. if i % 2 else .6), z, .3, .22, .25, seed=i)
        else:
            F.vase(k, .17, (a + b) / 2, z, .25, .08, "#c9772e", kind=i)


def PI_(d):
    return math.radians(d)
