"""Takes the slow blotches out of a ground picture, so that it shows no rows when it is laid side by side a thousand times.

  zuid_effen.py <in_A.png> <in_B.png> <out_A.png> <out_B.png>

A: colour and height. B: relief x and y, roughness, shade. What is larger than a hand becomes even; every stone, crack and grain stays."""
import sys
import numpy as np
from PIL import Image
Image.MAX_IMAGE_PIXELS=2**27

def slow(a,wide):      # a soft average that goes round at the edges
    n=a.shape[0]; f=np.fft.rfft2(a.astype(np.float32)); y=np.fft.fftfreq(n)[:,None]; x=np.fft.rfftfreq(n)[None,:]
    return np.fft.irfft2(f*np.exp(-2.*(np.pi*wide)**2*(x*x+y*y)),s=a.shape)

def even(a,widths,strength,add=False):
    a=a.astype(np.float32)
    for w in widths:
        s=slow(a,w); m=float(s.mean()); a=a+(m-s)*strength if add else a*((m/np.maximum(s,1.))**strength)
    return a

ina,inb,outa,outb=sys.argv[1:5]; A=np.asarray(Image.open(ina)); B=np.asarray(Image.open(inb)); n=A.shape[0]; W=(n*.075,n*.024)
rgb=A[...,:3].astype(np.float32); light=rgb@np.array([.3,.59,.11],np.float32); ratio=even(light,W,.92)/np.maximum(light,1.)
C=np.stack([even(rgb[...,k]*ratio,W[:1],.92) for k in range(3)],-1); out=[np.clip(C,0,255)]
if A.shape[2]==4: out.append(np.clip(even(A[...,3],W,.85,True),0,255)[...,None])
D=B.astype(np.float32).copy()
for k in range(B.shape[2]): D[...,k]=even(B[...,k],W,.92,True)
# One scar in the relief shows as a dark crescent in every tile: nowhere is it rougher than a good deal of the picture.
def calm(a,wide,most):
    mid=a.reshape(-1,a.shape[-1]).mean(0); d=a-mid; r=np.sqrt(np.maximum(slow((d*d).sum(-1),wide),1e-3)); top=float(np.percentile(r,most)); return mid+d*np.minimum(1.,top/r)[...,None]
D[...,:2]=calm(D[...,:2],n*.012,55); out3=calm(np.stack([np.clip(C,0,255)[...,k] for k in range(3)],-1),n*.02,60)
out[0]=np.clip(out3,0,255); C=out[0]; Image.fromarray(np.rint(np.concatenate(out,-1)).astype(np.uint8)).save(outa)
Image.fromarray(np.rint(np.clip(D,0,255)).astype(np.uint8)).save(outb)
def blot(p):
    g=np.asarray(p,np.float32)@np.array([.3,.59,.11],np.float32) if p.ndim==3 else p; return float(slow(g,n*.03).std())
print('blotches %.2f -> %.2f, mean %s -> %s'%(blot(rgb),blot(C),rgb.mean((0,1)).round(1),C.mean((0,1)).round(1)))
