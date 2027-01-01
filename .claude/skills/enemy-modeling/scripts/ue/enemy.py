"""Shared by the Unreal steps. ENEMY json, FBX folder of new/export.py, PROJ project folder, CONTENT overrides "content" (a test in
/Game/Developers), REPLACE=1 allows writing over assets that exist."""
import unreal as u,os,json
J=json.load(open(os.environ['ENEMY'],encoding='utf-8')); N=J['name']; FBX=os.environ['FBX']; PROJ=os.environ['PROJ']; ROOT=os.environ.get('CONTENT') or J['content']; REPLACE=os.environ.get('REPLACE')=='1'
EA=u.EditorAssetLibrary; AT=u.AssetToolsHelpers.get_asset_tools(); ML=u.MathLibrary
def log(*a): u.log_warning('ENEMY '+' '.join(map(str,a)))
def fail(*a): log('FAIL',*a); raise SystemExit(1)
def folder(kind): return ROOT.format(kind)
def path(kind,name): return folder(kind)+'/'+name
def get(kind,name):
    p=path(kind,name)
    if not EA.does_asset_exist(p): fail('no asset',p)
    return u.load_asset(p)
def fresh(kind,name):
    """True when the asset is new; stops before writing over one without REPLACE."""
    e=EA.does_asset_exist(path(kind,name))
    if e and not REPLACE: fail(path(kind,name),'exists: another name, or REPLACE=1 to write over it')
    return not e
def save(a): log('saved',a.get_name()) if EA.save_loaded_asset(a,False) else fail('not saved',a.get_name())
def skeleton(): return u.load_asset(J['skeleton']) if J.get('skeleton') else get('Meshes','SK_'+N)
def main_mesh(): return get('Meshes',next(iter(J['parts'])))
def subobjects(bp):
    s=u.get_engine_subsystem(u.SubobjectDataSubsystem); L=u.SubobjectDataBlueprintFunctionLibrary; out={}
    for h in s.k2_gather_subobject_data_for_blueprint(bp):
        o=L.get_object(s.k2_find_subobject_data_from_handle(h))
        if o: out[o.get_name().replace('_GEN_VARIABLE','')]=(h,o)
    return out
