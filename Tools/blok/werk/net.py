# after a guard at the start of a line gcc wants the next statement on a line of its own: put it there
import re,subprocess,sys
def fix(f,extra):
    for _ in range(60):
        r=subprocess.run(['g++','-std=c++20','-fsyntax-only','-Wall','-Wextra','-Wshadow','-ISource/Eiland','-ITests','-ITests/engine',*extra,f],capture_output=True,text=True).stderr
        m=re.search(r'^(%s):(\d+):(\d+): warning: this .*Wmisleading.*\n(?:.*\n)*?\1:(\d+):(\d+): note: \.\.\.this statement'%re.escape(f),r,re.M)
        if not m: break
        s=open(f,encoding='utf8').read().split('\n'); n=int(m[4])-1; c=int(m[5])-1; l=s[n].encode(); a,b=l[:c].decode().rstrip(),l[c:].decode(); ind=re.match(r' *',s[n])[0]
        if not a.strip(): print('?',f,n+1); break
        s[n:n+1]=[a,ind+b]; open(f,'w',encoding='utf8').write('\n'.join(s))
    print(f); [print('  ',x[:230]) for x in r.split('\n') if 'warning' in x or 'error' in x]
for f in sys.argv[1:]: fix(f,[])
