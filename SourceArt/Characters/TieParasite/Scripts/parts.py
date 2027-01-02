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
    m = Mesh(); Y = [float(i) for i in range(22)] + [22 + .5 * i for i in range(29)]; n = len(Y) - 1; rows = []; X = (-1, -.93, -.8, -.6, -.4, -.2, 0, .2, .4, .6, .8, .93, 1); K = 2 * len(X) - 2
    for i in range(n + 1):
        y = Y[i]; w = tie_half_width(y); h = .55 * min(1, w / 2); top = lambda u: h * (1 - .4 * abs(u)) * (1 if abs(u) < .9 else .75 if abs(u) < 1 else 0)
        rows.append([Vector((u * w, y, top(u))) for u in X] + [Vector((u * w, y, -h * .5 * (1 - abs(u)) - .04)) for u in X[-2:0:-1]])
    b = len(m.v)
    for r in rows: m.v += r
    for i in range(n):
        for k in range(K):
            a, c = b + i * K + k, b + i * K + (k + 1) % K
            m.f.append((a, c, c + K, a + K)); m.m.append(2 if k in (0, len(X) - 2, len(X) - 1, K - 1) else 3)     # the edge glows
    m.f.append(tuple(b + k for k in range(K))); m.m.append(3); e = b + n * K
    m.f.append(tuple(e + k for k in reversed(range(K)))); m.m.append(3)
    return m

def band(k, length):
    """A section of the band: dark plates with a thin line of light, Y along it."""
    m = Mesh(); n = max(2, round(length / 3.0)); s = length / n
    for i in range(n):
        y = i * s
        m.loft([ring(y + .12, 2.1, .5), ring(y + .5, 3.1, .85), ring(y + s - .55, 3.1, .85), ring(y + s - .1, 2.3, .55)])
        m.box((0, y + s / 2, 0), (1.05, s * .84, 1.04), 2)
        m.box((0, y, 0), (1.4, .5, .3), 1)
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
