"""How much there is of each biome, how high and how steep: numbers for the tables. Run on a Linux PC: python meet_noord.py <land without extension>"""
import sys,numpy as np
n=sys.argv[1]; NX,NY=1281,981
h=np.fromfile(n+'.f32',np.float32).reshape(NY,NX); B=np.fromfile(n+'.biome',np.uint8).reshape(NY,NX); Z=np.fromfile(n+'.zee',np.uint8).reshape(NY,NX)
sl=np.hypot(np.gradient(h,10,axis=1),np.gradient(h,10,axis=0)); X=-6400+10*np.arange(NX); Y=-4900+10*np.arange(NY); XX,YY=np.meshgrid(X,Y)
names="zee weide loofbos naaldbos sneeuw woestijn jungle moeras lava heide bloesem stad savanne reuzenbos palmstrand toendra".split()
for b in range(1,16):
    m=(B==b)&(h>0)
    if m.any(): q=np.percentile(h[m],[5,50,95]); s=np.percentile(sl[m],[10,50,90]); print("%2d %-10s %7.0f ha  h %4.0f %4.0f %4.0f  slope %.2f %.2f %.2f  flat<.35 %.0f ha  x %5d..%5d y %5d..%5d"%(b,names[b],m.sum()/100,*q,*s,(m&(sl<.35)).sum()/100,*np.percentile(XX[m],[2,98]),*np.percentile(YY[m],[2,98])))
for z in range(16,21):
    m=Z==z; print(z,m.sum()/100,"ha depth",np.percentile(h[m],[5,50,95]).round(1) if m.any() else "")
