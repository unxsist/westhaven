"""Generate the three tiny project materials using the installed Unreal editor."""
import unreal as ue

assets = ue.AssetToolsHelpers.get_asset_tools()
edit = ue.MaterialEditingLibrary
library = ue.EditorAssetLibrary
library.make_directory("/Game/Island")


def material(name, vertex=False, glow=False):
    path = "/Game/Island/" + name
    if library.does_asset_exist(path):
        return
    mat = assets.create_asset(name, "/Game/Island", ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("two_sided", vertex)
    if glow:
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    if vertex:
        node = edit.create_material_expression(mat, ue.MaterialExpressionVertexColor, -400, 0)
    else:
        node = edit.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -400, 0)
        node.set_editor_property("parameter_name", "Tint")
        node.set_editor_property("default_value", ue.LinearColor(0.7, 0.7, 0.7, 1))
    prop = ue.MaterialProperty.MP_EMISSIVE_COLOR if glow else ue.MaterialProperty.MP_BASE_COLOR
    if not edit.connect_material_property(node, "", prop):
        raise RuntimeError("Color connection failed for " + name)
    if not glow:
        rough = edit.create_material_expression(mat, ue.MaterialExpressionScalarParameter, -400, 220)
        rough.set_editor_property("parameter_name", "Roughness")
        rough.set_editor_property("default_value", 0.88 if vertex else 0.58)
        edit.connect_material_property(rough, "", ue.MaterialProperty.MP_ROUGHNESS)
    if not vertex:
        edit.set_base_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(mat)
    if not library.save_loaded_asset(mat):
        raise RuntimeError("Can't save " + path)


material("M_Paint")
material("M_Light", glow=True)
material("M_Land", vertex=True)
ue.log("EILAND_MATERIALS_READY")

import runpy
from pathlib import Path
runpy.run_path(str(Path(__file__).with_name("Surfaces.py")))
# What a project that begins with nothing hasn't got yet, and no other script brings in.
runpy.run_path(str(Path(__file__).with_name("Fresh.py")))
runpy.run_path(str(Path(__file__).with_name("Signs.py")))           # tea and seeds instead of beer and tobacco on the old shops

# The open world: ground, leaves, windows and lamps at night, textured skins.
runpy.run_path(str(Path(__file__).with_name("Nature.py")))
# The racetrack, the way there, and the sea.
runpy.run_path(str(Path(__file__).with_name("Tale.py")))
# Everything that grows, stone, and water that falls.
runpy.run_path(str(Path(__file__).with_name("Land.py")))
# The clouds, the dome of the sky, puddles and glowing markers; then the water, below and above.
runpy.run_path(str(Path(__file__).with_name("Light.py")))
runpy.run_path(str(Path(__file__).with_name("Sea.py")))
# What lies over the paper of the map: night, snow and waves.
runpy.run_path(str(Path(__file__).with_name("Kaart.py")))
# The mark of a sliding tyre.
runpy.run_path(str(Path(__file__).with_name("Tread.py")))

# The spectators and pilots use the same tintable material as the hard surfaces.
paint = library.load_asset("/Game/Island/M_Paint")
edit.set_base_material_usage(paint, ue.MaterialUsage.MATUSAGE_SKELETAL_MESH)
edit.recompile_material(paint)
if not library.save_loaded_asset(paint, False):
    raise RuntimeError("Unable to persist skeletal shader usage")

# The hero, his friends and the sea animals, his house, the cruise ship and the launch centre
# (it reuses the materials of the ship, so it comes after it). Each only imports what changed.
for part,folder in (("ImportHero.py","Hero"),("ImportPet.py","Pet"),("DinoArt.py","Dino"),("ImportFarm.py","Farm"),("ImportHouse.py","House"),("ImportShip.py","Ship"),("ImportSpace.py","Space"),("ImportBuild.py","Build"),("ImportWork.py","Work"),("ImportRide.py","Ride"),("ImportJeep.py","Jeep"),("ImportWagens.py","Wagens"),("ImportPark.py","Park"),("ImportPen.py","Pen"),("ImportSpel.py","Spel"),("ImportKlein.py","Klein")):
    if (Path(__file__).parents[1]/"Art"/folder).exists() and Path(__file__).with_name(part).exists():
        runpy.run_path(str(Path(__file__).with_name(part)),run_name="__main__")

# The animals he rides on and meets (they wear the fur of the dogs), and the chest that two open together.
runpy.run_path(str(Path(__file__).with_name("DierenArt.py")),run_name="__main__")
if not library.does_asset_exist("/Game/Samen/SM_SchatKist"): runpy.run_path(str(Path(__file__).with_name("ImportSamen.py")),run_name="__main__")

# Converted community vehicles, each with its own materials.
runpy.run_path(str(Path(__file__).with_name("ImportMods.py")))
# Their insides, with the same surfaces, for the view from the seat.
runpy.run_path(str(Path(__file__).with_name("ImportCabin.py")))

# The shops, houses, streets and squares of the cities (Art/Stad, made by Tools/stad). After the ship and the vehicles:
# it borrows a texture of the one and tells the paint of the others that parked cars are many at once.
runpy.run_path(str(Path(__file__).with_name("StadArt.py")))
# The bending streets and quays of round six; it borrows the pictures and helpers of the script above.
runpy.run_path(str(Path(__file__).with_name("WijkArt.py")))

# The new buildings of the cities (Art/Gevel, made by Tools/gevel); after StadArt.py, whose paint and windows they wear.
runpy.run_path(str(Path(__file__).with_name("GevelArt.py")))
# Winter and Christmas (Art/Kerst, made by Tools/kerst). It has its own materials and borrows nothing.
runpy.run_path(str(Path(__file__).with_name("KerstArt.py")))
runpy.run_path(str(Path(__file__).with_name("DorpArt.py")))
# The long adventure (Art/Tocht, made by Tools/tocht): the volcano from inside. After the town: it borrows its wood, steel, paint and cloth.
runpy.run_path(str(Path(__file__).with_name("TochtArt.py")))
# The great buildings (Art/Plek, made by Tools/plek): the stadium, the castle and the rest. They wear the paint, wood and windows of the town.
runpy.run_path(str(Path(__file__).with_name("PlekArt.py")))
# The working places (Art/Werf, made by Tools/werf): airfield, ports, oil rig, launch centre. After the town and the great buildings: they lend their materials.
runpy.run_path(str(Path(__file__).with_name("WerfArt.py")))
# The railway (Art/Rail, made by Tools/rail). After the ship, the town and the great buildings: it borrows their brick, wood, brass and grass.
runpy.run_path(str(Path(__file__).with_name("ImportRail.py")))
# Fireworks: sparks and smoke that the graphics card moves. After Light.py (the picture of smoke).
runpy.run_path(str(Path(__file__).with_name("VuurArt.py")))
runpy.run_path(str(Path(__file__).with_name("StadionArt.py")))        # after ImportHero.py: the teams of the stadium
runpy.run_path(str(Path(__file__).with_name("StadionBouw.py")))       # its building, square, evenings and paintings (Tools/stadion/bouw.py)
# The crossings of the country roads (Art/Bruggen, made by Tools/bruggen). They wear the stone and wood of the great buildings.
runpy.run_path(str(Path(__file__).with_name("BruggenArt.py")))
runpy.run_path(str(Path(__file__).with_name("WonderArt.py")))         # what the hidden director puts on the stage (Tools/wonder)
runpy.run_path(str(Path(__file__).with_name("Spelers.py")))           # the faces on the cards of who plays
if Path(__file__).with_name("ImportWiel.py").exists(): runpy.run_path(str(Path(__file__).with_name("ImportWiel.py")))      # the pencil in the wheel
