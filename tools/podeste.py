#!/usr/bin/env python3
"""Stellt in jedes Level zwei Podeste ("podeste"): eins niedrig mit Stern, eins hoch mit Herz. tools/podeste.py [Level …]
Nie auf Kampfplätzen, nie auf dem Weg. Von Hand gesetzte (fünfter Wert "hand") bleiben."""
import glob, json, math, random, re, sys
from pathlib import Path
def abstand_weg(p, weg):
    b = 1e9
    for (ax, az), (bx, bz) in zip(weg, weg[1:]):
        dx, dz = bx - ax, bz - az; t = max(0, min(1, ((p[0] - ax) * dx + (p[1] - az) * dz) / max(1e-6, dx * dx + dz * dz)))
        b = min(b, math.hypot(ax + dx * t - p[0], az + dz * t - p[1]))
    return b
def setze(pfad):
    s = Path(pfad).read_text(); d = json.loads(s); r = random.Random('podest' + d['nummer'])
    drin = lambda p, f, m=0.: f['x'][0] + m <= p[0] <= f['x'][1] - m and f['z'][0] + m <= p[1] <= f['z'][1] - m
    frei = lambda p, m: all(any(drin((p[0] + m * math.cos(a), p[1] + m * math.sin(a)), f) for f in d['boden']) for a in (k * math.pi / 8 for k in range(16)))
    # Nie im Durchgang: Durch die Stellen, an denen sich zwei Flächen überlappen, führt die Wegsuche der Computerfreunde
    tore = []
    for i, f in enumerate(d['boden']):
        for g in d['boden'][:i]:
            q = {k: [max(f[k][0], g[k][0]), min(f[k][1], g[k][1])] for k in 'xz'}
            if q['x'][1] - q['x'][0] >= 1.5 and q['z'][1] - q['z'][0] >= 1.5: tore.append(q)
    punkte = [tuple(x['ort']) for x in d['dinge']] + [tuple(x['bis']) for x in d['dinge'] if isinstance(x.get('bis'), list)] + [tuple(d['start']), tuple(d['ziel'])] + [tuple(k[:2]) for k in d.get('klang', [])] + [tuple(k[:2]) for q in ('blitz', 'ableiter') for k in d.get(q, [])] + [tuple(g) for z in d.get('zwei', []) if z['was'] == 'kette' for g in z['griffe'] + [z['tor']]]
    trocken = [f for f in d['boden'] if not f.get('nass')]; nass = [f for f in d['boden'] if f.get('nass')]  # nie im Teich
    truhen = [tuple(x['ort']) for x in d['dinge'] if 'truhe' in x['was'] or x['was'] == 'klangkiste']
    # An Wegpunkten biegen alle ab, zwischen Glocken und Schläfern wird geschlichen: Dort ist kein Platz für ein Podest
    meide = [tuple(w) for w in d['weg']] + [tuple(x['ort']) for x in d['dinge'] if x['was'] in ('glocke', 'schlaefer')]
    kaputt = [tuple(o[:2]) for L in d.get('kaputt', {}).values() for o in L]
    weg = [tuple(d['start'])] + [tuple(w) for w in d['weg']]
    if isinstance(d.get('karren'), dict): weg += [tuple(w) for w in d['karren'].get('weg', [])]
    da = [p for p in d.get('podeste', []) if len(p) > 4]
    gut, eng = [], []
    for _ in range(60000):
        f = r.choice(trocken); p = (round(r.uniform(*f['x']), 1), round(r.uniform(*f['z']), 1))
        if frei(p, 1.75) and not any(drin(p, q, -1.2) for q in nass) and any(drin(p, q) and min(q['x'][1] - q['x'][0], q['z'][1] - q['z'][0]) >= 7.5 for q in d['boden']) and not any(drin(p, q, -2.6) for q in tore) and all(not drin(p, k, -1.8) for k in d['kampf']) and all(math.dist(p, q) > 2.9 for q in punkte) and all(math.dist(p, q) > 4.2 for q in truhen) and all(math.dist(p, q) > 3.8 for q in meide) and all(math.dist(p, q) > 1.9 for q in kaputt) and 2.2 < abstand_weg(p, weg) < 12:
            eng.append(p)
            if all(math.dist(p, q) > 3.3 for q in punkte) and all(math.dist(p, q) > 5.5 for q in truhen) and all(math.dist(p, q) > 2.3 for q in kaputt) and 2.5 < abstand_weg(p, weg) < 8: gut.append(p)

    fern, fern2 = ([p for p in L if math.dist(p, d['start']) > 24 and math.dist(p, d['ziel']) > 14] for L in (gut, eng))  # am Start wäre es überall dasselbe
    for nr, fund in ((2, 'herz'), (1, 'stern')):  # das Herz zuerst: Am Start braucht es noch niemand
        if any(q[2] == nr for q in da): continue
        for quelle, weit in ((fern, 40), (fern2, 40), (fern2, 12), (gut, 18), (gut, 3.4)):
            if w := [p for p in quelle if all(math.dist(p, q[:2]) > weit for q in da)]: da.append([*r.choice(w), nr, fund]); break
    s = re.sub(r'  "podeste": \[.*\],\n', '', s)
    if da: s = s.replace('  "ziele":', '  "podeste": ' + json.dumps(da) + ',\n  "ziele":', 1)
    json.loads(s); Path(pfad).write_text(s); print(d['nummer'], len(gut), len(fern), len(fern2), da)
if __name__ == "__main__":
  for p in sorted(glob.glob('data/level-*.json')):
      if len(sys.argv) < 2 or p[11:14] in sys.argv[1:]: setze(p)
