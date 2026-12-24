"""Materials of the south. Run by Land.py with all its helpers in scope, after its own suits and before the models are brought in.
M_Strata: big rock without a picture of its own (towers, arches, karst, basalt): the ground pictures from the sides and from above, in the same bands as the canyon walls.
M_Spring: standing water with a colour: hot springs, dark pools between the mangroves, the water hole, the salt lake.
suits-zuid.json beside the models holds every suit with its own numbers. For both halves: what is in the table `parent` there may be any material of Land.py too."""
import json as _json

# ------------------------------------------------------------------ rock in layers
@recipe("M_Strata",where=DEST,uses=GROWS,helpers=(FROST,),tangent_space_normal=False)
def strata():
    c=code(FROST+"""
float3 M=WP*.01, n=normalize(N); float dist=length(Cam-WP)*.01;
float4 a1=Noise.Sample(NoiseSampler,M.xy/29.), a2=Noise.Sample(NoiseSampler,float2(M.y,-M.x)/171.+.37), a3=Noise.Sample(NoiseSampler,M.xy/1130.+.11);
// Basalt breaks in flat faces. The normal of the model is rounded over their edges, so on a short side the picture was drawn out into stripes: there the face itself counts, as it lies on the screen.
float3 fx=ddx(RP), fy=ddy(RP), face=cross(fy,fx); float fl=length(face); if(Flat>.5 && fl>1e-10) { face/=fl; n=normalize(lerp(n,dot(face,RP)>0.?-face:face,.85)); }
float2 an=abs(n.xy); bool alongY=an.x+(a1.g-.5)*.18*(1.-Flat)>an.y;
float2 q=alongY?float2(M.y,-M.z):float2(M.x,-M.z); float4 a4=Noise.Sample(NoiseSampler,q/float2(17.,41.)), a5=Noise.Sample(NoiseSampler,q/3.1);
float3 Eu=alongY?float3(0,1,0):float3(1,0,0), Ev=float3(0,0,-1);
// The wall near by, the same wall much larger for from afar, and what lies on top.
float4 wa=TA.Sample(TASampler,float3(q/Tile,Layer)), wb=TB.Sample(TBSampler,float3(q/Tile,Layer)), fa=TA.Sample(TASampler,float3(q/(Tile*4.3)+.31,Layer)), fb=TB.Sample(TBSampler,float3(q/(Tile*4.3)+.31,Layer));
float away=smoothstep(18.,120.,dist); float3 mean=float3(.30,.30,.30);
float3 c=lerp(wa.rgb*lerp(1.,dot(fa.rgb,mean)*3.2,.45),fa.rgb,away); float2 t=lerp((wb.rg*2.-1.)+(fb.rg*2.-1.)*.55,(fb.rg*2.-1.)*1.2,away); float h=lerp(wa.a,fa.a,away), hol=lerp(wb.a,fb.a,away), ro=wb.b;
float3 P=(t.x*Eu+t.y*Ev)*Deep;
float g=dot(c,float3(.3,.59,.11)); c=lerp(g.xxx,c,Own)*Tint;
// Beds of rust, ochre and cream: the same ones that run through the canyon, and thinner ones between them.
float layer=M.z/6.1+a1.r*.7+a3.r*2.2; float2 band=frac(sin(float2(floor(layer),floor(layer)+1.)*12.9898)*43758.5453); float tone=lerp(band.x,band.y,smoothstep(.72,1.,frac(layer)));
float thin=M.z/Fine+a1.r*.5+a4.r*.35; float2 band2=frac(sin(float2(floor(thin),floor(thin)+1.)*78.233)*43758.5453); float tone2=lerp(band2.x,band2.y,smoothstep(.62,1.,frac(thin)));
tone=saturate(lerp(tone,tone2,.42)); float3 rust=tone<.5?lerp(Low,Mid,tone*2.):lerp(Mid,Top,tone*2.-1.); c*=lerp(1.,rust,Bands);
// Dark varnish where water ran down, pale salt under the ledges.
float run=smoothstep(.52,.80,Noise.Sample(NoiseSampler,float2(q.x,q.y*.07)/9.3).g+(a5.r-.5)*.18)*saturate(1.2-abs(n.z)*2.2); c*=lerp(1.,float3(.50,.44,.44),run*Varnish);
c*=lerp(1.,1.35,smoothstep(-.25,-.7,n.z)*.6);
// On what lies level there is sand or grit; in the damp there is moss, and it hangs over the edge.
float lie=smoothstep(.62,.86,n.z+(a5.g-.5)*.35-(h-.5)*.25)*Cover;
[branch] if(lie>.01) { float4 sa=TA.Sample(TASampler,float3(M.xy/3.1,Dust)), sb=TB.Sample(TBSampler,float3(M.xy/3.1,Dust)); c=lerp(c,sa.rgb*DustTint,lie); P=lerp(P,float3(sb.rg*2.-1.,0.),lie); ro=lerp(ro,sb.b,lie); }
float moss=smoothstep(.42,.70,(n.z*.55+.30)+(a5.r-.5)*.8+(a4.g-.5)*.9+(1.-Data.x)*.25+Moss*.55-.55)*saturate(Moss*3.);
[branch] if(moss>.01) { float2 on=n.z>.6?M.xy:q; float4 ga=TA.Sample(TASampler,float3(on/1.9,3)); float3 turf=ga.rgb*lerp(float3(1.25,1.25,.6),float3(.8,1.1,.7),a2.r)*1.25;
    // Under water no turf grows but a living skin: rose and mauve chalk weed, olive and ochre between it, in patches with a pale rim.
    [branch] if(Crust>.01) { float4 s1=Noise.Sample(NoiseSampler,on/.83+a2.b), s2=Noise.Sample(NoiseSampler,float2(on.y,-on.x)/.19); float pick=s1.g*.65+a5.b*.45, rim=smoothstep(.05,.0,abs(pick-.55));
        float3 live=lerp(lerp(float3(.52,.17,.25),float3(.33,.18,.43),smoothstep(.40,.60,a4.r)),lerp(float3(.27,.25,.07),float3(.58,.42,.20),smoothstep(.40,.62,s1.r)),smoothstep(.51,.59,pick));
        turf=lerp(turf,(live*(.55+.9*s2.r)+rim*.12)*1.15,Crust); }
    c=lerp(c,turf,moss); ro=lerp(ro,.95,moss); }
c*=lerp(.78,1.18,a2.r*.6+a4.b*.4); c*=lerp(.34,1.,Data.x)*lerp(.62,1.,hol);
// The line of the tide, for what stands in the sea.
float tide=saturate(1.-(M.z-.9-(a5.r-.5)*.8)/.9)*Sea; c*=lerp(1.,float3(.34,.36,.33),tide);
float cap=saturate(frost*1.3-.1)*smoothstep(.30,.62,n.z+(a5.r-.5)*.35); c=lerp(c,float3(.80,.85,.93),cap);
float soak=saturate(max(Wet,Soak))*(1.-cap); c*=lerp(1.,.58,soak);
Rgh=lerp(lerp(.70,.97,ro),.26,max(soak*.7,tide*.8));
Out=normalize(n+P*lerp(1.,.55,moss)); Occ=lerp(.35,1.,Data.x)*lerp(.6,1.,hol);
return lerp(min(c,.80),dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"TA":sheet(LAYERS_A),"TB":sheet(LAYERS_B),"Noise":sheet(NOISE),"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"Cam":node("CameraPositionWS"),"Data":node("TextureCoordinate",coordinate_index=2),"RP":node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE),"Flat":number("Flat",0.),
        "Layer":number("Layer",27.),"Tile":number("Tile",8.5),"Fine":number("Fine",1.35),"Bands":number("Bands",1.),"Own":number("Own",1.),"Tint":colour("Tint",1,1,1),"Low":colour("Low",.80,.58,.50),"Mid":colour("Mid",1.05,.92,.80),"Top":colour("Top",1.42,1.32,1.16),
        "Varnish":number("Varnish",.7),"Cover":number("Cover",.8),"Dust":number("Dust",13.),"DustTint":colour("DustTint",1,1,1),"Moss":number("Moss",0.),"Soak":number("Soak",0.),"Sea":number("Sea",0.),"Crust":number("Crust",0.),"Deep":number("Deep",1.25),
        "Snow":dial("Snow"),"Wet":dial("Wet"),"Night":dial("Night")},3,{"Rgh":1,"Occ":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Rgh"),MP.MP_ROUGHNESS); prop(number("Specular",.30),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL); prop((c,"Occ"),MP.MP_AMBIENT_OCCLUSION)

# ------------------------------------------------------------------ standing water with a colour
# A flat disc (first UV -1..1 from the middle; beyond 1 is the bank). Bed: which ground picture shows through; Clear: how deep one looks.
@recipe("M_Spring",where=DEST,uses=GROWS,tangent_space_normal=False,blend_mode=u.BlendMode.BLEND_MASKED)
def spring():
    c=code("""
float t=View.GameTime; float2 p=WP.xy/100.;
float a=Noise.SampleLevel(NoiseSampler,p/Wide,Wide>20.?3:4).r, b=Noise.SampleLevel(NoiseSampler,p/2.3,3).g, f=Noise.Sample(NoiseSampler,p/.37).r, k=Noise.Sample(NoiseSampler,p/(Wide*.4)+.3).g;
float r=length(UV)+(a-.5)*Ragged+(b-.5)*.03; float water=smoothstep(1.004,.990,r);
float2 off=p-Him.xy; float d=length(off); float close=exp(-d*.42)*step(abs(WP.z/100.-Him.z),2.2); float ring=cos(d*7.-t*10.)*close;
float2 e=float2(.02,0.), q1=p/4.1+float2(t*.016,t*.010), q2=p/1.7-float2(t*.021,-t*.013);
float n1=Noise.Sample(NoiseSampler,q1).g, n2=Noise.Sample(NoiseSampler,q2).r;
float2 g=(float2(Noise.Sample(NoiseSampler,q1+e.xy).g-n1,Noise.Sample(NoiseSampler,q1+e.yx).g-n1)*.55+float2(Noise.Sample(NoiseSampler,q2+e.xy).r-n2,Noise.Sample(NoiseSampler,q2+e.yx).r-n2)*.30)*Ripple;
float2 e2=float2(.014,0.), c1=p/3.7, c2=float2(p.x*.78-p.y*.63,p.x*.63+p.y*.78)/2.3; float2 clod=(float2(Noise.Sample(NoiseSampler,c1+e2.xy).g-Noise.Sample(NoiseSampler,c1-e2.xy).g,Noise.Sample(NoiseSampler,c1+e2.yx).g-Noise.Sample(NoiseSampler,c1-e2.yx).g)*2.+float2(Noise.Sample(NoiseSampler,c2+e2.xy).r-Noise.Sample(NoiseSampler,c2-e2.xy).r,Noise.Sample(NoiseSampler,c2+e2.yx).r-Noise.Sample(NoiseSampler,c2-e2.yx).r)*1.3)*smoothstep(1.,1.09,r);      // smooth where it is wet, and no tile of less than a metre: that made a chain mail of blue sky round every pool
// Bubbles that rise: rings of their own, now here now there.
float2 cell=floor(p/1.7), at=(cell+.2+.6*frac(sin(float2(dot(cell,float2(127.1,311.7)),dot(cell,float2(269.5,183.3))))*43758.5))*1.7; float when=frac(t*.31+frac(sin(dot(cell,float2(41.3,289.1)))*2741.7)); float bd=length(p-at); float bub=sin(saturate(1.-abs(bd-when*.8)/.09)*3.14)*(1.-when)*Boil;
float2 bump=lerp(clod,-g+(d>.05?off/d:0.)*ring*.16+(bd>.02?(p-at)/bd:0.)*bub*.35,water); Out=normalize(float3(bump,1.)); float grain=frac(52.9829189*frac(dot(Parameters.SvPosition.xy+5.588238*View.StateFrameIndexMod8,float2(.06711056,.00583715)))); Alpha=saturate(smoothstep(1.13,1.04,r+(b-.5)*.10)-grain*.98+.32); Rough=lerp(lerp(.30,.74,smoothstep(1.,1.09,r)),Mirror,water);
float3 V=normalize(Cam-WP); float s=r+(k-.5)*.10*Ragged*6.; float deep=smoothstep(1.,1.-Shelf,s);
float2 low=p-V.xy/max(.35,V.z)*lerp(.05,.9,deep)*Clear+bump*.8; float3 bed=TA.Sample(TASampler,float3(low/3.1,Bed)).rgb*BedTint;
float3 paint=lerp(Edge,Rim,smoothstep(1.,1.-Shelf*.55,s)); paint=lerp(paint,Deep,smoothstep(1.-Shelf*.40,1.-Shelf,s));
float3 c=lerp(bed*lerp(1.,paint*2.2,.7),paint,saturate(deep*.75+Murk)); c=lerp(c,c*(.75+.5*k),.6);
float3 bank=TA.Sample(TASampler,float3(p/2.4,Shore)).rgb*lerp(1.,Edge*2.6,smoothstep(1.12,1.,r)*Stain)*lerp(.42,1.,smoothstep(1.,1.10,r)); c=lerp(bank,c,water);
Glow=Deep*water*deep*Shine; Metal_=Metal*water;      // the salt lake is a mirror, also from above
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"TA":sheet(LAYERS_A),"Noise":sheet(NOISE),"Him":spot("Him"),"Night":dial("Night"),
        "Deep":colour("Deep",.01,.10,.22),"Rim":colour("Rim",.03,.42,.36),"Edge":colour("Edge",.75,.30,.04),"BedTint":colour("BedTint",.7,.7,.6),"Bed":number("Bed",7.),"Shore":number("Shore",4.),"Clear":number("Clear",.6),"Shelf":number("Shelf",.45),"Murk":number("Murk",.2),"Ragged":number("Ragged",.13),"Wide":number("Wide",9.7),"Ripple":number("Ripple",1.),"Mirror":number("Mirror",.045),"Boil":number("Boil",0.),"Stain":number("Stain",0.),"Shine":number("Shine",0.),"Metal":number("Metal",0.)},3,{"Alpha":1,"Rough":1,"Metal_":1,"Out":3,"Glow":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop((c,"Rough"),MP.MP_ROUGHNESS); prop(number("Specular",.6),MP.MP_SPECULAR); prop((c,"Metal_"),MP.MP_METALLIC); prop((c,"Out"),MP.MP_NORMAL); prop(code("return G*(.15+Night);",{"G":(c,"Glow"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)

# ------------------------------------------------------------------ cracks that glow in black lava
# Ribbons that lie on the ground: first UV metres along, -1..1 across; vertex colour red: how hot.
@recipe("M_Gloed",where=DEST,uses=GROWS,blend_mode=u.BlendMode.BLEND_MASKED,two_sided=True)
def gloed():
    c=code("""
float t=View.GameTime; float2 p=WP.xy/100.; float a=Noise.Sample(NoiseSampler,p/.55).r, b=Noise.Sample(NoiseSampler,p/2.7).g;
float w=abs(UV.y)+(a-.5)*.75; Alpha=saturate((1.-w)*7.); float core=smoothstep(.80,.05,w);
float wave=.62+.38*sin(t*.55+p.x*.21+p.y*.17+b*7.); float hot=Heat*core*wave;
Glow=lerp(float3(1.,.045,.003),float3(1.,.24,.018),hot)*hot*lerp(Day,Dark,Night);
return lerp(float3(.020,.018,.018),float3(.22,.05,.01),core);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Noise":sheet(NOISE),"Heat":(node("VertexColor"),"R"),"Night":dial("Night"),"Day":number("Day",1.7),"Dark":number("Dark",2.9)},3,{"Glow":3,"Alpha":1})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Glow"),MP.MP_EMISSIVE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop(number("Rough",.85),MP.MP_ROUGHNESS)

# ------------------------------------------------------------------ the wet road that is not there
# A mirror on the asphalt, seen only from more than sixty metres and from low down, by day, when it is dry and there is no snow. Dots that change every frame make its edge soft.
@recipe("M_Luchtspiegel",where=DEST,uses=GROWS,blend_mode=u.BlendMode.BLEND_MASKED,tangent_space_normal=False)
def luchtspiegel():
    c=code("""
float t=View.GameTime; float2 p=WP.xy/100.; float3 E=(Cam-WP)/100.; float d=length(E), low=E.z/max(d,1.);
float a=Noise.Sample(NoiseSampler,p/7.3+float2(0.,t*.05)).r, b=Noise.Sample(NoiseSampler,p/2.1+float2(t*.11,-t*.07)).g, w=Noise.Sample(NoiseSampler,p/31.+t*.006).r;
float see=smoothstep(58.,120.,d+(a-.5)*26.)*smoothstep(.13,.05,low)*smoothstep(1.05,.70,abs(UV.y)+(b-.5)*.35)*smoothstep(.05,.55,Much-.25+(a-.5)*.5+(w-.5)*.4);
see*=(1.-Night)*saturate(1.-Wet*5.)*saturate(1.-Snow*4.);
float grain=frac(52.9829189*frac(dot(Parameters.SvPosition.xy+5.588238*View.StateFrameIndexMod8,float2(.06711056,.00583715))));
Alpha=saturate(see)*.92+(grain-.5)*.62-.0; Alpha=see<.02?0.:Alpha;
Out=normalize(float3((a-.5)*.016,(b-.5)*.022,1.));
return float3(.93,.95,.97);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"Noise":sheet(NOISE),"Much":(node("VertexColor"),"R"),"Night":dial("Night"),"Wet":dial("Wet"),"Snow":dial("Snow")},3,{"Alpha":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop(number("Rough",.03),MP.MP_ROUGHNESS); prop(number("Metal",1.),MP.MP_METALLIC); prop((c,"Out"),MP.MP_NORMAL)

# ------------------------------------------------------------------ the beam in the hall of light
# An open tube along its own way to the sun (Axis): bright where one looks through the thick of it, nothing at its rim, dust drifting in it. First UV: round, and 0 above to 1 below.
@recipe("M_Bundel",where=DEST,two_sided=False,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def bundel():
    prop(code("""
float t=View.GameTime; float3 A=normalize(Axis), V=normalize(Cam-WP), side=normalize(V-dot(V,A)*A+1e-4), n=normalize(N-dot(N,A)*A+1e-4); float thick=pow(saturate(abs(dot(n,side))),3.);
float3 p=WP/100.; float along=dot(p,A);
// Long streaks from top to bottom and nothing across them: noise that changes round the beam and hardly along it.
float ray=.72+.56*Noise.Sample(NoiseSampler,n.xy*.21+float2(along*.0035+t*.004,Axis.x)).r; float dust=.88+.24*Noise.Sample(NoiseSampler,n.xy*.09+float2(along*.031-t*.011,.4)).g;
float touch=smoothstep(0.,160.,Behind-Deep_), open=lerp(1.,.22,smoothstep(9000.,40000.,Behind));
float ends=smoothstep(0.,Top,UV.y)*lerp(1.,.55,UV.y); float away=length(Cam-WP), near=smoothstep(150.,900.,away)*(1.-smoothstep(Far*.7,Far,away));
return float3(1.,.93,.78)*thick*ray*dust*touch*open*ends*near*Strength*Sun*(1.-Night)*(1.-Wet*.8);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"Cam":node("CameraPositionWS"),"Noise":sheet(NOISE),"Axis":colour("Axis",0,0,1),"Strength":number("Strength",.55),"Sun":number("Sun",1.),"Top":number("Top",.10),"Far":number("Far",1.e7),"Behind":node("SceneDepth"),"Deep_":node("PixelDepth"),"Night":dial("Night"),"Wet":dial("Wet")}),MP.MP_EMISSIVE_COLOR)

# ------------------------------------------------------------------ loose sand on the dunes
# First UV: how much sand lies there, metres. Ripples across the wind (Wind: its way), small ones near by and long ones from afar; where he went there is a furrow.
@recipe("M_Duin",where=DEST,uses=GROWS,blend_mode=u.BlendMode.BLEND_MASKED,tangent_space_normal=False,helpers=(TRACK,))
def duin():
    c=code(TRACK+"""
float t=View.GameTime; float2 p=WP.xy*.01; float dist=length(Cam-WP)*.01; float3 n=normalize(N); float2 w=normalize(float2(cos(Wind),sin(Wind))), v=float2(-w.y,w.x);
float a=Noise.Sample(NoiseSampler,p/6.7).r, b=Noise.Sample(NoiseSampler,p/1.9).g, f=Noise.Sample(NoiseSampler,p/.41).r, big=Noise.SampleLevel(NoiseSampler,p/83.,5).g;
float grain=frac(52.9829189*frac(dot(Parameters.SvPosition.xy+5.588238*View.StateFrameIndexMod8,float2(.06711056,.00583715))));
// Sand runs out: over some fourteen metres it gets thinner (second coordinate: 1 on the dune, 0 where the last grain lies), in streaks along the wind, grain by grain between the stones; dots that change every frame make that soft.
float sv=dot(p,v)+(Noise.SampleLevel(NoiseSampler,p/47.,5).r-.5)*16.; float streak=.5+((Noise.SampleLevel(NoiseSampler,float2(dot(p,w)/43.,sv/14.3),2).r-.5)*.6+(Noise.SampleLevel(NoiseSampler,float2(dot(p,w)/29.+.37,sv/6.1),3).g-.5)*.45)*1.3, patchy=Noise.SampleLevel(NoiseSampler,p/8.7,3).g; float cover=smoothstep(.08,.86,UV.y+saturate(UV.x)*.6+(streak-.5)*1.15*(1.-saturate(UV.x*2.))+(patchy-.5)*.7*(1.-saturate(UV.x*2.))); cover*=saturate(UV.y*6.);
Alpha=cover-grain*.98+.32;
// The lee side is smooth: there the sand runs down in tongues. Elsewhere ripples.
float down=dot(n.xy,w); float lee=smoothstep(.30,.44,down); float lay=saturate(1.-lee)*lerp(.45,1.,saturate(UV.x*1.4));
float pu=dot(p,w), pv=dot(p,v), al=pu+.17*sin(pv*1.1+2.1*sin(pu*.37)+pu*.23)+.055*sin(pv*2.9+pu*1.3+1.7*sin(pv*.41))+(Noise.SampleLevel(NoiseSampler,p/7.9,6).r-.5)*.30+(Noise.SampleLevel(NoiseSampler,p/2.3,5).g-.5)*.035, r1=al*6.2832/.17,      // a slow bend only: with the fine grain of the noise in it the small ripples curled into black squiggles
 r2=al*6.2832/1.35, r3=(dot(p,w)+(Noise.SampleLevel(NoiseSampler,p/61.,5).r-.5)*22.+(Noise.SampleLevel(NoiseSampler,p/17.,5).g-.5)*3.)*6.2832/4.1; float n1=smoothstep(26.,7.,dist), n2=smoothstep(150.,40.,dist), n3=smoothstep(620.,160.,dist);
float s1=cos(r1+.55*sin(r1)), s2=cos(r2+.6*sin(r2)), s3=cos(r3+.7*sin(r3)); float tongue=Noise.Sample(NoiseSampler,float2(dot(p,v)/1.4,dot(p,w)/11.)).r-.5;
float2 bump=-w*(s1*.115*n1+s2*.055*n2+s3*.085*n3)*lay+v*tongue*.30*lee+(f-.5)*.05*n1;
// His furrow: pressed down, darker and rough at its edges.
float2 tr=track.rg*2.-1.; float went=saturate(max(track.b,track.a)); bump+=(b-.5)*went*.7; bump*=lerp(1.,.6,went);
Out=normalize(n+float3(bump,0.));
float crest=smoothstep(.12,.02,abs(down-.06))*smoothstep(2.,7.,UV.x); float fine=Noise.Sample(NoiseSampler,float2(dot(p,w)/3.1-t*.9+(a-.5)*.45,dot(p,v)/.7+(patchy-.5)*1.6)).r*.55+Noise.Sample(NoiseSampler,float2(dot(p,w)/1.05-t*2.1,dot(p,v)/.19)).g*.45; float blows=smoothstep(.50,.92,fine)*saturate(.15+1.3*patchy)*lay*(.35+.65*crest)*(1.-saturate(Wet*3.))*n2;      // a thin veil of grains in threads, never a patch with an edge

float3 c=lerp(Low,High_,saturate(.56+.35*(big-.5)+.07*(a-.5)+.14*s1*n1*lay+.10*s2*n2*lay+.09*s3*n3*lay)); c=lerp(c,High_*1.14,blows*.30); c*=lerp(1.,.80,went*.7); c*=lerp(.94,1.06,f);
c*=lerp(1.,.55,saturate(Wet)); Rgh=lerp(.94,.6,saturate(Wet));
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"N":node("VertexNormalWS"),"Cam":node("CameraPositionWS"),"Noise":sheet(NOISE),"Trail":sheet(TRAIL,"Trail"),"Him":(spot("Him"),""),"Wind":number("Wind",.43),"Low":colour("Low",.43,.155,.062),"High_":colour("High",.72,.335,.160),"Wet":dial("Wet"),"Night":dial("Night")},3,{"Alpha":1,"Rgh":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop((c,"Rgh"),MP.MP_ROUGHNESS); prop(number("Specular",.22),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL)

# Coral: from afar a colour, from close by thousands of small animals. Every polyp is a cup with a pale rim, as large as a fingertip; on the old heads they are large enough to count.
@recipe("M_Koraal",where=DEST,uses=GROWS,two_sided=True,tangent_space_normal=False,shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
def koraal():
    paint=node("TextureSampleParameter2D",parameter_name="Paints",texture=PAINTS); paint.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_CLAMP_WORLD_GROUP_SETTINGS)
    link(node("TextureCoordinate",coordinate_index=0),paint,"UVs")
    at=dict(L=node("LocalPosition"),WP=node("WorldPosition"),Cam=node("CameraPositionWS"),R=node("PerInstanceRandom"),Polyp=number("Polyp",1.15))
    S,E=u.MaterialVectorCoordTransformSource,u.MaterialVectorCoordTransform; pick=lambda e,*n: next(getattr(e,k) for k in n if hasattr(e,k))      # the engine calls the space of one instance by either name
    own=node("Transform",transform_source_type=S.TRANSFORMSOURCE_WORLD,transform_type=pick(E,"TRANSFORM_INSTANCE","TRANSFORM_PARTICLE_WORLD")); link(node("VertexNormalWS"),own,""); at["Local"]=(own,"")
    cup=code("""
float near=smoothstep(15.,5.,length(Cam-WP)*.01); Ring=0.; Hole=0.; float3 tilt=0.;
[branch] if(near>.01) {
    float3 q=L/(Polyp*lerp(.85,1.6,frac(R*3.7))), base=floor(q-.5); float3 side=normalize(Local); float best=9.; float3 to=0.;
    for(int i=0;i<8;i++) { float3 cell=base+float3(i&1,(i>>1)&1,(i>>2)&1); float3 dice=frac(sin(float3(dot(cell,float3(12.99,78.23,37.72)),dot(cell,float3(39.35,11.14,83.16)),dot(cell,float3(73.16,52.24,9.15))))*437.585);
        float3 d=q-cell-.5-(dice-.5)*.7; float up=dot(d,side); d-=side*up; float e=dot(d,d)+.30*up*up; if(e<best) { best=e; to=d; } }      // seen along the skin, so that every one of them is whole and they press against each other
    float r=length(to); Hole=smoothstep(.27,.10,r)*near; Ring=smoothstep(.17,.29,r)*smoothstep(.50,.36,r)*near;
    tilt=to/max(r,.05)*(smoothstep(.30,.42,r)*smoothstep(.66,.50,r)*.75-smoothstep(.31,.22,r)*smoothstep(.02,.12,r)*.95)*near; }
return tilt;""",at,3,{"Ring":1,"Hole":1})
    turn=node("Transform",transform_source_type=pick(S,"TRANSFORMSOURCE_INSTANCE","TRANSFORMSOURCE_PARTICLE_WORLD"),transform_type=E.TRANSFORM_WORLD); link((cup,"return"),turn,"")
    c=code("""
float3 M=WP*.01, n=normalize(N); float4 a=Noise.Sample(NoiseSampler,M.xy/1.9+M.z*.27), b=Noise.Sample(NoiseSampler,float2(M.y+M.x*.4,M.z)/.71), w=Noise.Sample(NoiseSampler,M.xy/.23+M.zz*.9);
float3 c=T*lerp(float3(1.10,.98,.84),float3(.86,1.0,1.12),frac(R*7.31))*lerp(.84,1.18,frac(R*13.7));
// Never one colour: patches that lean to olive, others to rose, a pale edge where it grows; dark and brown underneath.
float g=dot(c,float3(.3,.59,.11)); float patch_=a.g*.6+b.r*.5; c=lerp(c,g*float3(1.35,1.02,.42),smoothstep(.56,.70,patch_)*.42); c=lerp(c,g*float3(1.55,.72,1.02),smoothstep(.46,.34,patch_)*.38);
c*=.72+.56*w.g; c*=lerp(.34,1.,Data.x); c=lerp(c,g*float3(.75,.50,.48),saturate(-n.z*.9-.05)*.55);
c*=lerp(1.,float3(.60,.50,.52),Hole); c=lerp(c,min(c*1.65+.05,.85),Ring*.75);
return min(lerp(c,dot(c,float3(.3,.59,.11))*float3(.72,.92,1.12),Night*.45),.85);""",{"T":(paint,"RGB"),"Noise":sheet(NOISE),"WP":at["WP"],"N":node("VertexNormalWS"),"Data":node("TextureCoordinate",coordinate_index=2),"R":at["R"],"Ring":(cup,"Ring"),"Hole":(cup,"Hole"),"Night":dial("Night")})
    prop(c,MP.MP_BASE_COLOR); prop(code("return C*.42;",{"C":c}),MP.MP_SUBSURFACE_COLOR); prop(code("return .62+.25*H-.12*Q;",{"H":(cup,"Hole"),"Q":(cup,"Ring")},1),MP.MP_ROUGHNESS); prop(number("Specular",.30),MP.MP_SPECULAR)
    prop(code("return lerp(.5,1.,D.x)*(1.-.5*H);",{"D":node("TextureCoordinate",coordinate_index=2),"H":(cup,"Hole")},1),MP.MP_AMBIENT_OCCLUSION)
    prop(code("float3 t=T; float l=length(t); t=l>.001?t/l*min(l,L_):0.; return normalize(N+t)*S;",{"N":node("VertexNormalWS"),"T":(turn,""),"L_":code("return length(T);",{"T":(cup,"return")},1),"S":node("TwoSidedSign")}),MP.MP_NORMAL)
    # In the dark living coral gives back a little light of its own, brightest on the rims.
    prop(code("return C*Night*(.05+.22*Q);",{"C":c,"Night":dial("Night"),"Q":(cup,"Ring")}),MP.MP_EMISSIVE_COLOR)

for name,run in RECIPES: run()

# ------------------------------------------------------------------ the suits
def _pic(what):
    """`bark_cedar_D`: every bark in Art/Land/Bark is there as soon as a suit asks for it."""
    base,_,kind=what.rpartition("_")
    if base not in SKINS: folder=ART/"Land"/"Bark"; SKINS[base]=(picture(folder/("T_%s_D.jpg"%base),srgb=True,size=1024),picture(folder/("T_%s_N.jpg"%base),normal=True,size=1024))
    return SKINS[base]["DNR".index(kind)]
for key,it in _json.loads((ART/"Land"/"suits-zuid.json").read_text()).items():
    SUITS[key]=suit("MI_Z_"+key,it["parent"],tuple(sorted(it.get("numbers",{}).items())),tuple((k,tuple(v)) for k,v in sorted(it.get("colours",{}).items())),tuple((k,_pic(v)) for k,v in sorted(it.get("pictures",{}).items())),tuple(sorted(it.get("switches",{}).items())))
u.log("ZUID suits ready")
