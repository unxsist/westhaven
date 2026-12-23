"""Fetches CC0 pictures and models: haal.py <folder> tex:<polyhaven id> acg:<ambientcg id> mod:<polyhaven model> ...
Every one lands in a new folder of its own: D.jpg N.jpg R.jpg H.jpg O.jpg (textures) or <id>.gltf with its pictures (models)."""
import sys,json,io,zipfile,urllib.request
from pathlib import Path
UA={"User-Agent":"asset-fetch/1.0"}; OUT=Path(sys.argv[1])
def get(url): return urllib.request.urlopen(urllib.request.Request(url,headers=UA),timeout=120).read()
for item in sys.argv[2:]:
    sort,name=item.split(":"); d=OUT/name
    if d.exists(): print("there",name); continue
    try:
        got={}
        if sort=="tex":
            f=json.loads(get("https://api.polyhaven.com/files/"+name))
            for key,to in (("Diffuse","D"),("nor_dx","N"),("Rough","R"),("Displacement","H"),("AO","O")):
                if key in f: got[to+".jpg"]=get(f[key]["2k"]["jpg"]["url"])
        elif sort=="acg":
            z=zipfile.ZipFile(io.BytesIO(get("https://ambientcg.com/get?file=%s_2K-JPG.zip"%name)))
            for key,to in (("Color","D"),("NormalDX","N"),("Roughness","R"),("Displacement","H"),("AmbientOcclusion","O"),("Emission","E")):
                m=[n for n in z.namelist() if n.endswith("_%s.jpg"%key)]
                if m: got[to+".jpg"]=z.read(m[0])
        else:
            f=json.loads(get("https://api.polyhaven.com/files/"+name))["gltf"]["2k"]["gltf"]; got[name+".gltf"]=get(f["url"])
            for k,v in f["include"].items():
                p=Path(k)
                if p.is_absolute() or ".." in p.parts: raise ValueError(k)
                got[k]=get(v["url"])
        for k,b in got.items(): t=d/k; t.parent.mkdir(parents=True,exist_ok=True); t.write_bytes(b)
        print("got",name,sorted(got),sum(map(len,got.values()))//1000,"KB",flush=True)
    except Exception as e: print("FAILED",name,repr(e)[:200],flush=True)
