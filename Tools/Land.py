"""The land itself: the ground with its sixteen surfaces, everything that grows, stones and falling water.

Pictures come from Art/Ground (Tools/GroundArt.py, NoiseArt.py) and models from Art/Land (Tools/nature/build.py).
A material is built again only when its own recipe changed. Runs after Nature.py and Tale.py.
"""
import hashlib,inspect
from pathlib import Path
import unreal as u

HERE=Path(__file__).resolve()
ART=HERE.parents[1]/"Art"
DEST="/Game/Land"
ISLAND="/Game/Island"
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
MP=u.MaterialProperty
OUT={1:u.CustomMaterialOutputType.CMOT_FLOAT1,2:u.CustomMaterialOutputType.CMOT_FLOAT2,3:u.CustomMaterialOutputType.CMOT_FLOAT3,4:u.CustomMaterialOutputType.CMOT_FLOAT4}
lib.make_directory(DEST)
mat=None


def digest(*files):
    h=hashlib.md5()
    for f in files: h.update(Path(f).read_bytes())
    return h.hexdigest()[:12]


# ------------------------------------------------------------------ pictures
def picture(file,name=None,folder="Sheets",srgb=False,masks=False,normal=False,size=0,tiled=True):
    name=name or Path(file).stem
    path="%s/%s/%s"%(DEST,folder,name)
    mark=digest(file)+("s" if srgb else "l")+str(size)
    if lib.does_asset_exist(path):
        tex=lib.load_asset(path)
        if lib.get_metadata_tag(tex,"stamp")==mark: return tex
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path="%s/%s"%(DEST,folder),destination_name=name,automated=True,replace_existing=True,save=False).items(): task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("import "+str(file))
    tex.set_editor_property("srgb",srgb)
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP if normal else u.TextureCompressionSettings.TC_BC7)
    if size: tex.set_editor_property("max_texture_size",size)
    lib.set_metadata_tag(tex,"stamp",mark)
    if not lib.save_loaded_asset(tex,False): raise RuntimeError(path)
    return tex


def pile(name,files,srgb):
    """Sixteen pictures in one: the ground picks three of them for every spot."""
    path=DEST+"/"+name
    mark=digest(*files)+"-2"; array=None       # -2: arrays from before 23 December 12:45 can hold old pictures under a new stamp, see below
    if lib.does_asset_exist(path):
        array=lib.load_asset(path)
        if lib.get_metadata_tag(array,"stamp")==mark: return array
    parts=[picture(f,folder="Sources",srgb=srgb) for f in files]
    # The one that is there gets other pictures: throwing it away fails as long as a material uses it.
    if not array: array=tools.create_asset(name,DEST,u.Texture2DArray,u.Texture2DArrayFactory())
    # The pictures were imported again under the same names: to the engine the list is then the same list, and the array silently keeps its OLD content. First another list, then the real one.
    array.set_editor_property("source_textures",parts[:1])
    array.set_editor_property("source_textures",parts)
    array.set_editor_property("srgb",srgb)
    array.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_BC7)
    array.set_editor_property("address_x",u.TextureAddress.TA_WRAP); array.set_editor_property("address_y",u.TextureAddress.TA_WRAP)
    array.set_editor_property("source_textures",parts)
    lib.set_metadata_tag(array,"stamp",mark)
    if not lib.save_loaded_asset(array,False): raise RuntimeError(path)
    u.log("LAND pile %s %d"%(name,len(parts)))
    return array


# ------------------------------------------------------------------ what moves the plants: he, and where the lens is
SHARED="8f70c4c723cbabcde0588764dfa1da23"      # change it only together with every copy
def dials():
    path=DEST+"/MPC_Land"
    item=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset("MPC_Land",DEST,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
    rows=list(item.get_editor_property("vector_parameters")); there=[str(e.get_editor_property("parameter_name")) for e in rows]
    if "ShakeB" in there:      # a material holds on to a collection by an inner key, not by name: made with another copy of it, all that grows was black in the joint game (23 December)
        file=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))/"Land/MPC_Land.uasset"
        if hashlib.md5(file.read_bytes()).hexdigest()!=SHARED: raise RuntimeError("MPC_Land is not the one we share: copy Content/Land/MPC_Land.uasset of natuur-noord first")
        return item
    for name in [n for n in ("Him","Eye","ShakeA","ShakeB") if n not in there]:       # metres; the last number of Him is how tall what he sits in is, of Eye 1 when the lens is his own
        e=u.CollectionVectorParameter(); e.set_editor_property("parameter_name",name); e.set_editor_property("default_value",u.LinearColor(0,0,-9000,0)); rows.append(e)
    item.set_editor_property("vector_parameters",rows)
    if not lib.save_loaded_asset(item): raise RuntimeError(path)
    return item


LANDDIALS=dials()
SKY=lib.load_asset(ISLAND+"/MPC_Sky")


# ------------------------------------------------------------------ building materials
def node(kind,**props):
    n=ed.create_material_expression(mat,getattr(u,"MaterialExpression"+kind),-600,0)
    for k,v in props.items(): n.set_editor_property(k,v)
    return n
def link(a,b,slot):
    out=""
    if isinstance(a,tuple): a,out=a
    if not ed.connect_material_expressions(a,out,b,slot): raise RuntimeError("%s: input %s"%(mat.get_name(),slot))
def prop(a,slot):
    out=""
    if isinstance(a,tuple): a,out=a
    if not ed.connect_material_property(a,out,slot): raise RuntimeError("%s: property %s"%(mat.get_name(),slot))
def code(text,inputs,width=3,extra=None):
    if "Climate.Sample" in text and "Climate" not in inputs: inputs=dict(inputs,Climate=sheet(CLIMATE,"Climate"))
    n=node("Custom",code=text,output_type=OUT[width])
    entries=[]
    for name in inputs:
        e=u.CustomInput(); e.set_editor_property("input_name",name); entries.append(e)
    n.set_editor_property("inputs",entries)
    if extra:
        more=[]
        for name,size in extra.items():
            o=u.CustomOutput(); o.set_editor_property("output_name",name); o.set_editor_property("output_type",OUT[size]); more.append(o)
        n.set_editor_property("additional_outputs",more)
    for name,source in inputs.items(): link(source,n,name)
    return n
def number(name,value): return node("ScalarParameter",parameter_name=name,default_value=value)
def colour(name,r,g,b,a=1.): return node("VectorParameter",parameter_name=name,default_value=u.LinearColor(r,g,b,a))
def dial(name): return node("CollectionParameter",collection=SKY,parameter_name=name)
def spot(name): return node("CollectionParameter",collection=LANDDIALS,parameter_name=name)
def sheet(tex,name=None):
    """A picture as a thing the shader code reads itself."""
    kind=u.MaterialSamplerType.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    if tex.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_NORMALMAP: kind=u.MaterialSamplerType.SAMPLERTYPE_NORMAL
    n=node("TextureObjectParameter" if name else "TextureObject",texture=tex)
    if name: n.set_editor_property("parameter_name",name)
    n.set_editor_property("sampler_type",kind)
    return n


# Names in Saved/again.txt are made again once, whatever their stamp says (when what they were made with was wrong).
AGAIN=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"again.txt"
FORCED=AGAIN.read_text().split() if AGAIN.exists() else []
RECIPES=[]
def recipe(name,where=ISLAND,uses=(),helpers=(),**looks):
    """The function under this builds the material `name`; again only when it, or what it uses, changed."""
    def take(make):
        def run():
            global mat
            text=inspect.getsource(make)+"".join(h if isinstance(h,str) else inspect.getsource(h) for h in helpers)+repr(looks)+repr(uses)
            mark=hashlib.md5(text.encode()).hexdigest()[:12]
            path=where+"/"+name
            if lib.does_asset_exist(path):
                mat=lib.load_asset(path)
                if lib.get_metadata_tag(mat,"stamp")==mark and name not in FORCED: return
                if name in FORCED: FORCED.remove(name)
                ed.delete_all_material_expressions(mat)
            else: mat=tools.create_asset(name,where,u.Material,u.MaterialFactoryNew())
            settings=dict(two_sided=False,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,blend_mode=u.BlendMode.BLEND_OPAQUE,tangent_space_normal=True); settings.update(looks)
            for k,v in settings.items(): mat.set_editor_property(k,v)
            for use in uses: ed.set_base_material_usage(mat,getattr(u.MaterialUsage,"MATUSAGE_"+use))
            make()
            ed.recompile_material(mat)
            lib.set_metadata_tag(mat,"stamp",mark)
            if not lib.save_loaded_asset(mat,False): raise RuntimeError(name)
            u.log("LAND "+name)
        RECIPES.append((name,run)); return run
    return take


GROWS=("INSTANCED_STATIC_MESHES","NANITE")
SKIP=("boulder_a","coastrock_a","roots_a")      # downloaded, looked at, not good enough
GROUND=ART/"Ground"
NOISE=picture(GROUND/"Noise.png",folder="Sheets")
# 0..15 the old ones, 16..21 of natuur-noord, 22..27 of natuur-zuid; what is not there yet is rock, so that the numbers stay the same.
FLOORS=28
def floor(i,part): f=GROUND/("G%02d_%s.png"%(i,part)); return f if f.exists() else GROUND/("G10_%s.png"%part)
LAYERS_A=pile("TA_Ground",[floor(i,"A") for i in range(FLOORS)],True)
LAYERS_B=pile("TA_GroundN",[floor(i,"B") for i in range(FLOORS)],False)
def blank(name,r,g,b,a):
    """A tiny picture that the game replaces when it starts."""
    path=DEST+"/Sheets/"+name
    if lib.does_asset_exist(path): return lib.load_asset(path)
    import struct,zlib,tempfile
    raw=b"".join(b"\0"+bytes((r,g,b,a))*4 for _ in range(4))
    chunk=lambda k,d: struct.pack(">I",len(d))+k+d+struct.pack(">I",zlib.crc32(k+d))
    f=Path(tempfile.gettempdir())/(name+".png")
    f.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",4,4,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw))+chunk(b"IEND",b""))
    return picture(f,name)
LANDMAP=blank("T_LandMap",255,0,0,0)       # R how far from the nearest road or floor, G woods, B wet, A field
TRAIL=blank("T_Trail",128,128,0,0)         # what went by: RG which way, B how flat, A how deep in sand or snow
CLIMATE=blank("T_Climate",1,1,0,255)       # every 10 m: R the kind of country (and 32 x what the sea floor is), G the one it borders on, B how much of that, A from how high there is snow
SOILS=blank("T_Soils",1,1,1,1)             # a column for each kind of country, what lies there: flora::Soil (IslandGrowth.cpp, MapLand)


# How much snow belongs here, 0 at its lowest edge and 1 where all is white: `belt`, from the height in the picture of the climate (its alpha). On a mountain that takes 62 metres of height;
# where two kinds of country meet, the line drops hundreds of metres within a few steps, and there it takes seventy metres of ground (mooi). Give it `spot_` (metres) and `tall_`.
SNOWAT="""float belt; { float2 su=(spot_+float2(6405.,4905.))/float2(12810.,9810.); float s0=Climate.SampleLevel(ClimateSampler,su,0).a, sx=Climate.SampleLevel(ClimateSampler,su+float2(25./12810.,0.),0).a, sy=Climate.SampleLevel(ClimateSampler,su+float2(0.,25./9810.),0).a;
belt=.5+(tall_-(s0*900.-100.)-31.)/max(62.,length(float2(sx-s0,sy-s0))*2520.); }
"""

# What glitters in low sun (mooi): one grain in so many is a small mirror that leans its own way. Grains of a centimetre close by, larger further on, never smaller than what the screen can show.
# Needs WP, Cam and N0; gives `grain_` (0 or 1) and `lean_`; `dew_` is how much dew there is by the height of the sun: from sunrise until it stands 25 degrees up, only in the morning (it rises at -112 degrees).
GLITTER="""float grain_; float3 lean_; float dew_; { float3 sun_=View.AtmosphereLightDirection[0].xyz;
dew_=smoothstep(-.02,.05,sun_.z)*smoothstep(.46,.20,sun_.z)*smoothstep(.10,.30,dot(sun_.xy,float2(-.375,-.927)))*smoothstep(.3,.05,Snow);
float wide_=.011*exp2(max(0.,ceil(log2(length(Cam-WP)*.0000155/.011)))); float2 at_=WP.xy*.01/wide_+WP.z*.37, cell_=floor(at_); float2 h_=cell_-1024.*floor(cell_/1024.);
float3 dice_=frac(sin(float3(dot(h_,float2(127.1,311.7)),dot(h_,float2(269.5,183.3)),dot(h_,float2(419.2,371.9))))*4375.85453);
grain_=step(.90,dice_.z)*smoothstep(.55,.35,length(at_-cell_-.5)); lean_=float3(dice_.xy-.5,0.)*1.05; }
"""

# Where the volcano stands now (IslandSites.inl).
import re as _re
VOLCANO="%s,%s"%_re.search(r'"vulkaan",(?:[-0-9. ]+,){5}\s*([-0-9.]+),([-0-9.]+)',(HERE.parents[1]/"Source/Eiland/IslandSites.inl").read_text(encoding="utf-8")).groups()

# Where the picture of what went by lies: a square of 128 m that wraps round, only good near him.
TRACK="""
float4 track=Trail.SampleLevel(TrailSampler,WP.xy/12800.,0);
float inside=saturate((61.-max(abs(WP.x*.01-Him.x),abs(WP.y*.01-Him.y)))/4.);
track.ba*=inside;"""

# ------------------------------------------------------------------ the ground
# Vertex colour: red bare rock, green a soft shade, blue beach. The second set of coordinates
# carries the kind of country: x snow, y dry and sandy.
ROLL="""
// A front of wind over the land: every 110 metres one, at 9 m/s, not everywhere as hard. The same as drift::Gust.
float roll; { float t9=View.GameTime, al=dot(WP.xy*.01,float2(.911,.412)), ac=dot(WP.xy*.01,float2(-.412,.911)), ph=frac((al-t9*9.+9.*sin(ac*.045+t9*.07))/110.);
roll=smoothstep(1.,.86,ph)*smoothstep(.15,.86,ph)*smoothstep(.25,.8,.5+.5*sin(al*.0031+t9*.05)*sin(ac*.0047-t9*.03)); }
"""
@recipe("M_Meadow",two_sided=True,tangent_space_normal=False,helpers=(TRACK,VOLCANO,ROLL,SNOWAT,GLITTER))
def meadow():
    p=node("WorldPosition")
    common=dict(Drifts=number("Drifts",.5),TA=sheet(LAYERS_A),TB=sheet(LAYERS_B),Noise=sheet(NOISE),Map=sheet(LANDMAP,"Map"),Trail=sheet(TRAIL,"Trail"),Climate=sheet(CLIMATE,"Climate"),Soils=sheet(SOILS,"Soils"),
        VC=(node("VertexColor"),""),Land=node("TextureCoordinate",coordinate_index=1),WP=p,N=node("VertexNormalWS"),Cam=node("CameraPositionWS"),Him=(spot("Him"),""),
        Wet=dial("Wet"),Snow=dial("Snow"),Night=dial("Night"))
    ground=code(TRACK+"""
float3 M=WP*.01; float3 N0=normalize(N);
float dist=length(Cam-WP)*.01;
float4 a1=Noise.Sample(NoiseSampler,M.xy/29.), a2=Noise.Sample(NoiseSampler,float2(M.y,-M.x)/171.+.37), a3=Noise.Sample(NoiseSampler,M.xy/1130.+.11);
float near=a1.r, fine=a1.a, mid=a2.g, wide=a3.r;
float steep=1.-saturate(N0.z);
// On a wall the noise has to change with the height too: laid from above alone it is the same from foot to top, and the two rocks stood side by side in ruled strips.
float4 a4=Noise.Sample(NoiseSampler,M.xy/170.+M.z*float2(.0078,.0089)+.21); float upright=smoothstep(.18,.42,steep);
float seam=lerp(a2.b*.5+a3.g*.5,a4.b*.62+a4.g*.38,upright);
float4 map=Map.SampleLevel(MapSampler,M.xy/float2(13568.,10496.)+.5,0);
float road=map.r*16.-4.+(near-.5)*1.1+(fine-.5)*.7;      // metres from the edge of the verge; the asphalt begins at -1.6
float wood=saturate(map.g*1.15+(near-.5)*.5*step(.02,map.g)), field=smoothstep(.86,1.,map.a), damp=saturate(map.a*1.38)*(1.-field), wild=map.b+(near-.5)*.22+(fine-.5)*.10;

// ---- in what kind of country this is: the two that count most here, and how much there is of the second. The border wanders and has tongues; nowhere is it a line.
float2 cell=(M.xy+(float2(a2.r,a2.b)-.5)*46.+(float2(near,fine)-.5)*5.+float2(6400.,4900.))/10.; int2 c0=int2(floor(cell)); float2 cf=cell-c0;
// Of everything the four points round here hold together the largest two count, each less what the third one has. So nothing jumps: where second and third change places their part is
// nothing, where first and second change places it is a half, and the noise turns its sign with them. (It was the one nearest point: straight strips and corners where three kinds meet. vorm)
int first=0,second=0; bool mud=false; int id_[8]; float am_[8];
{ float4 q=Climate.Load(int3(clamp(c0+int2(cf+.5),int2(0,0),int2(1280,980)),0)); int q0=int(q.r*255.+.5); mud=(q0&31)==0 && (q0>>5)==5; }      // mud: a sea floor that falls dry (natuur-noord)
[unroll] for(int cy=0;cy<2;cy++) [unroll] for(int cx=0;cx<2;cx++) {
    float4 q=Climate.Load(int3(clamp(c0+int2(cx,cy),int2(0,0),int2(1280,980)),0)); float at=(cx?cf.x:1.-cf.x)*(cy?cf.y:1.-cf.y), part=q.b*.5; int k7=(cy*2+cx)*2;
    id_[k7]=int(q.r*255.+.5)&31; am_[k7]=at*(1.-part); id_[k7+1]=int(q.g*255.+.5)&31; am_[k7+1]=at*part;
}
float m1=-1.,m2=-1.,m3=0.; first=id_[0]; second=id_[0];
[unroll] for(int k8=0;k8<8;k8++) {
    float all_=0.; bool seen=false; [unroll] for(int k9=0;k9<8;k9++) if(id_[k9]==id_[k8]) { all_+=am_[k9]; if(k9<k8) seen=true; }
    if(!seen) { if(all_>m1) { m3=max(m3,m2); m2=m1; second=m1<0.?id_[k8]:first; m1=all_; first=id_[k8]; } else if(all_>m2) { m3=max(m3,m2); m2=all_; second=id_[k8]; } else m3=max(m3,all_); }
}
m3=max(m3,0.); m2=max(m2,m3); float share_=(m2-m3)/max(.01,m1+m2-2.*m3);
float other=second==first?0.:smoothstep(.28,.72,share_+((near-.5)*.40+(a2.g-.5)*.36+(fine-.5)*.24)*(first<second?1.:-1.)*saturate(share_*5.));
// What lies there: a column of the little table for each of the two (flora::Soil).
#define SOIL(b,r) Soils.Load(int3(b,r,0))
float4 s0a=SOIL(first,0)*255.,s1a=SOIL(first,1)*255.,s2a=SOIL(first,2),s0b=SOIL(second,0)*255.,s1b=SOIL(second,1)*255.,s2b=SOIL(second,2);
if(mud && first==0) { s0a=18.; s1a.x=18.; s1a.w=18.; s2a=float4(0.,0.,0.,0.); }
if(mud && second==0) { s0b=18.; s1b.x=18.; s1b.w=18.; s2b=float4(0.,0.,0.,0.); }
float4 kind=lerp(s2a,s2b,other);                       // how much in patches, may there be a lawn, moss under the trees, does turf hold on flat rock
float lush=kind.z;
float cliff=smoothstep(.34,.50,steep+(near-.5)*.12);
float shore=smoothstep(.3,.62,VC.b+(near-.5)*.30+(fine-.5)*.12)*(1.-cliff);
float beach=shore*smoothstep(14.,3.,M.z);

// ---- what lies where. First nine things every kind of country has one of its own for: 0 its floor, 1 what lies there in patches, 2 under trees, 3 where it is wet, 4 bare earth,
// 5 and 6 the two rocks, 7 the sand of its beaches, 8 a finer one; then what is the same everywhere: 9 lawn, 10 moss, 11 gravel, 12 ploughed earth, 13 snow. Every line covers a part of what was there.
#define PARTS 14
float w[PARTS]; for(int k0=0;k0<PARTS;k0++) w[k0]=0.;
#define LAY(i,much) { float q=saturate(much); [unroll] for(int k=0;k<PARTS;k++) w[k]*=1.-q; w[i]+=q; }
w[0]=1.;
LAY(1,smoothstep(1.02-kind.x,1.30-kind.x,a2.r*.62+near*.26+a3.b*.34)*.92*smoothstep(1.,5.,road))
// Where the floor is that of a wood (leaves, needles, mud) but no tree stands, light comes in and grass grows: a glade. Without this every cleared piece lay there as a brown field (mooi).
#define WOODS(q) (abs(q-4.)<.5||abs(q-5.)<.5||abs(q-6.)<.5||abs(q-25.)<.5?1.:0.)
float glade=lerp(WOODS(s0a.x),WOODS(s0b.x),other)*smoothstep(.36,.03,map.g+(near-.5)*.36+(fine-.5)*.14)*smoothstep(.22,.44,a2.r*.5+near*.3+a3.b*.2+.10);
LAY(9,glade*.92*(mud?0.:1.))
// Not one even lawn in there: cushions of moss, and the litter of the wood that blew in (natuur-noord).
LAY(10,glade*smoothstep(.52,.66,a1.g*.55+near*.45)*.72*(mud?0.:1.))
LAY(0,glade*smoothstep(.54,.70,a2.g*.50+a1.g*.22+(1.-near)*.28)*.78*(mud?0.:1.))
float tidy=smoothstep(.56,.32,wild)*max(kind.y,step(.2,kind.y)*smoothstep(.12,.04,map.b)*.95);      // the verge of a road is a lawn in a wood and a jungle too (eilanden)
// Narrow paths that sheep, deer and horses keep open in the open country of the north (natuur-noord; the same lines as noord::Track in IslandNoordHart.cpp: there nothing grows). Two families of long bent lines that meet and split.
float path=0.; { float gone=first==9?-.75:first==10?-.4:first==16?-.35:first==1||first==2?-.2:first==15?-.1:first==13?0.:first==3?.1:9.;
[branch] if(gone<8. && !mud) { float2 m=M.xy; float p1=m.y*.017+.3,q1=m.x*.011-m.y*.023,r1=m.y*.061+m.x*.02,p2=m.x*.015+2.,q2=m.y*.012+m.x*.019,r2=m.x*.057-m.y*.013;
    float u=m.x*.030+m.y*.012+1.9*sin(p1)+1.1*sin(q1)+.28*sin(r1),v=m.y*.027-m.x*.010+2.*sin(p2)+.9*sin(q2)+.28*sin(r2);
    float2 du=float2(.030+.0121*cos(q1)+.0056*cos(r1),.012+.0323*cos(p1)-.0253*cos(q1)+.01708*cos(r1)),dv=float2(-.010+.030*cos(p2)+.0171*cos(q2)+.01596*cos(r2),.027+.0108*cos(q2)-.00364*cos(r2));
    float ga=sin(m.x*.0083+1.7*sin(m.y*.0061))+.6*sin(m.y*.0117+1.),gb=sin(m.y*.0079+1.6*sin(m.x*.0067+2.))+.6*sin(m.x*.0109);
    float off=min(abs(sin(u))/max(length(du),.018)+1.5*smoothstep(gone+.3,gone,ga),abs(sin(v))/max(length(dv),.018)+1.5*smoothstep(gone+.4,gone+.1,gb))+(near-.5)*.34+(fine-.5)*.22, soft=.13+dist*.0026;
    path=smoothstep(.40+soft,.40-soft,off)*smoothstep(.24,.13,steep)*(1.-field)*(1.-tidy)*smoothstep(-.2,1.,road); } }
LAY(9,tidy)
LAY(12,field)
LAY(3,damp*smoothstep(.3,.7,fine*.5+near*.5)*.85)
LAY(2,smoothstep(.22,.62,wood)*lerp(.25,1.,smoothstep(.40,.56,a2.b*.7+near*.3)))
LAY(10,smoothstep(.25,.6,wood)*smoothstep(.52,.36,a2.b*.7+near*.3)*.75*lush)
LAY(2,smoothstep(.62,.9,wood*.72+mid*.42)*.8*step(.05,map.g))
LAY(10,smoothstep(.60,.80,a1.g)*smoothstep(.3,.6,wood)*.85*lush)
// Woods and grass hold their ground: roots keep earth and leaves on a slope of thirty-five degrees, and also high up as long as trees or turf stand there. Without this every wood on a hill and everything
// above two hundred metres lay on gravel (natuur-noord). The rock comes through in some places, as it does in the mountains. 1 meadow, 2 wood, 3 pines, 9 heath, 10 blossom, 13 giants, 16 steppe.
#define HELD(k) ((k)==1||(k)==2||(k)==3||(k)==9||(k)==10||(k)==13||(k)==16?1.:0.)
float held=lerp(HELD(first),HELD(second),other)*(mud?0.:1.)*(1.-.75*smoothstep(.60,.76,a2.b*.55+mid*.45));
LAY(4,smoothstep(.13+.13*held,.24+.15*held,steep+(near-.5)*.10+(fine-.5)*.05)*.8)
LAY(4,path*.94)
LAY(4,smoothstep(.45,-.35,road)*.9)
LAY(11,smoothstep(-.35,-1.05,road)*.85*(1.-field))
float bare=lerp(VC.r,min(VC.r,steep*1.55+.03),held)+(near-.5)*.16+(a2.g-.5)*.10;
LAY(11,smoothstep(.30,.46,bare)*kind.w)
float stone=smoothstep(.40,.58,bare+(fine-.5)*.05);
float flatrock=smoothstep(.30,.16,steep);
LAY(5,stone)
LAY(6,stone*smoothstep(.36,.64,seam))
LAY(11,stone*flatrock*.75*kind.w)
LAY(0,stone*flatrock*smoothstep(260.,170.,M.z+60.*(mid-.5))*smoothstep(.45,.62,near)*.85)
LAY(8,shore)
LAY(7,beach*smoothstep(.42,.60,a2.g))
LAY(7,shore*(1.-beach)*smoothstep(.55,.7,a2.g)*.5)
// Whatever it is made of, a wall is rock.
LAY(5,cliff)
// Blue ice hangs only in the gullies of a wall, in narrow curtains; over half of every cliff it looked like the floor of a swimming pool (mooi).
float icy=lerp(step(abs(s1a.z-16.),.5),step(abs(s1b.z-16.),.5),other);
LAY(6,cliff*smoothstep(.38+.15*icy,.64+.06*icy,seam+icy*(near-.5)*.10))
// Snow: from the height where it is cold enough, and what falls from the sky. On the steep it does not hold.
// Where two kinds of country meet the line drops hundreds of metres within a few steps: there the snow runs out over seventy metres of ground, in tongues and loose patches, longest on the side away from the sun (mooi).
float2 spot_=M.xy+(float2(a2.r,a2.b)-.5)*64.+(float2(near,fine)-.5)*9.; float tall_=M.z;
"""+SNOWAT+"""belt-=N0.y*.16*step(0.,M.z);
float high=smoothstep(.40,.56,belt+(near-.5)*.34+(mid-.5)*.30+(fine-.5)*.16);
float flat_=smoothstep(.45,.8,N0.z+(near-.5)*.25);
// Just under the snow little grows: turf that lies flat, brown earth and loose stones.
float scree=smoothstep(.02,.40,belt+(mid-.5)*.5)*(1.-tidy)*(1.-field)*step(0.,M.z)*smoothstep(-.2,1.,road);
LAY(4,scree*smoothstep(.58,.36,a2.b*.6+near*.4)*.7)
LAY(11,scree*smoothstep(.44,.62,near*.5+a2.g*.5)*.8)
float white=max(high*smoothstep(.42,.70,N0.z+(near-.5)*.22+(fine-.5)*.1),saturate(Snow*1.25-.12+(near-.5)*.5*step(.01,Snow))*flat_)*step(0.,M.z);
// Where the wind sweeps the flat snow away old blue ice lies bare, in long tongues (natuur-noord; 4 = the white land). What falls now covers it again.
float swept=(mud?0.:1.)*smoothstep(.55,.95,(first==4?1.-other:0.)+(second==4 && second!=first?other:0.))*smoothstep(.60,.68,a2.r*.5+mid*.36+near*.14)*smoothstep(.13,.06,steep)*smoothstep(1.2,2.4,M.z)*(1.-saturate(Snow*1.6));
LAY(6,swept*smoothstep(.24,.40,near*.55+a2.g*.45))      // the ice itself: the loose stones of just under the snow lay over it, and penguin land got brown patches (mooi)
white*=1.-.94*swept;
LAY(13,white)
// Under water: ripples of sand, with stones between them.
float below=saturate(-M.z/.7-.1);
LAY(7,below*(1.-cliff))
LAY(11,below*smoothstep(.10,.20,steep)*(1.-cliff))
LAY(5,below*smoothstep(.17,.30,steep+(near-.5)*.08))              // sand does not lie on a steep slope: laid from above it was drawn out into stripes

// ---- the three that count most, out of what both kinds of country have
static const int Same[5]={0,3,7,4,12};
int pic_[23]; float much_[23]; float3 dye[23];
{
    int pa[9]={int(s0a.x+.5),int(s0a.y+.5),int(s0a.z+.5),int(s0a.w+.5),int(s1a.x+.5),int(s1a.y+.5),int(s1a.z+.5),int(s1a.w+.5),int(s1a.w+.5)==8?9:int(s1a.w+.5)};
    int pb[9]={int(s0b.x+.5),int(s0b.y+.5),int(s0b.z+.5),int(s0b.w+.5),int(s1b.x+.5),int(s1b.y+.5),int(s1b.z+.5),int(s1b.w+.5),int(s1b.w+.5)==8?9:int(s1b.w+.5)};
    float3 ga=SOIL(first,3).rgb*2.,da=SOIL(first,4).rgb*2.,ra=SOIL(first,5).rgb*2.,ba=SOIL(first,6).rgb*2., gb=SOIL(second,3).rgb*2.,db=SOIL(second,4).rgb*2.,rb=SOIL(second,5).rgb*2.,bb=SOIL(second,6).rgb*2.;
    if(mud && first==0) { ga=1.; da=1.; ba=1.; }
    if(mud && second==0) { gb=1.; db=1.; bb=1.; }
    [unroll] for(int k5=0;k5<9;k5++) {
        pic_[k5]=pa[k5]; much_[k5]=w[k5]*(1.-other); dye[k5]=k5<2?ga:k5<5?da:k5<7?ra:ba;
        pic_[k5+9]=pb[k5]; much_[k5+9]=w[k5]*other; dye[k5+9]=k5<2?gb:k5<5?db:k5<7?rb:bb;
    }
    [unroll] for(int k6=0;k6<5;k6++) { pic_[18+k6]=Same[k6]; much_[18+k6]=w[9+k6]; dye[18+k6]=k6==2?lerp(ra,rb,other):k6<2?lerp(ga,gb,other):1.; }
}
int id[3]={0,0,0}; float top[3]={0.,0.,0.}; float3 dip[3]={float3(1,1,1),float3(1,1,1),float3(1,1,1)};
[unroll] for(int k1=0;k1<23;k1++) {
    float v=much_[k1];
    if(v>top[0]) { top[2]=top[1]; id[2]=id[1]; dip[2]=dip[1]; top[1]=top[0]; id[1]=id[0]; dip[1]=dip[0]; top[0]=v; id[0]=pic_[k1]; dip[0]=dye[k1]; }
    else if(v>top[1]) { top[2]=top[1]; id[2]=id[1]; dip[2]=dip[1]; top[1]=v; id[1]=pic_[k1]; dip[1]=dye[k1]; }
    else if(v>top[2]) { top[2]=v; id[2]=pic_[k1]; dip[2]=dye[k1]; }
}
// For every picture: metres across, how deep its relief is, and what it is: 1 green, 2 rock, 4 loose (a wheel sinks in), 8 sand, 16 stands up as a wall.
//                               0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15  16  17  18  19  20  21  22  23  24  25  26  27
static const float Tile[28]={2.1,2.6,3.1,2.2,2.9,2.6,3.3,3.6,3.9,3.1,21.,7.5,4.2,4.4,8.5,7.,6.,2.7,4.6,5.2,2.6,2.2,4.8,2.8,6.5,3.6,4.4,9.};
static const float Bump[28]={.8,.9,.9,1.,1.,1.,1.,1.1,1.0,.9,1.35,1.3,.8,1.1,1.3,1.35,.7,1.,.9,1.2,1.,1.1,1.1,1.1,1.3,1.,1.2,1.3};
static const int Is[28]={1,1,1,1,4,4,4,2,12,12,18,18,4,12,18,18,18,1,4,2,1,1,4,1,18,4,4,18};
// Farther away every tile is laid larger, so there is no row of equal tiles from any height.
float lod=max(0.,log2(max(1.,dist)/26.)*.5+(a2.r-.5)*.9);
float l0=floor(lod), lf=smoothstep(.36,.64,frac(lod)); lf=lf<.03?0.:lf>.97?1.:lf;
float3 dx=ddx(M), dy=ddy(M);
// How steep this face itself is. On a sharp ridge the smooth normal still points up while the face already falls away: laid from above the picture was drawn out into hairs there.
float3 face=cross(dx,dy); float facing=length(face); face=facing>1e-14?face/facing:N0; float sheer=1.-abs(face.z);
float2 an=abs(sheer>steep+.1?face.xy:N0.xy); bool alongY=an.x+(lerp(a1.g,a4.a,upright)-.5)*.22>an.y;
float3 colour[3], bump[3]; float rough[3], shade[3], tall[3]; float best=0.;
[unroll] for(int j=0;j<3;j++) {
    colour[j]=0; bump[j]=0; rough[j]=.9; shade[j]=1.; tall[j]=0.;
    [branch] if(top[j]>.05) {
        int n=id[j];
        bool wall=((Is[n]&16) && max(steep,sheer-.04)+(a1.r-.5)*.08>.40) || (!(Is[n]&1) && sheer+(a1.r-.5)*.06>.46);
        float2 c=wall?float2(alongY?M.y:M.x,-M.z):M.xy, cx=wall?float2(alongY?dx.y:dx.x,-dx.z):dx.xy, cy=wall?float2(alongY?dy.y:dy.x,-dy.z):dy.xy;
        if(n==16 && wall) { c.y*=.24; cx.y*=.24; cy.y*=.24; }      // frozen while it ran down: long threads, no tiles
        float3 Eu=wall?(alongY?float3(0,1,0):float3(1,0,0)):float3(1,0,0), Ev=wall?float3(0,0,-1):float3(0,1,0);
        float4 A=0,B=0; float3 P=0;
        [unroll] for(int s=0;s<2;s++) {
            float share=s?lf:1.-lf;
            [branch] if(share>.01) {
                float level=l0+s, turn=wall?level*.12:level*1.9+n*.7, cs=cos(turn), sn=sin(turn), size=Tile[n]*exp2(level*(wall?1.2:1.7));
                float2 uv=float2(c.x*cs-c.y*sn,c.x*sn+c.y*cs)/size+level*.37;
                float2 gx=float2(cx.x*cs-cx.y*sn,cx.x*sn+cx.y*cs)/size, gy=float2(cy.x*cs-cy.y*sn,cy.x*sn+cy.y*cs)/size;
                float4 sa=TA.SampleGrad(TASampler,float3(uv,n),gx,gy), sb=TB.SampleGrad(TBSampler,float3(uv,n),gx,gy);
                float2 t=sb.rg*2.-1.;
                A+=sa*share; B+=sb*share; P+=(t.x*(Eu*cs-Ev*sn)+t.y*(Eu*sn+Ev*cs))*share;
            }
        }
        if(n==16) {      // from close by you see the cracks; farther off only milky ice, bluer where it is thick
            float vein=smoothstep(.25,.95,dot(A.rgb,.3333)), run_=wall?Noise.Sample(NoiseSampler,float2(c.x/23.,c.y/60.)).g:a2.g, far_=smoothstep(12.,90.,dist);
            float3 milk=lerp(float3(.30,.50,.63),float3(.74,.84,.90),smoothstep(.25,.75,run_)); A.rgb=lerp(lerp(float3(.33,.53,.66),float3(.86,.92,.95),vein),milk,lerp(.35,.92,far_)); P*=lerp(.8,.25,far_);
        }
        colour[j]=A.rgb*dip[j]; tall[j]=top[j]+A.a*.55*smoothstep(0.,.25,top[j]); bump[j]=P*Bump[n]; rough[j]=B.b; shade[j]=B.a;
        best=max(best,tall[j]);
    }
}
float3 c=0,P=0; float R=0.,S=0.,sum=1e-4, green=0.,rocky=0.,soft=0.,sandy=0.,red=0.,fire=0.;
[unroll] for(int j2=0;j2<3;j2++) {
    float q=max(0.,tall[j2]-best+.26)*step(.05,top[j2]); c+=colour[j2]*q; P+=bump[j2]*q; R+=rough[j2]*q; S+=shade[j2]*q; sum+=q;
    int m=Is[id[j2]]; green+=q*(m&1); rocky+=q*((m>>1)&1); soft+=q*((m>>2)&1); sandy+=q*((m>>3)&1); red+=q*(id[j2]==14 || id[j2]==27); fire+=q*(id[j2]==15 || id[j2]==24);
}
c/=sum; P/=sum; R/=sum; S/=sum; green/=sum; rocky/=sum; soft/=sum; sandy/=sum; red/=sum; fire/=sum;

// ---- broad colour, so that no two hills are the same
green*=1.-white;
"""+ROLL+"""c*=1.+.11*roll*saturate(green)*smoothstep(35.,90.,dist);
float3 tint=lerp(float3(1.02,1.10,.66),float3(.74,1.06,.72),saturate(wide*1.2-.1));
tint*=lerp(.86,1.16,a2.g)*lerp(.93,1.07,near);
tint=lerp(tint,float3(1.18,1.12,.62),smoothstep(.72,.95,a3.g)*.5);
c*=lerp(1.,tint*1.16,green);
c*=lerp(1.,lerp(.74,1.18,a2.r)*lerp(float3(1.06,1.,.93),float3(.92,.98,1.06),wide),rocky);
// The red country shows its layers: bands of rust, ochre and cream through every wall.
float layer=M.z/6.1+near*.7+wide*2.2; float2 band=frac(sin(float2(floor(layer),floor(layer)+1.)*12.9898)*43758.5453);
float tone=lerp(band.x,band.y,smoothstep(.72,1.,frac(layer)));
float3 rust=tone<.5?lerp(float3(.86,.66,.58),float3(1.05,.92,.80),tone*2.):lerp(float3(1.05,.92,.80),float3(1.34,1.26,1.12),tone*2.-1.);
c*=lerp(1.,rust,red*saturate(steep*4.));
// Moss and lichen where stone lies nearly level, streaks where water ran down.
float streak=smoothstep(.55,.85,Noise.Sample(NoiseSampler,float2(alongY?M.y:M.x,M.z*.11)/7.).g);
c*=lerp(1.,.72,streak*rocky*(1.-red)*saturate(steep*2.5-.4));
c*=lerp(.84,1.05,VC.g);
c*=lerp(1.,.82,damp*(1.-white)*.7);

// The wind has combed the snow: long low drifts and fine ribs across them, blue in the hollows and warm on the backs. Without them a snow field at noon was one even white (mooi).
[branch] if(white>.02) {
    float2 w1=float2(dot(M.xy,float2(.42,.907)),dot(M.xy,float2(-.907,.42)))+(a2.rb-.5)*9.; float lo=max(0.,log2(max(1.,dist)*.0011*1024./15.)), l2=max(0.,log2(max(1.,dist)*.0011*1024./4.6)); const float e=.45;
#define DRIFT(q) (NoiseSnow((q)/float2(52.,15.),lo).g*.40+NoiseSnow((q)/float2(15.,4.6)+.37,l2).r*.10)
#define NoiseSnow(q,l) Noise.SampleLevel(NoiseSampler,q,l)
    float d0=DRIFT(w1), d1=DRIFT(w1+float2(e,0.)), d2=DRIFT(w1+float2(0.,e)); float2 g=float2(d1-d0,d2-d0)/e;
    // Only here and there, a third as deep as at first (it was a washboard that swallowed the stepping stones), hardly any close to his feet, and none beside a road or where people live.
    float comb=white*smoothstep(.30,.62,wild)*smoothstep(1.,6.,road)*(1.-.9*track.a)*lerp(.25,1.,smoothstep(.38,.62,a3.g*.6+a2.a*.4))*lerp(.45,1.,smoothstep(8.,45.,dist));
    P.xy-=(g.x*float2(.42,.907)+g.y*float2(-.907,.42))*comb*Drifts; c*=lerp(1.,lerp(float3(.93,.965,1.02),float3(1.035,1.02,.995),smoothstep(.12,.36,d0)),lerp(.45*white,white,comb));
}
// Between the last patches of snow and the green: a thin powder on what lies flat, and in the lee of every tuft.
float powder=(1.-white)*smoothstep(.10,.50,belt+(a2.g-.5)*.3)*flat_*smoothstep(.60,.34,fine*.6+near*.4)*step(0.,M.z);
c=lerp(c,float3(.70,.76,.86),powder*.62);
// The sand of the beach is pale and warm; in the troughs of the ripples it is a little deeper, and here and there the wind left a lighter tongue.
sandy*=(1.-white)*(1.-below)*saturate(shore*1.4)*(1.-red);
float grain=dot(c,float3(.3,.59,.11));
float3 warm=lerp(c,grain*float3(1.19,1.0,.735),.72)*lerp(1.30,1.52,smoothstep(.35,.75,a2.g*.6+a3.r*.4));
c=lerp(c,min(warm,.80),sandy);

// The fire that still shows through the cracks near the top.
float2 cone=(M.xy-float2("""+VOLCANO+"""))/float2(320.,300.);
Ember=fire*smoothstep(.36,.12,length(cone))*smoothstep(.36,.08,tall[0]-top[0])*lerp(.5,1.3,near);
// Wet sand along the water, and a line of weed where the last wave came.
float tide=saturate(1.-(M.z-.10-(near-.5)*.35)/.75)*step(-4.,M.z)*(1.-below)*saturate(shore+beach);
c*=lerp(1.,lerp(.52,.44,sandy),tide); c=lerp(c,c*float3(1.04,1.,.93),tide*sandy);
float wrack=smoothstep(.09,.0,abs(M.z-1.02-(near-.5)*.5))*smoothstep(.45,.75,fine)*beach;
c=lerp(c,float3(.075,.055,.03),wrack*.7);
// Under water: weed on the bottom.
c=lerp(c,c*float3(.32,.55,.24),smoothstep(.5,.78,wide+(near-.5)*.5)*saturate(-M.z/2.4-.5)*.8*below);
// The mud between the mangroves (natuur-zuid): dark and shining, with pools in it that hold the sky.
float marsh=((first==7?1.-other:0.)+(second==7?other:0.))*smoothstep(2.2,1.,M.z+(near-.5)*.7)*(1.-below)*(1.-white)*(1.-cliff), pools=marsh*smoothstep(.49,.55,a2.g*.25+a1.b*.35+near*.40)*smoothstep(.11,.04,steep);
c=lerp(c,c*float3(.47,.46,.47),marsh); c=lerp(c,float3(.021,.022,.018),pools*.85);
// What drove or walked here pressed it down.
soft=max(soft,white);
float dent=track.a;
c*=lerp(1.,lerp(.86,.60,soft),dent);
float2 px=float2(14.,0.);
float2 slope=float2(Trail.SampleLevel(TrailSampler,(WP.xy+px.xy)/12800.,0).a-Trail.SampleLevel(TrailSampler,(WP.xy-px.xy)/12800.,0).a,
                    Trail.SampleLevel(TrailSampler,(WP.xy+px.yx)/12800.,0).a-Trail.SampleLevel(TrailSampler,(WP.xy-px.yx)/12800.,0).a)*inside;
P+=float3(slope*lerp(.15,.75,soft),0.);
// Rain, night.
float soak=Wet*(1.-white)*(1.-below);
c*=lerp(1.,.60,soak);
c=lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);
Rough=lerp(lerp(.72,.97,R),.42,white*.5);
Rough=lerp(Rough,.36,soak*.7);
Rough=lerp(Rough,.12,tide*.9);
Rough=lerp(lerp(Rough,.36,marsh*.85),.05,pools);
Occ=lerp(1.,S,.8);
Out=normalize(N0+P*(1.-.93*pools)*lerp(1.,.6,tide)*lerp(1.,.55,saturate(dist/900.)));
// Snow glitters, and in the morning the dew on the grass.
"""+GLITTER+"""Spark=grain_*saturate(max(white*.9+powder*.4,dew_*green*(1.-white)*.8))*step(.02,M.z);
Out=normalize(Out+lean_*Spark); Rough=lerp(Rough,.17,Spark);
// Alpenglow: when the valley is already blue the last light still lies on the high snow, rose and gold. The edge of the shadow climbs to the tops while the sun goes down (mooi).
{ float3 low_=View.AtmosphereLightDirection[0].xyz; float hour_=smoothstep(-.17,-.05,low_.z)*smoothstep(.13,.02,low_.z), foot_=lerp(30.,250.,smoothstep(.03,-.13,low_.z));
Alp=hour_*white*smoothstep(foot_-25.,foot_+70.,M.z+(mid-.5)*60.)*saturate(dot(Out.xy,normalize(low_.xy+1e-4))*.75+.42); }
return c;""",common,3,{"Rough":1,"Ember":1,"Occ":1,"Out":3,"Spark":1,"Alp":1})
    prop((ground,"return"),MP.MP_BASE_COLOR)
    prop(code("return float3(1.,.2,.025)*E*lerp(2.2,6.,Night)+float3(1.,.40,.33)*A*Alpen*(1.-Rain);",{"E":(ground,"Ember"),"Night":dial("Night"),"A":(ground,"Alp"),"Alpen":number("Alpen",.30),"Rain":dial("Rain")}),MP.MP_EMISSIVE_COLOR)
    prop((ground,"Rough"),MP.MP_ROUGHNESS)
    prop(code("return lerp(.30,1.,S);",{"S":(ground,"Spark")},1),MP.MP_SPECULAR)
    prop((ground,"Out"),MP.MP_NORMAL)
    prop((ground,"Occ"),MP.MP_AMBIENT_OCCLUSION)



# ------------------------------------------------------------------ everything that grows
# One picture of paints for all plants. The first UV says which paint, the second lies on the leaf (across, along),
# the third carries shade and how loosely a point hangs. `Track` is on for low things: they lie down where he, his dog
# or his car went, and sink out of the line between the lens and him.
PAINTS=picture(ART/"Land"/"T_Paints.png",srgb=True)
PAINTS.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS); PAINTS.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON); PAINTS.set_editor_property("srgb",True)
if not lib.save_loaded_asset(PAINTS,False): raise RuntimeError("T_Paints")
# Whoever writes FROST at the head of his code gets `frost`: the snow that lies there always, and what fell. It needs Snow and WP; the picture of the climate is linked by code().
FROST="""float2 spot_=WP.xy*.01; float tall_=WP.z*.01;
"""+SNOWAT+"""float frost=max(Snow,smoothstep(0.,1.,belt));"""
BREEZE=ROLL+"""
float t=View.GameTime; float h=max(0.,L.z)*.01;
float gust=.55+.45*sin(t*.53+WP.x*.00031+WP.y*.00023);
float wave=.5+.5*sin(t*1.7-dot(WP.xy,float2(.0061,.0034))+R*1.5);
float push=min(h*.13,.035+h*.0055)*Sway*(.35+.65*wave)*gust*(1.+1.7*roll);
float3 o=float3(1.,.45,0.)*push;
o+=float3(sin(t*4.1+WP.x*.031+WP.z*.017),sin(t*3.7+WP.y*.029),sin(t*5.2+WP.x*.023+WP.y*.027)*.7)*(Flutter*D.y*(.3+.7*gust+1.1*roll));
// What he bumped into trembles, and springs back.
float2 sa=WP.xy*.01-ShakeA.xy, sb=WP.xy*.01-ShakeB.xy; float ka=ShakeA.w*exp(-dot(sa,sa)*.17)*saturate(h*.6), kb=ShakeB.w*exp(-dot(sb,sb)*.17)*saturate(h*.6);
o.xy+=float2(cos(ShakeA.z),sin(ShakeA.z))*ka+float2(cos(ShakeB.z),sin(ShakeB.z))*kb;
o+=float3(sin(t*31.+WP.z*.05),sin(t*27.+WP.x*.06),sin(t*35.+WP.y*.05))*((abs(ka)+abs(kb))*.16*D.y);"""
LIES="""
float far=length(Cam-WP)*.01;
float flat_=saturate(max(track.b,track.a*Keep))*Bend;
float ang=flat_*1.42; float2 way=track.rg*2.-1.; way=length(way)>.15?normalize(way):float2(.8,.6);
way=normalize(way+float2(sin(WP.x*.13),cos(WP.y*.11))*.35);
o*=1.-flat_*.85;
o.xy+=way*(h*sin(ang)); o.z-=h*(1.-cos(ang));
// Nothing green between the lens and him: what sticks up into that line sinks.
float2 e=Eye.xy, line_=Him.xy-Eye.xy; float along=saturate(dot(WP.xy*.01-e,line_)/max(dot(line_,line_),.01));
float beside=length(WP.xy*.01-e-line_*along), sight=lerp(Eye.z,Him.z+.25,along), foot=WP.z*.01-h;
float spare=(1.-smoothstep(.45,1.5,beside))*Eye.w;
o.z-=spare*max(0.,h-max(.10,sight-foot-.40));
// Under fresh snow only the tips stick out, and of most tufts nothing.
o.z-=h*Sink*saturate(max(Snow,0.)*1.2)*(.72+.42*frac(R*9.7));
// Grass thins out far away, tuft by tuft, before it ends.
if(Reach>0.) o.z-=h*smoothstep(Reach*.72,Reach,far+R*Reach*.22);"""
@recipe("M_Grow",where=DEST,uses=GROWS,helpers=(FROST,BREEZE,LIES,TRACK,GLITTER),two_sided=True,tangent_space_normal=False,shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
def grow():
    wp=node("WorldPosition")
    noise=sheet(NOISE)
    paint=node("TextureSampleParameter2D",parameter_name="Paints",texture=PAINTS); paint.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_CLAMP_WORLD_GROUP_SETTINGS)
    link(node("TextureCoordinate",coordinate_index=0),paint,"UVs")
    leaf=code(FROST+ROLL+"""
float2 M=WP.xy*.01;
float3 c=T;
float mid=1.-smoothstep(.02,.13,abs(Leaf.x-.5));
float rib=abs(frac(Leaf.y*5.+abs(Leaf.x-.5)*2.4)-.5)*2.;
c*=lerp(1.,lerp(.90,1.07,rib)+.16*mid,step(.001,Leaf.x)*Vein);
c*=lerp(float3(1.08,1.0,.76),float3(.84,1.0,.94),frac(R*7.31));
c*=lerp(.80,1.14,frac(R*13.7));
float4 a2=Noise.Sample(NoiseSampler,float2(M.y,-M.x)/171.+.37), a3=Noise.Sample(NoiseSampler,M/1130.+.11);
float3 tint=lerp(float3(1.02,1.06,.72),float3(.80,1.05,.80),saturate(a3.r*1.2-.1))*lerp(.86,1.16,a2.g);
tint=lerp(tint,float3(1.18,1.10,.68),smoothstep(.72,.95,a3.g)*.5);
c*=lerp(1.,tint,Meadow);
// Trees belong together: a grove shares its hue, blue green here and olive there, one darker than the next; deeper and cooler in the cold north, a little of the neon taken out. One green over a whole forest was a carpet (mooi).
float cold=smoothstep(-900.,-2600.,M.y); float3 grove=lerp(float3(.78,.92,.92),float3(1.20,1.05,.74),smoothstep(.30,.72,a2.r*.55+a3.b*.45))*lerp(.78,1.14,smoothstep(.25,.75,a2.g*.6+a3.r*.4))*lerp(1.,float3(.76,.87,.96),cold);
float leafy=saturate((c.g-max(c.r,c.b))/max(.02,c.g)*3.)*(1.-Meadow); c=lerp(c,lerp(dot(c,float3(.3,.59,.11)),c,.86)*grove,leafy*Grove);
c*=1.+.20*roll*Meadow;
c*=lerp(lerp(.30,1.,Deep),1.,Data.x)*Fresh;
float cap=saturate(frost*1.3-.1)*smoothstep(.05,.6,N.z)*SnowTake*smoothstep(.35,.7,Data.x+.15);
c=lerp(c,float3(.80,.85,.93),cap);
c*=lerp(1.,.72,Wet*(1.-cap));
c=lerp(c,dot(c,float3(.3,.59,.11))*float3(.72,.92,1.12),Night*.5);
Cap=cap;
return c;""",{"T":(paint,"RGB"),"Noise":noise,"Leaf":node("TextureCoordinate",coordinate_index=1),"Data":node("TextureCoordinate",coordinate_index=2),"R":node("PerInstanceRandom"),"WP":wp,
        "N":node("VertexNormalWS"),"Snow":dial("Snow"),"Wet":dial("Wet"),"Night":dial("Night"),"Vein":number("Vein",1.),"Meadow":number("Meadow",0.),"Deep":number("Deep",.25),"Fresh":colour("Fresh",1,1,1),"SnowTake":number("SnowTake",1.),"Grove":number("Grove",1.)},3,{"Cap":1})
    prop((leaf,"return"),MP.MP_BASE_COLOR)
    prop(code("return C*float3(1.08,1.12,.50)*S*lerp(1.,.4,Night)*(1.-Cap*.7);",{"C":(leaf,"return"),"S":number("Through",.65),"Night":dial("Night"),"Cap":(leaf,"Cap")}),MP.MP_SUBSURFACE_COLOR)
    drops=code("float3 N0=N;\n"+GLITTER+"""Lean=lean_; return grain_*saturate(dew_*smoothstep(1.2,.2,L.z*.01)*Meadow+Cap*.8);""",{"WP":wp,"Cam":node("CameraPositionWS"),"N":node("VertexNormalWS"),"Snow":dial("Snow"),"L":node("LocalPosition"),"Meadow":number("Meadow",0.),"Cap":(leaf,"Cap")},1,{"Lean":3})
    prop(code("return lerp(lerp(Rough,.38,Wet*.7),.17,Spark);",{"Rough":number("Roughness",.66),"Wet":dial("Wet"),"Spark":(drops,"return")},1),MP.MP_ROUGHNESS)
    prop(code("return lerp(S,1.,Spark);",{"S":number("Specular",.24),"Spark":(drops,"return")},1),MP.MP_SPECULAR)
    prop(code("return lerp(.55,1.,D.x);",{"D":node("TextureCoordinate",coordinate_index=2)},1),MP.MP_AMBIENT_OCCLUSION)
    # The engine turns the normal round on the back of a leaf; ours always point out of the crown, so turn it back.
    prop(code("return normalize(N+Lean*Spark)*S;",{"N":node("VertexNormalWS"),"S":node("TwoSidedSign"),"Lean":(drops,"Lean"),"Spark":(drops,"return")}),MP.MP_NORMAL)
    moves=dict(WP=wp,L=node("LocalPosition"),D=node("TextureCoordinate",coordinate_index=2),R=node("PerInstanceRandom"),Sway=number("Sway",1.),Flutter=number("Flutter",.018),ShakeA=(spot("ShakeA"),""),ShakeB=(spot("ShakeB"),""))
    wind=code(BREEZE+"\nreturn o*100.;",moves)
    lies=code(TRACK+BREEZE+LIES+"\nreturn o*100.;",dict(moves,Trail=sheet(TRAIL,"Trail"),Him=(spot("Him"),""),Eye=(spot("Eye"),""),Cam=node("CameraPositionWS"),Bend=number("Bend",1.),Keep=number("Keep",0.),Reach=number("Reach",0.),Sink=number("Sink",0.),Snow=dial("Snow")))
    low=node("StaticSwitchParameter",parameter_name="Track",default_value=False); link(lies,low,"True"); link(wind,low,"False")
    still=node("StaticSwitchParameter",parameter_name="Still",default_value=False); link(node("Constant3Vector",constant=u.LinearColor(0,0,0,0)),still,"True"); link(low,still,"False")
    prop(still,MP.MP_WORLD_POSITION_OFFSET)


# Bark and stone: a picture of its own, moss where it is damp, snow on top.
@recipe("M_Bark",where=DEST,uses=GROWS,helpers=(FROST,))
def bark():
    uv=code("return UV/Size;",{"UV":node("TextureCoordinate",coordinate_index=0),"Size":colour("Size",1,1,1)},2)
    def pic(name,tex,kind):
        n=node("TextureSampleParameter2D",parameter_name=name,texture=tex); n.set_editor_property("sampler_type",kind); link(uv,n,"UVs"); n.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS); return n
    d=pic("Skin",SKINS["bark_oak"][0],u.MaterialSamplerType.SAMPLERTYPE_COLOR); nn=pic("Bump",SKINS["bark_oak"][1],u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wp=node("WorldPosition")
    c=code(FROST+"""
float3 c=T; float g=dot(c,float3(.3,.59,.11));
c=lerp(c,lerp(.50,g,.15).xxx,Pale)*Tint;
// A birch: white paper with dark stripes across, rougher at its foot.
float row=floor(UV.y*19.); float3 dice=frac(sin(row*float3(12.9,78.2,37.7)+floor(R*9.))*43758.5);
float reach=.05+.20*dice.x*dice.x, off=abs(frac(UV.x*1.5+dice.y)-.5)+(g-.35)*.22;
float stripe=step(.46,dice.z)*smoothstep(reach,reach*.55,off)*smoothstep(.40,.16,abs(frac(UV.y*19.)-.5)+(g-.35)*.5);
c=lerp(c,float3(.045,.038,.034),stripe*Pale*.8);
c=lerp(c,float3(.05,.045,.04),Pale*smoothstep(1.3,.1,L.z*.01+g*1.5-.6)*.85);
c*=lerp(.80,1.16,frac(R*5.7));
float moss=saturate(Moss*smoothstep(3.5,.0,L.z*.01)*smoothstep(-.3,.8,N.y*.7+N.z)+Moss*.5*smoothstep(.5,.9,N.z))*smoothstep(.16,.02,g)*1.;
c=lerp(c,float3(.075,.11,.022)*(.7+g*3.),saturate(moss*1.4));
float cap=saturate(frost*1.3-.1)*smoothstep(.35,.8,N.z);
c=lerp(c,float3(.80,.85,.93),cap);
c*=lerp(1.,.62,Wet*(1.-cap));
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"T":(d,"RGB"),"UV":node("TextureCoordinate",coordinate_index=0),"L":node("LocalPosition"),"N":node("VertexNormalWS"),"R":node("PerInstanceRandom"),"WP":wp,
        "Tint":colour("Tint",1,1,1),"Pale":number("Pale",0.),"Moss":number("Moss",.6),"Snow":dial("Snow"),"Wet":dial("Wet"),"Night":dial("Night")})
    prop(c,MP.MP_BASE_COLOR); prop(code("return lerp(.88,.5,Wet*.7);",{"Wet":dial("Wet")},1),MP.MP_ROUGHNESS); prop(number("Specular",.22),MP.MP_SPECULAR)
    prop(code("return normalize(float3(N.xy*Deep,N.z));",{"N":(nn,"RGB"),"Deep":number("Deep",1.2)}),MP.MP_NORMAL)

@recipe("M_Rock",where=DEST,uses=GROWS,helpers=(FROST,))
def rock():
    uv=node("TextureCoordinate",coordinate_index=0)
    def pic(name,tex,kind):
        n=node("TextureSampleParameter2D",parameter_name=name,texture=tex); n.set_editor_property("sampler_type",kind); link(uv,n,"UVs"); return n
    a=SKINS["moss_a"]
    d=pic("Skin",a[0],u.MaterialSamplerType.SAMPLERTYPE_COLOR); nn=pic("Bump",a[1],u.MaterialSamplerType.SAMPLERTYPE_NORMAL); r=pic("Rough",a[2],u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    wp=node("WorldPosition")
    c=code(FROST+"""
float2 M=WP.xy*.01; float4 a1=Noise.Sample(NoiseSampler,M/3.7+WP.z*.0011), a2=Noise.Sample(NoiseSampler,float2(M.y,-M.x)/171.+.37);
float3 c=min(T*Tint,.72); float g=dot(c,float3(.3,.59,.11));
c*=lerp(.84,1.14,frac(R*5.7))*lerp(float3(1.06,1.,.93),float3(.94,.99,1.05),frac(R*11.3));
float moss=smoothstep(.45,.85,N.z*.75+(a1.r-.5)*.9+(a1.a-.5)*.3-.10+Moss*.35-.25)*Moss;
c=lerp(c,lerp(float3(.045,.075,.012),float3(.15,.19,.04),a1.a)*(.6+g*2.),saturate(moss));
float soak=saturate(max(Wet,Soak));
c=lerp(c,g*float3(1.75,1.72,1.70)+.03,saturate(frost)*.75);
float cap=saturate(frost*1.3-.1)*smoothstep(.22,.55,lerp(N.z,Nv.z,.55)+(a1.r-.5)*.35);
c=lerp(c,float3(.80,.85,.93),cap);
c*=lerp(1.,.55,soak*(1.-cap));
Rgh=lerp(lerp(clamp(Ro,.45,.97),.95,saturate(moss)),.22,soak*.75*(1.-cap));
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"T":(d,"RGB"),"Ro":(r,"R"),"Noise":sheet(NOISE),"N":node("PixelNormalWS"),"Nv":node("VertexNormalWS"),"R":node("PerInstanceRandom"),"WP":wp,"Tint":colour("Tint",1,1,1),"Moss":number("Moss",.6),"Soak":number("Soak",0.),
        "Snow":dial("Snow"),"Wet":dial("Wet"),"Night":dial("Night")},3,{"Rgh":1})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Rgh"),MP.MP_ROUGHNESS); prop(number("Specular",.35),MP.MP_SPECULAR); prop((nn,"RGB"),MP.MP_NORMAL)


# ------------------------------------------------------------------ water that falls and runs
# The first UV: across from 0 to 1, and metres along the way it goes.
FALL=picture(ART/"Land"/"T_Fall.png")             # clumps, strands and thickness of falling water (Tools/nature/water.py)
@recipe("M_Fall",where=DEST,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE)
def fall():
    c=code("""
float t=View.GameTime+Shift*7.31; float down=max(0.,UV.y);
// Metres down become seconds on the way: it leaves the edge at nine metres a second and comes to eighteen, then the air holds it.
float tau=down/18.+.45*(1.-exp(-down/9.)); float x=(UV.x-.5)*Wide+Shift*5.3, open=saturate(down/14.);
#define FALLS(q) Water.Sample(WaterSampler,q)
float2 u1=float2(x/16.,(tau-t)/2.4), u2=float2(x/9.7+.37,(tau-t*.93)/2.0+.41), u3=float2(x/27.+.61,(tau-t*.97)/3.6+.17);
float4 a=FALLS(u1), b=FALLS(u2), d=FALLS(u3); float l=FALLS(u1-float2(.011,.004)).r, m=FALLS(u2-float2(.017,.006)).r;
float clump=1.-(1.-a.r)*(1.-b.r*.8)*(1.-d.r*.8), strand=max(a.g,b.g*.8);
float body=clump*lerp(.45,.95,open)+strand*lerp(.50,.28,open)+(a.b-.5)*.55+(d.b-.5)*.5;
// In the middle it is closed, at the sides it comes apart in strands and clumps.
float side=abs(UV.x-.5)*2.+(d.b-.5)*.35+(FALLS(float2(x/16.,(tau-t)/7.)).b-.5)*.3;
float need=lerp(-.55,.62,smoothstep(.20,1.02,side))+Thin*lerp(.25,.62,open);
Alpha=smoothstep(need,need+.42,body+.10)*smoothstep(1.06,.86,side)*Much;
// The outermost part always frays: the edge of the sheet itself is never seen.
float rim=abs(UV.x-.5)*2., frayed=FALLS(float2(x/11.+.13,(tau-t*.96)/5.1)).b*.55+FALLS(float2(x/4.3+.29,(tau-t)/2.3)).r*.45;
Alpha*=smoothstep(1.,.60,rim+.40*frayed);
Alpha*=smoothstep(-.4,.6,UV.y)*lerp(1.,smoothstep(-.6,2.4,WP.z*.01),.75)*smoothstep(-.25,.15,WP.z*.01);   // and under water there is none
// It opens for him like a curtain: round him where he stands or swims in it, and between him and the lens, so that he is never lost behind it.
// And what hangs right before the lens is not there.
float3 eye=Cam*.01, him=Him.xyz+float3(0,0,1.), here=WP*.01, sight=him-eye; float far_=length(sight), along=dot(here-eye,sight)/max(.01,far_*far_);
float beside=length(here-eye-sight*saturate(along)), torn=(d.b-.5)*1.1+(b.r-.5)*.5;
float parted=smoothstep(.9,2.5,beside+torn)+smoothstep(14.,22.,far_)+smoothstep(.0,.12,along-1.05);
parted=min(parted,smoothstep(.8,1.9,length((here-him)*float3(1.,1.,.75))+torn*.7));
Alpha*=lerp(.05,1.,saturate(parted))*smoothstep(1.2,4.,length(here-eye))*smoothstep(.0,.3,eye.z);      // and a diver sees none of it through the surface: it hung there like sheets of paper
// Each clump has a light side and a shaded one; deep in the water it is blue green.
float lit=saturate(.62+(l-a.r)*.9+(m-b.r)*.7);
float white=saturate(.18+clump*.85+strand*.32*(1.-open*.5)+open*.22);
float3 c=lerp(float3(.20,.47,.56),float3(.90,.95,.98),white);
c*=lerp(float3(.66,.78,.88),float3(1.06,1.05,1.03),lit);
return lerp(c,c*float3(.55,.68,.9),Night*.5);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Water":sheet(FALL),"Shift":number("Shift",0.),"Wide":number("Wide",16.),"Thin":number("Thin",0.),"Much":number("Much",.96),"Night":dial("Night"),"Him":spot("Him"),"Cam":node("CameraPositionWS")},3,{"Alpha":1})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY); prop(number("Roughness",.55),MP.MP_ROUGHNESS)
    prop(code("return C*lerp(.20,.03,Night);",{"C":(c,"return"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)

# Foam where the water lands: closed and boiling in the middle, further out it tears into islands that drift away and dissolve. The first UV is metres from the middle of the fall.
@recipe("M_Foam",where=DEST,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE)
def foam():
    c=code("""
float t=View.GameTime; float2 q=UV; q.y-=clamp(q.y,-Half,Half); float r=length(q);
float2 way=r>.01?q/r:float2(1,0);
float p1=frac(t*.17), p2=frac(t*.17+.5), k=abs(1.-2.*p1); float2 o1=way*(p1*7.-3.5), o2=way*(p2*7.-3.5);
#define DRIFT(size,ch,off) lerp(Noise.Sample(NoiseSampler,(UV-o1)/size+off).ch,Noise.Sample(NoiseSampler,(UV-o2)/size+off+.37).ch,k)
float a=DRIFT(17.,g,0.), b=DRIFT(6.3,g,.4), f=DRIFT(2.4,g,.7), wide=Noise.Sample(NoiseSampler,UV/31.+t*.008).r;
float far=saturate((r-1.5)/(Far-1.5)+(wide-.5)*.45);
float body=a*.50+b*.34+f*.16;
float need=lerp(.22,.70,sqrt(far));
float isle=smoothstep(need,need+.07,body);
// Holes in it, as in lather: the further from the fall, the more of them.
float lace=smoothstep(.0,.16,abs(b-.5)+abs(f-.5)*.6-.10*far);
float boil=smoothstep(5.2,1.0,r+(b-.5)*4.2);
Alpha=saturate(max(boil,isle*lerp(1.,lace,saturate(far*1.7))))*smoothstep(1.,.72,far)*.94;
float high=saturate(body*1.3-.15+boil*.35);
return lerp(float3(.62,.80,.86),float3(.95,.98,1.),high)*lerp(1.,.6,Night*.5);""",{"UV":node("TextureCoordinate",coordinate_index=0),"Noise":sheet(NOISE),"Half":number("Half",9.),"Far":number("Far",20.),"Night":dial("Night")},3,{"Alpha":1})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY); prop(code("return .7;",{},1),MP.MP_ROUGHNESS)
    prop(code("return C*lerp(.12,.02,Night);",{"C":(c,"return"),"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)

# Spray: soft balls of mist that rise where the water lands, grow, and blow away. Every card is a point in the mesh; the shader turns it to the lens
# and lets it live and start again. UV: the corner. The second UV: a number per card, and its kind (0 billows at the foot, 1 thin veils high up).
@recipe("M_Spray",where=DEST,two_sided=True,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
def spray():
    life="""
float t=View.GameTime, span=lerp(3.4,9.,K.y), at=frac(t/span+K.x), n=floor(t/span+K.x); float2 h=frac(sin(float2(K.x*91.7+n*7.13,K.x*47.3+n*3.71))*43758.5453);"""
    move=code(life+"""
float ease=1.-pow(1.-at,2.2); float size=K.y>.5?lerp(7.,17.,ease):lerp(1.6,6.2,ease)*lerp(.8,1.3,h.x);
float3 drift=K.y>.5?float3(-14.*at,(h.y-.5)*9.*at+3.*at,3.+7.*at):float3(-(3.+5.*h.x)*ease,(h.y-.5)*7.*ease,.4+lerp(2.2,6.4,h.x)*ease-1.6*at*at);
float a=(K.x*31.+n)*6.28+at*.5; float2 q=UV*2.-1.; q=float2(q.x*cos(a)-q.y*sin(a),q.x*sin(a)+q.y*cos(a));
float3 to=normalize(Cam-WP), side=normalize(cross(float3(0,0,1),to)), up=cross(to,side);
return (drift+(side*q.x+up*q.y)*size)*100.;""",{"K":node("TextureCoordinate",coordinate_index=1),"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition",world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS),"Cam":node("CameraPositionWS")})
    prop(move,MP.MP_WORLD_POSITION_OFFSET)
    see=code(life+"""
float2 q=UV*2.-1.; float r=length(q);
float n1=Noise.Sample(NoiseSampler,UV*.42+K.x*3.1+t*.013).g, n2=Noise.Sample(NoiseSampler,UV*.95+K.x*1.7-t*.021).r;
float ball=saturate(1.-r-(.62-n1*.8-n2*.35)*.75);
return smoothstep(.0,.75,ball)*sin(3.1416*pow(at,.6))*(K.y>.5?.16:.46)*Much*smoothstep(-.3,.6,P.z*.01);""",{"P":node("WorldPosition"),"K":node("TextureCoordinate",coordinate_index=1),"UV":node("TextureCoordinate",coordinate_index=0),"Noise":sheet(NOISE),"Much":number("Much",1.)},1)
    fade=node("DepthFade",fade_distance_default=220.); link(see,fade,"Opacity")
    prop(fade,MP.MP_OPACITY)
    prop(code("return lerp(float3(.90,.95,1.),float3(.50,.62,.80),Night*.6);",{"Night":dial("Night")}),MP.MP_BASE_COLOR)
    prop(code("return float3(.86,.93,1.)*lerp(.10,.012,Night);",{"Night":dial("Night")}),MP.MP_EMISSIVE_COLOR)

# A stream: clear over its stones, white where it hurries.
@recipe("M_Brook",where=DEST,tangent_space_normal=False)
def brook():
    c=code("""
float t=View.GameTime; float2 q=float2(UV.x*Wide,UV.y); float3 M=WP*.01;
float2 go=float2(0.,-t), s1=float2(2.6,11.), s2=float2(1.3,4.6), e=float2(.03,0.);
float2 u1=(q+go*1.7+float2(sin(q.y*.7)*.35,0.))/s1, u2=(q+go*2.4+float2(sin(q.y*.9+2.)*.3,0.))/s2+.3;
float a=Noise.Sample(NoiseSampler,u1).g, b=Noise.Sample(NoiseSampler,u2).r, d=Noise.Sample(NoiseSampler,q/7.+.6).r;
float2 g=float2(Noise.Sample(NoiseSampler,u1+e.xy).g-a,Noise.Sample(NoiseSampler,u1+e.yx).g-a)+float2(Noise.Sample(NoiseSampler,u2+e.xy).r-b,Noise.Sample(NoiseSampler,u2+e.yx).r-b)*.6;
float side=abs(UV.x-.5)*2.;
float fast=smoothstep(.012,.10,1.-N.z);
// The bottom is seen through the water, a little lower than it and moving with the ripples.
float3 V=normalize(Cam-WP); float2 low=M.xy-V.xy/max(.35,V.z)*.30+g*.22;
float3 bed=TA.Sample(TASampler,float3(low/2.3,7)).rgb*1.55;
float deep=smoothstep(1.,.25,side);
float3 c=lerp(bed*float3(.80,1.,.88),float3(.055,.30,.29),deep*.50+.12);
// White threads where it is drawn out, and foam along the stones and where it goes down steeply.
float thread=smoothstep(.80,.98,1.-abs(a-.5)*2.)*smoothstep(.50,.68,b)*.6;
float white=saturate(smoothstep(.64,.80,a*.5+b*.5+smoothstep(.72,1.,side)*.14+fast*.12)+thread*(.35+fast));
Alpha=lerp(.09,.6,white);
Out=normalize(N+float3(g*1.1*(1.-white*.5),0.));
c=lerp(c,float3(.86,.94,.96),white*.86);
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"UV":node("TextureCoordinate",coordinate_index=0),"N":node("VertexNormalWS"),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"TA":sheet(LAYERS_A),"Noise":sheet(NOISE),"Wide":number("Wide",5.),"Night":dial("Night")},3,{"Alpha":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_ROUGHNESS); prop(number("Specular",.6),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL)

# A puddle of mud: dark wet earth with water standing in the middle. Rings run out from his feet. The first UV is 1 at its edge.
@recipe("M_Mud",where=DEST,tangent_space_normal=False,blend_mode=u.BlendMode.BLEND_MASKED)
def mud():
    c=code("""
float t=View.GameTime; float2 p=WP.xy/100.;
float a=Noise.Sample(NoiseSampler,p/3.1).r, b=Noise.Sample(NoiseSampler,p/.83).g, f=Noise.Sample(NoiseSampler,p/.31).r;
float r=length(UV)+(a-.5)*.75+(b-.5)*.22;
float pool=smoothstep(.80,.62,r+(b-.5)*.25);
float2 away=p-Him.xy; float d=length(away); float close=exp(-d*.95)*step(abs(WP.z/100.-Him.z),2.2);
float ring=cos(d*11.-t*12.)*close;
float2 e=float2(.03,0.);
float2 bump=float2(Noise.Sample(NoiseSampler,p/.83+e.xy).g-b,Noise.Sample(NoiseSampler,p/.83+e.yx).g-b)*(1.-pool)*3.+(d>.05?away/d:0.)*ring*.5*pool+float2(sin(p.x*7.+t*1.7),cos(p.y*6.+t*1.4))*.012*pool;
Out=normalize(float3(bump,1.));
Alpha=saturate((1.02-r)*7.+.33);
Rough=lerp(.62-.25*smoothstep(1.,.8,r),.05,pool);
float3 c=lerp(float3(.150,.098,.056),float3(.075,.048,.028),smoothstep(1.02,.74,r))*(.8+.4*f);
return lerp(c,float3(.040,.030,.020),pool);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Noise":sheet(NOISE),"Him":spot("Him")},3,{"Alpha":1,"Rough":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop((c,"Rough"),MP.MP_ROUGHNESS); prop((c,"Out"),MP.MP_NORMAL)
    # A hand's breadth nearer along the line of sight: it never drowns in the ground, and his soles sink into it.
    prop(code("return normalize(Cam-WP)*20.;",{"WP":node("WorldPosition"),"Cam":node("CameraPositionWS")}),MP.MP_WORLD_POSITION_OFFSET)

# The pond of the farm: standing water. At the edge the bottom shows, in the middle it is deep and green, the sky lies on it, and rings run
# out from his feet. The first UV is 1 where the water ends; outside that a rim of wet earth.
@recipe("M_Pond",where=DEST,tangent_space_normal=False,blend_mode=u.BlendMode.BLEND_MASKED)
def pond():
    c=code("""
float t=View.GameTime; float2 p=WP.xy/100.;
float a=Noise.Sample(NoiseSampler,p/9.7).r, b=Noise.Sample(NoiseSampler,p/2.3).g, f=Noise.Sample(NoiseSampler,p/.37).r;
float r=length(UV)+(a-.5)*.13+(b-.5)*.03;
float water=smoothstep(1.005,.985,r);
float2 away=p-Him.xy; float d=length(away); float close=exp(-d*.42)*step(abs(WP.z/100.-Him.z),2.2);
float ring=cos(d*7.-t*10.)*close;
float2 e=float2(.02,0.), q1=p/4.1+float2(t*.016,t*.010), q2=p/1.7-float2(t*.021,-t*.013);
float n1=Noise.Sample(NoiseSampler,q1).g, n2=Noise.Sample(NoiseSampler,q2).r;
float2 g=float2(Noise.Sample(NoiseSampler,q1+e.xy).g-n1,Noise.Sample(NoiseSampler,q1+e.yx).g-n1)*.55+float2(Noise.Sample(NoiseSampler,q2+e.xy).r-n2,Noise.Sample(NoiseSampler,q2+e.yx).r-n2)*.30;
float2 e2=float2(.05,0.);
float2 clod=float2(Noise.Sample(NoiseSampler,p/.83+e2.xy).g-Noise.Sample(NoiseSampler,p/.83-e2.xy).g,Noise.Sample(NoiseSampler,p/.83+e2.yx).g-Noise.Sample(NoiseSampler,p/.83-e2.yx).g)*1.2;
float2 bump=lerp(clod,-g+(d>.05?away/d:0.)*ring*.16,water);
Out=normalize(float3(bump,1.));
Alpha=saturate((1.10+(b-.5)*.16+(f-.5)*.10-r)*9.+.33);
Rough=lerp(.55,.045,water);
float3 V=normalize(Cam-WP); float deep=smoothstep(.995,.74,r);
float2 low=p-V.xy/max(.35,V.z)*lerp(.10,.55,deep)+bump*.8;
float3 bed=TA.Sample(TASampler,float3(low/2.6,7)).rgb*float3(.50,.47,.30);
float3 c=lerp(bed,float3(.022,.088,.078),deep*.80+.14);
float weed=smoothstep(.60,.78,Noise.Sample(NoiseSampler,p/5.3+.4).b)*smoothstep(.60,.93,r)*smoothstep(.45,.62,f);
c=lerp(c,float3(.10,.19,.030),weed*.8*water);
float3 mud=lerp(float3(.155,.105,.062),float3(.080,.052,.031),smoothstep(1.08,.99,r))*(.75+.5*f);
c=lerp(mud,c,water);
return lerp(c,dot(c,float3(.3,.59,.11))*float3(.76,.93,1.1),Night*.45);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Cam":node("CameraPositionWS"),"TA":sheet(LAYERS_A),"Noise":sheet(NOISE),"Him":spot("Him"),"Night":dial("Night")},3,{"Alpha":1,"Rough":1,"Out":3})
    prop((c,"return"),MP.MP_BASE_COLOR); prop((c,"Alpha"),MP.MP_OPACITY_MASK); prop((c,"Rough"),MP.MP_ROUGHNESS); prop(number("Specular",.6),MP.MP_SPECULAR); prop((c,"Out"),MP.MP_NORMAL)

# The bow in the spray, and the light of the crystals behind the water. Both only add light.
@recipe("M_Bow",where=DEST,two_sided=True,blend_mode=u.BlendMode.BLEND_ADDITIVE,shading_model=u.MaterialShadingModel.MSM_UNLIT)
def bow():
    prop(code("""
float k=saturate(UV.y); float3 c=saturate(float3(1.5-abs(k-1.)*3.2,1.35-abs(k-.52)*3.4,1.4-abs(k-.08)*3.4));
float n=Noise.Sample(NoiseSampler,WP.xy/900.+WP.z/1400.+View.GameTime*.02).r;
float soft=smoothstep(0.,.18,k)*smoothstep(1.,.82,k)*smoothstep(0.,.16,UV.x)*smoothstep(1.,.84,UV.x);
return c*soft*(.35+n)*Glow*(1.-Night)*(1.-Wet*.7);""",{"UV":node("TextureCoordinate",coordinate_index=0),"WP":node("WorldPosition"),"Noise":sheet(NOISE),"Glow":number("Glow",.36),"Night":dial("Night"),"Wet":dial("Wet")}),MP.MP_EMISSIVE_COLOR)
@recipe("M_Crystal",where=DEST,uses=GROWS)
def crystal():
    prop(code("return C*.35;",{"C":colour("Tint",.25,.75,1.)}),MP.MP_BASE_COLOR); prop(code("return .08;",{},1),MP.MP_ROUGHNESS)
    prop(code("""float f=pow(1.-saturate(dot(normalize(N),normalize(Cam-WP))),2.); return C*(Glow*(.35+1.4*f)+.05)*(1.+.25*sin(View.GameTime*1.7+R*6.28));""",{"C":colour("Tint",.25,.75,1.),"Glow":number("Glow",1.),"N":node("PixelNormalWS"),"Cam":node("CameraPositionWS"),"WP":node("WorldPosition"),"R":node("PerInstanceRandom")}),MP.MP_EMISSIVE_COLOR)


# ------------------------------------------------------------------ pictures of bark and stone
STONE=ART/"Land"/"Stone"
SKINS={}
for key,folder,size in (("bark_oak",ART/"Land"/"Bark",1024),("bark_pine",ART/"Land"/"Bark",1024),("bark_smooth",ART/"Land"/"Bark",1024)):
    SKINS[key]=(picture(folder/("T_%s_D.jpg"%key),srgb=True,size=size),picture(folder/("T_%s_N.jpg"%key),normal=True,size=size))
for f in sorted(STONE.glob("T_*_D.jpg")):
    key=f.stem[2:-2]
    if key in SKIP: continue
    SKINS[key]=(picture(f,srgb=True,size=1024 if key in ("shell_a","stone_a","stone_b") else 2048),picture(STONE/("T_%s_N.jpg"%key),normal=True,size=1024 if key in ("shell_a","stone_a","stone_b") else 2048),picture(STONE/("T_%s_R.jpg"%key),size=512))


def suit(name,parent,numbers=(),colours=(),pictures=(),switches=()):
    """A material with its own numbers (an instance)."""
    path=DEST+"/Skins/"+name
    mark=hashlib.md5(repr((numbers,colours,[(k,t.get_name()) for k,t in pictures],switches)).encode()).hexdigest()[:12]
    if lib.does_asset_exist(path):
        it=lib.load_asset(path)
        if lib.get_metadata_tag(it,"stamp")==mark: return it
    else: it=tools.create_asset(name,DEST+"/Skins",u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    ed.set_material_instance_parent(it,lib.load_asset(DEST+"/"+parent)); ed.clear_all_material_instance_parameters(it)
    for k,v in numbers: ed.set_material_instance_scalar_parameter_value(it,k,v)
    for k,v in colours: ed.set_material_instance_vector_parameter_value(it,k,u.LinearColor(*v))
    for k,v in pictures: ed.set_material_instance_texture_parameter_value(it,k,v)
    for k,v in switches: ed.set_material_instance_static_switch_parameter_value(it,k,v)
    ed.update_material_instance(it)
    lib.set_metadata_tag(it,"stamp",mark)
    if not lib.save_loaded_asset(it,False): raise RuntimeError(name)
    return it


for name,run in RECIPES: run()
LOW=(("Track",True),)
SUITS=dict(
    tree=suit("MI_Tree","M_Grow",(("Sway",1.),("Flutter",.026),("Meadow",.35))),
    blossom=suit("MI_Blossom","M_Grow",(("Sway",1.),("Flutter",.022),("Through",.35),("Deep",.5),("Vein",0.))),
    bush=suit("MI_Bush","M_Grow",(("Sway",.7),("Flutter",.014),("Bend",.30),("Meadow",.25)),switches=LOW),
    grass=suit("MI_Grass","M_Grow",(("Sway",1.),("Flutter",.012),("Bend",1.),("Reach",62.),("Meadow",1.),("Sink",.9),("Vein",.6),("Through",.75),("Deep",.45)),switches=LOW),
    low=suit("MI_Low","M_Grow",(("Sway",1.),("Flutter",.012),("Bend",1.),("Meadow",.3),("Sink",.6),("Through",.6),("Deep",.4)),switches=LOW),
    crop=suit("MI_Crop","M_Grow",(("Sway",1.),("Flutter",.016),("Bend",1.),("Keep",1.),("Through",.6),("Deep",.4)),switches=LOW),
    still=suit("MI_Still","M_Grow",(("Through",.12),("Roughness",.6),("Vein",.4),("Deep",.4)),switches=(("Still",True),)),
    bark_oak=suit("MI_Bark_oak","M_Bark",(("Moss",.7),("Pale",0.),("Deep",1.4)),(("Tint",(1.25,1.18,1.08,1)),("Size",(1.,2.,1,1))),(("Skin",SKINS["bark_oak"][0]),("Bump",SKINS["bark_oak"][1]))),
    bark_pine=suit("MI_Bark_pine","M_Bark",(("Moss",.2),),(("Tint",(1.1,1.,.92,1)),("Size",(1.,1.,1,1))),(("Skin",SKINS["bark_pine"][0]),("Bump",SKINS["bark_pine"][1]))),
    bark_smooth=suit("MI_Bark_smooth","M_Bark",(("Moss",.55),("Pale",.25),("Deep",.8)),(("Tint",(.52,.50,.45,1)),("Size",(1.,2.,1,1))),(("Skin",SKINS["bark_smooth"][0]),("Bump",SKINS["bark_smooth"][1]))),
    bark_birch=suit("MI_Bark_birch","M_Bark",(("Moss",.1),("Pale",1.),("Deep",.5)),(("Tint",(1.5,1.46,1.38,1)),("Size",(1.,2.,1,1))),(("Skin",SKINS["bark_smooth"][0]),("Bump",SKINS["bark_smooth"][1]))))
MOSSY=dict(moss_a=.9,moss_b=.8,stump_a=.8,stump_b=.9,trunk_a=.7,trunk_b=.8,face_a=.5,face_b=.6,crag_a=.35,coast_a=.45)
# The scans are darker than the sunny land they stand in: this brings them to the grey and tan of the ground beside them.
STONY=dict(moss_a=(2.3,3.0,4.8,1),moss_b=(2.1,2.1,2.8,1),face_a=(1.4,1.65,2.1,1),face_b=(1.2,1.5,2.2,1),crag_a=(1.6,1.95,2.6,1),coast_a=(2.6,2.6,3.2,1),trunk_a=(2.2,2.1,2.2,1),stump_a=(1.5,1.6,1.8,1),stump_b=(1.5,1.6,1.8,1),trunk_b=(1.3,1.45,1.7,1))
for key in SKINS:
    if not key.startswith("bark"): SUITS["stone_"+key]=suit("MI_Stone_"+key,"M_Rock",(("Moss",MOSSY.get(key,0.)),),(("Tint",(2.5,1.05,.54,1) if key.startswith(("boulder","redcliff")) else STONY.get(key,(1,1,1,1))),),tuple(zip(("Skin","Bump","Rough"),SKINS[key])))
SUITS["wet"]=suit("MI_Stone_wet","M_Rock",(("Moss",1.),("Soak",.9)),(("Tint",STONY["moss_a"]),),tuple(zip(("Skin","Bump","Rough"),SKINS["moss_a"])))


# The halves of nature bring materials and suits of their own (notes/natuur.md).
for part in ("LandNoord.py","LandZuid.py"):
    if part=="LandZuid.py" and not (ART/"Land"/"suits-zuid.json").exists(): continue      # a copy that has none of the south's models
    if part=="LandNoord.py" and not (ART/"Land"/"suits-noord.json").exists(): continue      # a copy that has not got the pictures of the north here
    if (HERE.parent/part).exists(): exec(compile((HERE.parent/part).read_text(encoding="utf-8"),str(HERE.parent/part),"exec"),globals())


# ------------------------------------------------------------------ models
STILL=("mushroom","leaves","needles","cactus","agave","tumble","lilypads"); CROPS=("corn","sunflower")
def wear(name,slot):
    if slot=="bark_palm": return SUITS["bark_smooth"]
    if slot in SUITS: return SUITS[slot]
    if slot=="blossom": return SUITS["blossom"]
    if name.startswith(("tree_","Coconut")): return SUITS["tree"]
    if name.startswith("bush_"): return SUITS["bush"]
    if name.startswith("crystal"): return lib.load_asset(DEST+"/M_Crystal")
    if name.startswith(STILL): return SUITS["still"]
    if name.startswith(CROPS): return SUITS["crop"]
    return SUITS["grass" if name.startswith("grass_") else "low"]
BUSY=Path(str(u.Paths.project_saved_dir()))/"LandBusy.txt"; SLOWS=ART/"Land"/"slow.txt"
SLOW=set(SLOWS.read_text().split()) if SLOWS.exists() else set()
if BUSY.exists(): SLOW.add(BUSY.read_text().strip()); SLOWS.write_text("\n".join(sorted(SLOW))); BUSY.unlink()
def body(file,field):
    """A model from its FBX, as Nanite, in its own clothes. `field` keeps the shape for bounced light and shadows far away."""
    name=file.stem; path=DEST+"/Plants/"+name; leafy=not (name.startswith(("SM_stone_","SM_ijs_","SM_sneeuw_","SM_trunk_wrak")) or name.endswith("_wood")); mark=digest(file)+("3" if leafy else "2")      # ice and wrecks have no leaves: PRESERVE_AREA would blow them up from afar (gevel)
    if lib.does_asset_exist(path):
        old=lib.load_asset(path)
        if lib.get_metadata_tag(old,"stamp")==mark: return 0
        lib.delete_asset(path)
    opts=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items(): opts.set_editor_property(k,v)
    data=opts.get_editor_property("static_mesh_import_data")
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,build_nanite=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,vertex_color_import_option=u.VertexColorImportOption.IGNORE).items(): data.set_editor_property(k,v)
    if not field:
        try: data.set_editor_property("distance_field_resolution_scale",0.)
        except Exception as e: u.log_warning("LAND field %s"%e)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(file),destination_path=DEST+"/Plants",automated=True,replace_existing=True,save=False,options=opts).items(): task.set_editor_property(k,v)
    tools.import_asset_tasks([task]); it=lib.load_asset(path)
    if not it: raise RuntimeError("import "+name)
    n=it.get_editor_property("nanite_settings"); n.set_editor_property("enabled",True)
    if leafy: n.set_editor_property("shape_preservation",u.NaniteShapePreservation.PRESERVE_AREA)
    if leafy:
        # One crown in fifty sends the builder round in circles; it is known by the file that was left here, and gets another way.
        stuck=name in SLOW
        for key,value in (("fallback_target","PERCENT_TRIANGLES"),("fallback_percent_triangles",1. if stuck else .12)):
            try: n.set_editor_property(key,getattr(u.NaniteFallbackTarget,value) if isinstance(value,str) else value)
            except Exception as e: u.log_warning("LAND nanite %s %s"%(key,e))
    BUSY.write_text(name)
    it.set_editor_property("nanite_settings",n,u.PropertyAccessChangeNotifyMode.NEVER)
    kept=u.Array(u.StaticMaterial)
    for e in it.get_editor_property("static_materials"): e.set_editor_property("material_interface",wear(name[3:],str(e.material_slot_name))); kept.append(e)
    it.set_editor_property("static_materials",kept,u.PropertyAccessChangeNotifyMode.ALWAYS)
    BUSY.unlink(missing_ok=True)
    lib.set_metadata_tag(it,"stamp",mark)
    if not lib.save_loaded_asset(it,False): raise RuntimeError(name)
    s=it.get_bounding_box(); u.log("LAND model %s %d tris %.0f x %.0f x %.0f"%(name,it.get_num_triangles(0),s.max.x-s.min.x,s.max.y-s.min.y,s.max.z)); return 1
made=sum(body(f,False) for f in sorted((ART/"Land").glob("SM_*.fbx")))+sum(body(f,True) for f in sorted(STONE.glob("SM_*.fbx")) if f.stem[9:].rstrip("0123456789") not in SKIP and f.stem[9:] not in SKIP)
old=lib.load_asset("/Game/Island/Scenery/SM_Coconut").get_bounding_box(); u.log("LAND old palm %s %s"%(old.min,old.max))
u.log("LAND %d models new"%made)
u.log("WESTHAVEN_LAND_READY")
