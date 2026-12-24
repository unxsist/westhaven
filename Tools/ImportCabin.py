"""The insides of the rides (Art/Cabin/<Id>, made by Tools/Mods/cabins.py) into /Game/Island/Cabin/<Id>, and what every cabin shares:
clear glass with rain and wipers, glowing dials, a plain surface and the little figure that dangles from the mirror.
Runs inside the Unreal editor, after ImportMods.py: the surfaces are those of the same vehicle outside."""
import ast, hashlib, json
from pathlib import Path
import unreal as u

HERE = Path(__file__).resolve().parent
root = HERE.parents[0]
_src = (HERE / "ImportMods.py").read_text(encoding="utf8")
# Only its tools: its functions and its constants, not what it does.
_NAMES = {"assets", "lib", "ed", "MP", "SKY", "WIDTH", "SIGNALS", "GRIME", "DROPS", "SCALES", "LAMPS", "DIALS", "LAMP"}
_tree = ast.parse(_src)
_tree.body = [n for n in _tree.body if isinstance(n, (ast.Import, ast.ImportFrom, ast.FunctionDef)) or
              (isinstance(n, ast.Assign) and all(isinstance(t, ast.Name) and t.id in _NAMES for t in n.targets)) or
              (isinstance(n, ast.Assign) and isinstance(n.targets[0], ast.Tuple) and n.targets[0].elts[0].id == "RUBBER")]
import sys
sys.path.insert(0, str(HERE))
exec(compile(_tree, "ImportMods.py", "exec"), globals())
root = HERE.parents[0]
mods = "/Game/Island/Mods"
dest = "/Game/Island/Cabin"
lib.make_directory(dest)
content = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / "Island" / "Cabin"
content.mkdir(parents=True, exist_ok=True)
RECIPE = "1"
LOOK = "4"                   # raise it to make the shared surfaces again, in place
look_file = content / "look.txt"
fresh_look = look_file.exists() and look_file.read_text() == LOOK
masters = {k: lib.load_asset(mods + "/" + n) for k, n in {"paint": "M_ModPaint", "paintmap": "M_ModPaintMap", "flat": "M_ModFlat", "skin": "M_ModSkin", "skin_n": "M_ModSkinN",
           "cut": "M_ModCut", "cut_n": "M_ModCutN", "lamp": "M_ModLamp", "glass": "M_ModGlass"}.items()}

# How long ago the wiper came by here: since. Behind it the glass is dry for a moment, and then the drops come back.
WIPE = """float3 d=P-Mid; float2 q0=float2(dot(d,Side),dot(d,Up)); float far=abs(dot(d,Out)), wet=1., rate=95./max(Lasts,.1);
[unroll] for(int k=0;k<2;k++) {
    float2 q=q0-(k?float2(Pivot.z,PivotW):Pivot.xy); float r=length(q), a=degrees(atan2(q.y,q.x));
    float here=smoothstep(2.,5.,a)*(1.-smoothstep(98.,101.,a))*smoothstep(Blade*.13,Blade*.17,r)*(1.-smoothstep(Blade*.985,Blade*1.005,r));
    float since=Back<.5?(a<Wiper?(Wiper-a)/rate:9.):(a>Wiper?(a-Wiper)/rate:((99.-a)+(99.-Wiper))/rate);
    wet*=1.-here*(1.-smoothstep(.10,1.5,since+Dry));
}
return lerp(1.,wet,Wipes*step(far,40.));"""


# Snow on the glass: flakes that land, melt to a drop and are pushed away by the wiper, and what no wiper reaches: a white rim along the foot of the glass.
# Few enough to see the road through them, and behind the wiper they come back one by one (D), not all of them at once.
SNOW = """float3 d=P-Mid; float2 q=float2(dot(d,Side)+dot(d,Out),dot(d,Up)); float white=0., high=q.y; q.y*=abs(dot(d,Out))<40.?Slant:1.;
if(Flakes+Heap>.01) {
    [unroll] for(int k=0;k<3;k++) {
        float size=k==0?2.3:k==1?3.7:5.9; float2 g=q/size+k*17.31+float2(0.,k*5.7), c=floor(g), f=frac(g)-.5;
        float2 r=frac(sin(float2(dot(c,float2(127.1,311.7)),dot(c,float2(269.5,183.3))))*43758.5453);
        float beat=T/(3.2+2.6*r.y)+r.x*7., n=floor(beat), life=frac(beat);
        float2 w=frac(sin(float2(n*12.9898+dot(c,float2(78.233,37.719)),n*39.346+dot(c,float2(11.135,83.155))))*43758.5453);
        float2 e=f-(w-.5)*.55; float a=atan2(e.y,e.x), big=(.13+.13*frac(w.x*7.3))*(1.-.75*smoothstep(.45,.95,life))*smoothstep(0.,.025,life), rim=big*(1.+.26*cos(6.*a+w.y*6.));
        white=max(white,step(frac(w.y*5.1+w.x),Flakes*(k==0?.17:.30)*D)*(1.-smoothstep(rim*.55,rim,length(e)))*(1.-.55*smoothstep(.5,1.,life)));
    }
    white*=smoothstep(0.,.25,D);
    float foot=Low-1.+4.6*Heap*(.62+.22*sin(q.x*.19+1.3)+.16*sin(q.x*.57))+.5*sin(q.x*2.1)*Heap;
    white=max(white,Heap*1.4*(1.-smoothstep(foot-.7,foot+.7,high)));
}
return saturate(white);"""


# A windscreen lies back: a round drop on it is a thin stripe from his seat. So everything on it is drawn out along the glass, as far as his eye
# presses it together (Slant, IslandSeatShow.cpp).
LIES = "float3 d=P-Mid; return P+Up*(dot(d,Up)*((abs(dot(d,Out))<40.?Slant:1.)-1.));"


def cabin_glass(mat):
    global local
    inside = number(mat, "In", 1., 100)
    names = {"P": local(mat, 3300)}
    for i, name in enumerate(("Mid", "Out", "Up", "Side")):
        names[name] = colour(mat, name, 0., 0., 1., 3500 + 90 * i)
    slant = number(mat, "Slant", 1., 3250)
    plain, there = local, code(mat, LIES, {"P": names["P"], "Mid": names["Mid"], "Out": names["Out"], "Up": names["Up"], "Slant": slant}, 3, 3200)
    local = lambda *_: there                         # the drops of ImportMods.py, on the glass as it lies
    try:
        way, water = drops(mat, 2000)
    finally:
        local = plain
    pivots = colour(mat, "Pivots", 0., 0., 0., 3900)
    names["Pivot"], names["PivotW"] = (pivots, "RGB"), (pivots, "A")
    for i, (name, value) in enumerate((("Blade", 0.), ("Wiper", 4.), ("Back", 0.), ("Lasts", 1.), ("Dry", 0.), ("Wipes", 0.))):
        names[name] = number(mat, name, value, 4000 + 80 * i)
    wet = code(mat, WIPE, names, 1, 3300)
    drop = code(mat, "return W*D;", {"W": water, "D": wet}, 1, 4600)
    snow = {k: names[k] for k in ("P", "Mid", "Out", "Up", "Side")}
    snow["Slant"] = slant
    snow.update({"D": wet, "T": node(mat, "Time", 5300), "Flakes": number(mat, "Flakes", 0., 5400), "Heap": number(mat, "Heap", 0., 5500), "Low": number(mat, "Low", -40., 5600)})
    white = code(mat, SNOW, snow, 1, 5300)
    # Snow lies on the outside, in the light of the sky, and not in the shade of the car.
    out(code(mat, "return normalize(lerp(N,float3(0.,0.,1.),saturate(S*2.)))*Side;", {"N": way, "S": white, "Side": node(mat, "TwoSidedSign", 2900)}, 3, 2800), MP.MP_NORMAL)
    out(code(mat, "return lerp(lerp(lerp(float3(.012,.02,.018),float3(.02,.025,.03),In),float3(.72,.78,.84),saturate(W*1.3)),float3(.86,.90,.96),S);", {"In": inside, "W": drop, "S": white}, 3, 4700), MP.MP_BASE_COLOR)
    out(code(mat, "return lerp(lerp(.035,.12,W),.85,S);", {"W": drop, "S": white}, 1, 4800), MP.MP_ROUGHNESS)
    out(code(mat, "return lerp(1.,.28,In);", {"In": inside}, 1, 4900), MP.MP_SPECULAR)
    edge = node(mat, "Fresnel", 600)
    out(code(mat, "return saturate(lerp(lerp(.24,.94,saturate(F)),.012+.10*saturate(F)*saturate(F),In)+.40*W+.035*Rain*D*In+.93*S);",
             {"S": white, "In": inside, "F": edge, "W": drop, "Rain": dial(mat, "Rain", 5000), "D": wet}, 1, 5100), MP.MP_OPACITY)


# The dials of a child: a round one that fills with colour as he goes faster, one for the engine, and between them pictures that light up.
DIALS_SHADER = """float2 p=float2((UV.x-.5)*2.381,.5-UV.y); float3 c=lerp(float3(.004,.008,.020),float3(.010,.020,.050),saturate(p.y+.5));
float2 e=abs(p)-float2(1.19-.13,.5-.13); float edge=length(max(e,0.))-.13;
c+=float3(.10,.16,.30)*smoothstep(-.035,-.012,edge);
float3 shine=0.;
[unroll] for(int k=0;k<2;k++) {
    float2 q=p-float2(k?.66:-.66,-.02); float r=length(q), t=(atan2(q.x,q.y)+2.356)/4.712, v=saturate((k?Revs:Speed)*.98)*Wake, on=step(0.,t)*step(t,1.);
    float ring=smoothstep(.300,.306,r)*(1.-smoothstep(.392,.398,r))*on;
    float3 hue=k?lerp(float3(.10,.75,1.),float3(1.,.18,.55),smoothstep(.45,.95,t)):lerp(lerp(float3(.12,1.,.25),float3(1.,.85,.05),smoothstep(.2,.6,t)),float3(1.,.10,.04),smoothstep(.62,.95,t));
    c+=ring*float3(.020,.030,.050); shine+=ring*hue*smoothstep(.006,-.006,t-v);
    float s=frac(t*10.+.5)-.5; shine+=float3(.55,.65,.8)*.5*smoothstep(.07,.03,abs(s))*smoothstep(.232,.238,r)*(1.-smoothstep(.272,.278,r))*on;
    float a=v*4.712-2.356; float2 n=float2(sin(a),cos(a)); float along=dot(q,n), off=abs(q.x*n.y-q.y*n.x);
    shine+=float3(1.,.36,.10)*1.5*smoothstep(.018,.010,off+.012*saturate(along/.26))*step(-.045,along)*(1.-smoothstep(.245,.255,along));
    c=lerp(c,float3(.05,.05,.06),smoothstep(.052,.046,r)); shine*=1.-smoothstep(.052,.046,r)*.96;
}
[unroll] for(int m=0;m<2;m++) {
    float2 q=(p-float2(m?.155:-.155,.33))*float2(m?1.:-1.,1.); float h=.085-abs(q.y); float tri=step(-.03,q.x)*step(q.x,h*1.0)*step(0.,h); float stem=step(-.085,q.x)*step(q.x,-.02)*step(abs(q.y),.034);
    float burn=m?Right:Left; float s=max(tri,stem); c+=s*float3(.012,.03,.012); shine+=s*burn*float3(.10,1.,.16)*1.6;
}
{   float2 q=p-float2(0.,.11); float r=length(q); float s=smoothstep(.092,.086,r); float red=step(0.,q.x); c+=s*float3(.02,.012,.03);
    shine+=s*abs(Siren)*lerp(float3(.04,.16,1.),float3(1.,.03,.02),red)*(red>.5?step(0.,Siren):step(Siren,0.))*2.6; }
{   float2 q=p-float2(-.115,-.13); float w=.062*sqrt(saturate((q.y+.085)/.05))*saturate((.105-q.y)/.13)*1.35; float s=step(abs(q.x-.012*sin(q.y*40.)),w)*step(-.085,q.y);
    c+=s*float3(.03,.012,.004); shine+=s*Turbo*lerp(float3(1.,.75,.10),float3(1.,.12,.02),saturate(abs(q.x)/max(w,.001)*.8+q.y*2.))*2.4*(.85+.15*sin(Beat*31.)); }
{   float2 q=p-float2(.10,-.12); float d=length(q*float2(1.,.9)); float s=step(d,.062)*step(0.,q.x); [unroll] for(int b=0;b<3;b++) s=max(s,step(abs(q.y-(b-1)*.040+q.x*.0),.009)*step(q.x,-.022)*step(-.092,q.x));
    c+=s*float3(.004,.010,.022); shine+=s*Lamps*float3(.10,.50,1.)*1.4; }
{   float i=floor((p.x+.18)/.072); float2 q=float2(frac((p.x+.18)/.072)-.5,p.y+.40); float g=.018+Song*.105*abs(sin(Beat*(3.1+i*1.37)+i*2.1))*(.55+.45*sin(Beat*6.2+i));
    float s=step(0.,i)*step(i,4.)*step(abs(q.x),.33)*step(0.,q.y)*step(q.y,g); shine+=s*lerp(float3(.7,.25,1.),float3(.2,.9,1.),i/4.)*(.35+.65*Song); }
return (c*1.2+shine*Wake)*lerp(Day,Dusk,Night);"""
DIAL_NAMES = ("Speed", "Revs", "Left", "Right", "Siren", "Turbo", "Lamps", "Night", "Song", "Beat", "Wake")
DIAL_FIRST = 12                                    # IslandSeatShow.cpp


def cabin_dials(mat):
    where = node(mat, "TextureCoordinate", 0)
    names = {"UV": where, "Day": number(mat, "Day", 2.6, 100), "Dusk": number(mat, "Dusk", .55, 200)}
    for i, name in enumerate(DIAL_NAMES):
        item = number(mat, name, 1. if name == "Wake" else 0., 300 + 90 * i)
        item.set_editor_property("use_custom_primitive_data", True)
        item.set_editor_property("primitive_data_index", DIAL_FIRST + i)
        names[name] = item
    out(code(mat, DIALS_SHADER, names, 3, 0), MP.MP_EMISSIVE_COLOR)
    out(code(mat, "float2 p=float2((UV.x-.5)*2.381,.5-UV.y), e=abs(p)-float2(1.19-.13,.5-.13); return length(max(e,0.))-.13<0.?1.:0.;", {"UV": where}, 1, 1500), MP.MP_OPACITY_MASK)


# The screen in the rocket, three to one. Left: the way he goes, from the island to the space station, with himself on it. In the middle the
# countdown that everybody can say aloud, and after it the fire. Right: how high he is, from the sea past the clouds to the stars.
ROCKET_SHADER = """float2 p=float2((UV.x-.5)*3.0,.5-UV.y); float2 e=abs(p)-float2(1.5-.10,.5-.10); float edge=length(max(e,0.))-.10;
float3 c=lerp(float3(.006,.014,.040),float3(.002,.004,.014),saturate(p.y+.5)); c+=float3(.05,.12,.30)*smoothstep(-.030,-.010,edge); float3 s=0.;
{   float2 g=p*9.; float2 i=floor(g), f=frac(g)-.5; float h=frac(sin(dot(i,float2(12.99,78.23)))*43758.5); float2 o=float2(frac(h*7.3),frac(h*13.7))*.6-.3;
    s+=step(.72,h)*smoothstep(.09,.0,length(f-o))*(.4+.6*sin(Beat*1.7+h*40.))*float3(.6,.75,1.)*smoothstep(-.2,.2,p.y); }
{   float2 a=float2(-1.30,-.30), b=float2(-.62,.27), m=float2(-1.24,.30);
    float2 q=p-float2(-1.28,-.74); float land=length(q)-.42; s+=smoothstep(.006,-.006,land)*float3(.10,.62,.16)*.55; s+=smoothstep(.012,.0,abs(land))*float3(.5,1.,.5)*.5;
    q=p-b; float hub=length(q)-.030; float wing=max(abs(abs(q.x)-.088)-.036,abs(q.y)-.030); s+=smoothstep(.004,-.004,min(hub,min(wing,max(abs(q.x)-.06,abs(q.y)-.006))))*lerp(float3(.2,.6,1.),float3(1.,.95,.8),step(hub,0.))*1.3;
    [unroll] for(int k=1;k<13;k++) { float t=k/13.; float2 w=lerp(lerp(a,m,t),lerp(m,b,t),t); s+=smoothstep(.015,.009,length(p-w))*lerp(float3(.10,.16,.30),float3(1.,.75,.15)*1.5,step(t,Way)); }
    float t=saturate(Way); float2 w=lerp(lerp(a,m,t),lerp(m,b,t),t), d=normalize(lerp(m-a,b-m,t)+1e-5); q=p-w; float2 r=float2(dot(q,d),d.x*q.y-d.y*q.x);
    float hull=length(float2(max(abs(r.x)-.040,0.),r.y*1.))-.026; float fin=max(abs(r.x+.045)-.018,abs(r.y)-.046+.5*max(0.,r.x+.045)); s=lerp(s,float3(1.,1.,1.)*1.5,smoothstep(.004,-.004,hull)); s=lerp(s,float3(1.,.15,.06)*1.6,smoothstep(.004,-.004,fin));
    float fl=saturate((-r.x-.062)/.10); s+=step(.062,-r.x)*step(-r.x,.062+.10*Thrust)*step(abs(r.y),.020*(1.-fl))*float3(1.,.6,.1)*2.*(.7+.3*sin(Beat*47.)); }
{   float r=length(p), a=atan2(p.x,p.y)/6.2832; a=a<0.?a+1.:a; float ring=smoothstep(.006,-.006,abs(r-.385)-.030); c+=ring*float3(.02,.03,.06);
    float full=Count>0.?saturate(Count/10.):Thrust; s+=ring*step(a,full)*lerp(float3(1.,.25,.08),float3(.15,1.,.4),Count>0.?saturate(Count/10.):.0)*1.5;
    float on=step(.05,Count); float n=ceil(Count-1e-3); float dd[2]; dd[0]=n>9.5?1.:-1.; dd[1]=n>9.5?0.:n;
    [unroll] for(int j=0;j<2;j++) { float v=dd[j]; if(v<0.) continue; float2 q=p-float2(n>9.5?(j?.115:-.135):0.,0.); float2 z=abs(q); float seg[7];
        float o=.150, w=.092;
        seg[0]=max(abs(q.y-o)-.022,z.x-w+abs(q.y-o)); seg[1]=max(abs(q.x-w-.010)-.022,abs(q.y-o*.5)-o*.5+.016+abs(q.x-w-.010)); seg[2]=max(abs(q.x-w-.010)-.022,abs(q.y+o*.5)-o*.5+.016+abs(q.x-w-.010));
        seg[3]=max(abs(q.y+o)-.022,z.x-w+abs(q.y+o)); seg[4]=max(abs(q.x+w+.010)-.022,abs(q.y+o*.5)-o*.5+.016+abs(q.x+w+.010)); seg[5]=max(abs(q.x+w+.010)-.022,abs(q.y-o*.5)-o*.5+.016+abs(q.x+w+.010)); seg[6]=max(z.y-.022,z.x-w+z.y);
        int code[10]={63,6,91,79,102,109,125,7,127,111}; int bits=code[(int)clamp(v,0.,9.)]; float lit=0.; [unroll] for(int g=0;g<7;g++) if((bits>>g)&1) lit=max(lit,smoothstep(.004,-.004,seg[g]));
        s+=on*lit*float3(1.,.80,.25)*2.2*(.82+.18*frac(Count)); }
    float2 q=p-float2(0.,-.16); float tall=.40*(.25+.75*Thrust)*(1.+.10*sin(Beat*31.)); float u=saturate(q.y/max(tall,.01)); float wide=.105*sqrt(saturate(1.-u))*saturate(.45+q.y*6.); q.x+=.018*sin(Beat*23.+q.y*30.)*u;
    s+=(1.-on)*step(.02,Thrust)*step(0.,q.y+.03)*step(q.y,tall)*smoothstep(.010,-.010,abs(q.x)-wide)*lerp(float3(1.,.95,.55),float3(1.,.22,.03),saturate(abs(q.x)/max(wide,.001)*.7+u*.7))*2.4; }
{   float2 q=p-float2(.93,0.); float bar=max(abs(q.x)-.052,abs(q.y)-.40); c+=smoothstep(.004,-.004,bar)*float3(.02,.03,.06); float t=saturate((q.y+.38)/.76);
    float3 air=t<.35?lerp(float3(.10,.70,1.),float3(.35,.80,1.),t/.35):lerp(float3(.35,.80,1.),float3(.35,.12,.85),(t-.35)/.65); s+=smoothstep(.004,-.004,max(abs(q.x)-.040,abs(q.y)-.385))*step(t,High)*air*1.2;
    float2 m=q-float2(.0,-.38+.76*saturate(High)); m.x-=.10; float tri=max(abs(m.y)-(m.x+.030)*.7,m.x-.035); s+=smoothstep(.004,-.004,tri)*step(-.032,m.x)*float3(1.,.35,.08)*2.;
    [unroll] for(int k=0;k<9;k++) s+=smoothstep(.003,-.003,max(abs(q.y-(-.36+.09*k))-.003,abs(q.x+.085)-(k%4==0?.030:.016)))*float3(.6,.7,.9)*.8;
    q=p-float2(1.27,-.31); float wave=max(abs(q.y-.020*sin(q.x*42.+Beat*2.))-.012,abs(q.x)-.10); s+=smoothstep(.004,-.004,wave)*float3(.1,.6,1.);
    q=p-float2(1.27,-.05); float cl=min(min(length(q-float2(-.045,0.))-.040,length(q-float2(.012,.022))-.052),min(length(q-float2(.062,-.002))-.034,max(abs(q.x)-.06,abs(q.y+.020)-.020))); s+=smoothstep(.004,-.004,cl)*float3(.85,.92,1.)*.9;
    q=p-float2(1.27,.29); float an=atan2(q.x,q.y); float st=length(q)*(1.+.42*cos(an*5.+3.1416)*-1.); s+=smoothstep(.006,-.006,st-.058)*float3(1.,.85,.2)*1.5; }
return (c*1.2+s)*step(edge,0.)*Wake*Bright;"""
ROCKET_NAMES = ("Way", "Count", "Thrust", "High", "Beat", "Wake")      # numbers 12 and on of the primitive, as in IslandCapsule.cpp


def cabin_rocket(mat):
    where = node(mat, "TextureCoordinate", 0)
    names = {"UV": where, "Bright": number(mat, "Bright", 1.5, 100)}
    for i, name in enumerate(ROCKET_NAMES):
        item = number(mat, name, 1. if name == "Wake" else 0., 300 + 90 * i)
        item.set_editor_property("use_custom_primitive_data", True)
        item.set_editor_property("primitive_data_index", DIAL_FIRST + i)
        names[name] = item
    out(code(mat, ROCKET_SHADER, names, 3, 0), MP.MP_EMISSIVE_COLOR)
    out(code(mat, "float2 p=float2((UV.x-.5)*3.0,.5-UV.y), e=abs(p)-float2(1.5-.10,.5-.10); return length(max(e,0.))-.10<0.?1.:0.;", {"UV": where}, 1, 1500), MP.MP_OPACITY_MASK)


def cabin_plain(mat):
    out(colour(mat, "Tint", .012, .012, .013), MP.MP_BASE_COLOR)
    out(number(mat, "Rough", .55, 200), MP.MP_ROUGHNESS)
    out(number(mat, "Metal", 0., 300), MP.MP_METALLIC)
    out(code(mat, "return T*G;", {"T": colour(mat, "Tint", .012, .012, .013, 400), "G": number(mat, "Glow", 0., 500)}, 3, 600), MP.MP_EMISSIVE_COLOR)


# A mirror: what the small lens behind it saw (IslandSpiegel.cpp), the other way round, with in alpha how far away it is (cm). In a car with a
# roof everything far away is dark around the back window; whoever sits in the car is close by, and in the shade.
SPIEGEL_SHADER = """float2 q=(UV-.5)*float2(Shape,1.); float r=Round*.5; float2 e=abs(q)-float2(Shape*.5-r,.5-r); float edge=length(max(e,0.))+min(max(e.x,e.y),0.)-r;
float2 size; Pic.GetDimensions(size.x,size.y); float2 u=float2(1.-UV.x,UV.y), d=.38/size; float4 c=0.; float near=1e6;
[unroll] for(int k=0;k<4;k++) { float4 s=Texture2DSampleLevel(Pic,PicSampler,u+d*float2(k&1?1.:-1.,k&2?1.:-1.),0); c+=s*.25; near=min(near,s.a); }
float2 w=abs(UV-float2(.5,.46))-float2(.36,.30)+.10; float pane=length(max(w,0.))-.10; float far=smoothstep(190.,240.,near);
float3 see=c.rgb*lerp(1.,lerp(.5,lerp(1.,.055,smoothstep(-.012,.012,pane)),far),Closed);
float rim=smoothstep(-.075,-.045,edge);
return see*lerp(.93,.45,rim)*lerp(1.,1.35,smoothstep(-.060,-.045,edge)*(1.-smoothstep(-.045,-.030,edge)));"""


def cabin_spiegel(mat):
    path = dest + "/RT_Spiegel"
    film = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset("RT_Spiegel", dest, u.TextureRenderTarget2D, u.TextureRenderTargetFactoryNew())
    film.set_editor_property("render_target_format", u.TextureRenderTargetFormat.RTF_RGBA16F)
    for name in ("size_x", "size_y"):
        film.set_editor_property(name, 16)
    lib.save_loaded_asset(film, False)
    where = node(mat, "TextureCoordinate", 0)
    shape, round_ = number(mat, "Shape", 3.4, 100), number(mat, "Round", .6, 200)
    pic = node(mat, "TextureObjectParameter", 400, parameter_name="Picture", texture=film, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    out(code(mat, SPIEGEL_SHADER, {"UV": where, "Pic": pic, "Shape": shape, "Round": round_, "Closed": number(mat, "Closed", 0., 300)}, 3, 0), MP.MP_EMISSIVE_COLOR)
    out(code(mat, "float2 q=(UV-.5)*float2(Shape,1.); float r=Round*.5; float2 e=abs(q)-float2(Shape*.5-r,.5-r); return length(max(e,0.))+min(max(e.x,e.y),0.)-r<0.?1.:0.;", {"UV": where, "Shape": shape, "Round": round_}, 1, 1500), MP.MP_OPACITY_MASK)


try:
    LIT_GLASS = u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
except AttributeError:
    LIT_GLASS = u.TranslucencyLightingMode.TLM_SURFACE
glass_in = master("M_CabinGlass", cabin_glass, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=LIT_GLASS, two_sided=True)
dials_in = master("M_CabinDials", cabin_dials, shading_model=u.MaterialShadingModel.MSM_UNLIT, blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True)
plain_in = master("M_CabinPlain", cabin_plain)
spiegel_in = master("M_CabinSpiegel", cabin_spiegel, shading_model=u.MaterialShadingModel.MSM_UNLIT, blend_mode=u.BlendMode.BLEND_MASKED, two_sided=False)
rocket_in = master("M_CabinRaket", cabin_rocket, shading_model=u.MaterialShadingModel.MSM_UNLIT, blend_mode=u.BlendMode.BLEND_MASKED, two_sided=True)


def mesh(folder, file, scale):
    """As in ImportMods.py, but without a distance field: nobody but he himself ever sees this, and that field took most of the
    minute and of the memory of every import."""
    opts = u.FbxImportUI()
    for name, value in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False).items():
        opts.set_editor_property(name, value)
    data = opts.get_editor_property("static_mesh_import_data")
    for name, value in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, import_uniform_scale=scale).items():
        data.set_editor_property(name, value)
    for name, value in (("distance_field_resolution_scale", 0.), ("build_nanite", True)):
        try:
            data.set_editor_property(name, value)
        except Exception as problem:
            u.log_warning("CABIN_OPTION %s: %s" % (name, problem))
    return bring(folder, file, opts)


def same(files):
    digest = hashlib.sha1((RECIPE + str(SCALES.get(files.name, 1.))).encode())
    for item in sorted(files.glob("*.fbx")):
        digest.update(("%s %d %d" % (item.name, item.stat().st_size, int(item.stat().st_mtime))).encode())
    for item in sorted(files.glob("*.png")):
        digest.update(("%s %d" % (item.name, item.stat().st_size)).encode())
    return digest.hexdigest()


def cabin(files):
    ident = files.name
    mark = content / (ident + ".txt")
    folder = dest + "/" + ident
    if lib.does_directory_exist(folder) and mark.exists() and mark.read_text() == same(files):
        return False
    lib.make_directory(folder)
    seen = json.loads((files / "cabin.json").read_text(encoding="utf8")).get("parts", {})
    worn = {key(str(p).split("/")[-1].split(".")[0][3:]): p for p in lib.list_assets(mods + "/" + ident, False) if "/MI_" in str(p)}
    scale = float(SCALES.get(ident, 1.))
    for file in sorted(files.glob("SM_*.fbx")):
        model = mesh(folder, file, scale)
        slots = model.get_editor_property("static_materials")
        lost = 0
        for index, entry in enumerate(slots):
            slot = str(entry.material_slot_name)
            own = str((seen.get(slot) or {}).get("tex") or "-") + ".png"
            if (files / own).exists():                       # a better picture of its own: the clear parts of the gauges of the Cessna had become a white board
                model.set_material(index, finish(folder, slot, {"kind": "masked", "texture": own}, {}, files))
                continue
            there = worn.get(key(slot))
            if there:
                model.set_material(index, lib.load_asset(there))
                continue
            part = seen.get(slot) or ({"color": "#" + slot.split("_")[1][:6]} if slot.startswith("C_") else {})      # C_<colour>_<name>: made by hand (juk.py)
            model.set_material(index, finish(folder, slot, {"kind": "flat" if part.get("kind") != "emissive" else "emissive", "color": part.get("color") or "#303034"}, {}, files))
            lost += 1
        held = simplify(model)
        lib.save_loaded_asset(model, False)
        box = model.get_bounding_box()
        u.log("CABIN_MESH %s %d slots, %d of its own  %.0f x %.0f x %.0f cm  nanite %d" % (model.get_name(), len(slots), lost, box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z, held))
    mark.write_text(same(files))
    return True


# My own things: the little dinosaur, and the inside of the rocket. A slot is called C_<colour>_<name>[_r<rough %>][_m<metal %>][_g<glow, tenths>].
for file in sorted((root / "Art" / "Cabin").glob("SM_*.fbx")):
    mark = content / (file.stem + ".txt")
    stamp = RECIPE + LOOK + "%d" % file.stat().st_size
    if mark.exists() and mark.read_text() == stamp:
        continue
    model = mesh(dest, file, 1.)
    for index, entry in enumerate(model.get_editor_property("static_materials")):
        slot = str(entry.material_slot_name)
        words = slot.split("_")
        path = dest + "/MI_" + tidy(slot)
        item = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset("MI_" + tidy(slot), dest, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        ed.set_material_instance_parent(item, plain_in)
        ed.set_material_instance_vector_parameter_value(item, "Tint", linear("#" + words[1][:6]))
        for word in words[3:]:
            for letter, name, size in (("r", "Rough", 100.), ("m", "Metal", 100.), ("g", "Glow", 10.)):
                if word[0] == letter and word[1:].isdigit():
                    ed.set_material_instance_scalar_parameter_value(item, name, int(word[1:]) / size)
        ed.update_material_instance(item)
        lib.save_loaded_asset(item, False)
        model.set_material(index, item)
    if "Capsule" in file.stem:
        simplify(model)
    lib.save_loaded_asset(model, False)
    mark.write_text(stamp)
    u.log("CABIN_OWN " + file.stem)

skipped = json.loads((HERE / "Seats.json").read_text(encoding="utf8")) if (HERE / "Seats.json").exists() else {}      # no good from inside: he looks from the bonnet
# The rides he drives most go first.
FIRST = ["Aventador", "Chiron", "Mini", "Politie", "Scania", "Stinger", "Wrangler", "LionsCity", "Brandweer", "Cirrus", "Niniette", "Ecureuil", "RedBullF1", "Kart", "Quad", "Tractor"]
line = sorted((d.parent for d in (root / "Art" / "Cabin").glob("*/cabin.json") if not skipped.get(d.parent.name, {}).get("skip")), key=lambda d: (FIRST.index(d.name) if d.name in FIRST else 99, d.name))
count = 0
for files in line:
    try:
        count += cabin(files)
    except Exception as problem:
        u.log_error("CABIN_FAILED %s: %s" % (files.name, problem))

# A picture with nothing but clearness in it (D3DFMT_A8) is black; ours had come out white (Tools/Mods/modx): the strips and running boards of the
# G class, the grille and the window frames of the school bus, and their insides. The same file again, with the colour it should have.
for ident in ("GKlasse", "Gulfstream", "Schoolbus"):
    mark, where = content / ("black-" + ident + ".txt"), mods + "/" + ident + "/T_black"
    if not lib.does_asset_exist(where) or (mark.exists() and mark.read_text() == RECIPE):
        continue
    task = u.AssetImportTask()
    for name, value in dict(filename=str(root / "Art" / "Cabin" / "black.png"), destination_path=mods + "/" + ident, destination_name="T_black", automated=True, replace_existing=True, save=True).items():
        task.set_editor_property(name, value)
    assets.import_asset_tasks([task])
    item = lib.load_asset(where)
    item.set_editor_property("never_stream", True)
    lib.save_loaded_asset(item, False)
    mark.write_text(RECIPE)
    u.log("CABIN_BLACK %s %s" % (ident, item.get_path_name()))
look_file.write_text(LOOK)
u.log("CABINS_READY %d of %d" % (count, len(line)))
