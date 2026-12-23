"""Make a single soft mask atlas for the in-world trails and particle batches."""
from pathlib import Path
import numpy as np
from PIL import Image

dest = Path(__file__).resolve().parents[1] / "Art" / "Ready" / "Water"
dest.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(8149)
n = 256
y, x = np.mgrid[-1:1:complex(0, n), -1:1:complex(0, n)]
r = np.sqrt(x*x+y*y)
def clamp(v):
    return np.clip(v, 0, 1)
def field(freq):
    seeds = Image.fromarray(rng.random((freq, freq)).astype("float32"))
    return np.asarray(seeds.resize((n, n), Image.Resampling.BICUBIC))
def fbm(start=4):
    return sum(weight * field(start * 2**k) for k, weight in enumerate([.34, .27, .2, .12, .07]))

grain = fbm()
cloud = clamp((1-r)*1.6 + (grain-.5)*2.1-.24)*clamp((.98-r)*7)*(grain+.35)
# The end caps of the ribbon must tile in the travel direction.
trailNoise = fbm()
trailNoise = trailNoise*.72 + .28*np.roll(trailNoise, 60, axis=1)
trailNoise = trailNoise * (1.-np.abs(x)**3) + .5*np.abs(x)**3
trail = clamp((.97 - np.abs(y) + .66*(trailNoise-.5))*2.2)*(.62+.7*trailNoise)
glint = clamp((1.-r)*7.)*(.74+.26*clamp((.97-r)*3.))
# A bright heart with a long soft tail: a round glow must never show an edge, however bright it is.
corona = clamp(1.-r*r)**2*(.78/(1.+(r/.15)**2)**1.5+.22*np.exp(-6.5*r*r))
chip = clamp((.88-np.maximum(np.abs(x),np.abs(y)))*22.)
foam = clamp((1.-r)*2.)*clamp((fbm(13)-.42)*6.)
flare = np.exp(-9.*y*y-2.*x*x)*clamp(7*(1.-r))
spritz = np.zeros_like(foam)
for _ in range(430):
    px, py = rng.normal(0., .39, 2)
    s = rng.uniform(.002, .033)
    spritz = np.maximum(spritz, clamp((s**2-(x-px)**2-(y-py)**2)*5000)*rng.uniform(.56, 1.))
spritz = clamp(1.7*(1.-r))*spritz
sheet = np.block([[cloud, trail, glint, corona], [chip, foam, flare, spritz]])
Image.fromarray(np.uint8(255*clamp(sheet)**(1/2.2))).convert('RGB').save(dest/'FlightMist.png')
