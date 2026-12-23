# teken.py <name> <cell> <out.jpg> [labels.txt] [width]: the archipelago as seen from space, in the colours of what grows there.
import sys,numpy as np
from PIL import Image,ImageDraw,ImageFont
n,c=sys.argv[1],float(sys.argv[2]); NX,NY=int(12800/c+.5)+1,int(9800/c+.5)+1
h=np.fromfile(n+'.f32',np.float32).reshape(NY,NX); B=np.fromfile(n+'.biome',np.uint8).reshape(NY,NX); Z=np.fromfile(n+'.zee',np.uint8).reshape(NY,NX); fl=np.fromfile(n+'.flow',np.float32).reshape(NY,NX); P=np.fromfile(n+'.regen',np.float32).reshape(NY,NX)
rng=np.random.default_rng(5)
def noise(s,a=0):
    g=rng.standard_normal((NY//s+3,NX//s+3)).astype(np.float32); return np.asarray(Image.fromarray(g).resize((NX,NY),Image.BICUBIC))
def blur(a,r):
    k=np.exp(-.5*(np.arange(-3*r,3*r+1)/r)**2) if r>=1 else np.array([.2,.6,.2]); k/=k.sum()
    p=len(k)//2; a=np.pad(a,((p,p),(p,p))+((0,0),)*(a.ndim-2),'edge'); a=np.apply_along_axis(lambda v:np.convolve(v,k,'valid'),0,a) if a.ndim==2 and a.size<4e5 else sum(k[i]*a[i:a.shape[0]-2*p+i] for i in range(len(k))); return sum(k[i]*a[:,i:a.shape[1]-2*p+i] for i in range(len(k)))
C=np.array([[0,0,0],[128,158,78],[78,118,58],[52,86,62],[240,246,251],[196,112,70],[40,96,46],[84,104,66],[58,54,56],[140,124,104],[214,158,176],[150,150,140],[196,172,96],[38,74,50],[226,208,158],[134,132,100]],np.float32)
s=1 if c<15 else 2
land=h>0; col=C[B]; w=blur(land.astype(np.float32),1.6/s); col=blur(col*land[...,None],1.6/s)/np.maximum(w,1e-3)[...,None]
f=(noise(2)*.5+noise(5)*.6+noise(14)*.7)
tex=np.array([0,.05,.13,.14,.01,.06,.16,.10,.10,.09,.13,.05,.08,.15,.03,.07],np.float32)[B]; col*= (1+tex*f)[...,None]
gx=np.gradient(h,c,axis=1); gy=np.gradient(h,c,axis=0); sl=np.hypot(gx,gy)
def mix(col,to,t): return col+(np.array(to,np.float32)-col)*np.clip(t,0,1)[...,None]
rock=np.clip((sl-.55)/.5,0,1); red=(B==5)
band=.5+.5*np.sin((h+2*f)*.55)
col=np.where(red[...,None],mix(mix(col,[232,164,108],band*.45),[140,58,42],np.clip((sl-.3)/.6,0,1)*.65),mix(col,[126,120,112],rock*.75*(B!=6)*(B!=4)))
col=mix(col,[150,190,216],(B==4)*np.clip((sl-.35)/.5,0,1)*.7); snow=np.clip((3.2-(26.5-22.5*np.clip((4300-(-4900+np.arange(NY)[:,None]*c))/8800,0,1)**1.15-.029*np.maximum(h,0)))/2.4,0,1); col=mix(col,[242,247,252],snow*(1-np.clip((sl-.8)/.6,0,1))*land)
col=mix(col,[234,216,170],np.clip((3.2-h)/2.2,0,1)*(sl<.25)*(~np.isin(B,[4,7,8]))*land*.9); lx=((B==5)&(np.abs(h-74)<2.5)&(sl<.03)); col=mix(col,[246,242,236],lx*.9)
sh=.70+.62*(-gx*.66-gy*.74+.30)/np.sqrt(1+gx*gx+gy*gy)*1.25; col*=np.clip(sh,.34,1.42)[...,None]
riv=land&(fl>.28)&(B!=4); r2=blur(riv.astype(np.float32),.7 if s==2 else 1.0); col=mix(col,[58,132,168],np.clip(r2*2.3,0,1)*land)
d=-h; warm=np.clip(((-4900+np.arange(NY)[:,None]*c)+1500)/4200,0,1); sea=np.zeros((NY,NX,3),np.float32)
sha=np.array([96,150,160])*(1-warm[...,None])+np.array([112,222,210])*warm[...,None]; mid=np.array([44,104,132])*(1-warm[...,None])+np.array([34,152,188])*warm[...,None]; deep=np.array([14,52,92],np.float32)
a=np.clip(d/9,0,1)[...,None]; b=np.clip((d-7)/34,0,1)[...,None]; sea=(sha*(1-a)+mid*a)*(1-b)+deep*b; sea=sea*(1+.012*f[...,None])
sea=mix(sea,[88,150,132],(Z==16)*np.clip(f*.5+.35,0,.75)); sea=mix(sea,[186,180,140],(Z==20)*.55); sea=mix(sea,[226,240,246],(Z==19)*(np.abs(noise(3))>.55)*.85); sea=mix(sea,[40,92,86],(Z==18)*np.clip(f*.4,0,.5))
near=blur(land.astype(np.float32),1.2/s); sea=mix(sea,[240,250,250],np.clip((near-.10)*2.2,0,.55)*(d<4))
img=np.where(land[...,None],col,sea); im=Image.fromarray(np.clip(img,0,255).astype(np.uint8))
im.save(n+'.ppm'); W=int(sys.argv[5]) if len(sys.argv)>5 else 1700; H=int(W*9800/12800); im=im.resize((W,H),Image.LANCZOS)
if len(sys.argv)>4 and sys.argv[4]!='-':
    import glob; g=ImageDraw.Draw(im); q=[p for p in glob.glob('/usr/share/fonts/**/*.ttf',recursive=True) if 'Bold' in p and 'Italic' not in p and ('Sans' in p or 'Inter' in p)]; F=ImageFont.truetype(q[0],19) if q else ImageFont.load_default()
    for l in open(sys.argv[4]):
        if not l.strip() or l[0]=='#': continue
        x,y,t=l.strip().split(' ',2); X=(float(x)+6400)/12800*W; Y=(float(y)+4900)/9800*H; w=g.textlength(t,font=F); g.text((X-w/2,Y-11),t,font=F,fill=(255,255,255),stroke_width=3,stroke_fill=(20,34,48))
im.save(sys.argv[3],quality=92)
