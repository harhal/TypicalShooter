# The worker led by the tie: a cycle of uneven, stumbling steps and a stance, for the mannequin's skeleton. Poses are bone -> matrix in the armature's space.
import math
from mathutils import Vector, Matrix, Quaternion
V = Vector; rad = math.radians; tau = math.tau
PACES = {'LedWalk': (150.0, 28), 'LedWalkSlow': (80.0, 40)}      # cm/s, frames at 30 a second for two steps
def R(axis, deg): return Quaternion(axis, rad(deg))
X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))      # faces -Y: a positive turn round X leans back... see lean()
lean = lambda d: R(X, d)                             # forward and down
side = lambda d: R(Y, d); yaw = lambda d: R(Z, d)
def build(rest, par, order, turn, hips, arms, legs, head_to=None):
    """turn: bone -> turn in the world on top of its parent's; hips: shift of the pelvis; arms, legs: directions and feet."""
    Q = {}; out = {}
    pos = {n: rest[n].translation for n in order}
    def put(n, q, at): Q[n] = q; out[n] = Matrix.Translation(at) @ (q.to_matrix() @ rest[n].to_3x3()).to_4x4()
    def at(n):
        p = par[n]; return out[p] @ (rest[p].inverted() @ pos[n]) if p else pos[n]
    def aim(n, child, d):
        """Turns the bone so that its child lies in the direction d."""
        q = Q[par[n]]; now = q @ (pos[child] - pos[n]); return now.rotation_difference(d) @ q
    for n in order:
        p = par[n]; q0 = Q[p] if p else Quaternion()
        if n == 'pelvis': put(n, turn.get(n, Quaternion()), pos[n] + hips); continue
        s = n[-1] if n[-2:] in ('_l', '_r') else None
        if s and n[:-2] == 'upperarm': put(n, aim(n, 'lowerarm_' + s, arms[s][0]), at(n)); continue
        if s and n[:-2] == 'lowerarm': put(n, aim(n, 'hand_' + s, arms[s][1]), at(n)); continue
        if s and n[:-2] == 'hand': put(n, aim(n, 'middle_01_' + s, arms[s][2]) if 'middle_01_' + s in rest else q0, at(n)); continue
        if s and n[:-2] == 'thigh':
            hip = at(n); foot, pitch, out_ = legs[s]; a, b = (pos['calf_' + s] - pos[n]).length, (pos['foot_' + s] - pos['calf_' + s]).length
            ank = foot; d = ank - hip; r = min(d.length, a + b - .3); d = d.normalized(); k = math.acos(max(-1, min(1, (a * a + r * r - b * b) / (2 * a * r))))
            ahead = V((out_, -1, 0)); ahead = (ahead - d * ahead.dot(d)).normalized(); knee = hip + (d * math.cos(k) + ahead * math.sin(k)) * a; Q['hip' + s] = (knee, hip + d * r, pitch, out_)
            put(n, aim(n, 'calf_' + s, knee - hip), hip); continue
        if s and n[:-2] == 'calf': put(n, aim(n, 'foot_' + s, Q['hip' + s][1] - Q['hip' + s][0]), at(n)); continue
        if s and n[:-2] == 'foot': k = Q['hip' + s]; put(n, yaw(-rad(0) + k[3] * 40 * 0) @ lean(k[2]), at(n)); continue
        if s and n[:-2] == 'ball': k = Q['hip' + s]; put(n, lean(min(0, 0) if k[2] < 0 else 0) @ Quaternion() if k[2] > 0 else Q[p], at(n)); continue
        put(n, turn.get(n, Quaternion()) @ q0, at(n))
    return out
def down(fwd, outw, s): return V(((1 if s == 'l' else -1) * math.sin(rad(outw)), -math.sin(rad(fwd)), -math.cos(rad(fwd)))).normalized()
def pulse(u, at, w): d = (u - at + .5) % 1 - .5; return math.exp(-(d / w) ** 2)
ANKLE = 8.2
smooth = lambda x: (lambda k: k * k * (3 - 2 * k))(max(0.0, min(1.0, x)))
# hangs in the collar: a round back, the neck far ahead, the face to the floor; the arms hang dead
HANG = {'pelvis': 3, 'spine_01': 4, 'spine_02': 5, 'spine_03': 5, 'spine_04': 5, 'spine_05': 6, 'neck_01': 14, 'neck_02': 8, 'head': 6}
PULLED = {'pelvis': 0, 'spine_01': .6, 'spine_02': .8, 'spine_03': 1, 'spine_04': 1.2, 'spine_05': 1.5, 'neck_01': 3, 'neck_02': 1, 'head': -2}
def hang(pull): return {n: HANG[n] + PULLED[n] * pull for n in HANG}
def walk(u, pace='LedWalk'):
    """u goes round once in the cycle; (arguments of build). The top is pulled ahead, the body tips after it and a late foot catches it."""
    speed, n = PACES[pace]; st = speed * n / 30; legs = {}
    pull = pulse(u, .70, .11) + .75 * pulse(u, .17, .10); sink = pulse(u, .05, .08) + .7 * pulse(u, .52, .07)
    for s, ph, half, lift in (('l', 0.0, .31, 3.5), ('r', .46, .295, 2.0)):
        k = (u - ph) % 1; D = 2 * half; sg = 1 if s == 'l' else -1; x0 = sg * 10.0; front = st * half - 3; end = front - st * D; P = 36
        if k < D: e = smooth((k - D * .62) / (D * .38)); p = P * e; f = front - st * k; up = 0
        else: w = (k - D) / (1 - D); p = P * (1 - smooth((w - .12) / .7)); f = end + (front - end) * smooth(w ** 1.2); up = lift * math.sin(math.pi * w) ** 2; x0 += sg * 2.5 * math.sin(math.pi * w)
        legs[s] = (V((x0, -f - 13 * (1 - math.cos(rad(p))), ANKLE + 13 * math.sin(rad(p)) + up)), p, sg * .2)
    sway = 2.6 * math.sin(tau * (u + .07)); tw = 4 * math.sin(tau * (u + .02)); roll = 2 * math.sin(tau * (u + .1)); h = hang(pull)
    turn = {'pelvis': yaw(tw) @ side(roll) @ lean(h['pelvis']), 'spine_01': lean(h['spine_01']), 'spine_02': lean(h['spine_02']) @ yaw(-tw * .3), 'spine_03': lean(h['spine_03']) @ yaw(-tw * .4) @ side(-roll * .6), 'spine_04': lean(h['spine_04']) @ yaw(-tw * .3),
            'spine_05': lean(h['spine_05']) @ side(-roll * .6), 'neck_01': lean(h['neck_01']), 'neck_02': lean(h['neck_02']), 'head': lean(h['head'] + 3 * sink) @ side(4 * math.sin(tau * (u - .12)) + 3), 'clavicle_l': side(-5), 'clavicle_r': side(5)}
    arms = {}
    for s, ph in (('l', .5), ('r', 0.0)):
        a = 3.5 * math.sin(tau * (u + ph - .2)) + 1 - 4 * pull; b = 5 * math.sin(tau * (u + ph - .28)) + 4 - 4 * pulse(u, .78, .1); arms[s] = (down(a, 8, s), down(b, 5, s), down(b + 4, 2, s))
    return turn, V((sway, 7.0 - 3.0 * pull, -6.0 - 2.6 * sink)), arms, legs
def stand(u):
    """The same, the feet together: a slow sway round."""
    c, d = math.sin(tau * u), math.cos(tau * u); h = hang(.35 * d)
    turn = {n: lean(a) for n, a in h.items()}; turn['pelvis'] = side(1.4 * c) @ turn['pelvis'] @ yaw(3); turn['spine_03'] = turn['spine_03'] @ side(1.2 * c); turn['head'] = turn['head'] @ side(4 + 3 * math.sin(tau * (u - .12))); turn['clavicle_l'] = side(-5); turn['clavicle_r'] = side(5)
    legs = {'l': (V((10, -3, ANKLE)), 0, .2), 'r': (V((-9.5, 3, ANKLE)), 0, -.25)}
    arms = {s: (down(1 + 2 * math.sin(tau * (u - .1)), 8 + 2 * c * g, s), down(4 + 3 * math.sin(tau * (u - .16)), 5 + 2 * c * g, s), down(8 + 3 * math.sin(tau * (u - .2)), 2, s)) for s, g in (('l', 1), ('r', -1))}
    return turn, V((2.2 * c, 5 + 1.2 * d, -4.5)), arms, legs
