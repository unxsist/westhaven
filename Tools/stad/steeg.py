"""What stands in the alleys of the old town, against the wall: y 0 is the wall, y points into the alley, z 0 is the pavement. At most half a metre
deep, so that a car still comes past. Steeg1..Steeg8 (IslandWest.inl, Alley())."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gereed import *
from woningen import kat
from beelden import fiets
from achter import pot

TERRA = "#c4683e"


def potje(p, x, y, r, h, rng, cols, z=0.):
    q = Part()
    pot(q, 0, 0, r, h, rng, cols)
    p.put(q, [(x, y, z)])


def krat(p, x, y, z, w, d, h, col="#b98a52"):
    """An open crate of slats."""
    for s in (-1, 1):
        for k in range(3):
            a = z + .02 + k * (h - .02) / 3
            p.box(x - w / 2, x + w / 2, y + s * d / 2 - .009, y + s * d / 2 + .009, a, a + h / 3 - .03, "wood", tone(col, .92 + .06 * k), .004)
            p.box(x + s * w / 2 - .009, x + s * w / 2 + .009, y - d / 2, y + d / 2, a, a + h / 3 - .03, "wood", tone(col, .96 + .05 * k), .004)
        for t in (-1, 1):
            p.box(x + s * (w / 2 - .03) - .018, x + s * (w / 2 - .03) + .018, y + t * (d / 2 - .03) - .018, y + t * (d / 2 - .03) + .018, z, z + h, "wood", tone(col, .8), .004)
    p.box(x - w / 2 + .01, x + w / 2 - .01, y - d / 2 + .01, y + d / 2 - .01, z + .01, z + .03, "wood", tone(col, .7), 0)


def fruit(p, x, y, z, w, d, r, col, rng):
    nx, ny = max(1, int(w / (2.05 * r))), max(1, int(d / (2.05 * r)))
    for layer in range(2):
        for i in range(nx - layer):
            for j in range(ny - layer):
                p.ball((x + (i - (nx - layer - 1) / 2) * 2.02 * r, y + (j - (ny - layer - 1) / 2) * 2.02 * r, z + r + layer * 1.5 * r + rng.uniform(-.006, .006)), r, "gloss", tone(col, rng.uniform(.9, 1.1)), 9, 6)


def steeg1(rng):
    """A row of pots along the wall, big and small."""
    p = Part()
    for k, (x, r, h) in enumerate(((-.86, .17, .34), (-.42, .13, .24), (-.06, .19, .40), (.40, .12, .22), (.78, .16, .32))):
        potje(p, x, .24, r, h, rng, ((RED, "#ffffff"), ("#8a5be0", PINK), (YELLOW, "#ffb030"), (PINK, "#ffffff"), ("#3fa0ff", "#ffffff"))[k])
    return p


def steeg2(rng):
    """The greengrocer's crates: oranges and apples, a barrel beside them."""
    p = Part()
    krat(p, -.55, .28, 0, .72, .46, .30)
    krat(p, -.55, .28, .30, .72, .46, .30, "#a87a45")
    fruit(p, -.55, .28, .40, .66, .40, .062, "#ff8a1f", rng)
    krat(p, .20, .28, 0, .62, .46, .30, "#c59a60")
    fruit(p, .20, .28, .10, .56, .40, .055, "#7cc23a", rng)
    prof = [(0, 0), (.21, 0), (.255, .22), (.265, .38), (.255, .54), (.21, .76), (.19, .76), (.19, .70), (0, .70)]
    p.lathe(prof, "wood", "#8f5f33", 18, (.86, .30, 0), hard=40)
    for z in (.12, .60):
        p.lathe([(.243, z), (.262, z + .01), (.262, z + .06), (.243, z + .07)], "steel", "#4a4f55", 18, (.86, .30, 0), hard=40)
    return p


def steeg3(rng):
    """A bench with a striped cushion, and the cat who lives here."""
    p = Part()
    for y in (.14, .28, .42):
        p.box(-.75, .75, y - .055, y + .055, .43, .47, "wood", "#4f9fc4", .01)
    for x in (-.62, .62):
        p.box(x - .035, x + .035, .10, .46, 0, .43, "wood", "#3f86a8", .01)
    for k in range(5):
        a = -.70 + k * .11
        p.box(a, a + .11, .08, .46, .47, .53, "fabric", "#ffffff" if k % 2 else "#e8503a", .012)
    q = Part()
    kat(q, 0, 0, 0)
    p.put(q, [(.34, .28, .47)])
    potje(p, .98, .24, .14, .26, rng, (PINK, "#ffffff"))
    return p


def steeg4(rng):
    """A child's bicycle against the wall, a ball and a skipping rope."""
    p = Part()
    p.put(fiets("#ff4f6f", .70, True), [(-.10, .26, 0)])
    n = 6
    p.ball((.86, .30, .16), .16, "gloss", "#ffd23f", 16, 10)
    p.lathe([(.158, -.028), (.166, 0), (.158, .028)], "gloss", RED, 20, (.86, .30, .16), hard=60)
    t = np.linspace(0, 2 * PI, 25)
    p.pipe(np.column_stack([-.95 + .16 * np.cos(t), .30 + .12 * np.sin(t), .012 + .004 * np.sin(3 * t)]), .011, "fabric", "#3f8fd0", 5)
    p.cyl((-1.12, .20, .016), (-.99, .16, .016), .016, "wood", "#c08a4c", 8)
    return p


def steeg5(rng):
    """Somebody is painting his shutters: a ladder, two pots of paint, a drop of blue on the stones."""
    p = Part()
    for x in (-.24, .24):
        p.cyl((x, .52, 0), (x * .82, .06, 2.7), .028, "wood", "#c99a5c", 8)
    for k in range(8):
        f = (k + .7) / 8.4
        w = .24 * (1 - .18 * f)
        p.cyl((-w, .52 - .46 * f, 2.7 * f), (w, .52 - .46 * f, 2.7 * f), .018, "wood", "#b5854a", 8)
    for x, y, c in ((.58, .26, "#2f8fc8"), (.86, .34, "#ffd23f")):
        p.lathe([(0, 0), (.11, 0), (.11, .20), (.102, .20), (.102, .165), (0, .165)], "steel", "#c8ccd0", 16, (x, y, 0), hard=30)
        p.disc((x, y, .168), .10, "gloss", c, 16) if hasattr(p, "disc") else p.lathe([(0, .166), (.10, .166), (.10, .17), (0, .17)], "gloss", c, 16, (x, y, 0), hard=30)
    p.lathe([(0, .0), (.13, .0), (.10, .008), (0, .010)], "gloss", "#2f8fc8", 12, (.60, .56, 0), hard=60)
    p.cyl((.50, .26, .19), (.72, .27, .24), .014, "wood", "#e0b070", 8)
    return p


def steeg6(rng):
    """The lamp on the wall: a curled arm of iron with a lantern of glass, three metres up."""
    p = Part()
    iron = "#23282c"
    p.box(-.05, .05, 0, .02, 2.75, 3.35, "paint", iron, .006)
    p.pipe([(0, .02, 3.22), (0, .22, 3.30), (0, .42, 3.27), (0, .50, 3.16)], .015, "paint", iron, 7)
    t = np.linspace(.0, 1.45 * PI, 16)
    p.pipe(np.column_stack([np.zeros(16), .20 + .115 * np.cos(t) * (1 - t / 9), 3.05 + .115 * np.sin(t) * (1 - t / 9)]), .011, "paint", iron, 6)
    p.cyl((0, .02, 2.86), (0, .16, 2.96), .011, "paint", iron, 6)
    c = (0, .50, 0)
    p.lathe([(0, 3.16), (.03, 3.13), (.17, 3.02), (.17, 3.00), (0, 3.00)][::-1], "paint", iron, 6, c, hard=20)
    p.lathe([(.145, 3.00), (.105, 2.70), (0, 2.70)][::-1], "glow", "#ffd9a0", 6, c, hard=20)
    p.lathe([(0, 2.70), (.115, 2.70), (.115, 2.675), (.03, 2.65), (0, 2.62)][::-1], "paint", iron, 6, c, hard=20)
    for k in range(6):
        a = k * PI / 3
        p.cyl((.15 * math.cos(a), .50 + .15 * math.sin(a), 3.00), (.112 * math.cos(a), .50 + .112 * math.sin(a), 2.69), .008, "paint", iron, 5)
    return p


def steeg7(rng):
    """The old pump, green iron with a brass knob, a bucket under the spout."""
    p = Part()
    g = "#1f6a4c"
    p.box(-.26, .26, .04, .50, 0, .10, "stone", "#a9a39a", .02)
    p.lathe([(0, .10), (.14, .10), (.14, .16), (.095, .22), (.085, .98), (.12, 1.02), (.12, 1.10), (.09, 1.14), (.05, 1.30), (0, 1.34)], "gloss", g, 14, (0, .26, 0), hard=40)
    p.ball((0, .26, 1.38), .05, "gloss", GOLD, 12, 8)
    p.pipe([(0, .30, .86), (0, .44, .86), (0, .52, .82), (0, .53, .72)], .033, "gloss", g, 9)
    p.pipe([(.09, .26, 1.06), (.22, .26, 1.10), (.36, .26, .98), (.44, .26, .70)], .018, "gloss", "#23282c", 7)
    p.ball((.445, .26, .68), .032, "gloss", GOLD, 10, 7)
    p.lathe([(0, .10), (.10, .10), (.135, .34), (.125, .34), (.10, .28), (0, .28)], "steel", "#b9c0c6", 16, (0, .52, 0), hard=30)
    p.lathe([(0, .285), (.105, .285), (.105, .29), (0, .29)], "gloss", "#7fd0e8", 14, (0, .52, 0), hard=30)
    return p


def steeg8(rng):
    """A tub in which somebody washes, with a scrubbing board and a yellow duck."""
    p = Part()
    p.lathe([(0, 0), (.30, 0), (.36, .34), (.375, .36), (.34, .36), (.32, .29), (0, .29)], "wood", "#a9743c", 20, (-.30, .40, 0), hard=35)
    for z, r in ((.06, .318), (.25, .352)):
        p.lathe([(r - .012, z), (r + .004, z), (r + .010, z + .035), (r - .006, z + .035)], "steel", "#5a6066", 20, (-.30, .40, 0), hard=40)
    p.lathe([(0, .295), (.325, .295), (.325, .30), (0, .30)], "gloss", "#9fe0f0", 20, (-.30, .40, 0), hard=30)
    for k in range(16):
        a, r = rng.uniform(0, 2 * PI), .27 * math.sqrt(rng.random())
        p.ball((-.30 + r * math.cos(a), .40 + r * math.sin(a), .31), rng.uniform(.03, .065), "gloss", "#ffffff", 8, 6)
    p.ball((-.20, .46, .37), .065, "gloss", YELLOW, 12, 8)
    p.ball((-.15, .49, .45), .042, "gloss", YELLOW, 10, 7)
    p.lathe([(.016, 0), (0, .04)], "gloss", "#ff8a1f", 6, (-.115, .51, .44), hard=20)
    potje(p, .42, .24, .17, .34, rng, ("#8a5be0", "#ffffff"))
    potje(p, .84, .22, .12, .22, rng, (RED, YELLOW))
    return p


def alle(parts):
    for k, f in enumerate((steeg1, steeg2, steeg3, steeg4, steeg5, steeg6, steeg7, steeg8)):
        parts["Steeg%d" % (k + 1)] = f(np.random.default_rng(970 + k))


if __name__ == "__main__":
    ps = Parts()
    alle(ps)
    export(ps, fbx="--fbx" in sys.argv)
    if "--foto" in sys.argv:
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        stage()
        wall = Part().box(-1.4, 1.4, -.3, 0, 0, 3.6, "gevel", "#e8c89a", 0)
        for k in range(8):
            for q in (wall, ps["Steeg%d" % (k + 1)]):
                ob = to_blender(q.pack(), "a%d%s" % (k, "w" if q is wall else "p"), material)
                ob.location = (k % 4 * 2.8, 0, 3.8 - 3.8 * (k // 4))
        out = Path(sys.argv[sys.argv.index("--foto") + 1]); out.mkdir(parents=True, exist_ok=True)
        shoot(out / "steeg1.jpg", (4.2, 14, 5.0), (4.2, 0, 3.6), 44, (1900, 1340), 24)
