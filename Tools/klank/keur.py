# The judge: only files the game knows, nothing over the big bang, every loop closed, no click at either end.
import sys, re, json, shutil; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from geluid import *
from naad import join
from concurrent.futures import ProcessPoolExecutor
def known():
    h = (WS / "Source/Eiland/IslandGehoor.h").read_text(); i = h.index("#define GEHOOR_SOUNDS(X)") + 24; g = set(re.findall(r"X\((\w+),", h[i:h.index("GEHOOR_SOUNDS(X)", i)]))
    s = (WS / "Source/Eiland/IslandSounds.h").read_text(); i = s.index("#define ISLAND_SOUNDS(X)") + 24; return g, set(re.findall(r"X\((\w+)\)", s[i:s.index("enum class", i)]))
def one(p):
    x = read(p); e = level(x, .05); return p.stem, len(x) / SR, loud(x)[0], float(db(e.max())), float(db(np.abs(x).max())), float(db(max(np.abs(x[:24]).max(), np.abs(x[-24:]).max()) + 1e-9)), seam(x), centre(x)
if __name__ == "__main__":
    g, s = known(); keys = g | s; gone = []; d = WS / "bron/eleven24"; d.mkdir(exist_ok=True)
    for f in sorted(OUT.glob("*.wav")):
        b = re.sub(r"_[2-9]$", "", f.stem)
        if f.stem not in keys and b not in keys and not f.stem.startswith("motor_"): shutil.move(f, d / f.name); gone.append(f.stem)
    print("moved aside:", *gone); fs = [f for f in OUT.glob("*.wav") if not f.stem.startswith("motor_")]
    with ProcessPoolExecutor(3) as ex: r = list(ex.map(one, fs, chunksize=8))
    loops = re.compile(r"^(bed_.*|band_.*|blad_wind|regen_dak|zeil|rotor_ver|wind_rit|brander|boeg|achteruit|snow_wind|fair_crowd|crop_rustle|under_water|volcano_rumble|harbour_bells|jungle_ambience|road_roll|lift_hum|wind_gusts|rain_.*|crowd_murmur|city_hum|boat_motor|water_hose|rocket_roar|heli_rotor|hydrauliek|stort|schraap|vuur_fontein|vuur_wiel|spoor_(rijden|zoef|diesel|vuur))$"); top = max(q[3] for q in r)
    print(len(r), "sounds; loudest 50 ms", round(top, 1), "of", [q[0] for q in r if q[3] == top]); print("over the big bang (-5.0):", [q[0] for q in r if q[3] > -5.0])
    print("start or end louder than -42 dB:", [(q[0], round(q[5])) for q in r if q[5] > -42 and not loops.match(q[0])]); print("loops that jump:", [(q[0], round(join(OUT / f"{q[0]}.wav"), 1)) for q in r if loops.match(q[0]) and join(OUT / f"{q[0]}.wav") > 3])
    missing = [k for k in sorted(s) if not (OUT / f"{k}.wav").exists() and not (OLD / f"{k}.wav").exists()]; print("names without any sound:", missing)
