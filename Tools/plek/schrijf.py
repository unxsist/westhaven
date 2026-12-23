"""Writes a plan (what carries and stops him in a place) as Source/Eiland/Island<X>.inl."""
from pathlib import Path


def schrijf(name, file, about, ns, head, tables, foot):
    import burcht as B
    out = ["// Made by Tools/plek/%s. Do not edit: change the plan there and run it again." % name, "// " + about, "#pragma once", '#include "IslandInside.h"', "namespace island", "{", "namespace %s" % ns, "{"]
    f = lambda r: ",".join(B.num(v) if not isinstance(v, (str, bool)) else ('"%s"' % v if isinstance(v, str) else "true" if v else "false") for v in r)
    for kind, nm, rows in tables:
        out.append("inline constexpr %s %s[]={" % (kind, nm))
        row = "    "
        for q in rows:
            q = "{" + (f(q[:-1]) + ",%d" % q[-1] if kind == "Door" else f(q)) + "},"
            if len(row) + len(q) > 160:
                out.append(row)
                row = "    "
            row += q
        out.extend([row, "};"])
    out.extend(head)
    out.append("}")
    out.append(foot)
    out.append("}")
    (Path(__file__).resolve().parents[2] / "Source" / "Eiland" / file).write_text("\n".join(out) + "\n")
