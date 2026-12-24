"""What lies over the paper of the map (IslandChartRoom.cpp): the painter makes a picture of a summer's day, and this makes it
the day it is outside. Waves run up the beaches, snow lies where it stays, the night is blue and windows and lamps shine in it.
The pictures themselves are painted by the game while it starts. The small language to write materials in comes from the first
half of Nature.py; this file has its own stamp."""
import hashlib
from pathlib import Path
HERE=Path(__file__).resolve()
exec(compile(HERE.with_name("Nature.py").read_text(encoding="utf-8").split("# Pictures that changed")[0].replace("HERE=Path(__file__).resolve()",""),"NatureHalf","exec"))
STAMP=hashlib.md5(HERE.read_bytes()).hexdigest()[:12]

def sheet(name,path,colour):
    """A picture the game puts in; until then one of the engine that has the same kind of numbers."""
    tex=lib.load_asset(path)
    if not tex: raise RuntimeError("missing "+path)
    n=node("TextureSampleParameter2D",texture=tex); n.set_editor_property("parameter_name",name)
    n.set_editor_property("sampler_source",u.SamplerSourceMode.SSM_FROM_TEXTURE_ASSET)       # tiles end at their edge, scrolls go round
    n.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_COLOR if colour else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    return n

if begin("M_Kaart",True,u.MaterialShadingModel.MSM_UNLIT,u.BlendMode.BLEND_TRANSLUCENT,False):
    mat.set_editor_property("disable_depth_test",True)
    look=sheet("Look","/Engine/EngineResources/WhiteSquareTexture",True)
    lit=sheet("Lit",DEST+"/Scenery/SkyPlan",False)
    # The same lights a few steps blurred: a warm haze over every town, and what is left of a lamp from high up.
    haze=sheet("Lit",DEST+"/Scenery/SkyPlan",False); haze.set_editor_property("mip_value_mode",u.TextureMipValueMode.TMVM_MIP_BIAS); haze.set_editor_property("const_mip_value",3)
    dye=node("VertexColor"); clock=node("Time",ignore_pause=True)
    inked=code("""// All of it is mixed as the eye sees it, not as light adds up: it is a drawing.
float3 g=pow(max(Look,0.),1./2.2);
float grey=dot(g,float3(.30,.59,.11));
// Under a half it is water: how far from the shore, up to 64 metres. Above that it is land: how well snow stays there.
float d=(1.-2.*N)*64.,wide=max(fwidth(d),.02),near=1.-smoothstep(2.5,7.,wide);
if(N<.497 && near>0.) {
    // Two waves behind one another roll to the beach and break there.
    float far=d/17.+T*.11,crest=abs(frac(far)-.5)*17.,size=(.55+.35*sin(floor(far)*2.4))*(1.-smoothstep(12.,34.,d));
    float foam=(1.-smoothstep(.7,.7+max(1.1,wide*1.2),crest))*size*.62;
    float lap=1.6+1.1*sin(T*.7);
    foam=max(foam,(1.-smoothstep(lap,lap+max(.8,wide),d))*.75);
    g=lerp(g,float3(.95,.99,1.),foam*near);
}
if(N>.503) {
    float keep=saturate((N-.5)*2.),cover=smoothstep(0.,.9,Snow*1.1-(1.-keep)*.95)*(.93-(1.-keep)*.72);
    // White in the light and blue in the shade; what was light or dark before still shows a little.
    float sun=smoothstep(.08,.80,grey);
    g=lerp(g,lerp(float3(.57,.70,.93),float3(1.,1.,1.),sun),cover);
}
// Rain makes everything a little darker, and the sea a little greyer.
g=lerp(g,lerp(grey.xxx,g,N<.5?.72:.92)*.84,Wet);
// The night: blue, with moonlight on whatever is light, a golden glow over every town and the lamps and windows themselves.
grey=dot(g,float3(.30,.59,.11));
g=lerp(g,g*float3(.16,.25,.50)+grey*grey*float3(.03,.10,.15),Night);
g=lerp(g,float3(.90,.50,.13),smoothstep(0.,.17,Haze)*.72*Night);
g=lerp(g,float3(1.,.83,.40),saturate(Lit*1.35)*Night);
return pow(saturate(g),Krom);""",{"Look":(look,"RGB"),"N":(look,"A"),"Lit":(lit,"R"),"Haze":(haze,"R"),"T":clock,"Night":number("Night",0.),"Snow":number("Snow",0.),"Wet":number("Wet",0.),"Krom":number("Krom",1.)})
    prop(inked,MP.MP_EMISSIVE_COLOR); prop((dye,"A"),MP.MP_OPACITY)
    end()
u.log("KAART ready")
