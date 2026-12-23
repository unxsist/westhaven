# Names in new lines that hide a member of the pilot, a member of FIslandSounds or a file-scope name: MSVC calls that an error.
import re, subprocess, sys
from pathlib import Path
S=Path(__file__).resolve().parents[2]/"Source/Eiland"; B=S.parents[2]/"basis6/Source/Eiland"
g=(S/"IslandGame.h").read_text(); cls=g[g.index("class AIslandPilot"):]
mem=set(re.findall(r"\b([A-Za-z_]\w*)\s*(?:=[^;,(){}]*|\{[^;{}]*\}|\[[^\]]*\](?:=[^;]*)?)?\s*(?=[;,])",re.sub(r"//.*","",cls))); 
snd=set("Waves bReady Loaded Mixer Ears Asks Bank Last Others Seed".split())
decl=re.compile(r"(?:\b(?:const|static|constexpr)\s+)*\b(?:auto|int|bool|float|double|int32|int64|uint32|size_t|FString|FVector|FLinearColor|TArray<[^;=]*?>|TMap<[^;=]*?>|TSet<[^;=]*?>|[A-Za-z_:]+)\s*[&*]?\s+?[&*]?([A-Za-z_]\w*)\s*(?=[=;,(\[{):])")
for f in sorted(S.glob("*.*")):
    if f.suffix not in (".cpp",".inl"): continue
    old=(B/f.name); 
    if old.exists():
        d=subprocess.run(["diff",str(old),str(f)],capture_output=True,text=True).stdout; new=[l[2:] for l in d.splitlines() if l.startswith("> ")]
    else: new=f.read_text().splitlines()
    if not new: continue
    t=f.read_text(); top=set(re.findall(r"^(?:static |constexpr |const |inline )*[A-Za-z_:<>*& ]+?[ &*]([A-Za-z_]\w*)\s*[=(\[]",t,re.M))
    names=mem|(snd if "Sounds" in f.name else set())
    if f.name in ("IslandKlank.cpp","IslandGehoor.cpp","IslandSpeaker.cpp"): continue
    for l in new:
        l=re.sub(r"//.*|\"[^\"]*\"","",l)
        for m in re.finditer(r"(?:\b(?:auto|int|bool|float|double|int32|int64|uint8|int16|uint32|size_t|FString|FVector|FVector2D|Pose|ESound|TArray<[^>]*>|TMap<[^>]*>|TSet<[^>]*>)\b|>)\s*[&*]?\s*((?:[A-Za-z_]\w*)(?:\s*=[^,;]*,\s*[A-Za-z_]\w*)*)\s*(?=[=;,(\[{):])",l):
            for n in re.findall(r"(?:^|,\s*)([A-Za-z_]\w*)",m[1]):
                if n in names: print(f.name,"member?",n,"|",l.strip()[:150])
