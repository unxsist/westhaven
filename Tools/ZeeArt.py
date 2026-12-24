"""The waves of the open sea for M_Ocean: Art/Ready/Water/Zee.png, repeating. Red and green: how steep the water leans east and south
(.5 = level, a full step = a slope of 1), blue: how high it stands, alpha: the square of the slope. Read far away the picture grows small and its
slopes average out to nothing; what is lost of them stands in alpha, and there the sea becomes dull instead of a mirror. Only numpy and Pillow."""
from pathlib import Path
import numpy as np
from PIL import Image
OUT=Path(__file__).resolve().parents[1]/"Art"/"Ready"/"Water"
def zee(N=1024,rms=.17):
    rng=np.random.default_rng(2612); f=np.fft.fftfreq(N)*N; fx,fy=np.meshgrid(f,f); k=np.hypot(fx,fy)+1e-9
    # A sea under a steady wind: long crests across it, shorter waves in all directions. The wind blows along +y, as in the game.
    along=np.abs(fy)/k; spread=np.clip((k-7)/60,0,1)
    amp=np.where(k>4.5,(k/9.)**-1.95*np.exp(-(6.2/k)**4),0)*(along**(5*(1-spread)+.7)*(1-.35*spread)+.12+.25*spread)*np.exp(-(k/300.)**4)
    spec=np.fft.fft2(rng.normal(size=(N,N)))*amp; h=np.fft.ifft2(spec).real
    # Sharp crests and wide troughs.
    h/=h.std(); h=h+.16*(h*h-1); spec=np.fft.fft2(h)
    sx=np.fft.ifft2(spec*1j*fx).real; sy=np.fft.ifft2(spec*1j*fy).real; s=rms/np.sqrt((sx*sx+sy*sy).mean()/2); sx*=s; sy*=s
    lo,hi=np.percentile(h,(.3,99.8)); up=np.clip((h-lo)/(hi-lo),0,1); sq=np.clip((sx*sx+sy*sy)*2.,0,1)
    path=OUT/"Zee.png"; path.unlink(missing_ok=True)
    Image.fromarray((np.clip(np.stack([sx+.5,sy+.5,up,sq],-1),0,1)*255+.5).astype(np.uint8),'RGBA').save(path,optimize=True); print("Zee",sx.std(),sy.std(),sq.mean()/2,up.mean())
if __name__=="__main__": zee()
