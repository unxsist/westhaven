# KLANK 16: one needle of about a millisecond in a soft sound (heard as a tick on the tape). Only that moment goes down to a little above what lies round it; nothing else changes.
import wave, shutil, numpy as np
from pathlib import Path
W=Path(__file__).resolve().parents[2]; S=W/"Art/Sounds"; O=W/"bron/voor33"
#      name              when   half as wide (s)  how far above its surroundings it may stay
T=[("ritsel",.227,.0032,1.5),("ritsel_2",.814,.0030,1.5),("ritsel_3",.345,.0025,1.5),("noord_blaadjes",.227,.0032,1.3),("leaf_burst_2",.439,.0032,1.5),("bed_avond",25.996,.0050,1.3),("bed_avond",3.876,.0040,1.2),
   ("draak_giechel_2",.008,.0065,1.5),("samen_giechel_6",.006,.0060,1.5),("tocht_giechel_2",.006,.0060,1.5),("vink",.372,.0025,1.5),("stap_lava",.180,.0060,1.5),("stap_steen_2",.166,.0040,1.5),("band_modder",1.716,.0050,1.4)]
done={}
for n,t,h,most in T:
    f=S/f"{n}.wav"
    if n not in done and not (O/f.name).exists(): shutil.copy2(f,O/f.name)
    with wave.open(str(f if n in done else O/f.name)) as w: p=w.getparams(); x=np.frombuffer(w.readframes(p.nframes),"<i2").astype(float)
    r=p.framerate; c=int(t*r); a,b=max(0,c-int(.004*r)),min(len(x),c+int(.004*r)); c=a+int(np.abs(x[a:b]).argmax())
    near=np.concatenate([x[max(0,c-int(.035*r)):max(0,c-int(1.3*h*r))],x[c+int(1.3*h*r):c+int(.035*r)]]); level=np.percentile(np.abs(near),99)*most
    # as wide as the needle, a smooth way in and out of twice that
    i=np.arange(len(x)); d=np.abs(i-c)/(h*r); k=min(1.,level/abs(x[c])); g=1.-(1.-k)*np.where(d<.7,1.,np.where(d<1.6,.5+.5*np.cos(np.pi*(d-.7)/.9),0.))
    was=np.abs(x[c]); x=np.round(x*g)
    new=f.with_suffix(".nieuw")                              # a new file and then the name: the old one can be a hard link into zes
    with wave.open(str(new),"wb") as w: w.setparams(p); w.writeframes(x.astype("<i2").tobytes())
    new.replace(f)
    done[n]=1; print(f"{n:18s} {t:7.3f}  needle {20*np.log10(was/32768):6.1f} -> {20*np.log10(max(1,np.abs(x[c]))/32768):6.1f} dB  peak of the file {20*np.log10(np.abs(x).max()/32768):6.1f}")
