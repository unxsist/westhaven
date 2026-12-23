"""Puts his eyes where his drawn head is, in the rides of round six (Tools/SeatsWagens.json), and writes the table (cabines.py). Run it when Tests/Oog.cpp says
that they are not there any more: after a change of a seat, a wheel or of how he sits. python3 Tools/wagens/ogen.py <the program of Tests/Oog.cpp>"""
import json, subprocess, sys
from pathlib import Path
root = Path(__file__).resolve().parents[2]
f = root / "Tools/SeatsWagens.json"
rows = json.loads(f.read_text())
n = 0
for line in subprocess.run([str(Path(sys.argv[1]).resolve()), "eyes"], capture_output=True, text=True, check=True).stdout.splitlines():
    id, x, y, z = line.split()
    if id in rows:
        new = [round(float(v), 2) for v in (x, y, z)]
        n += new != rows[id]["eye"]; rows[id]["eye"] = new
f.write_text("{\n" + ",\n".join(' "%s": %s' % (k, json.dumps(v)) for k, v in rows.items()) + "\n}\n")
print(n, "eyes moved, of", len(rows))
exec(compile((root / "Tools/wagens/cabines.py").read_text(), str(root / "Tools/wagens/cabines.py"), "exec"))
