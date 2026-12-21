"""Rebuilds the navigation data of a map and saves it. A map resaved in a commandlet writes its RecastNavMesh without
built tiles, and PIE then has no navmesh (ContentLayout). Runs in the editor, not a commandlet (navigation build is
locked there), waiting out the map's async load lock:
UnrealEditor-Cmd <uproject> "-ExecCmds=py <path without spaces>/rebuild_navigation.py" -unattended -nopause -NullRHI
Map: the MAP environment variable (package path)."""
import os, unreal
pkg = os.environ['MAP']
unreal.EditorLoadingAndSavingUtils.load_map(pkg)
state = {'ticks': 0, 'built': False, 'handle': None}

def tick(delta):
    state['ticks'] += 1
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if state['ticks'] % 300 == 0 and state['ticks'] <= 2700:
        # Retried: the build stays locked until the map's async load lock is gone.
        unreal.SystemLibrary.execute_console_command(world, 'RebuildNavigation')
    elif state['ticks'] > 3000 and not state['built']:
        nav = unreal.NavigationSystemV1.get_navigation_system(world)
        if state['ticks'] > 6000 or (nav and not nav.is_navigation_being_built(world)):
            state['built'] = True
            for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RecastNavMesh):
                actor.modify()
            unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
            unreal.log('ContentLayout: rebuilt navigation of %s after %d ticks' % (pkg, state['ticks']))
            unreal.unregister_slate_post_tick_callback(state['handle'])
            unreal.SystemLibrary.quit_editor()

state['handle'] = unreal.register_slate_post_tick_callback(tick)
