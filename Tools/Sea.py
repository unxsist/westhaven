"""The sea, the pools, the surface seen from below, the light that dances on the bottom and the weed that
sways in it. The small language comes from Nature.py and the first part of Light.py; the pictures from SeaArt.py."""
import hashlib
from pathlib import Path
HERE=Path(__file__).resolve()
exec(compile(HERE.with_name("Light.py").read_text(encoding="utf-8").split("# ------------------------------------------------------------------ clouds")[0].replace("HERE=Path(__file__).resolve()",""),"LightHalf","exec"))
STAMP=hashlib.md5(HERE.read_bytes()).hexdigest()[:12]
picture("Water/Lace.png",False,TC.TC_BC7)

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
replace("M_Ocean")
if begin("M_Ocean",two_sided=False,shading=WATER,nanite=False):
    away,wp,t=node("PixelDepth"),node("WorldPosition"),node("Time")
    deep=coords(1)
    waves=code("""
float far_=saturate(D/42000.);
"""+RINGS+WADE+"""
float3 n=float3(A.xy*.42+B.xy*.34+C.xy*.5*(1.-far_*.7)+E.xy*.34*saturate(1.-D/5200.),1.);
n.xy*=lerp(.6,.17,far_)*lerp(.4,1.,saturate(Deep.x*.22))*(.8+Wind*.8);
n.xy+=lean*.75;
return normalize(n);""",
        wade({"A":swell(2900.,.0105,.006),"B":swell(1130.,-.013,.019,.7),"C":swell(410.,.03,-.024,1.9),"E":swell(150.,-.05,.043,2.7),"D":away,"Deep":deep,"Wind":dial("Wind"),"Rain":dial("Rain"),
         "WP":wp,"T":t,"Drops":thing("Rings")}))
    prop(waves,MP.MP_NORMAL)
    # Foam: lines that roll up the beach with a sharp front and lace behind it, an edge that comes and goes, white heads in a storm.
    foam=code("""
float deep=UV.x,off=UV.y;
float2 p=WP.xy;
float3 a=Texture2DSample(Lace,LaceSampler,p/760.+float2(.006,.009)*T).rgb, b=Texture2DSample(Lace,LaceSampler,p/290.-float2(.011,.004)*T+.31).rgb;
float broad=Texture2DSample(Broad,BroadSampler,p/5200.+float2(.0011,.0016)*T).r;
float near_=saturate(1.-D/16000.);
float lace=saturate(max(a.r,b.r*.8)+a.g*.55*near_);
// The front of a wave is the shore's side of it.
float run=off*.115+T*.21+sin(p.x*.0011+p.y*.0004)*.55+sin(p.y*.0013)*.5+broad*.9;
float phase=frac(run);
float roll=smoothstep(0.,.05,phase)*pow(1.-phase,2.6)*saturate(1.-off/24.)*saturate(deep*1.4+.15)*(.55+.45*sin(floor(run)*2.4+T*.05));
float rim=saturate(1.-deep/(.34+.2*sin(T*.9+p.x*.004+p.y*.003)));
float open_=smoothstep(.54,.72,broad+.18*Texture2DSample(Broad,BroadSampler,p/1500.-float2(.004,.006)*T).r)*saturate(Wind*1.7-.75)*saturate(deep*.2);
float much=saturate(max(max(roll*1.15,rim*.95),open_*.75));
return saturate(smoothstep(1.02-much,1.42-much,lace+.32*much)+much*much*.42)*step(-.4,deep);""",
        {"UV":deep,"WP":wp,"T":t,"D":away,"Wind":dial("Wind"),"Lace":thing("Lace"),"Broad":node("TextureObject",texture=lib.load_asset(DEST+"/Scenery/aerial_rocks_02_Diffuse"))},1)
    prop(code("return lerp(float3(.004,.01,.012),float3(.86,.91,.93),F);",{"F":foam}),MP.MP_BASE_COLOR)
    prop(code("return lerp(lerp(.045,.15,saturate(D/60000.)),.7,F);",{"F":foam,"D":away},1),MP.MP_ROUGHNESS)
    prop(number("Specular",.32),MP.MP_SPECULAR)
    prop(foam,MP.MP_OPACITY)
    # Bright green-blue over the sand, clear blue further out, deep blue where it is really deep.
    tone=code("""
float d=max(Deep.x,0.);
float3 c=lerp(Shoal,Mid,smoothstep(.4,5.5,d)); c=lerp(c,Far,smoothstep(4.,17.,d));
float thick=lerp(.0014,.0034,smoothstep(.5,14.,d))*Milk;
c=lerp(c,float3(.12,.2,.22),Murk*.35);
Soak=(1.-c)*thick;
return c*thick;""",{"Deep":deep,"Shoal":colour("Shoal",.17,.8,.74),"Mid":colour("Mid",.018,.42,.62),"Far":colour("Far",.006,.115,.42),"Milk":number("Milk",1.),"Murk":dial("Rain")},3,{"Soak":3})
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
return 1.+(net*4.2-.35)*exp(-d*.3)*saturate(d*2.5)*saturate(1.-D/7000.)*(1.-Night)*(1.-Rain*.8);""",{"Deep":deep,"V":node("CameraVectorWS"),"WP":wp,"T":t,"D":away,"Lace":thing("Lace"),"Night":dial("Night"),"Rain":dial("Rain")}),body,"ColorScaleBehindWater")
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
