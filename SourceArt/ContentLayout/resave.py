"""Resaves the packages listed (Content/... files, e.g. find_stale.py output) and the maps (all actors touched), so their
references are written with the current paths; run with temporary [CoreRedirects] PackageRedirects (ContentLayout)."""
import sys, unreal
maps = []
for line in open(sys.argv[-1]):
    f = line.strip()
    if not f: continue
    pkg = '/Game/' + f[len('Content/'):].rsplit('.', 1)[0]
    if '__External' in pkg: continue
    if f.endswith('.umap'):
        maps.append(pkg); continue
    asset = unreal.EditorAssetLibrary.load_asset(pkg)
    ok = bool(asset) and unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
    unreal.log('ContentLayout: resaved %s %s' % (pkg, ok))
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for pkg in maps + ['/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson']:
    unreal.EditorLoadingAndSavingUtils.load_map(pkg)
    world = unreal.EditorLevelLibrary.get_editor_world() if hasattr(unreal, 'EditorLevelLibrary') else None
    for actor in actors.get_all_level_actors():
        actor.modify()
    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    unreal.log('ContentLayout: resaved map %s' % pkg)
