"""One snow on everything that is built: his house, the ship and all kits (ImportShip.py, ImportHouse.py) and the cars (ImportMods.py).
It lies where a surface looks up, as high as the dial Snow of MPC_Sky says (IslandWeather.cpp), with a ragged edge. With Snow at 0 the
picture is exactly what it was.
Buiten (custom primitive data 7): 0 = inside, never any snow; 1 = outside. SneeuwVanaf (8): only above this height in centimetres.
For the cars the seventh number means the opposite (Vrij): 0 = snow lies on it, 1 = it was driven clean."""
import unreal as u

PLACE, ABOVE = 7, 8
CAP = """float3 p=WP*.01; float rag=sin(p.x*5.3+2.1*sin(p.y*3.7+p.z))*sin(p.y*4.9+1.7*sin(p.x*3.1))*.5+.5;
float lies=saturate(Snow*1.3-.1); return lies*smoothstep(lerp(.95,.42,lies),lerp(1.,.72,lies),N.z+(rag-.5)*.16*step(N.z,.985))*Free;"""


def cap(node, wire, sky, inside=False):
    """How white it is here, from 0 to 1. node(kind, **props) makes an expression, wire(a, b, slot) joins two."""
    item = node("Custom", code=CAP, output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
    pins = []
    for name in ("WP", "N", "Snow", "Free"):
        p = u.CustomInput()
        p.set_editor_property("input_name", name)
        pins.append(p)
    item.set_editor_property("inputs", pins)

    def told(name, index):
        n = node("ScalarParameter", parameter_name=name, default_value=0.)
        n.set_editor_property("use_custom_primitive_data", True)
        n.set_editor_property("primitive_data_index", index)
        return n
    place = node("WorldPosition")
    free = node("Custom", code="return 1.-saturate(Vrij);" if inside is None else "return saturate(Buiten)*step(Vanaf,WP.z);", output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
    pins = []
    for name in (("Vrij",) if inside is None else ("Buiten", "Vanaf", "WP")):
        p = u.CustomInput()
        p.set_editor_property("input_name", name)
        pins.append(p)
    free.set_editor_property("inputs", pins)
    if inside is None:
        wire(told("Vrij", PLACE), free, "Vrij")
    else:
        wire(told("Buiten", PLACE), free, "Buiten")
        wire(told("SneeuwVanaf", ABOVE), free, "Vanaf")
        wire(place, free, "WP")
    wire(place, item, "WP")
    wire(node("VertexNormalWS"), item, "N")
    wire(node("CollectionParameter", collection=sky, parameter_name="Snow"), item, "Snow")
    wire(free, item, "Free")
    return item


WHITE = "return lerp(C,float3(.80,.85,.93),Cap);"
DULL = "return lerp(R,.72,Cap);"
PLAIN = "return M*(1.-Cap);"
