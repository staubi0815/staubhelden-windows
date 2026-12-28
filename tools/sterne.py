#!/usr/bin/env python3
"""Macht aus den Zeilen von tests/messe_spiele.cpp die Grenzen für zwei und drei Sterne: tools/sterne.py mess1.txt mess2.txt … > src/sim/sterne.h
Drei Sterne: so gut wie die besseren vier von zehn Durchgängen der Computerspieler, zwei Sterne: 72 % davon. Bei Zeitspielen (Takte mit Strafsekunden)
umgekehrt, zwei Sterne beim 1,3-Fachen. Hinter --schwach stehen Messungen mit Können 0,35: Drei Sterne sollen für sie die Ausnahme sein. SOLL ist die Zeit, ab der es auf Strecken Kristalle für Tempo gibt."""
import sys, re
ZEIT = {3, 5, 6, 8, 10, 11, 12, 24, 27, 29, 33, 39, 40, 42, 48, 50, 51, 52, 53, 54, 55, 56}  # wie wertRegel()
EILIG = {4, 7, 9, 17, 30, 35, 37, 38, 45}  # Strecken, auf denen Tempo in der Hand der Spieler liegt
SPIELE = 57
M, T, W = {}, {}, {}
schwach = False
for f in sys.argv[1:]:
    if f == "--schwach": schwach = True; continue
    for z in open(f):
        if m := re.match(r'M (\d+) (\d+) (\d+) (\d+) (\d+)/(\d+) \S+ P \S+ S \S+ W ?(.*)', z):
            a, st, n, sek, gut, _ = map(int, m.groups()[:6])
            w = [int(q) for q in m.group(7).split()]
            if schwach: W.setdefault((a, st, n), []).extend(w); continue
            if w: M.setdefault((a, st, n), []).extend(w); T.setdefault((a, st, n), []).extend([sek] * gut)
def quantil(v, q):
    v = sorted(v); x = q * (len(v) - 1); i = int(x)
    return v[i] + (v[min(i + 1, len(v) - 1)] - v[i]) * (x - i)
S = {k: quantil(v, .4 if k[0] in ZEIT else .6) for k, v in M.items()}
for k, v in W.items():
    if k in S and v: S[k] = min(S[k], quantil(v, .2)) if k[0] in ZEIT else max(S[k], quantil(v, .8))
Z = {k: sum(v) / len(v) for k, v in T.items()}
def hole(D, a, st, n, je):
    if (a, st, n) in D: return D[a, st, n]
    for q in range(st - 1, -1, -1):  # auf Hardcore schaffen es die Computer nicht immer: vorsichtig von der leichteren Stufe aus
        if (a, q, n) in D: return D[a, q, n] * je ** (st - q)
    for m in (n + 1, n - 1, n + 2, n - 2):  # oder von der nächsten Spielerzahl
        if (a, st, m) in D: return D[a, st, m]
    return None
def soll(a, st, n): return round(hole(Z, a, st, n, 1.15) * 1.15) if a in EILIG and hole(Z, a, st, n, 1.15) else 0
def grenze(a, st, n):
    w = hole(S, a, st, n, 1.2 if a in ZEIT else .85)
    if w is None: return (0, 0)
    if a in ZEIT:
        d = round(w / 60) * 60
        return (max(round(w * 1.3 / 60) * 60, d + 180), d)
    d = max(3, round(w + (soll(a, st, n) - hole(Z, a, st, n, 1.15)) / 2 * (a in EILIG)) + 0)
    return (max(1, min(d - 1, round(d * .72))), d)
print('// Erzeugt von tools/sterne.py aus tests/messe_spiele.cpp, nicht von Hand ändern. Je Spiel, Stufe und Spielerzahl: ab wann es zwei und drei Sterne gibt.\n// Bei Zeitspielen Takte mit Strafsekunden, sonst Kristalle oder Tore\nconstexpr int STERNE[SPIELE][4][4][2] = {')
for a in range(SPIELE):
    print('    {' + ', '.join('{' + ', '.join('{%d, %d}' % grenze(a, st, n) for n in range(1, 5)) + '}' for st in range(4)) + '},')
print('};\n// So viele Sekunden brauchen Computerspieler für eine Strecke und etwas Luft. Wer schneller ist, bekommt Kristalle dazu\nconstexpr int SOLL[SPIELE][4][4] = {')
for a in range(SPIELE):
    print('    {' + ', '.join('{' + ', '.join(str(soll(a, st, n)) for n in range(1, 5)) + '}' for st in range(4)) + '},')
print('};')
