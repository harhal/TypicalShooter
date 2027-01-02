# Unwrap and comic paint: BaseColor (alpha = glow), ORM, N. blender -b TieParasite.blend --python paint.py -- <out> <size>
import bpy, sys, os, math, numpy as np
OUT, SZ = sys.argv[sys.argv.index('--') + 1:][:2]; SZ = int(SZ)
S = bpy.context.scene; o = bpy.data.objects['TieParasite_Body']; A = bpy.data.objects['Armature']; me = o.data
if A.animation_data: A.animation_data.action = None
for pb in A.pose.bones: pb.matrix_basis.identity()
for c in bpy.data.collections: c.hide_render = True
for x in bpy.data.objects: x.hide_render = x is not o
bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
# the plates of the band are all alike: one is unwrapped, the rest share its place
plate = np.array([x.value for x in me.attributes['Plate'].data]); o.active_shape_key_index = 0; o.show_only_shape_key = True
def big(k=1.7):
    """The cloth gets finer pixels: its signs are painted."""
    uv = me.uv_layers[0].data; loc = me.attributes['Local'].data
    for p in me.polygons:
        if loc[p.vertices[0]].vector.z == 1:
            for l in p.loop_indices: uv[l].uv = uv[l].uv * k
if not me.uv_layers:
    me.uv_layers.new(name='UVMap'); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); bpy.ops.object.mode_set(mode='OBJECT')
    for p in me.polygons: p.select = bool(plate[p.index] <= 1)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.0025, area_weight=.3, scale_to_bounds=False); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT'); big(); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(margin=.0025, rotate=True); bpy.ops.object.mode_set(mode='OBJECT')
    first = np.flatnonzero(plate == 1); uv = me.uv_layers[0].data
    for j in range(2, plate.max() + 1):
        for a, b in zip(first, np.flatnonzero(plate == j)):
            for la, lb in zip(me.polygons[a].loop_indices, me.polygons[b].loop_indices): uv[lb].uv = uv[la].uv
S.render.engine = 'CYCLES'; S.cycles.samples = 64; S.cycles.use_denoising = False; S.render.bake.margin = 8; S.world = S.world or bpy.data.worlds.new('W')
try:
    pr = bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type = 'OPTIX'; pr.get_devices(); [setattr(d, 'use', True) for d in pr.devices]; S.cycles.device = 'GPU'
except Exception as e: print('CPU', e)
FLAT = {'Shell': (.078, .060, .066), 'Joint': (.028, .022, .026), 'Glow': (1, .0070, .0070), 'Tie': (.105, .0075, .0105)}
ROUGH = {'Shell': .5, 'Joint': .62, 'Glow': .4, 'Tie': .55}; METAL = {'Shell': 1, 'Joint': 1, 'Glow': 0, 'Tie': 0}
keep = {m.name: m.node_tree for m in me.materials}
def bake(kind, size=SZ, samples=64, **build):
    im = bpy.data.images.new(kind, size, size, float_buffer=True, alpha=False); im.colorspace_settings.name = 'Non-Color'; S.cycles.samples = samples
    for m in me.materials:
        nt = m.node_tree; nt.nodes.clear(); N = nt.nodes.new; out = N('ShaderNodeOutputMaterial'); L = nt.links.new
        if kind in ('AO', 'N'):
            b = N('ShaderNodeBsdfPrincipled'); L(b.outputs[0], out.inputs[0])
            if kind == 'N': bv = N('ShaderNodeBevel'); bv.samples = 8; bv.inputs['Radius'].default_value = .18; L(bv.outputs[0], b.inputs['Normal'])
        else: e = N('ShaderNodeEmission'); build['fn'](m.name, nt, e); L(e.outputs[0], out.inputs[0])
        t = N('ShaderNodeTexImage'); t.image = im; nt.nodes.active = t
    bpy.ops.object.bake(type={'AO': 'AO', 'N': 'NORMAL'}.get(kind, 'EMIT'), margin=8)
    a = np.empty(size * size * 4, 'f'); im.pixels.foreach_get(a); return a.reshape(size, size, 4)[:, :, :3]
def flat(n, nt, e): e.inputs[0].default_value = (*FLAT[n], 1)
def ident(n, nt, e): i = list(FLAT).index(n); e.inputs[0].default_value = ((i + 1) / 8, 0, 0, 1)
def local(n, nt, e): a = nt.nodes.new('ShaderNodeAttribute'); a.attribute_name = 'Local'; nt.links.new(a.outputs['Vector'], e.inputs[0])
def ink(n, nt, e):
    """How far the rounded normal leaves the face: outer edges and seams."""
    g, b, d = nt.nodes.new('ShaderNodeNewGeometry'), nt.nodes.new('ShaderNodeBevel'), nt.nodes.new('ShaderNodeVectorMath'); b.samples = 12; b.inputs['Radius'].default_value = .22
    d.operation = 'DOT_PRODUCT'; nt.links.new(g.outputs['Normal'], d.inputs[0]); nt.links.new(b.outputs[0], d.inputs[1]); nt.links.new(d.outputs['Value'], e.inputs[0])
ID = np.rint(bake('Id', samples=1, fn=ident)[:, :, 0] * 8).astype(int) - 1; LOC = bake('Local', samples=1, fn=local); AO = bake('AO', samples=256)[:, :, 0]; INK = bake('Ink', samples=64, fn=ink)[:, :, 0]; NRM = bake('N', samples=64)
def box(a, k):
    for ax in (0, 1):
        q = np.pad(a, [(k + 1, k) if i == ax else (0, 0) for i in (0, 1)], mode='edge'); c = np.cumsum(q, axis=ax, dtype=np.float64); n = a.shape[ax]
        a = (np.take(c, range(2 * k + 1, 2 * k + 1 + n), ax) - np.take(c, range(0, n), ax)) / (2 * k + 1)
    return a
AO = box(AO, max(1, SZ // 1024)); col = np.zeros((SZ, SZ, 3)); rough = np.full((SZ, SZ), .5); metal = np.zeros((SZ, SZ)); glow = np.zeros((SZ, SZ))
for i, n in enumerate(FLAT): m = ID == i; col[m] = FLAT[n]; rough[m] = ROUGH[n]; metal[m] = METAL[n]
glow[ID == 2] = 1
step = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1)
# the cloth of the tie: cells with thin lines of light, brighter towards the point, dark bands along the edge
T = ID == 3; x, y = LOC[T][:, 0], LOC[T][:, 1]; rng = np.random.default_rng(7)
C = np.array([(1.55 * (i + .5 * (j % 2)) + rng.uniform(-.38, .38), 1.4 * j + rng.uniform(-.34, .34)) for j in range(-1, 29) for i in range(-5, 6)])
d1 = np.full(len(x), 1e9); d2 = d1.copy(); who = np.zeros(len(x), int)
for k, (cx, cy) in enumerate(C):
    d = np.hypot(x - cx, y - cy); a = d < d1; b = ~a & (d < d2); d2[a] = d1[a]; d1[a] = d[a]; who[a] = k; d2[b] = d[b]
edge = d2 - d1; tone = rng.uniform(.62, 1.25, len(C))[who]; line = 1 - step(.07, .15, edge); hot = .16 + .40 * np.clip(y / 36, 0, 1)
# the two stripes and the H, part of the cloth: they fold with it
sign = np.zeros(len(x), bool)
for y0, y1, w in ((18, 12.06, 1.5), (20.7, 14.76, .7)): sign |= np.abs(y - (y0 + (y1 - y0) * (4.5 - x) / 9)) < w / 2
h = np.abs(y - 36 * .745) < 2; sign |= h & (np.abs(x) > .75) & (np.abs(x) < 1.7); sign |= (np.abs(x) < .8) & (np.abs(y - 36 * .745) < .45)
c = np.array(FLAT['Tie']) * tone[:, None]; shade = step(.1, .5, edge); c = c * (.55 + .45 * shade[:, None]); gl = np.where(sign, 1, line * hot)
col[T] = c * (1 - gl[:, None]) + np.array(FLAT['Glow']) * gl[:, None]; glow[T] = gl
# hard shadow steps and ink lines
mul = np.ones((SZ, SZ, 3))
for th, c_ in ((.72, (.62, .48, .52)), (.50, (.36, .24, .28)), (.26, (.10, .06, .07))): k = step(th - .02, th + .02, AO)[..., None]; mul = mul * k + np.array(c_) * (1 - k)
k = step(.80, .90, INK)[..., None]; rim = (INK > .90) & (INK < .985); hard = (ID < 2)[..., None]
mul = np.where(hard, mul * (k + (1 - k) * 2.3), mul)                       # a light worn edge reads at a distance
G = glow[..., None]; out = col * (mul * (1 - G) + G); out[ID == 2] = FLAT['Glow']
srgb = lambda v: np.where(v <= .0031308, v * 12.92, 1.055 * np.maximum(v, 1e-9) ** (1 / 2.4) - .055)
def save(name, rgb, a=None):
    im = bpy.data.images.new(name, SZ, SZ, alpha=a is not None); im.alpha_mode = 'CHANNEL_PACKED'; im.colorspace_settings.name = 'Non-Color' if a is None else 'sRGB'
    px = np.dstack([rgb, np.ones((SZ, SZ)) if a is None else a]).astype('f'); im.pixels.foreach_set(px.ravel()); im.filepath_raw = os.path.join(OUT, name + '.png'); im.file_format = 'PNG'; im.save(); return im
b = save('T_TieParasite_BaseColor', srgb(np.clip(out, 0, 1)), glow); r = save('T_TieParasite_ORM', np.dstack([np.clip(AO, 0, 1), rough, metal])); n = save('T_TieParasite_N', NRM)   # OpenGL
# one material for the game
me.materials.clear(); m = bpy.data.materials.new('TieParasite'); m.use_nodes = True; nt = m.node_tree; P = nt.nodes['Principled BSDF']; L = nt.links.new; me.materials.append(m)
for p in me.polygons: p.material_index = 0
def tex(im): t = nt.nodes.new('ShaderNodeTexImage'); t.image = im; return t
tb, tr, tn = tex(b), tex(r), tex(n); sep = nt.nodes.new('ShaderNodeSeparateColor'); L(tr.outputs[0], sep.inputs[0]); nm = nt.nodes.new('ShaderNodeNormalMap'); L(tn.outputs[0], nm.inputs['Color'])
L(tb.outputs[0], P.inputs['Base Color']); L(tb.outputs[0], P.inputs['Emission Color']); q = nt.nodes.new('ShaderNodeMath'); q.operation = 'MULTIPLY'; q.inputs[1].default_value = 1.6; L(tb.outputs[1], q.inputs[0]); L(q.outputs[0], P.inputs['Emission Strength'])
L(sep.outputs[1], P.inputs['Roughness']); L(nm.outputs[0], P.inputs['Normal']); P.inputs['Metallic'].default_value = .25
u = np.empty(len(me.loops) * 2, 'f'); me.uv_layers[0].data.foreach_get('uv', u); print('UV', u.min(), u.max(), 'filled %.2f' % (ID >= 0).mean(), 'TRIS', sum(len(p.vertices) - 2 for p in me.polygons))
for x in bpy.data.objects: x.hide_render = False
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'TieParasite_painted.blend'))
