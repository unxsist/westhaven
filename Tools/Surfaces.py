"""Generate textured Unreal materials, including instanced vegetation and layered terrain."""
from pathlib import Path
import unreal as u

base=Path(__file__).resolve().parents[1]/"Art"
raw,ready=base/"Raw",base/"Ready"
assets=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
dest="/Game/Island"
lib.make_directory(dest+"/Scenery")
MP=u.MaterialProperty

def ingest(file):
    name=file.stem
    path=dest+"/Scenery/"+name
    if lib.does_asset_exist(path): return lib.load_asset(path)
    task=u.AssetImportTask()
    task.set_editor_property("filename",str(file))
    task.set_editor_property("destination_path",dest+"/Scenery")
    task.set_editor_property("automated",True)
    task.set_editor_property("save",True)
    if file.suffix==".fbx":
        opts=u.FbxImportUI()
        opts.set_editor_property("import_mesh",True)
        opts.set_editor_property("import_as_skeletal",False)
        opts.set_editor_property("import_materials",False)
        opts.set_editor_property("import_textures",False)
        data=opts.get_editor_property("static_mesh_import_data")
        data.set_editor_property("combine_meshes",True)
        data.set_editor_property("auto_generate_collision",False)
        data.set_editor_property("generate_lightmap_u_vs",False)
        task.set_editor_property("options",opts)
    assets.import_asset_tasks([task])
    paths=task.get_editor_property("imported_object_paths")
    if not paths: raise RuntimeError("Unable to import "+str(file))
    item=lib.load_asset(paths[0])
    if not lib.does_asset_exist(path):
        if not lib.rename_asset(paths[0],path): raise RuntimeError(path)
    if name.endswith("_nor_dx"):
        item.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_NORMALMAP)
        item.set_editor_property("srgb",False)
        lib.save_loaded_asset(item)
    return item

def begin(name,glow=False,mask=False):
    global mat
    if lib.does_asset_exist(dest+"/"+name): return False
    mat=assets.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property("two_sided",mask or glow or name=="M_Dunes")
    if glow: mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    if mask: mat.set_editor_property("blend_mode",u.BlendMode.BLEND_MASKED)
    ed.set_base_material_usage(mat,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    return True
def end():
    ed.recompile_material(mat)
    if not lib.save_loaded_asset(mat): raise RuntimeError(mat.get_name())
    u.log("SURFACE "+mat.get_name())

def node(t,**props):
    obj=ed.create_material_expression(mat,getattr(u,"MaterialExpression"+t),-480,0)
    for k,v in props.items(): obj.set_editor_property(k,v)
    return obj
def connect(a,b,slot,out=""):
    if not ed.connect_material_expressions(a,out,b,slot): raise RuntimeError("input "+slot)
def prop(a,slot,out=""):
    if not ed.connect_material_property(a,out,slot): raise RuntimeError("property "+str(slot))
def num(x): return node("Constant",r=x)
def product(a,b):
    m=node("Multiply")
    connect(a,m,"A")
    connect(b,m,"B")
    return m
def mask(v,key):
    m=node("ComponentMask",r="r" in key,g="g" in key,b="b" in key,a=False)
    connect(v,m,"")
    return m
def uv(cm,vertical=False):
    pt=node("WorldPosition")
    if vertical:
        add=node("Add")
        connect(mask(pt,"r"),add,"A")
        connect(mask(pt,"g"),add,"B")
        v=node("AppendVector")
        connect(add,v,"A")
        connect(product(mask(pt,"b"),num(-1)),v,"B")
    else: v=mask(pt,"rg")
    return product(v,num(1./cm))
def sample(file,coords=None):
    tex=ingest(file)
    n=node("TextureSample",texture=tex)
    if file.stem.endswith("_nor_dx"):
        n.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if coords is not None: connect(coords,n,"UVs")
    return n
def mix(a,b,amount):
    n=node("LinearInterpolate")
    connect(a,n,"A");connect(b,n,"B");connect(amount,n,"Alpha")
    return n

for path in sorted(ready.glob("*.fbx")):
    mesh=ingest(path)
    u.log("SCENERY %s %s"%(mesh.get_name(),mesh.get_bounding_box()))
    if path.stem.startswith("SM_"):
        u.log("PALETTE "+str([str(m.material_slot_name) for m in mesh.get_editor_property("static_materials")]))
        continue
    if begin("M_"+path.stem,mask=path.stem in ("shrub_02","grass_medium_01")):
        color=sample(next((raw/path.stem/"textures").glob("*_diff_1k.jpg")))
        prop(color,MP.MP_BASE_COLOR)
        if path.stem in ("shrub_02","grass_medium_01"):
            prop(sample(raw/(path.stem+"_alpha.jpg")),MP.MP_OPACITY_MASK,"R")
        prop(num(.79),MP.MP_ROUGHNESS)
        end()
for path in sorted(ready.glob("*.png")):
    if begin("M_Grove"+path.stem,glow=True,mask=True):
        tex=sample(path)
        prop(product(tex,num(3.35)),MP.MP_EMISSIVE_COLOR)
        prop(tex,MP.MP_OPACITY_MASK,"A")
        end()
if begin("M_Sky",glow=True):
    prop(product(sample(raw/"sky.jpg"),num(1.38)),MP.MP_EMISSIVE_COLOR)
    end()
for name,source,span,strength,vertical in [
    ("M_Road","asphalt_02",660,.67,False),("M_Runway","asphalt_track",1420,.70,False),
    ("M_Concrete","concrete_wall_004",540,.94,True),("M_Hangar","box_profile_metal_sheet",700,.8,True)]:
    if begin(name):
        coords=uv(span,vertical)
        prop(product(sample(raw/(source+"_Diffuse.jpg"),coords),num(strength)),MP.MP_BASE_COLOR)
        prop(sample(raw/(source+"_nor_dx.jpg"),coords),MP.MP_NORMAL)
        prop(num(.74),MP.MP_ROUGHNESS)
        end()
if begin("M_Dunes"):
    v=node("VertexColor")
    grass=sample(raw/"grass_ground_Diffuse.jpg",uv(820))
    grass=product(grass,node("Constant3Vector",constant=u.LinearColor(.68,1.28,.61,1)))
    stone=sample(raw/"rocky_terrain_02_Diffuse.jpg",uv(1410))
    sand=sample(raw/"coast_sand_01_Diffuse.jpg",uv(1000))
    palette=mix(mix(grass,stone,mask(v,"r")),sand,mask(v,"b"))
    prop(product(palette,mask(v,"g")),MP.MP_BASE_COLOR)
    prop(sample(raw/"grass_ground_nor_dx.jpg",uv(820)),MP.MP_NORMAL)
    prop(num(.94),MP.MP_ROUGHNESS)
    end()
if begin("M_Sea"):
    mover=node("Panner",speed_x=.032,speed_y=.009)
    connect(uv(2200),mover,"Coordinate")
    n=sample(raw/"coast_sand_01_nor_dx.jpg",mover)
    prop(n,MP.MP_NORMAL)
    prop(node("Constant3Vector",constant=u.LinearColor(.009,.094,.135,1)),MP.MP_BASE_COLOR)
    prop(num(.18),MP.MP_ROUGHNESS)
    prop(num(.8),MP.MP_SPECULAR)
    end()
u.log("ISLAND_ART_READY")

for index in range(6):
    title="District"+str(index)
    if begin("M_"+title):
        coords=uv(2880,True)
        color=sample(ready/"District"/(title+".png"),coords)
        finish=sample(ready/"District"/("Finish"+str(index)+".png"),coords)
        prop(color,MP.MP_BASE_COLOR)
        prop(mix(num(.15),num(.89),mask(finish,"r")),MP.MP_ROUGHNESS)
        prop(num(.88),MP.MP_SPECULAR)
        prop(product(color,num(.094)),MP.MP_EMISSIVE_COLOR)
        end()
if begin("M_Range"):
    mat.set_editor_property("two_sided",True)
    vc=node("VertexColor")
    grass=product(sample(raw/"grass_ground_Diffuse.jpg",uv(1210)),node("Constant3Vector",constant=u.LinearColor(.58,1.08,.54,1)))
    stone=sample(raw/"aerial_rocks_02_Diffuse.jpg",uv(8400))
    cliff=sample(raw/"cliff_side_Diffuse.jpg",uv(5200,True))
    rock=mix(stone,cliff,num(.32))
    sand=sample(raw/"coast_sand_01_Diffuse.jpg",uv(1320))
    ground=mix(mix(grass,rock,mask(vc,"r")),sand,mask(vc,"b"))
    prop(product(ground,mask(vc,"g")),MP.MP_BASE_COLOR)
    prop(sample(raw/"grass_ground_nor_dx.jpg",uv(1920)),MP.MP_NORMAL)
    prop(num(.88),MP.MP_ROUGHNESS)
    end()
if begin("M_Palms"):
    mat.set_editor_property("two_sided",True)
    tint=node("VectorParameter",parameter_name="Tint",default_value=u.LinearColor(.12,.22,.07,1))
    prop(tint,MP.MP_BASE_COLOR)
    prop(product(tint,num(.16)),MP.MP_EMISSIVE_COLOR)
    prop(num(.85),MP.MP_ROUGHNESS)
    end()
u.log("WESTHAVEN_DISTRICTS_READY")

if begin("M_Tide"):
    mat.set_editor_property("two_sided",True)
    base=node("VertexColor")
    prop(base,MP.MP_BASE_COLOR)
    a=node("Panner",speed_x=.023,speed_y=.012)
    b=node("Panner",speed_x=-.008,speed_y=.064)
    connect(uv(2170),a,"Coordinate")
    connect(uv(648),b,"Coordinate")
    swell=ready/"Water"/"Swell_nor_dx.png"
    prop(mix(sample(swell,a),sample(swell,b),num(.36)),MP.MP_NORMAL)
    prop(num(.225),MP.MP_ROUGHNESS)
    prop(num(.59),MP.MP_SPECULAR)
    end()
# M_Foam, the wake of a boat, is made in Sea.py.
if begin("M_Limestone"):
    tones=sample(raw/"aerial_rocks_02_Diffuse.jpg",uv(1480,True))
    rock=sample(raw/"cliff_side_Diffuse.jpg",uv(2200,True))
    prop(product(mix(tones,rock,num(.6)),num(.61)),MP.MP_BASE_COLOR)
    prop(sample(raw/"cliff_side_nor_dx.jpg",uv(2200,True)),MP.MP_NORMAL)
    prop(num(.88),MP.MP_ROUGHNESS)
    end()

# RGB and straight alpha must survive import. UI artwork already includes edge antialiasing.
for file in (ready/'Dashboard').glob('T_Westhaven*.png'):
    tex=ingest(file)
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_BC7)          # a quarter of the memory on the card: 317 MB became 80, and two halves each have them
    tex.set_editor_property("lod_group",u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    tex.set_editor_property("never_stream",True)
    tex.set_editor_property("srgb",True)
    lib.save_loaded_asset(tex,False)
    u.log('DASHBOARD '+tex.get_name())

if begin("M_TyreMist"):
    mat.set_editor_property("two_sided",True)
    mat.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    opacity=mask(sample(ready/"Water"/"TyreMist.png"),"r")
    strength=node("ScalarParameter",parameter_name="Density",default_value=.28)
    prop(product(opacity,strength),MP.MP_OPACITY)
    prop(node("Constant3Vector",constant=u.LinearColor(.49,.53,.58,1)),MP.MP_EMISSIVE_COLOR)
    end()

# Flight trails, spray, dust, paper and hot light share geometry and atlas.
# Vertex colours are authored in linear space by the runtime mesh batches.
for name,additive in (("M_FlightMist",False),("M_HotMist",True)):
    if begin(name,glow=True):
        mat.set_editor_property("blend_mode",u.BlendMode.BLEND_ADDITIVE if additive else u.BlendMode.BLEND_TRANSLUCENT)
        vc=node("VertexColor")
        tex=sample(ready/"Water"/"FlightMist.png")
        alpha=node("Multiply")
        connect(tex,alpha,"A","R")
        connect(vc,alpha,"B","A")
        prop(alpha,MP.MP_OPACITY)
        prop(product(vc,num(5.5 if additive else 1.55)),MP.MP_EMISSIVE_COLOR)
        end()

# The sky and the weather. One collection of dials is shared by every material that
# reacts to them: how dark it is, how wet the roads are and how bright the stars shine.
def collection():
    path=dest+"/MPC_Sky"
    if lib.does_asset_exist(path): return lib.load_asset(path)
    item=assets.create_asset("MPC_Sky",dest,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
    dials=[]
    for name in ("Night","Wet","Stars"):
        entry=u.CollectionScalarParameter()
        entry.set_editor_property("parameter_name",name)
        entry.set_editor_property("default_value",0.)
        dials.append(entry)
    item.set_editor_property("scalar_parameters",dials)
    if not lib.save_loaded_asset(item): raise RuntimeError("MPC_Sky")
    return item
dials=collection()
def dial(name): return node("CollectionParameter",collection=dials,parameter_name=name)
def total(a,b):
    n=node("Add")
    connect(a,n,"A");connect(b,n,"B")
    return n

# Roads and runways darken and shine when it rains, in patches like real puddles.
for name,source,span,strength in [("M_Street","asphalt_02",660,.67),("M_Strip","asphalt_track",1420,.70)]:
    if begin(name):
        coords=uv(span)
        wet=dial("Wet")
        patch=mask(sample(raw/"aerial_rocks_02_Diffuse.jpg",uv(5200)),"r")
        soak=product(wet,mix(num(.5),num(1.),patch))
        color=product(sample(raw/(source+"_Diffuse.jpg"),coords),num(strength))
        prop(product(color,mix(num(1.),num(.5),soak)),MP.MP_BASE_COLOR)
        level=node("Constant3Vector",constant=u.LinearColor(0,0,1,1))
        prop(mix(sample(raw/(source+"_nor_dx.jpg"),coords),level,product(soak,num(.82))),MP.MP_NORMAL)
        prop(mix(num(.74),mix(num(.3),num(.05),patch),wet),MP.MP_ROUGHNESS)
        end()

# The facades again, now with rooms that light up after dark. Which rooms are lit comes
# from a sheet per facade; a slow pattern over the whole city keeps towers from matching.
for index in range(6):
    if begin("M_Block"+str(index)):
        coords=uv(2880,True)
        color=sample(ready/"District"/("District%d.png"%index),coords)
        finish=sample(ready/"District"/("Finish%d.png"%index),coords)
        prop(color,MP.MP_BASE_COLOR)
        prop(mix(num(.15),num(.89),mask(finish,"r")),MP.MP_ROUGHNESS)
        prop(num(.88),MP.MP_SPECULAR)
        rooms=sample(ready/"District"/("Lit%d.png"%index),coords)
        spread=mask(sample(raw/"aerial_rocks_02_Diffuse.jpg",uv(9100,True)),"r")
        lamps=product(product(rooms,dial("Night")),mix(num(.5),num(6.5),spread))
        prop(total(product(color,num(.094)),lamps),MP.MP_EMISSIVE_COLOR)
        end()

# The dome behind everything: the air's own colour, the sun's disk and the stars.
# M_Heaven, the dome with the stars, is made in Nature.py.
if begin("M_Moon",glow=True):
    mat.set_editor_property("is_sky",True)
    prop(product(sample(ready/"Sky"/"Moon.png"),num(1.15)),MP.MP_EMISSIVE_COLOR)
    end()
# M_Rainbow is made in Light.py.
u.log("WESTHAVEN_SKY_READY")
