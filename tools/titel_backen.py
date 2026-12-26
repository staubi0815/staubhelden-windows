#!/usr/bin/env python3
"""Schriftzug „STAUBHELDEN": je Buchstabe ein Bild, damit sie im Spiel einzeln hereinfallen können.
Aufruf: python3 tools/titel_backen.py [Probebild.png]   Braucht nur numpy und Pillow.
Schreibt assets/fertig/titel.png (6 x 2 Felder zu 256 x 320) und druckt die Breiten für src/view/titel.h.
Mit tools/titel_backen.py symbol <Bild.png> entsteht aus einem Spielbild das Symbol assets/symbol.jpg fürs Menü."""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
HIER = os.path.dirname(os.path.abspath(__file__)); FERTIG = HIER + '/../assets/fertig/'
WORT = 'STAUBHELDEN'; B, H, S = 256, 320, 3            # Feld und Überabtastung
GR, GRUND, DICK, TIEF, RAND = 214, 232, 7, 17, 11      # Schriftgröße, Grundlinie, Fettung, Tiefe, Rand
FO = ImageFont.truetype(FERTIG + 'schrift.ttf', GR * S)
weich = lambda a, r: np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r * S)), float) / 255
def dicker(a, r):  # rund aufblasen
    im = Image.fromarray((a * 255).astype(np.uint8)); n = max(1, round(r * S / 6))
    for _ in range(n): im = im.filter(ImageFilter.GaussianBlur(r * S / n)).point(lambda v: 255 if v > 40 else int(v * 1.2))
    return np.asarray(im, float) / 255
def schieb(a, dy):
    o = np.zeros_like(a); dy = int(round(dy))
    o[dy:] = a[:len(a) - dy] if dy else a
    return o
def buchstabe(z):
    m = Image.new('L', (B * S, H * S)); ImageDraw.Draw(m).text((B * S / 2, GRUND * S), z, 255, FO, 'ms', stroke_width=DICK * S, stroke_fill=255)
    return np.asarray(m, float) / 255
def schwert():
    """Das T: breite Klinge als Stamm, geschwungene Parierstange als Querbalken, kurzer Griff mit Stein. Bewusst kein Kreuz"""
    def bild(f):
        m = Image.new('L', (B * S, H * S)); f(ImageDraw.Draw(m)); return np.asarray(m, float) / 255
    q = lambda *p: [v * S for v in p]; M = B / 2; O = GRUND - GR * .7 - DICK
    kl = bild(lambda d: d.polygon([(x * S, y * S) for x, y in ((M - 31, O + 30), (M + 31, O + 30), (M + 29, GRUND - 4), (M, GRUND + 40), (M - 29, GRUND - 4))], 255))
    def gold(d):
        for k in range(161):  # Stange: zu den Enden dicker und nach unten gebogen
            t = k / 80 - 1; x, y, r = M + t * 62, O + 16 + 20 * abs(t) ** 2.2, 15 + 6 * abs(t) ** 3; d.ellipse(q(x - r, y - r, x + r, y + r), 255)
        d.ellipse(q(M - 29, O - 12, M + 29, O + 46), 255); d.ellipse(q(M - 19, O - 58, M + 19, O - 20), 255)
    griff = bild(lambda d: d.rounded_rectangle(q(M - 11, O - 34, M + 11, O + 4), 5 * S, 255)); stein = bild(lambda d: d.ellipse(q(M - 16, O + 1, M + 16, O + 33), 255))
    return kl, griff, bild(gold), stein
def licht(a, hoehe):
    """Wölbung: aus geglätteten Rändern Höhe, daraus Licht von links oben"""
    h = sum(weich(a, r) for r in (2, 5, 9)) / 3 * hoehe * S; gy, gx = np.gradient(h); n = np.sqrt(gx * gx + gy * gy + 1)
    return (gx * .45 + gy * .75 + .55) / n / .55, np.clip((gx * .5 + gy * .72 + .5) / n, 0, 1) ** 22
def male(bild, a, farbe):  # farbe: Tripel oder Feld
    a = a[..., None]; bild[..., :3] = bild[..., :3] * (1 - a) + np.asarray(farbe, float) * a; bild[..., 3:] = np.maximum(bild[..., 3:], a)
def verlauf(stufen):
    y = np.arange(H * S) / S; o = GRUND - GR * .7 - DICK; t = np.clip((y - o) / (GRUND + DICK - o), 0, 1)
    return np.stack([np.interp(t, [s[0] for s in stufen], [s[1][k] for s in stufen]) for k in range(3)], 1)[:, None, :].repeat(B * S, 1)
GOLD = verlauf([(0, (255, 246, 172)), (.42, (255, 214, 84)), (.5, (255, 190, 52)), (1, (244, 138, 34))])
LILA = verlauf([(0, (246, 226, 255)), (.45, (206, 164, 250)), (.55, (182, 132, 240)), (1, (134, 84, 208))])
STAHL = verlauf([(0, (255, 255, 255)), (.5, (214, 226, 246)), (1, (164, 180, 220))])
DUNKEL, SEITE_G, SEITE_L = (48, 28, 78), (170, 78, 32), (86, 48, 148)
def broesel(a, k, zuf):
    """Oben links fehlt ein Stück, daneben fliegen die Krümel. k 1 (S) bis fast 0 (B): nach rechts wird es heiler"""
    yy, xx = np.mgrid[0:H * S, 0:B * S] / S; ys, xs = np.nonzero(a > .5); x0, y0 = xs.min() / S, ys.min() / S
    d = np.hypot((xx - x0) * .8, (yy - y0) * 1.1); weg = np.zeros_like(a, bool); kr = []
    for _ in range(int(16 * k) + 3):
        w, r = zuf.uniform(-.2, 1.6), zuf.uniform(0, 1) ** .7 * 58 * k; mx, my, g = x0 + math.cos(w) * r, y0 + math.sin(w) * r, zuf.uniform(6, 13) * (1.15 - r / 90)
        weg |= np.hypot(xx - mx, yy - my) < g
    krume = np.zeros_like(a)
    for _ in range(200):
        w, r = zuf.uniform(2.7, 5.0), zuf.uniform(10, 44); mx, my, g = x0 + 16 + math.cos(w) * r, y0 + 16 + math.sin(w) * r, zuf.uniform(5, 10.5) * (1.12 - r / 75)
        if len(kr) >= int(6 * k) + 1 or any(math.hypot(mx - a_, my - b_) < g + c_ + 2.5 for a_, b_, c_ in kr): continue
        kr.append((mx, my, g)); krume = np.maximum(krume, np.clip((g - np.hypot(xx - mx, yy - my)) * S, 0, 1))
    return np.where(weg, 0, a), krume
def fertig(teile, krume=None):
    """teile: [(Form, Verlauf, Seitenfarbe, Glanz)]"""
    alles = np.maximum.reduce([t[0] for t in teile]); bild = np.zeros((H * S, B * S, 4)); bild[..., :3] = DUNKEL
    r = dicker(alles, RAND); saum = np.maximum.reduce([schieb(r, i * 3 * S) for i in range(TIEF // 3 + 1)])
    if krume is not None: saum = np.maximum(saum, dicker(krume, 5))
    male(bild, saum, DUNKEL)
    if krume is not None: l, s = licht(krume, 7); male(bild, krume, np.clip(np.array((214, 178, 250)) * np.clip(.62 + .42 * l, .6, 1.15)[..., None] + s[..., None] * 70, 0, 255))
    for a, v, seite, glanz in teile:
        male(bild, np.maximum.reduce([schieb(a, i * 2 * S) for i in range(TIEF // 2 + 1)]), seite)
    for a, v, seite, glanz in teile:
        l, s = licht(a, 9); innen = np.clip(v * np.clip(.62 + .4 * l, .55, 1.16)[..., None] + (s * glanz)[..., None] * 90, 0, 255); male(bild, a, innen)
        kante = np.clip(a - weich(schieb(a, 3 * S), 1), 0, 1) * a; male(bild, kante * .75, (255, 255, 255))
    im = Image.fromarray(np.clip(np.dstack([bild[..., :3], bild[..., 3] * 255]), 0, 255).astype(np.uint8), 'RGBA')
    v = np.asarray(im, float); v[..., :3] *= v[..., 3:] / 255; k = np.asarray(Image.fromarray(v.astype(np.uint8), 'RGBA').resize((B, H), Image.LANCZOS), float)
    k[..., :3] = np.where(k[..., 3:] > 0, k[..., :3] / np.maximum(k[..., 3:], 1) * 255, np.array(DUNKEL)); return Image.fromarray(np.clip(k, 0, 255).astype(np.uint8), 'RGBA')
def zeichen(i):
    zuf = np.random.default_rng(40 + i); z = WORT[i]
    if z == 'T':
        kl, griff, go, stein = schwert(); x = np.abs(np.arange(B * S) / S - B / 2); y = np.arange(H * S) / S
        rille = ((x < 5)[None, :] & (y < GRUND - 8)[:, None]) * .26 + ((x > 5) & (np.arange(B * S) / S > B / 2))[None, :] * .1
        return fertig([(kl, STAHL * (1 - rille[..., None]), (104, 112, 160), 1), (griff, np.full((H * S, B * S, 3), (150, 86, 60.)), (92, 48, 40), .4), (go, GOLD, SEITE_G, 1), (stein, np.full((H * S, B * S, 3), (176, 96, 240.)), (176, 96, 240), 1.6)])
    a = buchstabe(z)
    if z in 'SUB': a, kr = broesel(a, {'S': 1, 'U': .5, 'B': .3}[z], zuf); return fertig([(a, LILA, SEITE_L, .7)], kr)
    return fertig([(a, LILA, SEITE_L, .7) if i < 5 else (a, GOLD, SEITE_G, 1)])
def breite(z): return 150 if z == 'T' else FO.getlength(z) / S + DICK * 2 - 4
def setzen(F, w, h, zeilen):
    """zeilen: [(von, bis, Mitte x, Mitte y, Größe, Bogen)]. Dieselbe Rechnung wie titelSchrift in titel.h"""
    b = Image.new('RGBA', (w, h))
    for von, bis, mx, my, g, bogen in zeilen:
        L = [breite(WORT[i]) * g for i in range(von, bis)]; x = mx - sum(L) / 2; halb = sum(L) / 2
        for i, l in zip(range(von, bis), L):
            m = x + l / 2; x += l; q = (m - mx) / halb; im = F[i].resize((round(B * g), round(H * g)), Image.LANCZOS).rotate(-q * bogen * 57.3, Image.BICUBIC)
            b.alpha_composite(im, (max(0, round(m - B * g / 2)), max(0, round(my + q * q * halb * bogen * .5 - (GRUND - GR * .35) * g))))
    return b
if __name__ == '__main__':
    if sys.argv[1:2] == ['symbol']:
        F = [Image.open(FERTIG + 'titel.png').crop((i % 6 * B, i // 6 * H, i % 6 * B + B, i // 6 * H + H)) for i in range(11)]
        g = Image.open(sys.argv[2]).convert('RGBA').crop((280, 0, 1000, 720)).resize((1024, 1024), Image.LANCZOS)
        g.alpha_composite(setzen(F, 1024, 1024, [(0, 5, 512, 660, 1.12, .1), (5, 11, 512, 872, 1.12, .1)])); g.convert('RGB').resize((256, 256), Image.LANCZOS).save(HIER + '/../assets/symbol.jpg', quality=95, subsampling=0); sys.exit()
    F = [zeichen(i) for i in range(11)]; blatt = Image.new('RGBA', (B * 6, H * 2))
    for i, f in enumerate(F): blatt.paste(f, (i % 6 * B, i // 6 * H))
    blatt.save(FERTIG + 'titel.png', optimize=True); print('BREIT', [round(breite(z)) for z in WORT])
    if len(sys.argv) > 1:
        p = Image.new('RGBA', (1280, 720), (150, 190, 120, 255)); p.paste((186, 160, 214, 255), (0, 0, 640, 720))
        p.alpha_composite(setzen(F, 1280, 720, [(0, 5, 640, 130, .95, .1), (5, 11, 640, 330, 1.1, .1)])); p.alpha_composite(setzen(F, 1280, 720, [(0, 11, 640, 600, .55, .06)])); p.convert('RGB').save(sys.argv[1])
