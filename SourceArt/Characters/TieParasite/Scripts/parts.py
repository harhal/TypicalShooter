# Parts of the tie parasite, each in the frame of its bone: Y along the bone, Z the outer face, cm.
import bpy, bmesh, math
from mathutils import Vector, Matrix

ARM_N, ARM_LEN = 5, 4.4
LEG = (3.0, 8.5, 7.5, 11.0)          # hip, thigh, shin, claw
TIE_LEN, TIE_N = 36.0, 6
MOD_TOP, MOD_BOTTOM = -3.4, 4.2       # module along Y

def ring(y, w, h, z=0.0, c=0.28, x=0.0):
    """Octagon across Y."""
    cx, cz = w * c, h * c
    a, b = w / 2, h / 2
    return [Vector((x + px, y, z + pz)) for px, pz in
            ((-a + cx, -b), (a - cx, -b), (a, -b + cz), (a, b - cz), (a - cx, b), (-a + cx, b), (-a, b - cz), (-a, -b + cz))]

class Mesh:
    def __init__(s): s.v, s.f, s.m = [], [], []
    def loft(s, rings, mat=0):
        base = len(s.v); n = len(rings[0])
        for r in rings: s.v += r
        for i in range(len(rings) - 1):
            for k in range(n):
                a, b = base + i * n + k, base + i * n + (k + 1) % n
                s.f.append((a, b, b + n, a + n)); s.m.append(mat)
        s.f.append(tuple(base + k for k in range(n))); s.m.append(mat)
        e = base + (len(rings) - 1) * n
        s.f.append(tuple(e + k for k in reversed(range(n)))); s.m.append(mat)
    def box(s, c, size, mat=0, rot=0.0):
        r = Matrix.Rotation(rot, 3, 'Z'); hx, hy, hz = (q / 2 for q in size); b = len(s.v)
        for z in (-hz, hz):
            for x, y in ((-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)): s.v.append(Vector(c) + r @ Vector((x, y, z)))
        for f in ((3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)):
            s.f.append(tuple(b + i for i in f)); s.m.append(mat)
    def prism(s, pts, z0, z1, mat=0):
        b, n = len(s.v), len(pts)
        for z in (z0, z1): s.v += [Vector((x, y, z)) for x, y in pts]
        for k in range(n): s.f.append((b + k, b + (k + 1) % n, b + n + (k + 1) % n, b + n + k)); s.m.append(mat)
        s.f.append(tuple(b + k for k in reversed(range(n)))); s.m.append(mat)
        s.f.append(tuple(b + n + k for k in range(n))); s.m.append(mat)
    def joint(s, c, r, w, mat=1):
        """A hinge drum along X."""
        b, n = len(s.v), 12
        for x in (-w / 2, w / 2): s.v += [Vector(c) + Vector((x, r * math.cos(t * math.tau / n), r * math.sin(t * math.tau / n))) for t in range(n)]
        for k in range(n): s.f.append((b + k, b + (k + 1) % n, b + n + (k + 1) % n, b + n + k)); s.m.append(mat)
        s.f.append(tuple(b + k for k in reversed(range(n)))); s.m.append(mat)
        s.f.append(tuple(b + n + k for k in range(n))); s.m.append(mat)

def module():
    m = Mesh(); t, b = MOD_TOP, MOD_BOTTOM
    m.loft([ring(t, 5.4, 1.8, 1.4), ring(t + .7, 7.0, 2.8, 1.6), ring(0.2, 6.6, 3.0, 1.7), ring(b - 1.6, 4.9, 2.7, 1.6), ring(b, 3.4, 1.8, 1.5)])
    # bezel round the T, standing out of the face
    m.prism([(-3.1, t + .5), (3.1, t + .5), (2.7, t + 1.35), (-2.7, t + 1.35)], 2.9, 3.75)
    for s in (-1, 1):
        q = [(s * 3.1, t + .5), (s * 2.95, 0.4), (s * 1.9, b - .8), (s * 1.15, b - .8), (s * 2.15, 0.4), (s * 2.35, t + 1.2)]
        m.prism(q if s > 0 else q[::-1], 2.9, 3.75)
        m.box((s * 3.35, -0.6, 1.7), (.5, 2.2, .5), 2)
    m.prism([(-1.15, b - 1.3), (1.15, b - 1.3), (.9, b - .2), (-.9, b - .2)], 2.7, 3.6)
    # T
    m.prism([(-2.0, t + 1.7), (2.0, t + 1.7), (1.75, t + 2.75), (.55, t + 2.95), (.45, b - 1.7), (-.45, b - 1.7), (-.55, t + 2.95), (-1.75, t + 2.75)], 2.9, 3.45, 2)
    return m

def arm(i):
    m = Mesh(); L = ARM_LEN; k = 1 - .07 * i
    m.joint((0, 0, 0), .8 * k, 1.7 * k)
    m.loft([ring(.1, 2.2 * k, 1.7 * k), ring(.65, 2.9 * k, 2.2 * k), ring(L - .9, 2.7 * k, 2.1 * k), ring(L - .15, 2.0 * k, 1.6 * k)])
    m.prism([(-.9 * k, 1.3), (.9 * k, 1.3), (.75 * k, L - 1.7), (-.75 * k, L - 1.7)], .9 * k, 1.28 * k)
    if i in (1, 3): m.box((0, L / 2, 1.2 * k), (.5, L - 3.4, .4), 2)
    if i == ARM_N - 1: m.loft([ring(L - .6, 1.5, 1.3), ring(L + .5, .7, .6)], 2)
    return m

def leg(i):
    m = Mesh(); L = LEG[i]
    if i < 3:
        w = (2.0, 2.1, 1.7)[i]; m.joint((0, 0, 0), .55 * w, 1.0 * w)
        m.loft([ring(.4, .62 * w, .7 * w), ring(1.1, .95 * w, 1.15 * w, .1), ring(L * .6, .85 * w, 1.05 * w, .1), ring(L - .5, .5 * w, .6 * w)])
        if i: m.box((0, L * .48, .6 * w + .1), (.38, L * .42, .35), 2)
    else:
        m.joint((0, 0, 0), .8, 1.3)
        n = 9; dark, glow = [], []
        for k in range(n + 1):
            u = k / n; y = L * math.sin(u * 1.25) / math.sin(1.25); z = 1.9 * math.sin(u * math.pi) * (1 - .25 * u)
            r = (1 - u) ** .8 * 1.5 + .06
            (dark if u < .42 else glow).append(ring(y + .2, r * .75, r * 1.15, z, .3))
            if k == 3: glow.append(dark[-1])
        m.loft(dark); m.loft(glow, 2)
    return m

def tie_half_width(v):
    """Half width of the tie v cm from its top."""
    pts = ((0, 1.5), (2.2, 2.1), (TIE_LEN * .80, 4.6), (TIE_LEN, .05))
    for (a, x), (b, y) in zip(pts, pts[1:]):
        if v <= b: return x + (y - x) * (v - a) / (b - a)
    return .05

def tie():
    """Flat: x across, y along from the top, z the face. Bent afterwards."""
    m = Mesh(); step = 1.0; n = int(TIE_LEN / step); rows = []
    for i in range(n + 1):
        y = i * step; w = tie_half_width(y); h = .55 * min(1, w / 2)
        rows.append([Vector((-w, y, 0)), Vector((-w + .35 * min(1, w), y, h * .6)), Vector((0, y, h)), Vector((w - .35 * min(1, w), y, h * .6)), Vector((w, y, 0)), Vector((0, y, -h * .8))])
    b = len(m.v)
    for r in rows: m.v += r
    for i in range(n):
        for k in range(6):
            a, c = b + i * 6 + k, b + i * 6 + (k + 1) % 6
            m.f.append((a, c, c + 6, a + 6)); m.m.append(2 if k in (0, 3) else 3)     # the edge glows
    m.f.append(tuple(b + k for k in range(6))); m.m.append(3); e = b + n * 6
    m.f.append(tuple(e + k for k in reversed(range(6)))); m.m.append(3)
    def face_z(x, y):
        w = tie_half_width(y); return .55 * min(1, w / 2) * (1 - .4 * min(1, abs(x) / max(w, .1)))
    def strip(p, q, t):
        """A band from p to q (x, y), cut by the edges."""
        k = 10; s = len(m.v)
        for j in range(k + 1):
            u = j / k; x = p[0] + (q[0] - p[0]) * u; y = p[1] + (q[1] - p[1]) * u
            for o in (-t / 2, t / 2):
                yy = y + o; w = tie_half_width(yy) - .25; xx = max(-w, min(w, x)); m.v.append(Vector((xx, yy, face_z(xx, yy) + .22)))
        for j in range(k): m.f.append((s + 2 * j, s + 2 * j + 2, s + 2 * j + 3, s + 2 * j + 1)); m.m.append(2)
    strip((4.5, TIE_LEN * .50), (-4.5, TIE_LEN * .335), 1.5)
    strip((4.5, TIE_LEN * .575), (-4.5, TIE_LEN * .41), .7)
    c = TIE_LEN * .745
    def bar(x0, x1, y0, y1):
        s = len(m.v); k = 6
        for j in range(k + 1):
            x = x0 + (x1 - x0) * j / k
            for y in (y0, y1): m.v.append(Vector((x, y, face_z(x, y) + .28)))
        for j in range(k): m.f.append((s + 2 * j, s + 2 * j + 2, s + 2 * j + 3, s + 2 * j + 1)); m.m.append(2)
    bar(-1.7, -.75, c - 2, c + 2); bar(.75, 1.7, c - 2, c + 2); bar(-.75, .75, c - .45, c + .45)
    return m

def knot():
    m = Mesh(); m.loft([ring(-.4, 2.6, 1.5), ring(.5, 3.9, 2.3, .2), ring(2.0, 3.5, 2.1, .2), ring(2.9, 2.5, 1.2)])
    m.box((0, 1.25, 1.25), (1.7, .4, .4), 2)
    return m

def to_object(mesh, name, mats, fn=None, smooth=False):
    me = bpy.data.meshes.new(name)
    vs = [fn(v) if fn else v for v in mesh.v]
    me.from_pydata([tuple(v) for v in vs], [], mesh.f); me.validate()
    for mm in mats: me.materials.append(mm)
    for p, i in zip(me.polygons, mesh.m): p.material_index = i
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    return o

def frame(p, along, up):
    """Bone matrix at p: Y along, Z as near to up as it goes."""
    y = along.normalized(); x = y.cross(up).normalized(); z = x.cross(y)
    return Matrix.Translation(p) @ Matrix((x, y, z)).transposed().to_4x4()
