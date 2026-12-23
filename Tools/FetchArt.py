"""Fetch the CC0 sources referenced by this prototype. Verify each file against the catalog."""
import concurrent.futures
import hashlib
import json
from pathlib import Path
import time
from urllib.request import urlopen, Request

root = Path(__file__).resolve().parents[1] / "Art" / "Raw"
models = ["tree_small_02", "island_tree_01", "shrub_02", "grass_medium_01", "street_lamp_02",
          "concrete_road_barrier", "coast_rocks_03","rock_09"]
textures = ["asphalt_02", "grass_ground", "concrete_wall_004", "rocky_terrain_02",
            "coast_sand_01", "box_profile_metal_sheet", "asphalt_track", "cliff_side", "aerial_rocks_02"]
skies = ["kloofendal_48d_partly_cloudy_puresky"]
def fetch(url):
    for attempt in range(3):
        try:
            return urlopen(Request(url, headers={"User-Agent":"WesthavenPrototype/1.0"}),timeout=45).read()
        except OSError:
            if attempt==2: raise
            time.sleep(2**attempt)
def catalog(name):
    meta=json.loads(fetch("https://api.polyhaven.com/files/"+name))
    if name in models:
        main=meta["gltf"]["1k"]["gltf"]
        extra=[(name+"_alpha.jpg",v["1k"]["jpg"]) for k,v in meta.items() if "alpha" in k.lower()]
        return extra+[(name+"/"+name+".gltf",main)]+[(name+"/"+k,v) for k,v in main["include"].items()]
    if name in skies: return [("sky.jpg",meta["tonemapped"])]
    return [(name+"_"+kind+".jpg",meta[kind]["2k" if "asphalt" in name else "1k"]["jpg"]) for kind in ["Diffuse","nor_dx"]]
def download(task):
    name,entry=task
    target=root/name
    if not target.resolve().is_relative_to(root): raise ValueError(name)
    if target.exists() and hashlib.md5(target.read_bytes()).hexdigest()==entry["md5"]: return
    target.parent.mkdir(exist_ok=True,parents=True)
    data=fetch(entry["url"])
    if hashlib.md5(data).hexdigest()!=entry["md5"]: raise ValueError((name,len(data),entry["size"]))
    target.write_bytes(data)
    print("OK",name,len(data),flush=True)
if __name__=="__main__":
    with concurrent.futures.ThreadPoolExecutor(5) as pool:
        tasks=[x for group in pool.map(catalog,textures+models+skies) for x in group]
        list(pool.map(download,tasks))
