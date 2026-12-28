"""verzet.py <file> <S|P|K|V> [from-to ...] : writes at::KX(x),at::KY(y) and so on where a pair of bare numbers in the code is an old place on that site.
Only on the lines given (or all). Prints every line it changed, and those with a number left that may belong to the site: these need a human eye."""
import re,sys
box={'S':(640,880,-95,95),'P':(-1430,-735,-25,118),'K':(-745,-425,40,232),'V':(-650,910,-118,118)}
f,s=sys.argv[1:3]; lines=set(); a,b,c,d=box[s]
for r in sys.argv[3:]: p,*q=r.split('-'); lines|=set(range(int(p),int(q[0] if q else p)+1))
n=r'-?(?:\d+(?:\.\d*)?|\.\d+)'; out=[]; left=[]
def pair(m):
    x,y=float(m[1]),float(m[3])
    return 'at::%sX(%s)%sat::%sY(%s)'%(s,m[1],m[2],s,m[3]) if a<=x<=b and c<=y<=d and abs(x)>=(40 if s=='V' else 100) else None
def go(l):
    r='';i=0;p=re.compile(r'(?<![\w.(])('+n+r')(\s*,\s*)('+n+r')(?![\w.])')
    p=re.compile(r'(?<![\w.])('+n+r')(\s*,\s*)('+n+r')(?![\w.])')
    while (m:=p.search(l,i)):
        w=pair(m)
        if m.start() and l[m.start()-1]=='-' : w=None
        if w: r+=l[i:m.start()]+w; i=m.end()
        else: r+=l[i:m.end(1)]; i=m.end(1)
    return r+l[i:]
for k,l in enumerate(open(f),1):
    code,_,rem=l.partition('//')
    if (not lines or k in lines) and 'at::' not in code: new=go(code)
    else: new=code
    if new!=code: print('%d: %s'%(k,new.strip()[:260]))
    t=re.sub(r'at::\w+\([^()]*\)','@',new)
    if (not lines or k in lines) and any(a<=float(m)<=b and abs(float(m))>=100 for m in re.findall(r'(?<![\w.])'+n+r'(?![\w])',t)): left.append('%d: %s'%(k,t.strip()[:230]))
    out.append(new+(_+rem if _ else ''))
open(f,'w').write(''.join(out)); print('--- look at:'); print('\n'.join(left))
