# Fetch the 16 ground surfaces (CC0): Poly Haven and ambientCG, 2K.
import json,subprocess,os,zipfile,sys
UA="asset-fetch/1.0"
def get(u,o):
    if os.path.exists(o) and os.path.getsize(o)>1000: return
    subprocess.run(["curl","-s","-f","-L","-A",UA,u,"-o",o],check=True)
PH="metasequoia_bark sakura_bark bark_brown_02 brown_mud_02 rocky_trail".split()
AC="Ice003 Moss001 Moss003 Moss004 Ground048 Ground068 Ground108".split()
from concurrent.futures import ThreadPoolExecutor
def ph(a):
    os.makedirs("tex/"+a,exist_ok=True)
    get(f"https://api.polyhaven.com/files/{a}",f"tex/{a}/files.json")
    f=json.load(open(f"tex/{a}/files.json"))
    for m,n in (("Diffuse","D"),("nor_dx","N"),("Rough","R"),("Displacement","H"),("AO","O")):
        if m in f: get(f[m]["2k"]["jpg"]["url"],f"tex/{a}/{n}.jpg")
    return a
def ac(a):
    os.makedirs("tex/"+a,exist_ok=True)
    get(f"https://ambientcg.com/get?file={a}_2K-JPG.zip",f"tex/{a}/a.zip")
    z=zipfile.ZipFile(f"tex/{a}/a.zip")
    for m,n in (("Color","D"),("NormalDX","N"),("Roughness","R"),("Displacement","H"),("AmbientOcclusion","O")):
        for i in z.namelist():
            if i.endswith("_"+m+".jpg"): open(f"tex/{a}/{n}.jpg","wb").write(z.read(i))
    return a
with ThreadPoolExecutor(6) as p:
    for r in list(p.map(ph,PH))+list(p.map(ac,AC)): print(r,sorted(os.listdir("tex/"+r)))
