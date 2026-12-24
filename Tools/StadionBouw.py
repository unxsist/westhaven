"""What was built at the stadium in round six (Art/Stadion/Bouw, made by Tools/stadion/bouw.py, avond.py and platen.py) in /Game/Stadion: SM_Stadion<Name>, M_Stadion<Name>.
Runs inside the Unreal editor, after PlekArt.py (it wears the paint, steel, gold and cloth of the town and the great buildings, and works with the tools of that script):
  UnrealEditor-Cmd.exe Eiland.uproject -run=pythonscript -script=<...>/Tools/StadionBouw.py -nullrhi -unattended -nop4 -nosplash -stdout
A picture or model comes in again when its file changed, a material when its own piece of this script changed. Log lines: BOUW_..., BOUW_READY; anything wrong says BOUW_FAILED."""
import json
from pathlib import Path

import unreal as u

ROOT_=Path(__file__).resolve().parents[1]
source=(ROOT_/"Tools"/"PlekArt.py").read_text(encoding="utf8")
def swap(old,new):
    global source
    if old not in source: raise RuntimeError("BOUW_FAILED PlekArt.py has changed: no %r"%old)
    source=source.replace(old,new)
source=source[:source.index('\n@material("M_PlekMuur")')]+"\n"
swap('ROOT=Path(__file__).resolve().parents[1]','ROOT=Path(r"%s")'%ROOT_)
swap('ART=ROOT/"Art"/"Plek"','ART=ROOT/"Art"/"Stadion"/"Bouw"')
swap('DEST="/Game/Plek"','DEST="/Game/Stadion"')
swap('/"Plek"\nlib.make','/"Stadion"\nlib.make')
swap('"PlekArt.json"','"StadionBouw.json"')
swap('glob("T_Plek*.*")','glob("T_Stadion*.*")')
swap('PLEK_','BOUW_')
# written down once, so that inspect.getsource finds the pieces: they are the version of a material
kit=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"StadionBouwKit.py"
kit.parent.mkdir(parents=True,exist_ok=True)
if not kit.exists() or kit.read_text(encoding="utf8")!=source: kit.write_text(source,encoding="utf8")
exec(compile(source,str(kit),"exec"),globals())
RUG=DEST+"/Textures/T_StadionRug"
# the pitch of PlekArt.py: the blades close by take their colour from the same place on the map
def cut(text,after,start,end):
    text=text[text.index(after):]; text=text[text.index(start)+len(start):]; return text[:text.index(end)]
whole=(ROOT_/"Tools"/"PlekArt.py").read_text(encoding="utf8")
VELD=cut(whole,'@material("M_PlekVeld")','s=code("""','"""')
FAN=cut(whole,'@material("M_PlekFan"','c=code("""','"""')
if "return c;" not in VELD or "float lane=" not in VELD: raise RuntimeError("BOUW_FAILED the pitch in PlekArt.py has changed")


# --------------------------------------------------------------- materials
SHOWS="""
float beat=.5+.5*sin(T*7.5);
// Feest: gold, white and black arrows that chase each other instead of the pictures
float a=frac((x-T*9.)/2.4+abs(v-.5)*.42);
float3 party=a<.34?float3(1.,.62,.05):a<.66?float3(1.,1.,1.):float3(.012,.012,.016);
party*=.75+.5*beat;"""

@material("M_StadionLed")
def _():
    """The strip of lamps along the pitch and round the ring above the roofs: the pictures of T_StadionLed go round in jerks, like real ones do. After a goal (Feest)
    arrows of light chase each other. Where along the strip: from the place on the map, or from the model itself with Own=1 (the ring)."""
    uv=node("TextureCoordinate"); wp=node("WorldPosition"); n=node("VertexNormalWS")
    q=code("""float x=lerp(dot(WP.xy*.01,float2(N.y,-N.x)),UV.x,Own);
float beat=T/Rest, go=floor(beat)+smoothstep(.0,.30,frac(beat));
return float2((x-go*4.)/16.,UV.y);""",{"WP":wp,"N":n,"UV":uv,"Own":number("Own",0.),"Rest":number("Rest",5.),"T":node("Time")},2)
    d=texture(DEST+"/T_StadionLed",q,"Map",code("return float2(lerp(dot(WP.xy*.01,float2(N.y,-N.x)),UV.x,Own)/16.,UV.y);",{"WP":wp,"N":n,"UV":uv,"Own":number("Own",0.)},2))
    prop(code("""float x=lerp(dot(WP.xy*.01,float2(N.y,-N.x)),UV.x,Own), v=UV.y;"""+SHOWS+"""
float2 g=float2(x*64.,v*68.), f=frac(g)-.5;
float far=saturate(max(fwidth(g.x),fwidth(g.y))*1.6-.2);
float lamp=lerp(smoothstep(.52,.30,length(f))*1.6,1.,far);
return lerp(D,party,Feest)*lamp*lerp(Day,Dark,Night)*(1.-Uit);""",{"WP":wp,"N":n,"UV":uv,"Own":number("Own",0.),"T":node("Time"),"D":(d,"RGB"),"Feest":number("Feest",0.),"Uit":number("Uit",0.),
        "Day":number("Day",2.0),"Dark":number("Dark",2.6),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(code("return float3(.012,.012,.014);",{}),MP.MP_BASE_COLOR); prop(node("Constant",r=.35),MP.MP_ROUGHNESS)


@material("M_StadionKeus")
def _():
    """The pictures by the lever: the evening that is on now (Pick) shines and breathes, the others wait in the dusk."""
    uv=node("TextureCoordinate"); d=texture(DEST+"/T_StadionKeus",uv,"Map")
    prop(code("""float2 c=floor(saturate(UV)*float2(4.,2.)*.9999);
float on=1.-saturate(abs(c.x+c.y*4.-Pick)*4.);
float3 lum=dot(D,float3(.3,.55,.15)).xxx;
return lerp(lerp(lum,D,.62)*.34,D*(1.55+.35*sin(T*4.5)),on)*lerp(1.5,2.2,Night);""",{"UV":uv,"D":(d,"RGB"),"Pick":number("Pick",0.),"T":node("Time"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(code("return D*.05;",{"D":(d,"RGB")}),MP.MP_BASE_COLOR); prop(node("Constant",r=.25),MP.MP_ROUGHNESS)


@material("M_StadionRug")
def _():
    """A name and a number in white on black cloth: the shirts on the hooks. For his own the game puts another picture in (Map)."""
    uv=node("TextureCoordinate"); d=texture(RUG,uv,"Map")
    c=code("""float2 t=frac(UV*float2(480.,560.));
return lerp(float3(.011,.012,.014),float3(.86,.87,.86),smoothstep(.30,.62,D.r))*lerp(.86,1.,step(.5,t.x)*step(.5,t.y));""",{"D":(d,"RGB"),"UV":uv})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.9),MP.MP_ROUGHNESS); prop(code("return C*.10;",{"C":c}),MP.MP_EMISSIVE_COLOR)


@material("M_StadionPlein")
def _():
    """The square round the stadium, laid from the place on the map: stones of 60 by 30 cm, black and white lanes that lean along the stands, and in each of the two
    squares by the gate a football of twelve metres with rays round it. Wet it shines, snow lies on it."""
    p=node("WorldPosition"); up=node("VertexNormalWS")
    broad,fine=texture(NOISE,down(1700.,.7)),texture(NOISE,down(260.,1.7))
    s=code("""
float2 w=WP.xy*.01, q=w-float2(761.,0.);
float px=max(length(fwidth(w))*.8,.003);
#define EDGE(d) saturate((d)/px+.5)
float side=max(abs(q.y)-64.4,0.), front=-79.5-q.x;
// lanes: along the long stands they cross the way, in the front they lean
float lane=front>0.?(w.x+w.y*sign(q.y)*.55)/4.6:(q.x/10.);
float f=abs(frac(lane)-.5), wide=front>0.?4.05:10.;
float dark=EDGE((f-.25)*wide);
// the two footballs
float2 c=float2(669.,sign(q.y)*48.), b=w-c;
float r=length(b), an=atan2(b.y,b.x);
float disc=EDGE(9.2-r);
float ray=EDGE((abs(frac(an/6.28318*20.)-.5)-.25)*r*.314);
float ring=EDGE(9.2-r)*EDGE(r-8.7), inner=EDGE(6.-r);
float star5=0.;
{ float pent=0.; float k=6.28318/5.;
  float h=abs(frac(an/k)-.5)*k; pent=EDGE(1.55-r*cos(h-0.)*1.);           // the corner in the middle
  float seam=0.; for(int i=0;i<5;i++) { float t=(i+.5)*k; float2 e=float2(cos(t),sin(t)); float2 o=b-e*5.0; float ho=abs(frac((atan2(o.y,o.x)-t)/k+.5)-.5)*k; pent=max(pent,EDGE(1.45-length(o)*cos(ho)));
    float2 dd=b-e*clamp(dot(b,e),1.8,3.6); seam=max(seam,EDGE(.09-length(dd))); }
  star5=max(pent,seam); }
float ball=inner*(1.-max(star5,EDGE(r-5.8)));
float tone=lerp(1.-dark,ray,disc); tone=lerp(tone,1.-star5,inner); tone=lerp(tone,0.,EDGE(6.-r)*EDGE(r-5.75)); tone=lerp(tone,1.,ring*0.);
// stones
float row=floor(w.y/.30); float2 st=float2(w.x/.60+.5*frac(row*.5)*2.*.5,w.y/.30), fs=frac(st);
float joint=1.-EDGE(min(fs.x,1.-fs.x)*.60-.006)*EDGE(min(fs.y,1.-fs.y)*.30-.006); joint*=saturate(1.4-px*28.);
float own=frac(sin(dot(floor(st),float2(12.9898,78.233)))*43758.5453);
float3 col=lerp(float3(.040,.042,.047),float3(.56,.555,.535),tone)*lerp(.80,1.16,own)*lerp(.82,1.15,Broad.r)*lerp(.9,1.1,Fine.g);
col*=1.-.42*joint;
float cap=saturate(Snow*1.3-.12+(Fine.g-.5)*.35)*smoothstep(.6,.9,N.z), wet=Wet*(1.-cap);
Rough=lerp(lerp(lerp(.62,.80,joint)*lerp(.9,1.08,own),.16,wet*(.55+.45*Broad.r)),.6,cap);
return lerp(col*lerp(1.,.55,wet),float3(.86,.9,.97),cap);""",{"WP":p,"N":up,"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)


@material("M_StadionStraal",nanite=False,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=False)
def _():
    """A beam of light into the evening sky: bright at the foot, gone at the top, soft at its edge. The game gives colour and Power.
    The cone is one metre high in itself, so its own height says how far the light is (the position of an object is the middle of its bounds, not its foot: both ends kept a third of the light)."""
    prop(code("""float h=saturate(P.z*.01/.96), e=saturate(abs(dot(normalize(N),V)));
return Tint*pow(e,2.6)*pow(1.-h,1.7)*Power*Night;""",{"P":node("LocalPosition"),"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"Tint":colour("Tint",1.,.96,.86),"Power":number("Power",.10),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_StadionIjs")
def _():
    """The ice of the Christmas weeks over the pitch: blue-white, with the lines of a rink, scratches of skates, and the lamps of the stadium in it."""
    p=node("WorldPosition"); broad,fine=texture(NOISE,down(2300.,.7)),texture(NOISE,down(340.,1.7))
    s=code("""
float2 q=WP.xy*.01-float2(761.,0.), a=abs(q); float px=max(length(fwidth(q))*.8,.003);
float scratch=0.;
for(int i=0;i<4;i++) { float t=.7+i*1.31; float2 e=float2(cos(t),sin(t)); float2 c=floor(q/3.1+i*.37); float h=frac(sin(dot(c,float2(41.3+i,289.1)))*45758.5);
  float2 o=(frac(q/3.1+i*.37)-.5)*3.1; float r=.7+h*1.9; float d=abs(length(o-e*r*(h-.3))-r); scratch=max(scratch,saturate(1.-d/(px*1.2+.008))*step(.25,h)*.8); }
scratch*=saturate(1.3-px*24.);
float3 c=lerp(float3(.50,.70,.80),float3(.74,.86,.91),saturate(Broad.r*1.4))*lerp(.94,1.05,Fine.g);
c=lerp(c,float3(.92,.96,.98),scratch*.55);
float red=saturate((.30-abs(q.x))/px+.5), blue=saturate((.30-abs(a.x-17.))/px+.5), ring=saturate((.09-abs(length(q)-6.))/px+.5);
c=lerp(c,float3(.70,.05,.06),red*.8); c=lerp(c,float3(.05,.18,.62),max(blue,ring)*.75);
Rough=lerp(.07,.38,saturate(scratch+Fine.g*.35-.1));
return c;""",{"WP":p,"Broad":(broad,"RGB"),"Fine":(fine,"RGB")},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS); prop(node("Constant",r=.6),MP.MP_SPECULAR)


@material("M_StadionZand")
def _():
    """Earth over the pitch for the big wheels: brown, with heaps and tracks drawn by light and dark."""
    p=node("WorldPosition"); broad,fine=texture(NOISE,down(1300.,.7)),texture(NOISE,down(300.,1.7))
    s=code("""
float2 q=WP.xy*.01-float2(761.,0.); float px=max(length(fwidth(q))*.8,.003);
float r=length(q*float2(.62,1.)), lane=abs(frac(r/3.4+Broad.r*.35)-.5), tread=frac(atan2(q.y,q.x*.62)*r*1.6+step(.5,frac(r/3.4))*.5);
float track=smoothstep(.13,.09,abs(lane-.25))*lerp(1.,step(.45,tread),saturate(1.2-px*7.));
float3 c=lerp(float3(.17,.088,.040),float3(.34,.200,.105),saturate(Fine.g*1.6-.2))*lerp(.75,1.2,Broad.r);
c*=lerp(1.,.62,track);
Rough=lerp(.95,.55,Wet*.6);
return c*lerp(1.,.6,Wet);""",{"WP":p,"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet")},3,{"Rough":1})
    prop((s,"return"),MP.MP_BASE_COLOR); prop((s,"Rough"),MP.MP_ROUGHNESS)


@material("M_StadionFan",max_world_position_offset_displacement=190.)
def _():
    """The supporters of PlekArt.py (M_PlekFan) with more life. The game turns: Joy (jumping), the wave (WaveAt, WaveOn), Him (where he is), and new: Bal (where the ball is, metres
    from the centre spot) with Kijk (how much they follow it) and Druk (how exciting it is there), Klap (all hands on the beat), Zing (arms up, swaying together), Maat (the beats that
    passed), Kaart (the south stand holds up its cards), Licht (little lamps in their hands, in the evening)."""
    vc=node("VertexColor"); uv=node("TextureCoordinate"); wp=node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    him=node("VectorParameter",parameter_name="Him",default_value=u.LinearColor(9999.,9999.,0.,0.)); ball=node("VectorParameter",parameter_name="Bal",default_value=u.LinearColor(0.,0.,0.,0.))
    v=code("""
float part=C.r, rise=C.g, arm=step(.5,C.b);
float2 at=float2(X,Y), R=float2(Cx,Sx), F=float2(Sx,-Cx);
float ang=atan2(at.y,at.x), da=abs(frac((ang-WaveAt)/6.28318+.5)-.5)*6.28318;
float wave=WaveOn*exp(-pow(da/.24,2.));
float near=saturate((Reach-length(at-Him.xy))/(Reach*.47))*step(.18,frac(Seed*7.3));
float own=smoothstep(.72,.97,sin(T*.31+Seed*61.));
float joy=Joy*smoothstep(0.,.22,Joy-.75*frac(Seed*3.7)*(1.-Joy));
float2 to=Bal.xy-at; float away=max(length(to),1.);
float push=Druk*saturate(1.35-away/42.)*step(.25,frac(Seed*13.1));                      // where the ball is they get up
float cards=Kaart*step(41.,Y);
float zing=Zing*step(.22,frac(Seed*5.9))*(1.-cards), klap=Klap*step(.10,frac(Seed*4.3))*(1.-cards);
float e=saturate(max(max(wave,joy),max(near,own*.9*(1.-Klap))));
float stand=max(smoothstep(.12,.6,e),max(max(zing,klap*.95),max(cards,push*(.55+.45*frac(Seed*8.7)))));
float arms=smoothstep(.05,.8,e)*(own*.9>max(wave,max(joy,near))?step(.45,frac(Seed*11.7)):1.);
arms=max(arms,max(zing,cards));
float hop=max(joy,near*.6)*abs(sin(T*(6.4+frac(Seed*5.1)*1.4)+Seed*6.28))*17.*(1.-cards);
float3 o=0.;
o.z+=rise*(stand*30.+hop); o.xy+=F*rise*stand*16.;
float sway=lerp(sin(T*(1.1+frac(Seed*9.)*.7)+Seed*40.)*(1.2+3.*e),sin(Maat*3.14159)*15.,zing*.95);
o.xy+=R*rise*sway*(1.-cards);
o.z+=rise*klap*3.*pow(abs(cos(Maat*3.14159)),6.);
// An arm turns round its shoulder as a real one: out and up (th), forward (ph), inward until the hands meet (ps). The engine turned v into 1-v. The same sums: Tools/stadion/fans.py, houding.
float L=UV.x*100.*Sz, side=1.-UV.y, limb=arm*step(part,.7);
float2 q=WP.xy-(float2(761.,0.)+at)*100.;
float a=limb*(dot(q,R)*side-20.5*Sz), fo=limb*(dot(q,F)-Sz);
float th=arms*(2.45+.35*sin(Seed*30.))+arms*sin(T*(7.+3.*frac(Seed*2.9))+Seed*20.)*.30*(part>.7?.25:1.)*(1.-max(zing,cards));
th=lerp(th,2.72+.10*sin(Maat*3.14159+Seed*2.),max(zing,cards));
float a1=a*cos(th)+L*sin(th), z1=a*sin(th)-L*cos(th), f1=fo+limb*L*.25*sin(min(th,1.57)*2.);
float meet=pow(abs(cos(Maat*3.14159+(frac(Seed*21.)-.5)*.35)),2.2), kl=klap*(1.-arms)*limb, ph=kl*1.12, ps=kl*(.13+.29*meet);
float f2=f1*cos(ph)-z1*sin(ph), z2=f1*sin(ph)+z1*cos(ph);
float a3=a1*cos(ps)-f2*sin(ps), f3=a1*sin(ps)+f2*cos(ps);
o.xy+=arm*(R*side*(a3-a)+F*(f3-fo)); o.z+=arm*(z2+L);
// they look at the ball, with their whole body above the seat
float2 f=to/away; float turn=clamp(atan2(F.x*f.y-F.y*f.x,dot(F,f)),-.85,.85)*Kijk*rise*step(.12,frac(Seed*19.7))*(1.-cards);
float cs=cos(turn),sn=sin(turn);
o.xy+=float2(q.x*cs-q.y*sn,q.x*sn+q.y*cs)-q;
return o;""",{"C":(vc,""),"UV":uv,"WP":wp,"Cx":custom(0,1.),"Sx":custom(1,0.),"Seed":custom(2,.37),"X":custom(3,50.),"Y":custom(4,0.),"Sz":custom(5,1.),"T":node("Time"),
        "Joy":number("Joy",0.),"WaveAt":number("WaveAt",0.),"WaveOn":number("WaveOn",0.),"Him":him,"Bal":ball,"Reach":number("Reach",15.),"Kijk":number("Kijk",0.),"Druk":number("Druk",0.),
        "Klap":number("Klap",0.),"Zing":number("Zing",0.),"Maat":number("Maat",0.),"Kaart":number("Kaart",0.)})
    prop(v,MP.MP_WORLD_POSITION_OFFSET)
    c=code(FAN,{"C":(vc,""),"UV":uv,"Seed":custom(2,.37),"Kleur":number("Kleur",0.)})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.82),MP.MP_ROUGHNESS)
    prop(code("""float hand=step(.5,C.b)*step(C.r,.1)*step(.35,frac(Seed*23.3));
return Col*lerp(.16,.10,Night)+hand*Licht*Night*float3(1.,.93,.80)*(9.+7.*sin(T*(1.+2.*frac(Seed*3.3))+Seed*50.));""",{"Col":c,"C":(vc,""),"Seed":custom(2,.37),"T":node("Time"),"Licht":number("Licht",0.),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)


@material("M_StadionKaart",two_sided=True,max_world_position_offset_displacement=140.)
def _():
    """The cards of the south stand. The upper tier holds up a picture that the game paints (Map: white on black), the lower one stripes that walk along as the cards turn
    round. Up 0..1 lifts them, from the middle outwards; below that they are not there at all."""
    uv=node("TextureCoordinate"); wp=node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    seed,row,along=custom(2,.4),custom(3,12.),custom(4,0.)
    v=code("""
float s=saturate(Up*2.1-abs(Along)/65.*.75-Seed*.3); s=s*s*(3.-2.*s);
float2 R=float2(Cx,Sx), F=float2(Sx,-Cx);
float beat=T*.55-abs(Along)*.012+Row*.02, turn=Row<9.5?abs(cos(smoothstep(.42,.58,frac(beat))*3.14159)):1.;
float x=(UV.x-.5)*62.;
return float3(R*x*(s*turn-1.)+F*s*22.,-UV.y*66.*(1.-s)+s*(152.+3.*sin(T*2.1+Along*.35))+(1.-s)*52.);""",{"UV":uv,"Cx":custom(0,1.),"Sx":custom(1,0.),"Seed":seed,"Row":row,"Along":along,"Up":number("Up",0.),"T":node("Time")})
    prop(v,MP.MP_WORLD_POSITION_OFFSET)
    # Thirteen blocks of 8.68 m, one every ten metres, with stairs between them: the picture runs on from block to block, so that nothing of it falls on the stairs.
    at=code("float x=WP.x*.01-761.54, b=round(x*.1); return float2(.5-(b+(x-b*10.)/8.68)/13.,1.-(Row-10.+UV.y)/10.);",{"WP":wp,"Row":row,"UV":uv},2)
    d=texture(RUG,at,"Map")
    c=code("""float3 dark=float3(.012,.013,.016), light=float3(.88,.88,.86);
float beat=T*.55-abs(Along)*.012+Row*.02, k=step(.5,frac(floor(Along/5.)*.5+.5*floor(beat+.5)+.25));
float edge=step(.03,UV.x)*step(UV.x,.97)*step(.03,UV.y)*step(UV.y,.97);
float up=saturate(D.r*1.02);
float3 pic=lerp(dark,lerp(light,float3(1.,.62,.05),Goud),smoothstep(.35,.6,up));
return lerp(pic,lerp(dark,light,k),step(Row,9.5))*lerp(.7,1.,edge);""",{"D":(d,"RGB"),"Along":along,"Row":row,"UV":uv,"T":node("Time"),"Goud":number("Goud",0.)})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.8),MP.MP_ROUGHNESS); prop(code("return C*.30;",{"C":c}),MP.MP_EMISSIVE_COLOR)


@material("M_StadionSlinger",nanite=False,two_sided=True,max_world_position_offset_displacement=9000.)
def _():
    """Rolls of paper out of the stands: the strip lies along the way of the throw, its tail leaves the hand last, and it curls. Age in seconds since the throw; each has its own
    push (custom 0..2, m/s), number (3) and wait (4). The mesh is a strip of 1 m along x that is laid down here. Close before the eye it is as thin as a thread, or one strip is a
    black board through the whole picture."""
    uv=node("TextureCoordinate"); wp=node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    v=code("""
float s=UV.x, a=Age-Wait, t=max(0.,a-s*1.15), k=1.15;
float e=(1.-exp(-k*t))/k;
float3 p=float3(Vx*e,Vy*e,Vz*e-2.4*max(0.,t-e));
float grow=saturate(t*1.6), an=s*34.+Seed*6.28+a*2.2;
p+=float3(cos(an),sin(an)*.6,sin(an))*.13*grow*(.6+.8*Seed);
float gone=step(0.,a)*saturate((11.-a)*.5);
float3 seen=WP-float3(s*100.,(UV.y-.5)*7.,0.)+p*100.-Eye;
float3 w=normalize(float3(sin(an*.5),cos(an*.5),.35))*(UV.y-.5)*.075*gone*smoothstep(150.,450.,length(seen));
float3 now=(p+w)*100.; float floor_=320.-WP.z; now.z=max(now.z,floor_+Seed*3.);
return now-float3(s*100.,(UV.y-.5)*7.,0.);""",{"UV":uv,"WP":wp,"Eye":node("CameraPositionWS"),"Age":number("Age",99.),"Vx":custom(0,0.),"Vy":custom(1,0.),"Vz":custom(2,0.),"Seed":custom(3,.3),"Wait":custom(4,0.)})
    prop(v,MP.MP_WORLD_POSITION_OFFSET)
    c=code("float k=frac(Seed*7.7); return k<.62?float3(.90,.90,.88):k<.86?float3(.03,.03,.034):float3(.95,.60,.05);",{"Seed":custom(3,.3)})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.85),MP.MP_ROUGHNESS); prop(code("return C*.22;",{"C":c}),MP.MP_EMISSIVE_COLOR)


@material("M_StadionGras",nanite=False,two_sided=True,tangent_space_normal=False,max_world_position_offset_displacement=12.)
def _():
    """Blades on the pitch, close by: the colour of the lanes and lines under them, laid over by the mower, shorter further away, gone where his feet are and where the ball lies."""
    uv=node("TextureCoordinate"); p=node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS); up=node("Constant3Vector",constant=u.LinearColor(0.,0.,1.,0.))
    d=texture("/Game/Generated/Textures/World/grass_flock_a/T_grass_flock_a_D",down(260.,.2))
    e=texture("/Game/Generated/Textures/World/grass_flock_a/T_grass_flock_a_D",down(83.,1.1))
    broad,fine=texture(NOISE,down(1900.,.7)),texture(NOISE,down(520.,1.7))
    s=code(VELD,{"WP":p,"N":up,"D":(d,"RGB"),"E":(e,"RGB"),"Broad":(broad,"RGB"),"Fine":(fine,"RGB"),"Wet":dial("Wet"),"Snow":frost()},3,{"Rough":1})
    c=code("return C*lerp(.62,1.75,UV.x*UV.x)*lerp(.82,1.2,UV.y);",{"C":(s,"return"),"UV":uv})
    prop(c,MP.MP_BASE_COLOR); prop(node("Constant",r=.75),MP.MP_ROUGHNESS)
    prop(code("return C*.26*(1.-Night);",{"C":c,"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    him=node("VectorParameter",parameter_name="Him",default_value=u.LinearColor(9999.,9999.,0.,0.)); ball=node("VectorParameter",parameter_name="Bal",default_value=u.LinearColor(9999.,9999.,0.,0.))
    prop(code("""
float2 q=WP.xy*.01-float2(761.,0.); float h=max(0.,WP.z-316.);
float k=saturate((R-length(WP-Eye)*.01)/(R*.45)); k*=1.-saturate(Snow*2.2);
float2 a=q-Him.xy, b=q-Bal.xy; float la=length(a), lb=length(b);
float press=max(saturate(1.25-la/.22),Bal.z*saturate(1.3-lb/.20));
float lane=smoothstep(-.06,.06,sin(q.x*3.14159/5.25))*2.-1.;
float2 lean=float2(lane*.55+.10*sin(T*1.7+q.x*1.3+q.y*.7),.18*sin(T*1.3+q.y*2.1))*h*.8*UV.x;
lean+=(a/max(la,.05)*saturate(1.-la/.45)+b/max(lb,.05)*Bal.z*saturate(1.-lb/.4))*3.*UV.x;
return float3(lean*k,-h*(1.-k*(1.-.85*press))-1.5*(1.-k));""",{"WP":p,"UV":uv,"Eye":node("CameraPositionWS"),"Him":him,"Bal":ball,"R":number("Reach",9.5),"T":node("Time"),"Snow":frost()}),MP.MP_WORLD_POSITION_OFFSET)
    # They stand up, but they are lit like the pitch under them.
    prop(up,MP.MP_NORMAL)


def view():
    """From the glass to the eye, along the picture and out of the wall."""
    t=node("Transform",transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,transform_type=u.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    link(node("CameraVectorWS"),t,"")
    return t


@material("M_StadionKamer")
def _():
    """What lies behind the glass of the stadium: ten rooms of its own (Tools/stadion/kamers.py), with a depth that is right from every side.
    Kind 0, the front on the square: which room lies where follows from the place, two windows look into one room, the stairs are behind the doors.
    Kind 1, the back of the stands: every window half a room. Kind 2, the towers in the corners: mostly the stairs."""
    uv,v=node("TextureCoordinate"),view(); vc=node("VertexColor")
    q=code("""
// which piece of the stand: the same number over the whole window
float2 at=WP.xy*.01-float2(761.,0.);
float piece=Kind>1.5?step(0.,at.x)+2.*step(0.,at.y):abs(N.y)>.5?floor((at.x+5.)/10.)+40.*step(0.,at.y):at.x>0.?90.+floor((at.y+44.)/11.):110.+sign(at.y)*(1.+floor((abs(at.y)-11.)/10.667));
float n=frac(sin(piece*12.9898+(1.-A)*41.3)*43758.5453);
float room=9., flip=0.; float2 S=float2(2.809,3.1), p=float2((UV.x-.5)*2.2,(UV.y-.5)*3.1);
if(Kind<.5) {
  float y=WP.y*.01, z=WP.z*.01-3., side=step(0.,y), s=(y-lerp(-43.6,12.7,side))/2.80909;
  float i=clamp(floor(s),0.,10.), k=z<4.?0.:z<8.3?1.:2., lo=k<.5?.2:k<1.5?4.8:8.7, hi=k<.5?3.3:k<1.5?7.8:12.1, from=i, wide=1., g=0.;
  if(k<.5) {
    if(abs(fmod(i,3.)-1.)<.1) { wide=0.; room=9.; flip=step(5.,i); }
    else if(i<.5) { wide=0.; room=side>.5?8.:6.; }
    else { g=floor((i-2.)/3.+.01); from=2.+3.*g; room=side>.5?(g<.5?1.:g<1.5?0.:2.):(g<.5?0.:g<1.5?5.:1.); flip=side; }
  } else if(i>9.5) { wide=0.; room=k<1.5?7.:6.; flip=side; }
  else { g=floor(i*.5+.01); from=2.*g; room=fmod(1.+g+2.*k+3.*side,6.); flip=fmod(g+k+side,2.); }
  float w=1.+wide; S.x=2.809*w;
  p=float2(((s-from)/w-.5)*S.x,(.5-saturate((z-lo)/(hi-lo)))*3.1);
  n=frac(sin(room*17.3+from*3.1+k*7.7+side*5.3)*4371.7);
} else {
  float r=floor(n*16.); flip=step(.5,frac(n*91.7));
  if(Kind>1.5) { room=frac(n*37.1)<.6?9.:6.+floor(frac(n*13.7)*3.); p.x*=.74; }
  else if(r<12.) { room=floor(r*.5); S.x=5.618; p.x+=(fmod(r,2.)-.5)*2.809; }
  else room=6.+r-12.;
}
float3 r3=float3(-V.xy,max(.06,V.z)); float turn=flip>.5?-1.:1.; p.x*=turn; r3.x*=turn;
float2 e=select(abs(r3.xy)<1e-4,float2(1e-4,1e-4),r3.xy);
float2 t2=(S*.5*sign(e)-p)/e;
float t=min(min(t2.x,t2.y),4.6/r3.z);
float3 h=float3(p+r3.xy*t,r3.z*t);
float2 c=clamp(h.xy*(7./(7.+h.z))/S+.5,.004,.996);
Hash=frac(n*57.31+A*3.7);
return room<5.5?float2(fmod(room,2.)*.5+c.x*.5,floor(room*.5)*.25+c.y*.25):float2((room-6.)*.25+c.x*.25,.75+c.y*.25);""",
        {"V":v,"UV":uv,"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"A":(vc,"A"),"Kind":number("Kind",0.)},2,{"Hash":1})
    d=texture(DEST+"/T_StadionKamer_D",(q,"return"),None,code("return UV*.17;",{"UV":uv},2))
    f=code("return pow(1.-saturate(V.z),4.);",{"V":v},1)
    prop(code("return D*.12+float3(.012,.018,.026);",{"D":(d,"RGB")}),MP.MP_BASE_COLOR)
    # On an evening of football nearly everything is lit.
    prop(code("""float on=step(H,.88);
return D*lerp(.62,lerp(.05,2.1*(.75+.5*H),on),Night)*lerp(float3(1,1,1),float3(1.10,.95,.78),Night)*(1.-.7*F);""",{"D":(d,"RGB"),"F":f,"H":(q,"Hash"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)
    prop(node("Constant",r=.04),MP.MP_ROUGHNESS); prop(node("Constant",r=.95),MP.MP_SPECULAR)


for name in BOOK: make(name)


def instance(name,parent,**scalars):
    path=DEST+"/"+name
    mark=digest(parent,sorted(scalars.items()))
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    if marks.get(name)==mark: return item
    ed.set_material_instance_parent(item,lib.load_asset(DEST+"/"+parent))
    for k,v in scalars.items(): ed.set_material_instance_scalar_parameter_value(item,k,float(v))
    ed.update_material_instance(item); lib.save_loaded_asset(item,False); keep(name,mark)
    return item


# what the parts wear: the town's, the great buildings', and our own
PLEK="/Game/Plek"
WEAR={slot:STAD+"/MI_Stad_"+slot for slot in ("paint","glowpaint","gloss","rubber","stone","fabric","wood","steel","turf","bark","concrete","teak","darkglass","rock","mosaic","glow","lamp","bord","muurplaat")}
WEAR.update(fan=DEST+"/M_StadionFan",kamer=DEST+"/MI_StadionKamerVak",goud=PLEK+"/M_PlekGoud",doek=PLEK+"/M_PlekDoek",banier=PLEK+"/MI_Plek_banier",staal=PLEK+"/MI_Plek_staal",roest=PLEK+"/M_PlekStaal",vlam=PLEK+"/M_PlekVlam",
            led=DEST+"/M_StadionLed",keus=DEST+"/M_StadionKeus",rug=DEST+"/M_StadionRug",hem=DEST+"/M_StadionRug",straal=DEST+"/M_StadionStraal",ijs=DEST+"/M_StadionIjs",kaart=DEST+"/M_StadionKaart",slinger=DEST+"/M_StadionSlinger",gras=DEST+"/M_StadionGras",zand=DEST+"/M_StadionZand")
for name_,kind_ in (("Voor",0.),("Vak",1.),("Hoek",2.)): instance("MI_StadionKamer"+name_,"M_StadionKamer",Kind=kind_)
instance("MI_StadionRing","M_StadionLed",Own=1.,Rest=7.,Day=1.7,Dark=2.2)
SHEETS=("straal","kaart","slinger","gras")
OWN_={"Halo":{"led":DEST+"/MI_StadionRing"}}


# ------------------------------------------------------------------ models
def import_mesh(file,scale,where=None):
    opts=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,automated_import_should_detect_type=False,
                    mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(k,v)
    data=opts.get_editor_property("static_mesh_import_data")
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,import_uniform_scale=scale,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                    vertex_color_import_option=u.VertexColorImportOption.REPLACE).items(): data.set_editor_property(k,v)
    return bring(file,opts,where or DEST)
def bring(file,options,where):
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=where,automated=True,replace_existing=True,save=False,options=options).items(): task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    paths=task.get_editor_property("imported_object_paths")
    if not paths: raise RuntimeError("BOUW_FAILED import "+str(file))
    return lib.load_asset(paths[0])
def off(model,want):
    b=model.get_bounding_box()
    return max(abs(g-100.*w) for g,w in zip((b.min.x,b.min.y,b.min.z,b.max.x,b.max.y,b.max.z),want))


stats=json.loads((ART/"stats.json").read_text(encoding="utf8"))
count=0
ELDERS=("VlagMast","Kassa")                                # better ones of the great buildings, in their own place: what the game knows of them (walls, cuts) stays true
for name,plan in sorted(stats.items()):
    where,mesh=(PLEK,"SM_Plek"+name) if name in ELDERS else (DEST,"SM_Stadion"+name)
    path=where+"/"+mesh
    file=ART/(mesh+".fbx")
    if not file.exists():
        problems.append("%s is missing"%file); continue
    wear=dict(WEAR,**OWN_.get(name,{}))
    mark=digest(plan["digest"],sorted((s,wear.get(s,"")) for s in plan["slots"]),"2")
    if marks.get(mesh)==mark and lib.does_asset_exist(path):
        count+=1; continue
    if lib.does_asset_exist(path) and not lib.delete_asset(path):
        problems.append("%s: the old mesh could not be removed"%mesh); continue
    want=plan["box"]
    model=import_mesh(file,1.,where)
    if off(model,want)>2.:
        b=model.get_bounding_box()
        span,real=max(b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z),max(want[i+3]-want[i] for i in range(3))*100.
        model=import_mesh(file,real/span,where)
    miss=off(model,want)
    if miss>2.: problems.append("%s lies %.0f cm from where the plan wants it"%(mesh,miss))
    entries=model.get_editor_property("static_materials")
    n=model.get_editor_property("nanite_settings")
    n.set_editor_property("enabled",not any(s in SHEETS for s in plan["slots"]))
    model.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    worn=u.Array(u.StaticMaterial)
    for e in entries:
        slot=str(e.material_slot_name); it=lib.load_asset(wear[slot]) if slot in wear else None
        if not it: problems.append("%s has an unknown slot %s"%(mesh,slot))
        else: e.set_editor_property("material_interface",it)
        worn.append(e)
    model.set_editor_property("static_materials",worn,u.PropertyAccessChangeNotifyMode.ALWAYS)
    lib.save_loaded_asset(model,False)
    keep(mesh,mark)
    count+=1
    u.log("BOUW_MESH %s %d slots, %d tris, off by %.1f cm"%(mesh,len(entries),model.get_num_triangles(0),miss))
for problem in problems: u.log_error("BOUW_FAILED "+problem)
if problems: raise RuntimeError("BOUW_FAILED %d problems"%len(problems))
u.log("BOUW_READY %d"%count)
