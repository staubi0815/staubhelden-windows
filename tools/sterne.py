#!/usr/bin/env python3
"""Macht aus den Zeilen von tests/messe_spiele.cpp die Grenzen für zwei und drei Sterne: tools/sterne.py mess1.txt mess2.txt … > src/sim/sterne.h
Zwei Sterne: 65 % von dem, was Computerspieler im Schnitt schaffen, drei: das Ganze. Bei Zeitspielen das 1,35-Fache und das Einfache."""
import sys, re
ZEIT = {3, 5, 6, 8, 10, 11, 12, 24, 29, 33, 39, 40, 42}  # wie wertRegel()
M = {}
for f in sys.argv[1:]:
    for z in open(f):
        if m := re.match(r'M (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)/(\d+)', z): a, st, n, w, _, gut, _ = map(int, m.groups()); M.setdefault((a, st, n), []).extend([w] * gut)
S = {k: sum(v) / len(v) for k, v in M.items() if v}
def wert(a, st, n):
    if (a, st, n) in S: return S[a, st, n]
    for q in range(st - 1, -1, -1):  # auf Hardcore schaffen es die Computer nicht immer: vorsichtig von der leichteren Stufe aus
        if (a, q, n) in S: return S[a, q, n] * ((1.15 if a in ZEIT else .85) ** (st - q))
    return 0
print('// Erzeugt von tools/sterne.py aus tests/messe_spiele.cpp, nicht von Hand ändern. Je Spiel, Stufe und Spielerzahl: ab wann es zwei und drei Sterne gibt.\n// Bei Zeitspielen Takte, sonst Kristalle oder Tore\nconstexpr int STERNE[SPIELE][4][4][2] = {')
for a in range(46):
    Z = []
    for st in range(4):
        P = []
        for n in range(1, 5):
            w = wert(a, st, n)
            if a in ZEIT: d = round(w / 60) * 60; z = round(w * 1.35 / 60) * 60; z = max(z, d + 60) if w else 0
            else: z = max(1, round(w * .65)) if w else 0; d = max(z + 1, round(w)) if w else 0
            P.append('{%d, %d}' % (z, d))
        Z.append('{' + ', '.join(P) + '}')
    print('    {' + ', '.join(Z) + '},')
print('};')
