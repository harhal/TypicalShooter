"""Renders the blueprint on Lvl_FirstPerson: SHOTS="clip:frame:azimuth,..." -> FBX/ue_<clip>_<frame>_<azimuth>.png. The level is not saved."""
import sys,os,time; sys.dont_write_bytecode=True; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from enemy import *
import math; T0=time.time(); u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(os.environ.get('MAP') or '/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson'); AS=u.get_editor_subsystem(u.EditorActorSubsystem); u.get_editor_subsystem(u.LevelEditorSubsystem).editor_set_viewport_realtime(True); W=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
s=[a for a in AS.get_all_level_actors() if isinstance(a,u.PlayerStart)][0]; o=s.get_actor_location(); f=s.get_actor_forward_vector(); yaw=s.get_actor_rotation().yaw; H=J.get('half_height',88); p=o+f*420
h=u.SystemLibrary.line_trace_single(W,p+u.Vector(0,0,50),p-u.Vector(0,0,500),u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[],u.DrawDebugTrace.NONE,True); p.z=(h.to_tuple()[4].z if h else o.z-90)+H
a=AS.spawn_actor_from_class(get('Blueprints',J['blueprint']['asset']).generated_class(),p,u.Rotator(0,0,yaw+180)); m=a.mesh; m.set_update_animation_in_editor(True); b=main_mesh().get_bounds().box_extent; d=max(b.z,b.x)*4.2
RT=u.RenderingLibrary.create_render_target2d(W,1000,1000,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB); cap=AS.spawn_actor_from_class(u.SceneCapture2D,o); cc=cap.capture_component2d; cc.texture_target=RT; cc.capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR; cc.capture_every_frame=False; cc.always_persist_rendering_state=True; cc.fov_angle=35
V=[x.split(':') for x in(os.environ.get('SHOTS') or 'Idle:0:0,Idle:0:-40').split(',')]; S=dict(i=-1,t=0)
def pose(i):
    c,k,z=V[i]; q=u.SingleAnimationPlayData(); [q.set_editor_property(x,y) for x,y in dict(anim_to_play=get('Animations',f'A_{N}_{c}'),saved_position=float(k)/30,saved_playing=False,saved_looping=False).items()]; m.set_editor_property('animation_mode',u.AnimationMode.ANIMATION_SINGLE_NODE); m.set_editor_property('animation_data',q); m.set_position(float(k)/30,False)
    [x.set_leader_pose_component(m) for x in a.get_components_by_class(u.SkeletalMeshComponent) if x!=m]   # after the edit, which makes the parts anew
    r=math.radians(yaw+180+float(z)); e=u.Vector(math.cos(r),math.sin(r),.08); q=p+e*d; cap.set_actor_location_and_rotation(q,ML.find_look_at_rotation(q,p),False,False)
def tick(dt):
    cc.capture_scene()
    if time.time()-T0<float(os.environ.get('WARM') or 150): return      # shaders
    if S['i']<0: S['i']=0; pose(0); return
    S['t']+=1
    if S['t']<90: return
    u.RenderingLibrary.export_render_target(W,RT,FBX,'ue_%s_%s_%s.png'%tuple(V[S['i']])); log('shot',V[S['i']]); S['i']+=1; S['t']=0
    if S['i']<len(V): pose(S['i'])
    else: u.unregister_slate_post_tick_callback(K); log('DONE shot'); u.SystemLibrary.execute_console_command(W,'QUIT_EDITOR')
K=u.register_slate_post_tick_callback(tick)
