"""The paper of the map (M_Kaart) as the card draws it, without the game: takes proef/papier_look.tga and proef/papier_lit.tga (made by
tmp/papier.cpp with the painter of the game) and writes proef/<name>.png for day, night, snow and rain. Not part of the game: nothing is saved."""
import os
import unreal as u
ROOT=u.Paths.convert_relative_path_to_full(u.Paths.project_dir()); FROM=ROOT+"proef/"
def picture(name,colour):
    task=u.AssetImportTask(); task.set_editor_property("filename",FROM+name+".tga"); task.set_editor_property("destination_path","/Game/Proef"); task.set_editor_property("automated",True); task.set_editor_property("save",False); task.set_editor_property("replace_existing",True)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]); t=u.load_asset("/Game/Proef/"+name)
    if not t: raise RuntimeError("no "+name)
    t.set_editor_property("srgb",colour); t.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON if colour else u.TextureCompressionSettings.TC_GRAYSCALE)
    t.set_editor_property("never_stream",True); t.set_editor_property("address_x",u.TextureAddress.TA_CLAMP); t.set_editor_property("address_y",u.TextureAddress.TA_CLAMP); return t
look,lit=picture("papier_look",True),picture("papier_lit",False)
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
paper=u.load_asset("/Game/Island/M_Kaart")
skin=u.MaterialLibrary.create_dynamic_material_instance(world,paper)
skin.set_texture_parameter_value("Look",look); skin.set_texture_parameter_value("Lit",lit)
for name,side,night,snow,wet in (("dag",1600,0.,0.,0.),("nacht",1600,.82,0.,0.),("sneeuw",1600,0.,1.,0.),("nachtsneeuw",1600,.82,1.,0.),("regen",1600,0.,0.,1.),("nachtgroot",4096,.82,0.,0.),("sneeuwgroot",4096,0.,1.,0.)):
    for k,v in (("Night",night),("Snow",snow),("Wet",wet)): skin.set_scalar_parameter_value(k,v)
    target=u.RenderingLibrary.create_render_target2d(world,side,side,u.TextureRenderTargetFormat.RTF_RGBA8)
    u.AutomationLibrary.finish_loading_before_screenshot()
    for _ in range(2): u.RenderingLibrary.clear_render_target2d(world,target); u.RenderingLibrary.draw_material_to_render_target(world,target,skin)
    u.RenderingLibrary.export_render_target(world,target,FROM,name+".png"); u.log("KAARTPROEF "+name)
