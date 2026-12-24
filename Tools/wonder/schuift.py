"""Changes nothing. For every static mesh: does one of its materials move the points itself (World Position Offset)? Such a row counts as moving for the engine, also when it is made anew every picture;
the others smear when they are told "dirty" every picture (IslandStir.h). Reads only the asset registry and the master materials, no meshes. Result: tmp-schuift.txt in the project folder."""
import unreal as u
reg=u.AssetRegistryHelpers.get_asset_registry(); reg.search_all_assets(True)
opt=u.AssetRegistryDependencyOptions(include_soft_package_references=False,include_hard_package_references=True,include_searchable_names=False,include_soft_management_references=False,include_hard_management_references=False)
kind={}; meshes=[]
for a in reg.get_assets_by_path('/Game',recursive=True):
    c=str(a.asset_class_path.asset_name); kind[str(a.package_name)]=(c,a)
    if c=='StaticMesh': meshes.append(str(a.package_name))
memo={}
def moves(p):
    if p in memo: return memo[p]
    memo[p]=None; k=kind.get(p)
    if not k: return None
    if k[0]=='Material':
        m=k[1].get_asset(); r=False
        if m: r=bool(m.get_editor_property('use_material_attributes')) and 'attributes' or u.MaterialEditingLibrary.get_material_property_input_node(m,u.MaterialProperty.MP_WORLD_POSITION_OFFSET) is not None
        memo[p]=r; return r
    if k[0]=='MaterialInstanceConstant':
        for d in reg.get_dependencies(p,opt) or []:
            r=moves(str(d))
            if r is not None: memo[p]=r; return r
    return None
out=[]
for p in sorted(meshes):
    mats=[(str(d),moves(str(d))) for d in reg.get_dependencies(p,opt) or [] if kind.get(str(d),('',))[0] in ('Material','MaterialInstanceConstant')]
    out.append('%s|%s|%s'%(p,int(any(m[1] for m in mats)),' '.join('%s=%s'%(m[0].split('/')[-1],m[1]) for m in mats)))
open(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())+'tmp-schuift.txt','w').write('\n'.join(out))
u.log('SCHUIFT_READY %d meshes'%len(out))
