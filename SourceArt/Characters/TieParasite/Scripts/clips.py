sin = lambda u, ph=0.0: math.sin(math.tau * (u + ph))
ref = loose()
# on the neck
for n, p in GRIPS.items(): clip('Grip_' + n, [p, p])
# standing and looking about
clip('Idle', [loose(h=.7 * sin(u), tilt=14 + 2 * sin(u, .2), roll=2 * sin(u, .1), sway=6 * sin(u, .3), lift=3 * sin(2 * u), open_=1 + .12 * sin(2 * u, .25),
      tie=[a + 4 * sin(u, -.06 * i) * (i + 1) / 8 for i, a in enumerate(SCORP)]) for u in [i / 90 for i in range(91)]])
# running: a cycle of 6 frames at 480 cm/s, a foot is down for a third of it
def foot(l, u):
    s, f = LEGS[l]; u = (u + {'fl': 0, 'br': .12, 'fr': .5, 'bl': .62}[l]) % 1; h = home(l); D = 15.0
    if u < .34: return h + V((0, -D + 2 * D * u / .34, 0))
    w = (u - .34) / .66; return h + V((-s * 3 * math.sin(math.pi * w), D - 2 * D * ease(w), 9 * math.sin(math.pi * w)))
clip('Run', [loose(h=1.0 + 1.3 * sin(2 * u), tilt=8 + 4 * sin(2 * u, .2), roll=4 * sin(u), sway=5 * sin(u, .25), lift=6 * sin(2 * u, .1), open_=.9,
      feet={l: foot(l, u) for l in LEGS}, tie=[a + 7 * sin(2 * u, -.05 * i) * (i + 1) / 8 + 8 for i, a in enumerate(SCORP)]) for u in [i / 12 * 2 % 1 if i < 12 else 0 for i in range(13)]])
# the jump on the neck: crouch for 0.6 s, fly rearing up, then on the neck (its frame is turned round there)
crouch = loose(h=-6.5, tilt=-10, open_=1.5, lift=14, shift=(0, 4), tie=(40, 62, 80, 110, 140, 165, 185, 195))
def air(pitch, yaw=0, at=(0, 0, 30), legs=(30, 35, -25, -60), open_=1.9, tie=(-10, -12, -10, -6, 0, 4, 8, 10), az=40):
    M = Matrix.Translation(at) @ Matrix.Rotation(rad(yaw), 4, 'Z') @ Matrix.Rotation(rad(pitch), 4, 'X')
    p = {'root': Matrix.Identity(4), 'module': M, 'knot': knot_of(M), **rest_arms(M, open_=open_, lift=-10)}
    for l in LEGS: p.update(leg_rel(M, l, rad(az), legs))
    p.update(tie_curve(p['knot'], tie)); return p
clip('LeapWindUp', between([(0, ref, None), (11, crouch, None), (15, loose(h=-7.5, tilt=-14, open_=1.6, lift=18, shift=(0, 5), tie=(36, 58, 76, 106, 136, 162, 182, 192)), None), (18, loose(h=-7, tilt=-16, open_=1.6, lift=18, shift=(0, 5), tie=(36, 58, 76, 106, 136, 162, 182, 192)), None)]))
fly = air(-70, at=(0, 0, 30)); clip('Fly', between([(0, loose(h=5, tilt=-35, open_=1.7), None), (4, air(-50, at=(0, 0, 26), legs=(10, 10, -40, -70), az=55), None), (9, fly, None), (14, air(-74, at=(0, 0, 30), legs=(34, 42, -20, -55)), None)]))
g = GRIPS['M2']; gm = g['module']; here = gm.translation
seat0 = air(-74, 180, at=here + V((0, -5, -2)), legs=(34, 42, -20, -55))
def on_neck(legs, sc, arms_u, tie_u, back=0.0):
    M = gm.copy(); M.translation = here + V((0, -back, 0)); p = {'root': Matrix.Identity(4), 'module': M, 'knot': knot_of(M)}
    o = rest_arms(M, open_=1.9, lift=-10)
    for s in 'lr':
        o['module'] = M
        for i in range(P.ARM_N):
            n = f'arm_{s}_{i+1}'; par = f'arm_{s}_{i}' if i else 'module'; la, lb = o[par].inverted() @ o[n], g[par].inverted() @ g[n]
            a, b = la.decompose(), lb.decompose(); u = max(0, min(1, arms_u * 1.6 - .12 * i)); p[n] = p[par] @ Matrix.LocRotScale(a[0].lerp(b[0], u), a[1].slerp(b[1], u), a[2].lerp(b[2], u))
    for l in LEGS: p.update(leg_rel(M, l, rad(40 + 25 * (1 - sc)), legs, sc))
    for i, a in enumerate((-10, -12, -10, -6, 0, 4, 8, 10)):
        n = f'tie_0{i+1}'; par = f'tie_0{i}' if i else 'knot'; c = tie_curve(p['knot'], (-10, -12, -10, -6, 0, 4, 8, 10)); la, lb = c[n] if i == 0 else c[par].inverted() @ c[n], g[par].inverted() @ g[n]
        if i == 0: la = p['knot'].inverted() @ la
        a_, b_ = la.decompose(), lb.decompose(); p[n] = p[par] @ Matrix.LocRotScale(a_[0].lerp(b_[0], tie_u), a_[1].slerp(b_[1], tie_u), a_[2].lerp(b_[2], tie_u))
    return p
clip('Seat', between([(0, seat0, None), (3, on_neck((40, 20, -60, -80), 1, .45, 0), None), (6, on_neck((60, 60, -70, -100), .95, 1, .3), None), (9, on_neck((20, 120, -110, -160), .6, 1, .75), None), (12, g, None)]))
# knocked off: on its back, the legs twitch
def back(t, curl, z=7.0):
    return air(180 + 3 * sin(t * 2), at=(0, 2, z), legs=(6 + 4 * sin(t * 3), 14 - curl * .5 + 7 * sin(t * 5, .1), -50 - curl * 1.2 + 9 * sin(t * 4, .3), -85 - curl * 1.4 + 12 * sin(t * 7)), open_=1.6 + .15 * sin(t * 4), tie=(-4, -2, 0, 2 + 3 * sin(t * 3), 2, 1, 0, 0), az=42)
loop = [back(i / 60, 25) for i in range(61)]
clip('Stun', between([(0, air(-60, at=(0, 0, 34), legs=(50, 60, 20, -20), open_=2.0), None), (4, air(70, at=(0, 0, 26), legs=(55, 65, 30, -10), open_=2.0), None), (8, back(0, 5, 6.5), lambda u: u * u), (11, back(0, 18, 10.5), None), (15, loop[0], lambda u: u * u)]))
clip('StunLoop', loop)
# death: the legs give way, the tie drops, the light goes out with the burst
flat = loose(h=-HIP_H + 3.2, tilt=2, roll=7, open_=1.5, lift=-9, feet={l: home(l) * 1.16 for l in LEGS}, tie=(8, 2, -2, -3, 0, 0, 0, 0))
clip('Death', between([(0, ref, None), (4, loose(h=5, tilt=-22, roll=-8, open_=1.9, lift=20, tie=(80, 92, 100, 104, 108, 110, 112, 112)), None), (12, flat, lambda u: u * u), (15, loose(h=-HIP_H + 4.4, tilt=4, roll=5, open_=1.5, lift=-5, feet={l: home(l) * 1.16 for l in LEGS}, tie=(12, 5, 0, -4, 0, 0, 0, 0)), None), (19, flat, None), (48, flat, None)]))

# the tail alone, ahead of it: the blueprint turns it at whom it watches. Clips of the strike last a second: their time is how far it got
CURVES = {}
def tail(name, lines, path=G.STILL, glow=None):
    poses = []; base = {k: v for k, v in ref.items() if not k.startswith(('tie', 'rib', 'tail'))}
    if not name.startswith('Loose'): base['knot'] = base['knot'] @ Matrix.Rotation(rad(G.TURN), 4, 'X')
    K = whole(dict(base))['tail']
    n = len(lines); w = [G.shape(path, i / (n - 1)) for i in range(n)]
    for line, x in zip(lines, w): p = dict(base); p['tail'] = K; p.update({k: K @ m for k, m in G.frames(line, x).items()}); poses.append(p)
    clip(name, poses)
    c = {k: [round(x.get(k, 0), 4) for x in w] for k in G.SHAPES}; c['Glow'] = [round(g, 4) for g in (glow or [0] * n)]; CURVES[f'A_{NAME}_{name}'] = c
U = [i / 30 for i in range(31)]; G0 = [G.glow_wind(u) for u in U]; G1 = [4.5 - .5 * u for u in U]; G2 = [4 * (1 - u) for u in U]
tail('Watch', [G.watch(i / 90) for i in range(91)]); tail('Search', [G.search(i / 120) for i in range(121)])
for s, n in ((-1, 'R'), (1, 'L')):                       # the worker's left is +X
    tail('WindUp_' + n, [G.windup(u, s) for u in U], G.WIND, G0)
    for r, far in ((G.FAR, ''), (G.NEAR, 'Near')): tail(f'DartOut{far}_' + n, [G.strike(u, s, r) for u in U], G.DART, G1)
for r, far in ((G.FAR, ''), (G.NEAR, 'Near')): tail('DrawBack' + far, [G.draw_back(u, 1, 0, r) for u in U], G.BACK, G2)
tail('LooseWindUp', [G.loose_windup(u) for u in U], G.LOOSE_WIND, G0); 
for r, far in ((200.0, ''), (90.0, 'Near')): tail('LooseDartOut' + far, [G.loose_strike(u, r) for u in U], G.DART, G1); tail('LooseDrawBack' + far, [G.loose_back(u, r) for u in U], G.BACK, G2)
import json as _j; _j.dump(CURVES, open(os.path.join(OUT, 'curves.json'), 'w'))
