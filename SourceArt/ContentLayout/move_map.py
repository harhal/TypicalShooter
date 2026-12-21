"""Moves a One File Per Actor map loaded, so all its external actors move with it (ContentLayout).
Usage: -run=pythonscript -script="move_map.py <old package> <new package>" """
import sys, unreal
old, new = sys.argv[-2], sys.argv[-1]
world = unreal.EditorLoadingAndSavingUtils.load_map(old)
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
unreal.log('ContentLayout: loaded %s with %d actors' % (old, len(subsystem.get_all_level_actors())))
folder, name = new.rsplit('/', 1)
ok = unreal.AssetToolsHelpers.get_asset_tools().rename_assets([unreal.AssetRenameData(world, folder, name)])
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log('ContentLayout: renamed map %s' % ok)
