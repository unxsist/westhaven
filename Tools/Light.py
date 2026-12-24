"""Everything between the sun and the eye: the clouds, the dome with the stars, the moon, the
northern lights and the sunset on it, puddles, spray and mist, and the markers that glow.
The pictures come from HeavenArt.py (Art/Ready/Sky). The small language to write materials in
comes from the first half of Nature.py; this file has its own stamp."""
import hashlib
from pathlib import Path
HERE=Path(__file__).resolve()
exec(compile(HERE.with_name("Nature.py").read_text(encoding="utf-8").split("# Pictures that changed")[0].replace("HERE=Path(__file__).resolve()",""),"NatureHalf","exec"))
STAMP=hashlib.md5(HERE.read_bytes()).hexdigest()[:12]
READY=HERE.parents[1]/"Art"/"Ready"
TC=u.TextureCompressionSettings

# Two more dials: how hard it rains right now, and how hard the wind blows.
for name in ("Rain","Wind"):
    entries=list(SKY.get_editor_property("scalar_parameters"))
    if name in [str(x.get_editor_property("parameter_name")) for x in entries]: continue
    extra=u.CollectionScalarParameter(); extra.set_editor_property("parameter_name",name); extra.set_editor_property("default_value",0.)
    SKY.set_editor_property("scalar_parameters",entries+[extra]); lib.save_loaded_asset(SKY)
# Where the light comes from and what colour it has, for smoke and spray that is not lit by itself; and
# the last eight rings on the water: middle in metres, seconds old, how strong.
for name in ["SunWay","SunTint","SkyTint"]+["Ring%d"%i for i in range(8)]:
    entries=list(SKY.get_editor_property("vector_parameters"))
    if name in [str(x.get_editor_property("parameter_name")) for x in entries]: continue
    extra=u.CollectionVectorParameter(); extra.set_editor_property("parameter_name",name); extra.set_editor_property("default_value",u.LinearColor(0,0,0,0))
    SKY.set_editor_property("vector_parameters",entries+[extra]); lib.save_loaded_asset(SKY)

# ------------------------------------------------------------------ pictures
def picture(source,srgb,kind,group=None,mips=True):
    source=READY/source; path=DEST+"/Scenery/"+source.stem
    mark=hashlib.md5(source.read_bytes()).hexdigest()[:12]
    kept=lib.load_asset(path) if lib.does_asset_exist(path) else None
    if kept and lib.get_metadata_tag(kept,"picture")==mark: return kept
    task=u.AssetImportTask()
    for key,value in {"filename":str(source),"destination_path":DEST+"/Scenery","automated":True,"replace_existing":True,"save":False}.items(): task.set_editor_property(key,value)
    tools.import_asset_tasks([task])
    kept=lib.load_asset(path)
    kept.set_editor_property("srgb",srgb); kept.set_editor_property("compression_settings",kind)
    if not mips: kept.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if group: kept.set_editor_property("lod_group",group)
    lib.set_metadata_tag(kept,"picture",mark)
    if not lib.save_loaded_asset(kept,False): raise RuntimeError(source.stem)
    u.log("LIGHT picture "+source.stem)
    return kept
picture("Sky/Galaxy.png",True,TC.TC_BC7); picture("Sky/MoonFace.png",True,TC.TC_BC7); picture("Sky/SkyPlan.png",False,TC.TC_BC7)
picture("Water/Rings.png",False,TC.TC_VECTOR_DISPLACEMENTMAP); picture("Water/Puffs.png",False,TC.TC_BC7)
# The block of cloud stuff: 128 slices cut out of one flat sheet.
sheet=picture("Sky/Billow.png",False,TC.TC_VECTOR_DISPLACEMENTMAP,mips=False)
block=DEST+"/Scenery/BillowBlock"
slices="b"+lib.get_metadata_tag(sheet,"picture")
if not lib.does_asset_exist(block) or lib.get_metadata_tag(lib.load_asset(block),"picture")!=slices:
    vol=lib.load_asset(block) if lib.does_asset_exist(block) else tools.create_asset("BillowBlock",DEST+"/Scenery",u.VolumeTexture,u.VolumeTextureFactory())
    vol.set_editor_property("srgb",False); vol.set_editor_property("compression_settings",TC.TC_VECTOR_DISPLACEMENTMAP)
    # The sheet first: the engine then makes up its own size of slice (186 by 93, and all clouds became stacks of plates), and only after that ours.
    vol.set_editor_property("source2d_texture",sheet)
    vol.set_editor_property("source2d_tile_size_x",128); vol.set_editor_property("source2d_tile_size_y",128)
    if (vol.blueprint_get_size_x(),vol.blueprint_get_size_y(),vol.blueprint_get_size_z())!=(128,128,128) if hasattr(vol,"blueprint_get_size_x") else False: u.log_warning("LIGHT the block of clouds has a strange size")
    lib.set_metadata_tag(vol,"picture",slices)
    if not lib.save_loaded_asset(vol,False): raise RuntimeError("BillowBlock")
    u.log("LIGHT block of clouds %s"%vol)

def thing(name):
    """A whole picture handed to a piece of shader code, which looks things up in it itself."""
    tex=lib.load_asset(DEST+"/Scenery/"+name)
    if not tex: raise RuntimeError("missing "+name)
    return node("TextureObject",texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
def fresh(name,domain=None,**kw):
    """Like begin, for a material of another domain (clouds, decals, pictures over the picture)."""
    global mat
    path=DEST+"/"+name
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path)
        if lib.get_metadata_tag(mat,"stamp")==STAMP: return False
        ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    if domain: mat.set_editor_property("material_domain",domain)
    for k,v in kw.items(): mat.set_editor_property(k,v)
    return True

# Rings where drops fall: how the surface leans, from a map in which every drop owns a disc.
RINGS="""
float2 lean=0;
[branch] if(Rain>.02 && D<4200.) {
    for(int k=0;k<2;k++) {
        float2 p=WP.xy/(k==0?172.:103.)+k*.37;
        float4 r=Texture2DSampleLevel(Drops,DropsSampler,p,0);
        float age=frac(T*(k==0?1.25:1.6)+r.b);
        float way=1.-r.a;
        float wave=sin(clamp((way-age*.92)*17.,-6.2831,0.))*step(.004,r.a);
        lean+=(r.rg*2.-1.)*wave*(1.-age)*(1.-age)*saturate(r.a*6.);
    }
    lean*=Rain*saturate(1.6-D/2600.);
}
"""
# Rings that he makes himself, wading or driving through it.
WADE="""
{
    float4 all_[8]={Ring0,Ring1,Ring2,Ring3,Ring4,Ring5,Ring6,Ring7};
    float2 m=WP.xy*.01;
    for(int k=0;k<8;k++) {
        float4 r=all_[k]; float2 v=m-r.xy; float d=length(v),front=.15+r.z*1.5,off=d-front;
        lean+=v/max(d,.05)*sin(off*15.)*exp(-off*off*5.)*r.w*exp(-r.z*1.5)*step(.001,r.w);
    }
}
"""
def wade(inputs):
    for i in range(8): inputs["Ring%d"%i]=(dial("Ring%d"%i),"")
    return inputs

# ------------------------------------------------------------------ clouds
# Heaped clouds with flat floors and round heads. Cover: how much of the sky they fill, Storm: how high
# they tower and how dark their floors are. SkyPlan says where they stand, BillowBlock what they are made of.
if fresh("M_Vapour",u.MaterialDomain.MD_VOLUME,blend_mode=u.BlendMode.BLEND_ADDITIVE):
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_VOLUMETRIC_CLOUD)
    here=node("CloudSampleAttribute")
    share={"WP":node("WorldPosition"),"H":(here,"NormAltitudeInLayer"),"Block":thing("BillowBlock"),"Drift":colour("Drift",0,0,0),"Storm":number("Storm",0.)}
    rough=code("""
float3 k=WP*1e-5+float3(Drift.xy,0.);
float h=saturate(H);
float4 plan=Texture2DSampleLevel(Plan,PlanSampler,k.xy/Span,0);
// Where it is cloudy at all, and how high the heads grow there.
float full=Cover*1.24-.12;
// In mist the clouds near the horizon go first: the mist of the engine does not lie over them, and the white sea ended against a row of dark floors.
[branch] if(Dim>.004) full-=Dim*.9*smoothstep(9.,27.,length(WP.xy-Cam.xy)*1e-5);
if(full<=-.2) return float3(0,0,0);
float here=smoothstep(1.-full-.13,1.-full+.2,plan.r);
if(smoothstep(1.-full-.21,1.-full+.2,plan.r)<=.002) return float3(0,0,0);
// The higher up, the more the billows bend the plan itself: heads that bulge out over their own waist, instead of cloth over a pole.
float3 lump=Texture3DSampleLevel(Block,BlockSampler,float3(k.xy/Grain,k.z/Grain),0).rgb;
float3 knob=Texture3DSampleLevel(Block,BlockSampler,float3(k.yx,k.z)/(Grain*.61)+.37,0).rgb;
float2 bend=(float2(lump.r,knob.r)-.5)*Warp*saturate(h*7.);
plan=Texture2DSampleLevel(Plan,PlanSampler,(k.xy+bend)/Span,0);
here=smoothstep(1.-full-.13,1.-full+.2,plan.r);
// A flat floor and a round head: the distance to its surface, with billows pushed out of it.
float lid=lerp(lerp(.2,.6,plan.g)*pow(max(here,1e-4),Dome)*lerp(.45,1.,saturate(here*1.5)),lerp(.55,1.,plan.g)*saturate(here*1.6),Storm);
float room=min(lid-h,h*1.8+.004);
if(room<-.24) return float3(0,0,0);
float b=lerp(lump.r,knob.r,.4);
float swellout=(b-.5)*lerp(.04,Puff*lerp(.4,1.,saturate(here*1.5))+.16*Storm,saturate(h*4.5));
float d=saturate((room+swellout)/lerp(.08,.15,Storm));
float w=here;
return float3(d,h,w);""",dict(share,Plan=thing("SkyPlan"),Cover=number("Cover",.35),Dim=number("Dim",0.),Cam=node("CameraPositionWS"),Span=number("Span",26.),Grain=number("Grain",1.8),Puff=number("Puff",.3),Warp=number("Warp",.8),Dome=number("Dome",.23)))
    body=code("""
float d=Rough.x;
if(d<=.001) return 0.;
float3 k=WP*1e-5+float3(Drift.xy,Drift.z);
// Small curls eat away the edges: wisps at the floor, cauliflower at the top.
float3 c=Texture3DSampleLevel(Block,BlockSampler,k/1.37,0).rgb;
float curl=c.g*.62+c.b*.38;
curl=lerp(1.-curl,curl,saturate(Rough.y*9.));
float edge=(1.-curl)*Eat*(1.-d*.75);
d=saturate((d-edge)/max(1.-edge,.05));
return d*lerp(.75,1.3,saturate(Rough.y*2.6))*Thick*lerp(1.,1.5,Storm);""",dict(share,Rough=(node("VolumetricAdvancedMaterialInput"),"ConservativeDensity as Float3"),Eat=number("Eat",.62),Thick=number("Thick",.027)),1)
    prop(body,MP.MP_SUBSURFACE_COLOR)
    prop(code("return lerp(float3(.985,.988,.99),float3(.9,.92,.95),Storm);",{"Storm":number("Storm",0.)}),MP.MP_BASE_COLOR)
    prop(code("return lerp(.8,1.,saturate(R.y*3.2));",{"R":(node("VolumetricAdvancedMaterialInput"),"ConservativeDensity as Float3")},1),MP.MP_AMBIENT_OCCLUSION)
    adv=node("VolumetricAdvancedMaterialOutput",const_phase_g=.62,const_phase_g2=-.18,const_phase_blend=.38,multi_scattering_approximation_octave_count=1,
        const_multi_scattering_contribution=.85,const_multi_scattering_occlusion=.22,const_multi_scattering_eccentricity=.45,ground_contribution=True,gray_scale_material=True,ray_march_volume_shadow=True)
    link(rough,adv,"ConservativeDensity")
    end()

# ------------------------------------------------------------------ the dome
# The air as the engine works it out, and everything that hangs in or behind it. All of it comes from the
# direction you look in, so any sphere will do. It has to be a static mesh: the light of the sky is captured
# from static meshes only. Numbers from the game: where the sun and the moon stand, how far the stars have turned.
if begin("M_Firmament",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,nanite=False):
    mat.set_editor_property("is_sky",True)
    look=code("return normalize(WP-Cam);",{"WP":node("WorldPosition"),"Cam":node("CameraPositionWS")})
    sun,moon=colour("SunAt",0,0,1),colour("MoonAt",0,0,-1)
    stars=code("""
float3 o=0;
[branch] if(Stars>.004 && D.z>-.03) {
    float sn=sin(Turn),cs=cos(Turn);
    float3 s=float3(D.x*cs-D.y*sn,D.x*sn+D.y*cs,D.z);
    float low=saturate(D.z*5.);
    // The Milky Way, out of a photograph.
    float2 w=float2(atan2(s.y,s.x)/6.2831853+.5,acos(clamp(s.z,-1.,1.))/1.5707963);
    float3 milk=Texture2DSampleLevel(Way,WaySampler,float2(w.x,min(w.y,.985)),0).rgb;
    o+=milk*milk*float3(1.35,1.3,1.6)*2.2*low*Milk;
    // Sharp stars on the six faces of a box: a few bright ones, many small ones.
    float3 a=abs(s); float2 q; float f;
    if(a.z>=a.x && a.z>=a.y) { q=s.xy/a.z; f=s.z>0.?1.:2.; } else if(a.x>=a.y) { q=s.yz/a.x; f=s.x>0.?3.:4.; } else { q=s.xz/a.y; f=s.y>0.?5.:6.; }
    float px=max(length(fwidth(D))*.75,2.e-4);
    float grid=9.;
    for(int k=0;k<3;k++) {
        float2 g=q*grid,c=floor(g);
        float4 r=frac(sin(float4(dot(c,float2(127.1,311.7)),dot(c,float2(269.5,183.3)),dot(c,float2(419.2,371.9)),dot(c,float2(97.3,157.7)))+f*17.31+k*5.77)*43758.5453);
        float2 v=(g-c-.18-.64*r.xy)/grid;
        float power=k==0?lerp(.35,1.,r.z*r.z)*step(.42,r.w):k==1?lerp(.1,.42,r.z*r.z)*step(.3,r.w):lerp(.03,.13,r.z)*step(.25,r.w);
        float size=px*(k==0?1.25+r.z*.9:1.05);
        float blink=1.+(.12+.5*(1.-low))*sin(T*(1.7+4.*r.x)+r.y*40.);
        float dd=length(v);
        float light=exp(-dd*dd/(size*size));
        // The brightest ones sparkle.
        if(k==0) light+=.1*exp(-dd/(size*3.4))+.35*r.z*exp(-abs(v.x)/(size*.35))*exp(-abs(v.y)/(size*3.2))+.35*r.z*exp(-abs(v.y)/(size*.35))*exp(-abs(v.x)/(size*3.2));
        float3 tint=lerp(float3(1.,.78,.55),float3(.68,.82,1.),saturate(r.y*1.5-.1));
        o+=tint*light*power*blink*low*(1.35-.35*saturate(milk.b*2.));
        grid*=k==0?3.1:2.7;
    }
    // Not through the moon, and hardly beside it.
    float m=dot(D,MoonAt.xyz);
    o*=Stars*(1.-smoothstep(cos(MoonSize*1.05),cos(MoonSize*.98),m))*(1.-.75*pow(saturate(m),90.));
}
return o*Power;""",{"D":look,"T":node("Time"),"Turn":number("Turn",0.),"Stars":dial("Stars"),"Way":thing("Galaxy"),"MoonAt":moon,"MoonSize":number("MoonSize",.05),"Milk":number("Milk",.16),"Power":number("StarPower",.55)})
    moonlit=code("""
float3 o=0; float up=MoonAt.w;
[branch] if(up>.002) {
    float m=dot(D,MoonAt.xyz);
    float3 x=normalize(cross(float3(0,0,1),MoonAt.xyz)),y=cross(MoonAt.xyz,x);
    float2 v=float2(dot(D,x),dot(D,y))/sin(MoonSize);
    float r=length(v);
    float4 face=Texture2DSampleLevel(Face,FaceSampler,saturate(float2(.5-v.x*.5,.5-v.y*.5)),0);
    float disc=m>0.?smoothstep(1.,.985,r):0.;
    o=face.rgb*float3(1.,.965,.88)*disc*Bright*lerp(float3(1.,.5,.24),1.,saturate(MoonAt.z*4.5+.1));
    // A soft ring of light around it.
    float away=acos(clamp(m,-1.,1.))/MoonSize;
    o+=float3(.42,.6,1.)*(1.-disc)*(exp(-max(0.,away-1.)*1.6)*.16+exp(-max(0.,away-1.)*.33)*.05)*Halo;
    o*=up;
}
return o;""",{"D":look,"MoonAt":(moon,"RGBA"),"MoonSize":number("MoonSize",.05),"Face":thing("MoonFace"),"Bright":number("MoonBright",2.4),"Halo":number("MoonHalo",1.)})
    # Curtains of green and purple over the winter village: they hang still in the world, so he can fly towards them.
    aurora=code("""
float3 o=0;
[branch] if(Aurora>.01 && D.z>.03) {
    float3 cam=Cam*1e-5; float2 home=Home.xy;
    float jitter=frac(52.9829189*frac(dot(floor(Parameters.SvPosition.xy)+5.588238*(View.StateFrameIndexMod8),float2(.06711056,.00583715))));
    const int N=30;
    for(int i=0;i<N;i++) {
        float h=(i+jitter)/N; h=h*h*.55+h*.45;
        float t=(5.2+8.*h-cam.z)/D.z;
        float2 p=cam.xy+D.xy*t;
        float2 away=(p-home)/float2(13.,9.);
        float mask=exp(-dot(away,away)*1.1);
        if(mask<.015) continue;
        float2 q=p/34.;
        float2 bend=Texture2DSampleLevel(Plan,PlanSampler,q*.8+T*float2(.0011,-.0007),0).rg-.5;
        float n=Texture2DSampleLevel(Plan,PlanSampler,q*float2(.55,1.1)+bend*.16+T*float2(-.0009,.0004),1).g;
        // Where the soft hills of the map pass one height hangs a curtain: a few heights, a few curtains.
        float fold=min(min(abs(n-.36),abs(n-.52)),abs(n-.67));
        float sheet=exp(-fold*fold*5200.)+.16*exp(-fold*28.);
        float rays=Texture2DSampleLevel(Plan,PlanSampler,p/7.+bend*.9+T*float2(.004,.0025),2).r;
        rays=.35+1.1*rays*rays;
        float foot=smoothstep(0.,.07,h-.06*rays);
        float3 c=lerp(float3(.12,1.,.42),float3(.3,.35,1.),smoothstep(.12,.5,h)); c=lerp(c,float3(.85,.22,.8),smoothstep(.4,.95,h));
        o+=c*sheet*rays*foot*exp(-h*2.7)*mask;
    }
    o*=Aurora*smoothstep(.03,.16,D.z)*(7./N);
}
return o;""",{"D":look,"Cam":node("CameraPositionWS"),"Home":colour("Home",-3,-22,0),"T":node("Time"),"Aurora":number("Aurora",0.),"Plan":thing("SkyPlan")})
    # High ice: feathers and little sheep far above the heaped clouds, first and last to catch the sun.
    ice=code("""
Cut=0.; float3 o=0;
[branch] if(D.z>.012 && Ice.x+Ice.y>.01) {
    float t=9./(D.z+.05);
    float2 p=Cam.xy*1e-5+D.xy*t+Ice.zw;
    float far_=smoothstep(.012,.13,D.z);
    // How fine to read the map follows from the size of a pixel and how slanting he looks, and not from the pixel beside it: inside a branch
    // that one cannot be trusted, and a level too far makes an even haze of the whole layer.
    float lod=clamp(log2(max(10.8/((D.z+.05)*(D.z+.05))*View.ClipToView[1][1]*2.*View.ViewSizeAndInvSize.w,1e-5)*1024./60.)-.3,0.,8.);
    float4 a=Texture2DSampleLevel(Plan,PlanSampler,p/60.,lod),b=Texture2DSampleLevel(Plan,PlanSampler,p/23.+.37,min(lod+1.4,8.));
    float feather=a.b*Ice.x*(.6+.55*b.b);
    float wool=a.a*(.65+.6*b.r),near_=smoothstep(.2,.6,D.z),body=1.;
    // Overhead the little sheep are so large that the map alone makes soft round balls of them: there they get curls.
    [branch] if(near_>.004) {
        float4 c=Texture2DSampleLevel(Plan,PlanSampler,p/7.3+float2(.11,.53),min(lod+2.3,8.)),e=Texture2DSampleLevel(Plan,PlanSampler,float2(p.x*.8+p.y*.6,p.y*.8-p.x*.6)/2.9+float2(.7,.2),min(lod+3.7,8.));
        float rip=c.a*.6+c.r*.4,fine=e.r*.6+e.a*.4,curl=rip*.62+fine*.38-.5;
        wool+=near_*(curl*.62-.05); body=1.+near_*(.55*(rip-.5)+.35*(fine-.5)+.12); feather*=1.+near_*.5*curl;
    }
    float sheep=smoothstep(.2-.06*near_,.95-.12*near_,wool)*Ice.y*body;
    float d=saturate(feather*.8+sheep*.62);
    // The trail of an airliner: thin and sharp behind it, wide and torn further back.
    for(int k=0;k<2;k++) {
        float4 j=k==0?JetA:JetB;
        if(j.w<=0.) continue;
        float2 way=float2(cos(j.z),sin(j.z)),v=Cam.xy*1e-5+D.xy*(9.5/D.z)-j.xy;
        float behind=-dot(v,way),beside=dot(v,float2(-way.y,way.x));
        float wide=.028+.012*behind;
        beside+=(b.g-.5)*.05*behind;
        d=max(d,step(.12,behind)*exp(-beside*beside/(wide*wide))*saturate(1.15-behind/j.w)*lerp(1.,.45+.9*b.r,saturate(behind/14.))*.9);
    }
    d*=far_;
    float m=dot(D,SunAt.xyz);
    float glow=.5+2.6*pow(saturate(m),10.)+7.*pow(saturate(m),130.);
    o=(High*Tone.rgb*glow*.085+Air*.9);
    Cut=d*.92;
}
return o;""",{"D":look,"Cam":node("CameraPositionWS"),"Ice":(colour("Ice",.8,.3,0),"RGBA"),"JetA":(colour("JetA",0,0,0),"RGBA"),"JetB":(colour("JetB",0,0,0),"RGBA"),"Tone":colour("IceTone",1,1,1),
        "SunAt":sun,"High":node("SkyAtmosphereLightIlluminance",light_index=0),"Air":node("SkyAtmosphereViewLuminance"),"Plan":thing("SkyPlan")},3,{"Cut":1})
    whole=code("""
float m=dot(D,SunAt.xyz);
float3 air=Air*Tint.rgb;
// Towards the evening sun the sky glows: gold around it, rose further out, a last blue above.
float low=1.-saturate(D.z*2.1);
float near_=pow(saturate(m*.5+.5),3.);
float lum=dot(Air,float3(.3,.55,.15));
// The evening sky goes over into blue high up, whatever the air itself makes of it: brown and purple are for paintings.
air=lerp(air,lum*Deep.rgb,Deep.a*smoothstep(-.03,.34,D.z)*(1.-.45*near_*low));
air+=Gold.rgb*lum*(near_*low*1.5+pow(saturate(m),24.)*2.2)+Rose.rgb*lum*low*low*(1.1-.7*near_)+Violet.rgb*lum*saturate(D.z*2.2)*(1.-.6*near_);
// The sun itself, larger and softer when it is low.
float away=acos(clamp(m,-1.,1.));
float3 disc=Beam*Orb.rgb*(smoothstep(Orb.w,Orb.w*.9,away)*18.+exp(-max(0.,away-Orb.w)*52.)*.55+exp(-max(0.,away-Orb.w)*13.)*.07)*step(-.04,D.z)*smoothstep(-.045,-.012,SunAt.z);
disc*=1.-saturate(View.RealTimeReflectionCapture);     // the sun lights the land by itself: in the light of the sky it would count twice, and all haze turned to milk
float3 o=(Stars+Moon)*(1.-Cut)+Curtain;
o+=lerp(air,IceLight,Cut)+disc*(1.-.75*Cut);
// The engine lays no mist over its sky: the sea ended white against a dark olive strip. The last degrees above the horizon get the same mist, in the same colour, as thick as it is on the way there (mooi).
o=lerp(o,Far+Veil.rgb,(1.-exp(-Veil.a/max(D.z+.004,.004)))*step(1e-5,Veil.a));
return min(o,60000.);""",{"D":look,"SunAt":sun,"Air":node("SkyAtmosphereViewLuminance"),"Beam":node("SkyAtmosphereLightIlluminance",light_index=0),"Tint":colour("AirTint",1,1,1),"Gold":colour("Gold",0,0,0),"Rose":colour("Rose",0,0,0),
        "Violet":colour("Violet",0,0,0),"Deep":(colour("Deep",.4,.8,2.),"RGBA"),"Orb":(colour("Orb",.02,.02,.02),"RGBA"),"Stars":stars,"Moon":moonlit,"Curtain":aurora,"IceLight":(ice,"return"),"Cut":(ice,"Cut"),"Far":node("SkyAtmosphereDistantLightScatteredLuminance"),"Veil":(colour("Veil",0,0,0),"RGBA")})
    prop(whole,MP.MP_EMISSIVE_COLOR)
    end()
# ------------------------------------------------------------------ the rainbow
# All the colours flow into each other, the sky inside the bow is a little lighter than outside it, and around it stands
# a second, paler one with its colours the other way round. The ring runs from 29 to 57 degrees (IslandWorld.cpp).
if begin("M_Rainbow",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_ADDITIVE,nanite=False):
    mat.set_editor_property("use_translucency_vertex_fog",False)
    bow=code("""
float a=lerp(29.,57.,UV.y);
float2 t=float2((a-39.3)/3.7,(54.2-a)/4.6);
float3 c=0;
for(int i=0;i<2;i++) {
    float x=i==0?t.x:t.y;
    float3 s=float3(smoothstep(.4,.72,x)+.42*exp(-pow((x-.06)/.1,2.)),exp(-pow((x-.53)/.19,2.)),exp(-pow((x-.2)/.17,2.)));
    c+=s*smoothstep(-.06,.12,x)*smoothstep(1.06,.86,x)*(i==0?1.5:.32);
}
c+=float3(.8,.9,1.)*.09*saturate((a-29.)/7.)*smoothstep(41.4,39.6,a);
// Here a shower hangs a little thicker than there.
float along=UV.x*6.2831853;
return c*(.86+.14*sin(along*3.+1.)*sin(along*7.+T*.05))*Glow;""",{"UV":node("TextureCoordinate"),"Glow":number("Glow",1.),"T":node("Time")})
    prop(bow,MP.MP_EMISSIVE_COLOR)
    end()
# ------------------------------------------------------------------ puffs, drops, flames and scraps
# All trails and particles share this picture (PuffArt.py). They are lit by hand: the sun from its side, the sky from above,
# and light that shines through when you look towards the sun. They fade where they touch something, and close to the eye.
FRAME="""
float2 cell=floor(UV*float2(4.,2.)); int kind=int(cell.x+cell.y*4.+.5);
float4 t=Texture2DSample(Tex,TexSampler,UV);
float thin=kind==0?90.:kind==1?50.:kind==2?5.:kind==3?60.:kind==4?2.:kind==5?22.:kind==6?40.:30.;
float room=saturate((Behind-D)/thin)*saturate((D-22.)/(kind==0?140.:55.));
"""
if begin("M_Puff",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_TRANSLUCENT,nanite=False):
    vc=node("VertexColor")
    puff=code(FRAME+"""
float2 lean=t.rg*2.-1.;
float3 dx=ddx(WP),dy=ddy(WP); float2 ux=ddx(UV),uy=ddy(UV);
float turn=ux.x*uy.y-ux.y*uy.x<0.?-1.:1.;
float3 to=normalize(Cam-WP);
float3 n=normalize(normalize((dx*uy.y-dy*ux.y)*turn+1e-6)*lean.x+normalize((dy*ux.x-dx*uy.x)*turn+1e-6)*lean.y+to*sqrt(saturate(1.-dot(lean,lean))));
float face=saturate(dot(n,SunWay.xyz)*.62+.38);
float through=pow(saturate(dot(-to,SunWay.xyz)),5.)*(1.15-t.a);
float3 light=SkyTint.rgb*(.8+.2*n.z)+SunTint.rgb*(face+through);
if(kind==3||kind==6) light=1.5;     // glow, flame, snow and rain bring their own light
// It wears away in tatters, instead of just growing paler.
float gone=(kind==0||kind==1||kind==5||kind==7)?1.-saturate(Fade/.4):0.;
float a=t.a*Fade*lerp(1.,smoothstep(gone*.75-.22,gone*.75+.18,t.b),saturate(gone*1.6));
float3 c=VC*light;
if(kind==2||kind==7) c+=SunTint.rgb*pow(saturate(dot(n,normalize(SunWay.xyz+to))),42.)*(kind==2?7.:3.);
if(kind==4) c*=.75+.7*abs(dot(n,SunWay.xyz));
A=saturate(a*room);
return c;""",{"UV":node("TextureCoordinate",coordinate_index=0),"VC":vc,"Tex":thing("Puffs"),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),
        "Behind":node("SceneDepth"),"D":node("PixelDepth"),"SunWay":dial("SunWay"),"SunTint":dial("SunTint"),"SkyTint":dial("SkyTint"),"Fade":(vc,"A")},3,{"A":1})
    prop((puff,"return"),MP.MP_EMISSIVE_COLOR); prop((puff,"A"),MP.MP_OPACITY)
    end()
if begin("M_Glow",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_ADDITIVE,nanite=False):
    vc=node("VertexColor")
    prop(code(FRAME+"""
float a=t.a*Fade*room;
float3 c=VC*(kind==6?lerp(.7,1.25,t.b):1.);
c=lerp(c,dot(c,.34)*float3(1.05,1.,.92)+.12,pow(saturate(t.a*Fade),2.5)*.55);
return c*a*5.5;""",{"UV":node("TextureCoordinate",coordinate_index=0),"VC":vc,"Fade":(vc,"A"),"Tex":thing("Puffs"),"Behind":node("SceneDepth"),"D":node("PixelDepth")}),MP.MP_EMISSIVE_COLOR)
    end()

# ------------------------------------------------------------------ stars, hoops and arrows
# Polished like a new toy. It shines a little from inside, so it can be found at night, and further off that dies away.
if begin("M_Jewel"):
    tint=colour("Tint",1.,.5,.02)
    glow=code("""
float edge=pow(1.-saturate(dot(N,V)),2.6);
float sweep=pow(saturate(sin(dot(WP,float3(.011,.013,.017))-T*1.7)),46.);
float far_=saturate(D/30000.);
return (Tint*(.16+.5*edge)+lerp(Tint,1.,.6)*sweep*.8)*lerp(1.,.55,Night)*(1.-.65*far_)*Shine;""",{"N":node("PixelNormalWS"),"V":node("CameraVectorWS"),"WP":node("WorldPosition"),"T":node("Time"),"D":node("PixelDepth"),"Night":dial("Night"),"Tint":tint,"Shine":number("Shine",1.)})
    prop(glow,MP.MP_EMISSIVE_COLOR); prop(tint,MP.MP_BASE_COLOR); prop(number("Metallic",.55),MP.MP_METALLIC); prop(number("Roughness",.2),MP.MP_ROUGHNESS)
    end()

# ------------------------------------------------------------------ puddles
# One big sheet laid over the ground around him. Puddles says where they form (the game has the same map and knows when
# he drives through one), Ground how high the ground is, and whether rain can reach it: so never on a roof, a car or a floor indoors.
if fresh("M_Puddle",u.MaterialDomain.MD_DEFERRED_DECAL,blend_mode=u.BlendMode.BLEND_TRANSLUCENT):
    def given(name,other): return node("TextureObjectParameter",parameter_name=name,texture=lib.load_asset(DEST+"/Scenery/"+other),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wet=code("""
float2 m=WP.xy*.01;
float2 g=Texture2DSampleLevel(Ground,GroundSampler,m/144.,0).rg;
float on=g.y*smoothstep(.16,.09,abs(WP.z*.01-g.x))*smoothstep(66.,52.,length(m-Middle.xy));
Lean=float3(0,0,1); Shine=.4; See=0.;
// Along the sea the sand is wet as far as the last wave came: dark, and shining nearest to the water.
[branch] if(g.y<-.02) {
    float z=WP.z*.01,far_=Texture2DSampleLevel(Fine,FineSampler,m/31.,0).r;
    float line_=.05+.2*far_+.05*sin(T*.45+m.x*.07+m.y*.05);
    float soaked=smoothstep(line_+.17,line_+.02,z)*saturate(-g.y)*smoothstep(.5,.25,abs(z-g.x))*smoothstep(66.,52.,length(m-Middle.xy));
    Shine=lerp(.5,.13,smoothstep(line_+.02,line_-.12,z)); See=soaked*.62;
    return float3(.085,.062,.04);
}
if(on<=.003) return float3(0,0,0);
float p=Texture2DSampleLevel(Puddles,PuddlesSampler,m/160.,0).r+(Texture2DSampleLevel(Fine,FineSampler,m/2.3,0).r-.5)*.012;
float deep=p-(1.-Wet*Much);
float water=smoothstep(0.,.022,deep)*on,damp=smoothstep(-.1,.0,deep)*on*Wet;
float2 lean=0;
[branch] if(water>.01) {
"""+RINGS+WADE+"""
}
float2 wind=(Texture2DSampleLevel(Swell,SwellSampler,m/2.1+T*float2(.05,.08),0).rg-.5)*(.02+.1*Wind);
Lean=normalize(float3((lean*.55+wind)*water,1.));
Shine=lerp(.34,.025,water);
See=saturate(max(water*.94,damp*.5));
return lerp(float3(.02,.019,.018),float3(.012,.013,.014),water);""",wade({"WP":node("WorldPosition"),"Middle":colour("Middle",0,0,0),"Much":number("Much",.24),"Wet":dial("Wet"),"Rain":dial("Rain"),"Wind":dial("Wind"),"T":node("Time"),"D":node("PixelDepth"),
        "Ground":given("Ground","Rings"),"Puddles":given("Puddles","Rings"),"Fine":node("TextureObject",texture=lib.load_asset(DEST+"/Scenery/aerial_rocks_02_Diffuse")),
        "Swell":node("TextureObject",texture=lib.load_asset(DEST+"/Scenery/Swell_nor_dx"),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),"Drops":thing("Rings")}),3,{"Lean":3,"Shine":1,"See":1})
    prop((wet,"return"),MP.MP_BASE_COLOR); prop((wet,"Lean"),MP.MP_NORMAL); prop((wet,"Shine"),MP.MP_ROUGHNESS); prop((wet,"See"),MP.MP_OPACITY); prop(number("Specular",.4),MP.MP_SPECULAR)
    end()
u.log("WESTHAVEN_LIGHT_READY")
