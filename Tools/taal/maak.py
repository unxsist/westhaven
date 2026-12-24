#!/usr/bin/env python3
"""Tools/taal/tekst.en.txt and stem.en.json (with the Dutch lines of Tools/ElevenAudio.json) -> Source/Eiland/IslandTaal.inl."""
import json, sys
from pathlib import Path
R = Path(__file__).resolve().parents[2]
T = {}
def add(nl, en, where):
    k = nl.casefold(); shout = nl.isupper()
    if k in T and T[k][1].casefold() != en.casefold(): print("twice, and not the same:", nl, "|", T[k][1], "|", en, where)
    if k not in T or T[k][0].isupper() and not shout: T[k] = (nl, en)
for n, l in enumerate((R/"Tools/taal/tekst.en.txt").read_text("utf8").splitlines(), 1):
    if not l or l.startswith("# Dutch"): continue
    nl, en = l.split("|"); assert nl and en, (n, l)
    assert nl.count("*") == en.count("*") and nl.count("#") >= en.count("#"), (n, l); add(nl, en, n)
stem = json.loads((R/"Tools/taal/stem.en.json").read_text("utf8"))
for v in json.loads((R/"Tools/ElevenAudio.json").read_text("utf8"))["voice"]:
    if v["key"] in stem: add(v["text"], stem[v["key"]], v["key"])
def q(s): return 'TEXT("' + s.replace("\\", "\\\\").replace('"', '\\"') + '")'
out = "".join(f"    {{{q(a)},{q(b)}}},\n" for a, b in sorted(T.values()))
(R/"Source/Eiland/IslandTaal.inl").write_text("// Made by Tools/taal/maak.py: do not change it here.\n" + out, "utf8")
print(len(T), "texts")
