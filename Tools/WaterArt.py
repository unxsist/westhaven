"""Bake tileable wave normals and a broken prop wash texture with Blender's Python."""
from pathlib import Path
import bpy
import numpy as np

out=Path(__file__).resolve().parents[1]/"Art"/"Ready"/"Water"
out.mkdir(exist_ok=True,parents=True)
rng=np.random.default_rng(411)
n=1024
y,x=np.mgrid[0:n,0:n]/float(n)
def raster(name,rgb):
    # Save the individual channels as data. Blender encodes PNGs to sRGB.
    im=bpy.data.images.new(name,n,n,alpha=False,float_buffer=True)
    data=np.ones((n,n,4),dtype=np.float32)
    rgb=np.clip(rgb,0.,1.)
    data[:,:,:3]=np.where(rgb<.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    im.pixels.foreach_set(np.flipud(data).flatten())
    im.filepath_raw=str(out/(name+".png"))
    im.file_format='PNG'
    im.save()

def band(scale,stretch=1):
    fx=np.fft.fftfreq(n)*n
    f=np.hypot(fx[None,:]*stretch,fx[:,None])
    tex=np.fft.ifft2(np.fft.fft2(rng.normal(size=(n,n)))*np.exp(-((f-scale)/(.48*scale))**2)).real
    return (tex-tex.mean())/tex.std()

wave=sum(band(s,2.1)*s**-1.28 for s in (4,9,21,46,87,176,278))
gx=(np.roll(wave,1,1)-np.roll(wave,-1,1))*5.3
gy=(np.roll(wave,1,0)-np.roll(wave,-1,0))*5.3
normal=np.stack([gx,gy,np.ones_like(x)],axis=-1)
raster('Swell_nor_dx',.5+.5*normal/np.linalg.norm(normal,axis=-1)[:,:,None])

# Distance astern in metres, signed beam coordinate in metres.
d=x*41
b=y*22-11
froth=band(190)+.7*band(85)+.32*band(53)
dist=np.abs(b+.25*band(11)+.048*froth)
V=1.19+.23*d
wash=np.exp(-((dist-V)/(.32+.045*d))**2)*1.59
wash+=np.exp(-((dist-V+.92+.085*d)/(.15+.045*d))**2)*.74
wash*=np.clip(d*.97,0.,1.)*np.clip((40-d)*.066,0.,1.)
wash+=np.exp(-(dist/(.94+.14*d))**2)*1.42*np.clip((d-5.8)*1.8,0.,1.)*np.clip((25.-d)/18,0,1)
spray=wash*(1+.36*froth+.25*band(32))
raster('Propwash',np.repeat(spray[:,:,None],3,2))
