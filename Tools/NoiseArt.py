"""Art/Ground/Noise.png: four seamless patterns the ground, the leaves and the water use. R broad clouds, G finer clouds, B patches with edges, A grain."""
import sys
import numpy as np
from PIL import Image
S=1024; rng=np.random.default_rng(7)
def fbm(low,high,p):
    f=np.fft.fftfreq(S)*S; r=np.hypot(*np.meshgrid(f,f)); a=np.where((r>=low)&(r<=high),1./np.maximum(r,1)**p,0)
    v=np.real(np.fft.ifft2(np.fft.fft2(rng.standard_normal((S,S)))*a)); return v
def even(v):
    o=np.argsort(np.argsort(v.ravel())); return (o/(S*S-1.)).reshape(S,S)
def cells(n):
    p=rng.random((n,2))*S; y,x=np.mgrid[0:S,0:S]; best=np.full((S,S),1e9); two=best.copy(); who=np.zeros((S,S))
    val=rng.random(n)
    wx=fbm(3,40,1.6); wx=wx/wx.std()*9; wy=fbm(3,40,1.6); wy=wy/wy.std()*9
    for i,(a,b) in enumerate(p):
        dx=np.abs(x+wx-a); dx=np.minimum(np.abs(dx),np.abs(S-dx)); dy=np.abs(y+wy-b); dy=np.minimum(np.abs(dy),np.abs(S-dy)); d=np.hypot(dx,dy)
        two=np.where(d<best,best,np.minimum(two,d)); who=np.where(d<best,val[i],who); best=np.minimum(best,d)
    return who,two-best
who,edge=cells(90)
im=np.dstack([even(fbm(2,60,1.7)),even(fbm(7,160,1.5)),who,even(fbm(40,400,.7))])
Image.fromarray((im*255+.5).astype(np.uint8),"RGBA").save(sys.argv[1])
