"""What lies on the card, by kind: kaart.py Kaart-<label>.log [more logs]   (the list that Tools/samen/kaart.ps1 fetched)"""
import re,sys
kinds=[("Nanite pool",r"^Nanite\.StreamingManager"),("Nanite at work",r"^Nanite\."),("virtual shadows",r"^Shadow\."),("Lumen",r"^Lumen|^RadianceCache|RadianceProbe"),("distance fields",r"^(Global)?DistanceField|^DistanceFields"),
 ("TSR",r"^TSR"),("GPU scene",r"^GPUScene|^InstanceCulling|^PrimitiveS|^Instance"),("sky, fog, clouds",r"Volumetric|SkyAtmos|Cloud|Fog|SkyLight|SkyCapture"),("our own sheets (UI)",r"^T_Westhaven|^Texture2D_\d"),]
rows=[]
for path in sys.argv[1:]:
    got={}; size={}; n={}; named={}; total=0
    for line in open(path,errors="replace"):
        m=re.search(r"RHIResources: Name: (.*?) - Type: (\w+) - Size: ([\d.]+) MB - Flags: (.*?) - Owner: (.*)",line)
        if not m: continue
        name,kind,mb,flags,owner=m[1],m[2],float(m[3]),m[4],m[5].strip()
        for label,pat in kinds:
            if re.search(pat,name): break
        else:
            if "Transient" in flags.split(" | "): label="transient"
            elif kind=="Texture": label="textures, streaming" if "Streaming" in flags else ("render targets" if "RT" in flags.split(" | ") or "UAV" in flags else "textures, whole")
            else: label="buffers of the engine" if owner=="None" else "buffers of models"
        size[label]=size.get(label,0)+mb; n[label]=n.get(label,0)+1; total+=mb; named.setdefault(label,[]).append((mb,name))
    print(f"\n{path}: {total:,.0f} MB in {sum(n.values())} things")
    for label in sorted(size,key=lambda k:-size[k]):
        top=", ".join(f"{a} {b:.0f}" for b,a in sorted(named[label],reverse=True)[:7]); print(f"{size[label]:7.0f} MB {n[label]:6}  {label:24} {top}"[:330])
