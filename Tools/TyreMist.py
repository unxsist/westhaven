"""Generate soft tyre smoke opacity with several scales of turbulence."""
from pathlib import Path
from PIL import Image,ImageFilter
import numpy as np
rng=np.random.default_rng(945)
y,x=np.mgrid[-1:1:512j,-1:1:512j]
n=np.zeros_like(x)
for size,amp in [(6,.47),(13,.24),(33,.18),(79,.11)]:
    sample=Image.fromarray(rng.normal(size=(size,size)).astype('float32'))
    n+=amp*np.asarray(sample.resize((512,512),Image.Resampling.BICUBIC))
alpha=np.clip(.96-x*x-y*y,0.,1.)**2*np.clip(.61+.51*n,0.,1.)
Image.fromarray(np.uint8(255*np.sqrt(alpha))).convert('RGB').save(
    Path(__file__).resolve().parents[1]/'Art/Ready/Water/TyreMist.png')
