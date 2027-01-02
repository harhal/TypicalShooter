# Builds the rigged tie parasite: one mesh, bones, poses on the nine necks, clips. blender -b --python rig.py -- <workers> <out>
import bpy, bmesh, sys, math, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import parts as P, sting as G
from mathutils import Vector, Matrix, Quaternion
from mathutils.bvhtree import BVHTree
SRC, OUT = sys.argv[sys.argv.index('--') + 1:][:2]
NAME = 'TieParasite'; HH = 32.0
PORT = {'M1': (5.91, 149.06, 1.02), 'M2': (6.84, 149.38, 1), 'M3': (8.29, 149.44, 1), 'F1': (5.84, 149.09, 0.95), 'F2': (7.09, 149.44, 0.96),
        'F3': (6.87, 149.50, 0.96), 'U1': (6.05, 149.29, 1), 'U2': (6.35, 149.26, 0.99), 'U3': (7.23, 149.70, 0.98)}
TN, TS = 8, P.TIE_LEN / 8
V = Vector; rad = math.radians
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene; S.unit_settings.scale_length = .01; S.render.fps = 30
def mat(name, col, emit=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*col, 1)
    if emit: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = emit
    return m
MATS = [mat('Shell', (.10, .085, .09)), mat('Joint', (.04, .035, .038)), mat('Glow', (1, .012, .012), 2), mat('Tie', (.16, .012, .016))]

# ---- poses: bone -> world matrix (Y along the bone, Z the outer face)
LEGS = {'fl': (1, -1), 'fr': (-1, -1), 'bl': (1, 1), 'br': (-1, 1)}
ORDER = [('root', None), ('module', 'root'), ('knot', 'module'), ('tail', 'knot')] + [(f'tie_0{i+1}', f'tie_0{i}' if i else 'tail') for i in range(TN)] + [(f'rib_{i+1:02d}', 'tail') for i in range(G.RN)]
for s in 'lr': ORDER += [(f'arm_{s}_{i+1}', f'arm_{s}_{i}' if i else 'module') for i in range(P.ARM_N)]
for l in LEGS: ORDER += [(f'leg_{l}_{i+1}', f'leg_{l}_{i}' if i else 'module') for i in range(4)]

def rest_arms(M, open_=1.0, lift=0.0, hug=0.0):
    out = {}
    for s, n in ((1, 'l'), (-1, 'r')):
        p = V((2.6, P.MOD_TOP + .6, 1.4)); a = rad(48 + 22 * (open_ - 1))
        for i in range(P.ARM_N):
            rise = rad((16, 12, 2, -8, -14)[i] + lift * (i + 1) / 2)
            along = V((math.sin(a) * math.cos(rise), -math.cos(a) * math.cos(rise), math.sin(rise)))
            o = V((math.cos(a), math.sin(a), 0)) * .55 + V((0, 0, .85)); f = lambda v: V((v.x * s, v.y, v.z))
            out[f'arm_{n}_{i+1}'] = M @ P.frame(f(p), f(along), f(o)); p = p + along * P.ARM_LEN; a -= rad((6, 30, 34, 34, 0)[i]) * (1 + hug - .35 * (open_ - 1))
    return out

def leg_pose(M, l, foot):
    """Hip, thigh, shin, claw from the module to the foot point (world)."""
    s, f = LEGS[l]; hip = M @ V((s * 2.7, .2 + f * 1.5, 1.4)); d = foot - hip; up = V((0, 0, 1)); flat = V((d.x, d.y, 0))
    if flat.length < 1: flat = V((s, f * .6, 0))
    d2 = flat.normalized(); L = P.LEG; out = {}
    x, z = flat.length, d.z
    a0, a3 = rad(18), rad(-66)
    x -= L[0] * math.cos(a0) + L[3] * math.cos(a3); z -= L[0] * math.sin(a0) + L[3] * math.sin(a3)
    r = max(3.0, min(L[1] + L[2] - .05, math.hypot(x, z))); base = math.atan2(z, x)
    k = math.acos(max(-1, min(1, (L[1]**2 + r*r - L[2]**2) / (2 * L[1] * r)))); a1 = base + k
    e = V((math.cos(a1), 0, math.sin(a1))) * L[1]; a2 = math.atan2(r * math.sin(base) - e.z, r * math.cos(base) - e.x)
    p = hip
    for i, a in enumerate((a0, a1, a2, a3)):
        al = d2 * math.cos(a) + up * math.sin(a); o = -d2 * math.sin(a) + up * math.cos(a)
        out[f'leg_{l}_{i+1}'] = P.frame(p, al, o); p = p + al * L[i]
    return out

def leg_rel(M, l, az, pitches, scale=1.0):
    """Angles in the frame of the module: in the air, on the back, folded."""
    s, f = LEGS[l]; R = M.to_3x3(); p = V((s * 2.7, .2 + f * 1.5, 1.4)); d = V((s * math.cos(az), math.sin(az) * f, 0)); out = {}
    for i, a in enumerate(pitches):
        a = rad(a); al = d * math.cos(a) + V((0, 0, math.sin(a))); o = -d * math.sin(a) + V((0, 0, math.cos(a)))
        out[f'leg_{l}_{i+1}'] = M @ P.frame(p, al, o) @ Matrix.Diagonal((scale, scale, scale, 1)); p = p + al * P.LEG[i] * scale
    return out

def tie_curve(k, angles):
    """Angles of the eight segments in the plane of the module: 0 = straight on along +Y, 90 = up (out of the face)."""
    out = {}; p = V((0, 2.4, 0))
    for i, a in enumerate(angles):
        a = rad(a); t = V((0, math.cos(a), math.sin(a))); n = V((0, -math.sin(a), math.cos(a)))
        out[f'tie_0{i+1}'] = k @ P.frame(p, t, -n); p = p + t * TS
    return out
SCORP = (62, 96, 120, 152, 184, 212, 212, 212)        # raised over the back, the tip ahead
def knot_of(M): return M @ Matrix.Translation((0, P.MOD_BOTTOM - .2, 1.5))

def whole(p):
    """The tail stands on the knot and points ahead; the band is away unless the pose has it out."""
    if 'tail' not in p: p['tail'] = Matrix.Translation(p['knot'] @ V((0, 2.4, 0)))
    for i in range(G.RN): p.setdefault(f'rib_{i+1:02d}', p['tail'] @ Matrix.Diagonal((.001, .001, .001, 1)))
    return p
HIP_H = 15.2
def loose(h=0.0, tilt=14.0, roll=0.0, feet=None, tie=SCORP, sway=0.0, shift=(0, 0), **arms):
    """On its legs, faces -Y, the floor is z = 0."""
    M = Matrix.Translation((shift[0], shift[1], HIP_H + h)) @ Matrix.Rotation(rad(roll), 4, 'Y') @ Matrix.Rotation(rad(tilt), 4, 'X')
    pose = {'root': Matrix.Identity(4), 'module': M, 'knot': knot_of(M), **rest_arms(M, **arms)}
    for l in LEGS: pose.update(leg_pose(M, l, (feet or {}).get(l) or home(l)))
    t = tie_curve(pose['knot'], tie)
    if sway: q = pose['knot']; X = q @ Matrix.Rotation(rad(sway), 4, 'Z') @ q.inverted(); t = {n: X @ m for n, m in t.items()}
    pose.update(t); return pose
def home(l):
    s, f = LEGS[l]; az = rad(28 if f < 0 else 32) * f; r = 25.5
    return V((s * (2.7 + r * math.cos(az) * .82), .2 + f * 1.5 + r * math.sin(az) * 1.25, 0))

# ---- the nine necks
def worker(name):
    with bpy.data.libraries.load(os.path.join(SRC, f'OfficeWorker_{name}.blend')) as (a, b): b.objects = ['OfficeWorker_' + name]
    with bpy.data.libraries.load(os.path.join(SRC, 'OfficeWorker_Implants.blend')) as (a, c): c.objects = ['OfficeWorker_Implant_N1']
    py, pz, sc = PORT[name]; port = V((0, 9 * sc, HH + 2 * sc)); col = bpy.data.collections.new('Worker_' + name); S.collection.children.link(col); res = []
    for o, off in ((b.objects[0], V()), (c.objects[0], V())):
        for m in list(o.modifiers): o.modifiers.remove(m)
        o.parent = None; o.data = o.data.copy(); fit = o.data.shape_keys.key_blocks.get('Fit_' + name) if 'Implant' in o.name else None; fit = [k.co.copy() for k in fit.data] if fit else None; o.shape_key_clear()
        if fit: o.data.vertices.foreach_set('co', [x for k in fit for x in k])
        mw = Matrix.Translation(port) @ Matrix.Scale(sc, 4) @ Matrix.Translation(off - V((0, -py, pz)))
        o.data.transform(mw); o.matrix_world = Matrix.Identity(4); col.objects.link(o); o.name = f'W_{name}_{len(res)}'; res.append(o)
    trees = [BVHTree.FromPolygons([v.co for v in o.data.vertices], [list(p.vertices) for p in o.data.polygons]) for o in res]
    col.hide_render = True
    return trees, port, sc

def worn(name):
    trees, port, sc = worker(name)
    def hit(p, d, far=1e4):
        h = [x for x in (t.ray_cast(p, d, far) for t in trees) if x[0]]
        return min(h, key=lambda q: q[3])[0] if h else None
    face = min((hit(port + V((x, -30, z)), V((0, 1, 0))) or port).y for x in (-2, 0, 2) for z in (-3, -1, 1, 3))
    base = V((0, face + .1, port.z - .2)); M = P.frame(base, V((0, 0, -1)), V((0, -1, 0)))
    pose = {'root': Matrix.Identity(4), 'module': M, 'knot': knot_of(M)}
    # the ring: round the bare neck, over the edge of the shirt's collar. For every direction and height the outer surface;
    # then the line of least radius that climbs gently
    nape = hit(V((0, port.y + 40, port.z + 9.5)), V((0, -1, 0))); cy = port.y + .55 * (nape.y - port.y); A = list(range(30, 181, 10)); Z = [.5 * i for i in range(2, 23)]; rr = {}
    for a in A:
        d = V((math.sin(rad(a)), -math.cos(rad(a)), 0))
        for j, dz in enumerate(Z):
            best = 0
            for s in (-1, 1):
                for e in (-.6, 0, .6):
                    c = V((0, cy, port.z + dz + e)); D = V((d.x * s, d.y, 0)); h = hit(c + D * 17, -D, 17); best = max(best, (h - c).length if h else 0)
            rr[a, j] = best if best > .8 else 99
    cost = {(A[0], j): rr[A[0], j] + 2.5 * abs(Z[j] - 2.5) for j in range(len(Z))}; came = {}
    for a0, a1 in zip(A, A[1:]):
        for j in range(len(Z)):
            k = min(range(max(0, j - 2), min(len(Z), j + 3)), key=lambda k: cost[a0, k] + .9 * (Z[j] - Z[k]) ** 2)
            cost[a1, j] = cost[a0, k] + .9 * (Z[j] - Z[k]) ** 2 + rr[a1, j]; came[a1, j] = k
    j = min(range(len(Z)), key=lambda j: cost[A[-1], j]); path = [(A[-1], j)]
    for a in reversed(A[1:]): j = came[a, j]; path.append((A[A.index(a) - 1], j))
    path.reverse(); R = [rr[q] for q in path]; H = [Z[j] for _, j in path]
    for _ in range(2): H = [H[0]] + [(a + 2 * b + c) / 4 for a, b, c in zip(H, H[1:], H[2:])] + [H[-1]]
    size = 1.0                                                # of a link, the same along and across: an uneven one turns the last link on the way through FBX
    for _ in range(5):
        gap = .95 * size                                      # half of a link's thickness
        curve = [base + V((2.6, -1.3, 2.6))] + [V((math.sin(rad(a)) * (r + gap), cy - math.cos(rad(a)) * (r + gap), port.z + h)) for a, r, h in zip(A, R, H) if a >= 40]
        L = [0]
        for a, b in zip(curve, curve[1:]): L.append(L[-1] + (b - a).length)
        seg = (L[-1] - .5) / P.ARM_N; size = seg / P.ARM_LEN
    print('RING', name, 'axis %.1f' % (cy - port.y), 'r', ' '.join('%.1f' % r for r in R), '| z', ' '.join('%.1f' % h for h in H))
    def at_len(s):
        i = next((k for k in range(len(L) - 1) if s <= L[k + 1] + 1e-6), len(L) - 2); return curve[i].lerp(curve[i + 1], (s - L[i]) / (L[i + 1] - L[i]))
    pts = [at_len(seg * i) for i in range(P.ARM_N + 1)]; c = V((0, cy, 0)); gaps = []
    for i in range(P.ARM_N):
        a, b = pts[i], pts[i + 1]; mid = (a + b) / 2; out = V((mid.x, mid.y - cy, 0))
        for t in (.25, .5, .75):
            q = a.lerp(b, t); d = V((q.x, q.y - cy, 0)); h = hit(V((0, cy, q.z)) + d.normalized() * 17, -d.normalized(), 17); gaps.append(d.length - gap - ((h - V((0, cy, q.z))).length if h else 0))
        for s, n in ((1, 'l'), (-1, 'r')):
            f = lambda v: V((v.x * s, v.y, v.z)); pose[f'arm_{n}_{i+1}'] = P.frame(f(a), f(b) - f(a), f(out)) @ Matrix.Diagonal((size, size, size, 1))
    print('   scale %.2f' % size, 'gap to the surface', ' '.join('%.1f' % g for g in gaps))
    # the tie hangs on the chest
    p = pose['knot'] @ V((0, 2.4, 0)); ys = []
    for i in range(int(P.TIE_LEN) + 3):
        z = p.z - i; w = P.tie_half_width(min(i, P.TIE_LEN)); h = [hit(V((x * w, -60, z)), V((0, 1, 0))) for x in (-1, -.5, 0, .5, 1)]; ys.append(min([q.y for q in h if q] + [40]) - .8)
    y, run = p.y, [p.y]
    for i in range(1, len(ys)):
        ahead = min((ys[j] - y) / (j - i + 1) for j in range(i, min(i + 9, len(ys)))); y += max(-.9, min(.16, ahead)); y = min(y, ys[i]); run.append(y)
    line = [V((0, run[i], p.z - i)) for i in range(len(run))]; q = p; i = 0
    for n in range(TN):
        tgt = None
        for a, b in zip(line, line[1:]):                     # the next joint: TS away from this one along the drape
            if (b - q).length >= TS and (a - q).length < TS: u = (TS - (a - q).length) / max(1e-6, (b - q).length - (a - q).length); tgt = a.lerp(b, u)
        tgt = tgt or q + V((0, 0, -TS)); al = tgt - q; nrm = V((1, 0, 0)).cross(al)
        pose[f'tie_0{n+1}'] = P.frame(q, al, nrm if nrm.y < 0 else -nrm); q = q + al.normalized() * TS
    for l in LEGS: pose.update(leg_rel(M, l, rad(70), (-35, 150, -150, 160), .06))
    return pose

# ---- the mesh, built in the bind pose: tie straight, the band laid out behind it
BIND = whole(loose(tie=(35,) * TN)); q = BIND['tail'].translation.copy()
for i, L in enumerate(G.RIB): BIND[f'rib_{i+1:02d}'] = P.frame(q, V((0, -1, 0)), V((0, 0, 1))); q = q + V((0, -L, 0))
verts, faces, mats, wts, loc = [], [], [], [], []
def add(mesh, bone, part):
    """The normals outwards part by part, then into the bone."""
    o = P.to_object(mesh, 'tmp', MATS); b = len(verts); me = o.data
    if not part:
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4)
        E = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > rad(22) and e.link_faces[0].material_index != 2 and e.link_faces[1].material_index != 2]
        bmesh.ops.bevel(bm, geom=E, offset=.13, offset_type='OFFSET', segments=2, profile=.6, affect='EDGES', clamp_overlap=True); bm.to_mesh(me); bm.free()
    for v in me.vertices: verts.append(BIND[bone] @ v.co); wts.append({bone: 1.0}); loc.append((v.co.x, v.co.y, part))
    for p in me.polygons: faces.append([b + i for i in p.vertices]); mats.append(p.material_index)
    bpy.data.objects.remove(o)
add(P.module(), 'module', 0); add(P.knot(), 'knot', 0)
for s in 'lr':
    for i in range(P.ARM_N): add(P.arm(i), f'arm_{s}_{i+1}', 0)
for l in LEGS:
    for i in range(4): add(P.leg(i), f'leg_{l}_{i+1}', 0)
flat_tie = P.tie().v; t0 = len(verts); add(P.tie(), 'tie_01', 1); t1 = len(verts); ribs = []
for i, L in enumerate(G.RIB):
    a = len(faces); add(P.band(i, L), f'rib_{i+1:02d}', 2); n = max(2, round(L / 3.0)); ribs += [(a + (len(faces) - a) // n * j, (len(faces) - a) // n) for j in range(n)]
for i in range(t0, t1):
    y = loc[i][1]; u = y / TS - .5; k = max(0, min(TN - 2, int(math.floor(u)))); f = max(0, min(1, u - k)); wts[i] = {f'tie_0{k+1}': 1 - f, f'tie_0{k+2}': f}
me = bpy.data.meshes.new(NAME); me.from_pydata([tuple(v) for v in verts], [], faces)
for m in MATS: me.materials.append(m)
for p, i in zip(me.polygons, mats): p.material_index = i
at = me.attributes.new('Local', 'FLOAT_VECTOR', 'POINT')
for i, q in enumerate(loc): at.data[i].vector = q
pl = me.attributes.new('Plate', 'INT', 'FACE')
for j, (a, n) in enumerate(ribs):
    for i in range(a, a + n): pl.data[i].value = j + 1
for p in me.polygons: p.use_smooth = True
me.set_sharp_from_angle(angle=rad(38)); obj = bpy.data.objects.new(NAME + '_Body', me); S.collection.objects.link(obj)
arm = bpy.data.armatures.new('Armature'); A = bpy.data.objects.new('Armature', arm); S.collection.objects.link(A)
bpy.context.view_layer.objects.active = A; bpy.ops.object.mode_set(mode='EDIT')
LEN = lambda n: G.RIB[int(n[-2:]) - 1] if n.startswith('rib') else TS if n.startswith('tie') else P.ARM_LEN if n.startswith('arm') else P.LEG[int(n[-1]) - 1] if n.startswith('leg') else 5.0
for n, par in ORDER:
    b = arm.edit_bones.new(n); b.head = (0, 0, 0); b.tail = (0, LEN(n), 0); b.matrix = BIND[n].normalized(); b.length = LEN(n)
    if par: b.parent = arm.edit_bones[par]
bpy.ops.object.mode_set(mode='OBJECT')
for n, _ in ORDER: obj.vertex_groups.new(name=n)
for i, w in enumerate(wts):
    for n, x in w.items():
        if x > 1e-4: obj.vertex_groups[n].add([i], x, 'REPLACE')
obj.modifiers.new('Armature', 'ARMATURE').object = A; obj.parent = A
obj.shape_key_add(name='Basis'); assert len(flat_tie) == t1 - t0
for n_, a_ in G.SHAPES.items():
    sk = obj.shape_key_add(name=n_, from_mix=False)
    for i in range(t0, t1): sk.data[i].co = BIND['tie_01'] @ G.folded(flat_tie[i - t0], *a_)
REST = {b.name: b.matrix_local.copy() for b in arm.bones}

def key(act, frame, pose, last={}):
    pose = whole(dict(pose))
    for n, par in ORDER:
        pb = A.pose.bones[n]; loc_ = (pose[par].inverted() @ pose[n]) if par else pose[n]; rest = (REST[par].inverted() @ REST[n]) if par else REST[n]
        b = rest.inverted() @ loc_; l, q, s = b.decompose(); pq = last.get((act.name, n))
        if pq and q.dot(pq) < 0: q.negate()
        last[act.name, n] = q.copy(); pb.rotation_mode = 'QUATERNION'; pb.location, pb.rotation_quaternion, pb.scale = l, q, s
        for c in ('location', 'rotation_quaternion', 'scale'): pb.keyframe_insert(c, frame=frame)
def clip(name, frames):
    act = bpy.data.actions.new(f'A_{NAME}_{name}'); act.use_fake_user = True; A.animation_data_create(); A.animation_data.action = act
    if act.slots: A.animation_data.action_slot = act.slots[0]
    for f, pose in enumerate(frames): key(act, f, pose)
    for fc in (act.fcurves if hasattr(act, 'fcurves') else [c for l in act.layers for st in l.strips for b in st.channelbags for c in b.fcurves]):
        for k in fc.keyframe_points: k.interpolation = 'LINEAR'
    print('CLIP', name, len(frames) - 1)
def mix(a, b, u):
    """Between two poses, bone by bone in the parent's frame."""
    out = {}; a, b = whole(dict(a)), whole(dict(b))
    for n, par in ORDER:
        la, lb = [(p[par].inverted() @ p[n]) if par else p[n] for p in (a, b)]; (t0, q0, s0), (t1, q1, s1) = la.decompose(), lb.decompose()
        m = Matrix.LocRotScale(t0.lerp(t1, u), q0.slerp(q1, u), s0.lerp(s1, u)); out[n] = out[par] @ m if par else m
    return out
ease = lambda u: u * u * (3 - 2 * u)
def between(keys):
    """[(frame, pose, easing)] -> every frame."""
    out = []
    for (f0, a, _), (f1, b, e) in zip(keys, keys[1:]): out += [mix(a, b, (e or ease)(i / (f1 - f0))) for i in range(f1 - f0)]
    return out + [keys[-1][1]]
GRIPS = {n: worn(n) for n in PORT}
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'clips.py')).read())
A.animation_data.action = None
for pb in A.pose.bones: pb.matrix_basis.identity()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + '.blend'))
import json
def seg(b, y0, y1, r, z=0): return [[round(c, 2) for c in BIND[b] @ V((0, y0, z))], [round(c, 2) for c in BIND[b] @ V((0, y1, z))], r]
cols = {'module': [seg('module', -3, 4, 5.5, 1)], 'tie_02': [seg('tie_02', 0, 4, 3)], 'tie_04': [seg('tie_04', 0, 4, 3.5)], 'tie_06': [seg('tie_06', 1, 10, 4)]}
for l in LEGS:
    for i, r in ((2, 2.6), (3, 2.4), (4, 2.0)): cols[f'leg_{l}_{i}'] = [seg(f'leg_{l}_{i}', .5, P.LEG[i - 1] - .5, r)]
for s in 'lr':
    for i in (2, 4): cols[f'arm_{s}_{i}'] = [seg(f'arm_{s}_{i}', 0, 4.4, 2)]
cl = {f'Grip_{n}': {} for n in PORT}; cl.update(Idle={'loop': True}, Run={'loop': True}, LeapWindUp={'from_idle': True, 'frames': 18, 'jump': 60}, Fly={'jump': 99}, Seat={'jump': 99}, Watch={'loop': True, 'jump': 99}, Search={'loop': True, 'jump': 99}, **{n: {'jump': 999} for n in ('WindUp_L', 'WindUp_R', 'DartOut_L', 'DartOut_R', 'DartOutNear_L', 'DartOutNear_R', 'DrawBack', 'DrawBackNear', 'LooseWindUp', 'LooseDartOut', 'LooseDartOutNear', 'LooseDrawBackNear', 'LooseDrawBack')}, Stun={'jump': 99}, StunLoop={'loop': True}, Death={'from_idle': True, 'floor': -6, 'jump': 99})
json.dump({'name': NAME, 'armature': 'Armature', 'parts': {'SKM_' + NAME: [NAME + '_Body']}, 'half_height': HH, 'budget': 40000, 'colliders': cols, 'weak_spots': [], 'clips': cl,
 'textures': {'folder': OUT.replace(chr(92), '/') , 'normal': 'opengl'}, 'material': {'parent': '/Game/Enemies/Materials/Common/Common/Common/M_EnemyPBR_Morph', 'emissive': 1.0}, 'content': '/Game/Enemies/{}/Common/Common/Common', 'skeleton': None,
 'blueprint': {'asset': 'BP_Enemy_TieParasite'}}, open(os.path.join(OUT, 'enemy.json'), 'w'), indent=1)
print('TRIS', sum(len(p.vertices) - 2 for p in me.polygons), 'BONES', len(ORDER))
