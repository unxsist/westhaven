"""The things that catch the eye: a plump golden star to find, a solid hoop to fly through and a fat arrow
over a ride that waits for him. Dimensions are metres. Run headless in Blender. Material names work as in
BuildToys.py, and J_rrggbb is a jewel: glossy, with a light of its own that is never louder than it needs to be."""
import sys
from pathlib import Path
from math import sin,cos,pi,sqrt,atan2
sys.path.insert(0,str(Path(__file__).parent))
from BuildVehicles import start,style,export
import bpy,bmesh
GOLD,WHITE,ORANGE="J_ffbe1c","J_fff4d8","J_ff8a1e"
def make(name,pts,faces,mats,pick=None):
    data=bpy.data.meshes.new(name); data.from_pydata(pts,[],faces); data.update()
    bm=bmesh.new(); bm.from_mesh(data); bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-5); bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces)); bm.to_mesh(data); bm.free()
    ob=bpy.data.objects.new(name,data); bpy.context.collection.objects.link(ob)
    for m in mats: data.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
    for p in data.polygons:
        p.use_smooth=True
        if pick: p.material_index=pick(p.center,p.normal)
    return ob
def rounded(points,times=3,keep=.25):
    for _ in range(times):
        out=[]
        for i,a in enumerate(points):
            b=points[(i+1)%len(points)]
            out+=[(a[0]+(b[0]-a[0])*keep,a[1]+(b[1]-a[1])*keep),(b[0]+(a[0]-b[0])*keep,b[1]+(a[1]-b[1])*keep)]
        points=out
    return points
def inward(points,d):
    """The outline moved in by d metres, along the direction between its neighbours."""
    n=len(points); out=[]
    for i in range(n):
        a,b,c=points[i-1],points[i],points[(i+1)%n]; tx,ty=c[0]-a[0],c[1]-a[1]; l=sqrt(tx*tx+ty*ty) or 1.
        out.append((b[0]-ty/l*d,b[1]+tx/l*d))
    return out
def pillow(name,outline,middle,thick,edge,mats,pick=None,steps=6,puff=0.,x0=0.):
    """A cushion of this outline: round at the rim, `puff` higher in the middle."""
    rows=[]
    for k in range(steps+1):
        a=pi/2*k/steps; rows.append((edge*(1-cos(a)),thick*sin(a),0.))
    for s in (.75,.5,.25): rows.append((edge,thick+puff*(1-s*s),1-s))
    n=len(outline); pts=[];faces=[]
    for side in (1,-1):
        base=len(pts)
        for d,h,s in rows:
            ring=inward(outline,d)
            for y,z in ring: pts.append((x0+side*h,y+(middle[0]-y)*s,z+(middle[1]-z)*s))
        pts.append((x0+side*(thick+puff),middle[0],middle[1])); top=len(pts)-1
        for r in range(len(rows)-1):
            for i in range(n): j=(i+1)%n; faces.append((base+r*n+i,base+r*n+j,base+(r+1)*n+j,base+(r+1)*n+i))
        r=len(rows)-1
        for i in range(n): faces.append((base+r*n+i,base+r*n+(i+1)%n,top))
    return make(name,pts,faces,mats,pick)
def star_line(big,small,z=0.):
    p=[]
    for i in range(10):
        r=big if i%2==0 else small; a=pi/2+i*pi/5; p.append((r*cos(a),z+r*sin(a)))
    return rounded(p,3,.2)
def star():
    start(); pillow("Star",star_line(1.04,.56),(0.,0.),.15,.13,[GOLD],puff=.2); export("SM_Treasure")
def arrow():
    start()
    line=[(0.,0.),(.86,.86),(.4,.86),(.4,1.7),(-.4,1.7),(-.4,.86),(-.86,.86)]
    pillow("Rim",rounded(line,3,.17),(0.,.95),.13,.1,[WHITE],puff=0.)
    small=inward(rounded(line,3,.17),.115)
    pillow("Arrow",small,(0.,.95),.215,.09,[GOLD],puff=.05)
    export("SM_Pointer")
def hoop():
    """The same size as the old one: 6.5 metres to the middle of the tube, .5 thick."""
    start(); N,M=72,14; pts=[];faces=[]
    for i in range(N):
        a=2*pi*i/N
        for j in range(M):
            b=2*pi*j/M; r=6.5+.46*cos(b); pts.append((.46*sin(b),r*cos(a),r*sin(a)))
    for i in range(N):
        for j in range(M): faces.append((i*M+j,((i+1)%N)*M+j,((i+1)%N)*M+(j+1)%M,i*M+(j+1)%M))
    make("Hoop",pts,faces,[GOLD,WHITE],lambda c,n:int((atan2(c.z,c.y)+pi)/(2*pi)*72)%9<2)
    # A band of polished studs, and four small stars that say: through here.
    for k in range(4):
        a=pi/4+k*pi/2; cy,cz=7.1*cos(a),7.1*sin(a); ob=pillow("S%d"%k,star_line(.72,.4),(0.,0.),.2,.1,[ORANGE],puff=.12); ob.rotation_euler=(a-pi/2,0,0); ob.location=(0,cy,cz)
    export("SM_Hoop")
for build in (star,arrow,hoop): build()
print("LIGHT_MODELS_READY",flush=True)
