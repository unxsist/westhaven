"""Bricks, roofs, wood, fields and paths for whoever builds the game from the public code: Art/Library/<name>_{D,N,ORM}.jpg.

    python Tools/LibraryArt.py [name ...]          (needs numpy, pillow and the internet; the result comes along with the art in the releases)

At home these pictures come from another project of the maker, which is not public. Here every one is made from a CC0 picture of polyhaven.com, brought to
the same average colour and contrast, so that all the paint that was mixed for the first ones is right for these too. Tools/Fresh.py puts them in the project,
but only where the first ones are missing."""
import io, json, sys, urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / "Art" / "Library"
#        our name: (picture at polyhaven.com, average colour, contrast per colour)
MADE = {
    "ballast_fine": ("gravel_floor_02", (113, 106, 100), (26, 25, 25)), "cobblestone": ("cobblestone_floor_04", (111, 103, 91), (22, 21, 22)),
    "earth_path": ("dirt_floor", (130, 117, 101), (9, 8, 8)), "soil_lane": ("park_dirt", (138, 127, 113), (9, 9, 9)),
    "field_ploughed": ("raked_dirt", (109, 96, 83), (13, 12, 11)), "field_stubble": ("withered_grass", (127, 117, 96), (12, 10, 10)),
    "field_wheat_gold": ("withered_grass", (156, 130, 84), (13, 12, 11)), "field_wheat_green": ("leafy_grass", (100, 105, 73), (12, 9, 10)),
    "field_rapeseed": ("leafy_grass", (119, 126, 37), (35, 26, 8)), "grass_flock_a": ("leafy_grass", (104, 113, 51), (12, 10, 10)),
    "paving_flagstone": ("rectangular_paving", (123, 113, 98), (16, 15, 14)), "rock_cliff": ("rock_face_03", (117, 109, 94), (24, 23, 24)), "snow": ("snow_02", (239, 242, 249), (2.3, 2, 1.7)),
    "brick_red_b": ("large_red_bricks", (157, 102, 72), (17, 26, 27)), "brick_buff": ("brick_wall_006", (160, 144, 118), (18, 16, 14)),
    "brick_yellow_b": ("brick_wall_10", (179, 142, 92), (16, 20, 26)), "brick_purple_b": ("dark_brick_wall", (115, 88, 80), (18, 20, 16)),
    "limestone_ashlar": ("large_sandstone_blocks_01", (139, 133, 119), (21, 20, 20)), "stone_rubble": ("stacked_stone_wall", (129, 119, 105), (28, 27, 28)),
    "plaster_cream": ("white_plaster_rough_02", (180, 168, 138), (9, 9, 11)), "plaster_ochre": ("white_plaster_rough_01", (184, 150, 100), (8, 7, 9)),
    "roof_tile_clay_b": ("clay_roof_tiles_02", (152, 87, 62), (31, 19, 15)), "roof_tile_clay_c": ("clay_roof_tiles_03", (134, 81, 66), (33, 22, 20)),
    "roof_slate_b": ("roof_slates_02", (87, 89, 98), (12, 13, 14)), "thatch": ("reed_roof_03", (111, 104, 92), (24, 24, 24)),
    "timber_dark": ("dark_wooden_planks", (82, 76, 71), (14, 13, 12)), "timber_weathered": ("weathered_planks", (127, 119, 108), (20, 20, 21)),
    "planks_painted_red": ("weathered_plank_siding", (138, 49, 40), (5, 3, 3)), "planks_painted_cream_b": ("weathered_plank_siding", (224, 207, 171), (5, 5, 6)),
    "planks_painted_green_b": ("weathered_plank_siding", (63, 107, 69), (5, 6, 5)), "planks_painted_blue": ("weathered_plank_siding", (94, 121, 144), (5, 5, 6)),
    "bark_oak": ("jolcham_oak_bark_01", (93, 89, 76), (30, 29, 30)),
}
TOLD, GOT = {}, {}


def bring(url):
    if url not in GOT:
        with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"}), timeout=60) as r: GOT[url] = r.read()
    return GOT[url]


def sheet(source, *kinds):
    """One picture of 1024 x 1024 of what polyhaven.com has of this material."""
    if source not in TOLD: TOLD[source] = json.loads(bring("https://api.polyhaven.com/files/" + source))
    for kind in kinds:
        if kind in TOLD[source]: return np.asarray(Image.open(io.BytesIO(bring(TOLD[source][kind]["1k"]["jpg"]["url"]))).convert("RGB").resize((1024, 1024), Image.LANCZOS)).astype(np.float32)
    raise SystemExit("%s has none of %s" % (source, kinds))


def make(name):
    source, mean, wide = MADE[name]
    d = sheet(source, "Diffuse"); flat = d.reshape(-1, 3)
    # The light and dark of the picture carry the pattern; its own colours only a little, so that a grey stone becomes warm without spots of another colour.
    grey = flat.mean(1, keepdims=True); own = .6 * (grey - grey.mean()) / max(1., grey.std()) + .4 * (flat - flat.mean(0)) / np.maximum(1., flat.std(0))
    out = np.clip(own, -3.2, 3.2) * np.array(wide) / max(.3, own.std()) + np.array(mean)
    save = lambda a, k, q: Image.fromarray(np.clip(a + .5, 0, 255).astype(np.uint8)).save(OUT / ("%s_%s.jpg" % (name, k)), quality=q, subsampling=0)
    save(out.reshape(d.shape), "D", 92); save(sheet(source, "nor_gl"), "N", 94)
    try: orm = sheet(source, "arm")
    except SystemExit:
        rough = sheet(source, "Rough")[..., 0]; orm = np.stack([np.full_like(rough, 235.), rough, np.zeros_like(rough)], 2)
    orm = orm.copy(); orm[..., 2] = 0; save(orm, "ORM", 92); return name


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or MADE: print("LIBRARY", make(name), "from", MADE[name][0], flush=True)
