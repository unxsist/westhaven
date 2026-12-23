"""wind.py <Land.py>: puts the wave of wind and the trembling branches into a Land.py (done once; a second run changes nothing).
What it adds: (1) ROLL: a front of wind every 110 metres that runs over the land at 9 m/s, the same one as drift::Gust in IslandDrift.cpp, so that grass, crowns, falling
petals and the sound of it belong to the same gust; (2) what he bumps into trembles and springs back: dials ShakeA and ShakeB (x, y, the way it was pushed, how many metres now),
filled in by AIslandPilot::UpdateNoord; (3) from far away, where leaves no longer move by themselves, the front is still seen as a light band over meadows."""
import sys
from pathlib import Path
path=Path(sys.argv[1]); s=path.read_text()
if "ROLL=" in s: print("already in"); raise SystemExit
def swap(old,new,count=1):
    global s
    if s.count(old)!=count: raise SystemExit("not found %d times but %d: %s"%(count,s.count(old),old[:90]))
    s=s.replace(old,new)
swap('''    if lib.does_asset_exist(path): return lib.load_asset(path)
    item=tools.create_asset("MPC_Land",DEST,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
    rows=[]
    for name in ("Him","Eye"):''','''    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset("MPC_Land",DEST,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
    rows=list(item.get_editor_property("vector_parameters")); there=[str(e.get_editor_property("parameter_name")) for e in rows]
    if "ShakeB" in there: return item
    for name in [n for n in ("Him","Eye","ShakeA","ShakeB") if n not in there]:''')
ROLLS='''ROLL="""
// A front of wind over the land: every 110 metres one, at 9 m/s, not everywhere as hard. The same as drift::Gust.
float roll; { float t9=View.GameTime, al=dot(WP.xy*.01,float2(.911,.412)), ac=dot(WP.xy*.01,float2(-.412,.911)), ph=frac((al-t9*9.+9.*sin(ac*.045+t9*.07))/110.);
roll=smoothstep(1.,.86,ph)*smoothstep(.15,.86,ph)*smoothstep(.25,.8,.5+.5*sin(al*.0031+t9*.05)*sin(ac*.0047-t9*.03)); }
"""
'''
swap('@recipe("M_Meadow",two_sided=True,tangent_space_normal=False,helpers=(TRACK,))',ROLLS+'@recipe("M_Meadow",two_sided=True,tangent_space_normal=False,helpers=(TRACK,ROLL))')
swap('BREEZE="""\n','BREEZE=ROLL+"""\n')
swap("float push=min(h*.13,.035+h*.0055)*Sway*(.35+.65*wave)*gust;","float push=min(h*.13,.035+h*.0055)*Sway*(.35+.65*wave)*gust*(1.+1.7*roll);")
swap("*(Flutter*D.y*(.3+.7*gust));\"\"\"","""*(Flutter*D.y*(.3+.7*gust+1.1*roll));
// What he bumped into trembles, and springs back.
float2 sa=WP.xy*.01-ShakeA.xy, sb=WP.xy*.01-ShakeB.xy; float ka=ShakeA.w*exp(-dot(sa,sa)*.17)*saturate(h*.6), kb=ShakeB.w*exp(-dot(sb,sb)*.17)*saturate(h*.6);
o.xy+=float2(cos(ShakeA.z),sin(ShakeA.z))*ka+float2(cos(ShakeB.z),sin(ShakeB.z))*kb;
o+=float3(sin(t*31.+WP.z*.05),sin(t*27.+WP.x*.06),sin(t*35.+WP.y*.05))*((abs(ka)+abs(kb))*.16*D.y);\"\"\"""")
swap('Sway=number("Sway",1.),Flutter=number("Flutter",.018))','Sway=number("Sway",1.),Flutter=number("Flutter",.018),ShakeA=(spot("ShakeA"),""),ShakeB=(spot("ShakeB"),""))')
swap('    leaf=code(FROST+"""\nfloat2 M=WP.xy*.01;\nfloat3 c=T;','    leaf=code(FROST+ROLL+"""\nfloat2 M=WP.xy*.01;\nfloat3 c=T;')
swap("c*=lerp(1.,tint,Meadow);","c*=lerp(1.,tint,Meadow);\nc*=1.+.20*roll*Meadow;")
swap("float green=(w[0]+w[1]+w[2]+w[3])*(1.-white);","float green=(w[0]+w[1]+w[2]+w[3])*(1.-white);\n"+'"""+ROLL+"""'+"c*=1.+.11*roll*saturate(green)*smoothstep(35.,90.,dist);")
path.write_text(s); print("wind in",path)
