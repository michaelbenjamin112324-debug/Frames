"""Measures a map: the bots' walk grid, blocked starts, running times, ground reached first, sight lines, exposed spawns.
Tools\frames check LowTide. It only reads the map. Times are at sprint speed, 8.5 m/s, mean of the six starts of a side.
SPOTS: places to time, as (name, x, y, floor height). SIZE: half the map, in cm. A map that is not listed is measured without them."""
import os
MAPNAME = os.environ['FRAMES_MAP']
SIZE = {'L_LowTide': (3200, 2000), 'L_LastRites': (3600, 2400), 'L_DryDock': (3600, 2400), 'L_LastTrain': (3200, 2000)}.get(MAPNAME, (4000, 2400))
SPOTS = {
    'L_DeadAir': [('relay ground west', -200, 0, 0), ('relay ground east', 200, 0, 0), ('relay upper north', 0, -600, 400), ('relay upper south', 0, 600, 400), ('relay upper west', -600, 0, 400), ('relay upper east', 600, 0, 400), ('garden house', 100, -1700, 0), ('garden house roof', 0, -1600, 400), ('garden mid north', 0, -2200, 0), ('duct mid tunnel', 0, 1650, 0), ('duct container top', 0, 1980, 260), ('duct mid south', 0, 2250, 0), ('corner platform SW', -3500, 2000, 200), ('corner platform NE', 3500, -2000, 200), ('dock roof', 3400, 800, 400), ('studio deck', -3400, -700, 400)],
    'L_LowTide': [('stage top', 0, 0, 200), ('market west', -900, 0, 0), ('underpass middle', -200, -1500, 0), ('underpass roof', -200, -1500, 400), ('tide middle', 200, 1700, 0), ('container top west', -800, 1500, 260)],
    'L_LastRites': [('altar top', -100, 100, 200), ('nave west', -600, 0, 0), ('gallery north', 0, -1200, 400), ('gallery south', 0, 1200, 400), ('long walk', -1000, -2000, 0), ('vestry', 800, -2000, 0), ('vestry roof', 1200, -2000, 400)],
    'L_HighRent': [('square', 0, 500, 0), ('machine top', -100, 0, 200), ('skyway north', 0, -1200, 400), ('skyway south', 0, 1200, 400), ('tower NW floor', -1500, -900, 400), ('tower NW roof', -1500, -800, 800), ('tower SW roof', -1500, 800, 800), ('tower NE roof', 1500, -800, 800), ('back street north', 0, -2200, 0)],
    'L_DryDock': [('the break', 0, 100, 0), ('deck west', -800, 200, 200), ('gangway', 0, -100, 460), ('quay west', -800, -2000, 200), ('slip north west', -1000, -1000, 0), ('paint shop', 1000, -2000, 0), ('paint shop roof', 1500, -1900, 400)],
    'L_LastTrain': [('concourse', 0, 0, 0), ('train roof west', -900, -600, 260), ('platform west', -800, -1600, 200), ('arcade west', -800, 1600, 0), ('arcade roof west', -800, 1700, 400)],
    'L_HighWire': [('stage', -100, 0, 400), ('bridge west', -200, -1000, 400), ('glass house', -1000, -1900, 0), ('glass house roof', -900, -1800, 400), ('under the boards', -1300, 1100, 0), ('stack', -700, 1700, 0)],
}.get(MAPNAME, [])
import unreal, math, heapq, random, time
W = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); SL = unreal.SystemLibrary; V = unreal.Vector; N = unreal.DrawDebugTrace.NONE
WS = [unreal.ObjectTypeQuery.OBJECT_TYPE_QUERY1]; T0 = time.time()
def ray(a, b):
    h = SL.line_trace_single_for_objects(W, a, b, WS, False, [], N, True); return h.to_tuple() if h else None
def ztop(h): return h[5].z if isinstance(h[5], unreal.Vector) else h[4].z
def sweep(a, b, r, hh): return SL.capsule_trace_single_for_objects(W, a, b, r, hh, WS, False, [], N, True) is not None
def over(p, r, hh):
    q = SL.capsule_overlap_actors(W, p, r, hh, WS, None, []); return bool(q)
A = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
starts = {str(a.get_editor_property('player_start_tag')): a.get_actor_location() for a in A if isinstance(a, unreal.PlayerStart)}
if not all(ray(p, p - V(0, 0, 900)) for p in starts.values()) or len(starts) < 12: raise SystemExit('No floor under a start, or fewer than 12 starts: the map is unfinished or did not load.')
# ---- bots' own grid, same rules as ABLGameMode::BuildNavGrid
P = [V(-3750 + 300 * i, -2250 + 300 * j, 95) for i in range(26) for j in range(16)]; P = [p for p in P if not over(p, 48, 84)]
L = {i: [] for i in range(len(P))}
for i, a in enumerate(P):
    for j in range(i + 1, len(P)):
        b = P[j]
        if abs(a.x - b.x) < 450 and abs(a.y - b.y) < 450 and math.dist((a.x, a.y), (b.x, b.y)) < 450 and not sweep(a, b, 48, 84): L[i].append(j); L[j].append(i)
seen, comps = set(), []
for i in L:
    if i in seen: continue
    st, c = [i], []; seen.add(i)
    while st:
        k = st.pop(); c.append(k)
        for n in L[k]:
            if n not in seen: seen.add(n); st.append(n)
    comps.append(c)
comps.sort(key=len, reverse=True); print('NAV points', len(P), 'islands', [len(c) for c in comps], 'cut off', [(P[k].x, P[k].y) for c in comps[1:] for k in c][:20])
near = lambda p: min((k for k in L if L[k]), key=lambda k: (P[k].x - p.x) ** 2 + (P[k].y - p.y) ** 2)
print('NAV starts off the main island', [s for s, p in starts.items() if near(p) not in comps[0]])
# ---- starts and posts: free of walls, floor right below
for a in A:
    if isinstance(a, (unreal.PlayerStart, unreal.TargetPoint)):
        p = a.get_actor_location(); h = ray(p, p - V(0, 0, 400)); print('PLACE %-10s blocked %s floor %.0f below' % (a.get_actor_label(), over(p, 36, 90), p.z - ztop(h) if h else -1), end='; ')
print()
# ---- all floors on a 100 cm grid
F = {}
for i in range(79):
    for j in range(47):
        x, y, z, l = -3900 + 100 * i, -2300 + 100 * j, 2400, []
        for _ in range(12 if abs(x) < SIZE[0] and abs(y) < SIZE[1] else 0):
            h = ray(V(x, y, z), V(x, y, -100))
            if not h: break
            q = ztop(h)
            if not over(V(x, y, q + 96), 30, 82): l.append(round(q))
            z = q - 45
            if z < 0: break
        F[i, j] = l
print('FLOORS', sum(map(len, F.values())), 'time %.1f' % (time.time() - T0))
E = {}; node = [(i, j, z) for (i, j), l in F.items() for z in l]
pos = lambda n, up=96: V(-3900 + 100 * n[0], -2300 + 100 * n[1], n[2] + up)
for n in node:
    for di, dj in ((1, 0), (0, 1), (1, 1), (1, -1)):
        for z in F.get((n[0] + di, n[1] + dj), ()):
            m = (n[0] + di, n[1] + dj, z); lo, hi = (n, m) if n[2] < z else (m, n); dz = hi[2] - lo[2]; top = hi[2] + 100
            if dz > 800: continue
            if sweep(V(*[getattr(pos(lo), k) for k in 'xy'], top), V(*[getattr(pos(hi), k) for k in 'xy'], top), 30, 78): continue
            if dz > 5 and dz > 60 and ray(pos(lo, 40), V(pos(lo).x, pos(lo).y, top)): continue
            d = 100 * math.hypot(di, dj) / 850
            E.setdefault(hi, []).append((lo, d)); 
            if dz <= 60: E.setdefault(lo, []).append((hi, d))
            elif dz <= 230: E.setdefault(lo, []).append((hi, d + .5))
def dijkstra(src):
    D = {s: 0 for s in src}; H = [(0, s) for s in src]
    while H:
        d, n = heapq.heappop(H)
        if d > D[n]: continue
        for m, c in E.get(n, ()):
            if d + c < D.get(m, 1e9): D[m] = d + c; heapq.heappush(H, (d + c, m))
    return D
def snap(p, tol=130): return min((n for n in node if abs(n[2] + 92 - p.z) < tol), key=lambda n: (pos(n).x - p.x) ** 2 + (pos(n).y - p.y) ** 2)
R = {}
for s in ('West', 'East'):  # mean over the six starts
    q = [dijkstra([snap(starts['%s_%d' % (s, i)])]) for i in range(6)]; R[s] = {n: sum(z[n] for z in q) / 6 for n in q[0] if all(n in z for z in q)}
for name, x, y, z in SPOTS:
    n = snap(V(x, y, z + 92), 40); print('TIME %-20s west %5.2f s  east %5.2f s' % (name, R['West'].get(n, -1), R['East'].get(n, -1)))
un = [n for n in node if n not in R['West'] and n not in R['East']]; print('UNREACHED on foot', len(un), 'low ones', [(pos(n).x, pos(n).y, n[2]) for n in un if n[2] < 200][:12], 'heights', sorted({n[2] for n in un}))
# ---- where the sides meet: cells reached at the same time
half = [n for n in node if n in R['West'] and n in R['East']]; w = sum(R['West'][n] < R['East'][n] - .15 for n in half); e = sum(R['East'][n] < R['West'][n] - .15 for n in half); print('GROUND first reached by west %d east %d even %d' % (w, e, len(half) - w - e))
# ---- sight
random.seed(3); eye = lambda n: pos(n, 160); B = {}
for _ in range(16000):
    a, b = random.choice(half), random.choice(half); d = math.dist((a[0], a[1], a[2] / 100), (b[0], b[1], b[2] / 100)); k = int(d // 10); s = B.setdefault(k, [0, 0]); s[0] += 1; s[1] += ray(eye(a), eye(b)) is None
print('SIGHT open pairs by distance', {'%d-%dm' % (k * 10, k * 10 + 10): '%d%%' % (100 * v[1] / v[0]) for k, v in sorted(B.items())})
best = []
for a in random.sample(half, 900):
    for b in random.sample(half, 14):
        d = 100 * math.dist(a[:2], b[:2])
        if d > 5000 and ray(eye(a), eye(b)) is None: best.append((round(d), a, b))
best.sort(reverse=True); print('LONGEST', [(d, (pos(a).x, pos(a).y, a[2]), (pos(b).x, pos(b).y, b[2])) for d, a, b in best[:6]], 'over 50 m:', len(best))
for s, o in (('West', 'East'), ('East', 'West')):
    foe = [n for n in half if R[o][n] < R[s][n]]; tot = []
    for i in range(6):
        p = starts['%s_%d' % (s, i)] + V(0, 0, 60); c = [n for n in foe if ray(p, eye(n)) is None]; tot.append(len(c)); 
        if c: m = min(c, key=lambda n: R[o][n]); print('EXPOSED %s_%d seen from %d of %d enemy cells, soonest after %.1f s at (%d,%d,%d)' % (s, i, len(c), len(foe), R[o][m], pos(m).x, pos(m).y, m[2]))
    mid = [n for n in half if abs(pos(n).x) < 1600]; front = [n for n in half if R[s][n] < 1.6 and n in R[s]]; v = sum(ray(eye(random.choice(front)), eye(random.choice(mid))) is None for _ in range(4000)); print('VIEW %s near spawn onto the middle: %.1f%%' % (s, v / 40))
print('time %.1f' % (time.time() - T0))
