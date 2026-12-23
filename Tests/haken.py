#!/usr/bin/env python3
# haken.py <file> ...: do the brackets of a file close, and where does the depth go wrong? A function that starts at column 0 while something is still open is named.
import re,sys
bad=0
for p in sys.argv[1:]:
    s=open(p).read(); s=re.sub(r'R"\((.*?)\)"',lambda m:'\n'*m.group(0).count('\n'),s,flags=re.S)
    s=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])\'',lambda m:'\n'*m.group(0).count('\n'),s,flags=re.S)
    st=[]; ns=0
    for i,l in enumerate(s.split('\n'),1):
        if re.match(r'(void|bool|double|float|static|struct|namespace|const|int|class|[A-Z]\w+[&*]? \w+(::\w+)?\()',l) and any(c=='{' and not n for c,_,n in st): print(f'{p}:{i}: starts while {st[-1][0]} of line {st[-1][1]} is open'); bad=1; break
        name=bool(re.match(r'\s*(namespace\b|extern "C")',l)) or (l.strip()=='{' and re.match(r'\s*namespace\b',prev))
        for c in l:
            if c in '([{': st.append((c,i,name and c=='{'))
            elif c in ')]}':
                if not st or '([{'.index(st[-1][0])!=')]}'.index(c): print(f'{p}:{i}: {c} closes {st[-1] if st else None}'); bad=1; st=None; break
                st.pop()
        if st is None: break
        prev=l
    if st: print(f'{p}: left open {st[-3:]}'); bad=1
sys.exit(bad)
