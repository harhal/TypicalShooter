"""Downsizes the sources of the pack textures in Saved/PackClosure.txt to 1024 px (SlumsBiome R9).

UnrealEditor-Cmd <uproject> -EnablePlugins=PythonScriptPlugin -run=pythonscript
    -script=<project>/SourceArt/PackSubset/shrink_textures.py -unattended -nopause -NullRHI
Already small textures are left alone (AlreadyDone); LODBias is adjusted by the engine.
"""
import os
import unreal

MAX_SIZE = 1024
listing = os.path.join(unreal.Paths.project_saved_dir(), 'PackClosure.txt')
actions = unreal.TextureAssetActionsBlueprintFns
errors = 0
for file in open(listing).read().split('\n'):
    if not file.endswith('.uasset'):
        continue
    path = '/Game/' + file[len('Content/'):-len('.uasset')]
    asset = unreal.load_asset(path)
    if not isinstance(asset, unreal.Texture):
        continue
    result = actions.resize_texture_source(asset, MAX_SIZE)
    if result == unreal.TextureAssetActionsBlueprintReturn.ERROR:
        errors += 1
    elif result == unreal.TextureAssetActionsBlueprintReturn.SUCCESS:
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
            errors += 1
    unreal.log('ShrinkTextures: %s %s' % (path, result))
unreal.log('ShrinkTextures: done, %d errors' % errors)
