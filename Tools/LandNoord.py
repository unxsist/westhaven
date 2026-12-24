"""Materials of the north. Run by Land.py with all its helpers in scope, after its own suits and before the models are brought in.
M_Bast: bark under living moss (the moss of the ground pictures, thick at the foot, in the hollows and on the wet north side). M_Gloei: what glows at night.
suits-noord.json beside the models holds every suit with its own numbers."""
import json as _json

# ------------------------------------------------------------------ bark with moss
@recipe("M_Bast",where=DEST,uses=GROWS,helpers=(FROST,))
def bast():
    uv=code("return UV/Size;",{"UV":node("TextureCoordinate",coordinate_index=0),"Size":colour("Size",1,1,1)},2)
    def pic(name,tex,kind):
        n=node("TextureSampleParameter2D",parameter_name=name,texture=tex); n.set_editor_property("sampler_type",kind); link(uv,n,"UVs"); n.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS); return n
    d=pic("Skin",SKINS["bark_oak"][0],u.MaterialSamplerType.SAMPLERTYPE_COLOR); nn=pic("Bump",SKINS["bark_oak"][1],u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    c=code(FROST+"""
float3 M=WP*.01, n=normalize(N); float h=L.z*.01, g=dot(T,float3(.3,.59,.11));
float4 a1=Noise.Sample(NoiseSampler,M.xy/2.9+M.z*float2(.31,.23)), a2=Noise.Sample(NoiseSampler,float2(M.x+M.y,M.z*.55)/9.7+R);
float3 c=T*Tint*lerp(.84,1.14,frac(R*5.7));
// Broad streaks: old bark is grey where rain runs, red where it is new.
c*=lerp(float3(.80,.92,1.05),float3(1.12,1.,.90),smoothstep(.3,.7,a2.g))*lerp(.82,1.12,a2.r);
// Moss: thick at the foot, higher on the side of the north, on everything that lies, and first in what sticks out least.
float north=saturate(.5-n.y*.5), reach=High*(.30+.95*a2.g)*(.45+.75*north);
float moss=max(saturate((reach-h)/(reach*.65+.05)),saturate(n.z*1.9-.35))*Moss;
moss=smoothstep(.36,.60,moss+(a1.r-.5)*.62+(a1.a-.5)*.24+(g-.25)*.22-.10);
float2 q=abs(n.z)>.62?M.xy:abs(n.x)>abs(n.y)?float2(M.y,-M.z):float2(M.x,-M.z);
float4 ma=TA.Sample(TASampler,float3(q/1.35,Layer)), mb=TB.Sample(TBSampler,float3(q/1.35,Layer));
float rim=pow(1.-saturate(dot(n,normalize(Cam-WP))),2.5);
float3 green=ma.rgb*lerp(float3(1.35,1.30,.60),float3(.85,1.12,.75),a2.r)*(1.+1.1*rim)*1.25;
c=lerp(c,green,moss);
// Lichen: pale spots higher up.
float spot=smoothstep(.70,.80,a1.a*.6+a1.g*.4)*(1.-moss)*Lichen; c=lerp(c,float3(.42,.47,.36)*(.6+g*2.),spot*.75);
c*=lerp(.42,1.,Data.x);
float cap=saturate(frost*1.3-.1)*smoothstep(.35,.8,n.z); c=lerp(c,float3(.80,.85,.93),cap);
c*=lerp(1.,.60,Wet*(1.-cap));
Rgh=lerp(lerp(.86,.96,moss),lerp(.42,.60,moss),Wet*.8*(1.-cap));
Bmp=normalize(lerp(float3(B.xy*Deep,B.z),float3((mb.rg*2.-1.)*1.4,1.),moss));
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"T":(d,"RGB"),"B":(nn,"RGB"),"L":node("LocalPosition"),"N":node("VertexNormalWS"),"R":node("PerInstanceRandom"),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"Data":node("TextureCoordinate",coordinate_index=2),
        "TA":sheet(LAYERS_A),"TB":sheet(LAYERS_B),"Noise":sheet(NOISE),"Tint":colour("Tint",1,1,1),"Moss":number("Moss",1.),"High":number("High",8.),"Lichen":number("Lichen",.6),"Deep":number("Deep",1.4),"Layer":number("Layer",3.),"Snow":dial("Snow"),"Wet":dial("Wet"),"Night":dial("Night")},3,{"Rgh":1,"Bmp":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Rgh"),MP.MP_ROUGHNESS); prop(number("Specular",.22),MP.MP_SPECULAR); prop((c,"Bmp"),MP.MP_NORMAL)
    prop(code("return lerp(.35,1.,D.x);",{"D":node("TextureCoordinate",coordinate_index=2)},1),MP.MP_AMBIENT_OCCLUSION)

# ------------------------------------------------------------------ what glows at night
@recipe("M_Gloei",where=DEST,uses=GROWS)
def gloei():
    paint=node("TextureSampleParameter2D",parameter_name="Paints",texture=PAINTS); paint.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_CLAMP_WORLD_GROUP_SETTINGS); link(node("TextureCoordinate",coordinate_index=0),paint,"UVs")
    prop(code("return lerp(T,dot(T,float3(.3,.59,.11)).xxx*float3(1.15,1.1,1.),.55);",{"T":(paint,"RGB")}),MP.MP_BASE_COLOR); prop(code("return .45;",{},1),MP.MP_ROUGHNESS)
    # He comes near and they burn brighter; otherwise they breathe, each at its own pace.
    prop(code("float near=saturate(1.-length(WP.xy*.01-Him.xy)/7.); return T*T*(Night*(.55+.25*sin(View.GameTime*(.7+R)+R*40.))*(1.+2.2*near*near)+.015)*Glow;",{"T":(paint,"RGB"),"Night":dial("Night"),"R":node("PerInstanceRandom"),"WP":node("WorldPosition"),"Him":(spot("Him"),""),"Glow":number("Glow",5.)}),MP.MP_EMISSIVE_COLOR)

# ------------------------------------------------------------------ stone, clay, bone and ice: pictures of the ground laid from three sides, in the thing's own space, so that it stays put on what rocks, rolls or tilts
DRIE="""
// The thing's own space comes from the engine (LP: where in the thing; AX AY AZ: how its axes lie in the world). Until 24 December it was worked out from the difference between neighbouring pixels (ddx, ddy): in Nanite two
// neighbours often lie in two triangles, then the outcome is anything at all, and stones got black flecks of two by two pixels and ice dark triangles.
float3 L=LP*.01, ax=normalize(AX), ay=normalize(AY), az=normalize(AZ);
#define NAAR(e) (ax*(e).x+ay*(e).y+az*(e).z)
// The side a spot is painted from follows the smooth surface, not the one flat triangle it lies in: otherwise every triangle chooses for itself and the ice wears a camouflage suit.
float3 n=normalize(N), ns=abs(float3(dot(n,ax),dot(n,ay),dot(n,az))), w0=pow(ns,4.); w0/=dot(w0,1.);
float4 a1=0; [branch] if(w0.z>.02) a1+=w0.z*Noise.Sample(NoiseSampler,L.xy/2.7+R*3.); [branch] if(w0.x>.02) a1+=w0.x*Noise.Sample(NoiseSampler,L.yz/2.7+.37+R*3.); [branch] if(w0.y>.02) a1+=w0.y*Noise.Sample(NoiseSampler,L.xz/2.7+.71+R*3.);
float4 a2=Noise.Sample(NoiseSampler,float2(L.x+L.y*.6,L.z-L.y*.4)/7.9+R);
// Never below zero before the power: that is no number, all three sides fell away and black flakes stayed behind. And no cells in it (blue channel), their edges are cut with scissors.
float3 w3=pow(max(ns+(float3(a1.r,a1.g,1.-a1.r)-.5)*.20,.0001),5.); w3=saturate(w3/dot(w3,1.)-.06); w3/=dot(w3,1.);
float4 da=0, db=0; float3 dent=0;
[branch] if(w3.z>0.) { float2 q=L.xy/Tile+R; float4 b=TB.Sample(TBSampler,float3(q,Layer)); da+=w3.z*TA.Sample(TASampler,float3(q,Layer)); db+=w3.z*b; float2 t=b.rg*2.-1.; dent+=w3.z*(t.x*NAAR(float3(1,0,0))+t.y*NAAR(float3(0,1,0))); }
[branch] if(w3.x>0.) { float2 q=float2(L.y,-L.z)/Tile+R; float4 b=TB.Sample(TBSampler,float3(q,Layer)); da+=w3.x*TA.Sample(TASampler,float3(q,Layer)); db+=w3.x*b; float2 t=b.rg*2.-1.; dent+=w3.x*(t.x*NAAR(float3(0,1,0))-t.y*NAAR(float3(0,0,1))); }
[branch] if(w3.y>0.) { float2 q=float2(L.x,-L.z)/Tile+R; float4 b=TB.Sample(TBSampler,float3(q,Layer)); da+=w3.y*TA.Sample(TASampler,float3(q,Layer)); db+=w3.y*b; float2 t=b.rg*2.-1.; dent+=w3.y*(t.x*NAAR(float3(1,0,0))-t.y*NAAR(float3(0,0,1))); }
// A dent lies along the surface: it can lean a normal over, never turn it inward.
dent-=n*dot(n,dent);
"""
def drie(**more):
    S,T=u.MaterialVectorCoordTransformSource,u.MaterialVectorCoordTransform; own=next(getattr(S,k) for k in ("TRANSFORMSOURCE_INSTANCE","TRANSFORMSOURCE_PARTICLE_WORLD") if hasattr(S,k))
    def axis(*v): a=node("Constant3Vector",constant=u.LinearColor(*v,0.)); b=node("Transform",transform_source_type=own,transform_type=T.TRANSFORM_WORLD); link(a,b,""); return b
    return dict({"LP":node("LocalPosition"),"AX":axis(1.,0.,0.),"AY":axis(0.,1.,0.),"AZ":axis(0.,0.,1.),"Data":node("TextureCoordinate",coordinate_index=2),"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"R":node("PerInstanceRandom"),
        "TA":sheet(LAYERS_A),"TB":sheet(LAYERS_B),"Noise":sheet(NOISE),"Snow":dial("Snow"),"Wet":dial("Wet"),"Night":dial("Night")},**more)

@recipe("M_Kei",where=DEST,uses=GROWS,helpers=(FROST,DRIE),tangent_space_normal=False)
def m_kei():
    c=code(FROST+DRIE+"""
float g=dot(da.rgb,float3(.3,.59,.11)); float3 c=lerp(g.xxx,da.rgb,Own)*Tint*lerp(.80,1.16,a2.r)*lerp(float3(.92,.98,1.06),float3(1.08,1.,.90),a2.g);
// Grey and orange lichen on the sides that see the sky; moss where it is damp, first on what lies level.
float spot=smoothstep(.60,.72,a1.a*.55+a1.g*.45+n.z*.06)*Lichen; c=lerp(c,lerp(float3(.44,.47,.37),float3(.62,.36,.10),smoothstep(.62,.70,a2.b))*(.55+g*1.6),spot*.8);
float moss=smoothstep(.40,.62,n.z*.50+.18+(a1.r-.5)*.75+(a2.g-.5)*.55+(1.-Data.x)*.35+Moss*.6-.6)*saturate(Moss*3.);
c=lerp(c,float3(.105,.150,.028)*(.55+1.5*a1.g+g),moss);
c*=lerp(.36,1.,Data.x)*lerp(.62,1.,db.a);
float cap=saturate(max(frost,White)*1.3-.1)*smoothstep(.36,.66,n.z+(a1.r-.5)*.35)*Cap; c=lerp(c,float3(.80,.85,.93),cap);
float soak=Wet*(1.-cap); c*=lerp(1.,.60,soak);
Rgh=lerp(lerp(lerp(.72,.97,db.b),.95,moss),.30,soak*.75); Out=normalize(n+dent*Deep*(1.-.6*moss)*(1.-.7*cap)); Occ=lerp(.35,1.,Data.x)*lerp(.65,1.,db.a);
return lerp(min(c,.82),dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",drie(Layer=number("Layer",10.),Tile=number("Tile",3.2),Tint=colour("Tint",1,1,1),Own=number("Own",.6),Moss=number("Moss",.5),Lichen=number("Lichen",.7),Deep=number("Deep",1.2),Cap=number("Cap",1.),White=number("White",0.)),3,{"Rgh":1,"Occ":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Rgh"),MP.MP_ROUGHNESS); prop(number("Specular",.28),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL); prop((c,"Occ"),MP.MP_AMBIENT_OCCLUSION)

@recipe("M_Ijs",where=DEST,uses=GROWS,helpers=(FROST,DRIE),tangent_space_normal=False)
def m_ijs():
    c=code(FROST+DRIE+"""
float3 see=normalize(Cam-WP); float edge=pow(1.-saturate(abs(dot(n,see))),3.);
// Old ice is blue where it is thick and in every crack, milky where air is in it; the melt runs down it in long soft streaks, and thin dark bands are the winters it grew in.
float4 a3=Noise.Sample(NoiseSampler,float2((L.x*.8+L.y*.6)/5.3+L.z*.012,L.z/31.)+R*7.);
float thick=saturate(1.10-Data.x+(a2.r-.5)*.55+(a3.r-.5)*.60+.12); float band=smoothstep(.30,.0,abs(frac(L.z*.34+L.x*.05+(a2.r-.5)*.8)-.5)*2.-.04)*smoothstep(.35,.7,a3.r);
float3 c=lerp(float3(.60,.83,.92),float3(.040,.27,.54),smoothstep(.05,.95,thick)); c=lerp(c,min(da.rgb,.80)*lerp(float3(1.05,1.20,1.25),float3(.45,.95,1.25),thick),.38); c*=lerp(1.,.80,band*.6);
c=lerp(c,float3(.74,.90,.96),smoothstep(.45,1.,a3.r*.55+a2.r*.45)*.38); c*=lerp(.95,1.05,a1.r);
float sn=smoothstep(.42,.70,n.z+(a1.r-.5)*.40+(a2.a-.5)*.25)*Cap; c=lerp(c,float3(.84,.89,.95)*lerp(.92,1.04,a1.g),sn);
float open=lerp(.35,1.,Data.x);
Rgh=lerp(lerp(.10,.34,a1.a)+edge*.05,.86,sn); Rgh=lerp(Rgh,.08,Wet*(1.-sn)*.6); Out=normalize(n+dent*lerp(.55,.8,sn));
// Light goes through it: it never gets black inside, and by moonlight it still has a little of its own.
float near=saturate(1.-length(WP.xy*.01-Him.xy)/6.);
Lit=c*lerp(float3(.55,.95,1.25),float3(1.,1.,1.),sn)*Through*(1.-sn*.85)*lerp(1.,.10+.10*near,Night)*(.45+.55*open);
return lerp(min(c,.88),dot(c,float3(.3,.59,.11))*float3(.72,.94,1.15),Night*.4);""",drie(Cam=node("CameraPositionWS"),Him=(spot("Him"),""),Layer=number("Layer",16.),Tile=number("Tile",4.5),Cap=number("Cap",1.),Through=number("Through",.30)),3,{"Rgh":1,"Lit":3,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Rgh"),MP.MP_ROUGHNESS); prop(number("Specular",.42),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL); prop((c,"Lit"),MP.MP_EMISSIVE_COLOR); prop(code("return lerp(.4,1.,D.x);",{"D":node("TextureCoordinate",coordinate_index=2)},1),MP.MP_AMBIENT_OCCLUSION)

for name,run in RECIPES: run()

# ------------------------------------------------------------------ the suits
def _skin(key):
    if key in SKINS: return SKINS[key]
    folder=ART/"Land"/"Bark"; SKINS[key]=(picture(folder/("T_%s_D.jpg"%key),srgb=True,size=2048 if key=="bark_reus" else 1024),picture(folder/("T_%s_N.jpg"%key),normal=True,size=2048 if key=="bark_reus" else 1024)); return SKINS[key]
for key,it in _json.loads((ART/"Land"/"suits-noord.json").read_text()).items():
    pics=[]
    for slot,what in it.get("pictures",{}).items(): base,_,kind=what.rpartition("_"); pics.append((slot,_skin(base)["DNR".index(kind)]))
    if it["parent"] in ("M_Grow","M_Gloei","M_Kei","M_Ijs"): pics=[]
    SUITS[key]=suit("MI_N_"+key,it["parent"],tuple(sorted(it.get("numbers",{}).items())),tuple((k,tuple(v)) for k,v in sorted(it.get("colours",{}).items())),tuple(pics),tuple(sorted(it.get("switches",{}).items())))
u.log("NOORD suits ready")
