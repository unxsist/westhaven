# A tape of a film list, clip by clip: how loud, how high its peaks, whether it cracks, what played (ISLAND_HEARD) and what stood double. plekband.py <folder> [sheet.png]
import sys, re; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
from pathlib import Path
D = Path(sys.argv[1]); x = np.fromfile(D / "Tape.raw", "<i2").reshape(-1, 2).astype(np.float32) / 32768; st = np.fromfile(D / "Stems.raw", "<i2"); st = st[:len(st) // 3 * 3].reshape(-1, 3).astype(np.float32) / 16000
log = (D / "Playtest.log").read_text(errors="replace"); R = 48000
early = {l.split(",")[0]: float(m[1]) for l in open(D / "lijst.txt") if (m := re.search(r"from=([\d.]+)", l))}      # the mark stands at the first picture, so many seconds after the clip began
marks = [(m[1], max(0., float(m[2]) - early.get(m[1], 0.))) for m in re.finditer(r"ISLAND_CLIP (\S+) at ([\d.]+) s", log)]; ends = [a + early.get(n, 9.) + .15 for n, a in marks]; heard = [(float(m[1]), m[2]) for m in re.finditer(r"ISLAND_HEARD ([\d.]+) at ([^\r\n]*)", log)]
def crack(y):
    """A crack: one bend far above the movement round it."""
    b = np.abs(np.diff(y.mean(1), 2)); n = len(b) // 240 * 240; m = b[:n].reshape(-1, 240); top = m.max(1); mean = np.convolve(m.mean(1), np.ones(5) / 5, "same"); c = np.where(top > .012, top / (mean + .0006), 0); i = int(c.argmax()) if len(c) else 0; return float(c[i]) if len(c) else 0., i * 240 / R
print(f"tape {len(x) / R:.0f} s, {len(marks)} clips"); items = []; rows = []
# Families of which only one may play at once: the old loop of the game beside the one that took its place.
SAME = [("sea_waves", "bed_strand"), ("forest_birds", "bed_bos"), ("birds_forest", "bed_bos"), ("night_crickets", "bed_nacht"), ("jungle_ambience", "bed_oerwoud"), ("harbour_bells", "bed_haven"), ("harbour_bells", "bed_jachthaven"), ("city_hum", "bed_stad"), ("snow_wind", "bed_sneeuw"), ("mountain_wind", "bed_berg"), ("under_water", "bed_diep"), ("road_roll", "band_rol"), ("engine_small", "motor"), ("engine_sport", "motor"), ("boat_motor", "motor")]
for (n, a), b in zip(marks, ends):
    y = x[int(a * R):int(b * R)]; v = st[int(a * R):int(b * R)]
    if len(y) < R: continue
    m = y.mean(1); c, at = crack(y); talk = float(np.mean(np.abs(v[:, 0]) > .01)); says = [h for t, h in heard if a - .5 <= t <= b + .5]
    names = {}
    for h in says:
        for k, g in re.findall(r" ([a-z_0-9]+) (x\d+|\.?\d[\d.]*)", h): names.setdefault(k, []).append(g)
    loops = {k: max(float(g) for g in v2 if g[0] != "x") for k, v2 in names.items() if any(g[0] != "x" for g in v2)}; shots = {k: sum(int(g[1:]) for g in v2 if g[0] == "x") for k, v2 in names.items() if any(g[0] == "x" for g in v2)}
    twice = [f"{p}+{q}" for p, q in SAME if p in loops and (q in loops or q == "motor" and any(k.startswith("motor_") for k in loops))]
    print(f"{n:24s} {a:7.1f} s {len(y) / R:5.1f} s  {loud(m)[0] if len(m) > R // 2 else -99:6.1f} LUFS  rms {db(np.sqrt((m ** 2).mean()) + 1e-9):6.1f}  peak {db(np.abs(y).max() + 1e-9):6.1f}  crack {c:5.1f} at {at:4.1f}  voice {talk:4.0%}  middle {centre(m):5.0f} Hz" + ("  DOUBLE " + " ".join(twice) if twice else ""))
    many = [f"{k}x{g}" for h in says for k, g in re.findall(r" ([a-z_0-9]+) x(\d+)", h) if int(g) > 9 and not k.startswith(("step_", "stap_", "voet_"))]      # more than three times a second: somebody calls it every frame
    if many: print("      TOO OFTEN in 3 s:", " ".join(many))
    if (l := loud(m)[0]) > -14: print(f"      LOUD: {l:.1f} LUFS")
    if loops or shots: print("      loops:", " ".join(f"{k}:{g:.2f}" for k, g in sorted(loops.items(), key=lambda q: -q[1])[:14]), "| calls:", " ".join(f"{k}x{g}" if g > 1 else k for k, g in sorted(shots.items(), key=lambda q: -q[1])[:22]))
    items.append((n, m))
if len(sys.argv) > 2: picture(items, sys.argv[2], cols=6, w=300, h=120, top=12000)
