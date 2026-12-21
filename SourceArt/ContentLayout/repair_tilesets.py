"""Copies Roles / SlotObjects of tile sets from their original packages (restored at the old path, references resolved by
temporary [CoreRedirects]) onto the moved ones, whose tile references were lost in the move (ContentLayout).
Usage: -run=pythonscript -script="repair_tilesets.py <pairs.csv: old,new>" """
import sys, unreal
for line in open(sys.argv[-1]):
    if not line.strip(): continue
    old, new = line.strip().split(',')
    src = unreal.EditorAssetLibrary.load_asset(old)
    dst = unreal.EditorAssetLibrary.load_asset(new)
    if not src or not dst:
        unreal.log_error('ContentLayout: repair %s: missing %s %s' % (new, bool(src), bool(dst))); continue
    for prop in ('roles', 'slot_objects'):
        dst.set_editor_property(prop, src.get_editor_property(prop))
    ok = unreal.EditorAssetLibrary.save_loaded_asset(dst, False)
    unreal.log('ContentLayout: repaired %s roles=%d slots=%d saved=%s' % (new, len(dst.roles), len(dst.slot_objects), ok))
