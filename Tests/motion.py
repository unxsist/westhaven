import csv,sys,math
from collections import OrderedDict
F="name frame dt act model kind ex ey ez lp ly lr fov px py pz yaw pitch bank speed vz air bx by bz tp ty tr wall above reach inner arm crane w0 s0 w1 s1 w2 s2 w3 s3 shz shp shr hero hx hy hz comp cue".split()
def load(p):
    shots=OrderedDict()
    for r in csv.reader(open(p,encoding='utf-8-sig')):
        if len(r)<len(F): r=r+['']*(len(F)-len(r))
        d={}
        for k,v in zip(F,r):
            if k=='name': d[k]=v; continue
            d[k]=float(v) if v!='' else None
        shots.setdefault(d['name'],[]).append(d)
    return shots
wrap=lambda a:(a+180)%360-180
def main(p,only=None,verbose=False):
    for name,R in load(p).items():
        if only and only not in name: continue
        ev=[];gap=[[],[],[],[]];
        worst=dict(cam=0,rot=0,body=0,tilt=0,cj=0,rj=0,bj=0,tj=0)
        tremble=0
        for i in range(1,len(R)):
            a,b=R[i-1],R[i]; dt=b['dt']; sw=a['act']!=b['act'] or a['model']!=b['model']
            k=dt*30
            if a['act']==b['act']:
                mv=[b[x]-a[x] for x in('px','py','pz')]; ca=[b[x]-a[x] for x in('ex','ey','ez')]
                teleport=math.dist(mv,[0,0,0])>max(4,abs(b['speed'])*dt*2+3)
                rel=math.dist(ca,mv); rot=max(abs(wrap(b['ly']-a['ly'])),abs(b['lp']-a['lp']),abs(b['lr']-a['lr']))
                # body height above its own pose, and tilt speed
                bo=abs((b['bz']-b['pz'])-(a['bz']-a['pz'])); ti=max(abs(wrap(b['tp']-a['tp'])),abs(wrap(b['tr']-a['tr'])))
                if not teleport:
                    if rel>.5*k+.02: ev.append((i,'CAM %.2fm'%rel))
                    if bo>.10*max(k,.5): ev.append((i,'BODY %.2fm'%bo))
                    if ti>3*max(k,.5)+ (6 if b['air'] else 0): ev.append((i,'TILT %.1f'%ti))
                    worst['cam']=max(worst['cam'],rel); worst['body']=max(worst['body'],bo); worst['tilt']=max(worst['tilt'],ti)
                else: ev.append((i,'TELEPORT %.0fm'%math.dist(mv,[0,0,0])))
                if rot>8*k: ev.append((i,'ROT %.1f'%rot))
                worst['rot']=max(worst['rot'],rot)
                if i>1 and not teleport:
                    z=R[i-2]
                    if z['act']==b['act']:
                        j=(b['bz']-2*a['bz']+z['bz']); worst['bj']=max(worst['bj'],abs(j))
                        zj=(b['ez']-2*a['ez']+z['ez']); worst['cj']=max(worst['cj'],abs(zj))
                        if abs(zj)>.12: ev.append((i,'CAMZ jerk %.2f'%zj))
                        rr=wrap(b['ly']-a['ly'])-wrap(a['ly']-z['ly']); worst['rj']=max(worst['rj'],abs(rr))
                        if abs(rr)>2.5: ev.append((i,'YAW jerk %.1f'%rr))
                        rp=(b['lp']-a['lp'])-(a['lp']-z['lp'])
                        if abs(rp)>2: ev.append((i,'PITCH jerk %.1f'%rp))
            else: ev.append((i,'SWITCH %d>%d'%(a['act'],b['act'])))
            if b['wall']: ev.append((i,'INWALL'))
            if b['above'] is not None and b['above']<.1: ev.append((i,'UNDER %.2f'%b['above']))
            if b['inner']: ev.append((i,'INCAR'))
            if b['reach']<.97 and not b['wall']: ev.append((i,'HIDDEN %.2f'%b['reach']))
            if b['kind']==1 and not b['air']:
                for j in range(4):
                    g=b['w%d'%j]
                    if g is not None: gap[j].append(g)
        s='%-14s %4d fr m%-2d cam %.2f rot %.1f bodyjerk %.3f tilt %.1f camzj %.2f yawj %.1f'%(name,len(R),R[-1]['model'],worst['cam'],worst['rot'],worst['bj'],worst['tilt'],worst['cj'],worst['rj'])
        G=[x for g in gap for x in g]
        if G:
            G.sort(); s+=' | wheel gap cm min %.0f p5 %.0f med %.0f p95 %.0f max %.0f'%tuple(100*G[int(q*(len(G)-1))] for q in(0,.05,.5,.95,1))
        print(s)
        # group events
        groups=OrderedDict()
        for i,e in ev: groups.setdefault(e.split()[0],[]).append((i,e))
        for k,v in groups.items(): print('     ',k,'x%d'%len(v),'frames',v[0][0],'-',v[-1][0],'e.g.',', '.join('%d:%s'%x for x in v[:4 if not verbose else 40]))
if __name__=='__main__': main(sys.argv[1]+'/Motion.csv',sys.argv[2] if len(sys.argv)>2 else None,len(sys.argv)>3)
