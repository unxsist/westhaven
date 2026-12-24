"""The streets that bend (round six): asphalt, bricks, pavements and quays that follow their own street instead of the grid of the map.
IslandCityFloor.cpp lays them and says in the corners of every triangle where it is: UV0 = metres right of the middle (or from the
kerb) and metres along; UV1 = metres to the crossing and half the width; colour = crossing, which end, is there a zebra, bricks.
It borrows the helpers and the pictures of StadArt.py and runs after it. Log lines: STAD_MATERIAL, WIJK_READY."""
from pathlib import Path
_stad=Path(__file__).with_name("StadArt.py")
_text=_stad.read_text(encoding="utf8")
_real=__file__
# Only its helpers, up to the first material, and the maker of instances.
exec(compile(_text[:_text.index('@material("M_StadVast")')],str(_stad),"exec"))
exec(compile(_text[_text.index("def instance("):_text.index("# What the parts of a model wear.")],str(_stad),"exec"))
marks_file=content/"WijkArt.json"
marks=json.loads(marks_file.read_text()) if marks_file.exists() else {}
BOOK.clear()
def make(name):
    """As in StadArt, but its version is the text of this file's piece: inspect does not know code that came out of exec."""
    global mat
    f,settings,mark=BOOK[name]
    mark=digest(HELPERS,mark)
    path=DEST+"/"+name
    if fresh(name,mark): return lib.load_asset(path)
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path); ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    f()
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False): raise RuntimeError("STAD_FAILED "+name)
    keep(name,mark); u.log("STAD_MATERIAL "+name)
    return mat
_mine=Path(_real).read_text(encoding="utf8")
def material(name):
    def wrap(f):
        start=_mine.index('@material("%s")'%name); end=_mine.find("\n@material(",start+5)
        BOOK[name]=(f,{},_mine[start:end if end>0 else None]); return f
    return wrap
def uv(index): return node("TextureCoordinate",coordinate_index=index)
def along(cm): return code("return UV/%f;"%(cm*.01),{"UV":uv(0)},2)

COMMON="""
float2 P=WP.xy*.01;
#define H1(a) frac(sin(dot(a,float2(12.9898,78.233)))*43758.5453)
#define LINE(v,m,h) saturate((h-abs((v)-(m)))/w+.5)
#define SPAN(v,lo,hi) (saturate(((v)-(lo))/w+.5)*saturate(((hi)-(v))/w+.5))
"""

@material("M_WijkStraat")
def _():
    """A street: lines, crossings, arrows, cycle paths, manholes, drains, patches and cracks, all in its own bend."""
    p=node("WorldPosition"); vc=node("VertexColor")
    a_d,a_n=own("Asfalt_D",down(420.)),own("Asfalt_N",down(420.))
    # On a crossing the metres along fan out round a point and would pull the bricks into wood grain: there they lie as on the map.
    lay=code("return (VR>.5?WP.xy*.01:UV)/2.;",{"UV":uv(0),"WP":p,"VR":(vc,"R")},2)
    b_d,b_n=own("Visgraat_D",lay),own("Visgraat_N",lay)
    old=texture("/Game/Island/Scenery/asphalt_02_Diffuse",down(700.,.3))
    broad,fine=texture(NOISE,down(5200.,.4)),texture(NOISE,down(900.,1.))
    s=code(COMMON+"""
float a=UV.x, g=UV.y, b=WZ.x, half_=WZ.y, A=abs(a);
bool cross_=VR>.5, late=VG>.5, zeb=VB>.5, brick=VA>.5;
float near_=(late==(a>0.))?1.:0.;     // on the side that comes up to the crossing
float w=max(length(fwidth(P)),.006);
float noise=saturate(Fine.g*1.9-.28), wide=saturate(Broad.r*1.9-.3);
bool main_=half_>11., big=main_;
bool alley=brick && half_<3.6;
float lane=main_?(A>5.35?7.53:3.18):alley?1.7:brick?2.7:3.12;
float in_=A-lane;
float2 k_=floor(P/64.);
// --- the road itself: asphalt, or bricks in the old streets
float3 asf=D*lerp(float3(.45,.465,.50),float3(.58,.595,.625),wide)*lerp(.86,1.12,noise);
asf=lerp(asf,O*float3(.60,.615,.66),smoothstep(.35,.8,wide)*.55);
float3 bri=B*float3(1.62,.98,.80)*lerp(.80,1.18,wide)*lerp(.88,1.1,noise);
if(alley) bri=B*float3(1.16,1.08,.97)*lerp(.84,1.16,wide)*lerp(.86,1.12,noise);
float3 c=brick?bri:asf;
float track=cross_?0.:exp(-pow((abs(in_)-.82)/.30,2.))*(big||A<6.?1.:0.);
c*=1.-(brick?.10:.16)*track;
c*=1.-.12*exp(-pow(in_/.35,2.))*(cross_?0.:1.);
Rough=lerp(brick?.88:.86,.70,track);
Mix=brick?1.:0.;
if(!brick) {
    // patches where the road was opened, with a seam of tar round them
    float2 cell=float2(floor(g/8.),floor((a+20.)/3.4));
    float h=H1(cell+k_*7.);
    if(!cross_ && h<.17) {
        float2 f=float2(frac(g/8.)*8.,frac((a+20.)/3.4)*3.4), s_=float2(2.2+h*24.,1.4+H1(cell+3.)*1.6), m=abs(f-s_*.5-float2(.4,.2))-s_*.5;
        float e=max(m.x,m.y);
        c=lerp(c,c*lerp(.62,1.35,H1(cell+9.)),saturate(-e/w+.5));
        c=lerp(c,float3(.018,.018,.02),LINE(e,0.,.035)*.85);
    }
    c=lerp(c,float3(.022,.022,.024),LINE(A,big?5.62:.42,.018)*step(.25,noise)*(cross_?0.:.7));
    float2 cp=P*.38+float2(noise,wide)*1.1, ci=floor(cp); float2 best=float2(0.,9.);
    [branch] if(wide>.52 && noise>.3 && w<.05) { best=9.; [loop] for(int i=0;i<9;i++) { float2 o=float2(i%3-1,i/3-1), r=o+float2(H1(ci+o),H1(ci+o+17.))-frac(cp); float q=dot(r,r); if(q<best.x) { best.y=best.x; best.x=q; } else if(q<best.y) best.y=q; } }
    float crack=saturate(1.-(sqrt(best.y)-sqrt(best.x))/.022)*smoothstep(.52,.8,wide)*step(.3,noise)*saturate((.05-w)/.02);
    c*=1.-.72*crack;
} else if(!cross_) {
    // Where the bricks sank a little they are darker, and moss grows along the gutter.
    float2 cell=float2(floor(g/8.),floor((a+20.)/4.)); float h=H1(cell+k_*5.);
    if(h<.22) { float2 f=float2(frac(g/8.)*8.,frac((a+20.)/4.)*4.)-float2(4.,2.); c*=lerp(1.,.78,smoothstep(1.9,.5,length(f*float2(.6,1.)))); }
    c=lerp(c,c*float3(.62,.86,.46),smoothstep(half_-1.1,half_-.4,A)*smoothstep(.42,.8,noise)*.8);
}
// oil under where the cars wait, and black streaks of tyres
float wait=near_*SPAN(b,5.8,24.)*((cross_||!zeb)?0.:1.);
c*=1.-.45*wait*exp(-pow(in_/.42,2.))*smoothstep(.35,.75,noise);
// --- red cycle paths: beside the boulevard, and a strip along the avenues
float path0=main_?9.42:6.35, path1=main_?11.34:7.62;
float pa=(!cross_ && !brick)?SPAN(A,path0,path1):0.;
float3 red=D*float3(.62,.115,.07)*lerp(.85,1.15,noise);
c=lerp(c,red,pa*.93); Rough=lerp(Rough,.8,pa);
// --- paint
float paint=0.;
if(!cross_) {
    float free=zeb?step(5.9,b):1.;
    if(main_) { paint=max(paint,(LINE(A,.17,.07))*free); paint=max(paint,LINE(A,5.35,.075)*free*step(frac(g/8.),.34)); }
    else if(!brick) paint=max(paint,LINE(a,0.,.075)*free*((zeb&&b<16.)?1.:step(frac(g/6.),.5)));
    if(!brick) paint=max(paint,LINE(A,path0-.14,.06)*free*step(frac(g/2.),.6));
    // zebra: broad bars along the street
    float zebra=zeb?SPAN(b,1.3,4.5)*step(A,half_-.7)*SPAN(frac(a*.92+.25)/.92,0.,.54):0.;
    paint=max(paint,zebra);
    // the line to stop at
    if(zeb) paint=max(paint,near_*SPAN(b,5.35,5.85)*SPAN(A,.28,!brick?path0-.25:half_-.5));
    // arrows for the lanes
    float t=(b-9.)/4.6, l=abs(in_);
    if(zeb && !brick && near_>.5 && t>0. && t<1. && A<9.3) paint=max(paint,saturate((t<.36?t*1.35-l:.085-l)/w+.5));
    // a bicycle on the red path
    float bi=frac(g/48.+.25*near_)*48.;
    if(pa>0. && bi<2.8) { float2 e=float2(bi-1.4,A-(path0+path1)*.5);
        float o1=abs(length(e-float2(-.62,0.))-.36),o2=abs(length(e-float2(.62,0.))-.36);
        float fr=min(abs(e.y)+max(0.,abs(e.x)-.62)*4.,abs(e.y-.38)+max(0.,abs(e.x-.05)-.42)*4.);
        float s1=abs((e.x+.62)*.55-(e.y)*.83)+max(0.,abs(e.y-.2)-.2)*4., s2=abs((e.x-.62)*.6+(e.y)*.8)+max(0.,abs(e.y-.2)-.2)*4.;
        paint=max(paint,saturate((.055-min(min(o1,o2),min(fr,min(s1,s2))))/w+.5)); }
}
float worn=smoothstep(.16,.5,noise+.28-.30*track-.12*wide);
paint*=lerp(.18,1.,worn);
c=lerp(c,float3(.74,.75,.73)*lerp(.8,1.05,D.g*1.6),paint); Rough=lerp(Rough,.55,paint);
// --- the gutter with its drains, and manholes
if(!cross_) {
    float gut=saturate(((alley?.24-A:A-half_+.36))/w+.5);
    float3 gc=D*float3(.72,.71,.68)*lerp(.9,1.05,H1(float2(floor(g/.6),3.)))*(1.-.6*LINE(frac(g/.6)*.6,.0,.012));
    c=lerp(c,gc,gut); c*=1.-.35*LINE(A,alley?.24:half_-.36,.014); Mix*=1.-gut;
    float dg=abs(frac(g/24.)*24.-9.);
    if(!alley && A>half_-.56 && dg<.5) { float bars=step(.45,frac(A/.07)); float in2=SPAN(A,half_-.54,half_-.06)*SPAN(dg,-1.,.42);
        c=lerp(c,lerp(float3(.006,.006,.007),float3(.10,.10,.11),bars),in2); Rough=lerp(Rough,.45,in2); }
    float2 mc=float2(floor(g/24.),step(0.,a)); float mh=H1(mc+k_*3.1);
    float2 mp=float2(frac(g/24.)*24.-4.-mh*14.,A-(lane+(mh-.5)*1.6));
    float mr=length(mp);
    if(!alley && mr<.40 && mh>.35) { float ringd=SPAN(mr,.27,.30); float2 mq=abs(frac(mp*9.)-.5); float stud=step(.28,max(mq.x,mq.y))*step(mr,.26);
        float3 iron=lerp(float3(.075,.07,.066),float3(.16,.15,.14),max(ringd,stud)); float on_=saturate((.36-mr)/w+.5); c=lerp(c,iron,on_); Mix*=1.-on_; c*=1.-.6*LINE(mr,.37,.012); Rough=lerp(Rough,.42,step(mr,.36)); }
}
// --- rain and snow
float soak=Wet*lerp(.45,1.,wide);
float pool=Wet*saturate(smoothstep(.62,.9,wide)+(cross_?0.:smoothstep(half_-1.3,half_-.3,A)*.6));
float cap=saturate(Snow*1.2-.3-track*.8+(noise-.5)*.5)*.8;
c=lerp(c*lerp(1.,.46,soak),float3(.8,.85,.92),cap);
Rough=lerp(lerp(Rough,lerp(.26,.035,saturate(pool*1.3)),Wet),.6,cap);
Level=max(pool,paint*.4);
return c;""",{"WP":p,"UV":uv(0),"WZ":uv(1),"VR":(vc,"R"),"VG":(vc,"G"),"VB":(vc,"B"),"VA":(vc,"A"),"D":a_d,"B":b_d,"O":(old,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1,"Mix":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(lerp(N,B,saturate(M)),float3(0,0,1),saturate(L)));",{"N":a_n,"B":b_n,"M":(s,"Mix"),"L":(s,"Level")}),MP.MP_NORMAL)

@material("M_WijkStoep")
def _():
    """A pavement that bends: slabs in the pattern of the quarter, bricks where cars stand, a kerb of granite stones."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    span=node("ScalarParameter",parameter_name="Span",default_value=3.)
    own_uv=code("return UV/Span;",{"UV":uv(0),"Span":span},2)
    d,n=texture(DEST+"/T_StadTegel_D",own_uv,"Map"),texture(DEST+"/T_StadTegel_N",own_uv,"Bump")
    bd,bn=own("Visgraat_D",along(200.)),own("Visgraat_N",along(200.))
    broad,fine=texture(NOISE,down(3700.,.7)),texture(NOISE,down(800.,1.3))
    s=code(COMMON+"""
float e=UV.x, g=UV.y, b=WZ.x, half_=WZ.y;     // metres from the kerb, along it, to the crossing
float w=max(length(fwidth(P)),.006), wide=saturate(Broad.r*1.9-.3), noise=saturate(Fine.g*1.9-.28);
float3 c=D*Tint*lerp(.86,1.12,wide);
Mix=0.; Rough=.84;
if(N.z<.5) e=0.;
// where cars stand, and a band of brick along a wide street
float deep=half_>9.?0.:half_>7.?2.3:2.;
bool bay=deep>0. && b>13. && e<deep;
float band=bay?SPAN(e,.5,deep):half_>9.?SPAN(e,.5,1.5):SPAN(e,.5,1.0);
float3 brick=B*(bay?float3(1.75,.86,.62):float3(1.2,1.08,1.));
c=lerp(c,brick*lerp(.86,1.12,noise),band); Mix=band;
if(bay) { float line_=max(LINE(frac((g+3.)/6.)*6.,3.,.05)*SPAN(e,.5,deep),0.); c=lerp(c,float3(.72,.73,.71),line_*smoothstep(.15,.5,noise+.2)); }
c*=1.-.5*max(LINE(e,.5,.014),LINE(e,bay?deep:half_>9.?1.5:1.0,.014));
// ribbed white slabs where a crossing begins
if(b>1.1 && b<4.7 && e>.5 && e<1.3) { float2 q=frac(float2(e,b)/.3); c=lerp(c,float3(.70,.70,.67)*(.8+.2*step(.3,frac(e/.075))),1.-.6*step(.95,max(q.x,q.y))); Mix=0.; }
// the kerb: grey stones a metre long
float kerb=saturate((.30-e)/w+.5);
float3 stone=float3(.50,.50,.49)*lerp(.82,1.08,H1(float2(floor(g),floor(3.+half_))))*lerp(.86,1.08,noise);
stone*=1.-.62*LINE(frac(g),.5,.012);
c=lerp(c,stone,kerb); c*=1.-.45*LINE(e,.30,.012); Mix*=1.-kerb;
// gum, stains and what falls from the trees
float2 sp=floor(P*2.3); float sh=H1(sp); float2 so=frac(P*2.3)-.5-(float2(H1(sp+2.),H1(sp+5.))-.5)*.7;
c*=1.-.30*step(sh,.16)*smoothstep(.055,.03,length(so));
c*=lerp(1.,.80,smoothstep(.62,.9,wide));
float cap=saturate(Snow*1.3-.2+(noise-.5)*.5)*smoothstep(.5,.8,N.z);
float soak=Wet*lerp(.5,1.,wide)*(1.-cap), pool=Wet*smoothstep(.70,.95,wide);
c=lerp(c*lerp(1.,.55,soak),float3(.84,.88,.95),cap);
Rough=lerp(lerp(Rough,lerp(.34,.05,pool),Wet),.6,cap);
Level=max(pool,kerb*.8);
return c;""",{"WP":p,"N":up,"UV":uv(0),"WZ":uv(1),"D":(d,"RGB"),"B":bd,"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Tint":colour("Tint",1.5,1.55,1.6),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1,"Mix":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(lerp(A,B,saturate(M)),float3(0,0,1),saturate(L)));",{"A":(n,"RGB"),"B":bn,"M":(s,"Mix"),"L":(s,"Level")}),MP.MP_NORMAL)

@material("M_WijkPad")
def _():
    """Quays, shopping streets and squares: a pattern that runs along with them, between two borders of stone."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    span=node("ScalarParameter",parameter_name="Span",default_value=2.)
    own_uv=code("return UV/Span;",{"UV":uv(0),"Span":span},2)
    d,n=texture(DEST+"/T_StadKlinker_D",own_uv,"Map"),texture(DEST+"/T_StadKlinker_N",own_uv,"Bump")
    broad,fine=texture(NOISE,down(3700.,.7)),texture(NOISE,down(800.,1.3))
    s=code(COMMON+"""
float a=UV.x, g=UV.y, wide_=WZ.y>0.?WZ.y*Whole:1.e4;
float w=max(length(fwidth(P)),.006), wide=saturate(Broad.r*1.9-.3), noise=saturate(Fine.g*1.9-.28);
float3 c=D*Tint*lerp(.84,1.14,wide)*lerp(.92,1.06,noise); Rough=.84;
float e=min(a,Whole>1.5?wide_-a:1.e4);
float rim=WZ.y>0.?saturate((Rim-e)/w+.5):0.;
if(N.z<.5) rim=1.;
float3 stone=float3(.47,.46,.44)*lerp(.80,1.1,H1(float2(floor(g),a<1.?1.:2.)))*lerp(.86,1.08,noise);
stone*=1.-.6*LINE(frac(g),.5,.012);
c=lerp(c,stone,rim); c*=1.-.45*LINE(e,Rim,.012)*step(.01,rim+step(e,Rim+.1));
c=lerp(c,c*float3(.62,.86,.46),smoothstep(.62,.9,wide)*smoothstep(.4,.7,noise)*Moss);
if(Heart.z>1.) {
    // a rose laid in the paving: two dark bands, a star of sixteen points, lines that run out to the edge
    float2 hv=P-Heart.xy; float R=Heart.z, hr=length(hv), turn_=atan2(hv.y,hv.x)/6.2831853;
    float saw=abs(frac(turn_*16.)-.5)*2., star=saturate((R*(.32+.30*saw)-hr)/w+.5)*saturate((hr-R*.30)/w+.5);
    float bands=max(max(LINE(hr,R,.55),LINE(hr,R*.66,.40)),LINE(hr,R*.30,.40));
    float ray=saturate((.17-abs(frac(turn_*16.+.5)-.5)/16.*6.2831853*hr)/w+.5)*step(R*.66,hr);
    float seam=step(R+.5,hr)*max(LINE(frac(P.x/9.)*9.,4.5,.16),LINE(frac(P.y/9.)*9.,4.5,.16));
    c=lerp(c,c*float3(1.22,1.18,1.10),step(hr,R));
    c=lerp(c,dot(c,float3(.3,.5,.2))*float3(1.02,.50,.40),star*.9);
    c=lerp(c,dot(c,float3(.3,.5,.2))*float3(.52,.50,.52),saturate(bands+max(ray*step(hr,R),seam)*.8));
}
float cap=saturate(Snow*1.3-.2+(noise-.5)*.5)*smoothstep(.5,.8,N.z);
float soak=Wet*lerp(.5,1.,wide)*(1.-cap), pool=Wet*smoothstep(.70,.95,wide);
c=lerp(c*lerp(1.,.55,soak),float3(.84,.88,.95),cap);
Rough=lerp(lerp(Rough,lerp(.34,.05,pool),Wet),.6,cap);
Level=max(pool,rim*.7);
return c;""",{"WP":p,"N":up,"UV":uv(0),"WZ":uv(1),"D":(d,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Tint":colour("Tint",1.5,1.4,1.3),"Whole":number("Whole",2.),"Rim":number("Rim",.3),"Moss":number("Moss",.3),"Heart":colour("Heart",0.,0.,0.),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1,"Level":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(A,float3(0,0,1),saturate(L)));",{"A":(n,"RGB"),"L":(s,"Level")}),MP.MP_NORMAL)

@material("M_WijkStraal")
def _():
    """A spout of a big fountain (a cylinder): water that shoots up through itself, narrow at its foot, wider and torn into drops towards the top, soft at its sides."""
    mat.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode",u.TranslucencyLightingMode.TLM_SURFACE)
    p=node("WorldPosition")
    fine=texture(NOISE,code("return float2(WP.z*.0021-View.GameTime*.55,(WP.x+WP.y)*.004);",{"WP":p},2))
    s=code(COMMON+"""
float3 q=(WP-Mid)*.01; float t=View.GameTime, up=saturate(.5+L.z*.01);
float turn_=atan2(q.y,q.x)/6.2831853, own_=H1(floor(Mid.xy*.07));
float z=q.z*.42-t*2.6+own_*7.;
float a=Fine.r, k=frac(z*.37+a*.6+sin(turn_*18.85+own_*9.)*.09), drops=smoothstep(.10,.55,abs(k-.5)*2.);
float strand=.5+.5*sin(turn_*43.98+z*1.7+a*5.), side=saturate(abs(dot(N,Eye)));
// The higher, the fewer threads of it are left: at the top only loose drops.
float torn=saturate(.62*strand+.55*drops-.15+(a-.5)*.8), left_=smoothstep(up*.95-.22,up*.95+.16,torn);
Alpha=saturate(lerp(.66,.40,up)*left_+.14*(1.-up))*smoothstep(.04,.60,side)*(1.-smoothstep(.25,.6,abs(N.z)))*smoothstep(1.,.72,up)*smoothstep(.0,.04,up);
float3 c=lerp(float3(.42,.66,.74),float3(.90,.95,.98),saturate(.25+.55*drops+.30*strand));
return lerp(c,c*float3(.55,.68,.9),Night*.5);""",{"WP":p,"Mid":node("ObjectPositionWS"),"L":node("LocalPosition"),"N":node("VertexNormalWS"),"Eye":node("CameraVectorWS"),"Fine":(fine,"RGB"),"Night":dial("Night")},3,{"Alpha":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Alpha"),MP.MP_OPACITY); prop(number("Roughness",.4),MP.MP_ROUGHNESS)
    prop(code("return C*lerp(.16,.03,Night);",{"C":(s,"return"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(code("return float3((WP.xy-Mid.xy)*lerp(-.45,.65,saturate(.5+L.z*.01)),0.);",{"WP":p,"Mid":node("ObjectPositionWS"),"L":node("LocalPosition")}),MP.MP_WORLD_POSITION_OFFSET)

for name in BOOK: make(name)
_v=str(marks)
for i,(sheet,span,tint) in enumerate((("Tegel",3.,(1.75,1.95,2.15)),("Stoep3",2.4,(1.5,1.62,1.75)),("Visgraat",2.,(2.1,1.75,1.5)),("Zeshoek",2.4,(1.05,1.1,1.18)),("Stoep5",3.,(1.65,1.7,1.72)))):
    instance("MI_WijkStoep%d"%i,"M_WijkStoep",{"Span":span},{"Map":DEST+"/T_Stad%s_D"%sheet,"Bump":DEST+"/T_Stad%s_N"%sheet},{"Tint":tint})
# The shopping street, the quays, the paths to church and mill, the walk round the harbour; then the squares: market, church, and the two at the water.
for i,(sheet,span,tint,rim,moss) in enumerate((("Patroon",2.4,(1.9,1.72,1.5),.35,.0),("Visgraat",1.7,(1.95,1.22,.92),.5,.45),("Stoep5",2.,(1.35,1.32,1.25),.25,.7),("Zeshoek",2.6,(1.5,1.56,1.66),.6,.0))):
    instance("MI_WijkPad%d"%i,"M_WijkPad",{"Span":span,"Rim":rim,"Moss":moss},{"Map":DEST+"/T_Stad%s_D"%sheet,"Bump":DEST+"/T_Stad%s_N"%sheet},{"Tint":tint})
for i,(sheet,span,tint,heart) in enumerate((("Patroon",3.2,(1.75,1.7,1.65),(-2100.,-20.,21.)),("Visgraat",2.,(1.9,1.35,1.1),(-2086.,345.,9.)),("Tegel",3.2,(2.0,2.1,2.2),(2004.,-126.,12.)),("Tegel",3.2,(2.15,1.95,1.7),(2418.,-126.,12.)))):
    instance("MI_WijkPlein%d"%i,"M_WijkPad",{"Span":span,"Rim":.0,"Moss":.15},{"Map":DEST+"/T_Stad%s_D"%sheet,"Bump":DEST+"/T_Stad%s_N"%sheet},{"Tint":tint,"Heart":heart})
u.log("WIJK_READY")
