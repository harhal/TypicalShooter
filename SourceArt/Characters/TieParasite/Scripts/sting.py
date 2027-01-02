# The tie as a cobra: the cloth folds into a scorpion's sting without changing its length or area, a narrow band hidden in the knot slides out behind it.
# A pose is a centre line from the knot to the tip, in cm: x to the side, y = -forward, z up; the last 36 cm of it are always the cloth.
import math
from mathutils import Vector, Matrix
import parts as P
V = Vector
TN, TS = 8, P.TIE_LEN / 8
RIB = [6.0] * 8 + [13.0] * 38                # sections of the band from the cloth back to the knot
RN = len(RIB)

def steps(pts, u):
    for (a, x), (b, y) in zip(pts, pts[1:]):
        if u <= b: k = (u - a) / (b - a); return x + (y - x) * k
    return pts[-1][1]
# ---- the fold: across the cloth a line of a given curvature, so at any stage it is as wide as it was
def girth(y):
    """Half width and half height of the sting y cm from the knot, folded like a shell: the fold runs along the top, the halves hang down and meet below."""
    pts = ((0, 1.5, .5), (5, .7, .56), (17, .5, .52), (23.6, .52, .54), (25.4, .62, .75), (26.5, .95, 1.5), (27.6, 1.08, 9), (29.5, 1.04, 9), (30.8, .8, 1.25), (31.9, .46, .62), (33, .34, .42), (34.6, .22, .27), (36, .05, .06))
    for (a, w, h), (b, w1, h1) in zip(pts, pts[1:]):
        if y <= b: u = (y - a) / (b - a); u = u * u * (3 - 2 * u); w, m = w + (w1 - w) * u, closed(y, w + (w1 - w) * u); return w, min(h, m) + (min(h1, m) - min(h, m)) * u
    return pts[-1][1:]
def closed(y, w):
    """Half height at which the edges of the cloth just meet below."""
    W = max(P.tie_half_width(y), .05); lo, hi = .02, W
    for _ in range(30):
        h = (lo + hi) / 2; L = sum(math.hypot(w * math.cos(t), h * math.sin(t)) for t in [math.pi * (i + .5) / 40 for i in range(40)]) * math.pi / 40
        if L < W: lo = h
        else: hi = h
    return lo
def turn_table(y, n=48):
    """Turning angle along half of the line, per cm from the middle: round an ellipse from its top, a little tighter with every round."""
    w, h = girth(y); half = max(P.tie_half_width(y), .05); d = half / n; t = 0.0; out = [0.0]
    for _ in range(n):
        k = .93 ** (t / math.pi); a, b = w * k, h * k; s = math.hypot(a * math.cos(t), b * math.sin(t)); t += d / max(s, 1e-3)
        out.append(math.atan2(b * math.sin(t), a * math.cos(t)) + math.tau * round(t / math.tau))
    for i in range(1, len(out)):
        while out[i] < out[i - 1] - math.pi: out[i] += math.tau
    return out, d
def _angle(y):
    """The top runs straight on, only the spike turns down."""
    pts = ((0, 0), (23, 0), (25.5, 7), (28, 1), (31, -3), (32.6, -14), (34.2, -42), (36, -78))
    for (a, x), (b, x1) in zip(pts, pts[1:]):
        if y <= b: u = (y - a) / (b - a); return math.radians(x + (x1 - x) * u * u * (3 - 2 * u))
    return math.radians(pts[-1][1])
def spine(y, fold, d=.25):
    """The middle line of the cloth seen from the side: up to the bulb, over it and down into the spike. Place along, height, angle."""
    k = (round(y, 2), fold)
    if k not in _S:
        a = h = q = 0.0
        while q < y - 1e-6: e = min(d, y - q); t = _angle(q + e / 2) * fold; a += math.cos(t) * e; h += math.sin(t) * e; q += e
        _S[k] = (a, h, _angle(y) * fold)
    return _S[k]
_T, _S = {}, {}
# the open hood as it is drawn: half its width, cm from its top; the widest a third down, then a long curve into the band
HOOD_TOP, HOOD_LONG, CUP = 24.5, 16.8, .10
HOOD = [(s * HOOD_LONG / 19, w) for s, w in ((0, .8), (.8, 1.9), (2, 3.6), (3.6, 5.3), (5.2, 6.3), (6.6, 6.6), (8.5, 6.3), (11, 5.3), (13.5, 4.0), (16, 2.8), (19, 1.7))]
def outline(s):
    """A smooth line through the widths."""
    q = ((-1, .5), *HOOD, (21, 1.5))
    for i in range(1, len(q) - 2):
        (x0, a), (x1, b), (x2, c), (x3, d) = q[i - 1:i + 3]
        if s <= x2: h = x2 - x1; t = (s - x1) / h; m, n = (c - a) / (x2 - x0) * h, (d - b) / (x3 - x1) * h; return (2 * t ** 3 - 3 * t * t + 1) * b + (t ** 3 - 2 * t * t + t) * m + (3 * t * t - 2 * t ** 3) * c + (t ** 3 - t * t) * n
    return q[-2][1]
def halfway(y, a, roll):
    """Half the width seen from the front of a line across the cloth, a cm from its middle to its edge, rolled up that far."""
    tab, d = turn_table(y); x = best = 0.0; i = 0
    while a > 1e-9: e = min(d, a) if i < len(tab) - 1 else a; x += math.cos(tab[i] * roll) * e; a -= e; best = max(best, x); i += i < len(tab) - 1
    return best
def _hood():
    """Down the hood: where the cloth is wider than the outline it rolls in, where it is narrower it is drawn together and grows wider. The outline is scaled until the whole cloth is used up."""
    lo, hi = .5, 2.0
    for _ in range(40):
        k = (lo + hi) / 2; y = HOOD_TOP
        for i in range(380): y -= max(1, k * outline(HOOD_LONG * (i + .5) / 380) / P.tie_half_width(max(y, 0))) * HOOD_LONG / 380
        if y > 0: lo = k
        else: hi = k
    y = HOOD_TOP; rows = [(36.0, 1.0, 1.0), (y, 1.0, 1.0)]
    for i in range(38):
        w = k * outline(HOOD_LONG * (i + .5) / 38); W = P.tie_half_width(max(y, 0)); f = max(1, w / W); a, b = CUP, 1.0
        if w < W:
            for _ in range(20): m = (a + b) / 2; a, b = (m, b) if halfway(y, W, m) > w else (a, m)
        y -= f * HOOD_LONG / 38; rows.append((y, f, a))
    print('HOOD scale', round(k, 2), 'widest', round(2 * k * max(w for _, w in HOOD), 1)); return [(y, f, r) for y, f, r in reversed(rows)]
_H = []
def _row(y, n):
    if not _H: _H.extend(_hood())
    return steps([(r[0], r[n]) for r in _H], y)
def hood_mask(y):
    """How much of the fold is left y cm from the knot while the hood is open: a shallow cup, the sting beyond it folded."""
    return _row(y, 2)
def wider(y, hood):
    """How many times wider, and so shorter, the cloth is y cm from the knot while the hood is open: its area stays."""
    return 1 + (_row(y, 1) - 1) * hood
OPEN = {'Hood2': .6, 'Hood3': 1.0}
def joints_of(shapes):
    """How long the eight joints of the cloth are in a mix of shapes."""
    h = sum(OPEN.get(n, 0) * w for n, w in shapes.items()); return [TS * sum(1 / wider(TS * (k + (i + .5) / 8), h) for i in range(8)) / 8 for k in range(TN)]
def closer(y, hood):
    """How far the shape moves a point along the cloth, so that with the joints drawn together the cloth is shorter evenly."""
    if not hood: return 0.0
    want = sum(.05 / wider(.05 * (i + .5), hood) for i in range(int(round(y / .05)))) - y; L = [1 / 8 * TS * sum(1 / wider(TS * (k + (i + .5) / 8), hood) for i in range(8)) for k in range(TN)]
    u = y / TS - .5; k = max(0, min(TN - 2, int(math.floor(u)))); f = max(0, min(1, u - k)); J = lambda k: sum(L[:k]) - k * TS
    return want - J(k) * (1 - f) - J(k + 1) * f
def folded(p, fold, hood=0.0, open_=0.0):
    """A point of the flat cloth (x across, y along, z the face) at a stage of the fold: 0 flat, 1 a sting."""
    key = round(p.y, 2)
    if key not in _T: _T[key] = turn_table(p.y)
    roll = fold * (1 + (hood_mask(p.y) - 1) * hood); tab, d = _T[key]; s = 1 if p.x >= 0 else -1; a = abs(p.x) * wider(p.y, open_); x = z = 0.0; i = 0
    lim = (len(tab) - 1) * d
    while i < len(tab) - 1 and a > 1e-9:
        e = min(d, a) if i < len(tab) - 2 else a; t = tab[i] * roll; x += math.cos(t) * e; z -= math.sin(t) * e; a -= e; i += 1
    t = tab[min(i, len(tab) - 1)] * roll
    a, h, q = spine(p.y, fold); z += math.cos(t) * p.z
    return V((s * (x + math.sin(t) * p.z), a + closer(p.y, open_) - math.sin(q) * z, h + math.cos(q) * z))

# ---- centre lines
def spline(pts, n=90):
    """A smooth line through the points, n + 1 even steps."""
    q = [pts[0] * 2 - pts[1]] + list(pts) + [pts[-1] * 2 - pts[-2]]; fine = []
    for i in range(1, len(q) - 2):
        a, b, c, d = q[i - 1:i + 3]
        for k in range(24):
            t = k / 24; fine.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    fine.append(pts[-1]); return even(fine, n)
def even(line, n=90):
    L = [0.0]
    for a, b in zip(line, line[1:]): L.append(L[-1] + (b - a).length)
    out = []; j = 0
    for i in range(n + 1):
        s = L[-1] * i / n
        while j < len(L) - 2 and L[j + 1] < s: j += 1
        out.append(line[j].lerp(line[j + 1], (s - L[j]) / max(1e-9, L[j + 1] - L[j])))
    return out
def length(line): return sum((b - a).length for a, b in zip(line, line[1:]))
def at_length(line, want):
    """The line cut or grown along its first direction so that it is as long as wanted."""
    have = length(line)
    if have >= want:
        cut = have - want; line = list(line)          # from the knot's side; moved back to the knot
        while cut > 0:
            d = (line[1] - line[0]).length
            if d > cut: line[0] = line[0].lerp(line[1], cut / d); break
            cut -= d; line.pop(0)
        o = line[0].copy(); return even([p - o for p in line])
    return line

def frames(line, shapes={}, up=V((0, 0, 1))):
    """Joints of the cloth and sections of the band for a line: name -> matrix, with the band's sections not yet out folded away in the knot."""
    back = list(reversed(line)); q = back[0]; joints = [q]; i = 0
    def walk(q, i, r):
        """The next point of the line r away from q."""
        while i < len(back) - 1 and (back[i + 1] - q).length < r: i += 1
        if i >= len(back) - 1: return None, i
        a, b = back[i], back[i + 1]; lo, hi = 0.0, 1.0
        for _ in range(24):
            m = (lo + hi) / 2
            if (a.lerp(b, m) - q).length < r: lo = m
            else: hi = m
        return a.lerp(b, hi), i
    for L in reversed(joints_of(shapes)):
        n, i = walk(q, i, L)
        if n is None: n = q + (back[-1] - q).normalized() * L if (back[-1] - q).length > 1e-3 else q + (joints[-1] - joints[-2]).normalized() * L
        joints.append(n); q = n
    ribs = []
    for L in RIB:
        n, i = walk(q, i, L)
        if n is None:
            rest = (back[-1] - q).length
            ribs.append((back[-1], q, rest / L) if rest > .05 else None); ribs += [None] * (RN - len(ribs)); break
        ribs.append((n, q, 1.0)); q = n
    out = {}; nrm = up
    for k in range(TN):                                 # from the tip back
        a, b = joints[k + 1], joints[k]; t = (b - a).normalized(); nrm = (nrm - t * nrm.dot(t)).normalized(); face = t.cross(V((1, 0, 0))); k_ = smooth((face.length - .3) / .4)
        if k_ > 0 and face.dot(nrm) < 0: face = -face
        nrm = (nrm.lerp(face.normalized(), k_)).normalized() if k_ > 0 else nrm                   # the face looks ahead, not aside
        out[f'tie_0{TN - k}'] = P.frame(a, t, nrm)
    for k, r in enumerate(ribs):
        if r is None: out[f'rib_{k + 1:02d}'] = P.frame(back[-1], t, nrm) @ Matrix.Diagonal((1, .001, 1, 1)); continue
        a, b, s = r; t = (b - a).normalized(); nrm = (nrm - t * nrm.dot(t)).normalized(); out[f'rib_{k + 1:02d}'] = P.frame(a, t, nrm) @ Matrix.Diagonal((1, max(s, .001), 1, 1))
    return out

smooth = lambda u: (lambda c: c * c * (3 - 2 * c))(max(0.0, min(1.0, u)))
F = lambda *p: [V((x, -f, z)) for x, f, z in p]         # side, forward, up
def weave(line, a, wide, turn, lag=1.3):
    """The head of a snake from side to side without a stop, a flat loop seen from above: ahead on the way to its right, back on the way to its left.
    It turns first where it goes, the neck comes after."""
    n = len(line) - 1; out = []; bend = int(n * .66)
    for i, p in enumerate(line):
        t = i / n; g = smooth(t * 1.25); b = a - lag * (1 - t); out.append(p + V((wide * g * math.cos(b), -.45 * wide * g * math.sin(b), 0)))
    c = out[bend]; return even([p if i <= bend else c + Matrix.Rotation(-math.radians(turn) * math.sin(a + .6) * smooth((i - bend) / (n - bend) * 2), 3, 'Z') @ (p - c) for i, p in enumerate(out)])
RISEN = lambda h=0.0: spline(F((0, 0, 0), (0, 9, .5), (0, 19, 2), (0, 28, 6), (0, 33, 13), (0, 33.8, 20 + h), (0, 36.8, 26 + h), (0, 43, 27.5 + h), (0, 50, 25 + h)))
def watch(u, s=0.0):
    """The cobra looks at its target: a narrow slow weave, twice in the loop, the tip keeps turning back to the target."""
    return weave(RISEN(1.1 * math.sin(math.tau * u)), 2 * math.tau * u, 6.0, 9)
def coil(s):
    """Reared up and drawn back past the head on the side s."""
    return spline(F((0, 0, 0), (s * 8, 10, 1.5), (s * 19, 14, 6), (s * 28, 11, 13), (s * 32, 5, 20), (s * 32.5, 1.5, 26), (s * 31.5, -1, 32), (s * 30.5, -3.5, 39), (s * 30, -5.7, 45), (s * 29.6, -7, 49.3), (s * 28.4, -3.5, 54), (s * 26.8, 3.5, 54)))
def aside(s):
    """On the way there: swung out to the side in front of him."""
    return spline(F((0, 0, 0), (s * 5, 8.5, .6), (s * 14, 18, 2.2), (s * 26, 24, 6), (s * 33, 24, 13), (s * 34, 19, 21), (s * 32, 20, 29), (s * 29, 27, 32.5), (s * 27, 35, 29.5)))
def blend(a, b, g):
    return [p.lerp(q, g(i / (len(a) - 1))) for i, (p, q) in enumerate(zip(a, b))]
def long_enough(line): return line if length(line) >= P.TIE_LEN else spline([line[0], *line[1:]][::1])
def windup(u, s, w=0.0):
    """0 watching .. 1 drawn back, the last part still: the neck goes first, the head follows."""
    k = min(1, u / .72); g = lambda a, b: lambda t: smooth((k - a) / (b - a) * 1.45 - .45 * t); line = blend(blend(watch(w), aside(s), g(0, .52)), coil(s), g(.36, 1))
    shiver = .35 * math.sin(u * 90) * smooth((u - .7) / .1); return even([p + V((shiver * i / 90, 0, 0)) for i, p in enumerate(line)])
# the strike as it is drawn: the sting flies in an arc and comes down on its target, the band behind it is one smooth S
ARC = ((0, 41), (.23, 42), (.39, 39.5), (.55, 34), (.68, 27.5), (.8, 20), (.9, 12.5), (.97, 5), (1, 0))      # height of the tip over the way to the target, cm; the game knows it too
OUT_ = ((0, 0), (.05, -5), (.12, -12), (.19, -12), (.36, 8), (.52, 29), (.66, 40), (.78, 35))                # the band at full reach: along the way, height for 5 m
def reached(f, z, x, tilt, reach, dip=1.0, wave=0.0, back=0.0, sag=0.0):
    """The line while the tip is f ahead, z up and x aside, pointing down by tilt degrees."""
    far = smooth((f - 60) / 100); a = f / 500; c, s_ = math.cos(math.radians(tilt)), math.sin(math.radians(tilt)); r = min(60.0, f * (.1 + .2 * far)); pts = []
    for q, h in OUT_:
        if q * f > f - 1.35 * r: break
        # close by it goes out under the chin first and rises beyond the face
        h = h * a * (dip if h < 0 else 1); w = smooth((q * f - .05 * f - 27 * (1 - far)) / (.6 * f)); pts.append((x * smooth(q / .3), q * f, h + z * w - sag * 4 * q * (1 - q) + wave * math.sin(q * 11 - back * 9) * math.sin(math.pi * q)))
    return spline(F(*pts, (x, f - r * c, z + r * s_), (x, f, z)), 240)
def lunge(u, s, reach, start, aside_, top=1.0, dip=1.0):
    """u = 0..1 of the way: the bend runs from the knot to the tip like down a whip."""
    c = even(start, 240); f0 = -c[-1].y; f = max(f0 + 4, f0 + (reach - f0) * u); z = steps(ARC, u) * top
    g = reached(f, z, aside_ * (1 - smooth(u / .7)), 20 * smooth((u - .3) / .7) + 7, reach, dip); return even([p.lerp(q, smooth(u / .34 * 1.6 - .6 * i / 240)) for i, (p, q) in enumerate(zip(c, g))], 240)
def drawn(u, reach, start, top=1.0, dip=1.0):
    """Back: a brief overshoot, slack and a wave, then it lifts into the watch."""
    c = even(start, 240); f0 = -c[-1].y; over = 14 * math.sin(math.pi * min(1, u / .16)) * reach / 500; f = f0 + (reach - f0) * (1 - u) + over; k = reach / 500; m = math.sin(math.pi * min(1, u * 1.1))
    g = reached(f, c[-1].z * smooth(u / .8) , 0, 30 * (1 - smooth(u / .4)) + 2, reach, dip, 9 * m * k ** .5, u * 2.2, 12 * m * k ** .5); return even([q.lerp(p, smooth((u - .62) / .38 * 1.5 - .5 * (1 - i / 240))) for i, (p, q) in enumerate(zip(c, g))], 240)
FAR, NEAR = 500.0, 150.0
def strike(u, s, reach=FAR): return lunge(u, s, reach, coil(s), 23 * s)
def draw_back(u, s, w=0.0, reach=FAR): return drawn(u, reach, watch(w))
# which shape the cloth has: one of the keys after another
WIND = ((0, None), (.22, 'Fold1'), (.48, 'Hood2'), (.70, 'Hood3'), (1, 'Hood3')); DART = ((0, 'Hood3'), (.28, 'Fold3'), (1, 'Fold3')); BACK = ((0, 'Fold3'), (.66, 'Fold3'), (.78, 'Fold2'), (.9, 'Fold1'), (1, None)); STILL = ((0, None), (1, None))
LOOSE_WIND, LOOSE_DART = ((0, None), (.25, 'Fold1'), (.48, 'Hood2'), (.68, 'Hood3'), (1, 'Hood3')), DART
def shape(path, u):
    out = {}
    for (a, x), (b, y) in zip(path, path[1:]):
        if u <= b:
            k = smooth((u - a) / (b - a))
            if x == y: k = 0
            for n, w in ((x, 1 - k), (y, k)):
                if n and w > 0: out[n] = out.get(n, 0) + w
            return out
    return out
SHAPES = {'Fold1': (1 / 3, 0), 'Fold2': (2 / 3, 0), 'Fold3': (1, 0), 'Hood2': (2 / 3, 1, .6), 'Hood3': (1, 1, 1)}
def search(u):
    """Nobody in sight: weaves at full width, five times in the loop, and looks round meanwhile."""
    line = weave(RISEN(2 * math.sin(math.tau * 2 * u)), 5 * math.tau * u, 14 + 3 * math.sin(math.tau * u), 36); n = len(line) - 1
    return even([Matrix.Rotation(math.radians(22) * math.sin(math.tau * u) * smooth(i / n * 1.6), 3, 'Z') @ p for i, p in enumerate(line)])
# ---- the loose parasite: the tail stands over its back, 2 m are enough
def perch(u): return spline(F((0, 0, 0), (0, -5, 5), (0, -7, 13), (0, -4, 21), (0, 3, 27), (0, 11, 28), (0, 18, 25)))
def reared(): return spline(F((0, 0, 0), (0, -7, 4), (0, -14, 12), (0, -16, 23), (0, -11, 33), (0, -2, 38), (0, 7, 37), (0, 13, 32)))
def loose_windup(u):
    k = min(1, u / .7); return even(blend(perch(0), reared(), lambda t: smooth(k * 1.45 - .45 * t)))
def loose_strike(u, reach=200.0): return lunge(u, 1, reach, reared(), 0, 32 / 41, 0)
def loose_back(u, reach=200.0): return drawn(u, reach, perch(0), 1, 0)
TURN = 75                                    # the knot on a neck turns out, so the tie leaves it forwards
def glow_wind(u): return 4.5 * smooth(u / .7)
