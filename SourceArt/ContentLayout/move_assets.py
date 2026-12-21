"""Moves assets by a plan of 'old package,new package' lines (ContentLayout, Docs/ContentLayout.md), fixing up every
referencer it can. Batches of one show which rename the engine refuses (an asset a class default or a setting names).
Run in the editor (editor closed):
UnrealEditor-Cmd <uproject> -run=pythonscript -script="<project>/SourceArt/ContentLayout/move_assets.py <plan.csv>"
  -unattended -nopause -NullRHI"""
import sys
import unreal

BATCH = 1


def read_plan(path):
    with open(path, encoding='utf-8') as f:
        return [tuple(line.strip().split(',')) for line in f if line.strip()]


def rename(tools, moves):
    data = []
    for old, new in moves:
        asset = unreal.EditorAssetLibrary.load_asset(old)
        if not asset:
            unreal.log_error('ContentLayout: cannot load %s' % old)
            continue
        folder, name = new.rsplit('/', 1)
        data.append(unreal.AssetRenameData(asset, folder, name))
    for start in range(0, len(data), BATCH):
        if not tools.rename_assets(data[start:start + BATCH]):
            unreal.log_error('ContentLayout: rename batch %d failed' % start)
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    return len(data)


def main():
    moves = read_plan(sys.argv[-1])
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    moved = rename(tools, moves)
    left = [old for old, _ in moves if unreal.EditorAssetLibrary.does_asset_exist(old)]
    unreal.log('ContentLayout: moved %d of %d, %d old paths left (redirectors: see Docs/ContentLayout.md)' % (moved, len(moves), len(left)))
    for old in left[:20]:
        unreal.log_warning('ContentLayout: still at %s' % old)


main()
