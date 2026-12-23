"""The materials of the racetrack, the guiding arrows, the clear sea and everything under it.
The small language to write them in comes from the first half of Nature.py; this file has its
own stamp, so a change here builds only these again."""
import hashlib
from pathlib import Path
HERE=Path(__file__).resolve()
exec(compile(HERE.with_name("Nature.py").read_text(encoding="utf-8").split("# Pictures that changed")[0].replace("HERE=Path(__file__).resolve()",""),"NatureHalf","exec"))
STAMP=hashlib.md5(HERE.read_bytes()).hexdigest()[:12]

TIME="View.GameTime"
def coords(index=0): return node("TextureCoordinate",coordinate_index=index)
def swell(span,x,y,turn=0.):
    p=node("WorldPosition")
    return raw("Swell_nor_dx",code("float2 p=WP.xy/%f+float2(%f,%f)*%s; float s=sin(%f),c=cos(%f); return float3(p.x*c-p.y*s,p.x*s+p.y*c,0);"%(span,x,y,TIME,turn,turn),{"WP":p}))

# ------------------------------------------------------------------ the racetrack
# UV: metres beside the middle, metres along the line. Vertex colour: red and green say where
# the kerbs lie on either side, blue where the cars drive.
if begin("M_Track",nanite=False):
    vc=node("VertexColor")
    p=node("WorldPosition")
    road=code("""
float a=UV.x,v=UV.y,side=abs(a);
float grain=dot(A,float3(.33,.34,.33));
float3 c=float3(.052,.054,.058)*(0.55+1.5*grain)*lerp(.85,1.12,saturate(Broad.r*1.7-.2));
// Where the cars brake and turn the rubber stays behind.
float race=(VC.b-.5)*15.;
float rub=exp(-pow((a-race)/1.7,2.))*(.65+.35*sin(v*.021)*sin(v*.013));
c*=lerp(1.,.5,rub);
Rough=lerp(.82,.6,rub);
// A fresh white line on both sides.
float ink=smoothstep(.17,.11,abs(side-7.16));
c=lerp(c,float3(.72,.72,.7)*(.8+.4*grain),ink);
// Kerbs: red and white teeth, two metres each. Elsewhere a painted strip.
float out_=smoothstep(7.42,7.5,side);
float bend=a<0.?VC.r:VC.g;
float tooth=step(.5,frac(v/4.));
float3 kerb=lerp(float3(.75,.75,.73),float3(.62,.03,.025),tooth)*(.8+.35*grain);
float3 strip=lerp(float3(.06,.2,.075),float3(.1,.1,.105),step(.5,frac(v/40.)))*(.7+.7*grain);
c=lerp(c,lerp(strip,kerb,smoothstep(.25,.6,bend)),out_);
Rough=lerp(Rough,.55,out_);
// Chequers across the start line.
float2 cell=floor(float2(a+7.5,v+.0)/.75);
float start=step(v,2.25)*step(side,7.05);
c=lerp(c,fmod(abs(cell.x+cell.y),2.)<1.?float3(.78,.78,.76):float3(.015,.015,.018),start);
float wet=Wet*(1.-.5*out_);
Rough=lerp(Rough,lerp(.28,.06,Broad.r),wet);
return c*lerp(1.,.55,wet);""",
        {"UV":coords(),"VC":vc,"A":raw("asphalt_02_Diffuse",uv(420)),"Broad":raw("aerial_rocks_02_Diffuse",uv(5200)),"Wet":dial("Wet")},3,{"Rough":1})
    prop((road,"return"),MP.MP_BASE_COLOR)
    prop((road,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return normalize(lerp(float3(N.xy*.8,N.z),float3(0,0,1),Wet*.75));",{"N":raw("asphalt_02_nor_dx",uv(420)),"Wet":dial("Wet")}),MP.MP_NORMAL)
    end()

# ------------------------------------------------------------------ the way there
# Arrows that run ahead over the road. UV: -1 to 1 across, metres along. Alpha fades the ends.
if begin("M_Guide",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_TRANSLUCENT,nanite=False):
    way=code("""
float a=abs(UV.x);
float p=UV.y+a*1.5-T*6.5;
float f=frac(p/4.4);
float w=fwidth(p)/4.4+.012;
// A broad yellow arrowhead with a dark rim, so that it stands out on white lines and on sand too.
float arrow=smoothstep(0.,w,f-.1)*smoothstep(0.,w,.5-f)*smoothstep(.84,.8,a);
float rim=smoothstep(0.,w,f-.04)*smoothstep(0.,w,.56-f)*smoothstep(.93,.88,a);
float path=smoothstep(1.,.9,a)*.2;
float near_=smoothstep(140.,420.,D);
Alpha=saturate(max(max(arrow,rim*.85),path))*Seen*near_;
float3 c=lerp(float3(.006,.016,.06),Tint,arrow/max(.001,max(arrow,max(rim*.85,path))));
return lerp(c,float3(1,.95,.6),arrow*smoothstep(.24,.3,f)*smoothstep(.36,.3,f)*.5)*Power;""",
        {"UV":coords(),"Seen":(node("VertexColor"),"A"),"T":node("Time"),"D":node("PixelDepth"),"Tint":colour("Tint",1.,.6,.0),"Power":number("Power",1.35)},3,{"Alpha":1})
    prop((way,"return"),MP.MP_EMISSIVE_COLOR)
    prop((way,"Alpha"),MP.MP_OPACITY)
    end()

# A pillar of light over the goal: soft at the rim, fading upwards, with rings that climb.
if begin("M_Beacon",two_sided=True,shading=u.MaterialShadingModel.MSM_UNLIT,blend=u.BlendMode.BLEND_ADDITIVE,nanite=False):
    beam=code("""
float h=UV.y;
float face=abs(dot(normalize(N.xy+1e-4),normalize(V.xy+1e-4)));
float soft=pow(face,1.7);
float rings=pow(saturate(sin(h*38.-T*3.4)),6.)*(1.-h)*.9;
return Tint*Power*soft*(pow(1.-h,1.7)*.8+rings*.35);""",
        {"UV":coords(),"N":node("VertexNormalWS"),"V":node("CameraVectorWS"),"T":node("Time"),"Tint":colour("Tint",1.,.72,.1),"Power":number("Power",1.4)})
    prop(beam,MP.MP_EMISSIVE_COLOR)
    end()

# The sea, the pools and everything under water are made in Sea.py; the sky in Light.py.

# Wings of butterflies: the colour of every corner, lit from both sides.
if begin("M_Wing",two_sided=True,shading=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE,nanite=False):
    paint=node("VertexColor")
    prop(paint,MP.MP_BASE_COLOR)
    prop(code("return C*.7;",{"C":paint}),MP.MP_SUBSURFACE_COLOR)
    prop(number("Roughness",.7),MP.MP_ROUGHNESS)
    end()

# ------------------------------------------------------------------ the glass he looks through
# Drops after a dive or in the rain, the wobble under water, and the rush of speed at the edges.
name="M_Lens"
if not lib.does_asset_exist(DEST+"/"+name) or lib.get_metadata_tag(lib.load_asset(DEST+"/"+name),"stamp")!=STAMP:
    if lib.does_asset_exist(DEST+"/"+name): mat=lib.load_asset(DEST+"/"+name); ed.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property("material_domain",u.MaterialDomain.MD_POST_PROCESS)
    places=[x for x in dir(u.BlendableLocation) if "AFTER_TONEMAPPING" in x]
    u.log("TALE lens place %s of %s"%(places,[x for x in dir(u.BlendableLocation) if x.startswith("BL_")]))
    mat.set_editor_property("blendable_location",getattr(u.BlendableLocation,places[0]))
    scene=node("SceneTexture",scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    look=code("""
float2 uv=GetViewportUV(Parameters),size=View.ViewSizeAndInvSize.xy;
float2 aspect=float2(size.x/size.y,1.);
uv+=Under*float2(sin(uv.y*19.+T*1.6)+.5*sin(uv.y*41.-T*2.3),cos(uv.x*aspect.x*15.+T*1.25))*.0022;
float shine=0.;
[branch] if(Wet>.01) {
    for(int k=0;k<3;k++) {
        float scale=5.+k*4.5;
        float2 g=uv*aspect*scale+float2(k*3.7,k*1.3);
        // Big drops run down, small ones stay.
        float2 id=floor(g);
        float3 r=frac(sin(float3(dot(id,float2(127.1,311.7)),dot(id,float2(269.5,183.3)),dot(id,float2(419.2,371.9)))+k*17.)*43758.5453);
        float age=frac(r.z+T*(.11+.13*r.x));
        float2 d=frac(g)-.5-(r.xy-.5)*.46;
        if(k==0) d.y-=(age*age-.4)*.55;
        float big=(.1+.2*r.y)*saturate(Wet*1.5-r.z*.7)*smoothstep(1.,.55,age)*smoothstep(0.,.08,age);
        float m=big>.01?smoothstep(big,big*.45,length(d*float2(1.,k==0?.72:1.))):0.;
        uv-=d*m*(.9/scale)/aspect*1.25;
        shine+=m*saturate(dot(normalize(d+1e-4),float2(-.6,-.8)))*smoothstep(.2,1.,length(d)/max(big,.01))*.22;
    }
}
float2 c=uv-.5;
float ring=saturate(dot(c,c)*3.2-.22);
float3 sum=0.; float steps=1.;
float4 s0=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(uv),14),14,false);
sum=s0.rgb;
[branch] if(Rush*ring>.004) {
    for(int j=1;j<7;j++) {
        float2 q=.5+c*(1.-Rush*ring*.055*j);
        sum+=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(q),14),14,false).rgb; steps+=1.;
    }
}
float3 o=sum/steps+shine;
o=lerp(o,Tint,saturate(Cover));
return o;""",
        {"Scene":(scene,"Color"),"T":node("Time"),"Under":number("Under",0.),"Wet":number("Wet",0.),"Rush":number("Rush",0.),"Cover":number("Cover",0.),"Tint":colour("Tint",1,1,1)})
    prop(look,MP.MP_EMISSIVE_COLOR)
    end()
u.log("WESTHAVEN_TALE_READY")
