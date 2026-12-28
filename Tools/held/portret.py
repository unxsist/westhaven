"""The three suits on his own body, standing still, large: portret.py <out.jpg> [views] [suits: s u i] [head]"""
import os,sys
import numpy as np
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); sys.argv,a=['x'],sys.argv[1:]
sys.path.insert(0,H); import poppetje as P
Z=P.Z; Z.HERE=os.path.join(P.BOOM,'Tools'); S={'s':['pak_spinner','pak_muts','pak_bril'],'u':['pak_uil','pak_kap','pak_masker','pak_lamp'],'i':['pak_ijzer','pak_helm','pak_borst','pak_ketel','pak_riem']+['pak_'+n+e for n in('schouder','arm','hand','scheen','laars') for e in 'lr']}
views=a[1] if len(a)>1 else 'fqb'; suits=a[2] if len(a)>2 else 'sui'; head=a[3] if len(a)>3 else 'head_short'
M=np.zeros((90,3,4)); M[:,0,0]=M[:,1,1]=M[:,2,2]=1
rows=[]
for s in suits:
    parts=[(head+'~3',None)]+[(p,None) for p in S[s] if os.path.exists(os.path.join(P.BOOM,'Art','Hero',p+'.glb'))]
    rows.append([Z.draw(parts,M,v,(430,560),(0,0,.70),365,tilt=6) for v in views]+[Z.draw(parts,M,v,(430,560),(0,0,1.12),1000,tilt=2) for v in views[:2]])
v=Image.new('RGB',(430*len(rows[0]),560*len(rows)))
for j,r in enumerate(rows):
    for i,im in enumerate(r): v.paste(im,(i*430,j*560))
v.save(a[0],quality=88); print(v.size)
