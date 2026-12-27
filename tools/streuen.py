#!/usr/bin/env python3
"""Verteilt Krüge, Kisten, Fässer und Sträucher ("kaputt") an den Rändern der Wege: tools/streuen.py [Level …]
Immer dieselbe Verteilung. Der dritte Wert ("herz", "stern") ist fester Inhalt und bleibt von Hand gesetzt erhalten."""
import glob, json, math, random, re, sys
WALD = ['strauch', 'strauch', 'krug', 'fass']; WIESE = ['krug', 'krug', 'kiste', 'strauch', 'fass']; BURG = ['krug', 'krug', 'kiste', 'fass']; SCHNEE = ['kiste', 'fass', 'krug', 'strauch']
STRAND = ['kiste', 'fass', 'krug', 'kiste']; GLUT = ['kiste', 'fass', 'kiste', 'krug']; WUESTE = ['krug', 'krug', 'kiste', 'krug', 'fass']
R = .75  # so viel Platz braucht eines
def abstand_weg(p, weg):
    b = 1e9
    for (ax, az), (bx, bz) in zip(weg, weg[1:]):
        dx, dz = bx - ax, bz - az; t = max(0, min(1, ((p[0] - ax) * dx + (p[1] - az) * dz) / max(1e-6, dx * dx + dz * dz)))
        b = min(b, math.hypot(ax + dx * t - p[0], az + dz * t - p[1]))
    return b
def streue(pfad):
    s = open(pfad).read(); d = json.loads(s); r = random.Random('staub' + d['nummer'])
    drin = lambda p, f, m=0.: f['x'][0] + m <= p[0] <= f['x'][1] - m and f['z'][0] + m <= p[1] <= f['z'][1] - m
    land = [f for f in d['boden'] if not f.get('nass') and 'nach' not in f]; nass = [f for f in d['boden'] if f.get('nass')]
    frei = lambda p, m: any(drin(p, f) for f in land) and not any(drin(p, f, -.4) for f in nass) and all(any(drin((p[0] + m * math.cos(a), p[1] + m * math.sin(a)), f) for f in land) for a in (k * math.pi / 4 for k in range(8)))
    fest = [tuple(x['ort']) for x in d['dinge']] + [tuple(d['start']), tuple(d['ziel'])] + [tuple(s) for s in d.get('schlote', [])] + [tuple(k[:2]) for k in d.get('klang', [])] + [tuple(k[:2]) for q in ('blitz', 'ableiter') for k in d.get(q, [])] + [tuple(g) for z in d.get('zwei', []) if z['was'] == 'kette' for g in z['griffe'] + [z['tor']]] + [tuple(s[k:k + 2]) for s in d.get('treibsand', []) for k in range(0, len(s), 2)]
    spiel = [k for k in d['kampf'] if 'spiel' in k or 'boss' in k or 'tor' in k]
    platz = [k for k in d['kampf'] if k not in spiel]
    alt = [(n, o) for n, L in d.get('kaputt', {}).items() for o in L if len(o) > 2]
    da = [tuple(o[:2]) for _, o in alt]; aus = {}
    for n, o in alt: aus.setdefault(n, []).append(o)
    art = ('krug', 'krug', 'fass', 'kiste') if d.get('hoehle') else ('krug', 'kiste', 'krug') if d.get('wolke') else WALD if d.get('moor') else WUESTE if d.get('wueste') else GLUT if d.get('glut') else STRAND if d.get('strand') else BURG if d.get('burg') else SCHNEE if d.get('schnee') else WALD if d.get('wald') else WIESE
    weg = [tuple(d['start'])] + [tuple(w) for w in d['weg']]
    for f in land:
        flaeche = (f['x'][1] - f['x'][0]) * (f['z'][1] - f['z'][0])
        for _ in range(max(1, min(3, round(flaeche / 90)))):
            for versuch in range(60):  # ein Grüppchen am Rand
                s_ = r.randrange(4); m = .95
                x = r.uniform(f['x'][0] + m, f['x'][1] - m) if s_ < 2 else f['x'][s_ - 2] + (m if s_ == 2 else -m)
                z = r.uniform(f['z'][0] + m, f['z'][1] - m) if s_ > 1 else f['z'][s_] + (m if s_ == 0 else -m)
                if s_ == 1 and r.random() < .5: continue  # vorn verdeckt es eher etwas
                n = r.choice((1, 2, 2, 3)); w = r.uniform(0, 6.28)
                G = [(x, z)] + [(x + math.cos(w + k * 1.25) * 1.25, z + math.sin(w + k * 1.25) * 1.25) for k in range(n - 1)]
                gut = lambda p: frei(p, R) and all(math.hypot(p[0] - q[0], p[1] - q[1]) > 2.6 for q in fest) and all(math.hypot(p[0] - q[0], p[1] - q[1]) > 5 for q in da) and abstand_weg(p, weg) > 1.7 and not any(drin(p, k, -1.5) for k in spiel)
                gut_platz = lambda p: all(not drin(p, k) or min(p[0] - k['x'][0], k['x'][1] - p[0], p[1] - k['z'][0], k['z'][1] - p[1]) < 2.4 for k in platz)
                gasse = lambda p: any(g['x'][0] - 3 < p[0] < g['x'][1] + 1 for g in d.get('gabel', []))  # die Gassen der Irrlichter bleiben frei
                G = [p for p in G if gut(p) and gut_platz(p) and not gasse(p)]
                if not G: continue
                da += G
                for p in G: aus.setdefault(r.choice(art), []).append([round(p[0], 1), round(p[1], 1)])
                break
    text = '"kaputt": {' + ', '.join(f'"{n}": {json.dumps(aus[n])}' for n in ('krug', 'kiste', 'fass', 'strauch') if n in aus) + '},'
    s = re.sub(r'  "kaputt": \{.*\},\n', '', s); s = s.replace('  "ziele":', '  ' + text + '\n  "ziele":', 1); json.loads(s); open(pfad, 'w').write(s)
    print(d['nummer'], {n: len(L) for n, L in aus.items()}, sum(map(len, aus.values())))
for p in sorted(glob.glob('data/level-*.json')):
    if len(sys.argv) < 2 or p[11:14] in sys.argv[1:]: streue(p)
