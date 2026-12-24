#!/usr/bin/env python3
"""hlsl.py <Script.py> [Material ...]: compiles the shader code of an import script HERE, in seconds, without the engine.
The import runs without a graphics card, so a slip of the pen only shows in the game, as a checkerboard. This runs the script against a stand-in for `unreal`,
takes every Custom node with the types of what is linked to it, and lets glslangValidator read it as HLSL. What it does not see: limits of the engine (samplers, usages)."""
import sys,types,re,subprocess,tempfile,os
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
class Any_:
    """Whatever is asked of it, it gives something."""
    def __init__(s,name="x"): s.__dict__["_n"]=name; s.__dict__["_p"]={}
    def __getattr__(s,k):
        if k.startswith("__"): raise AttributeError(k)
        if k in s._p: return s._p[k]
        return Any_(s._n+"."+k)
    def __setattr__(s,k,v): s._p[k]=v
    def __call__(s,*a,**k): return Any_(s._n+"()")
    def __iter__(s): return iter(())
    def __len__(s): return 0
    def __bool__(s): return True
    def __eq__(s,o): return isinstance(o,Any_) and o._n==s._n
    def __hash__(s): return hash(s._n)
    def __str__(s): return s._n
    __repr__=__str__
    def __fspath__(s): return "/nonexistent/"+s._n
    def __index__(s): return 0
    def __int__(s): return 0
    def __float__(s): return 0.
    def __add__(s,o): return s
    __radd__=__sub__=__mul__=__rmul__=__truediv__=__or__=__and__=__add__
    def __lt__(s,o): return False
    __gt__=__le__=__ge__=__lt__
    def __getitem__(s,k): return Any_(s._n+"[]")
    def __setitem__(s,k,v): pass
    def __contains__(s,k): return False
    def set_editor_property(s,k,v): s._p[k]=v
    def get_editor_property(s,k): return s._p.get(k,Any_(s._n+"."+k))
    def set_editor_properties(s,d): s._p.update(d)
class Node(Any_):
    def __init__(s,kind,mat): Any_.__init__(s,kind); s.__dict__["kind"]=kind; s.__dict__["mat"]=mat; s.__dict__["links"]={}
    __hash__=object.__hash__
    def __eq__(s,o): return s is o
class Tex(Any_): pass
nodes=[]
class Edit(Any_):
    def __getattr__(s,k):
        if k=="create_material_expression": return lambda m,cls,*a: (nodes.append(Node(cls._n.split("MaterialExpression")[-1],m)),nodes[-1])[1]
        if k=="connect_material_expressions": return lambda a,out,b,slot: (b.links.__setitem__(slot,(a,out)),True)[1]
        if k in("connect_material_property","set_material_instance_scalar_parameter_value","set_material_instance_vector_parameter_value","set_material_instance_texture_parameter_value","set_material_instance_static_switch_parameter_value"): return lambda *a,**q: True
        return Any_("ed."+k)
class Lib(Any_):
    def __getattr__(s,k):
        if k=="does_asset_exist": return lambda p: "MPC" in str(p) or "/T_" in str(p) or "/TA_" in str(p) or "/VT_" in str(p) or "Billow" in str(p)
        if k in("load_asset","find_asset_data"): return lambda p,*a: thing(p)
        if k in("save_loaded_asset","save_asset","delete_asset","make_directory","does_directory_exist"): return lambda *a,**q: True
        if k=="get_metadata_tag": return lambda *a: ""
        if k=="list_assets": return lambda *a,**q: []
        return Any_("lib."+k)
class Tools_(Any_):
    def __getattr__(s,k):
        if k=="create_asset": return lambda n,w,*a: thing(str(w)+"/"+n)
        return Any_("tools."+k)
def thing(p):
    t=Tex(str(p)); t._p["asset_import_data"]=Any_(); return t
u=types.ModuleType("unreal")
def ga(k):
    if k=="MaterialEditingLibrary": return Edit(k)
    if k in("EditorAssetLibrary",): return Lib(k)
    if k=="AssetToolsHelpers":
        h=Any_(k); h._p["get_asset_tools"]=lambda: Tools_("tools"); return h
    if k in("log","log_warning","log_error"): return lambda *a: None
    if k in("CustomInput","CustomOutput","CollectionVectorParameter","CollectionScalarParameter","AssetImportTask"): return lambda *a,**q: Any_(k)
    if k=="LinearColor": return lambda *a,**q: a
    if k=="load_asset": return lambda p,*a: thing(p)
    if k=="CustomMaterialOutputType":
        o=Any_(k)
        for i in(1,2,3,4): o._p["CMOT_FLOAT%d"%i]=i
        return o
    return Any_(k)
u.__getattr__=ga; sys.modules["unreal"]=u
WIDE=dict(WorldPosition=3,VertexNormalWS=3,PixelNormalWS=3,VertexTangentWS=3,CameraPositionWS=3,CameraVectorWS=3,ReflectionVectorWS=3,LocalPosition=3,ObjectPositionWS=3,ActorPositionWS=3,TextureCoordinate=2,Panner=2,ScreenPosition=2,Time=1,
    ScalarParameter=1,Constant=1,Constant2Vector=2,Constant3Vector=3,Constant4Vector=4,VectorParameter=3,VertexColor=3,PerInstanceRandom=1,PerInstanceCustomData=1,PerInstanceCustomData3Vector=3,PixelDepth=1,SceneDepth=1,TwoSidedSign=1,Fresnel=1,
    DepthFade=1,DistanceToNearestSurface=1,SkyAtmosphereLightDirection=3,SkyAtmosphereLightIlluminance=3,SkyAtmosphereViewLuminance=3,SkyAtmosphereDistantLightScatteredLuminance=3,SkyAtmosphereAerialPerspective=4,TextureSample=3,TextureSampleParameter2D=3,
    ParticleColor=3,TransformPosition=3,Transform=3,VertexInterpolator=3,EyeAdaptation=1,ObjectScale=3,ObjectRadius=1,ObjectBounds=3,SceneTexture=4,CloudSampleAttribute=1,DDX=3,DDY=3)
def typ(a,out,deep=0):
    if not isinstance(a,Node): return 3
    k=a.kind; p=a._p
    if k in("TextureObject","TextureObjectParameter"):
        n=str(p.get("texture","")); return "Texture2DArray" if "TA_" in n or "Array" in n else "Texture3D" if ("VT_" in n or "Billow" in n or "Volume" in n) else "Texture2D"
    if k=="Custom":
        for o in p.get("additional_outputs",[]) or []:
            if o._p.get("output_name")==out: return o._p.get("output_type",3)
        return p.get("output_type",3)
    if out in("R","G","B","A"): return 1
    if out=="RGB": return 3
    if out=="RGBA": return 4
    if out=="RG": return 2
    if k=="CollectionParameter": return 4 if "Land" in str(p.get("collection","")) or p.get("parameter_name") in("Him","Eye","ShakeA","ShakeB","SunWay","SunTint","SkyTint") else 1
    if k in("StaticSwitchParameter","Multiply","Add","Subtract","Lerp","LinearInterpolate","Divide","OneMinus","Saturate","Clamp","Abs") and deep<6:
        for v in a.links.values():
            t=typ(v[0],v[1],deep+1)
            if t!=1: return t
        return 1
    if k=="ComponentMask": return sum(1 for c in "rgba" if p.get(c) is True) or 3
    if k=="AppendVector": return min(4,sum(typ(v[0],v[1],deep+1) for v in a.links.values()))
    if k not in WIDE: unknown.add(k)
    return WIDE.get(k,3)
unknown=set()
HEAD="""struct FView { float GameTime,RealTime,RealTimeReflectionCapture,PreExposure,OneOverPreExposure,StateFrameIndexMod8; uint StateFrameIndex; float4 ViewSizeAndInvSize; float4x4 ClipToView; float3 ViewForward; float4 AtmosphereLightDirection[2],AtmosphereLightIlluminanceOnGroundPostTransmittance[2],AtmosphereLightDiscLuminance[2]; float4 SkyLightColor; float4x4 TranslatedWorldToClip; };
cbuffer Globals { FView View; FView ResolvedView; };
struct FPar { float3 WorldNormal; float4 SvPosition; float3 CameraVector; float2 TexCoords[4]; float TwoSidedSign; }; static FPar Parameters;
#define MaterialFloat float
#define MaterialFloat2 float2
#define MaterialFloat3 float3
#define MaterialFloat4 float4
#define PI 3.14159265
#define Texture2DSample(T,S,UV) T.Sample(S,UV)
#define Texture2DSampleLevel(T,S,UV,M) T.SampleLevel(S,UV,M)
#define Texture2DSampleGrad(T,S,UV,X,Y) T.SampleGrad(S,UV,X,Y)
#define Texture2DSampleBias(T,S,UV,M) T.SampleBias(S,UV,M)
#define Texture2DArraySample(T,S,UV) T.Sample(S,UV)
#define Texture2DArraySampleLevel(T,S,UV,M) T.SampleLevel(S,UV,M)
#define Texture3DSample(T,S,UV) T.Sample(S,UV)
#define Texture3DSampleLevel(T,S,UV,M) T.SampleLevel(S,UV,M)
#define DFHackToFloat(x) x
#define WSHackToFloat(x) x
"""
def build(n,i):
    p=n._p; args=[]; decl=[]
    names=[e._p.get("input_name") for e in p.get("inputs",[]) or []]
    for name in names:
        if not name: continue
        if name not in n.links: return None,"input %s is linked to nothing"%name
        t=typ(*n.links[name])
        if isinstance(t,str): decl.append("%s %s; SamplerState %sSampler;"%(t,name,name))
        else: args.append("float%s %s"%("" if t==1 else t,name))
    f=lambda w: "float%s"%("" if w==1 else w)
    outs=["inout %s %s"%(f(o._p.get("output_type",3)),o._p["output_name"]) for o in p.get("additional_outputs",[]) or []]
    w=p.get("output_type",3); text=p.get("code","")
    if "return" not in text: text="return "+text+";"
    body=HEAD+"\n".join(decl)+"\n%s Custom(%s)\n{\n#line 1\n%s\n}\n"%(f(w),", ".join(args+outs),text)
    call=["(float%s)U.%s"%("" if t==1 else t,"xyzw"[:t]) for t in [int(a.split()[0][5:] or 1) for a in args]]
    pre="".join("%s o%d=0; "%(o.split()[1],k) for k,o in enumerate(outs)); call+=["o%d"%k for k in range(len(outs))]
    tail="".join("+dot((float4)o%d.xxxx,1)"%k if o.split()[1]=="float" else "+dot(o%d.xxxx,1)"%k for k,o in enumerate(outs))
    r="Custom(%s)"%", ".join(call); r=r if w==1 else "%s.x"%r
    return body+"float4 main(float4 U:TEXCOORD0):SV_Target { %sfloat r=%s; return r%s; }\n"%(pre,r,tail),None
def main():
    path=Path(sys.argv[1]).resolve(); want=set(sys.argv[2:]); sys.argv=[str(path)]; os.chdir(path.parent.parent)
    # Pictures and models lie in the project's own Art/, not in a workshop: what is missing there counts as empty.
    rb,rt=Path.read_bytes,Path.read_text
    Path.read_bytes=lambda q: rb(q) if q.exists() else b""
    Path.read_text=lambda q,*a,**k: rt(q,*a,**k) if q.exists() else "{}"
    g={"__file__":str(path),"__name__":"__main__"}; sys.path.insert(0,str(path.parent))
    text=path.read_text(encoding="utf-8").replace("\nSKINS={}","\nSKINS=__import__('collections').defaultdict(lambda:(__import__('unreal').load_asset('skin'),)*3)")
    try: exec(compile(text,str(path),"exec"),g)
    except SystemExit: pass
    except Exception as e:
        import traceback; tb=traceback.extract_tb(e.__traceback__); at=[t for t in tb if t.filename==str(path)]
        print("the script itself stops at line %s: %r (what was made before that is checked)"%(at[-1].lineno if at else "?",e))
    d=tempfile.mkdtemp(prefix="hlsl"); jobs=[]; bad=0
    for i,n in enumerate(nodes):
        if n.kind!="Custom": continue
        m=str(n.mat).split("/")[-1]
        if want and m not in want: continue
        src,why=build(n,i)
        if why: print("%s: %s"%(m,why)); bad+=1; continue
        f=Path(d)/("%03d.frag"%i); f.write_text(src); jobs.append((m,f,n))
    def run(j): return j,subprocess.run(["glslangValidator","-D","-S","frag","-e","main","-V","-o","/dev/null",str(j[1])],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    with ThreadPoolExecutor(2) as ex:
        for (m,f,n),out in ex.map(run,jobs):
            errs=[l for l in out.stdout.splitlines() if l.startswith("ERROR") and "compilation terminated" not in l and "Linking" not in l]
            if out.returncode or errs:          # the verdict is the exit code, the lines only say where
                bad+=1; errs=errs or ["ERROR: ?:0: "+out.stdout.strip()[-200:]]; lines=n._p.get("code","").splitlines()
                for l in errs[:4]:
                    q=re.match(r"ERROR: .*?:(\d+): (.*)",l); ln=int(q.group(1)) if q else 0
                    print("%s: %s | %s"%(m,q.group(2) if q else l,lines[ln-1].strip()[:170] if 0<ln<=len(lines) else ""))
            try: f.unlink()
            except OSError: pass
    os.rmdir(d)
    if unknown: print("(taken for three numbers: %s)"%", ".join(sorted(unknown)))
    print("%s: %d pieces of shader, %s"%(path.name,len(jobs),"%d BAD"%bad if bad else "all good" if jobs else "NOTHING CHECKED")); return bad!=0 or not jobs
sys.exit(main())
