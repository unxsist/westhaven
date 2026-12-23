"""The list of everything: Art/Hero/hero.json (for the Unreal import) and Source/Eiland/IslandHero.inl (for the game).

The bounds in it hold every frame of every clip.
"""
import json
import os

import numpy as np

import clips as C
import paint
import proof
import rig as R

GAME = "/Game/Generated/Hero"
REACH = 0.015                         # metres added to the measured bounds

# name -> (what the game calls it, what the child reads)
HEADS = {"short": "Kort haar", "curly": "Krullen", "spiky": "Stekels", "wavy": "Lang haar", "ponytail": "Paardenstaart", "plaits": "Vlechten", "afro": "Afro", "buzz": "Heel kort", "bob": "Pagekop"}
OUTFITS = {"hoodie": "Trui en spijkerbroek", "tee": "T-shirt en korte broek", "racing": "Racepak", "pilot": "Pilotenjas", "swim": "Zwempak", "superhero": "Superheld", "firefighter": "Brandweerpak", "astronaut": "Ruimtepak", "football": "Voetbaltenue"}
HATS = {"cap": "Pet", "racing": "Racehelm", "pilot": "Pilotenmuts", "snorkel": "Duikbril en snorkel", "crown": "Kroon", "beanie": "Muts", "fire": "Brandweerhelm", "astronaut": "Ruimtehelm", "pirate": "Piratenhoed", "santa": "Kerstmuts"}
SEA = {"dolphin": "Dolfijn", "whale": "Bultrug", "turtle": "Zeeschildpad", "clown": "Anemoonvis", "tang": "Doktersvis", "butterfly": "Koraalvlinder", "manta": "Reuzenmanta", "crab": "Krab", "seal": "Zeehond", "shark": "Haai", "whaleshark": "Walvishaai", "hammerhead": "Hamerhaai"}
REGIONS = {"head": ("huid", "haar", "ogen", "strik of elastiek"), "outfit": ("hoofdkleur", "tweede kleur", "schoenen", "huid"), "hat": ("hoofdkleur", "tweede kleur", "", "")}
CAST = ("idle", "talk", "wave", "cheer", "walk", "point")

PALETTES = {                           # sRGB; good choices for the dress-up screen
    "Skin": [(.97, .83, .74), (.93, .74, .62), (.89, .68, .55), (.80, .58, .43), (.70, .48, .33), (.62, .40, .27), (.45, .27, .17), (.33, .20, .13)],
    "Hair": [(.07, .055, .06), (.20, .12, .075), (.36, .20, .11), (.52, .25, .10), (.75, .30, .10), (.88, .66, .30), (.95, .84, .56), (.16, .45, .85), (.20, .68, .42), (.92, .36, .62), (.50, .30, .78)],
    "Eyes": [(.16, .36, .60), (.20, .46, .70), (.22, .46, .28), (.36, .24, .12), (.22, .12, .07), (.42, .46, .50)],
    "Cloth": [(.86, .14, .12), (.95, .45, .08), (.97, .78, .12), (.40, .70, .20), (.10, .50, .34), (.10, .60, .70), (.14, .40, .78), (.16, .20, .46), (.46, .26, .68), (.94, .46, .66), (.42, .26, .16), (.95, .95, .93), (.55, .57, .60), (.10, .10, .12)],
}


def camel(n):
    return "".join(w.capitalize() for w in n.split("_"))


def moving(out, name, M):
    """Bounds over all rows, from some of the points and some of the rows."""
    p = proof.part(out, name)
    V, W = p["V"].astype(np.float32), p["W"].astype(np.float32)
    k = max(1, len(V) // 2600)
    ends = np.unique(np.concatenate([V.argmin(0), V.argmax(0)]))
    ix = np.union1d(np.arange(0, len(V), k), ends)
    V, W = V[ix], W[ix]
    use = np.flatnonzero(W.max(0) > 0)
    lo, hi = np.full(3, 1e9), np.full(3, -1e9)
    step = 1 if len(M) < 400 else 2
    for m in np.array_split(M[::step], max(1, len(M) // step // 60)):
        Q = np.einsum("vb,fbij->fvij", W[:, use], m[:, use].astype(np.float32))
        P = np.einsum("fvij,vj->fvi", Q[..., :3], V) + Q[..., 3]
        lo, hi = np.minimum(lo, P.min((0, 1))), np.maximum(hi, P.max((0, 1)))
    if "gV" in p:
        lo, hi = lo - 0.05, hi + 0.05
    return lo - REACH, hi + REACH


def unreal(lo, hi):
    """Blender metres to Unreal centimetres: y turns round."""
    return [round(float(x), 1) for x in (lo[0] * 100, -hi[1] * 100, lo[2] * 100)], [round(float(x), 1) for x in (hi[0] * 100, -lo[1] * 100, hi[2] * 100)]


def read(out, name):
    with open(os.path.join(out, name + ".json")) as f:
        return json.load(f)


def collect(out):
    import hats
    import heads
    import outfits
    import people
    import sea
    J = read(out, "hero_clips")
    # A part whose work files are not here any more keeps what the list said of it: so one new animal needs only itself.
    there = lambda i: os.path.exists(os.path.join(out, "work", i + "_mesh.npz"))  # noqa: E731
    was = read(out, "hero") if os.path.exists(os.path.join(out, "hero.json")) else dict(parts=[], rows={}, clips={})
    kept = {p["id"]: p for p in was["parts"] if not there(p["id"])}
    M = np.load(os.path.join(out, "work", "hero_bones.npy")) if os.path.exists(os.path.join(out, "work", "hero_bones.npy")) else None
    man = dict(game=GAME, fps=C.FPS, bones=len(R.BONES), head_bone=R.BI["head"], neck_bone=R.BI["neck"], rows=dict(hero=J["rows"]), parts=[], clips=dict(hero=J["clips"]))
    for pre, tab, dutch in (("head", heads.HEADS, HEADS), ("outfit", outfits.OUTFITS, OUTFITS), ("hat", hats.HATS, HATS)):
        for n in tab:
            if f"{pre}_{n}" in kept:
                man["parts"].append(kept[f"{pre}_{n}"])
                continue
            s = read(out, f"{pre}_{n}")
            lo, hi = moving(out, f"{pre}_{n}", M)
            man["parts"].append(dict(id=f"{pre}_{n}", kind=pre, name=n, dutch=dutch[n], bones="hero", tints=s["tints"], hide=s.get("hide", 0), glass=s["glass"], strands=s.get("strands", 0), lods=[x["mesh"] for x in s["lods"]], tris=s["tris"], rest=s["rest"],
                                     low=unreal(lo, hi)[0], high=unreal(lo, hi)[1]))
    for pre, tab, dutch in (("char", people.PEOPLE, None), ("sea", sea.SEA, SEA)):
        for n in tab:
            i = f"{pre}_{n}"
            if i in kept:
                man["parts"].append(kept[i])
                man["rows"][i], man["clips"][i] = was["rows"][i], was["clips"][i]
                continue
            s, j = read(out, i), read(out, i + "_clips")
            lo, hi = moving(out, i, np.load(os.path.join(out, "work", i + "_bones.npy")))
            e = dict(id=i, kind=pre, name=n, dutch=dutch[n] if dutch else people.PEOPLE[n]["name"], bones=i, tints=s.get("tints"), hide=0, glass=s["glass"], strands=s.get("strands", 0), lods=[x["mesh"] for x in s["lods"]], tris=s["tris"], rest=s["rest"],
                     low=unreal(lo, hi)[0], high=unreal(lo, hi)[1], nb=len(j["bones"]))
            if pre == "char":
                at = people.rig(n)[0].J["neck"]
                e["neck"], e["hairtint"] = [round(float(at[0]) * 100, 2), round(float(-at[1]) * 100, 2), round(float(at[2]) * 100, 2)], people.PEOPLE[n]["tints"][1]
                e["tints"] = [(.5, .5, .5)] * 3 + [people.PEOPLE[n]["tints"][0]]
            for k in ("length", "water", "ground", "height", "span"):
                if k in j:
                    e[k] = j[k]
            man["parts"].append(e)
            man["rows"][i] = j["rows"]
            man["clips"][i] = j["clips"]
    with open(os.path.join(out, "hero.json"), "w") as f:
        json.dump(man, f, indent=1)
    return man, J


def num(x):
    s = f"{x:.4f}".rstrip("0")
    return (s + "0" if s.endswith(".") else s) + "f"


def colour(c):
    r = paint.lin(np.array(c, float))
    return "FLinearColor(" + ",".join(num(v) for v in r) + ")"


def vec(v):
    return "FVector3f(" + ",".join(num(x) for x in v) + ")"


def clip(c):
    return '{TEXT("%s"),%d,%d,%s,%s}' % (c["name"], c["first"], c["frames"], "true" if c["loop"] else "false", num(c["speed"] or 0))


def main(out, root):
    man, J = collect(out)
    by = lambda k: [p for p in man["parts"] if p["kind"] == k]  # noqa: E731
    path = lambda p: f'TEXT("{GAME}/Meshes/SM_{p["id"]}.SM_{p["id"]}")'  # noqa: E731
    L = []
    add = L.append
    add(f"""// Made by Tools/hero/table.py (blender -b --python Tools/hero/build.py). Do not edit by hand.
//
// The hero, the people of the story and the animals of the sea: which mesh, which rows, which colours.
//
// HOW TO DRAW. Every part is a static mesh that moves in its material (M_Hero), so it goes in an instanced static mesh component with
// SEVEN custom data floats, the same seven as the figures in IslandFolk:
//   0 random 0..1   1 shade (1 = as it is)   2 row A   3 row A last frame   4 row B   5 row B last frame   6 blend 0 (A) .. 1 (B)
// A row is FClip::First + frame; frames may be broken (a half is halfway). A clip has one row more than Frames: for a loop the copy of its first
// frame, so First+Frac(phase)*Frames runs round without a seam; for a clip that does not loop use First+Min(frame,Frames-1).
// Going round a loop: give "last frame" the new row too when it jumps back (as AnimateHero does), or the figure is blurred for one frame.
// A row below zero (-1) is the rest pose.
//
// THE HERO is three components (head, outfit, hat) with the SAME transform and the SAME seven floats. They share one table, Clips[].
//   - the pivot is on the ground between the feet, he looks along +Y of the mesh: FRotator(0,Face-90,0), like the old figure. Scale 1 = {J['height']:.2f} m tall
//   - skin: SetVectorParameterValue(TintA) of the head is the skin. Give the outfit the same colour in TintD (bare hands, arms, legs)
//   - with a hat on: set HideHair of the HEAD's material to the hat's HideHair (0 when bareheaded); the hair then fits under it
// PEOPLE have their own rows (their own seven floats), colours are baked in. ANIMALS too; the fish can be tinted (TintA, TintB).
#pragma once
#include "CoreMinimal.h"

namespace IslandHero
{{
struct FClip {{ const TCHAR* Name; int16 First,Frames; bool Loop; float Speed; }};                    // speed in m/s at scale 1; 0 = on the spot
struct FPart                                                                                         // low and high: the bounds over all clips, in cm
{{
    const TCHAR* Id; const TCHAR* Dutch; const TCHAR* Mesh;
    FVector3f Low,High; float HideHair;
    FLinearColor Tint[4];                                                                            // good first colours for TintA..TintD (linear)
}};""")
    for nm, kind, none in (("EHead", "head", False), ("EOutfit", "outfit", False), ("EHat", "hat", True)):
        add(f"enum class {nm} : uint8 {{ {'None, ' if none else ''}{', '.join(camel(p['name']) for p in by(kind))}, Count }};")
    add(f"enum class EClip : uint8 {{ {', '.join(camel(c['name']) for c in J['clips'])}, Count }};")
    add(f"enum class ECharacter : uint8 {{ {', '.join(camel(p['name']) for p in by('char'))}, Count }};")
    add(f"enum class ECast : uint8 {{ {', '.join(camel(c) for c in CAST)}, Count }};                       // the clips of a person, in this order")
    add(f"enum class EAnimal : uint8 {{ {', '.join(camel(p['name']) for p in by('sea'))}, Count }};")
    add("")
    for nm, kind in (("Heads", "head"), ("Outfits", "outfit"), ("Hats", "hat")):
        add(f"// TintA..TintD: {', '.join(x for x in REGIONS[kind] if x)}")
        add(f"static const FPart {nm}[]={{")
        if kind == "hat":
            add('    {TEXT(""),TEXT("Geen"),nullptr,FVector3f(0.f),FVector3f(0.f),0.f,{FLinearColor::White,FLinearColor::White,FLinearColor::White,FLinearColor::White}},')
        for p in by(kind):
            t = [tuple(c) for c in (p["tints"] or [])] + [(.5, .5, .5)] * 4
            add(f'    {{TEXT("{p["name"]}"),TEXT("{p["dutch"]}"),{path(p)},{vec(p["low"])},{vec(p["high"])},{num(p["hide"])},{{{",".join(colour(c) for c in t[:4])}}}}},')
        add("};")
    notes = dict(jump="leaves the ground at frame 7, then blend to Air", air="hangs in the air", land="starts as the feet touch", fall="arms and legs spread, belly down", chute="hangs under a parachute", tread="upright in the water, the head out",
                 crawl="on the surface, level", dive="under water, level, frog kick", point="the arm is out from frame 15 to 56", drive="hands on a wheel", steer="not for playing: frame 0 = wheel full left, 15 = straight, 30 = full right", ride="a passenger, holds on",
                 cheer="jumps, off the ground at frames 5..16")
    add("\n// The hero's clips, 30 rows a second at their own speed; for another speed play them speed/Speed times as fast.")
    add("static const FClip Clips[]={")
    for c in J["clips"]:
        add(f"    {clip(c)}," + (f"          // {notes[c['name']]}" if c["name"] in notes else ""))
    add("};")
    g, wh = J["grip"], J["wheel"]
    add(f"""constexpr int Rows={J['rows']};
constexpr int JumpOff=7;                                  // frame of Jump in which the feet leave the ground
constexpr float Tall={num(J['height'] * 100)};                         // cm, at scale 1
// Heights above the pivot, in cm at scale 1.
constexpr float WaterLine={num(J['water'] * 100)};                     // Tread and Crawl: put the pivot this far BELOW the surface of the water
constexpr float BodyMiddle={num(65)};                    // Dive, Fall, Crawl: the middle of the body (turn and bank about this point)
constexpr float SeatHeight={num(J['seat'] * 100)};                    // Drive, Steer, Ride: the top of the seat
static const FVector3f WheelAt({num(wh['at'][0] * 100)},{num(-wh['at'][1] * 100)},{num(wh['at'][2] * 100)});         // the middle of the steering wheel his hands hold, in the space of the mesh (he looks along +Y)
constexpr float WheelRadius={num(wh['r'] * 100)},WheelTilt={num(wh['tilt'])};       // cm, degrees away from upright
static const FVector3f ChuteGrip({num(g[0] * 100)},{num(-g[1] * 100)},{num(g[2] * 100)});     // Chute: the left hand, the right one is at -X

struct FCharacter {{ const TCHAR* Id; const TCHAR* Dutch; const TCHAR* Mesh; FVector3f Low,High; float Tall; FClip Clips[int(ECast::Count)]; }};
static const FCharacter Characters[]={{""")
    for p in by("char"):
        cl = {c["name"]: c for c in man["clips"][p["id"]]}
        add(f'    {{TEXT("{p["name"]}"),TEXT("{p["dutch"]}"),{path(p)},{vec(p["low"])},{vec(p["high"])},{num(p["height"] * 100)},\n        {{{",".join(clip(cl[c]) for c in CAST)}}}}},')
    add("""};

// The pivot of an animal is the middle of its body; it looks along +Y, like the people. Lengths in metres: they have their real size.
// Water: how far the surface lies above the pivot when it plays its last clip upright (the dolphin's Nod). Ground: where its belly or feet are (below the pivot).
struct FAnimal { const TCHAR* Id; const TCHAR* Dutch; const TCHAR* Mesh; FVector3f Low,High; float Length,Water,Ground; int Count; FClip Clips[3]; };
static const FAnimal Animals[]={""")
    for p in by("sea"):
        cl = man["clips"][p["id"]]
        pad = ",{nullptr,0,1,true,0.f}" * (3 - len(cl))
        add(f'    {{TEXT("{p["name"]}"),TEXT("{p["dutch"]}"),{path(p)},{vec(p["low"])},{vec(p["high"])},{num(p["length"])},{num(p.get("water", 0) * 100)},{num(p.get("ground", 0) * 100)},{len(cl)},{{{",".join(clip(c) for c in cl)}{pad}}}}},')
    add("};\n\n// Good colours to choose from (linear).")
    for n, cs in PALETTES.items():
        add(f"static const FLinearColor {n}Colours[]={{{','.join(colour(c) for c in cs)}}};")
    add("""
static_assert(UE_ARRAY_COUNT(Heads)==int(EHead::Count)&&UE_ARRAY_COUNT(Outfits)==int(EOutfit::Count)&&UE_ARRAY_COUNT(Hats)==int(EHat::Count),"IslandHero: parts");
static_assert(UE_ARRAY_COUNT(Clips)==int(EClip::Count)&&UE_ARRAY_COUNT(Characters)==int(ECharacter::Count)&&UE_ARRAY_COUNT(Animals)==int(EAnimal::Count),"IslandHero: clips");
}""")
    dst = os.path.join(root, "Source", "Eiland")
    if not os.path.isdir(dst):
        dst = out
    with open(os.path.join(dst, "IslandHero.inl"), "w", encoding="utf8", newline="\n") as f:
        f.write("\n".join(L) + "\n")
    print(f"HERO table: {len(man['parts'])} parts in {os.path.join(dst, 'IslandHero.inl')}", flush=True)
