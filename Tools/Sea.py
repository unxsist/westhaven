"""The sea, the pools, the surface seen from below, the light that dances on the bottom and the weed that
sways in it. The small language comes from Nature.py and the first part of Light.py; the pictures from SeaArt.py."""
import hashlib
from pathlib import Path
HERE=Path(__file__).resolve()
exec(compile(HERE.with_name("Light.py").read_text(encoding="utf-8").split("# ------------------------------------------------------------------ clouds")[0].replace("HERE=Path(__file__).resolve()",""),"LightHalf","exec"))
STAMP=hashlib.md5(HERE.read_bytes()).hexdigest()[:12]
picture("Water/Lace.png",False,TC.TC_BC7); picture("Water/Zee.png",False,TC.TC_BC7)      # ZeeArt.py: the waves of the open sea

TIME="View.GameTime"
def coords(index=0): return node("TextureCoordinate",coordinate_index=index)
def swell(span,x,y,turn=0.):
    p=node("WorldPosition")
    return raw("Swell_nor_dx",code("float2 p=WP.xy/%f+float2(%f,%f)*%s; float s=sin(%f),c=cos(%f); return float3(p.x*c-p.y*s,p.x*s+p.y*c,0);"%(span,x,y,TIME,turn,turn),{"WP":p}))
def replace(name):
    # The water's own output node survives a clean-up, and two of them don't compile: start on a new sheet.
    path=DEST+"/"+name
    if lib.does_asset_exist(path) and lib.get_metadata_tag(lib.load_asset(path),"stamp")!=STAMP:
        if not lib.delete_asset(path): raise RuntimeError(name+": could not be replaced. Delete Content/Island/"+name+".uasset and build again")
WATER=u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER

# ------------------------------------------------------------------ the sea
# Water you look into. UV1 of every vertex: how deep it is there and how far the shore is, in metres.
# Near him it is what it was. Further off four sizes of wave lie over each other (Zee.png), and what is too small to be seen from there does not
# vanish but makes the water dull and lets it lean towards whoever looks: so the sky lies in it as one soft light, without the smears of the clouds
# and without a dark line at the horizon. Gusts of wind, bands where it lies smooth, tongues of greener water, white heads and the glitter of the sun.
OPEN="""
float2 p=WP.xy*.01,dx=ddx(p),dy=ddy(p);
float wind=.75+.9*Wind,m=D*.01;
Lean=0; Lost=0.; High=.5; Crest=0.; Trail=0.; Tone=0.;
// Out of the wind, close under a shore and in a harbour, it lies calm.
float open_=lerp(.35,1.,saturate(Deep.y/260.))*saturate(Deep.x*.3);
float2 way=float2(.42,.907)*T;
Gust=.5; Smooth=0.; Tongue=0.;
[branch] if(m>20.) {
    Gust=Texture2DSampleGrad(Plan,PlanSampler,(p+way*3.)/5200.,dx/5200.,dy/5200.).r*.55+Texture2DSampleGrad(Plan,PlanSampler,(p+way*4.5)/1500.+.31,dx/1500.,dy/1500.).r*.45;
    float4 slow=Texture2DSampleGrad(Plan,PlanSampler,p/float2(7300.,4100.)+float2(.1,.4)+T*float2(.00002,.00005),dx/5600.,dy/5600.);
    Smooth=smoothstep(.1,.6,slow.b)*open_; Tongue=smoothstep(.42,.8,slow.g);
    float rough=(.45+1.1*smoothstep(.32,.7,Gust))*(1.-.6*Smooth)*open_*wind*Swell;
    static const float4 kind[4]={float4(26.,.8,.2,1.7),float4(74.,.62,-.35,3.4),float4(211.,.42,.5,5.6),float4(640.,.2,.1,9.)};
    static const float from[4]={20.,55.,170.,520.};
    [loop] for(int k=0;k<4;k++) {
        float4 o=kind[k]; float w=smoothstep(from[k],from[k]*4.,m);
        [branch] if(w>0.) {
            float sn=sin(o.z),cs=cos(o.z);
            float2x2 r=float2x2(cs,-sn,sn,cs);
            float4 q=Texture2DSampleGrad(Zee,ZeeSampler,(mul(r,p)-float2(0.,o.w*T))/o.x,mul(r,dx)/o.x,mul(r,dy)/o.x);
            float2 g=q.rg-.5;
            float a=o.y*rough*w;
            Lost+=max(q.a*.5-dot(g,g),0.)*a*a;
            Lean+=mul(g,r)*a;
            High+=(q.b-.31)*o.y*w;
        }
    }
    // White horses: heads that break, some large, most small, whole stretches none, and behind each its foam, drawn out along the wind. From high up
    // and far away they are no dots but rows of lighter water that lie with the wind.
    float2 blow=float2(.42,.907); float2 row=float2(p.x*blow.y-p.y*blow.x,dot(p,blow)),rx=float2(dx.x*blow.y-dx.y*blow.x,dot(dx,blow)),ry=float2(dy.x*blow.y-dy.y*blow.x,dot(dy,blow));
    float up=m*abs(V.z),some=smoothstep(15.,45.,m)*(1.-smoothstep(45.,170.,up))*(1.-smoothstep(260.,700.,m)),edge=1.06-.42*Wind-.2*saturate(Gust-.45);
    [branch] if(some>.004) {
        float2x2 ra=float2x2(.98007,-.19867,.19867,.98007),rb=float2x2(.93937,.3429,-.3429,.93937);
        float some_=(Texture2DSampleGrad(Zee,ZeeSampler,p/124.+float2(.25,-.016*T),dx/124.,dy/124.).b-.36);
        float2 at=(mul(ra,p)-float2(0.,1.7*T))/26.;
        float c0=Texture2DSampleGrad(Zee,ZeeSampler,at,mul(ra,dx)/26.,mul(ra,dy)/26.).b;
        #define LAP(d) Texture2DSampleGrad(Zee,ZeeSampler,(mul(rb,p+blow*d)-float2(0.,3.4*T))/74.,mul(rb,dx)/74.,mul(rb,dy)/74.).b
        Crest=smoothstep(edge-.22,edge-.1,c0*.5+LAP(0.)*.5+some_*.36)*some;
        Trail=max(smoothstep(edge-.13,edge+.03,LAP(1.2)+some_*.5),.6*smoothstep(edge-.13,edge+.03,LAP(4.)+some_*.5))*some;
        #undef LAP
    }
    float lies=Texture2DSampleGrad(Zee,ZeeSampler,row/float2(46.,760.)+.2,rx/float2(46.,760.),ry/float2(46.,760.)).b*.5+Texture2DSampleGrad(Zee,ZeeSampler,row/float2(190.,2900.)+.6,rx/float2(190.,2900.),ry/float2(190.,2900.)).b*.5;
    Tone=(.35+1.3*smoothstep(.42,.85,lies))*saturate(Wind*1.1-.25)*(.35+1.2*saturate(Gust-.3))*max(smoothstep(45.,170.,up),smoothstep(180.,700.,m));
}
Lost+=Rain*.012;
return Lean.x;"""
def open_water(deep,wp,t,away):
    n=code(OPEN,{"V":node("CameraVectorWS"),"WP":wp,"T":t,"D":away,"Deep":deep,"Wind":dial("Wind"),"Rain":dial("Rain"),"Plan":thing("SkyPlan"),"Zee":thing("Zee"),"Swell":number("Swell",1.)},1,
        {"Lean":2,"Lost":1,"High":1,"Crest":1,"Trail":1,"Tone":1,"Gust":1,"Smooth":1,"Tongue":1})
    return {k:(n,k) for k in ("Lean","Lost","High","Crest","Trail","Tone","Gust","Smooth","Tongue")}
OUT[2]=u.CustomMaterialOutputType.CMOT_FLOAT2; OUT[4]=u.CustomMaterialOutputType.CMOT_FLOAT4
replace("M_Ocean")
if begin("M_Ocean",two_sided=False,shading=WATER,nanite=False):
    away,wp,t=node("PixelDepth"),node("WorldPosition"),node("Time")
    deep=coords(1); look=node("CameraVectorWS")
    sea=open_water(deep,wp,t,away)
    waves=code("""
float far_=saturate(D/42000.);
"""+RINGS+WADE+"""
float3 n=float3(A.xy*.42+B.xy*.34+C.xy*.5*(1.-far_*.7)+E.xy*.34*saturate(1.-D/5200.),1.);
n.xy*=lerp(.6,.17,far_)*lerp(.4,1.,saturate(Deep.x*.22))*(.8+Wind*.8);
n.xy+=lean*.75;
// The sides of the waves that lean away from him he does not see: what he sees of far water leans his way.
float2 to=V.xy/max(length(V.xy),.001);
n.xy+=-Lean*Steep+to*sqrt(Lost*.5)*Bend*saturate(1.-V.z*2.);
return normalize(n);""",
        wade({"A":swell(2900.,.0105,.006),"B":swell(1130.,-.013,.019,.7),"C":swell(410.,.03,-.024,1.9),"E":swell(150.,-.05,.043,2.7),"D":away,"Deep":deep,"Wind":dial("Wind"),"Rain":dial("Rain"),
         "WP":wp,"T":t,"Drops":thing("Rings"),"V":look,"Lean":sea["Lean"],"Lost":sea["Lost"],"Steep":number("Steep",1.),"Bend":number("Bend",1.2)}))
    prop(waves,MP.MP_NORMAL)
    # Foam: lines that roll up the beach with a sharp front and lace behind it, an edge that comes and goes, white heads where it blows. From far
    # away the lace is too fine to see: there it is as white as it is on average.
    foam=code("""
float deep=UV.x,off=UV.y;
float2 p=WP.xy;
float3 a=Texture2DSample(Lace,LaceSampler,p/760.+float2(.006,.009)*T).rgb, b=Texture2DSample(Lace,LaceSampler,p/290.-float2(.011,.004)*T+.31).rgb;
float broad=Texture2DSample(Broad,BroadSampler,p/5200.+float2(.0011,.0016)*T).r;
float near_=saturate(1.-D/16000.),far_=smoothstep(9000.,52000.,D);
float lace=saturate(max(a.r,b.r*.8)+a.g*.55*near_);
// The front of a wave is the shore's side of it.
float run=off*.115+T*.21+sin(p.x*.0011+p.y*.0004)*.55+sin(p.y*.0013)*.5+broad*.9+(a.r+b.g-.5)*.07*near_;      // ragged from close by: its front was a line drawn with a ruler
float phase=frac(run);
float roll=smoothstep(0.,.05,phase)*pow(1.-phase,2.6)*saturate(1.-off/24.)*saturate(deep*1.4+.15)*(.55+.45*sin(floor(run)*2.4+T*.05));
float rim=saturate(1.-deep/(.34+.2*sin(T*.9+p.x*.004+p.y*.003)))*(1.-smoothstep(2.5,7.,off));      // on a mud flat the sea is a hand deep for twenty metres: all of it was one white net
float storm=smoothstep(.54,.72,broad+.18*Texture2DSample(Broad,BroadSampler,p/1500.-float2(.004,.006)*T).r)*saturate(Wind*1.7-.75)*saturate(deep*.2)*(1.-smoothstep(9000.,38000.,D));      // from high up it was a handful of white grains; there the rows of Tone take over
float2 lies=float2(p.x*.907-p.y*.42,p.x*.42+p.y*.907)/float2(440.,2400.),lx=ddx(lies),ly=ddy(lies);
float drag=0.;
[branch] if(Trail>.003) { float3 q=Texture2DSampleGrad(Lace,LaceSampler,lies,lx,ly).rgb; drag=Trail*.7*smoothstep(.15,.6,q.r+q.g*.5); }
float heads=max(Crest*saturate(.45+lace*1.2),drag)*saturate(deep*.22)*(1.-Smooth)*Caps,tone=Tone*Rows*saturate(deep*.12)*(1.-.7*Smooth);
float much=saturate(max(max(roll*1.15,rim*.95),storm*.75))*lerp(.8,1.,saturate(D/5000.));      // near him there are always holes in it: a strong wave was a sheet of white paper
float drawn=saturate(smoothstep(1.02-much,1.42-much,lace+.32*much)+much*much*.42);
drawn=lerp(drawn,much*(.35+.4*much)+saturate(1.-off/34.)*saturate(deep*2.)*Surf,far_);
drawn=max(max(drawn,heads),tone);
Front=saturate(max(roll,rim));
return drawn*step(-.4,deep);""",
        {"UV":deep,"WP":wp,"T":t,"D":away,"Wind":dial("Wind"),"Lace":thing("Lace"),"Broad":node("TextureObject",texture=lib.load_asset(DEST+"/Scenery/aerial_rocks_02_Diffuse")),
         "Crest":sea["Crest"],"Trail":sea["Trail"],"Tone":sea["Tone"],"Rows":number("Rows",.17),"Gust":sea["Gust"],"Smooth":sea["Smooth"],"Caps":number("Caps",1.),"Surf":number("Surf",.3)},1,{"Front":1})
    white=(foam,"return")
    prop(code("return lerp(float3(.004,.01,.012),float3(.86,.91,.93),F);",{"F":white}),MP.MP_BASE_COLOR)
    # As dull as the waves in it that are too small to see.
    prop(code("return lerp(min(sqrt(sqrt(.000005+Lost*Dull)),.62),.7,F);",{"F":white,"Lost":sea["Lost"],"Dull":number("Dull",1.)},1),MP.MP_ROUGHNESS)
    prop(number("Specular",.32),MP.MP_SPECULAR)
    prop(white,MP.MP_OPACITY)
    # Bright green-blue over the sand, clear blue further out, deep blue where it is really deep.
    tone=code("""
float d=max(Deep.x,0.),out_=saturate((d-3.)/9.);
d*=1.+(Gust-.5)*.9*saturate(d*.2)*Stain;
float3 c=lerp(Shoal,Mid,smoothstep(.4,5.5,d)); c=lerp(c,Far,smoothstep(4.,17.,d));
// Tongues of greener water, and light that shines through the heads of the waves.
c=lerp(c,Tide,Tongue*out_*Stain*.55);
c=saturate(c*(1.+(High-.5)*.55*Stain)+Shoal*max(High-.62,0.)*.12*Stain);
float thick=lerp(.0014,.0034,smoothstep(.5,14.,d))*Milk;
c=lerp(c,float3(.12,.2,.22),Murk*.35);
Soak=(1.-c)*thick;
return c*thick;""",{"Deep":deep,"Shoal":colour("Shoal",.17,.8,.74),"Mid":colour("Mid",.018,.42,.62),"Far":colour("Far",.006,.115,.42),"Tide":colour("Tide",.008,.21,.44),"Milk":number("Milk",1.),"Murk":dial("Rain"),
        "Tongue":sea["Tongue"],"Gust":sea["Gust"],"High":sea["High"],"Stain":number("Stain",1.)},3,{"Soak":3})
    body=node("SingleLayerWaterMaterialOutput")
    link((tone,"return"),body,"ScatteringCoefficients")
    link((tone,"Soak"),body,"AbsorptionCoefficients")
    link(number("Phase",.1),body,"PhaseG")
    NET="""
float3 v=normalize(V);
float2 q=WP.xy-v.xy/max(v.z,.25)*d*62.;
float n1=Texture2DSampleLevel(Lace,LaceSampler,q/560.+float2(.021,.013)*T,saturate(D/2600.)*3.).b,n2=Texture2DSampleLevel(Lace,LaceSampler,q/430.-float2(.016,.024)*T+.4,saturate(D/2600.)*3.).b;
float net=min(n1,n2);
"""
    link(code("""
float d=max(Deep.x,0.);
if(D>7000. || d>9.) return 1.;
"""+NET+"""
return 1.+(net*4.2-.35)*exp(-d*.3)*saturate(d*2.5)*saturate(1.-D/7000.)*(1.-Night)*(1.-Rain*.8);""",{"Deep":deep,"V":look,"WP":wp,"T":t,"D":away,"Lace":thing("Lace"),"Night":dial("Night"),"Rain":dial("Rain")}),body,"ColorScaleBehindWater")
    # The glitter of the sun and of the moon: a wave flashes as soon as it leans just so. And on a warm night the surf glows blue, and the rings he makes himself.
    prop(code("""
float3 o=0;
float3 v=normalize(V),h=normalize(v+SunWay.xyz);
[branch] if(D>1200. && SunWay.z>-.02 && Glint>0.) {
    float2 p=WP.xy*.01;
    float2 need=h.xy/max(h.z,.05)+Lean;
    float wide=Lost*.5+.0035,chance=exp(-dot(need,need)/(2.*wide));
    // From the air every flash was a white crumb as large as a ship: there they melt into the one soft light they are together (.111 is what the loop below gives on average; half of that, or it lies on the blue like patches of fog).
    float melt=smoothstep(45.,180.,D*.01*abs(v.z));
    o+=chance*.055*melt;
    [branch] if(chance>.004 && melt<1.) {
        float size=log2(max(sqrt(length(ddx(p))*length(ddy(p)))*Fine,.02)),base=floor(size),blend=size-base;
        for(int k=0;k<2;k++) {
            float cell=exp2(base+k); float2 g=p/cell,c=floor(g),f=g-c-.5;
            float4 r=frac(sin(float4(dot(c,float2(127.1,311.7)),dot(c,float2(269.5,183.3)),dot(c,float2(419.2,371.9)),dot(c,float2(97.3,157.7))))*43758.5453);
            float beat=T*(1.1+1.7*r.x)+r.y*9.,turn=floor(beat),on=frac(beat);
            float luck=frac(sin(dot(float2(r.z*91.7+turn*3.17,r.w*57.3+turn*1.93),float2(12.9898,78.233)))*43758.5453);
            float flash=step(1.-chance*.3,luck)*sin(on*3.14159)*saturate(1.6-length(f)*2.6);
            o+=flash*(k==0?1.-blend:blend)*(1.-melt);
        }
    }
    o*=SunTint.rgb*Glint*(1.-saturate(F*2.))*saturate(D/6000.);
}
[branch] if(Night>.02 && Glow>0.) {
    float ring=0.;
    float4 all_[8]={Ring0,Ring1,Ring2,Ring3,Ring4,Ring5,Ring6,Ring7}; float2 m=WP.xy*.01;
    for(int k=0;k<8;k++) { float4 r=all_[k]; float off=length(m-r.xy)-(.15+r.z*1.5); ring+=exp(-off*off*7.)*r.w*exp(-r.z*1.1)*step(.001,r.w); }
    float where_=saturate(Tongue*1.6);
    o+=float3(.012,.32,.75)*(F*Front*(.35+.65*where_)+ring*.8)*Night*Night*Glow;
}
// In the evening the sky glows rose and gold along the horizon, and the air of the engine knows nothing of that: the far sea lay under it as a grey plank with
// a hard edge. It gets the same glow, more of it the further it is (Rose, Gold and SunAt come from VerteLucht, as strong as in the sky itself).
[branch] if(Rose.r+Gold.r>.004 && D>150000.) {
    float m=dot(-v,SunAt.xyz),near_=pow(saturate(m*.5+.5),3.),off=D/(Haze*100000.);
    o+=dot(Air,float3(.3,.55,.15))*(Gold.rgb*(near_*1.5+pow(saturate(m),24.)*2.2)+Rose.rgb*(1.1-.7*near_))*(1.-exp(-off*off))*Gloam;
}
return o;""",wade({"WP":wp,"T":t,"D":away,"V":look,"Air":node("SkyAtmosphereViewLuminance"),"Rose":colour("Rose",0,0,0),"Gold":colour("Gold",0,0,0),"SunAt":(colour("SunAt",0,0,1),"RGBA"),"Haze":number("Haze",18.),"Gloam":number("Gloam",4.8),"Lean":sea["Lean"],"Lost":sea["Lost"],"Tongue":sea["Tongue"],"F":white,"Front":(foam,"Front"),"SunWay":dial("SunWay"),"SunTint":dial("SunTint"),
        "Night":dial("Night"),"Glint":number("Glint",9.),"Fine":number("Fine",1.7),"Glow":number("Glow",.6)})),MP.MP_EMISSIVE_COLOR)
    end()

# The wake behind a boat: two arms that spread, and churned water in the middle that slowly heals. The lace lies still on the
# sea and the boat pulls the shape of the wake along over it. U runs from the bow (0) to 38 metres behind it, V across.
if begin("M_Foam",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_TRANSLUCENT,nanite=False):
    mat.set_editor_property("compute_fog_per_pixel",True)
    wake=code("""
float x=UV.x,y=abs(UV.y-.5)*2.;
float2 p=WP.xy;
float3 a=Texture2DSample(Lace,LaceSampler,p/520.+float2(.004,.006)*T).rgb,b=Texture2DSample(Lace,LaceSampler,p/215.-float2(.007,.005)*T+.31).rgb;
float lace=saturate(max(a.r,b.r*.85)+b.g*.5);
float old=saturate((x-.05)/.95);
float at=lerp(.055,.8,pow(old,.8)),wide=lerp(.035,.15,old);
float arm=exp(-pow((y-at)/wide,2.))*pow(1.-old,1.15)*smoothstep(.0,.05,x)*(.72+.28*sin(x*55.-y*9.-T*1.3));
float churn=smoothstep(.13+.2*old,.02,y)*smoothstep(.1,.17,x)*pow(1.-old,1.5);
float between=step(y,at)*pow(1.-old,2.2)*smoothstep(.12,.25,x)*.34;
float much=saturate(max(arm*1.1,max(churn*1.15,between)));
A=saturate((smoothstep(1.03-much,1.4-much,lace+.34*much)+much*much*.4)*.95)*smoothstep(1.,.86,y)*smoothstep(1.,.9,x);
return (SkyTint.rgb*.92+SunTint.rgb*.55*saturate(SunWay.z*1.6+.25))*lerp(float3(.72,.92,.96),1.,A);""",
        {"UV":coords(),"WP":node("WorldPosition"),"T":node("Time"),"Lace":thing("Lace"),"SunWay":dial("SunWay"),"SunTint":dial("SunTint"),"SkyTint":dial("SkyTint")},3,{"A":1})
    prop((wake,"return"),MP.MP_EMISSIVE_COLOR); prop((wake,"A"),MP.MP_OPACITY)
    end()

# Swimming pools and ponds: shallow, bright and clear, with small ripples and a net of light on the tiles.
replace("M_Pool")
if begin("M_Pool",two_sided=False,shading=WATER,nanite=False):
    away,wp,t=node("PixelDepth"),node("WorldPosition"),node("Time")
    prop(code(RINGS+WADE+"return normalize(float3((A.xy*.5+B.xy*.45)*.3+lean*.8,1.));",wade({"A":swell(260.,.05,.03),"B":swell(120.,-.06,.07,.9),"D":away,"Rain":dial("Rain"),"WP":wp,"T":t,"Drops":thing("Rings")})),MP.MP_NORMAL)
    prop(code("return float3(.01,.03,.035);",{}),MP.MP_BASE_COLOR)
    prop(number("Roughness",.05),MP.MP_ROUGHNESS)
    prop(number("Specular",.32),MP.MP_SPECULAR)
    prop(number("Foam",0.),MP.MP_OPACITY)
    body=node("SingleLayerWaterMaterialOutput")
    link(code("return float3(.00006,.0009,.0012);",{}),body,"ScatteringCoefficients")
    link(code("return float3(.0040,.0004,.00014);",{}),body,"AbsorptionCoefficients")
    link(number("Phase",.1),body,"PhaseG")
    link(code("float d=1.2;"+NET.replace("q/560.","q/330.").replace("q/430.","q/250.")+"return 1.+(net*3.4-.3)*saturate(1.-D/6000.)*(1.-Night*.8)*(1.-Rain*.8);",{"V":node("CameraVectorWS"),"WP":wp,"T":t,"D":away,"Lace":thing("Lace"),"Night":dial("Night"),"Rain":dial("Rain")}),body,"ColorScaleBehindWater")
    end()

# The surface seen from below: a bright round window overhead that the waves tear at, and a mirror beside it.
if begin("M_Under",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_TRANSLUCENT,nanite=False):
    mat.set_editor_property("compute_fog_per_pixel",True)     # by its corners it lay 600 metres deep in the fog, and nobody ever saw it
    roof=code("""
float2 w=A.xy*.5+B.xy*.6;
float3 v=normalize(float3(V.xy+w*.6,V.z));
float up=abs(v.z);
float window=smoothstep(.54,.78,up);
float2 q=WP.xy;
float n1=Texture2DSample(Lace,LaceSampler,q/820.+w*.05+float2(.017,.011)*T).b,n2=Texture2DSample(Lace,LaceSampler,q/610.-w*.04-float2(.013,.019)*T+.4).b;
float net=min(n1,n2);
float3 deep=float3(.006,.13,.2),sky=float3(.42,.86,.98);
float sun=pow(saturate(dot(normalize(float3(-V.xy+w*.35,-V.z)),SunAt.xyz)),lerp(260.,90.,SunAt.w));
float3 c=lerp(deep,sky,window)+net*lerp(.25,1.25,window)*float3(.55,.85,.85)+sun*lerp(float3(3.,1.5,.5),float3(7.,6.8,5.8),SunAt.w)*lerp(.25,1.,SunAt.w)*Day;
return c*lerp(.05,1.,Day)*Power;""",
        {"A":swell(900.,.02,.013),"B":swell(330.,-.03,.035,1.1),"V":node("CameraVectorWS"),"WP":node("WorldPosition"),"T":node("Time"),"Lace":thing("Lace"),"SunAt":(colour("SunAt",0,0,1),"RGBA"),"Day":code("return 1.-Night;",{"Night":dial("Night")},1),"Power":number("Power",1.3)})
    prop(roof,MP.MP_EMISSIVE_COLOR)
    prop(number("Cover",.97),MP.MP_OPACITY)     # all the way out: hills and trees on the shore are not seen through it
    end()

# Sunlight that dances on the bottom: the sun shines through this while he is under water.
if fresh("M_Caustic",u.MaterialDomain.MD_LIGHT_FUNCTION):
    prop(code("""
float2 q=WP.xy+WP.z*float2(.4,.3);
float n1=Texture2DSampleLevel(Lace,LaceSampler,q/640.+float2(.02,.012)*T,0).b,n2=Texture2DSampleLevel(Lace,LaceSampler,q/470.-float2(.014,.022)*T+.4,0).b;
return .22+1.6*min(n1,n2);""",{"WP":node("WorldPosition"),"T":node("Time"),"Lace":thing("Lace")},1),MP.MP_EMISSIVE_COLOR)
    end()

# Weed that sways.
if begin("M_Kelp",two_sided=True,shading=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,nanite=False):
    here,seen=node("PreSkinnedPosition"),node("LocalPosition")     # the first only in the vertex shader
    prop(code("return Tint*lerp(.45,1.5,saturate(P.z/420.));",{"P":seen,"Tint":colour("Tint",.2,.36,.03)}),MP.MP_BASE_COLOR)
    prop(code("return float3(.2,.42,.04)*saturate(P.z/420.);",{"P":seen}),MP.MP_SUBSURFACE_COLOR)
    prop(number("Roughness",.4),MP.MP_ROUGHNESS)
    sway=code("""
float k=pow(saturate(P.z/500.),1.35);
float s=T*.8+WP.x*.011+WP.y*.007;
return float3(sin(s+P.z*.0075)*62.+sin(s*2.3+P.z*.015)*14.,cos(s*.83+P.z*.006)*48.,0.)*k;""",{"P":here,"WP":node("ObjectPositionWS"),"T":node("Time")})
    prop(sway,MP.MP_WORLD_POSITION_OFFSET)
    end()
u.log("WESTHAVEN_SEA_READY")

# ------------------------------------------------------------------ the mist in the valleys (mooi)
# The mist volumes of the engine need every shader of the game made anew, so this is one box per bank (IslandVerte.cpp) with only its back drawn: from the eye to
# what stands behind it, eight steps through mist that is thickest on the floor, thin at the edge and torn on top. Never so thick that he loses his way.
if begin("M_Mist",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_TRANSLUCENT,nanite=False):
    mat.set_editor_property("disable_depth_test",True)
    mat.set_editor_property("use_translucency_vertex_fog",False)
    mist=code("""
A=0.;
if(Side>0.) return 0.;
float3 eye=Cam*.01,ray=WP*.01-eye; float len=max(length(ray),.01); float3 d=ray/len;
float reach=Bank.w,tall=Much.y,floor_=Bank.z+Much.z;
float t0=0.,t1=len*min(1.,Behind/max(D,1.));
float2 o=eye.xy-Bank.xy; float a=max(dot(d.xy,d.xy),1e-6),b=dot(o,d.xy),h=b*b-a*(dot(o,o)-reach*reach);
if(h<=0.) return 0.;
h=sqrt(h); t0=max(t0,(-b-h)/a); t1=min(t1,(-b+h)/a);
float dz=abs(d.z)<1e-4?(d.z<0.?-1e-4:1e-4):d.z, za=(floor_-30.-eye.z)/dz, zb=(floor_+tall*4.-eye.z)/dz;
t0=max(t0,min(za,zb)); t1=min(t1,max(za,zb));
if(t1<=t0) return 0.;
float step_=(t1-t0)/8.,sum=0.;
[unroll] for(int k=0;k<8;k++) {
    float3 q=eye+d*(t0+step_*(k+.5)); float2 r=(q.xy-Bank.xy)/reach; float edge=saturate(1.-dot(r,r));
    float n=Plan.SampleLevel(PlanSampler,q.xy/float2(410.,300.)+T*float2(.0011,.0016),3.6).r;      // smooth: with the fine grain of the sheet it had threads like wool
    float up=max(q.z-floor_-(n-.5)*tall*.9,0.);
    sum+=exp(-up/tall)*edge*edge*(.45+1.1*smoothstep(.3,.7,n));
}
A=min(1.-exp(-sum*step_*Much.x),Much.w);
float to=saturate(dot(d,SunWay.xyz));
return float3(.95,.98,1.01)*(SkyTint.rgb+SunTint.rgb*(.62+.9*pow(to,7.)));      // white in the sun, like a cloud: with a quarter of the sun it was a grey veil""",{"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"Side":node("TwoSidedSign"),"Behind":node("SceneDepth"),"D":node("PixelDepth"),"T":node("Time"),
        "Bank":(colour("Bank",0,0,0),"RGBA"),"Much":(colour("Much",0,24,0),"RGBA"),"Plan":thing("SkyPlan"),"SunWay":dial("SunWay"),"SunTint":dial("SunTint"),"SkyTint":dial("SkyTint")},3,{"A":1})
    prop((mist,"return"),MP.MP_EMISSIVE_COLOR); prop((mist,"A"),MP.MP_OPACITY)
    end()
