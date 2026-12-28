#!/usr/bin/env python3
"""Where the camera jolts: the worst up-and-down kicks and turns in a path of Tests/Held.cpp.   schok.py <csv> [how many]"""
import csv,sys
import numpy as np
N=['loopt','vliegt','muur','plafond','zit','zwaai','zweeft','boog','hangt','knielt','zeilt']
r=list(csv.DictReader(open(sys.argv[1]))); n=int(sys.argv[2]) if len(sys.argv)>2 else 8; G=lambda k:np.array([float(q[k]) for q in r]); t,z,oz,yaw,pit=G('t'),G('z'),G('oz'),np.unwrap(G('oyaw')),G('opitch'); d=G('doet').astype(int); ox,oy,x,y=G('ox'),G('oy'),G('x'),G('y')
vz=np.diff(oz)*60; az=np.diff(vz)*60; own=np.diff(np.diff(z))*3600; w=np.degrees(np.diff(yaw))*60; aw=np.diff(w)*60; q=np.degrees(np.diff(pit))*60
print('  up-down middle %.1f 90%% %.1f 99%% %.1f most %.1f | he himself middle %.1f 99%% %.1f | turns 99%% %.1f most %.1f gathers 99%% %.0f | nods 99%% %.1f most %.1f'%(*np.percentile(abs(az),[50,90,99,100]),*np.percentile(abs(own),[50,99]),*np.percentile(abs(w),[99,100]),np.percentile(abs(aw),99),*np.percentile(abs(q),[99,100])))
def worst(a,name):
    a=np.abs(a).copy(); out=[]
    for _ in range(n):
        i=int(np.argmax(a)); out.append('%.2f:%.0f %s>%s z%.1f eye%+.1f'%(t[i+1],a[i],N[d[i]],N[d[min(i+2,len(d)-1)]],z[i],oz[i]-z[i])); a[max(0,i-20):i+20]=0
    print('  '+name+' | '.join(out))
worst(az,'up-down: '); worst(w,'turns: '); worst(q,'nods: ')
