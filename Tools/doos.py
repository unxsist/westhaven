#!/usr/bin/env python3
"""One page out of the black box: what went wrong in a play session, to be read in a minute.

  python3 Tools/doos.py                        the newest file of the game in this folder (Saved/Doos)
  python3 Tools/doos.py <file or folder>       that one, or the newest of that folder
  python3 Tools/doos.py <folder> --alles       one line for every session in it
  python3 Tools/doos.py <file> --html out.html the same page with a map and the minutes drawn
  python3 Tools/doos.py <folder> --avond       one page over the last time they played: all sessions together, until there was nobody for three hours (--html as well)

What the words in the file mean stands in Source/Eiland/IslandDoos.h. No names in it, and this only reads."""
import html, os, sys
from collections import Counter, defaultdict
from datetime import datetime, timedelta

KNOP = {"Escape": "Esc", "SpaceBar": "spatie", "BackSpace": "backspace", "RightMouseButton": "rechtermuisknop", "MiddleMouseButton": "muiswiel", "Tab": "Tab", "Enter": "Enter",
        "Gamepad_FaceButton_Bottom": "kruisje", "Gamepad_FaceButton_Right": "rondje", "Gamepad_FaceButton_Left": "vierkantje", "Gamepad_FaceButton_Top": "driehoekje", "Gamepad_Special_Right": "Options",
        "Gamepad_Special_Left": "Create", "Gamepad_DPad_Up": "pijl omhoog", "Gamepad_DPad_Down": "pijl omlaag", "Gamepad_DPad_Left": "pijl links", "Gamepad_DPad_Right": "pijl rechts",
        "Gamepad_LeftShoulder": "L1", "Gamepad_RightShoulder": "R1", "Gamepad_LeftThumbstick": "linkerstick in", "Gamepad_RightThumbstick": "rechterstick in", "Westhaven_Touch": "touchpad"}
UIT = {"zelf": "kwam zelf los", "R": "met R", "stapte-uit": "stapte uit", "kaart": "via de kaart", "garage": "via de garage", "hield-op": "gaf het op", "verzet": "werd verzet", "scherm": "ging naar een scherm"}


def lees(pad):
    d = {"plek": defaultdict(list), "tel": {}, "scherm": {}, "s": [], "druk": [], "beeld": [], "landing": [], "rit": [], "vak": [], "min": [], "heel": False}
    for r in open(pad, encoding="utf-8", errors="replace"):
        r = r.rstrip("\n"); kop, _, waar = r.partition(" | "); w = kop.split()
        if not w: continue
        kv = dict(x.split("=", 1) for x in w[1:] if "=" in x); kv["waar"] = waar
        for k in ("n", "som", "meest", "t", "x", "y", "ms", "na", "kort", "leeg", "daalt", "hoog", "v", "s", "km", "op", "af", "over"):
            if k in kv: kv[k] = float(kv[k])
        a = w[0]
        if a in ("begin", "bouw", "speler"): d[a] = " ".join(w[1:])
        elif a in ("duur", "spel", "beelden", "gat"): d[a] = float(w[1])
        elif a == "scherm": d["scherm"][w[1]] = kv
        elif a == "s": d["s"].append((float(w[1]), w[2], float(w[3]), w[4]))
        elif a == "druk": d["druk"].append((w[1], w[2], int(w[3])))
        elif a == "tel": d["tel"][w[1]] = kv
        elif a == "weg": d["weg"] = kv
        elif a == "kaart": d["kaart"] = kv
        elif a == "traag": d["traag"] = int(kv["n"])
        elif a == "traagmin": d["min"] = [int(x) for x in w[1:]]
        elif a == "beeld": d["beeld"].append(kv)
        elif a == "landing": d["landing"].append((w[1], kv))
        elif a == "rit": d["rit"].append((w[1], kv))
        elif a == "vak":
            for x in w[1:]:
                p, _, t = x.partition(":"); i, j = p.split(","); d["vak"].append((int(i), int(j), float(t)))
        elif a == "einde": d["heel"] = True
        elif a != "doos": d["plek"][a].append(kv)
    return d


def min_(s): return f"{s/60:.0f} min" if s >= 90 else f"{s:.0f} s"
def om(t): return f"{int(t)//60}:{int(t)%60:02d}"
def knop(k): return KNOP.get(k, k.replace("-", " "))
def keer(n): return f"{int(n)}×"


def regels(d):
    """The page as (heading, [lines]); the heading says whether something is the matter: ! look at this, . fine."""
    uit = []; spel = max(d.get("spel", 0), 1); uur = spel / 3600; tel = lambda k: int(d["tel"].get(k, {}).get("n", 0))
    # The remarks first: what somebody should look at.
    let = []
    vast = d["plek"]["vast"]
    if vast:
        lang = [v for v in vast if v["meest"] >= 5 or v["n"] >= 2]
        if lang: let.append(f"{keer(sum(v['n'] for v in vast))} vast, het langst {vast[0]['meest']:.0f} s bij {vast[0]['waar']}")
    if d.get("kaart"): let.append(f"de grafische kaart was vol: {d['kaart']['over']:.0f} MB te weinig, {min_(d['kaart']['s'])} lang, voor het eerst om {om(d['kaart']['t'])}")
    if tel("klem"): let.append(f"{keer(tel('klem'))} door het spel uit een klem getild")
    s = d["scherm"]; p = s.get("pauze")
    per = [(n, s[n]) for n in ("speeldoos", "potlood", "kaart", "samen", "kleren") if n in s and s[n]["kort"] >= 3 and s[n]["kort"] >= .4 * s[n]["n"]]
    for n, x in per: let.append(f"{n} {keer(x['kort'])} van de {int(x['n'])} binnen 3 s weer dicht: waarschijnlijk per ongeluk open")
    if p and spel > 600 and p["n"] / uur > 20: let.append(f"de pauze ging {keer(p['n'])} open ({p['n']/uur:.0f} per uur)")
    # The same picture again and again, because it shuts the pause every time; and the pause only as the way to another screen.
    i = 0; e = d["s"]
    while i < len(e):
        j = i
        while e[i][1] == "pauze" and j + 1 < len(e) and e[j + 1][1] == "pauze" and e[j + 1][3] == e[i][3] and e[j + 1][0] - e[j][0] - e[j][2] < 5: j += 1
        if j - i >= 2 and e[i][3] not in ("vanzelf", "Escape", "Gamepad_FaceButton_Right", "Gamepad_Special_Right"): let.append(f"{j-i+1}× achter elkaar de pauze in voor {knop(e[i][3])}, na {om(e[i][0])}")
        i = j + 1
    zoek = [a[2] for a, b in zip(e, e[1:]) if a[1] == "pauze" and b[1] == "garage" and abs(b[0] - a[0] - a[2]) < .1]
    if len(zoek) >= 5: let.append(f"{len(zoek)}× de pauze in om bij de garage te komen, gemiddeld {sum(zoek)/len(zoek):.0f} s zoeken")
    if d.get("traag", 0) / max(1, d.get("beelden", 1)) > .002: let.append(f"{d['traag']} beelden trager dan 25 ms ({100*d['traag']/max(1,d['beelden']):.2f} %)")
    dood = d["plek"]["dood"]
    for x in dood:
        if x["n"] >= 3: let.append(f"{knop(x.get('hoe','?'))} deed {keer(x['n'])} niets bij {x['waar']}")
    if tel("ruk") + tel("schuif") >= 5: let.append(f"camera schokte {keer(tel('ruk')+tel('schuif'))}")
    bijna = [k for h, k in d["landing"] if h == "bijna"]; stuk = [k for h, k in d["landing"] if h in ("hard", "knal")]
    if len(bijna) + len(stuk) >= 2: let.append(f"landen lukte {keer(len(bijna)+len(stuk))} niet zacht ({len(bijna)} bijna, {len(stuk)} hard of met een knal)")
    uit.append(("Kijk hiernaar" if let else "Niets dat opvalt", let))

    def plek(v, eenheid="", uitleg=False):
        r = f"{keer(v['n']):>4} {v['waar']} ({v['x']:.0f}, {v['y']:.0f}), {v['rit'].replace('-', ' ')}"
        if eenheid: r += f", {'langst' if eenheid == 's' else 'hardst'} {v['meest']:.0f} {eenheid}"
        if uitleg and v.get("hoe"): r += f", {UIT.get(v['hoe'], v['hoe'].replace("na-", "vlak na "))}"
        return r + f", na {om(v['t'])}"
    def lijst(kop, k, hoeveel, eenheid="", uitleg=False):
        if d["plek"][k]: uit.append((f"{kop}: {keer(tel(k))}", [plek(v, eenheid, uitleg) for v in d["plek"][k][:hoeveel]]))
    lijst("Vast", "vast", 6, "s", True); lijst("Lang op een plek", "stil", 4, "s"); lijst("Teruggezet met R", "terug", 4); lijst("Uit een klem getild", "klem", 3); lijst("Door het spel verzet", "vanzelf", 3)
    lijst("Harde klappen (m/s kwijt)", "klap", 4, "m/s"); lijst("Zijn rit ontplofte", "knal", 3)
    if d["plek"]["slip"]:
        w = d.get("weg", {}); lijst("Van de weg af en er zo weer op", "slip", 4, "s"); uit[-1][1].append(f"     op de weg {min_(w.get('op',0))}, ernaast {min_(w.get('af',0))}")
    lijst("Camera klem achter hem", "duw", 3, "s"); lijst("Camera zwaaide (graden)", "ruk", 3, "°", True); lijst("Camera versprong", "schuif", 3, "m", True)
    if d["landing"]:
        c = Counter(h for h, _ in d["landing"]); r = [", ".join(f"{keer(n)} {h}" for h, n in c.most_common())]
        r += [f"     {h}: {k['waar']}, {k['rit'].replace('-', ' ')}, " + (f"tot {k['hoog']:.0f} m boven de grond" if h == "bijna" else f"daalde {k['daalt']:.0f} m/s") + f", na {om(k['t'])}" for h, k in d["landing"] if h != "zacht"][:4]
        uit.append(("Landen", r))
    if dood: uit.append((f"Drukken die niets deden: {keer(tel('dood'))}", [f"{keer(x['n']):>4} {knop(x.get('hoe','?'))} bij {x['waar']}, {x['rit'].replace('-', ' ')}" for x in dood[:6]]))

    # Screens: how long, what he did there, what came next.
    r = []; na = defaultdict(Counter); door = defaultdict(Counter)
    for i, (t, wat, duur, weg) in enumerate(d["s"]):
        door[wat][weg] += 1; v = d["s"][i + 1] if i + 1 < len(d["s"]) else None
        na[wat][v[1] if v and abs(v[0] - t - duur) < .1 else "spel"] += 1
    for n, x in sorted(s.items(), key=lambda e: -e[1]["som"]):
        if n in ("titel", "film"): continue
        z = f"{n:<10}{keer(x['n']):>4}, {min_(x['som'])} samen, {x['som']/max(1,x['n']):.0f} s per keer"
        if x["kort"]: z += f", {int(x['kort'])} binnen 3 s dicht"
        if x["leeg"]: z += f", {int(x['leeg'])} klikken naast alles"
        r.append(z)
        if n == "pauze":
            r.append("           daarna: " + ", ".join(f"{a} {keer(b)}" for a, b in na[n].most_common(5))); r.append("           dicht met: " + ", ".join(f"{knop(a)} {keer(b)}" for a, b in door[n].most_common(6)))
    if r: uit.append((f"Schermen: {min_(sum(x['som'] for n, x in s.items() if n not in ('titel','film')))} van de {min_(d.get('duur',0))}", r))
    k = Counter()
    for sch, wat, n in d["druk"]:
        if sch == "spel": k[wat] += n
    if k: uit.append(("Knoppen in het spel", ["     " + ", ".join(f"{knop(a)} {keer(b)}" for a, b in k.most_common(12))]))

    m = d["min"]; r = []
    if d.get("traag"):
        erg = sorted(range(len(m)), key=lambda i: -m[i])[:3]
        r.append("     de ergste minuten: " + ", ".join(f"minuut {i+1} ({m[i]})" for i in erg if m[i]))
        for b in d["beeld"][:4]: r.append(f"     {b['ms']:.0f} ms bij {b['waar']}, {b['rit'].replace('-', ' ')}, om {om(b['t'])}" + (f", {b['na']:.1f} s na een scherm of sprong" if b["na"] < 4 else "") + (f", in {b['in']}" if b["in"] != "spel" else ""))
    uit.append((f"Trage beelden (meer dan 25 ms): {d.get('traag',0)} van de {int(d.get('beelden',0))}, gemiddeld {d.get('beelden',0)/max(1,d.get('duur',1)):.0f} per seconde", r))
    if d["rit"]: uit.append(("Waarmee", [f"     {n.replace('-', ' '):<24}{min_(x['s']):>7}{x['km']:7.1f} km  {keer(x['n'])}" for n, x in d["rit"][:8]]))
    return uit


def begon(naam):
    """When a session began, out of the name of its file."""
    try: return datetime.strptime(os.path.basename(naam)[:19], "%Y-%m-%d_%H-%M-%S")
    except ValueError: return None


def avond(map_):
    """The files of the last time they played: back from the newest one until there was nobody for three hours."""
    f = sorted((t, os.path.join(map_, x)) for x in os.listdir(map_) if x.endswith(".txt") and "_speler" in x and (t := begon(x)))
    if not f: return []
    r = [f[-1]]
    for t, x in reversed(f[:-1]):
        if t + timedelta(seconds=lees(x).get("duur", 0)) < r[-1][0] - timedelta(hours=3): break
        r.append((t, x))
    return [(t, lees(x)) for t, x in reversed(r)]


def avondblad(alle):
    """One page over all of them: who played when, and then what stands out over the whole evening. Same shape as regels()."""
    uit = []; wie = lambda d: "speler " + d.get("speler", "?").split()[0]; kant = lambda d: {"links": ", linker helft", "rechts": ", rechter helft"}.get(d.get("speler", "? ?").split()[-1], "")
    spel = sum(d.get("spel", 0) for _, d in alle); duur = sum(d.get("duur", 0) for _, d in alle)
    r = []
    for t, d in alle:
        eind = t + timedelta(seconds=d.get("duur", 0)); rit = d["rit"][0][0].replace("-", " ") if d["rit"] else "niets"; mis = "" if d["heel"] else ", HOUDT PLOTSELING OP (omgevallen, of nog bezig)"
        r.append(f"{t:%H:%M}-{eind:%H:%M}  {wie(d)}{kant(d)}, {min_(d.get('spel', 0))} in het spel, het meest: {rit}{mis}")
    uit.append((f"Wie speelde er: {len(alle)} keer het spel aan, {min_(spel)} gespeeld", r))
    # What would I look at first? The loudest remarks of every session.
    let = [f"{t:%H:%M} {wie(d)}: {x}" for t, d in alle for x in regels(d)[0][1][:4]]
    uit.insert(0, ("Kijk hiernaar" if let else "Niets dat opvalt", let[:12]))

    # The screens, of everybody together.
    sch = defaultdict(lambda: [0, 0., 0, 0]); weg = defaultdict(Counter)
    for _, d in alle:
        for n, x in d["scherm"].items():
            for i, k in enumerate(("n", "som", "kort", "leeg")): sch[n][i] += x[k]
        for _, wat, _, hoe in d["s"]: weg[wat][hoe] += 1
    r = [f"{n:<10}{keer(x[0]):>4}, {min_(x[1])} samen, {x[1]/max(1, x[0]):.0f} s per keer" + (f", {int(x[2])} binnen 3 s dicht" if x[2] else "") + (f", {int(x[3])} klikken naast alles" if x[3] else "") + (", dicht met " + ", ".join(knop(a) for a, _ in weg[n].most_common(2)) if weg[n] else "")
         for n, x in sorted(sch.items(), key=lambda e: -e[1][1]) if n not in ("titel", "film")]
    uit.append((f"Schermen: {min_(sum(x[1] for n, x in sch.items() if n not in ('titel', 'film')))} van de {min_(duur)}", r))

    def samen(k):
        """Places of all sessions within 40 metres of each other are one line."""
        p = []
        for _, d in alle:
            for v in d["plek"][k]:
                zelfde = next((q for q in p if q["waar"] == v["waar"] and abs(q["x"] - v["x"]) + abs(q["y"] - v["y"]) < 40 and q.get("hoe") == v.get("hoe")), None)
                if zelfde: zelfde["n"] += v["n"]; zelfde["som"] += v["som"]; zelfde["meest"] = max(zelfde["meest"], v["meest"]); zelfde["wie"].add(wie(d))
                else: p.append(dict(v, wie={wie(d)}))
        return p
    stil = sorted(samen("stil"), key=lambda v: -v["som"])[:7]
    if stil: uit.append(("Waar hij lang bleef staan", [f"{min_(v['som']):>7}  {v['waar']} ({v['x']:.0f}, {v['y']:.0f}), {v['rit'].replace('-', ' ')}" + (f", {keer(v['n'])}" if v["n"] > 1 else "") + f", {' en '.join(sorted(v['wie']))}" for v in stil]))
    vast = sorted(samen("vast"), key=lambda v: -v["som"])[:6]
    if vast: uit.append(("Waar hij niet verder kon", [f"{keer(v['n']):>4} {v['waar']} ({v['x']:.0f}, {v['y']:.0f}), {v['rit'].replace('-', ' ')}, het langst {v['meest']:.0f} s, {UIT.get(v.get('hoe', ''), v.get('hoe', ''))}" for v in vast]))
    dood = Counter()
    for v in samen("dood"): dood[knop(v.get("hoe", "?"))] += int(v["n"])
    waar = defaultdict(Counter)
    for v in samen("dood"): waar[knop(v.get("hoe", "?"))][v["waar"]] += int(v["n"])
    if dood: uit.append((f"Wat hij voor niets indrukte: {keer(sum(dood.values()))}", [f"{keer(n):>4} {k}, het meest bij {waar[k].most_common(1)[0][0]}" for k, n in dood.most_common(8)]))

    # The pace of the pictures, for each of them: a half and a whole screen are not the same.
    r = []
    for t, d in alle:
        n = d.get("beelden", 0); r.append(f"{t:%H:%M} {wie(d)}{kant(d)}: gemiddeld {n/max(1, d.get('duur', 1)):.0f} beelden per seconde, {d.get('traag', 0)} trage ({100*d.get('traag', 0)/max(1, n):.2f} %)" + (f", ergste {max(b['ms'] for b in d['beeld']):.0f} ms" if d["beeld"] else ""))
        if d.get("kaart"): r.append(f"      de grafische kaart was {min_(d['kaart']['s'])} vol, {d['kaart']['over']:.0f} MB te weinig")
    uit.append(("Hoe vloeiend het was (een beeld van meer dan 25 ms is traag)", r))
    rit = Counter(); km = Counter()
    for _, d in alle:
        for n, x in d["rit"]: rit[n] += x["s"]; km[n] += x["km"]
    if rit: uit.append(("Waarmee", [f"{min_(s):>7}  {n.replace('-', ' ')}, {km[n]:.1f} km" for n, s in rit.most_common(8)]))
    return uit


def avondkop(alle): return f"De avond van {alle[0][0]:%d-%m-%Y}, {alle[0][0]:%H:%M} tot {max(t + timedelta(seconds=d.get('duur', 0)) for t, d in alle):%H:%M}"


def kop(d): return f"Speler {d.get('speler','?').replace(' heel','')}, {d.get('begin','?')}, {min_(d.get('duur',0))} waarvan {min_(d.get('spel',0))} in het spel" + ("" if d["heel"] else "  (bestand niet heel)")


def tekst(d):
    r = [kop(d), ""]
    for k, l in regels(d): r += [k] + [("  - " + x if k == "Kijk hiernaar" else "  " + x) for x in l] + ([""] if l else [])
    return "\n".join(r)


def kaart(d):
    """Where he was: squares of 100 metres, darker is longer; the marks are where something went wrong. North is up."""
    v = d["vak"]
    if not v: return ""
    x0, x1 = min(a[0] for a in v) - 1, max(a[0] for a in v) + 2; y0, y1 = min(a[1] for a in v) - 1, max(a[1] for a in v) + 2; top = max(a[2] for a in v)
    s = [f'<svg viewBox="{x0} {-y1} {x1-x0} {y1-y0}" class="kaart" role="img" aria-label="Waar hij was">']
    for i, j, t in v: s.append(f'<rect x="{i}" y="{-j-1}" width=".94" height=".94" rx=".12" fill="var(--was)" fill-opacity="{.18+.82*(t/top)**.4:.2f}"><title>{t:.0f} s</title></rect>')
    maat = max(x1 - x0, y1 - y0) / 90
    for soort, kleur in (("klap", "var(--klap)"), ("vast", "var(--vast)")):
        for p in d["plek"][soort][:12]: s.append(f'<circle cx="{p["x"]/100:.2f}" cy="{-p["y"]/100:.2f}" r="{maat:.2f}" fill="{kleur}" stroke="var(--vel)" stroke-width="{maat/4:.2f}"><title>{html.escape(soort + ": " + p["waar"])} {int(p["n"])}×</title></circle>')
    return "".join(s) + '</svg><p class="uitleg"><b class="v">●</b> vast &nbsp; <b class="k">●</b> harde klap &nbsp; hoe donkerder een vak, hoe langer hij er was</p>'


def minuten(d):
    m = d["min"]
    if not any(m): return ""
    top = max(m); s = "".join(f'<rect x="{i+.1}" y="{20-19*n/top:.2f}" width=".8" height="{max(.15 if n else 0, 19*n/top):.2f}" fill="var(--traag)"><title>minuut {i+1}: {n}</title></rect>' for i, n in enumerate(m))
    return f'<h2>Trage beelden per minuut (hoogste {top})</h2><svg viewBox="0 0 {max(len(m),20)} 20.4" preserveAspectRatio="none" class="min" role="img" aria-label="Trage beelden per minuut">{s}</svg>'


def bladzij(d, alle=None):
    e = html.escape; r = ['<!doctype html><html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Zwarte doos</title><style>'
        ':root{--vel:#fff;--ink:#1c2430;--zacht:#5b6675;--was:#2f6fb5;--vast:#d9480f;--klap:#7b3fa0;--traag:#2f6fb5;--lijn:#d9dee5}@media(prefers-color-scheme:dark){:root{--vel:#151a21;--ink:#e6eaf0;--zacht:#9aa6b5;--was:#6aa7e8;--vast:#ff8a4c;--klap:#c792ea;--traag:#6aa7e8;--lijn:#2c3440}}'
        'body{margin:2rem auto;max-width:62rem;padding:0 1rem;font:15px/1.45 system-ui,sans-serif;background:var(--vel);color:var(--ink)}h1{font-size:1.25rem}h2{font-size:.98rem;margin:1.1rem 0 .2rem}ul{margin:0;padding-left:1.1rem}li{margin:.1rem 0}'
        '.let{border-left:4px solid var(--vast);padding:.1rem 1rem .5rem}.uitleg,li small{color:var(--zacht)}.v{color:var(--vast)}.k{color:var(--klap)}.kaart{width:100%;max-height:22rem;border:1px solid var(--lijn)}.min{width:100%;height:5rem;border-bottom:1px solid var(--lijn)}'
        '.rij{display:grid;grid-template-columns:repeat(auto-fit,minmax(20rem,1fr));gap:0 2rem}</style>', f"<h1>{e(avondkop(alle) if alle else kop(d))}</h1>"]
    alles = avondblad(alle) if alle else regels(d); k, l = alles[0]
    r.append(f'<div class="let"><h2>{e(k)}</h2><ul>' + "".join(f"<li>{e(x)}</li>" for x in l) + "</ul></div>" + (kaart(d) + minuten(d) if d else "") + '<div class="rij">')
    for k, l in alles[1:]: r.append(f"<section><h2>{e(k)}</h2><ul>" + "".join(f"<li>{e(' '.join(x.split()))}</li>" for x in l) + "</ul></section>")
    return "".join(r) + "</div></html>"


def main():
    a = sys.argv[1:]; uit = None
    if "--html" in a: i = a.index("--html"); uit = a[i + 1]; del a[i:i + 2]
    alles = "--alles" in a; nacht = "--avond" in a; a = [x for x in a if x not in ("--alles", "--avond")]
    # Without a name: the folder of the game we stand in (Saved next to its Binaries), or where Windows keeps it for a game without one.
    plek = [os.path.join("Saved", "Doos"), os.path.join("Eiland", "Saved", "Doos"), os.path.join("Windows", "Eiland", "Saved", "Doos"), os.path.join(os.environ.get("LOCALAPPDATA", "."), "Eiland", "Saved", "Doos")]
    wat = a[0] if a else next((p for p in plek if os.path.isdir(p)), None)
    if not wat: sys.exit("which one? python3 Tools/doos.py <file, or the folder Saved/Doos of the game>")
    if nacht:
        alle = avond(wat if os.path.isdir(wat) else os.path.dirname(wat))
        if not alle: sys.exit(f"no box in {wat}")
        if uit: open(uit, "w", encoding="utf-8").write(bladzij(None, alle)); print(uit)
        else: print(avondkop(alle) + "\n\n" + "\n".join("\n".join([k] + [("  - " if k == "Kijk hiernaar" else "  ") + x for x in l] + [""]) for k, l in avondblad(alle)))
        return
    if os.path.isdir(wat):
        f = sorted(x for x in os.listdir(wat) if x.endswith(".txt") and "_speler" in x)
        if not f: sys.exit(f"no box in {wat}")
        if alles:
            for x in f:
                d = lees(os.path.join(wat, x)); t = lambda k: int(d["tel"].get(k, {}).get("n", 0)); print(f"{kop(d)}: vast {t('vast')}, R {t('terug')}, klappen {t('klap')}, camera {t('ruk')+t('schuif')}, dood {t('dood')}, traag {d.get('traag',0)}")
            return
        wat = os.path.join(wat, f[-1])
    d = lees(wat)
    if uit: open(uit, "w", encoding="utf-8").write(bladzij(d)); print(uit)
    else: print(tekst(d))


if __name__ == "__main__": main()
