#!/usr/bin/env python3
"""Wandelt CC0-Modelle in schnelle Spieldateien um und erzeugt eigene Texturen.
Aufruf: python3 tools/assets_backen.py <Ordner mit KayKit-Paketen> assets/fertig
Figuren (.fig): ein Netz je Figur, Animationen als fertige Knochenmatrizen. Bauteile (.teil): einfaches Dreiecksnetz.
"""
import glob, io, json, math, os, struct, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

FPS = 24
QUELLE, ZIEL = sys.argv[1], sys.argv[2]
KOMP = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
ANZ = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}

class Glb:
    def __init__(s, pfad):
        d = open(pfad, 'rb').read()
        if pfad.endswith('.gltf'): s.j = json.loads(d); s.b = open(os.path.join(os.path.dirname(pfad), s.j['buffers'][0]['uri']), 'rb').read()
        else: n = struct.unpack('<I', d[12:16])[0]; s.j = json.loads(d[20:20 + n]); s.b = d[20 + n + 8:]
        s.vater = {c: i for i, k in enumerate(s.j['nodes']) for c in k.get('children', [])}
    def acc(s, i):
        a = s.j['accessors'][i]; v = s.j['bufferViews'][a['bufferView']]; t = np.dtype(KOMP[a['componentType']]); n = ANZ[a['type']]
        o = v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride', t.itemsize * n)
        if st == t.itemsize * n: r = np.frombuffer(s.b, t, a['count'] * n, o).reshape(-1, n)
        else: r = np.stack([np.frombuffer(s.b, t, n, o + k * st) for k in range(a['count'])])
        if a.get('normalized'): r = r.astype(np.float32) / np.iinfo(t).max
        return r
    def bild(s, i=0):
        v = s.j['bufferViews'][s.j['images'][i]['bufferView']]; o = v.get('byteOffset', 0)
        return Image.open(io.BytesIO(s.b[o:o + v['byteLength']])).convert('RGB')

def trs(t, q, k):
    x, y, z, w = q; m = np.eye(4)
    m[:3, :3] = np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]) * np.array(k)
    m[:3, 3] = t; return m

def lokal(k, a=None):
    a = a or {}
    if 'matrix' in k and not a: return np.array(k['matrix']).reshape(4, 4).T
    return trs(a.get('translation', k.get('translation', [0, 0, 0])), a.get('rotation', k.get('rotation', [0, 0, 0, 1])), a.get('scale', k.get('scale', [1, 1, 1])))

def quader(cx, cy, cz, sx, sy, sz, uv):
    P, N, U = [], [], []
    for ax in range(3):
        for s in (-1, 1):
            n = np.zeros(3); n[ax] = s; u = np.roll([1, 0, 0], ax + 1).astype(float); v = np.cross(n, u)
            e = [n - u - v, n + u - v, n + u + v, n - u + v]
            for i in (0, 1, 2, 0, 2, 3): P.append(e[i] * [sx/2, sy/2, sz/2] + [cx, cy, cz]); N.append(n); U.append(uv)
    return np.array(P), np.array(N), np.array(U)

def bogen(uv_holz, uv_sehne):
    """Eigener Bogen, liegt in der Handebene, Pfeilrichtung +Y der Hand."""
    T = []
    for i in range(-6, 7):
        w = i / 6 * 1.15; r = .62
        T.append(quader(math.sin(w) * r, math.cos(w) * r - .5, 0, .13, .085 - abs(i) * .004, .085, uv_holz))
    s = math.sin(1.15) * .62; T.append(quader(0, math.cos(1.15) * .62 - .5, 0, 2 * s, .018, .018, uv_sehne))
    return [np.concatenate(x) for x in zip(*T)]

def spitze(y0, y1, r, uv):
    """Vierseitige Spitze entlang +Y."""
    P, N, U = [], [], []; e = [(r, 0), (0, r * .45), (-r, 0), (0, -r * .45)]
    for i in range(4):
        a, b = e[i], e[(i + 1) % 4]; t = [np.array([a[0], y0, a[1]]), np.array([0, y1, 0]), np.array([b[0], y0, b[1]])]; n = np.cross(t[1] - t[0], t[2] - t[0]); n = n / np.linalg.norm(n)
        for q in t: P.append(q); N.append(n); U.append(uv)
    return np.array(P), np.array(N), np.array(U)

def hammer(holz, metall, gold):
    """Eigener großer Hammer, Stiel entlang +Y der Hand."""
    return [np.concatenate(x) for x in zip(quader(0, .35, 0, .11, 1.5, .11, holz), quader(0, 1.12, 0, .5, .5, .86, metall), quader(0, 1.12, .43, .58, .58, .12, gold), quader(0, 1.12, -.43, .58, .58, .12, gold), quader(0, -.42, 0, .17, .1, .17, gold))]

def speer(holz, metall, gold):
    return [np.concatenate(x) for x in zip(quader(0, .45, 0, .085, 2.7, .085, holz), quader(0, 1.76, 0, .2, .1, .2, gold), spitze(1.8, 2.4, .17, metall), quader(0, -.9, 0, .13, .1, .13, gold))]

def gefaerbt(L, bild):
    """Farbige Körper für eine Figur: jede Farbe wird zu ihrer nächsten Stelle im Bild der Figur."""
    P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); uv = {c: farbe_uv(bild, c[:3]) for c in set(C)}
    return np.array(P, float), np.array(N, float), np.array([uv[c] for c in C])

def schnitzer(kostueme=None):
    """Tamo mit Trommel vor dem Bauch und zwei Schlägeln."""
    bb = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/Barbarian.glb')[0]).bild(); HO, FE, RO, GO = (150, 95, 60), (240, 225, 200), (190, 70, 60), (230, 180, 80)
    stock = gefaerbt([ast((0, -.12, 0), (0, .5, 0), .035, .03, HO, 6), kugel((0, .54, 0), .1, FE, 1, 8)], bb)
    c, q = math.cos(.35), math.sin(.35); kipp = lambda T: ([np.array((x[0], c * x[1] - q * x[2] + .72, q * x[1] + c * x[2] + .47)) for x in T[0]], [(x[0], c * x[1] - q * x[2], q * x[1] + c * x[2]) for x in T[1]], T[2])
    trommel = gefaerbt([kipp(t) for t in [scheibe(-.16, .3, .2, .25, RO, FE, 14), scheibe(-.18, .06, .225, .235, GO, None, 14), scheibe(.1, .06, .275, .275, GO, FE, 14)]], bb)
    lauf = ['Walking_Backwards', 'Running_Strafe_Left', 'Running_Strafe_Right', 'Jump_Idle', 'Jump_Full_Short']
    figur('Barbarian', 'schnitzer', {'Barbarian_Hat', 'Barbarian_Cape'}, ['Idle', 'Running_A', 'Dualwield_Melee_Attack_Chop', '2H_Melee_Attack_Chop', 'Spellcast_Raise', 'Rolle', 'Hit_A', 'Cheer', 'Sit_Floor_Idle'] + lauf,
          [('handslot.r', stock), ('handslot.l', stock), ('hips', trommel, True)], kostueme=kostueme)

def pfahl():
    """Tamos Trommelpfahl: Bär unten, Vogel oben, Trommelfell als Hut. Blick nach +z"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H1, H2, H3, RO, GO, BL, FE, SW = (186, 124, 76), (222, 168, 110), (112, 76, 56), (214, 88, 80), (250, 204, 84), (98, 156, 226), (252, 240, 214), (52, 40, 66)
    L = [scheibe(0, .1, .42, .36, H3, None, 12), scheibe(.08, .62, .31, .29, H1, None, 12), scheibe(.7, .07, .34, .34, RO, None, 12), scheibe(.77, .52, .29, .27, H2, None, 12), scheibe(1.29, .06, .33, .33, BL, None, 12)]
    L += [ei((s * .22, .68, .1), (.1, .1, .07), H1, 8) for s in (-1, 1)] + [ei((0, .3, .27), (.15, .11, .1), FE, 9), ei((0, .345, .355), (.055, .04, .035), SW, 7)]  # Bär
    L += augen(.12, .5, .255, .075) + mund(.25, .375, .06)
    L += [ast((0, 1.02, .24), (0, .97, .46), .085, .02, GO, 7)] + augen(.12, 1.13, .225, .085)  # Vogel mit Flügeln
    for s in (-1, 1): L += [ei((s * (.36 + .13 * k), 1.16 - .11 * k + .04 * (k == 0), -.02), (.17 - .03 * k, .07, .06), f, 8) for k, f in enumerate((BL, RO, GO))]
    L += [scheibe(1.35, .24, .3, .36, RO, FE, 16), scheibe(1.35, .05, .33, .33, GO, None, 16), scheibe(1.54, .07, .39, .39, GO, FE, 16)]
    bau('pfahl', L)

def symbole():
    """Symbole 6 x 9 zu je 128 px: Klinge Hammer Speer Feuer Eis Licht / Bombe Netz Stoß Kuppel Schild Fadenkreuz / Aufladen Herz Stiefel Stern Abwehr Flügel / Team Wirbel Kombi Heilkreis Bogen Kugel."""
    k = 512; bl = Image.new('RGBA', (768, 1280))
    def neu(): im = Image.new('RGBA', (k, k)); return im, ImageDraw.Draw(im)
    def ab(i, im):  # dunkler Rand um die ganze Form, damit das Symbol auf jedem Grund lesbar ist
        a = im.getchannel('A').filter(ImageFilter.MaxFilter(25)); r = Image.new('RGBA', (k, k), (44, 30, 62, 255)); r.putalpha(a); r.alpha_composite(im); bl.paste(r.resize((128, 128), Image.LANCZOS), (i % 6 * 128, i // 6 * 128))
    def dreh(P, w, m=(256, 256)): s, c = math.sin(w), math.cos(w); return [(m[0] + c * (x - m[0]) - s * (y - m[1]), m[1] + s * (x - m[0]) + c * (y - m[1])) for x, y in P]
    H, M, M2, G = (150, 96, 58), (214, 222, 236), (164, 176, 200), (255, 204, 84); w = math.pi / 4
    im, d = neu(); d.polygon(dreh([(226, 330), (226, 90), (256, 44), (286, 90), (286, 330)], w), M); d.polygon(dreh([(256, 330), (256, 44), (286, 90), (286, 330)], w), M2); d.polygon(dreh([(170, 326), (342, 326), (342, 362), (170, 362)], w), G); d.polygon(dreh([(236, 362), (276, 362), (276, 462), (236, 462)], w), H); ab(0, im)
    im, d = neu(); d.polygon(dreh([(236, 200), (276, 200), (276, 476), (236, 476)], w), H); d.polygon(dreh([(130, 70), (382, 70), (382, 230), (130, 230)], w), M); d.polygon(dreh([(130, 70), (176, 70), (176, 230), (130, 230)], w), G); d.polygon(dreh([(336, 70), (382, 70), (382, 230), (336, 230)], w), G); ab(1, im)
    im, d = neu(); d.polygon(dreh([(242, 150), (270, 150), (270, 500), (242, 500)], w), H); d.polygon(dreh([(256, 10), (304, 110), (256, 172), (208, 110)], w), M); d.polygon(dreh([(256, 10), (304, 110), (256, 172)], w), M2); ab(2, im)
    def flamme(f, s, u): return [(256 + s * x, u + s * y) for x, y in [(0, -200), (52, -120), (40, -70), (92, -110), (126, -10), (96, 80), (0, 118), (-96, 80), (-126, -10), (-84, -96), (-46, -60), (-50, -130)]]
    im, d = neu(); d.polygon(flamme(0, 1.45, 300), (240, 84, 50)); d.polygon(flamme(0, .95, 350), (255, 156, 52)); d.polygon(flamme(0, .5, 396), (255, 236, 130)); ab(3, im)
    im, d = neu()
    for i in range(6):
        a = i * math.pi / 3
        for P in ([(242, 256), (270, 256), (270, 56), (242, 56)], [(256, 128), (198, 74), (216, 56), (256, 94), (296, 56), (314, 74)]): d.polygon(dreh(P, a), (150, 222, 255))
    d.ellipse((216, 216, 296, 296), (236, 250, 255)); ab(4, im)
    im, d = neu()
    for q in range(8): d.polygon(dreh([(222, 116), (256, 14), (290, 116)], q * math.pi / 4), (255, 204, 84))
    d.ellipse((126, 126, 386, 386), (255, 226, 96)); d.ellipse((160, 156, 330, 326), (255, 246, 190)); ab(5, im)
    im, d = neu(); d.ellipse((96, 150, 396, 450), (74, 70, 96)); d.ellipse((150, 196, 226, 262), (170, 168, 200)); d.polygon([(300, 120), (372, 172), (340, 214), (268, 162)], (120, 116, 146)); d.line([(338, 146), (372, 96), (420, 92)], (222, 190, 130), 20); d.ellipse((396, 46, 466, 116), (255, 170, 60)); d.ellipse((414, 64, 448, 98), (255, 240, 160)); ab(6, im)
    im, d = neu(); T = (226, 196, 140)
    for q in range(5): d.line([(76 + q * 90, 60), (76 + q * 90, 436)], T, 20); d.line([(60, 76 + q * 86), (452, 76 + q * 86)], T, 20)
    for x, y in ((76, 76), (436, 76), (76, 420), (436, 420)): d.ellipse((x - 42, y - 42, x + 42, y + 42), (150, 156, 180)); d.ellipse((x - 24, y - 28, x, y - 4), (214, 220, 236))
    ab(7, im)
    def schild(d, x, s): d.polygon([(x - 110 * s, 256 - 140 * s), (x, 256 - 172 * s), (x + 110 * s, 256 - 140 * s), (x + 104 * s, 256 + 40 * s), (x, 256 + 176 * s), (x - 104 * s, 256 + 40 * s)], (206, 84, 70)); d.polygon([(x, 256 - 172 * s), (x + 110 * s, 256 - 140 * s), (x + 104 * s, 256 + 40 * s), (x, 256 + 176 * s)], (170, 62, 60)); d.polygon([(x, 256 - 70 * s), (x + 48 * s, 256), (x, 256 + 70 * s), (x - 48 * s, 256)], G)
    im, d = neu(); schild(d, 330, 1)
    for y in (150, 246, 342): d.rounded_rectangle((40, y, 176 - abs(y - 246) * .3, y + 28), 14, (255, 246, 214))
    ab(8, im)
    im, d = neu(); d.pieslice((46, 70, 466, 490), 180, 360, (120, 190, 250)); d.pieslice((86, 110, 426, 450), 180, 360, (184, 226, 255)); d.arc((130, 150, 380, 400), 195, 250, (255, 255, 255), 30); d.rounded_rectangle((30, 276, 482, 322), 22, G); d.ellipse((222, 340, 290, 408), (255, 226, 190)); d.rounded_rectangle((206, 400, 306, 476), 30, (90, 130, 220))
    ab(9, im); im, d = neu(); schild(d, 256, 1.2); ab(10, im)
    im, d = neu(); d.ellipse((66, 66, 446, 446), (240, 84, 76)); d.ellipse((116, 116, 396, 396), (255, 244, 226)); d.ellipse((176, 176, 336, 336), (240, 84, 76)); d.ellipse((222, 222, 290, 290), (255, 244, 226))
    for q in range(4): d.polygon(dreh([(238, 10), (274, 10), (274, 120), (238, 120)], q * math.pi / 2), (70, 60, 96))
    ab(11, im)
    WS, ROT, GRN, BL = (255, 250, 230), (240, 74, 92), (130, 236, 160), (130, 205, 255)
    def stern(d, x, y, r, f, i=.45, n=5): d.polygon([(x + math.sin(q * math.pi / n) * (r if q % 2 == 0 else r * i), y - math.cos(q * math.pi / n) * (r if q % 2 == 0 else r * i)) for q in range(2 * n)], f)
    def herz(d, x, y, r, f): d.ellipse((x - r, y - r * .8, x, y + r * .2), f); d.ellipse((x, y - r * .8, x + r, y + r * .2), f); d.polygon([(x - r * .93, y - r * .1), (x + r * .93, y - r * .1), (x, y + r)], f)
    def plus(d, x, y, r, f): d.rounded_rectangle((x - r, y - r * .32, x + r, y + r * .32), 8, f); d.rounded_rectangle((x - r * .32, y - r, x + r * .32, y + r), 8, f)
    def kreisel(d, x, y, r, f, b, ab_=0): 
        for q in range(3): d.arc((x - r, y - r, x + r, y + r), ab_ + q * 120, ab_ + q * 120 + 84, f, b)
    def flocke(d, x, y, s, f):
        for q in range(6): d.polygon([(x + (px - 256) * s, y + (py - 256) * s) for px, py in dreh([(238, 256), (274, 256), (274, 60), (238, 60)], q * math.pi / 3)], f)
    im, d = neu(); stern(d, 256, 256, 226, (255, 140, 60), .56, 9); stern(d, 256, 256, 160, G, .56, 9); d.polygon(dreh([(232, 356), (232, 136), (256, 96), (280, 136), (280, 356)], w), M); d.polygon(dreh([(196, 330), (316, 330), (316, 356), (196, 356)], w), H); ab(12, im)
    im, d = neu(); herz(d, 240, 236, 200, ROT); d.ellipse((108, 128, 170, 180), (255, 200, 206)); plus(d, 386, 372, 92, WS); ab(13, im)
    im, d = neu(); d.polygon([(190, 90), (330, 90), (330, 280), (440, 330), (450, 400), (190, 400)], (170, 110, 66)); d.rectangle((190, 400, 452, 436), (110, 70, 48)); d.rectangle((180, 84, 340, 130), G)
    for y, x in ((190, 60), (270, 30), (350, 60)): d.rounded_rectangle((x, y, 164, y + 26), 13, WS)
    ab(14, im)
    im, d = neu(); stern(d, 236, 262, 216, G); stern(d, 236, 262, 120, (255, 240, 170)); stern(d, 420, 100, 72, WS, .35, 4); stern(d, 430, 400, 52, WS, .35, 4); ab(15, im)
    im, d = neu(); schild(d, 220, 1.2); plus(d, 396, 380, 92, WS); ab(16, im)
    im, d = neu()
    for s in (-1, 1): d.polygon([(256 + s * x, y) for x, y in ((40, 330), (70, 190), (150, 110), (236, 90), (226, 180), (196, 200), (206, 250), (166, 270), (166, 320), (110, 330))], WS)
    herz(d, 256, 300, 104, ROT); d.ellipse((176, 40, 336, 104), G); d.ellipse((206, 58, 306, 86), (0, 0, 0, 0)); ab(17, im)
    im, d = neu()
    for x, f in ((130, (240, 92, 88)), (382, (250, 200, 70)), (256, (84, 150, 250))): z = 30 if x == 256 else 0; d.rounded_rectangle((x - 92, 236 + z, x + 92, 440 + z), 70, f); d.ellipse((x - 66, 96 + z, x + 66, 228 + z), (255, 224, 190))
    ab(18, im)
    im, d = neu(); kreisel(d, 256, 256, 216, G, 40); kreisel(d, 256, 256, 146, (255, 160, 70), 34, 40); d.polygon(dreh([(238, 330), (238, 190), (256, 160), (274, 190), (274, 330)], w), M); ab(19, im)
    im, d = neu(); stern(d, 256, 256, 150, (255, 140, 60), .56, 8); stern(d, 256, 256, 96, (255, 244, 190), .56, 8)
    d.polygon([(20, 110), (96, 34), (200, 200)], BL); d.polygon([(492, 402), (416, 478), (312, 312)], ROT); d.polygon([(20, 402), (96, 478), (200, 312)], GRN); d.polygon([(492, 110), (416, 34), (312, 200)], G); ab(20, im)
    im, d = neu(); d.ellipse((40, 40, 472, 472), BL); d.ellipse((78, 78, 434, 434), (60, 96, 160)); plus(d, 256, 256, 128, GRN); ab(21, im)
    im, d = neu(); d.line([(150, 64), (150, 448)], WS, 12); d.arc((-60, 40, 330, 472), 288, 72, H, 44); d.line([(60, 256), (420, 256)], (222, 190, 130), 24); d.polygon([(400, 196), (494, 256), (400, 316)], M); d.polygon([(40, 206), (110, 256), (40, 306)], ROT); ab(22, im)
    im, d = neu(); d.ellipse((86, 86, 426, 426), (150, 120, 240)); d.ellipse((130, 120, 340, 330), (196, 176, 255)); d.ellipse((160, 146, 244, 220), WS); stern(d, 400, 110, 90, WS, .35, 4); stern(d, 110, 400, 66, WS, .35, 4); ab(23, im)
    # Tamo: Trommel, Donner, Sog, Mut, Pfahl
    FE, RO = (252, 240, 214), (214, 88, 80)
    def trommel(d, y=0, r=1.0):
        d.polygon([(256 - 150 * r, 220 + y), (256 + 150 * r, 220 + y), (256 + 116 * r, 420 + y), (256 - 116 * r, 420 + y)], RO); d.ellipse((256 - 116 * r, 384 + y, 256 + 116 * r, 456 + y), G)
        for q in range(4): d.line([(256 + (-140 + q * 70) * r, 240 + y), (256 + (-90 + q * 60) * r, 410 + y)], FE, 10)
        d.ellipse((256 - 164 * r, 166 + y, 256 + 164 * r, 274 + y), G); d.ellipse((256 - 140 * r, 176 + y, 256 + 140 * r, 256 + y), FE)
    im, d = neu(); trommel(d)
    for s in (-1, 1): d.line([(256 + s * 200, 60), (256 + s * 60, 190)], H, 26); d.ellipse((256 + s * 60 - 34, 160, 256 + s * 60 + 34, 228), WS)
    ab(24, im)
    im, d = neu(); trommel(d, 40, .9); d.polygon([(292, 20), (170, 190), (246, 190), (206, 330), (356, 146), (272, 146), (336, 20)], (255, 226, 80)); ab(25, im)
    im, d = neu(); kreisel(d, 256, 256, 216, (120, 200, 255), 40); kreisel(d, 256, 256, 140, (190, 230, 255), 34, 40)
    for q in range(3): d.polygon(dreh([(256, 150), (216, 84), (296, 84)], q * 2 * math.pi / 3 + .3), WS)
    d.ellipse((206, 206, 306, 306), RO); d.ellipse((222, 222, 290, 290), FE); ab(26, im)
    im, d = neu(); stern(d, 256, 256, 230, (255, 150, 60), .74, 12)  # zwei Pfeile nach oben
    for y, f in ((90, (255, 240, 170)), (220, WS)): d.polygon([(256, y), (376, y + 120), (376, y + 190), (256, y + 74), (136, y + 190), (136, y + 120)], f)
    ab(27, im)
    im, d = neu(); d.rounded_rectangle((176, 120, 336, 470), 20, (186, 124, 76)); d.rectangle((160, 270, 352, 300), RO); d.polygon([(176, 170), (60, 130), (90, 200), (176, 240)], BL); d.polygon([(336, 170), (452, 130), (422, 200), (336, 240)], BL)
    d.ellipse((150, 50, 362, 134), G); d.ellipse((172, 58, 340, 118), FE)
    for y in (196, 350):
        for s in (-1, 1): d.ellipse((256 + s * 38 - 22, y - 22, 256 + s * 38 + 22, y + 22), WS); d.ellipse((256 + s * 38 - 10, y - 10, 256 + s * 38 + 10, y + 12), (52, 40, 66))
    d.polygon([(236, 226), (276, 226), (256, 262)], G); d.arc((216, 366, 296, 420), 20, 160, (92, 40, 58), 10); ab(28, im)
    im, d = neu()  # Riesenstiefel, der aufstampft
    for x, f in ((-1, WS), (1, WS)):
        for q in range(3): d.polygon(dreh([(246, 470), (266, 470), (256, 330)], x * (1.0 + q * .27), (256, 430)), f)
    d.polygon([(150, 40), (300, 40), (304, 250), (420, 290), (440, 370), (150, 370)], (96, 176, 104)); d.polygon([(150, 40), (196, 40), (196, 370), (150, 370)], (70, 140, 88))
    d.rounded_rectangle((132, 24, 318, 92), 24, G); d.rounded_rectangle((136, 360, 456, 408), 18, H); ab(29, im)
    im, d = neu(); d.ellipse((46, 46, 466, 466), (90, 130, 220)); d.ellipse((92, 92, 420, 420), (226, 240, 255))  # Uhr: Zeitlupe
    for q in range(12): x, y = 256 + 138 * math.sin(q * math.pi / 6), 256 - 138 * math.cos(q * math.pi / 6); z = 15 if q % 3 == 0 else 8; d.ellipse((x - z, y - z, x + z, y + z), (90, 130, 220))
    d.polygon(dreh([(242, 262), (270, 262), (264, 134), (248, 134)], .0), (52, 40, 66)); d.polygon(dreh([(240, 262), (272, 262), (264, 170), (248, 170)], 2.1), (240, 92, 88)); d.ellipse((232, 232, 280, 280), G); ab(30, im)
    # Rucksack ab 31: Herztrank, Heilwolke, Nebelkugel, Stinkbombe, Helfertier, Schutztrank
    def flasche(d, f, h):
        d.rounded_rectangle((210, 40, 302, 110), 16, H); d.rounded_rectangle((196, 96, 316, 136), 14, G); d.polygon([(222, 130), (290, 130), (290, 220), (222, 220)], (226, 240, 255))
        d.ellipse((86, 170, 426, 490), (226, 240, 255)); d.ellipse((112, 196, 400, 466), f); d.pieslice((112, 196, 400, 466), 200, 340, h); d.ellipse((150, 236, 206, 306), (255, 255, 255))
    def wolke(d, f, h, y=0):
        for x0, y0, r in ((130, 300, 100), (256, 220, 136), (386, 300, 104), (210, 340, 100), (316, 346, 100)): d.ellipse((x0 - r, y0 - r + y, x0 + r, y0 + r + y), f)
        for x0, y0, r in ((240, 196, 96), (120, 278, 58), (384, 272, 62)): d.ellipse((x0 - r, y0 - r + y, x0 + r, y0 + r + y), h)
    im, d = neu(); flasche(d, (236, 60, 90), (255, 110, 130)); herz(d, 256, 330, 84, WS); ab(31, im)
    im, d = neu(); wolke(d, (255, 160, 190), (255, 204, 220)); herz(d, 256, 270, 110, ROT); d.ellipse((186, 206, 222, 240), (255, 200, 206)); ab(32, im)
    im, d = neu(); wolke(d, (126, 142, 186), (178, 192, 226))
    for s in (-1, 1): d.ellipse((256 + s * 70 - 40, 236, 256 + s * 70 + 40, 330), WS); d.ellipse((256 + s * 70 - 12, 268, 256 + s * 70 + 28, 318), (52, 40, 66))
    ab(33, im)
    im, d = neu(); wolke(d, (120, 186, 70), (170, 222, 100), 40)
    for x in (156, 256, 356): d.line([(x + 18 * math.sin(q * .55), 40 + q * 11) for q in range(13)], (120, 186, 70), 22, joint='curve')
    for s in (-1, 1): d.line([(256 + s * 96, 262), (256 + s * 40, 292), (256 + s * 96, 322)], (52, 76, 40), 20, joint='curve')
    d.arc((206, 340, 306, 420), 190, 350, (52, 76, 40), 18); ab(34, im)
    im, d = neu(); d.pieslice((56, 90, 456, 640), 180, 360, G); d.rounded_rectangle((56, 340, 456, 440), 46, G); d.pieslice((96, 120, 330, 500), 190, 280, (255, 236, 150))
    for s in (-1, 1): d.ellipse((256 + s * 76 - 38, 226, 256 + s * 76 + 38, 324), WS); d.ellipse((256 + s * 70 - 22, 246, 256 + s * 70 + 22, 312), (52, 40, 66)); d.ellipse((256 + s * 142 - 30, 324, 256 + s * 142 + 30, 360), (255, 150, 110))
    d.arc((206, 306, 306, 384), 10, 170, (92, 40, 58), 14); ab(35, im)
    im, d = neu(); flasche(d, (255, 190, 50), (255, 222, 110))
    d.polygon([(186, 262), (256, 242), (326, 262), (320, 350), (256, 424), (192, 350)], (84, 150, 250)); d.polygon([(256, 242), (326, 262), (320, 350), (256, 424)], (60, 116, 214)); stern(d, 256, 326, 48, WS); ab(36, im)
    # 37 Knochenarm, 38 Klapperhaufen, 39 Kopf-Kegeln
    KN, KS, TU, TD, DU = (255, 246, 226), (222, 200, 176), (72, 206, 204), (34, 140, 160), (52, 40, 66)
    def knochen(d, a, b, r):
        d.line([a, b], KN, int(r * 1.15)); l = math.hypot(b[0] - a[0], b[1] - a[1]); x, y = (b[0] - a[0]) / l, (b[1] - a[1]) / l
        for (px, py), v in ((a, -1), (b, 1)):
            for q in (-1, 1): cx, cy = px - y * q * r * .72 + x * v * r * .2, py + x * q * r * .72 + y * v * r * .2; d.ellipse((cx - r * .8, cy - r * .8, cx + r * .8, cy + r * .8), KN)
    def schaedel(d, x, y, g, mut=True):
        d.ellipse((x - g, y - g, x + g, y + g * .8), KN); d.rounded_rectangle((x - g * .55, y + g * .35, x + g * .55, y + g * 1.05), int(g * .2), KN)
        for q in (-1, 1): d.ellipse((x + q * g * .42 - g * .27, y - g * .12, x + q * g * .42 + g * .27, y + g * .46), DU); d.ellipse((x + q * g * .42 - g * .14, y - g * .04, x + q * g * .42 + g * .02, y + g * .14), WS)
        for q in (-1, 0, 1): d.line([(x + q * g * .25, y + g * .72), (x + q * g * .25, y + g * 1.02)], KS, int(g * .09))
        if mut: d.pieslice((x - g * 1.04, y - g * 1.12, x + g * 1.04, y + g * .7), 180, 360, TU); d.rounded_rectangle((x - g * 1.12, y - g * .34, x + g * 1.12, y - g * .04), int(g * .14), WS); d.ellipse((x - g * .26, y - g * 1.42, x + g * .26, y - g * .9), WS)
    im, d = neu(); knochen(d, (180, 332), (332, 180), 54); d.arc((40, 40, 472, 472), 85, 175, TU, 36); d.arc((40, 40, 472, 472), 265, 355, TU, 36); d.polygon([(4, 290), (116, 290), (60, 200)], TU); d.polygon([(508, 222), (396, 222), (452, 312)], TU); ab(37, im)
    im, d = neu(); knochen(d, (80, 420), (300, 350), 40); knochen(d, (220, 356), (436, 420), 40); knochen(d, (120, 440), (400, 446), 36); schaedel(d, 256, 226, 128); ab(38, im)
    im, d = neu(); [d.rounded_rectangle((12, y, 12 + b, y + 28), 14, TU) for y, b in ((170, 90), (256, 60), (342, 100))]; schaedel(d, 300, 258, 160); ab(39, im)
    # Was Helden lernen: 40 Größer, 41 Dreierpack, 42 Weiter, 43 Echo, 44 Geschenkt, 45 Seifenschild, 46 Dornen, 47 Goldherz
    def pfeil(d, x, y, r, a, f): d.polygon(dreh([(x, y - r), (x + r * .8, y + r * .1), (x + r * .3, y + r * .1), (x + r * .3, y + r), (x - r * .3, y + r), (x - r * .3, y + r * .1), (x - r * .8, y + r * .1)], a, (x, y)), f)
    im, d = neu(); d.ellipse((150, 230, 362, 442), (255, 150, 60)); d.ellipse((190, 270, 322, 402), (255, 226, 96)); pfeil(d, 256, 124, 92, 0, WS); pfeil(d, 92, 330, 76, -1.35, WS); pfeil(d, 420, 330, 76, 1.35, WS); ab(40, im)
    im, d = neu()
    for x, y, r in ((130, 330, 100), (382, 330, 100), (256, 160, 118)): stern(d, x, y, r * 1.12, G); stern(d, x, y, r * .6, (255, 244, 190))
    ab(41, im)
    im, d = neu(); d.ellipse((176, 176, 336, 336), (150, 120, 240)); d.ellipse((206, 206, 280, 280), (214, 200, 255))
    for q in range(4): pfeil(d, *dreh([(256, 92)], q * math.pi / 2)[0], 70, q * math.pi / 2, G)
    ab(42, im)
    im, d = neu(); stern(d, 336, 196, 156, (120, 110, 190)); stern(d, 270, 246, 176, (180, 168, 236)); stern(d, 194, 304, 196, G); stern(d, 194, 304, 108, (255, 244, 190)); ab(43, im)
    im, d = neu(); d.rounded_rectangle((90, 220, 422, 456), 22, (84, 150, 250)); d.rounded_rectangle((66, 160, 446, 244), 20, (130, 190, 255)); d.rectangle((222, 160, 290, 456), G)
    for q in (-1, 1): d.ellipse((256 + q * 74 - 66, 60, 256 + q * 74 + 66, 164), G); d.ellipse((256 + q * 76 - 30, 88, 256 + q * 76 + 30, 138), (190, 130, 40))
    d.ellipse((222, 108, 290, 176), (255, 236, 150)); ab(44, im)
    im, d = neu(); d.ellipse((46, 46, 466, 466), (120, 206, 255)); d.ellipse((84, 84, 428, 428), (190, 236, 255)); schild(d, 256, .86); d.arc((74, 74, 438, 438), 190, 250, WS, 34); d.ellipse((330, 104, 384, 158), WS); ab(45, im)
    im, d = neu(); stern(d, 256, 256, 236, (110, 190, 90), .66, 10); schild(d, 256, .9); ab(46, im)
    im, d = neu(); herz(d, 256, 236, 216, G); d.ellipse((112, 116, 190, 182), (255, 246, 190)); stern(d, 256, 236, 100, WS); ab(47, im)
    # Goldene Rüstung: 48 Schuhe, 49 Handschuhe, 50 Rüstung, 51 Helm, 52 Waffe
    G1, G2, G3 = (255, 206, 70), (255, 236, 150), (214, 146, 34)
    im, d = neu(); d.polygon([(170, 70), (330, 70), (338, 300), (440, 330), (470, 400), (464, 430), (160, 430)], G1); d.pieslice((330, 296, 478, 470), 180, 360, G1); d.rounded_rectangle((146, 404, 486, 452), 20, G3); d.rounded_rectangle((148, 58, 352, 122), 24, G2); d.polygon([(196, 140), (240, 140), (244, 400), (196, 400)], G2)
    for q in range(3): d.polygon([(166, 200 + q * 58), (28 + q * 26, 150 + q * 62), (60 + q * 26, 214 + q * 58), (166, 262 + q * 50)], WS)
    ab(48, im)
    im, d = neu(); d.rounded_rectangle((150, 196, 392, 372), 60, G1); [d.rounded_rectangle((150 + q * 61, 84 - (20 if q in (1, 2) else 0), 206 + q * 61, 280), 27, G1) for q in range(4)]; d.line([(400, 330), (440, 240)], G1, 58); d.ellipse((411, 206, 469, 264), G1); d.rounded_rectangle((138, 352, 404, 452), 26, G3); d.rounded_rectangle((138, 352, 404, 392), 18, G2); [d.rounded_rectangle((164 + q * 61, 96 - (20 if q in (1, 2) else 0), 180 + q * 61, 200), 8, G2) for q in range(4)]; stern(d, 270, 286, 50, WS); ab(49, im)
    im, d = neu(); d.polygon([(120, 90), (196, 66), (256, 120), (316, 66), (392, 90), (452, 200), (384, 236), (376, 430), (256, 464), (136, 430), (128, 236), (60, 200)], G1); d.polygon([(256, 120), (316, 66), (392, 90), (452, 200), (384, 236), (376, 430), (256, 464)], G3); d.polygon([(120, 90), (170, 74), (150, 226), (128, 236), (60, 200)], G2); d.line([(136, 372), (256, 402), (376, 372)], G2, 22); stern(d, 256, 262, 84, WS); ab(50, im)
    im, d = neu(); d.pieslice((86, 70, 426, 500), 180, 360, G1); d.rectangle((86, 280, 426, 400), G1); d.pieslice((256 - 170, 70, 256 + 60, 500), 180, 262, G2); d.rounded_rectangle((60, 268, 452, 320), 22, G3); d.rounded_rectangle((226, 268, 286, 430), 20, G3); [d.rounded_rectangle((256 + s * 90 - 46, 330, 256 + s * 90 + 46, 372), 18, (52, 40, 66)) for s in (-1, 1)]; d.ellipse((216, 24, 296, 116), (236, 60, 90)); ab(51, im)
    im, d = neu(); d.polygon(dreh([(214, 330), (214, 90), (256, 30), (298, 90), (298, 330)], w), G2); d.polygon(dreh([(256, 330), (256, 30), (298, 90), (298, 330)], w), G1); d.polygon(dreh([(154, 326), (358, 326), (358, 366), (154, 366)], w), G3); d.polygon(dreh([(232, 366), (280, 366), (280, 452), (232, 452)], w), H); d.ellipse([*(lambda c: (c[0] - 34, c[1] - 34, c[0] + 34, c[1] + 34))(dreh([(256, 468)], w)[0])], G1)
    for x, y in ((90, 130), (400, 400), (150, 60)): stern(d, x, y, 40, WS, .35, 4)
    ab(52, im)
    # Der Lohn: 53 Walpfeife, 54 Wolkenflügel, 55 Denkmal
    im, d = neu(); d.polygon([(360, 214), (470, 120), (500, 160), (440, 236), (496, 306), (452, 338), (352, 290)], (84, 130, 214)); d.ellipse((40, 130, 400, 400), (120, 170, 240)); d.pieslice((40, 130, 400, 400), 20, 160, WS); d.ellipse((112, 210, 156, 262), TU); d.ellipse((124, 216, 142, 236), WS)
    d.rounded_rectangle((196, 84, 268, 176), 20, G); d.ellipse((214, 96, 250, 122), (150, 96, 30)); d.arc((60, 200, 220, 340), 40, 120, TU, 12); [d.arc((232 - q, 60 - q, 232 + q, 60 + q), 215, 325, WS, 14) for q in (34, 62)]; ab(53, im)
    im, d = neu()
    for x in (-1, 1):
        for q, (l, y, g) in enumerate(((196, 150, 62), (206, 226, 58), (176, 298, 52), (128, 356, 44))): d.rounded_rectangle((min(256 + x * 26, 256 + x * (26 + l)), y - g, max(256 + x * 26, 256 + x * (26 + l)), y + g), g, WS if q % 2 == 0 else (206, 226, 255))
    d.ellipse((206, 196, 306, 296), G); stern(d, 256, 246, 40, WS); ab(54, im)
    im, d = neu(); d.rounded_rectangle((70, 400, 442, 476), 16, (150, 156, 184)); d.rounded_rectangle((116, 336, 396, 410), 14, (190, 196, 220)); d.ellipse((186, 60, 326, 200), G); d.polygon([(166, 336), (190, 196), (322, 196), (346, 336)], G); d.polygon([(256, 196), (322, 196), (346, 336), (256, 336)], (214, 146, 34)); d.rounded_rectangle((320, 90, 356, 250), 16, G); d.rounded_rectangle((156, 90, 192, 250), 16, G); stern(d, 338, 70, 44, WS); ab(55, im)
    bl.save(f'{ZIEL}/symbole.png')

def netz(g):
    """Alle Netze einer Datei als ein Dreiecksnetz."""
    P, N, U = [], [], []
    def geh(x, m):
        k = g.j['nodes'][x]; m = m @ lokal(k)
        if 'mesh' in k:
            for q in g.j['meshes'][k['mesh']]['primitives']:
                a = q['attributes']; i = g.acc(q['indices']).reshape(-1).astype(int)
                P.append((g.acc(a['POSITION']).astype(float) @ m[:3, :3].T + m[:3, 3])[i]); N.append((g.acc(a['NORMAL']).astype(float) @ np.linalg.inv(m[:3, :3]))[i]); U.append(g.acc(a['TEXCOORD_0'])[i])
        for c in k.get('children', []): geh(c, m)
    for x in g.j['scenes'][0]['nodes']: geh(x, np.eye(4))
    return np.concatenate(P), np.concatenate(N), np.concatenate(U)

def skelettwaffe(name): return netz(Glb(glob.glob(f'{QUELLE}/KayKit-Character-Pack-Skel*/addons/*/Assets/gltf/{name}.gltf')[0]))

def purzelbaum(g, ordn, gel, ibm, nutzt, P, B, W):
    """Eigene Rolle: einrollen, einmal vorwärts überschlagen, aufstehen. Ein Bild je Spieltakt, der tiefste Punkt liegt auf dem Boden."""
    j = g.j; name = lambda x: j['nodes'][x].get('name', ''); a = next(a for a in j['animations'] if a['name'] == 'Idle'); w = {}
    for c in a['channels']: w.setdefault(c['target']['node'], {})[c['target']['path']] = g.acc(a['samplers'][c['sampler']]['output']).astype(float)[0]
    def rx(gr): c, s = math.cos(math.radians(gr)), math.sin(math.radians(gr)); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
    beuge = {'spine': 32, 'chest': 30, 'head': 28, 'upperleg.l': -118, 'upperleg.r': -118, 'lowerleg.l': 128, 'lowerleg.r': 128, 'foot.l': 20, 'foot.r': 20, 'upperarm.l': -62, 'upperarm.r': -62, 'lowerarm.l': -55, 'lowerarm.r': -55}
    N = 19; M = np.zeros((N, len(nutzt), 3, 4), np.float32); weich = lambda t: (lambda t: t * t * (3 - 2 * t))(min(max(t, 0), 1))
    for f in range(N):
        ein = weich(f / 4) * weich((18 - f) / 4); dreh = 360 * (.25 * f / 18 + .75 * weich((f - 1) / 16)); G = {}
        for x in ordn:
            L = lokal(j['nodes'][x], w.get(x)); G[x] = G[g.vater[x]] @ L if x in g.vater else L
            if name(x) in beuge: G[x] = G[x].copy(); G[x][:3, :3] = rx(beuge[name(x)] * ein) @ G[x][:3, :3]
        for bi, gi in enumerate(nutzt): M[f, bi] = (G[gel[gi]] @ ibm[gi])[:3]
        p1 = np.c_[P, np.ones(len(P))]; haut = lambda: sum(W[:, k:k + 1] * np.einsum('nij,nj->ni', M[f][B[:, k]], p1) for k in range(4))
        v = haut(); m = (v.min(0) + v.max(0)) / 2; m[0] = 0; R = rx(dreh); T = np.eye(4); T[:3, :3] = R; T[:3, 3] = m - R @ m
        for bi in range(len(nutzt)): M[f, bi] = (T @ np.vstack([M[f, bi], [0, 0, 0, 1]]))[:3]
        v = haut(); M[f, :, 1, 3] -= v[:, 1].min() - .12 * math.sin(math.pi * f / 18); M[f, :, 2, 3] -= (v[:, 2].min() + v[:, 2].max()) / 2 * ein
    return M

def figur(quell, ziel, teile, anims, extra=None, klinge=None, kostueme=None, ohne=(), punkte=(), ohnekleid=()):
    """klinge: Name des Waffenknotens oder 'extra'. Lage von Klingenanfang und -spitze kommt für die Schwertspur in die Datei."""
    g = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/{quell}.glb')[0]); j = g.j
    skin = j['skins'][0]; gel = skin['joints']; ibm = g.acc(skin['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float)
    P, N, U, B, W, I = [], [], [], [], [], []; basis = 0
    def dazu(p, n, u, b, w, idx):
        nonlocal basis
        P.append(p); N.append(n); U.append(u); B.append(b); W.append(w); I.append(idx + basis); basis += len(p)
    spur = (-1, np.zeros(3), np.zeros(3))
    def messe(gi, p):
        h = np.linalg.inv(ibm[gi])[:3, 3]; t = p[np.linalg.norm(p - h, axis=1).argmax()]; return gi, h + (t - h) * .35, t
    for ni, k in enumerate(j['nodes']):
        if 'mesh' not in k or k['name'] in ohne: continue
        if 'skin' not in k and k['name'] not in teile: continue
        for q in j['meshes'][k['mesh']]['primitives']:
            a = q['attributes']; p = g.acc(a['POSITION']).astype(float); n = g.acc(a['NORMAL']).astype(float); u = g.acc(a['TEXCOORD_0']).astype(float); idx = g.acc(q['indices']).reshape(-1).astype(int)
            if 'skin' in k: b = g.acc(a['JOINTS_0']).astype(int); w = g.acc(a['WEIGHTS_0']).astype(float)
            else:
                m = np.eye(4); x = ni
                while x not in gel: m = lokal(j['nodes'][x]) @ m; x = g.vater[x]
                gi = gel.index(x); m = np.linalg.inv(ibm[gi]) @ m
                p = p @ m[:3, :3].T + m[:3, 3]; n = n @ np.linalg.inv(m[:3, :3]); n /= np.linalg.norm(n, axis=1, keepdims=True)
                b = np.zeros((len(p), 4), int); b[:, 0] = gi; w = np.zeros((len(p), 4)); w[:, 0] = 1
            if klinge == k['name']: spur = messe(gi, p)
            dazu(p, n, u, b, w, idx)
    for name, (p, n, u), *fest in extra if isinstance(extra, list) else [extra] if extra else []:  # fest: schon in Modellmaßen
        gi = [j['nodes'][x]['name'] for x in gel].index(name); m = np.linalg.inv(ibm[gi]) if not fest else np.eye(4)
        p = p @ m[:3, :3].T + m[:3, 3]; n = n @ np.linalg.inv(m[:3, :3]); b = np.zeros((len(p), 4), int); b[:, 0] = gi; w = np.zeros((len(p), 4)); w[:, 0] = 1
        if klinge == 'extra': spur = messe(gi, p)
        dazu(p, n, u, b, w, np.arange(len(p)))
    grund = basis; grenzen = [sum(map(len, I))]  # Grundfigur, dann je Kostüm die eigenen Teile, schon in Modellmaßen
    for L in kostueme or []:
        for name, p, n, u in L:
            gi = [j['nodes'][x]['name'] for x in gel].index(name); b = np.zeros((len(p), 4), int); b[:, 0] = gi; w = np.zeros((len(p), 4)); w[:, 0] = 1; dazu(p, n, u, b, w, np.arange(len(p)))
        grenzen.append(sum(map(len, I)))
    grenzen += [grenzen[-1]] * (5 - len(grenzen)); viele = len(grenzen) > 5  # FIG4: mehr als vier Kostüme, die Zahl steht davor
    for name, p, n, u in ohnekleid:  # ganz hinten: nur zu sehen, wenn die Figur kein Kostüm trägt
        gi = [j['nodes'][x]['name'] for x in gel].index(name); b = np.zeros((len(p), 4), int); b[:, 0] = gi; w = np.zeros((len(p), 4)); w[:, 0] = 1; dazu(p, n, u, b, w, np.arange(len(p)))
    P, N, U, B, W, I = map(np.concatenate, (P, N, U, B, W, I))
    namen = [j['nodes'][x]['name'] for x in gel]
    nutzt = sorted(set(B[W > 0.001].tolist()) | {namen.index(q[0]) for q in punkte}); um = np.zeros(len(gel), int); um[nutzt] = range(len(nutzt)); B = np.where(W > 0.001, um[B], 0)
    ordn = []; besucht = set()
    def rein(x):
        if x in besucht: return
        if x in g.vater: rein(g.vater[x])
        besucht.add(x); ordn.append(x)
    for x in range(len(j['nodes'])): rein(x)
    alle = {a['name']: a for a in j['animations']}; A = []
    for name in anims:
        if name == 'Rolle': A.append((name, purzelbaum(g, ordn, gel, ibm, nutzt, P[:grund], B[:grund], (W / W.sum(1, keepdims=True))[:grund]))); continue
        a = alle[name]; K = []; ende = 0
        for c in a['channels']:
            s = a['samplers'][c['sampler']]; t = g.acc(s['input']).reshape(-1); v = g.acc(s['output']).astype(float); ende = max(ende, t[-1])
            K.append((c['target']['node'], c['target']['path'], t, v, s.get('interpolation', 'LINEAR')))
        fr = max(2, int(round(ende * FPS)) + 1); M = np.zeros((fr, len(nutzt), 3, 4), np.float32)
        for f in range(fr):
            z = min(f / FPS, ende); w = {}
            for kn, pf, t, v, art in K:
                i = min(max(int(np.searchsorted(t, z, 'right')) - 1, 0), len(t) - 1); i2 = min(i + 1, len(t) - 1)
                r = 0 if i2 == i or art == 'STEP' else (z - t[i]) / (t[i2] - t[i]); v1, v2 = v[i], v[i2]
                if pf == 'rotation' and v1 @ v2 < 0: v2 = -v2
                e = v1 * (1 - r) + v2 * r
                if pf == 'rotation': e = e / np.linalg.norm(e)
                w.setdefault(kn, {})[pf] = e
            G = {}
            for x in ordn: L = lokal(j['nodes'][x], w.get(x)); G[x] = G[g.vater[x]] @ L if x in g.vater else L
            for bi, gi in enumerate(nutzt): M[f, bi] = (G[gel[gi]] @ ibm[gi])[:3]
        A.append((name, M))
    if viele:  # gleiche Ecken nur einmal: Bei zehn Kostümen wären es sonst mehr als 65536
        _, erst, um2 = np.unique(np.round(np.hstack([P, N, U, B, W]), 5), axis=0, return_index=True, return_inverse=True); P, N, U, B, W, I = P[erst], N[erst], U[erst], B[erst], W[erst], um2.reshape(-1)[I]
    with open(f'{ZIEL}/{ziel}.fig', 'wb') as f:
        f.write((b'FIG4' if viele else b'FIG3') + struct.pack('<4Ii6f', len(P), len(I), len(nutzt), len(A), um[spur[0]] if spur[0] >= 0 else -1, *spur[1], *spur[2]) + (struct.pack('<I', len(grenzen)) if viele else b'') + struct.pack(f'<{len(grenzen)}I', *grenzen))
        v = np.zeros(len(P), [('p', '<f4', 3), ('n', '<f4', 3), ('u', '<f4', 2), ('b', 'u1', 4), ('w', 'u1', 4)])
        w = np.round(W / W.sum(1, keepdims=True) * 255).astype(int); w[:, 0] += 255 - w.sum(1)
        v['p'], v['n'], v['u'], v['b'], v['w'] = P, N, U, B, w; f.write(v.tobytes()); f.write(I.astype('<u2').tobytes()); f.write(b'\0' * (-f.tell() % 4))
        for name, M in A: f.write(name.encode()[:31].ljust(32, b'\0') + struct.pack('<I', len(M))); f.write(M.astype('<f4').tobytes())
        if punkte:  # hier hält die Ansicht Kopf und Schild fest: Knochen, Ort und Richtung in Modellmaßen
            f.write(b'PKT1' + struct.pack('<I', len(punkte)))
            for name, r in punkte:
                gi = namen.index(name); m = np.linalg.inv(ibm[gi]); f.write(struct.pack('<i6f', um[gi], *m[:3, 3], *(np.array(r, float) if name == 'head' else m[:3, :3] @ np.array(r, float))))
    t = g.bild().resize((256, 256), Image.LANCZOS) if g.bild().width > 256 else g.bild(); t.save(f'{ZIEL}/{ziel}.png')
    assert len(P) < 65536
    print(f'{ziel:10} {len(I)//3:5} Dreiecke {len(nutzt)} Knochen {len(A)} Animationen {os.path.getsize(f"{ZIEL}/{ziel}.fig")//1024} KB')

def farbe_uv(bild, rgb):
    a = np.asarray(bild.resize((64, 64))).astype(float); d = ((a - rgb) ** 2).sum(2); y, x = np.unravel_index(d.argmin(), d.shape); return ((x + .5) / 64, (y + .5) / 64)

def teil_schreiben(name, P, N, U, C):
    v = np.zeros(len(P), [('p', '<f4', 3), ('n', '<f4', 3), ('u', '<f4', 2), ('c', 'u1', 4)]); v['p'], v['n'], v['u'], v['c'] = P, N, U, C
    open(f'{ZIEL}/{name}.teil', 'wb').write(b'TEI1' + struct.pack('<I', len(P)) + v.tobytes())

def bauteil(name):
    pf = [p for p in glob.glob(f'{QUELLE}/KayKit-Dungeon*/addons/*/Assets/gltf/*') if os.path.basename(p) in (name + '.gltf.glb', name + '.glb')][0]
    g = Glb(pf); P, N, U = netz(g); teil_schreiben(name, P, N, U, np.full((len(P), 4), 255)); return g

def truhe(name):
    """Unterteil und Deckel getrennt, der Deckel dreht sich um sein Scharnier im Nullpunkt."""
    g = Glb(glob.glob(f'{QUELLE}/KayKit-Dungeon*/addons/*/Assets/gltf/{name}.glb')[0]); knoten = g.j['scenes'][0]['nodes']
    for k, w in enumerate(g.j['nodes']):
        if 'mesh' not in w: continue
        q = g.j['meshes'][w['mesh']]['primitives'][0]; a = q['attributes']; i = g.acc(q['indices']).reshape(-1).astype(int); P, N, U = (g.acc(a[x]).astype(float)[i] for x in ('POSITION', 'NORMAL', 'TEXCOORD_0'))
        teil_schreiben(name + ('_deckel' if w['name'].endswith('lid') else ''), P, N, U, np.full((len(P), 4), 255))

SCHATTIERT = True  # Kugeln oben heller. Bei Kostümen aus: Dort kommt die Farbe aus dem Bild, innerhalb eines Dreiecks darf sie nicht wechseln
def kugel(c, r, farbe, flach=1.0, n=10):
    P, N, C = [], [], []
    def pt(i, k): a = math.pi * i / (n // 2 + 1); b = 2 * math.pi * k / n; return np.array([math.sin(a) * math.cos(b), math.cos(a), math.sin(a) * math.sin(b)])
    for i in range(n // 2 + 1):
        for k in range(n):
            e = [pt(i, k), pt(i, k + 1), pt(i + 1, k + 1), pt(i + 1, k)]
            for t in ((0, 1, 2), (0, 2, 3)):
                for q in t: P.append(np.array(c) + e[q] * [r, r * flach, r]); N.append(e[q]); C.append(tuple(int(min(255, f * (.86 + .2 * e[q][1] if SCHATTIERT else 1))) for f in farbe) + (255,))
    return P, N, C

def stamm(h, r1, r2, farbe, n=8):
    P, N, C = [], [], []
    for k in range(n):
        a, b = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n; f = lambda w, r, y: np.array([math.cos(w) * r, y, math.sin(w) * r]); e = [f(a, r1, 0), f(a, r2, h), f(b, r2, h), f(b, r1, 0)]
        for t in ((0, 1, 2), (0, 2, 3)):
            for q in t: w = a if q < 2 else b; P.append(e[q]); N.append([math.cos(w), 0, math.sin(w)]); C.append(farbe + (255,))
    return P, N, C

def natur():
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    bau('baum', [stamm(1.5, .34, .22, (134, 92, 62)), kugel((0, 2.3, 0), 1.25, (92, 170, 84)), kugel((.75, 1.9, .3), .8, (104, 184, 90)), kugel((-.7, 1.95, .35), .85, (84, 158, 80)), kugel((.1, 3.1, -.1), .8, (120, 196, 98))])
    bau('busch', [kugel((0, .35, 0), .62, (96, 172, 86), .8), kugel((.5, .28, .12), .42, (112, 190, 94), .8), kugel((-.45, .26, .1), .45, (86, 160, 82), .8)])
    bau('stein', [kugel((0, .22, 0), .55, (158, 160, 172), .7, 7), kugel((.45, .14, .2), .3, (172, 174, 184), .7, 6)])
    bau('blumen', [x for q in range(5) for x in (kugel((math.cos(q * 2.4) * .16 * q, .13, math.sin(q * 2.4) * .16 * q), .09, [(255, 236, 130), (255, 170, 190), (240, 240, 255)][q % 3], .7, 6),)])

def staub():
    """Animierte Staubwolke: 8 Bilder, runde Ballen quellen auf, lösen sich von innen auf. Grau, Farbe kommt im Spiel."""
    z, s = 192, 2; blatt = Image.new('RGBA', (z * 4, z * 2)); r = np.random.default_rng(11); n = 11
    w = np.arange(n) / n * 2 * math.pi + r.random(n) * .5; gr = .75 + r.random(n) * .5; y, x = (np.mgrid[0:z * s, 0:z * s] / (z * s) - .5) * 2
    for b in range(8):
        t = (b + .5) / 8; auf = 1 - (1 - t) ** 2.6; hell = np.zeros_like(x); al = np.zeros_like(x); tiefe = np.full_like(x, -9)
        for i in range(-1, n):
            if i < 0: cx = cy = 0; ra = .42 * min(1, t * 3.2 + .35)
            else: cx, cy = math.cos(w[i]) * auf * .56, math.sin(w[i]) * auf * .5 - auf * .08; ra = gr[i] * .27 * (.75 + .45 * auf)
            loch = max(0, (t - .42) / .58) ** 1.25; q = ((x - cx) ** 2 + (y - cy) ** 2) / ra ** 2; h = np.sqrt(np.clip(1 - q, 0, 1)) * ra
            lx, ly = (cx, cy + .25 * ra) if i >= 0 else (0, 0); innen = ((x - lx) ** 2 + (y - ly) ** 2) / (ra * loch * 1.28 + 1e-6) ** 2
            maske = np.clip((1 - q) * ra * z * .32, 0, 1) * np.clip((innen - 1) * ra * loch * z * .32 + (loch == 0), 0, 1); licht = np.clip(.80 + .24 * (-(y - cy) - .5 * (x - cx)) / ra, .56, 1); vorn = (h * maske + i * 1e-3 * maske) > tiefe
            nimm = vorn & (maske > 0); hell = np.where(nimm, hell * (1 - maske) + licht * maske, hell); al = np.maximum(al, maske); tiefe = np.where(nimm, h, tiefe)
        hell = np.where(al > 0, np.maximum(hell, .56), .8); im = np.stack([hell * 255] * 3 + [al * 255 * (1 - max(0, t - .7) * 1.6)], 2)
        blatt.paste(Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)).resize((z, z), Image.LANCZOS), (b % 4 * z, b // 4 * z))
    blatt.save(f'{ZIEL}/staub.png')

def zeichen():
    """Anzeige-Symbole 8 x 64 px: Herz voll/halb/leer, Stern voll/leer, Ring, weicher Punkt, Bogenspur."""
    k = 256; bl = Image.new('RGBA', (512, 64)); y, x = (np.mgrid[0:k, 0:k] + .5) / k * 2 - 1
    def setze(i, rgb, a): im = np.dstack([np.broadcast_to(np.array(c, float), (k, k)) if np.isscalar(c) else c for c in rgb] + [np.clip(a, 0, 1) * 255]); bl.paste(Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)).resize((64, 64), Image.LANCZOS), (i * 64, 0))
    def herz(f): X, Y = x * 1.32 / f, -y * 1.32 / f + .12; return (X * X + Y * Y - .82) ** 3 - 1.1 * X * X * Y ** 3 < 0
    g, m = herz(1.0), herz(.78); glanz = ((x + .33) ** 2 + (y + .33) ** 2) < .022
    for i, voll in enumerate((lambda: m, lambda: m & (x < 0), lambda: m & False)):
        v = voll(); setze(i, [np.where(glanz & v, 255, np.where(v, 240, np.where(m, 92, 58))), np.where(glanz & v, 225, np.where(v, 74, np.where(m, 70, 40))), np.where(glanz & v, 225, np.where(v, 92, np.where(m, 92, 62)))], g)
    w = np.arctan2(x, -y); st = np.hypot(x, y) / (.62 + .26 * np.cos(5 * w)); setze(3, [np.where(st < .82, 255, 110), np.where(st < .82, 214, 74), np.where(st < .82, 84, 40)], st < 1.05); setze(4, [np.where(st < .82, 92, 58), np.where(st < .82, 86, 48), np.where(st < .82, 110, 70)], st < 1.05)
    r = np.hypot(x, y); setze(5, [255, 255, 255], np.where((r > .74) & (r < .94), 1, np.where(r <= .74, .28, 0))); setze(6, [255, 255, 255], np.clip(1 - r, 0, 1) ** 1.5); setze(7, [255, 255, 255], np.clip((r - .42) * 2.2, 0, 1) * (r < .95) * np.clip(-y * 2 + .5, 0, 1))
    bl.save(f'{ZIEL}/zeichen.png')

def kasten(m, g, farbe, dreh=0):
    """Quader aus Mitte und halben Kanten, um die Hochachse gedreht."""
    P, N, C = [], [], []; c, s = math.cos(dreh), math.sin(dreh); R = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    for ax in range(3):
        for vz in (-1, 1):
            n = np.zeros(3); n[ax] = vz; u = np.zeros(3); u[(ax + 1) % 3] = 1; v = np.cross(n, u); e = [(n + a * u + b * v) * g for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
            for q in (0, 1, 2, 0, 2, 3): P.append(R @ e[q] + m); N.append(R @ n); C.append(tuple(int(f * (1.06 if ax == 1 and vz > 0 else .97)) if f < 240 else f for f in farbe) + (255,))
    return P, N, C

def scheibe(y, h, r1, r2, farbe, deckel=None, n=24, achse=1, ort=(0, 0, 0)):
    """Zylinder mit Deckflächen. achse 1: stehend, 0: liegend entlang x."""
    P, N, C = [], [], []; dk = deckel or farbe
    def rein(p, nn, f):
        if achse == 0: p, nn = (p[1], p[0], -p[2]), (nn[1], nn[0], -nn[2])
        P.append(np.array(p, float) + ort); N.append(nn); C.append(tuple(f) + (255,))
    for k in range(n):
        a, b = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n; ca, sa, cb, sb = math.cos(a), math.sin(a), math.cos(b), math.sin(b)
        e = [(ca * r1, y, sa * r1), (ca * r2, y + h, sa * r2), (cb * r2, y + h, sb * r2), (cb * r1, y, sb * r1)]; nn = [(ca, 0, sa), (ca, 0, sa), (cb, 0, sb), (cb, 0, sb)]
        for q in (0, 1, 2, 0, 2, 3): rein(e[q], nn[q], farbe)
        for q in ((0, y + h, 0), e[2], e[1]): rein(q, (0, 1, 0), dk)
        for q in ((0, y, 0), e[0], e[3]): rein(q, (0, -1, 0), farbe)
    return P, N, C

def zacken(m, r, i, dick, farbe, n=5):
    """Stern als flacher Körper, schaut nach vorn."""
    P, N, C = [], [], []; rand = [(math.sin(q * math.pi / n) * (r if q % 2 == 0 else r * i), math.cos(q * math.pi / n) * (r if q % 2 == 0 else r * i)) for q in range(2 * n)]
    for q in range(2 * n):
        a, b = rand[q], rand[(q + 1) % (2 * n)]
        for vz in (1, -1):
            e = [np.array((0, 0, dick * vz)), np.array((*a, 0)), np.array((*b, 0))]; e = e if vz < 0 else [e[0], e[2], e[1]]; nn = np.cross(e[1] - e[0], e[2] - e[0]); nn = nn / np.linalg.norm(nn)
            for p in e: P.append(p + m); N.append(nn); C.append(farbe + (255,))
    return P, N, C

def levelteile():
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    L1, L2, L3 = (176, 142, 224), (150, 116, 204), (204, 176, 242)
    bau('haufen', [kugel((0, .28, 0), .72, L1, .72), kugel((.52, .2, .2), .46, L2, .7, 8), kugel((-.5, .2, .16), .5, L2, .72, 8), kugel((.05, .22, .5), .48, L3, .66, 8), kugel((.06, .72, -.06), .42, L3, .8, 8), kugel((-.18, .2, -.45), .46, L2, .7, 8)])
    H1, H2, H3, GO, GD = (170, 112, 70), (206, 150, 96), (124, 80, 54), (250, 204, 84), (216, 158, 56)
    bau('schild', [stamm(1.15, .09, .08, H3, 6), kasten((0, 1.12, .06), (.62, .34, .06), H2), kasten((0, 1.12, .1), (.52, .25, .04), (238, 206, 150)), kugel((0, .05, 0), .2, (112, 184, 92), .5, 6)])
    bau('platte', [scheibe(0, .1, 1.12, 1.06, (150, 146, 170), (186, 182, 204)), scheibe(.1, .08, .8, .76, (226, 188, 96), (250, 220, 130))])
    bau('platte_an', [scheibe(0, .1, 1.12, 1.06, (150, 146, 170), (186, 182, 204)), scheibe(.02, .1, .8, .78, (255, 226, 120), (255, 246, 190))])
    # Spieluhr: runder Kasten, goldene Stiftwalze zwischen zwei Säulen, Kurbel, großer Stern
    r = np.random.default_rng(3); teile = [scheibe(0, .22, 1.75, 1.7, H3), scheibe(.22, .62, 1.55, 1.45, H1, H2), scheibe(.36, .1, 1.6, 1.58, GO), scheibe(.84, .12, 1.52, 1.4, GO, GD)]
    for x in (-1, 1): teile += [kasten((x * .98, 1.5, 0), (.12, .62, .2), H1), kugel((x * .98, 2.2, 0), .2, GO, 1, 8)]
    teile += [scheibe(-.86, 1.72, .5, .5, GD, GO, 20, 0, (0, 1.55, 0)), scheibe(.98, .5, .06, .06, H3, None, 8, 0, (0, 1.55, 0)), kasten((1.5, 1.78, 0), (.05, .28, .05), GD), kugel((1.62, 2.08, 0), .14, (220, 84, 76), 1, 8)]
    for q in range(34): a = r.random() * 6.28; teile.append(kasten((-.76 + (q % 11) * .152, 1.55 + math.cos(a) * .5, math.sin(a) * .5), (.03, .05, .05), (255, 240, 180)))
    for q in range(12): teile.append(kasten((-.77 + q * .14, 1.0, .5), (.05, .03, .22 - q * .008), (206, 214, 232)))
    teile += [kasten((0, 2.5, 0), (1.1, .07, .12), H1), zacken((0, 3.2, 0), .72, .5, .2, GO)]; bau('spieluhr', teile)
    # Laterne: Holzpfosten mit Arm, daran ein Glaskasten. _an mit warmem Glas. Erdloch: aufgeworfener Ring, Keks: Stern mit Streuseln
    EI, EH = (74, 70, 92), (112, 106, 134)
    for an in (0, 1):
        glas, kern = ((255, 226, 140), (255, 250, 214)) if an else ((96, 100, 130), (72, 74, 100))
        bau('laterne_an' if an else 'laterne', [scheibe(0, .16, .36, .3, (150, 146, 170), (186, 182, 204), 10), stamm(2.15, .1, .085, H3, 7), kasten((.27, 2.08, 0), (.34, .05, .05), H3), kasten((.12, 1.9, 0), (.05, .2, .04), H3), kasten((.52, 1.97, 0), (.02, .08, .02), EI),
            scheibe(1.78, .16, .24, .07, EI, EI, 8, 1, (.52, 0, 0)), scheibe(1.36, .42, .17, .2, glas, glas, 8, 1, (.52, 0, 0)), scheibe(1.29, .08, .2, .2, EI, EH, 8, 1, (.52, 0, 0)), kugel((.52, 1.55, .13), .1, kern, 1.2, 8)] + [kasten((.52 + math.cos(q * math.pi / 2 + .78) * .2, 1.57, math.sin(q * math.pi / 2 + .78) * .2), (.022, .22, .022), EI) for q in range(4)])
    r = np.random.default_rng(8); E1, E2 = (116, 84, 66), (142, 104, 78)
    bau('erdloch', [scheibe(.015, .02, .86, .8, (44, 30, 44), (34, 22, 38), 20)] + [kugel((math.cos(w) * .92, .05, math.sin(w) * .84), .24 + r.random() * .12, E1 if q % 2 else E2, .62, 7) for q in range(13) for w in (q * 2 * math.pi / 13 + r.random() * .2,)])
    bau('erdloch_zu', [kugel((0, .02, 0), .8, E1, .3, 12), kugel((.42, .1, .2), .34, E2, .5, 7), kugel((-.38, .1, .1), .36, E2, .5, 7), kugel((.02, .13, -.36), .32, E1, .5, 7), stamm(.5, .03, .02, (92, 170, 84), 5), kugel((.02, .52, 0), .13, (255, 214, 84), .7, 7), kugel((.1, .3, .03), .1, (112, 190, 94), .4, 6)])
    bau('keks', [zacken((0, .72, 0), .56, .56, .2, (226, 168, 96)), zacken((0, .72, .05), .42, .56, .2, (255, 226, 150))] + [kugel((math.sin(w) * d, .72 + math.cos(w) * d, .2), .05, f, 1, 6) for w, d, f in ((0, .26, (240, 84, 100)), (1.3, .22, (84, 170, 250)), (2.5, .24, (130, 220, 130)), (3.8, .23, (240, 84, 100)), (5.1, .24, (186, 120, 240)), (0, 0, (84, 170, 250)))])
    bau('zaun', [kasten((-.85, .4, 0), (.09, .42, .09), H1), kasten((.85, .4, 0), (.09, .42, .09), H1), kasten((0, .56, 0), (.95, .07, .04), H2), kasten((0, .28, 0), (.95, .07, .04), H2)])
    bau('pilz', [stamm(.3, .11, .09, (240, 226, 200), 6), kugel((0, .32, 0), .27, (226, 84, 76), .7, 8), kugel((.1, .47, .1), .06, (255, 244, 230), .6, 6), kugel((-.12, .45, .04), .05, (255, 244, 230), .6, 6), stamm(.18, .07, .06, (240, 226, 200), 6), kugel((.3, .19, .12), .16, (236, 110, 84), .7, 6), kugel((.3, .02, .12), .06, (240, 226, 200), 2, 6)])

# ---------- Bosse, Dorfleute, Obstwiese: eigene Figuren aus Kugeln und Stäben, Blick nach +z ----------
def ei(m, r, farbe, n=10):
    """Kugel mit eigenem Radius je Achse."""
    P, N, C = kugel((0, 0, 0), 1, farbe, 1, n); r = np.array(r, float); nn = [q / r / np.linalg.norm(q / r) for q in N]
    return [np.array(q) * r + np.array(m) for q in P], nn, C

def ast(a, b, r1, r2, farbe, n=7):
    """Stab von a nach b, an den Enden rund."""
    a, b = np.array(a, float), np.array(b, float); d = b - a; l = np.linalg.norm(d); y = d / l; x = np.cross(y, (0, 0, 1) if abs(y[2]) < .9 else (1, 0, 0)); x = x / np.linalg.norm(x); z = np.cross(x, y); R = np.array([x, y, z]).T
    P, N, C = stamm(l, r1, r2, farbe, n); P, N = [R @ np.array(q) + a for q in P], [R @ np.array(q) for q in N]; k = kugel(a, r1, farbe, 1, 6), kugel(b, r2, farbe, 1, 6)
    return P + k[0][0] + k[1][0], N + k[0][1] + k[1][1], C + k[0][2] + k[1][2]

def augen(x, y, z, r, art='', farbe=(52, 40, 66), wohin=(0, 0)):
    """Zwei Augen. art: böse, müde, froh (zwei Bögen), schwindlig"""
    L = []
    for s in (-1, 1):
        m = np.array((s * x, y, z))
        if art == 'froh': L += [ast(m + (q * r * .62, .34 * r - abs(q) * r * .5, .02), m + ((q + 1) * r * .62, .34 * r - abs(q + 1) * r * .5, .02), r * .17, r * .17, farbe, 5) for q in (-1, 0)]; continue
        o = np.array((wohin[0] * r, wohin[1] * r, 0)) if art != 'schwindlig' else np.array((s * .3 * r, s * .3 * r, 0))
        L += [ei(m, (r, r * 1.08, r * .72), (255, 255, 250), 10), ei(m + o + (0, 0, r * .52), (r * (.3 if art == 'schwindlig' else .52), r * (.32 if art == 'schwindlig' else .58), r * .34), farbe, 8), kugel(m + o + (-r * .18, r * .22, r * .8), r * .15, (255, 255, 255), 1, 6)]
        if art == 'böse': L.append(ast(m + (-s * r * .95, r * .62, r * .5), m + (s * r * .9, r * 1.35, r * .3), r * .2, r * .2, farbe, 5))
        if art == 'müde': L.append(ei(m + (0, r * .42, r * .1), (r * 1.06, r * .72, r * .76), tuple(int(f * .8) for f in (176, 170, 160)), 8))
    return L

def mund(y, z, b, art='froh', farbe=(92, 40, 58)):
    """froh: Bogen nach unten, böse: Bogen nach oben, offen: staunt"""
    if art == 'offen': return [ei((0, y, z), (b * .5, b * .55, b * .25), farbe, 8)]
    s = -1 if art == 'froh' else 1; q = [(-1, 0), (-.5, s * .32), (.5, s * .32), (1, 0)]
    return [ast((a[0] * b, y + a[1] * b, z - abs(a[0]) * b * .22), (c[0] * b, y + c[1] * b, z - abs(c[0]) * b * .22), b * .11, b * .11, farbe, 5) for a, c in zip(q, q[1:])]

def runde(n, r, y0, y1, saat, vorn=1.2):
    """Punkte rund um eine Kugel, das Gesicht vorn bleibt frei."""
    z = np.random.default_rng(saat); L = []
    while len(L) < n:
        w, y = z.random() * 6.28, y0 + z.random() * (y1 - y0)
        if abs(math.atan2(math.sin(w - 1.57), math.cos(w - 1.57))) < vorn * .75 and y < .75: continue
        c = math.sqrt(max(0, 1 - y * y)); q = np.array((math.cos(w) * c, y, math.sin(w) * c)) * r
        if all(np.linalg.norm(q - a) > r * .42 for a in L): L.append(q)
    return L

def wesen():
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H, HD, ROT, LILA = (142, 98, 66), (112, 76, 54), (226, 62, 58), (184, 156, 226)
    def krone(r, gr, saat, apfel, bluete, staub):
        L = [kugel((0, 0, 0), r, gr[0], .94, 14)] + [kugel(q * .74, r * .46, gr[1 + k % 2], .9, 9) for k, q in enumerate(runde(9, r, -.5, .8, saat))]
        for q in runde(apfel, r * 1.1, -.35, .8, saat + 1): L += [kugel(q, .19, ROT, .95, 8), ast(q + (0, .16, 0), q + (.05, .3, 0), .025, .02, HD, 4), kugel(q + (-.06, .08, .1), .05, (255, 190, 180), 1, 5)]
        for q in runde(bluete, r * 1.12, -.3, .95, saat + 2): L += [kugel(q + (math.sin(k * 1.257) * .1, math.cos(k * 1.257) * .1, 0), .085, (255, 196, 216), .8, 5) for k in range(5)] + [kugel(q + (0, 0, .07), .06, (255, 226, 110), 1, 5)]
        for q in runde(staub, r * .98, .1, .95, saat + 3, .9): L.append(kugel(q, r * .3, LILA, .6, 8))
        return L
    GR, GS, GB = ((104, 176, 86), (124, 196, 98), (88, 160, 80)), ((134, 146, 118), (146, 158, 128), (118, 130, 108)), ((112, 184, 90), (134, 204, 106), (96, 168, 84))
    fuss = [ei((0, .06, 0), (.55, .16, .5), HD, 8)]
    def hoch(L, y, s=1): return [([np.array(q) * s + (0, y, 0) for q in P], N, C) for P, N, C in L]
    bau('apfelbaum', fuss + [stamm(1.5, .27, .2, H)] + hoch(krone(1.12, GR, 4, 9, 6, 0) + augen(.32, .12, 1.06, .17, 'froh') + mund(-.18, 1.1, .16), 2.25))
    bau('apfelbaum_staub', fuss + [stamm(1.5, .27, .2, H)] + hoch(krone(1.12, GS, 4, 9, 0, 6) + augen(.33, .14, 1.0, .22, 'böse') + mund(-.28, 1.08, .17, 'böse'), 2.25))
    bau('apfel', [kugel((0, .2, 0), .24, ROT, .95, 10), kugel((-.08, .3, .13), .06, (255, 200, 190), 1, 6), ast((0, .4, 0), (.05, .54, 0), .03, .025, HD, 5), ei((.14, .5, 0), (.12, .03, .07), (112, 190, 94), 6)])
    # Schüttelbaum: Stamm mit Armen, zwei Füße, Krone in drei Zuständen. Der Nullpunkt der Krone ist ihre Mitte.
    arme = [q for s in (-1, 1) for q in (ast((s * .3, .75, 0), (s * .85, 1.0, .25), .11, .08, H), ast((s * .85, 1.0, .25), (s * 1.1, 1.35, .35), .08, .05, H), ast((s * .85, 1.0, .25), (s * 1.2, 1.05, .5), .07, .04, H), kugel((s * 1.12, 1.4, .36), .16, (124, 170, 96), .8, 7))]
    bau('sb_stamm', [ei((0, .62, 0), (.46, .66, .42), H, 10), ei((0, .25, 0), (.56, .28, .5), HD, 10), ei((0, .7, .38), (.13, .18, .08), (96, 62, 46), 8)] + arme)
    bau('sb_fuss', [ei((0, .13, .12), (.27, .16, .42), HD, 9)] + [ei((q * .15, .1, .5), (.09, .09, .12), H, 6) for q in (-1, 0, 1)])
    bau('sb_krone', krone(1.3, GS, 12, 13, 0, 9) + augen(.42, .22, 1.16, .3, 'böse') + mund(-.36, 1.24, .3, 'böse'))
    kahl = [kugel((0, 0, 0), 1.0, H, .95, 12), ei((0, .1, 0), (1.04, .16, 1.04), HD, 14), ei((0, -.4, 0), (.94, .12, .94), HD, 14)]
    for k, q in enumerate(runde(8, 1.0, .1, .95, 21)): e = q * 1.75 + (0, .1, 0); L = q * 1.4 + np.array((-q[2], .3, q[0])) * .35; kahl += [ast(q * .9, e, .1, .045, H, 5), ast(q * 1.35, L, .05, .03, H, 4)] + ([ei(e, (.16, .06, .1), (196, 170, 84), 6)] if k % 2 else [])
    bau('sb_krone_kahl', kahl + augen(.36, .2, .9, .28, 'schwindlig') + mund(-.3, .96, .26, 'offen'))
    bau('sb_krone_frei', krone(1.3, GB, 12, 8, 12, 0) + augen(.42, .2, 1.24, .26, 'froh') + mund(-.2, 1.3, .3))
    leute(bau)

def geraete():
    """Katapult, Steine, Rammwagen, Turm auf Rädern, Seil am Tor, Heuhut. Alles schaut nach +z."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H1, H2, H3, GO, RO = (170, 112, 70), (206, 150, 96), (112, 76, 56), (250, 204, 84), (226, 84, 84)
    S1, S2, S3, SEIL, LILA = (172, 172, 190), (200, 200, 214), (138, 136, 158), (232, 206, 150), (184, 156, 226)
    def rad(x, y, z, r, d=.1): return [ast((x - d, y, z), (x + d, y, z), r, r, H3, 14), ast((x - d - .02, y, z), (x + d + .02, y, z), r * .72, r * .72, H2, 12), ast((x - d - .06, y, z), (x + d + .06, y, z), r * .22, r * .22, GO, 8)]
    # Gestell: zwei Balken, Querhölzer, Pfosten mit Polster
    L = [kasten((s * .62, .42, 0), (.1, .13, 1.25), H1) for s in (-1, 1)] + [kasten((0, .42, z), (.62, .1, .1), H3) for z in (-1.1, 0, 1.05)]
    L += [ast((s * .62, .45, .85), (s * .62, 1.5, .15), .09, .08, H2, 7) for s in (-1, 1)] + [ast((s * .62, .45, -.6), (s * .62, 1.5, .15), .09, .08, H2, 7) for s in (-1, 1)]
    L += [ast((-.78, 1.5, .15), (.78, 1.5, .15), .12, .12, H3, 8), ei((0, 1.52, .22), (.4, .17, .17), RO, 10)]
    for s in (-1, 1):
        for z in (-.85, .85): L += rad(s * .84, .36, z, .36)
        L.append(kugel((s * .8, 1.5, .15), .13, GO, 1, 8))
    bau('katapult', L)
    # Arm: Drehpunkt im Nullpunkt, zeigt nach hinten, Löffel am Ende
    P, N, C = ei((0, 0, 0), (.38, .3, .38), H2, 12); schale = ([q * (1, 1 if q[1] < 0 else .2, 1) + (0, .1, -1.75) for q in P], N, C)
    bau('katapult_arm', [ast((0, 0, .5), (0, 0, -1.5), .1, .08, H1, 7), schale, ast((-.2, 0, .45), (.2, 0, .45), .13, .13, H3, 7)] + [ast((0, 0, z), (0, 0, z - .1), .125, .125, SEIL, 8) for z in (-.3, -.8, -1.25)])
    def brocken(m, r, f, k): P, N, C = kugel((0, 0, 0), r, f, .9, 7); z = np.random.default_rng(k); q = {}; return [np.array(p) * q.setdefault(tuple(np.round(p, 3)), z.uniform(.88, 1.1)) + m for p in P], N, C
    bau('wurfstein', [brocken((0, 0, 0), .42, S1, 3), brocken((.16, .2, .1), .2, S2, 5)])
    bau('steine', [brocken(m, r, f, k) for k, (m, r, f) in enumerate((((-.6, .32, .15), .42, S1), ((.35, .32, .45), .4, S2), ((.5, .3, -.4), .42, S3), ((-.25, .3, -.6), .4, S2), ((0, .82, 0), .42, S1), ((-.95, .18, -.45), .24, S3), ((.95, .16, .2), .22, S1)))] + [kasten((s * 1.12, .22, 0), (.06, .2, .8), H1) for s in (-1, 1)] + [kasten((0, .22, -.95), (1.1, .2, .06), H2)])
    # Rammwagen: Dach aus Brettern, Stamm mit Widderkopf aus Eisen vorn
    L = [kasten((0, .5, 0), (.78, .1, 1.15), H1)]
    for s in (-1, 1):
        for z in (-.75, .75): L += rad(s * .95, .42, z, .42)
        L += [ast((s * .7, .55, z), (s * .7, 1.45, z), .07, .07, H3, 6) for z in (-.95, .95)]
        for k in range(6): P, N, C = kasten((0, 0, 0), (.6, .05, .19), (H2, H1)[k % 2]); w = -s * .62; c, d = math.cos(w), math.sin(w); L.append(([np.array((q[0] * c - q[1] * d + s * .46, q[0] * d + q[1] * c + 1.78, q[2] - 1.0 + k * .4)) for q in P], [np.array((q[0] * c - q[1] * d, q[0] * d + q[1] * c, q[2])) for q in N], C))
    L += [ast((0, .98, -1.1), (0, .98, 1.35), .27, .27, H3, 10), ast((0, .98, 1.3), (0, .98, 1.72), .32, .24, (150, 156, 180), 10), kugel((0, .98, 1.7), .22, (190, 196, 216), .9, 9)]
    L += [ast((s * .25, 1.12, 1.45), (s * .52, 1.3, 1.62), .09, .03, (250, 240, 214), 6) for s in (-1, 1)] + [ei((.1, 2.12, -.3), (.34, .12, .3), LILA, 8), ei((-.5, 1.85, .5), (.24, .1, .22), LILA, 7)]
    bau('rammwagen', L + augen(.17, 1.06, 1.62, .1, 'böse'))
    # Turm: Fahrgestell, Stockwerke zum Stapeln (1,25 m hoch), Dach mit Fahne
    L = [kasten((0, .55, 0), (1.15, .14, 1.15), H3)]
    for s in (-1, 1):
        for z in (-.8, .8): L += rad(s * 1.3, .5, z, .5, .12)
    bau('turm_wagen', L + [ast((0, .75, .9), (0, .75, 1.9), .22, .2, H1, 9), kugel((0, .75, 1.95), .27, (170, 176, 198), .9, 9)])
    L = [kasten((s * (.98 - .0), .6, 0), (.07, .58, .98), H2) for s in (-1, 1)] + [kasten((0, .6, s * .98), (.98, .58, .07), H1) for s in (-1, 1)] + [kasten((s * .98, .6, t * .98), (.12, .62, .12), H3) for s in (-1, 1) for t in (-1, 1)]
    L += [kasten((0, y, 1.06), (1.0, .06, .04), H3) for y in (.18, 1.04)] + [kasten((0, .62, 1.06), (.5, .26, .03), (66, 48, 60)), kasten((0, 1.2, 0), (1.12, .05, 1.12), H2)]
    L += [ei((s * .24, .55, 1.0), (.2, .2, .12), (146, 196, 96), 9) for s in (-1, 1)] + [kugel((s * .24 + e, .6, 1.1), .045, (40, 30, 50), 1, 6) for s in (-1, 1) for e in (-.07, .07)]
    bau('turm_stock', L)
    P, N, C = scheibe(0, 1.1, 1.5, .06, RO, (240, 120, 100), 4)[:3]; c = math.cos(math.pi / 4)
    L = [([np.array(((q[0] - q[2]) * c, q[1], (q[0] + q[2]) * c)) for q in P], [np.array(((q[0] - q[2]) * c, q[1], (q[0] + q[2]) * c)) for q in N], C)]
    f = LILA + (255,); e = [np.array((0, 1.95, 0)), np.array((.85, 1.72, 0)), np.array((0, 1.48, 0))]
    bau('turm_dach', L + [ast((0, 1.0, 0), (0, 2.0, 0), .05, .04, H3, 6), (e, [(0, 0, 1)] * 3, [f] * 3), ([e[0], e[2], e[1]], [(0, 0, -1)] * 3, [f] * 3)])
    # Seil: Galgen am Tor, daran ein dickes Seil mit Quaste
    bau('seilpfosten', [ast((0, 0, 0), (0, 2.5, 0), .13, .1, H1, 8), ast((0, 2.4, 0), (0, 2.4, .8), .09, .08, H1, 7), ast((0, 1.8, 0), (0, 2.35, .5), .06, .06, H3, 6), scheibe(0, .14, .34, .28, S1, S2, 10), kugel((0, 2.55, 0), .13, GO, 1, 8)])
    bau('seil', [ast((0, 0, 0), (0, -1.15, 0), .06, .06, SEIL, 7), kugel((0, -1.2, 0), .14, RO, 1, 9), ast((0, -1.25, 0), (0, -1.6, 0), .09, .19, RO, 9)] + [ast((0, -y, 0), (0, -y - .06, 0), .075, .075, (206, 172, 112), 7) for y in (.25, .55, .85)])
    HE, HH = (238, 206, 96), (250, 226, 134)
    z = np.random.default_rng(8); L = [ei((0, .06, 0), (.62, .3, .58), HE, 12), ei((.1, .3, -.05), (.42, .24, .4), HH, 10)]
    for k in range(26): w, h, g = z.uniform(0, 6.28), z.uniform(-.05, .4), z.uniform(.3, .6); m = np.array((math.sin(w) * .5, h, math.cos(w) * .48)) * (1 - h * .5); L.append(ast(m, m + np.array((math.sin(w) * g, z.uniform(-.25, .3), math.cos(w) * g)), .03, .012, (HE, HH)[k % 2], 4))
    bau('heu', L + [ast((-.1, .4, 0), (-.16, .8, .05), .02, .02, (120, 180, 90), 4), ei((-.16, .85, .05), (.12, .06, .12), (255, 150, 170), 7), kugel((-.16, .88, .08), .05, GO, 1, 6)])

def bruch():
    """Krug, Kiste, Fass und Strauch zum Kaputthauen, je einmal mit Schneehaube, dazu Scherbe, Brett und Blatt."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    T1, T2, T3, BL = (222, 132, 84), (244, 170, 112), (92, 52, 52), (250, 232, 196)
    W, WB = (246, 250, 255), (214, 230, 250)
    krug = [scheibe(0, .14, .26, .4, T1, None, 16), scheibe(.14, .2, .4, .5, T1, None, 16), scheibe(.34, .12, .5, .5, BL, None, 16), scheibe(.46, .16, .5, .4, T1, None, 16), scheibe(.62, .12, .4, .27, T1, None, 16), scheibe(.74, .1, .27, .27, T1, None, 16), scheibe(.84, .1, .37, .37, T2, T3, 16)]
    krug += [kugel((math.sin(w) * .5, .4, math.cos(w) * .5), .055, (226, 92, 84), 1, 6) for q in range(8) for w in (q * math.pi / 4,)]
    H1, H2, H3, EI = (196, 134, 80), (224, 166, 104), (132, 84, 54), (112, 106, 134)
    kiste = [kasten((0, .42, 0), (.44, .38, .44), H2)]
    for x in (-1, 1):
        for z in (-1, 1): kiste.append(kasten((x * .42, .42, z * .42), (.08, .42, .08), H3))
        for y in (.08, .78): kiste += [kasten((0, y, x * .42), (.36, .07, .07), H1), kasten((x * .42, y, 0), (.07, .07, .36), H1)]
    kiste += [kasten((0, .3 + q * .13, .445), (.34, .012, .01), H3) for q in range(3)] + [kasten((-.22 + q * .22, .805, 0), (.012, .01, .34), H3) for q in range(3)] + [zacken((0, .44, .47), .17, .5, .05, (250, 204, 84))]
    fass = [scheibe(0, .22, .34, .42, H1, None, 14), scheibe(.22, .1, .435, .45, EI, None, 14), scheibe(.32, .3, .44, .44, H2, None, 14), scheibe(.62, .1, .45, .435, EI, None, 14), scheibe(.72, .2, .42, .35, H1, H2, 14), scheibe(.921, .015, .27, .27, H3, H2, 14)]
    G1, G2, G3 = (116, 190, 84), (150, 214, 100), (92, 164, 84)
    strauch = [ei((0, .4, 0), (.52, .44, .5), G1, 10), ei((-.36, .28, .1), (.32, .3, .32), G3, 9), ei((.36, .3, .06), (.34, .32, .32), G2, 9), ei((.05, .28, .34), (.34, .28, .28), G2, 9), ei((.04, .7, -.05), (.3, .24, .28), G2, 9)]
    strauch += [kugel(m, .085, (240, 84, 100), 1, 7) for m in ((-.2, .62, .36), (.24, .5, .5), (.5, .46, .26), (-.5, .42, .3), (.12, .9, .1), (-.02, .34, .6), (-.3, .8, .1))]
    bau('krug', krug); bau('kiste', kiste); bau('fass', fass); bau('strauch', strauch)
    bau('krug_schnee', krug + [ei((0, .95, 0), (.33, .13, .33), W, 10), ei((.12, .99, .1), (.17, .1, .17), WB, 8)])
    bau('kiste_schnee', kiste + [ei((0, .84, 0), (.46, .13, .46), W, 10), ei((-.2, .9, .12), (.24, .12, .22), WB, 8), ei((.46, .02, .3), (.22, .12, .2), W, 8)])
    bau('fass_schnee', fass + [ei((0, .93, 0), (.36, .14, .36), W, 10), ei((.1, 1.02, -.04), (.2, .1, .2), WB, 8)])
    bau('strauch_schnee', strauch + [ei((0, .84, -.06), (.36, .17, .32), W, 10), ei((-.38, .53, .08), (.27, .12, .25), W, 8), ei((.4, .57, .04), (.28, .12, .25), WB, 8)])
    bau('scherbe', [kasten((0, 0, 0), (.13, .035, .1), T1), kasten((.05, .01, .04), (.07, .036, .09), T2)])
    bau('latte', [kasten((0, 0, 0), (.24, .035, .07), H1), kasten((.03, .008, 0), (.2, .036, .02), H3)])
    bau('blatt', [ei((0, 0, 0), (.14, .025, .08), G2, 6), kasten((0, .02, 0), (.12, .008, .008), G3)])
    R1 = (244, 76, 104)
    bau('herzchen', [ei((-.17, .42, 0), (.23, .23, .15), R1, 12), ei((.17, .42, 0), (.23, .23, .15), R1, 12)] + [ei((0, .36 - q * .062, 0), (.33 - q * .062, .1, .15 - q * .02), R1, 12) for q in range(6)] + [ei((-.22, .52, .12), (.07, .06, .04), (255, 220, 228), 7)])

def fussball():
    """Fußballtor (Öffnung nach links, Linie im Nullpunkt) und ein Stück Kreidelinie, ein Meter lang"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H, D, G, W = (255, 250, 240), (226, 214, 200), (255, 206, 88), (244, 240, 250); B, O, T = 2.75, 2.35, 1.2
    L = [ast((0, 0, s * B), (0, O, s * B), .13, .12, H, 9) for s in (-1, 1)] + [ast((0, O, -B), (0, O, B), .12, .12, H, 9)] + [kugel((0, O + .03, s * B), .19, G, 1, 9) for s in (-1, 1)] + [ei((0, .05, s * B), (.24, .12, .24), D, 9) for s in (-1, 1)]
    L += [ast((T, 0, s * B * .94), (T * .62, O * .86, s * B * .94), .06, .06, D, 6) for s in (-1, 1)] + [ast((T * .62, O * .86, s * B * .94), (0, O, s * B), .06, .06, D, 6) for s in (-1, 1)] + [ast((T, .05, -B * .94), (T, .05, B * .94), .05, .05, D, 6), ast((T * .62, O * .86, -B * .94), (T * .62, O * .86, B * .94), .05, .05, D, 6)]
    for k in range(1, 13): z = -B * .94 + k * B * .145; L += [ast((T, .05, z), (T * .62, O * .86, z), .018, .018, W, 4), ast((T * .62, O * .86, z), (0, O, z), .018, .018, W, 4)]
    for k in range(1, 6): u = k / 6; x, y = T - T * .38 * u, .05 + (O * .86 - .05) * u; L += [ast((x, y, -B * .94), (x, y, B * .94), .018, .018, W, 4)] + [ast((x, y, s * B * .94), (0, y * 1.08, s * B), .018, .018, W, 4) for s in (-1, 1)]
    bau('fusstor', L); bau('kreide', [kasten((0, .012, 0), (.16, .024, 1), (252, 250, 244))])

def wuermchen():
    """Ein Glühwürmchen: dunkler Kopf mit großen Augen, dicker leuchtender Po, zwei Flügel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    D, H, W, S = (112, 78, 66), (255, 240, 120), (255, 255, 255), (40, 32, 50)
    L = [ei((0, 0, .08), (.11, .1, .13), D, 9), kugel((0, .05, .2), .1, D, 1, 9), ei((0, -.01, -.14), (.15, .14, .19), H, 11), ei((0, .0, -.14), (.155, .13, .04), (255, 226, 90), 11)]
    L += [kugel((s * .055, .09, .27), .042, W, 1, 7) for s in (-1, 1)] + [kugel((s * .055, .09, .302), .022, S, 1, 6) for s in (-1, 1)]
    L += [ast((s * .04, .13, .22), (s * .1, .25, .28), .012, .012, D, 5) for s in (-1, 1)] + [kugel((s * .1, .26, .285), .026, H, 1, 6) for s in (-1, 1)] + [ei((s * .19, .1, .0), (.15, .02, .09), (226, 240, 255), 8) for s in (-1, 1)]
    bau('wuermchen', L)

def drehscheibe():
    """Die Walze der großen Spieluhr als Bühne: Außenring und Innenscheibe mit goldenen Stiften, der feste Rand mit Kamm, der Turm darunter"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def segment(r0, r1, a, b, y0, y1, farbe, seite):
        P, N, C = [], [], []; f = lambda w, r, y: np.array((math.sin(w) * r, y, math.cos(w) * r)); hell = (*farbe, 255); rand = (*seite, 255)
        def eck(e, n, c):
            for q in (0, 1, 2, 0, 2, 3): P.append(e[q]); N.append(n); C.append(c)
        eck([f(a, r0, y1), f(a, r1, y1), f(b, r1, y1), f(b, r0, y1)], (0, 1, 0), hell); m = (a + b) / 2
        eck([f(a, r1, y1), f(a, r1, y0), f(b, r1, y0), f(b, r1, y1)], (math.sin(m), 0, math.cos(m)), rand)
        if r0 > .1: eck([f(b, r0, y1), f(b, r0, y0), f(a, r0, y0), f(a, r0, y1)], (-math.sin(m), 0, -math.cos(m)), rand)
        return P, N, C
    def ring(r0, r1, n, farben, teile, luft):
        L = []
        for k in range(n):
            for q in range(teile):
                a, b = 2 * math.pi * (k + q / teile) / n, 2 * math.pi * (k + (q + 1) / teile) / n; w = luft / r1
                L.append(segment(r0, r1, a + (w if q == 0 else 0), b - (w if q == teile - 1 else 0), -.5, 0, farben[k % len(farben)], (112, 72, 58)))
        return L
    def stift(r, w, g=.2): return scheibe(0, .05, g, g * .8, (232, 172, 66), (255, 220, 112), 10, 1, (math.sin(w) * r, 0, math.cos(w) * r))
    GO, GD, H1, H2, H3, H4 = (255, 212, 98), (216, 150, 58), (232, 180, 118), (206, 146, 92), (150, 112, 196), (122, 88, 170)
    # Außen: helles und dunkles Holz im Wechsel, damit man die Drehung sieht, dazu Stifte wie auf einer Spieluhrwalze
    A = ring(4.48, 8.72, 16, (H1, H2), 4, .03) + [segment(8.3, 8.74, 2 * math.pi * k / 64, 2 * math.pi * (k + 1) / 64, -.1, .012, GO, GD) for k in range(64)]
    A += [stift(r, 2 * math.pi * (k + o) / 16) for k, o, r in ((0, .5, 5.2), (1, .5, 7.4), (2, .5, 6.3), (3, .3, 5.3), (3, .7, 7.2), (5, .5, 6.3), (6, .5, 5.3), (7, .5, 7.5), (8, .4, 6.4), (9, .5, 5.2), (10, .5, 7.3), (11, .3, 6.2), (11, .7, 7.4), (13, .5, 5.4), (14, .5, 6.8), (15, .5, 7.6))]
    bau('scheibe_aussen', A)
    # Innen: lila Holz mit einem großen goldenen Stern
    I = ring(.0, 4.36, 10, (H3, H4), 5, .025) + [segment(4.05, 4.38, 2 * math.pi * k / 48, 2 * math.pi * (k + 1) / 48, -.1, .012, GO, GD) for k in range(48)]
    S = [], [], []
    for q in range(10):
        a, b = math.pi * q / 5, math.pi * (q + 1) / 5; ra, rb = (2.5 if q % 2 == 0 else 1.15), (1.15 if q % 2 == 0 else 2.5)
        for p in ((0, .015, 0), (math.sin(a) * ra, .015, math.cos(a) * ra), (math.sin(b) * rb, .015, math.cos(b) * rb)): S[0].append(np.array(p)); S[1].append((0, 1, 0)); S[2].append((*((255, 220, 112) if q % 2 else (246, 192, 82)), 255))
    I += [S, scheibe(.01, .06, .5, .42, GD, GO, 16)] + [stift(3.3, 2 * math.pi * (k + .5) / 5, .17) for k in range(5)]
    bau('scheibe_innen', I)
    # Fest: Ring aus Messing mit Zacken, hinten der Kamm, der die Töne zupft, darunter der Turm der Spieluhr
    F = [segment(8.8, 9.3, 2 * math.pi * k / 64, 2 * math.pi * (k + 1) / 64, -1.1, .1, GD, (150, 96, 58)) for k in range(64)]
    F += [kugel((math.sin(w) * 9.05, .2, math.cos(w) * 9.05), .2, GO, 1, 8) for w in (2 * math.pi * k / 24 for k in range(24))]
    F += [kasten((0, .35, -10.35), (3.9, .5, .55), (112, 72, 58)), kasten((0, .9, -10.35), (4.05, .1, .7), GD)]
    for k in range(9): x = (k - 4) * .82; l = .5 + .06 * k; F += [kasten((x, 1.06, -10.3 + l * .5), (.3, .07, l), (150, 160, 196)), kugel((x, 1.16, -10.75), .13, GO, 1, 7)]
    F += [scheibe(-1.6, .6, 8.2, 8.9, (112, 72, 58), None, 40), scheibe(-9, 7.4, 6.6, 6.2, (134, 90, 78), None, 24), scheibe(-3.2, .5, 6.7, 6.7, GD, None, 24), scheibe(-9, .8, 7.6, 7.2, (104, 70, 66), None, 24)]
    bau('scheibe_rand', F)
    bau('rollfass', [scheibe(-.62, .3, .4, .5, H2, None, 14, 0), scheibe(-.32, .64, .5, .5, H1, None, 14, 0), scheibe(.32, .3, .5, .4, H2, None, 14, 0)] + [scheibe(x, .1, r, r, (104, 92, 122), None, 14, 0) for x, r in ((-.5, .47), (-.3, .53), (.2, .53), (.4, .47))] + [zacken((0, 0, 0), .01, .5, .01, GO)])

def podeste():
    """Baumstümpfe zum Hinaufspringen: niedrig mit einem Pfeil, hoch mit zweien. So oft muss man springen."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    R1, R2, H1, H2, H3, GO = (150, 98, 66), (120, 76, 54), (250, 220, 166), (228, 184, 124), (206, 154, 98), (255, 206, 84)
    W, WB, MO = (246, 250, 255), (214, 230, 250), (142, 200, 96)
    for nr, h in ((1, .95), (2, 1.75)):
        L = [scheibe(0, .22, 1.42, 1.24, R2, None, 20), scheibe(.22, h - .36, 1.24, 1.16, R1, None, 20), scheibe(h - .14, .1, 1.24, 1.28, R2, None, 20)]
        L += [scheibe(h - .04, .04, 1.28, 1.22, H3, H1, 24), scheibe(h, .006, .92, .92, H2, H2, 24), scheibe(h + .006, .006, .8, .8, H1, H1, 24), scheibe(h + .012, .006, .5, .5, H2, H2, 20), scheibe(h + .018, .006, .38, .38, H1, H1, 20)]
        for q in range(9):  # Wurzeln und Rinde
            w = q * .698 + .2
            if abs(math.sin(w / 2)) < .35: continue
            L.append(ei((math.sin(w) * 1.3, .08, math.cos(w) * 1.3), (.3, .24, .3), R1 if q % 2 else R2, 8))
            L.append(kasten((math.sin(w) * 1.17, h * .5, math.cos(w) * 1.17), (.07, h * .32, .05), R2, w))
        for k in range(nr): L.append(zacken((0, .5 + k * .62 + (0 if nr == 1 else -.02), 1.2), .32, .5, .12, GO, 3))
        L += [ei((math.sin(w) * 1.24, h * f, math.cos(w) * 1.24), (.2, .1, .16), MO, 8) for w, f in ((1.1, .55), (-1.2, .7), (2.6, .5))]
        bau(f'podest{nr}', L)
        bau(f'podest{nr}_schnee', L[:3] + [scheibe(h - .1, .1, 1.3, 1.22, W, W, 24)] + L[8:-3] + [ei((math.sin(w) * 1.24, h - .1, math.cos(w) * 1.24), (.26, .16 + .05 * (q % 2), .16), W if q % 3 else WB, 8) for q in range(12) for w in (q * .5236,)])

def baelle():
    """Schleimbillard: Federpilz als Bande, runder Dorfteich als Loch."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    ST, BL, BH, PU = (250, 232, 204), (86, 148, 226), (120, 180, 246), (255, 250, 236)
    L = [ei((0, .1 + k * .17, 0), (.66 - k * .03, .12, .66 - k * .03), ST if k % 2 else (232, 206, 174), 14) for k in range(4)]  # Stiel wie eine Feder
    P, N, C = ei((0, 0, 0), (1.2, .72, 1.2), BL, 20); L += [([q * (1, 1 if q[1] > 0 else .24, 1) + (0, .74, 0) for q in P], N, C), scheibe(.6, .05, .8, 1.1, PU, None, 18)]
    for w, y, r in ((.75, .42, .2), (1.75, .5, .22), (2.85, .45, .21), (3.95, .52, .22), (5.05, .42, .2), (0, .97, .27)):
        c = math.sqrt(1 - y * y); m = np.array((math.sin(w) * c * 1.18, .74 + y * .71, math.cos(w) * c * 1.18)); L.append(ei(m, (r, r * .5, r), PU, 9))
    bau('federpilz', L + augen(.24, .92, 1.08, .15, 'froh') + mund(.74, 1.2, .16))
    SA, SH, W1, W2 = (206, 200, 214), (178, 172, 190), (96, 186, 226), (134, 216, 244)
    L = [scheibe(0, .16, 1.34, 1.3, SH, SA, 24), scheibe(.165, .015, 1.08, 1.08, W1, W2, 24)]
    L += [ei((math.sin(w) * 1.2, .17, math.cos(w) * 1.2), (.2 + .03 * (q % 3), .15 + .03 * (q % 2), .17), SA if q % 2 else SH, 7) for q in range(17) for w in (q * .3696,)]
    for w, r in ((.6, .2), (1.2, .15), (3.9, .18)): L.append(scheibe(.185, .02, r, r, (112, 190, 104), (140, 214, 124), 9)[:3]); L[-1] = ([np.array(q) + (math.sin(w) * .82, 0, math.cos(w) * .82) for q in L[-1][0]], L[-1][1], L[-1][2])
    L.append(ei((math.sin(3.9) * .82, .25, math.cos(3.9) * .82), (.1, .07, .1), (250, 176, 206), 7))
    bau('teich', L)

def schleime():
    """Schleime, der Schleimkönig in drei Fassungen, Omas Karren mit Kuchen, Augenbusch und Dorfbrunnen."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def kuppel(r, h, f, n=14, m=(0, 0, 0)):
        P, N, C = ei((0, 0, 0), (r, h, r), f, n); return [q * (1, 1 if q[1] > 0 else .14, 1) + (0, .14 * h, 0) + m for q in P], N, C
    LILA, GS, GF, HELL = (184, 156, 226), (112, 190, 128), (104, 212, 128), (196, 244, 200)
    glanz = lambda r, h: [ei((-r * .42, h * .86, r * .34), (r * .16, h * .07, r * .11), (240, 255, 240), 8), ei((-r * .18, h * .98, r * .3), (r * .07, h * .045, r * .05), (240, 255, 240), 6)]
    def pfuetze(r, f): return [ei((math.sin(w) * r * .92, .05, math.cos(w) * r * .92), (r * .24, .07, r * .24), f, 7) for w in (.6, 1.9, 2.8, 4.1, 5.4)]
    bau('schleim', [kuppel(.52, .62, GS)] + pfuetze(.52, GS) + glanz(.52, .62) + [ei((.3, .56, -.12), (.17, .09, .15), LILA, 8), ei((-.12, .63, -.26), (.15, .08, .14), LILA, 8)] + augen(.19, .4, .42, .13, 'böse') + mund(.17, .5, .11, 'offen'))
    bau('schleim_frei', [kuppel(.52, .62, GF)] + pfuetze(.52, GF) + glanz(.52, .62) + augen(.19, .4, .44, .13, 'froh') + mund(.25, .52, .13))
    staub = lambda r, h: [ei((r * x, h * y, r * z), (r * g, h * g * .5, r * g), LILA, 9) for x, y, z, g in ((.45, .86, -.25, .3), (-.4, .92, -.35, .28), (.05, 1.06, -.5, .3), (.75, .5, -.3, .24), (-.8, .5, -.1, .22), (.1, .62, -.85, .3))]
    zeug = lambda r, h: [kugel((r * .3, h * .3, r * .83), .11, (226, 62, 58), .95, 7), ei((-r * .55, h * .34, r * .62), (.16, .07, .1), (250, 236, 206), 7), kugel((-r * .1, h * .16, r * .97), .09, (255, 214, 84), .6, 6)]  # was er so alles verschluckt hat
    for n, G, a, st in (('sk_koerper', GS, 'böse', 1), ('sk_schwindlig', GS, 'schwindlig', 1), ('sk_frei', GF, 'froh', 0)):
        bau(n, [kuppel(1.5, 1.62, G, 20)] + pfuetze(1.5, G) + glanz(1.5, 1.62) + zeug(1.5, 1.62) + (staub(1.5, 1.62) if st else []) + augen(.5, 1.02, 1.16, .33, a) + mund(.52, 1.42, .36, 'böse' if a == 'böse' else 'offen' if a == 'schwindlig' else 'froh'))
    GO, GD, ROT = (250, 204, 84), (216, 158, 56), (226, 62, 78)
    bau('krone', [scheibe(0, .22, .36, .4, GO, GD, 14)] + [scheibe(.2, .26, .09, .02, GO, None, 5, 1, (math.sin(w) * .35, 0, math.cos(w) * .35)) for w in [q * 1.0472 for q in range(6)]] + [kugel((math.sin(w) * .36, .5, math.cos(w) * .36), .06, (255, 240, 180), 1, 6) for w in [q * 1.0472 for q in range(6)]] + [kugel((math.sin(w) * .39, .11, math.cos(w) * .39), .07, f, 1, 6) for w, f in ((0, ROT), (1.05, (84, 150, 250)), (-1.05, (84, 150, 250)))])
    # Kuchen: Boden, Creme, Kirschen. Karren: Ladefläche, zwei Räder für sich, damit sie rollen. Blick nach +z
    CR, TE, H1, H2, H3 = (255, 244, 224), (226, 168, 96), (170, 112, 70), (206, 150, 96), (124, 80, 54)
    bau('kuchen', [scheibe(0, .05, .42, .44, (226, 230, 244), None, 16), scheibe(.05, .15, .34, .34, TE, None, 14), scheibe(.2, .05, .36, .36, (240, 120, 150), None, 14), scheibe(.25, .13, .34, .32, TE, CR, 14), scheibe(.37, .05, .35, .3, CR, None, 14)] + [ei((math.sin(w) * .26, .44, math.cos(w) * .26), (.07, .06, .07), (255, 255, 250), 6) for w in [q * 1.0472 for q in range(6)]] + [kugel((0, .49, 0), .1, ROT, 1, 8)])
    wagen = [kasten((0, .62, -.1), (.72, .06, 1.0), H2), kasten((0, .5, -.1), (.1, .08, .98), H3)] + [kasten((s * .74, .78, -.1), (.05, .13, 1.02), H1) for s in (-1, 1)] + [kasten((0, .78, z), (.7, .13, .05), H1) for z in (-1.1, .9)]
    wagen += [ast((s * .5, .62, .85), (s * .34, .7, 2.0), .055, .05, H3, 6) for s in (-1, 1)] + [ast((-.36, .7, 1.98), (.36, .7, 1.98), .05, .05, H3, 6)] + [kasten((s * .74, .8, -.1), (.055, .05, 1.04), (228, 92, 88)) for s in (-1, 1)]
    bau('karren', wagen)
    bau('rad', [scheibe(-.05, .1, .52, .52, H3, H1, 16, 0), scheibe(-.07, .14, .13, .13, GO, GD, 8, 0)] + [kasten((0, 0, 0), (.055, .46, .045), H2), kasten((0, 0, 0), (.055, .045, .46), H2)])
    bau('busch_augen', [kugel((0, .4, 0), .7, (96, 172, 86), .85, 12), kugel((.56, .32, .1), .48, (112, 190, 94), .8), kugel((-.54, .3, .08), .5, (86, 160, 82), .8), kugel((.1, .8, -.1), .42, (120, 196, 98), .8)] + augen(.2, .52, .6, .12, '', (52, 40, 66), (0, .1)))
    ST, SH = (158, 160, 178), (190, 192, 206)
    bau('brunnen', [scheibe(0, .72, 1.12, 1.06, ST, SH, 18), scheibe(.725, .02, .86, .86, (96, 186, 226), (120, 206, 240), 18)] + [kasten((math.sin(w) * 1.02, .74, math.cos(w) * 1.02), (.2, .1, .14), SH if q % 2 else ST, w) for q in range(14) for w in (q * .4488,)] + [ast((s * 1.0, .7, 0), (s * 1.0, 2.3, 0), .09, .08, H3, 6) for s in (-1, 1)] + [ast((-1.0, 2.05, 0), (1.0, 2.05, 0), .06, .06, H1, 6), scheibe(2.25, .75, 1.35, .08, (214, 92, 84), (190, 76, 74), 4)])

def ritt():
    """Schleimritt: der große Teich, Moosinseln und Seerosen"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    n = 72
    def rand(f, versatz):  # weiches Rechteck mit unruhigem Ufer
        o = []
        for k in range(n):
            w = 2 * math.pi * k / n; c, s = math.cos(w), math.sin(w); r = (abs(c / 14.9) ** 3.2 + abs(s / 8.1) ** 3.2) ** (-1 / 3.2)
            o.append((r + f + .28 * math.sin(3 * w + 1) + .2 * math.sin(7 * w + versatz)) * np.array((c, s)))
        return o
    P, N, C = [], [], []
    def band(a, b, ha, hb, fa, fb):
        for k in range(n):
            q = (k + 1) % n; e = [(a[k], ha, fa), (b[q], hb, fb), (b[k], hb, fb), (a[k], ha, fa), (a[q], ha, fa), (b[q], hb, fb)]
            for (x, z), h, f in e: P.append(np.array((x, h, z))); N.append(np.array((0., 1, 0))); C.append((*f, 255))
    SAND, NASS, FLACH, MITTE, TIEF = (226, 206, 160), (196, 172, 130), (150, 224, 236), (104, 194, 226), (76, 164, 210)
    r = [rand(f, 2) for f in (.75, .3, .22, -.5, -.62, -2.6)]
    band(r[1], r[0], .035, .012, NASS, SAND); band(r[2], r[1], .03, .035, (240, 252, 255), (240, 252, 255)); band(r[3], r[2], .03, .03, MITTE, FLACH); band(r[5], r[3], .03, .03, TIEF, MITTE)
    band([np.zeros(2)] * n, r[5], .03, .03, TIEF, TIEF)
    bau('see', [(P, N, C)])
    M, H, E = (126, 190, 96), (152, 212, 114), (150, 116, 84)
    def blob(r, k, m):  # unrunder Rand
        return [(r * (1 + .1 * math.sin(2 * w + k) + .07 * math.sin(3 * w + 2 * k) + .035 * math.sin(7 * w + k))) * np.array((math.cos(w), math.sin(w))) for q in range(m) for w in (2 * math.pi * q / m,)]
    def huegel(ringe, k, m=30):  # Ringe von außen nach innen: Radius, Höhe, Farbe
        P, N, C = [], [], []; r = [(blob(a, k, m), h, f) for a, h, f in ringe]
        for (a, ha, fa), (b, hb, fb) in zip(r, r[1:]):
            for q in range(m):
                t = (q + 1) % m; e = [(b[q], hb, fb), (a[t], ha, fa), (a[q], ha, fa), (b[q], hb, fb), (b[t], hb, fb), (a[t], ha, fa)]
                for d in (e[:3], e[3:]):
                    v = [np.array((x, h, z)) for (x, z), h, f in d]; n = np.cross(v[1] - v[0], v[2] - v[0]); n = n / max(1e-9, np.linalg.norm(n)); n = n if n[1] > 0 else -n; n = n + (0, .9, 0); n = n / np.linalg.norm(n)
                    for p_, (_, _, f) in zip(v, d): P.append(p_); N.append(n); C.append((*f, 255))
        return P, N, C
    L = [huegel([(2.35, .012, (178, 232, 240)), (2.12, .014, (178, 232, 240)), (2.1, .02, E), (2.02, .13, E), (2.0, .16, M), (1.8, .24, M), (1.3, .3, H), (.02, .33, H)], 1.3)]
    for w, r, g in ((.4, 1.62, .34), (.75, 1.7, .24), (2.2, 1.6, .3), (3.7, 1.66, .36), (4.05, 1.72, .22), (5.4, 1.55, .26)):
        for q in range(4): v = w + .11 * (q - 1.5); L.append(ast((math.sin(v) * r, .2, math.cos(v) * r), (math.sin(v) * (r + .1 * (q - 1.5)), .28 + g, math.cos(v) * (r + .1)), .05, .02, (104, 172, 88) if q % 2 else (134, 200, 104), 5))
    for w, r, k in ((.9, 1.1, 0), (2.7, 1.25, 1), (4.7, 1.0, 2), (5.9, 1.3, 1)):
        x, z = math.sin(w) * r, math.cos(w) * r; L.append(ei((x, .34, z), (.12, .08, .12), ((255, 236, 150), (250, 176, 206), (236, 240, 255))[k], 7))
    L.append(ei((-1.35, .24, .75), (.34, .24, .28), (178, 174, 198), 8))
    bau('insel', L)
    L = []
    for x, z, g in ((0, 0, .62), (.95, .35, .42), (.3, .92, .34)):
        q = scheibe(.04, .03, g, g, (96, 174, 98), (124, 204, 116), 12); L.append(([np.array(p) + (x, 0, z) for p in q[0]], q[1], q[2]))
    for k in range(6): w = k * 1.047; L.append(ei((math.sin(w) * .15, .16, math.cos(w) * .15), (.12, .12, .12), (250, 176, 206), 6))
    L.append(ei((0, .22, 0), (.1, .09, .1), (255, 232, 140), 7))
    bau('seerose', L)

def krake():
    """Moorkrake: Tümpel, Kopf in drei Launen, Armglieder und Pfeffersäcke"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    n = 56
    def rand(f, v): return [np.array((math.cos(w) * (6.35 + f), math.sin(w) * (4.15 + f))) * (1 + .03 * math.sin(3 * w + v) + .02 * math.sin(7 * w + 2 * v)) for k in range(n) for w in (2 * math.pi * k / n,)]
    P, N, C = [], [], []
    def band(a, b, ha, hb, fa, fb):
        for k in range(n):
            q = (k + 1) % n
            for (x, z), h, f in ((a[k], ha, fa), (b[q], hb, fb), (b[k], hb, fb), (a[k], ha, fa), (a[q], ha, fa), (b[q], hb, fb)): P.append(np.array((x, h, z))); N.append(np.array((0., 1, 0))); C.append((*f, 255))
    r = [rand(f, 1.3) for f in (.55, .1, 0, -.5, -.62, -2.2)]; FL, MI, TI = (150, 214, 190), (92, 170, 160), (62, 132, 138)
    band(r[1], r[0], .035, .012, (136, 122, 92), (120, 160, 96)); band(r[2], r[1], .03, .035, (222, 246, 226), (222, 246, 226)); band(r[3], r[2], .03, .03, MI, FL); band(r[5], r[3], .03, .03, TI, MI); band([np.zeros(2)] * n, r[5], .03, .03, TI, TI)
    L = [(P, N, C)]
    for w, m in ((.35, 5), (.8, 4), (2.35, 5), (2.8, 4), (1.25, 3)):  # Schilf am Ufer
        x, z = math.cos(w) * 6.6, math.sin(w) * 4.35
        for k in range(m):
            a, b = .5 * math.sin(k * 2.4), .3 * math.cos(k * 2.4); h = .8 + .22 * (k % 3); L.append(ast((x + a, 0, z + b), (x + a * 1.5, h, z + b * 1.4), .05, .025, (112, 170, 88), 5))
            if k % 2 == 0: L.append(ast((x + a * 1.42, h * .8, z + b * 1.3), (x + a * 1.6, h * 1.08, z + b * 1.5), .085, .085, (134, 92, 66), 6))
    bau('moor', L)
    def kopf(haut, hell, tupf, laune, staub):
        L = [ei((0, 1.75, 0), (2.15, 2.0, 1.9), haut, 18), ei((0, .55, .1), (1.95, .95, 1.75), haut, 16)]
        L.append(ei((0, .62, .55), (1.5, .72, 1.45), hell, 14))  # Kinnbacken
        for x, y, z, g in ((-1.2, 3.0, .55, .34), (.95, 3.35, .5, .42), (.1, 3.62, -.2, .3), (-1.75, 2.1, .7, .24), (1.72, 2.35, .72, .26), (-.45, 3.5, .75, .2)):
            q = np.array((x / 2.15, (y - 1.75) / 2, z / 1.9)); q = q / np.linalg.norm(q) * (2.15, 2.0, 1.9) + (0, 1.75, 0); L.append(ei(tuple(q * (.985, 1, .985)), (g, g * .5 if y > 3 else g, g * .8 if y > 3 else g * .5), tupf, 9))
        if staub:
            for x, z, g in ((-.7, -.3, .7), (.5, -.1, .62), (0, .35, .5), (1.1, -.5, .45), (-1.3, -.1, .4)): L.append(ei((x, 3.72 - .28 * (x * x + z * z), z), (g, g * .42, g * .8), (206, 184, 236), 9))
        L += augen(.82, 2.25, 1.62, .5, laune)
        if laune == 'schwindlig':  # Maul weit auf
            L += [ei((0, .98, 1.62), (1.05, .86, .62), (240, 150, 160), 14), ei((0, .98, 1.86), (.86, .7, .5), (92, 40, 66), 14), ei((0, .62, 2.12), (.52, .22, .3), (244, 120, 140), 10)]
            L += [ei((s * .42, 1.5, 2.2), (.13, .17, .1), (255, 252, 240), 6) for s in (-1, 1)]
        else: L += mund(1.08, 1.98, .62, 'froh' if laune == 'froh' else 'böse')
        if laune == 'froh': L += [ei((s * 1.42, 1.5, 1.35), (.34, .22, .16), (255, 160, 150), 8) for s in (-1, 1)]
        return L
    ST, SH, SP, KO, KH, KP = (150, 126, 190), (184, 164, 216), (122, 98, 164), (250, 134, 96), (255, 196, 150), (232, 92, 84)
    bau('krake_zu', kopf(ST, SH, SP, 'böse', True)); bau('krake_auf', kopf(ST, SH, SP, 'schwindlig', True)); bau('krake_frei', kopf(KO, KH, KP, 'froh', False))
    for name, a, b, c in (('krake_glied', ST, (222, 206, 240), SP), ('krake_glied_frei', KO, (255, 214, 176), KP)):  # Kugel mit Saugnapf unten und Tupfen oben
        bau(name, [ei((0, 0, 0), (.5, .5, .5), a, 10), ei((0, -.2, .16), (.36, .34, .34), b, 8), ei((0, .4, -.1), (.22, .12, .2), c, 6)])
    J, JD, RO = (222, 184, 128), (190, 150, 98), (226, 84, 84)
    def sack(m, g, f): x, y, z = m; return [ei((x, y + .3 * g, z), (.36 * g, .34 * g, .34 * g), f, 10), ast((x, y + .55 * g, z), (x, y + .66 * g, z), .13 * g, .11 * g, RO, 7), ei((x, y + .76 * g, z), (.2 * g, .1 * g, .2 * g), f, 8)] + [kugel((x + a * g, y + b * g, z + c * g), .045 * g, (70, 56, 60), 1, 5) for a, b, c in ((-.12, .36, .325), (.1, .42, .31), (.02, .24, .335), (.2, .26, .27), (-.22, .24, .26))]
    bau('pfeffer', sack((0, 0, 0), 1.15, J))
    bau('saecke', sack((-.5, 0, .1), 1.35, J) + sack((.5, 0, .2), 1.25, JD) + sack((0, .0, -.45), 1.4, JD) + sack((0, .62, -.05), 1.2, J) + [kugel((x, .04, z), .05, (70, 56, 60), 1, 5) for x, z in ((.1, .75), (-.25, .8), (.4, .85), (-.7, .7))])

def busch():
    """Wanderndes Gebüsch: Busch mit Augen, Eule mit drehbarem Kopf, trockener Ast, Baumstumpf"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    G1, G2, G3, HO, SW = (92, 168, 96), (122, 196, 104), (70, 138, 92), (134, 98, 76), (52, 40, 66)
    L = [ei((0, 1.02, 0), (1.5, .72, 1.3), G3, 14)]
    for k in range(15):  # dicke Blätterkugeln rundum
        w = k * 2.399; h = .72 + .085 * k; r = 1.28 * math.sqrt(max(.05, 1 - ((h - .72) / 1.35) ** 2)); g = .52 - .012 * k
        L.append(ei((math.cos(w) * r, h, math.sin(w) * r * .86), (g, g * .8, g), (G1, G2, G3)[k % 3], 10))
    L.append(ei((0, 1.72, 0), (.62, .4, .55), G2, 11))
    for k in range(9): w = k * 2.1 + .4; L.append(kugel((math.cos(w) * 1.52, .82 + .13 * (k % 5), math.sin(w) * 1.36), .085, (236, 84, 92), 1, 6))
    for k in range(10):  # Zweige und Blattspitzen
        w = k * .66; a = np.array((math.cos(w) * 1.35, .62 + .1 * (k % 3), math.sin(w) * 1.15)); L.append(ast(tuple(a), tuple(a * (1.3, 1, 1.3) + (0, .26, 0)), .1, .01, (G2, G1)[k % 2], 5))
    bau('gebuesch', L)
    bau('augenpaar', [x for s in (-1, 1) for x in (ei((s * .14, 0, 0), (.13, .15, .08), (255, 255, 250), 9), ei((s * .13, -.01, .065), (.06, .075, .04), SW, 7))])
    BR, BH, BA, GE, OR = (134, 104, 92), (170, 138, 116), (242, 226, 196), (255, 214, 84), (244, 158, 64)
    L = [ei((0, .62, 0), (.52, .62, .46), BR, 13), ei((0, .55, .16), (.38, .48, .36), BA, 11)]
    for s in (-1, 1): L += [ei((s * .48, .62, -.02), (.13, .42, .3), BH, 9), ei((s * .16, .03, .3), (.11, .06, .16), OR, 7)]
    for y in range(3):
        for x in range(-1, 2): L.append(ei((x * .15 + .07 * (y % 2), .4 + .16 * y, .49 - .03 * abs(x) - .02 * y), (.045, .03, .02), BH, 5))
    bau('eule', L)
    for name, auf in (('eule_kopf', False), ('eule_kopf_auf', True)):
        L = [ei((0, .3, 0), (.5, .4, .44), BR, 13)] + [ast((s * .3, .5, 0), (s * .44, .86, .02), .15, .015, BH, 6) for s in (-1, 1)]
        for s in (-1, 1):
            L.append(ei((s * .21, .32, .3), (.24, .25, .14), BA, 11))
            if auf: L += [ei((s * .21, .33, .4), (.185, .2, .08), GE, 11), ei((s * .2, .33, .465), (.075, .095, .04), SW, 8), ei((s * .17, .39, .5), (.028, .03, .015), (255, 255, 255), 5)]
            else: L.append(ei((s * .21, .29, .425), (.15, .028, .03), SW, 8))
        L.append(ast((0, .24, .4), (0, .12, .54), .075, .015, OR, 6)); bau(name, L)
    bau('stumpf', [scheibe(0, .95, .62, .5, HO, None, 13), scheibe(.95, .04, .5, .47, (226, 190, 142), (240, 210, 164), 13)] + [ast((math.cos(w) * .5, .16, math.sin(w) * .5), (math.cos(w) * .95, .0, math.sin(w) * .95), .16, .05, HO, 6) for w in (.4, 1.7, 2.9, 4.2, 5.4)] + [ei((.45, .55, .32), (.2, .1, .16), (122, 196, 104), 7)])
    Z = (170, 134, 104)
    L = [ast((-1.35, .1, .12), (.1, .13, -.06), .075, .09, Z, 6), ast((.1, .13, -.06), (1.4, .08, .16), .09, .05, Z, 6)]
    for x, z, a, b in ((-.7, .06, -.35, .62), (-.2, 0, .25, -.6), (.6, .03, .4, .55), (.95, .1, .3, -.42), (-1.1, .1, -.2, -.4)): L.append(ast((x, .12, z), (x + a, .2, z + b), .05, .02, (190, 156, 122), 5))
    L += [ei((x, .1, z), (.13, .03, .08), (196, 140, 78), 6) for x, z in ((-.95, .7), (.45, -.62), (1.1, .5))]
    bau('zweig', L)
def tau():
    """Tauziehen: ein Meter Wurzelseil entlang z, rotes Tuch"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    W1, W2 = (150, 104, 66), (178, 128, 82)
    zopf = lambda w: [ast((.055 * math.cos(w + a), .055 * math.sin(w + a), z), (.055 * math.cos(w + a + .9), .055 * math.sin(w + a + .9), z + .17), .062, .062, F, 6) for k, z in enumerate(np.arange(-.5, .5, 1 / 6)) for a in (k * .9,) for F in ((W1, W2)[w > 1],)]
    bau('wurzelseil', zopf(0) + zopf(math.pi) + [ei((.13, .07, .2), (.09, .02, .05), (126, 176, 92), 6)])
    ROT, R2 = (236, 92, 88), (206, 66, 72)
    bau('seiltuch', [ei((0, 0, 0), (.17, .17, .13), ROT, 10), ast((-.06, -.08, 0), (-.2, -.52, .05), .1, .05, ROT, 7), ast((.06, -.08, 0), (.17, -.46, -.04), .1, .05, R2, 7), ei((0, .15, 0), (.1, .07, .1), R2, 8)])

def bruecke():
    """Brückenbauer: Bachufer, Wasser, Trittplatten, Umriss, dicker Fels, Staubfrosch"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def band(ls):  # Streifen entlang z: ls = Liste (x(z), Höhe, Farbe)
        P, N, C = [], [], []; zs = np.linspace(-26, 26, 105)
        for (fa, ha, ca), (fb, hb, cb) in zip(ls, ls[1:]):
            for z0, z1 in zip(zs, zs[1:]):
                e = [(fa(z0), ha, z0, ca), (fb(z1), hb, z1, cb), (fb(z0), hb, z0, cb), (fa(z0), ha, z0, ca), (fa(z1), ha, z1, ca), (fb(z1), hb, z1, cb)]
                for x, h, z, c in e: P.append(np.array((x, h, z))); N.append(np.array((0., 1, 0))); C.append((*c, 255))
        return P, N, C
    w = lambda z: .16 * math.sin(z * .55 + 1) + .1 * math.sin(z * 1.37) + .05 * math.sin(z * 3.1 + 2)
    TIEF, MI, FL, WE, SA, GR = (78, 156, 200), (104, 186, 220), (156, 224, 234), (240, 252, 255), (206, 188, 146), (120, 172, 104)
    L = [band([(lambda z: w(z) - .95, .01, GR), (lambda z: w(z) - .5, .045, SA), (lambda z: w(z) - .12, .04, SA), (lambda z: w(z), .035, WE), (lambda z: w(z) + .1, .03, FL), (lambda z: w(z) * .6 + .9, .03, MI), (lambda z: 2.0, .03, TIEF)])]
    z = np.random.default_rng(5)
    for k in range(46):  # Kiesel und Schilf am Ufer
        q = -25 + k * 1.1 + z.uniform(-.3, .3)
        if abs(q) < 2.6: continue
        if k % 5 == 2:
            for m in range(4): a, b = z.uniform(-.25, .25), z.uniform(-.3, .3); h = z.uniform(.6, 1.05); x = w(q) - .05 + a; L.append(ast((x, 0, q + b), (x + a * .6, h, q + b * 1.3), .05, .02, (112, 174, 92), 5)); L.append(ast((x + a * .5, h * .82, q + b * 1.25), (x + a * .65, h * 1.1, q + b * 1.35), .08, .08, (136, 94, 68), 6)) if m % 2 else None
        else: g = z.uniform(.12, .27); L.append(ei((w(q) - .3 + z.uniform(-.2, .25), .05, q), (g, g * .6, g * .85), ((178, 178, 194), (204, 202, 214), (150, 148, 168))[k % 3], 7))
    bau('bachufer', L)
    bau('bachwasser', [band([(lambda z: -.5, .028, TIEF), (lambda z: .5, .028, TIEF)])])
    P, N, C = [], [], []  # Schaumbogen, treibt mit der Strömung
    for k in range(10):
        a, b = [(-1 + 2 * t / 10) for t in (k, k + 1)]; d = lambda t, o: np.array((t * .55, .045, -.22 * t * t + o * (1 - t * t)))
        for v in (d(a, 0), d(b, .1), d(b, 0), d(a, 0), d(a, .1), d(b, .1)): P.append(v); N.append(np.array((0., 1, 0))); C.append((236, 250, 255, 255))
    bau('schaum', [(P, N, C)])
    S = ((186, 184, 200), (206, 204, 216), (166, 164, 184))
    def platte(b, t, k):  # rundliche Steinplatte, oben flach
        P, N, C = [], [], []; n = 26; r = np.random.default_rng(k); u = [1 + r.uniform(-.035, .035) for _ in range(n)]
        def ring(f, h): return [np.array(((abs(math.cos(w)) ** .45) * math.copysign(1, math.cos(w)) * b * f * u[q], h, (abs(math.sin(w)) ** .45) * math.copysign(1, math.sin(w)) * t * f * u[q])) for q in range(n) for w in (2 * math.pi * q / n,)]
        rs = [(ring(1, -.02), S[2]), (ring(1, .07), S[0]), (ring(.92, .115), S[1]), ([np.array((0, .12, 0))] * n, S[1])]
        for (a, ca), (c, cb) in zip(rs, rs[1:]):
            for q in range(n):
                m = (q + 1) % n
                for v in ((c[q], a[m], a[q]), (c[q], c[m], a[m])):
                    nn = np.cross(v[1] - v[0], v[2] - v[0]); l = np.linalg.norm(nn)
                    if l < 1e-9: continue
                    nn = nn / l; nn = nn if nn[1] >= 0 else -nn
                    for p_ in v: P.append(p_); N.append(nn); C.append((*(cb if any(p_ is y for y in c) else ca), 255))
        return P, N, C
    moos = lambda O: [ei((x, .1, z_), (g, .06, g * .8), (128, 186, 104), 7) for x, z_, g in O]
    bau('trittplatte', [platte(1.17, .93, 3)] + moos(((-.95, .7, .26), (.9, -.72, .2))) + [ei((.3, .115, .2), (.2, .015, .13), S[2], 7), ei((-.4, .115, -.3), (.14, .015, .18), S[2], 7)])
    bau('trittplatte_breit', [platte(1.17, 1.88, 4)] + moos(((-.95, 1.5, .3), (.9, -1.6, .24), (.95, .9, .16))) + [ei((x, .115, z_), (.2, .015, .14), S[2], 7) for x, z_ in ((.3, .9), (-.4, -.5), (.35, -1.1), (-.3, .35))])
    for name, t in (('umriss', .9), ('umriss_breit', 1.85)):  # gestrichelter Rahmen dicht über dem Wasser
        L = []
        for s in (-1, 1):
            for x in (-.75, 0, .75): L.append(kasten((x, .07, s * t), (.24, .03, .06), (255, 250, 214)))
            m = 3 if t < 1 else 6
            for k in range(m): L.append(kasten((s * 1.12, .07, -t + (k + .5) * 2 * t / m), (.06, .03, .2), (255, 250, 214)))
        bau(name, L)
    def brocken(m, r, f, k): P, N, C = kugel((0, 0, 0), r, f, .97, 12); q = {}; g = np.random.default_rng(k); return [np.array(p) * q.setdefault(tuple(np.round(p, 3)), g.uniform(.95, 1.04)) + m for p in P], N, C
    L = [brocken((0, 0, 0), 1.45, S[0], 8)]
    for a, h, g in ((.4, .5, .5), (2.2, -.3, .42), (3.9, .7, .46), (5.2, -.6, .4), (1.2, -.9, .36), (3.0, 1.15, .34)): c = math.sqrt(max(0, 1.4 ** 2 - h * h)); L.append(ei((math.cos(a) * c, h, math.sin(a) * c), (g, g, g), (S[1], S[2], (128, 186, 104))[int(g * 100) % 3], 9))
    L += [ei((0, 0, s * 1.4), (.42, .42, .1), (128, 186, 104), 9) for s in (-1, 1)]
    bau('rollfels', L)
    FR, FB, FD, LI, GO = (120, 192, 96), (232, 240, 176), (86, 156, 88), (190, 162, 228), (255, 226, 120)
    for name, z_ in (('frosch', 0), ('frosch_sprung', 1)):
        L = [ei((0, .36, -.02), (.5, .34, .5 + .08 * z_), FR, 13), ei((0, .27, .16), (.42, .24, .4), FB, 11)]
        for s in (-1, 1):
            L += [kugel((s * .25, .68, .22), .17, FR, 1, 9), ei((s * .25, .7, .32), (.13, .135, .1), (255, 255, 246), 9), ei((s * .24, .7, .405), (.055, .09, .03), (50, 40, 62), 7)]
            if z_: L += [ast((s * .36, .3, -.3), (s * .5, .16, -.85), .14, .08, FR, 7), ei((s * .54, .1, -1.0), (.13, .05, .2), FD, 7), ast((s * .3, .22, .35), (s * .42, .1, .72), .08, .06, FR, 6), ei((s * .44, .08, .8), (.11, .045, .13), FD, 7)]
            else: L += [ei((s * .48, .22, -.2), (.2, .22, .32), FR, 9), ei((s * .56, .05, .06), (.15, .05, .24), FD, 7), ast((s * .3, .26, .34), (s * .36, .05, .46), .08, .07, FR, 6), ei((s * .37, .04, .54), (.13, .045, .13), FD, 7)]
        L += mund(.36, .53, .24, 'froh') + [ei((.18, .66, -.18), (.2, .07, .17), LI, 8), ei((-.2, .62, -.28), (.18, .07, .16), LI, 8), ei((0, .5, -.45), (.17, .08, .1), LI, 7)]
        bau(name, L)

def schnee():
    """Welt 3 Schellenberg: verschneite Kulisse, Rutschrobbe, Schneewichte, Schlitten, Riesenkugel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def dreh(L, w):  # um die Hochachse
        c, s = math.cos(w), math.sin(w); R = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]); return [([R @ np.array(q) for q in P], [R @ np.array(q) for q in N], C) for P, N, C in L]
    W, WB, WS, HO, HD = (244, 249, 255), (214, 230, 248), (188, 212, 240), (176, 120, 78), (128, 84, 58)
    T = [(62, 122, 112), (72, 138, 122), (84, 152, 130)]
    # Kulisse: jede Stufe der Tanne trägt eine Schneedecke
    def tanne(n, y0, je, h, r0, rn, st):
        L = [scheibe(0, st, r0 * .17, r0 * .13, HD, None, 7)]
        for i in range(n):
            y, r = y0 + je * i, r0 - rn * i; L += [scheibe(y, h, r, .08, T[i % 3], None, 9), scheibe(y + h * .2, h * .84, r * .84, .05, W, None, 9)]
            for k in range(5): w = k * 1.257 + i * .6; L.append(ei((math.cos(w) * r * .8, y + h * .2, math.sin(w) * r * .8), (r * .24, r * .13, r * .24), WB if k % 2 else W, 6))
        return L
    bau('tanne_schnee', tanne(3, .45, .85, 1.35, 1.25, .3, .7)); bau('tanne_schnee_klein', tanne(2, .25, .55, .9, .78, .24, .4))
    bau('stein_schnee', [kugel((0, .22, 0), .55, (150, 160, 186), .7, 7), kugel((.45, .14, .2), .3, (164, 172, 196), .7, 6), ei((0, .47, 0), (.46, .16, .44), W, 8), ei((.45, .3, .2), (.24, .09, .22), W, 7)])
    beere = [kugel((math.cos(w) * .5, .5 + .12 * math.sin(w * 3), math.sin(w) * .42 + .1), .07, (232, 74, 80), 1, 6) for w in (.3, 1.1, 1.8, 2.7, 3.6, 5.2)]
    bau('busch_schnee', [kugel((0, .32, 0), .62, (84, 144, 118), .8), kugel((.5, .26, .12), .42, (96, 158, 126), .8), kugel((-.45, .24, .1), .45, (78, 136, 112), .8), ei((0, .6, -.04), (.54, .26, .5), W, 9), ei((.5, .46, .08), (.35, .17, .32), W, 8), ei((-.46, .46, .06), (.36, .17, .33), WB, 8)] + beere)
    bau('schneehuegel', [ei((0, .02, 0), (.95, .42, .7), W, 12), ei((.7, 0, .15), (.55, .28, .45), WB, 10), ei((-.65, 0, .1), (.6, .3, .5), W, 10)])
    H1, H2 = (156, 106, 74), (186, 136, 94)
    bau('zaun_schnee', [kasten((-.85, .4, 0), (.09, .42, .09), H1), kasten((.85, .4, 0), (.09, .42, .09), H1), kasten((0, .56, 0), (.95, .07, .04), H2), kasten((0, .28, 0), (.95, .07, .04), H2), ei((-.85, .84, 0), (.15, .09, .15), W, 7), ei((.85, .84, 0), (.15, .09, .15), W, 7), ei((0, .65, 0), (.78, .06, .08), W, 7), ei((.1, .37, 0), (.6, .045, .07), WB, 7)])
    KO, KA = (62, 58, 82), (244, 146, 62)
    bau('schneemann', [kugel((0, .42, 0), .52, W, .95, 12), kugel((0, 1.08, 0), .38, W, .97, 12), kugel((0, 1.62, 0), .29, W, 1, 12)] + [kugel((0, .98 + .17 * k, .37 - .02 * abs(k - 1)), .045, KO, 1, 6) for k in range(3)] + augen(.1, 1.68, .27, .045, 'froh') + [ast((0, 1.6, .28), (0, 1.57, .58), .055, .012, KA, 6)] + mund(1.52, .28, .09)
        + [q for s in (-1, 1) for q in (ast((s * .34, 1.14, 0), (s * .82, 1.42, .1), .035, .025, HD, 5), ast((s * .68, 1.33, .07), (s * .86, 1.26, .14), .025, .015, HD, 4))] + [scheibe(1.3, .1, .31, .3, (226, 74, 82), None, 12), ast((.2, 1.32, .24), (.3, 1.0, .42), .07, .06, (226, 74, 82), 6), scheibe(1.84, .05, .34, .33, KO, None, 12), scheibe(1.88, .3, .22, .2, KO, None, 12), scheibe(1.9, .07, .225, .22, (226, 74, 82), None, 12)])
    def kristall(o, h, r, neig, f, g):
        o = np.array(o, float); s = o + np.array((neig[0], 1, neig[1])) * h; m = o + (s - o) * .68; return [ast(o, m, r, r * .8, f, 5), ast(m, s, r * .8, .02, g, 5)]
    E1, E2, E3 = (122, 198, 238), (190, 232, 252), (150, 216, 246)
    # Schneehaufen zum Hineinplumpsen: hoch, weich und mit einer Kuhle oben. Eisfels: Kristalle auf einem Sockel
    bau('schneehaufen', [ei((0, .1, 0), (1.32, .52, 1.2), W, 14), ei((-.28, .5, -.05), (.86, .46, .8), W, 12), ei((.42, .36, .2), (.7, .4, .62), WB, 12), ei((.06, .82, -.08), (.5, .28, .46), W, 10), ei((-.8, .12, .5), (.5, .26, .4), WB, 9), ei((.95, .1, -.25), (.45, .24, .42), W, 9)])
    L = [ei((0, .06, 0), (1.18, .24, 1.0), WB, 12), ei((.5, .1, .55), (.5, .2, .36), W, 9)]
    for o, h, r, n, a, b in (((0, 0, -.1), 2.3, .42, (.06, .02), E1, E2), ((-.55, 0, .08), 1.55, .33, (-.28, .05), E3, E2), ((.55, 0, 0), 1.75, .34, (.24, -.02), E1, E3), ((.18, 0, .5), 1.05, .26, (.1, .25), E3, E2), ((-.3, 0, .52), .8, .22, (-.2, .3), E1, E2)): L += kristall(o, h, r, n, a, b)
    bau('eisfels', L); bau('eiskristall', kristall((0, 0, 0), .8, .16, (.1, .05), E1, E2) + kristall((.2, 0, .06), .5, .12, (.3, .1), E3, E2) + kristall((-.18, 0, .04), .42, .1, (-.3, .1), E3, E2) + [ei((0, .02, .02), (.4, .1, .3), W, 8)])
    # Rutschrobbe: liegt auf dem Bauch, Pudelmütze, Schnurrbart. Verstaubt lila und grimmig, danach hell und froh
    for name, F, D, B, auge in (('robbe', (150, 134, 182), (122, 106, 156), (206, 194, 226), 'böse'), ('robbe_frei', (150, 176, 206), (118, 146, 182), (236, 242, 250), 'froh')):
        bau(name, [ei((0, .36, -.1), (.46, .36, .8), F, 14), ei((0, .27, .02), (.38, .26, .72), B, 12), ei((0, .66, .58), (.37, .35, .36), F, 14), ei((0, .55, .84), (.22, .15, .16), B, 10), kugel((0, .63, .99), .065, KO, .8, 7)] + [q for s in (-1, 1) for q in (ei((s * .52, .14, .18), (.3, .06, .17), D, 8), ei((s * .2, .2, -.92), (.17, .06, .26), D, 8))]
            + [ast((s * .1, .54, .95), (s * .38, .5 + .07 * k, .93), .012, .008, KO, 4) for s in (-1, 1) for k in (0, 1)] + augen(.16, .76, .87, .075, auge) + [scheibe(.88, .1, .31, .29, W, None, 12, 1, (0, 0, .52)), ei((0, 1.0, .5), (.28, .22, .28), (236, 92, 92), 10), kugel((0, 1.24, .48), .11, W, 1, 8)])
    # Schneewicht: kleiner Schneeball mit Mütze, Bart und Handschuhen, drei Mützenfarben
    WICHT = (('wicht_rot', (232, 80, 84), (196, 58, 72)), ('wicht_blau', (82, 150, 236), (60, 116, 204)), ('wicht_gelb', (250, 196, 74), (222, 156, 50)))
    for name, M, MD, auge in [(*q, 'böse') for q in WICHT] + [(q[0] + '_frei', *q[1:], 'froh') for q in WICHT]:
        bau(name, [kugel((0, .36, 0), .36, (222, 214, 240), .96, 14)] + [ei((s * .15, .05, .08), (.13, .08, .18), HD, 8) for s in (-1, 1)] + [ei((s * .38, .4, .1), (.11, .1, .12), MD, 8) for s in (-1, 1)]
            + augen(.12, .46, .31, .062, auge) + [ei((0, .29, .3), (.2, .16, .1), W, 9), ei((-.1, .24, .3), (.11, .13, .08), WB, 7), ei((.1, .24, .3), (.11, .13, .08), WB, 7), kugel((0, .38, .39), .055, (244, 150, 130), .9, 7)] + [scheibe(.58, .09, .325, .3, W, None, 12), scheibe(.65, .34, .28, .1, M, None, 10), kugel((0, 1.02, 0), .1, W, 1, 8)])
    bau('bein', [ast((0, .115 * k, 0), (0, .115 * k + .116, 0), .085, .083, (250, 246, 240) if k % 2 else (226, 84, 92), 8) for k in range(4)] + [ast((0, .4, 0), (0, .47, 0), .085, .08, (250, 246, 240), 7), ei((0, .52, .1), (.12, .1, .21), (112, 84, 70), 8)])
    bau('schneeball', [kugel((0, 0, 0), .24, W, 1, 10), kugel((.1, .08, .08), .15, WB, 1, 7), kugel((-.08, -.04, .1), .15, W, 1, 7)])
    # Riesenkugel, Radius 1: Beulen, Äste, eine Tanne, ein Zaunstück und eine Mütze kleben daran
    r = np.random.default_rng(5); L = [kugel((0, 0, 0), .97, W, 1, 22)]
    for k in range(46):
        y = 1 - 2 * (k + .5) / 46; w = k * 2.39996; c = math.sqrt(1 - y * y); q = np.array((math.cos(w) * c, y, math.sin(w) * c)); g = .13 + .1 * r.random(); L.append(kugel(q * (.98 - g * .45), g, (W, WB, WS)[k % 3], 1, 7))
        if k % 7 == 3: L += [ast(q * .9, q * 1.24, .03, .02, HD, 5), ast(q * 1.1, q * 1.18 + np.array((-q[2], .1, q[0])) * .12, .02, .012, HD, 4)]
        if k % 11 == 5: L += [ast(q * .9, q * 1.05, .035, .035, HD, 5), ast(q * 1.0, q * 1.32, .17, .02, T[1], 7)]
        if k in (14, 30): L += [kugel(q * .99, .12, (236, 92, 92), 1, 8), kugel(q * 1.12, .05, W, 1, 6)]
    bau('riesenkugel', L)
    # Fahnenstange mit Wimpel, zwei bilden ein Tor. Schanze: Schneerampe entlang z, hinten hoch
    RO = (240, 86, 88)
    bau('torstange', [scheibe(0, .14, .3, .22, W, None, 10), stamm(2.3, .07, .06, RO, 8), scheibe(.7, .28, .076, .074, W, None, 8), scheibe(1.4, .28, .072, .07, W, None, 8), kugel((0, 2.36, 0), .12, (255, 214, 92), 1, 8)])
    b, h, l = 1.75, .72, 1.5; P, N, C = [], [], []
    def flaeche(e, f):
        e = [np.array(q, float) for q in e]; n = np.cross(e[1] - e[0], e[2] - e[0]); n = n / np.linalg.norm(n)
        for q in ((0, 1, 2, 0, 2, 3) if len(e) > 3 else (0, 1, 2)): P.append(e[q]); N.append(n); C.append((*f, 255))
    for k in range(5):
        z0, z1 = -l + 2 * l * k / 5, -l + 2 * l * (k + 1) / 5; y0, y1 = h * (k / 5) ** 1.5, h * ((k + 1) / 5) ** 1.5; f = WB if k % 2 else W
        flaeche([(-b, y0, z0), (-b, y1, z1), (b, y1, z1), (b, y0, z0)], f)
        for s in (-1, 1): e = [(s * b, 0, z0), (s * b, 0, z1), (s * b, y1, z1), (s * b, y0, z0)]; flaeche(e[::-1] if s > 0 else e, WS)
    flaeche([(b, 0, l), (b, h, l), (-b, h, l), (-b, 0, l)], WS)
    pf = [ast((s * .5, .06 + h * .22 + .03 * q, -.2 + .5 * q), (0, .06 + h * .3 + .1 * q, .15 + .5 * q), .07, .07, (255, 172, 70), 6) for s in (-1, 1) for q in (0, 1)]
    bau('schanze', [(P, N, C)] + pf + [ast((s * b, 0, l), (s * b, 1.25, l), .06, .05, RO, 6) for s in (-1, 1)] + [kugel((s * b, 1.3, l), .11, (255, 214, 92), 1, 7) for s in (-1, 1)])
    # Jeder fährt auf etwas anderem: Runa auf dem Schild, Pimm auf dem Zauberbuch, Finn auf Omas Backblech, Tamo im Baumstamm
    GO, GR, BL = (250, 204, 84), (176, 184, 204), (86, 128, 214)
    bau('schlitten_runa', [ei((0, .16, 0), (.68, .13, .92), BL, 16), ei((0, .2, 0), (.6, .125, .83), (112, 158, 236), 16), ei((0, .24, 0), (.13, .12, .74), GO, 8), ei((0, .24, 0), (.53, .12, .13), GO, 8), kugel((0, .3, .66), .12, GO, .8, 8), ast((-.24, .3, .74), (.24, .3, .74), .04, .04, HD, 5)])
    SE = (250, 240, 214)
    bau('schlitten_pimm', [kasten((0, .08, 0), (.66, .05, .86), (134, 84, 188)), kasten((0, .2, 0), (.6, .09, .8), SE), kasten((0, .31, 0), (.66, .035, .86), (156, 104, 212)), kasten((-.64, .2, 0), (.05, .14, .86), (112, 66, 164)), zacken((0, .36, .62), .16, .5, .05, GO), ast((.3, .2, .8), (.36, .08, 1.12), .05, .04, RO, 5)] + [kugel((s * .54, .35, z), .07, GO, .7, 6) for s in (-1, 1) for z in (-.74, .74)])
    bau('schlitten_finn', [kasten((0, .1, 0), (.6, .03, .86), GR), kasten((-.6, .17, 0), (.035, .1, .86), (150, 158, 180)), kasten((.6, .17, 0), (.035, .1, .86), (150, 158, 180)), kasten((0, .17, -.86), (.6, .1, .035), (150, 158, 180)), kasten((0, .17, .86), (.6, .1, .035), (150, 158, 180)), ei((.36, .18, .62), (.14, .05, .14), (226, 168, 96), 8), ei((-.34, .18, .6), (.13, .05, .13), (214, 150, 84), 8), ast((-.4, .28, .88), (.4, .28, .88), .04, .04, HD, 5)])
    BO = (150, 104, 72)
    KN, KD = (255, 246, 228), (226, 206, 184)  # Klapper: zwei große Knochen als Kufen, darauf eine Kiste mit Schal
    bau('schlitten_klapper', [t for v in (-1, 1) for t in [ast((v * .42, .12, -.86), (v * .42, .12, .92), .09, .09, KN, 7)] + [kugel((v * .42 + q * .09, .12, z), .12, KN, 1, 7) for q in (-1, 1) for z in (-.92, 1.0)]] + [ast((-.42, .12, z), (.42, .12, z), .06, .06, KD, 6) for z in (-.5, .1, .6)] + [kasten((0, .27, -.06), (.52, .05, .72), (72, 206, 204)), kasten((0, .38, -.74), (.52, .12, .05), (34, 140, 160)), kasten((-.5, .36, -.06), (.05, .1, .72), (34, 140, 160)), kasten((.5, .36, -.06), (.05, .1, .72), (34, 140, 160)), ei((0, .5, .86), (.2, .17, .16), KN, 9)] + [ei((v * .08, .52, 1.0), (.05, .06, .03), (52, 40, 66), 6) for v in (-1, 1)])
    bau('schlitten_tamo', [ei((0, .2, 0), (.56, .24, .96), BO, 14), ei((0, .32, -.02), (.4, .16, .74), (222, 178, 124), 12), scheibe(-.05, .08, .22, .2, (222, 178, 124), (190, 142, 96), 10, 1, (0, .1, .0)), ast((0, .3, .88), (0, .62, 1.06), .1, .08, BO, 7), kugel((0, .74, 1.08), .17, BO, 1, 9)] + [kugel((s * .13, .88, 1.05), .07, BO, 1, 7) for s in (-1, 1)] + [kugel((s * .06, .78, 1.23), .025, KO, 1, 5) for s in (-1, 1)] + [kugel((0, .71, 1.25), .04, KO, .8, 6)])

def licht():
    """3-2 Trag das Licht: Funkel das Flämmchen, Feuerschalen, Dorffeuer, Eiswand, Glöckchen"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    O, G, H, W = (255, 132, 48), (255, 190, 64), (255, 236, 140), (244, 249, 255)
    def flamme(r, h, f, m=(0, 0, 0), neig=0, n=14, k=8):  # Tropfen mit Zipfel, unten rund
        def ring(u): return r * (math.sin(math.pi * min(1, u * 1.25) ** .8 * .5) if u < .34 else math.cos(((u - .34) / .66) ** .82 * math.pi / 2) ** .92), h * u, neig * u * u
        P, N, C = [], [], []
        def pt(i, j): a, y, x = ring(i / k); w = 2 * math.pi * j / n; return np.array((m[0] + x + a * math.sin(w), m[1] + y, m[2] + a * math.cos(w)))
        mitte = lambda q: np.array((m[0] + neig * ((q[1] - m[1]) / h) ** 2, q[1] - r * .22, m[2]))
        for i in range(k):
            for j in range(n):
                a, b, c, d = pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j)
                for t in ((a, b, c), (a, c, d)):
                    P += t; N += [(q - mitte(q)) / max(1e-6, np.linalg.norm(q - mitte(q))) for q in t]; C += [f + (255,)] * 3
        return P, N, C
    # Funkel: rundes Feuerkind mit Zipfel, zwei Flammenärmchen
    def funkel(name, auge, mu): bau(name, [flamme(.42, 1.12, O, neig=-.12), flamme(.33, .74, G, (0, .03, .13), -.05), ei((0, .3, .3), (.24, .2, .17), H, 10), flamme(.13, .42, O, (.34, .3, 0), .2, 8, 5), flamme(.13, .42, O, (-.34, .3, 0), -.2, 8, 5)] + augen(.125, .47, .44, .085, auge) + mu)
    funkel('funkel', '', mund(.3, .47, .1)); funkel('funkel_matt', 'müde', [ei((0, .27, .47), (.05, .035, .03), (92, 40, 58), 8)])
    bau('flamme', [flamme(.34, 1.0, O, neig=.1), flamme(.23, .66, G, (0, .02, .13), .05), flamme(.13, .38, H, (0, .02, .24))])
    HO, HD, ST, SD, GO = (150, 104, 74), (112, 76, 58), (150, 158, 184), (118, 126, 156), (255, 206, 84)
    def schale(r, h): return [ast((math.sin(w) * r * .95, 0, math.cos(w) * r * .95), (math.sin(w) * r * .25, h, math.cos(w) * r * .25), .06, .05, SD, 6) for w in (.5, 2.6, 4.7)] + [scheibe(h - .06, .3, r * .5, r, ST, (74, 60, 78), 14), scheibe(h + .2, .08, r * 1.05, r * 1.05, SD, (74, 60, 78), 14)]
    kohle = lambda r, y, k: [kugel((math.sin(i * 2.4) * r * .62 * (i / k) ** .5, y, math.cos(i * 2.4) * r * .62 * (i / k) ** .5), .13, ((92, 74, 88), (72, 58, 74))[i % 2], .7, 6) for i in range(k)]
    bau('feuerschale', schale(.52, .62) + kohle(.52, .88, 7) + [ei((.24, .92, -.18), (.24, .09, .2), W, 7), ei((-.42, .02, .2), (.4, .1, .34), W, 8), ei((.4, .02, -.1), (.34, .09, .3), W, 8)])
    def rund(L, n, r, y, g, f): return L + [ei((math.sin(w) * r, y, math.cos(w) * r), (g * (1 + .16 * math.sin(i * 5)), g * .74, g * .9), f[i % len(f)], 8) for i in range(n) for w in (2 * math.pi * i / n,)]
    scheit = [ast((math.sin(w) * .95, .16, math.cos(w) * .95), (math.sin(w) * .1, 1.05, math.cos(w) * .1), .13, .1, (HO, HD)[i % 2], 8) for i in range(7) for w in (i * .897,)]
    bau('feuerstelle', rund([scheibe(0, .12, 1.25, 1.2, (84, 72, 92), None, 18)] + scheit, 12, 1.22, .16, .3, (ST, SD, (170, 178, 200))) + [ei((math.sin(w) * 1.24, .37, math.cos(w) * 1.24), (.22, .07, .18), W, 7) for w in (.3, 1.9, 2.7, 4.4, 5.3)])
    # Eiswand: ein Meter breites Stück, wird nebeneinander gestellt
    E1, E2, E3 = (122, 198, 238), (196, 234, 252), (150, 216, 246)
    def zapfen(o, h, r, nx, nz, f, g): o = np.array(o, float); s = o + np.array((nx, 1, nz)) * h; m = o + (s - o) * .7; return [ast(o, m, r, r * .86, f, 6), ast(m, s, r * .86, .03, g, 6)]
    bau('eiswand', zapfen((0, 0, -.32), 2.5, .4, .04, .03, E1, E2) + zapfen((.12, 0, .32), 2.0, .38, .08, .06, E3, E2) + zapfen((-.4, 0, .06), 1.4, .3, -.16, .02, E1, E3) + [ei((.1, .04, 0), (.75, .22, .62), W, 9)])
    # Glöckchen an einem Bogen, dazu der Eisblock drum herum
    bogen = [ast((-.42, 0, 0), (-.42, 1.15, 0), .07, .06, HO, 6), ast((.42, 0, 0), (.42, 1.15, 0), .07, .06, HO, 6), ast((-.54, 1.2, 0), (.54, 1.2, 0), .075, .075, HD, 6), ei((0, 1.29, 0), (.52, .09, .15), W, 8), ei((-.42, .02, .05), (.26, .1, .22), W, 7), ei((.42, .02, .05), (.26, .1, .22), W, 7)]
    bau('glockenbogen', bogen); bau('gloeckchen', [kugel((0, -.06, 0), .07, (232, 80, 84), 1, 8), scheibe(-.3, .24, .2, .13, GO, None, 14), kugel((0, -.1, 0), .14, GO, .9, 12), scheibe(-.37, .09, .27, .2, GO, None, 14), kugel((0, -.42, 0), .08, (214, 150, 60), 1, 8), ei((-.11, .04, .06), (.12, .07, .05), (232, 80, 84), 7), ei((.11, .04, .06), (.12, .07, .05), (232, 80, 84), 7)])
    bau('eisblock', [ast((0, .3, 0), (0, .95, 0), .44, .36, E2, 6), ast((-.26, .16, .14), (-.34, .62, .2), .2, .05, E3, 6), ast((.28, .16, .1), (.4, .56, .14), .18, .05, E1, 6)])

def rollen():
    """3-3 Die große Kugel: Mauer der Wichte, Kugel zum Rollen, Pudelmütze, Oberwicht mit Sprachrohr, Brocken"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    W, WB, WS, HO, HD, KO = (244, 249, 255), (214, 230, 248), (180, 206, 238), (176, 120, 78), (128, 84, 58), (62, 58, 82)
    # Mauerstück, zwei Meter breit entlang z, ein Meter hoch je Lage. Unten Blöcke, oben Zinnen
    def block(m, g, f): return [kasten(m, g, f), kasten((m[0], m[1] + g[1], m[2]), (g[0] * .88, .05, g[2] * .9), W)]
    lage = lambda v: sum((block((.03 * ((k + v) % 2), .48, -.67 + .67 * k + (.22 if v else 0) - (.1 if v else 0)), (.56, .46, .31), (WS, WB, (198, 218, 244))[(k + v) % 3]) for k in range(3)), [])
    bau('mauer_lage', lage(0)); bau('mauer_lage2', lage(1))
    bau('mauer_zinne', block((0, .34, -.5), (.5, .34, .36), WB) + block((0, .34, .55), (.5, .34, .3), WS) + [ei((0, .04, 0), (.62, .12, 1.02), W, 10)])
    # Die Kugel zum Rollen: hell mit Beulen und Tannennadeln, Radius 1
    r = np.random.default_rng(8); L = [kugel((0, 0, 0), .97, W, 1, 22)]
    for k in range(40):
        y = 1 - 2 * (k + .5) / 40; w = k * 2.39996; c = math.sqrt(1 - y * y); q = np.array((math.cos(w) * c, y, math.sin(w) * c)); g = .15 + .12 * r.random(); L.append(kugel(q * (.97 - g * .5), g, (W, WB, WS, WB)[k % 4], 1, 7))
        if k % 8 == 3: L += [ast(q * .9, q * 1.16, .03, .015, HD, 5)]
    bau('rollkugel', L)
    # Mütze zum Einsammeln: Pudelmütze mit Streifen
    R, RD = (236, 84, 90), (200, 56, 74)
    bau('muetze', [scheibe(0, .16, .36, .36, W, None, 14), scheibe(.14, .16, .33, .29, R, None, 14), scheibe(.29, .12, .29, .22, W, None, 14), scheibe(.4, .2, .22, .06, R, None, 12), kugel((0, .66, 0), .14, W, 1, 10)])
    # Der oberste Wicht hat das Sagen: großer Schnauzbart, hohe Mütze mit Stern und ein Sprachrohr
    GO, LI, LD = (255, 206, 84), (150, 92, 200), (116, 66, 164)
    for name, auge in (('oberwicht', 'böse'), ('oberwicht_frei', 'froh')):
        bau(name, [kugel((0, .4, 0), .42, (222, 214, 240), .96, 14)] + [ei((s * .17, .05, .08), (.14, .08, .19), HD, 8) for s in (-1, 1)] + [ei((s * .44, .46, .12), (.12, .11, .13), LD, 8) for s in (-1, 1)] + augen(.14, .54, .35, .07, auge)
            + [ei((s * .15, .34, .36), (.2, .08, .09), W, 9) for s in (-1, 1)] + [ei((s * .33, .39, .33), (.09, .06, .06), WB, 7) for s in (-1, 1)] + [ei((0, .22, .32), (.2, .14, .11), W, 9), kugel((0, .43, .44), .065, (244, 150, 130), .9, 7)]
            + [scheibe(.66, .11, .38, .35, W, None, 14), scheibe(.75, .34, .33, .22, LI, None, 12), scheibe(1.07, .3, .22, .07, LD, None, 12), zacken((0, .92, .29), .13, .5, .05, GO), kugel((0, 1.42, 0), .12, GO, 1, 8)]
            + [ast((.46, .5, .16), (.62, .56, .5), .05, .19, GO, 10)])
    # Brocken, wenn eine Mauer bricht
    bau('schneebrocken', [kasten((0, 0, 0), (.3, .24, .26), WB), ei((.05, .2, 0), (.26, .1, .22), W, 7), kugel((-.2, -.1, .15), .16, WS, 1, 6)])

def schlacht():
    """3-4 Zwei Wege: Schlucht (Stück 6,1 m und zwei Enden), Eistor, Zielscheibe, Schneeburg, Schneemann mit Schal, goldene Flocke"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    W, WB, WS, HO, HD, KO = (244, 249, 255), (214, 230, 248), (180, 206, 238), (176, 120, 78), (128, 84, 58), (62, 58, 82)
    EI, EH, ED, GO, R, RD = (150, 206, 246), (206, 236, 255), (104, 160, 226), (255, 206, 84), (236, 84, 90), (200, 56, 74)
    # Die Schlucht liegt flach auf dem Boden. Die Tiefe ist gemalt: hinten die helle Eiswand, davor wird es dunkel
    T, LG = 2.4, 6.1
    ST = [(-1.0, (206, 230, 252)), (-.9, (150, 192, 236)), (-.66, (104, 142, 210)), (-.36, (66, 84, 160)), (-.02, (40, 42, 104)), (.6, (28, 26, 74)), (1.0, (38, 40, 100))]
    def farbig(p, f): return np.array(p, float), (0, 1, 0), tuple(int(q) for q in f) + (255,)
    def netz2(xy, nx):  # xy(k, z) -> Punkt, z von -1 bis 1
        D = []
        for k in range(nx):
            for (z0, f0), (z1, f1) in zip(ST, ST[1:]):
                z = .86 + .14 * math.sin(k * 2.1); a, b, c, d = farbig(xy(k, z0), np.array(f0) * z), farbig(xy(k + 1, z0), np.array(f0) * z), farbig(xy(k + 1, z1), np.array(f1) * z), farbig(xy(k, z1), np.array(f1) * z)
                D += [a, d, c, a, c, b]
        return [q[0] for q in D], [q[1] for q in D], [q[2] for q in D]
    r = np.random.default_rng(34)
    def rand(m, w): return [ei((m[0], .02, m[1]), (.42 + .1 * r.random(), .13 + .06 * r.random(), .26 + .06 * r.random()), (W, WB)[int(r.random() < .3)], 8)]
    L = [netz2(lambda k, z: (LG * k / 14, .03, z * (T + .06 * math.sin(2 * math.pi * k / 7))), 14)]
    for k in range(9):
        for s in (-1, 1): L += rand((LG * (k + .5) / 9, s * (T + .1)), 0)
        x = LG * (k + .3) / 9; L += [ast((x, .05, -T + .16), (x + .03, .05, -T + .5 + .35 * r.random()), .07, .015, EH, 5)]  # Eiszapfen an der hinteren Kante
    bau('schlucht', L)
    for name, v in (('schlucht_links', -1), ('schlucht_rechts', 1)):
        def halb(k, z): h = math.sqrt(max(0, 1 - z * z)); return (v * T * h * k / 8, .03, z * T)
        P, N, C = netz2(halb, 8)
        if v < 0: P = [P[q + (0, 2, 1)[q2]] for q in range(0, len(P), 3) for q2 in range(3)]; C = [C[q + (0, 2, 1)[q2]] for q in range(0, len(C), 3) for q2 in range(3)]
        L = [(P, N, C)]
        for k in range(11): w = -math.pi / 2 + math.pi * (k + .5) / 11; L += rand((v * math.cos(w) * (T + .1), math.sin(w) * (T + .1)), w)
        bau(name, L)
    # Eistor: Balken und Eiszapfen, sechs Meter breit entlang z, versinkt beim Öffnen im Boden
    L = [ast((0, 0, z), (0, 2.5, z), .24, .2, HO, 9) for z in (.2, 3.1, 6.0)] + [ei((0, 2.62, z), (.36, .2, .36), W, 10) for z in (.2, 3.1, 6.0)]
    L += [kasten((0, 2.15, 3.1), (.14, .13, 3.0), HD), ei((0, 2.32, 1.65), (.22, .1, 1.3), W, 10), ei((0, 2.32, 4.55), (.22, .1, 1.3), W, 10), kasten((0, .5, 3.1), (.11, .1, 3.0), HD)]
    L += [ast((0, .02, z), (0, 2.0, z), .17, .1, (EI, EH, ED)[k % 3], 6) for k, z in enumerate(np.concatenate([np.linspace(.65, 2.65, 5), np.linspace(3.55, 5.55, 5)]))]
    bau('eistor', L)
    # Zielscheibe: Ringe schauen schräg nach oben, hinten Holz. Dreht sich um ihre Mitte
    def kippe(L, w): c, s = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s, p[1] * s + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    ringe = [scheibe(-.1, .12, .96, .96, HO, HD, 26), scheibe(.02, .04, .9, .9, R, None, 26), scheibe(.05, .03, .68, .68, W, None, 24), scheibe(.07, .03, .46, .46, R, None, 20), scheibe(.09, .04, .24, .24, GO, None, 16)]
    bau('zielscheibe', kippe(ringe, math.radians(48)))
    bau('zielpfahl', [ast((0, 0, -.1), (0, 1.35, -.1), .14, .11, HO, 8), ei((0, .06, -.1), (.5, .16, .42), W, 10)])
    # Schneeburg: Halbrund aus Schneeklötzen, offen zur Schlucht (+z)
    L = []
    for h, (rr, n) in enumerate(((.98, 7), (.94, 6))):
        for k in range(n):
            w = math.pi * (1 + (k + .5) / n) if h == 0 else math.pi * (1 + (k + 1) / (n + 1)); m = (math.cos(w) * rr, .28 + .46 * h, math.sin(w) * rr)
            L += [kasten(m, (.17, .23, .25), (WB, W, WS)[(k + h) % 3], -w), ei((m[0], m[1] + .22, m[2]), (.24, .08, .24), W, 7)]
    L += [ast((-.86, .7, -.5), (-.86, 1.75, -.5), .045, .035, HO, 6), kasten((-.6, 1.55, -.5), (.26, .15, .025), R), kugel((-.86, 1.78, -.5), .07, GO, 1, 7)]
    bau('schneeburg', L)
    # Schneemann: Der Held steckt darin. Der Schal trägt seine Spielerfarbe
    L = [kugel((0, .52, 0), .66, W, .92, 16), kugel((0, 1.3, 0), .5, W, .95, 14), kugel((0, 1.95, 0), .4, W, .98, 14), ast((0, 1.93, .36), (0, 1.88, .74), .085, .015, (255, 150, 60), 8)]
    L += [kugel((s * .15, 2.06, .34), .06, KO, 1, 7) for s in (-1, 1)] + [kugel((math.sin(a) * .25, 1.88 - .13 * math.cos(a), .34 - .03 * abs(a)), .035, KO, 1, 5) for a in (-.7, -.25, .25, .7)] + [kugel((0, 1.1 + .22 * k, .47), .055, KO, 1, 6) for k in range(3)]
    L += [ast((s * .42, 1.38, 0), (s * .98, 1.72, .1), .05, .035, HD, 5) for s in (-1, 1)] + [ast((s * .82, 1.62, .07), (s * .86, 1.86, .1), .03, .02, HD, 5) for s in (-1, 1)]
    bau('schneeheld', L)
    bau('schal', [ast((math.cos(a) * .36, 1.62, math.sin(a) * .36), (math.cos(b) * .36, 1.62, math.sin(b) * .36), .11, .11, W, 6) for k in range(10) for a, b in ((2 * math.pi * k / 10, 2 * math.pi * (k + 1) / 10),)] + [kasten((.24, 1.36, .44), (.1, .26, .05), W)])
    # Goldene Flocke zum Einsammeln
    L = []; G2 = (255, 232, 150)
    for k in range(6):
        w = k * math.pi / 3; c, s = math.cos(w), math.sin(w); q = lambda a, b: (a * c - b * s, a * s + b * c, 0)
        L += [ast((0, 0, 0), q(.52, 0), .065, .05, GO, 6)] + [ast(q(.3, 0), q(.44, v * .16), .045, .03, G2, 5) for v in (-1, 1)]
    bau('flocke', L + [kugel((0, 0, 0), .13, G2, 1, 8)])

def yeti():
    """3-5 Der Brummelyeti: Rumpf, Arm, Fuß, Schneekruste, eingerollt als Kugel, Eiszapfen, Klangplatte, große Glocke, Glockenspiel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    FE, FD, FH, GE, GD, HO, HD = (232, 240, 254), (196, 212, 240), (248, 252, 255), (150, 200, 240), (112, 164, 218), (250, 226, 170), (214, 178, 116)
    W, WB, LILA, KO, GO, GG = (244, 249, 255), (214, 230, 248), (188, 160, 230), (52, 44, 74), (255, 206, 84), (216, 158, 56)
    def fell(m, g, reihen, n, lang, saat, vorn=1):  # Zotteln: Reihen von Büscheln, hängen nach unten. vorn 0: das Gesicht bleibt frei
        r = np.random.default_rng(saat); L = []
        for q in range(reihen):
            h = .72 - 1.42 * q / max(1, reihen - 1); rr = math.sqrt(max(.08, 1 - h * h))
            for k in range(n):
                w = 2 * math.pi * (k + .5 * (q % 2)) / n + r.uniform(-.08, .08); d = np.array((math.sin(w) * rr, h, math.cos(w) * rr))
                if not vorn and d[2] > .42 and h > -.1: continue
                o = np.array(m) + d * g * .93; L.append(ast(o + (0, .1, 0), o + d * (lang * .55, 0, lang * .55) + (0, -lang, 0), .17, .02, (FE, FD, FH)[int(r.integers(3))], 5))
        return L
    def kopf(art, y=1.95):  # Gesicht, Hörnchen
        L = [ei((0, y - .12, .62), (.5, .42, .3), GE, 14), ei((0, y - .2, .9), (.17, .12, .1), GD, 9)]
        for v in (-1, 1): L += [ast((v * .52, y + .42, 0), (v * .82, y + .78, .02), .13, .1, HO, 7), ast((v * .82, y + .78, .02), (v * .78, y + 1.1, .06), .1, .02, HD, 7), ei((v * .2, y + .2, .74), (.23, .09, .14), FE if art else FD, 8)]
        if art: L += [ei((v * .36, y - .2, .82), (.1, .06, .05), (246, 160, 170), 7) for v in (-1, 1)]
        return L + augen(.2, y + .02, .88, .115, 'froh' if art else 'böse') + (mund(y - .36, .86, .2) if art else [ei((0, y - .38, .84), (.2, .1, .08), KO, 10)] + [ast((v * .11, y - .33, .92), (v * .11, y - .43, .93), .035, .01, FH, 5) for v in (-1, 1)])
    koerper = [ei((0, 1.25, 0), (.98, 1.12, .84), FE, 18), ei((0, .92, .3), (.66, .66, .62), FH, 14), ei((0, 2.0, .06), (.74, .62, .66), FE, 16)]
    koerper += fell((0, 1.2, 0), np.array((.98, 1.08, .84)), 5, 13, .42, 5) + fell((0, 2.0, .05), np.array((.74, .6, .66)), 3, 10, .3, 7, 0) + [ast((v * .12, 2.55, .05), (v * .3, 2.86, -.05), .13, .02, FH, 5) for v in (-1, 0, 1)]
    bau('yeti_rumpf', koerper + kopf(0)); bau('yeti_froh', koerper + kopf(1))
    arm = [ast((0, 0, 0), (0, -.72, .06), .3, .32, FE, 10), kugel((0, 0, 0), .32, FE, 1, 10), ei((0, -1.0, .1), (.42, .38, .4), FE, 12), ei((0, -1.12, .26), (.27, .22, .26), GE, 10)] + [kugel((x, -1.3, .34), .13, GE, 1, 8) for x in (-.2, 0, .2)]
    arm += [ast((math.sin(w) * .28, -.3 - .3 * (k % 2), math.cos(w) * .28), (math.sin(w) * .42, -.72 - .3 * (k % 2), math.cos(w) * .42), .14, .02, (FE, FD, FH)[k % 3], 5) for k in range(10) for w in (k * .628,)]
    bau('yeti_arm', arm)
    bau('yeti_fuss', [ei((0, .2, .12), (.36, .24, .5), FE, 11)] + [kugel((x, .13, .56), .13, GE, .9, 8) for x in (-.2, 0, .2)])
    # Schneekruste: Hauben und Klumpen mit etwas Staub, der Nullpunkt liegt unten in der Mitte
    z = np.random.default_rng(12); L = [ei((0, 2.62, -.02), (.62, .24, .56), W, 12), ei((-.72, 1.98, 0), (.42, .26, .42), W, 10), ei((.72, 1.98, 0), (.42, .26, .42), W, 10), ei((0, 1.5, -.62), (.8, .8, .5), WB, 12)]
    for k in range(13): w = 1.1 + k * .36; h = z.uniform(.4, 1.7); q = z.uniform(.2, .36); L.append(ei((math.sin(w) * .98, h, math.cos(w) * .84), (q, q * .8, q), LILA if k % 4 == 1 else (W, WB)[k % 2], 8))
    bau('yeti_schnee', L)
    # Eingerollt: Kugel mit Radius 1 um den Nullpunkt, Gesicht, Hände und Füße schauen heraus
    L = [kugel((0, 0, 0), .97, W, 1, 22)]
    for k in range(34):
        y = 1 - 2 * (k + .5) / 34; r = math.sqrt(1 - y * y); w = k * 2.4; d = np.array((math.sin(w) * r, y, math.cos(w) * r))
        if d[2] > .6 and abs(d[1]) < .7: continue
        g = z.uniform(.13, .25); L.append(kugel(d * .9, g, LILA if k % 9 == 4 else (WB, W, FD)[k % 3], 1, 7))
    P = kopf(0, 0); L += [([(np.array(p) * .86 + (0, .1, .32)) for p in q[0]], q[1], q[2]) for q in P]
    L += [kugel((v * .8, -.32, .5), .24, FE, 1, 9) for v in (-1, 1)] + [kugel((v * .9 + x, -.36, .68), .085, GE, 1, 6) for v in (-1, 1) for x in (-.1, .06)] + [ei((v * .36, -.86, .42), (.22, .2, .28), FE, 9) for v in (-1, 1)] + [kugel((v * .36 + x, -.92, .66), .08, GE, 1, 6) for v in (-1, 1) for x in (-.11, .02, .15)]
    bau('yeti_kugel', L)
    E1, E2 = (142, 206, 244), (208, 240, 255)
    bau('zapfen', [ast((0, 1.5, 0), (.02, .7, 0), .34, .22, E2, 7), ast((.02, .7, 0), (0, 0, 0), .22, .015, E1, 7), ast((.2, 1.5, .1), (.24, .8, .12), .15, .02, E1, 6), ast((-.2, 1.5, -.06), (-.25, .95, -.05), .14, .02, E2, 6), ei((0, 1.52, 0), (.44, .13, .42), W, 9)])
    # Klangplatte: der Rand bleibt, die Platte wird im Spiel gefärbt
    H1, H2, H3 = (176, 120, 78), (206, 150, 96), (128, 84, 58)
    bau('klangrand', [scheibe(0, .1, 1.16, 1.12, H3, H1, 28), ei((-.95, .06, .62), (.26, .09, .2), W, 7), ei((1.0, .06, -.52), (.24, .09, .22), W, 7)])
    bau('klangplatte', [scheibe(.1, .1, .96, .9, (226, 228, 236), (255, 255, 255), 28), scheibe(.2, .03, .56, .52, (214, 216, 226), (240, 240, 246), 22), kugel((0, .22, 0), .1, (255, 255, 255), .6, 8)])
    # Die große Glocke hängt im Nullpunkt, dazu ihr Gestell
    prof = [(-.1, .3), (-.32, .62), (-.75, .74), (-1.25, .86), (-1.6, 1.08), (-1.78, 1.24)]
    L = [scheibe(b[0], a[0] - b[0], b[1], a[1], GO, None, 20) for a, b in zip(prof, prof[1:])] + [kugel((0, -.12, 0), .32, GO, .7, 12), scheibe(-1.86, .12, 1.28, 1.28, GG, None, 20), scheibe(-.84, .07, .78, .78, GG, None, 20), kugel((0, -1.92, 0), .27, GG, 1, 10), ast((0, .1, 0), (0, -.1, 0), .1, .12, H3, 7)] + [zacken((0, -1.25, .9), .24, .5, .05, (255, 236, 150))]
    bau('glocke_gross', L)
    L = [ast((v * 1.9, 0, .1), (v * 1.62, 3.3, 0), .2, .17, H1, 9) for v in (-1, 1)] + [ast((v * 1.86, 1.0, .06), (v * .9, 3.2, 0), .1, .1, H3, 7) for v in (-1, 1)] + [ast((-2.1, 3.3, 0), (2.1, 3.3, 0), .2, .2, H2, 9), ei((0, 3.55, 0), (2.0, .2, .36), W, 12), ei((-1.95, .08, .3), (.6, .24, .5), W, 9), ei((1.95, .08, .3), (.6, .24, .5), W, 9)] + [kugel((v * 2.12, 3.3, 0), .24, GO, 1, 9) for v in (-1, 1)]
    bau('glockenstuhl', L)
    # Glockenspiel zum Verschenken: bunte Stäbe auf einem Brettchen, zwei Klöppel
    BU = [(236, 84, 90), (255, 150, 60), (255, 214, 80), (120, 204, 104), (80, 200, 196), (92, 148, 240), (160, 120, 230), (246, 140, 196)]
    L = [kasten((0, .16, v * .3), (.78, .06, .05), H3) for v in (-1, 1)] + [kasten((-.7 + .2 * k, .25, 0), (.085, .035, .56 - .035 * k), BU[k]) for k in range(8)] + [ast((v * .5, .36, .5), (v * .1, .5, -.1), .03, .03, H2, 6) for v in (-1, 1)] + [kugel((v * .1, .5, -.1), .09, (236, 84, 90), 1, 8) for v in (-1, 1)]
    bau('glockenspiel', [([np.array(((p[0]), p[1] * math.cos(.5) - p[2] * math.sin(.5) + .3, p[1] * math.sin(.5) + p[2] * math.cos(.5))) for p in q[0]], q[1], q[2]) for q in L])

def fahrt():
    """Hindernisse für die Karrenfahrt: hoher Fels, Baumstamm quer über den Weg, dicker Stern, Rampe."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    F1, F2, F3, LILA, HO, HI, GO = (150, 146, 172), (178, 174, 198), (122, 116, 146), (190, 160, 232), (150, 100, 64), (232, 192, 134), (255, 208, 76)
    def brocken(m, r, f, k):
        P, N, C = kugel((0, 0, 0), 1, f, 1, 8); z = np.random.default_rng(k); q = {}
        return [np.array(p) * r * q.setdefault(tuple(np.round(p, 3)), z.uniform(.86, 1.1)) + m for p in P], N, C
    bau('fels', [brocken((0, .75, 0), (.85, 1.15, .8), F1, 2), brocken((.55, .4, .35), (.5, .6, .5), F2, 4), brocken((-.55, .35, .3), (.45, .5, .45), F3, 6), brocken((.1, 1.75, -.1), (.5, .45, .45), F2, 9), ei((.05, 2.08, -.05), (.42, .16, .38), LILA, 9), ei((.6, .92, .4), (.3, .1, .28), LILA, 7)])
    # Stamm liegt entlang x, 10,4 m lang, mit Ringen, Aststummeln und Moos
    L = [ast((-5.2, .42, 0), (5.2, .42, 0), .42, .38, HO, 11)] + [ast((s * 5.18, .42, 0), (s * 5.3, .42, 0), .34, .34, HI, 11) for s in (-1, 1)] + [ast((s * 5.29, .42, 0), (s * 5.34, .42, 0), .17, .17, (206, 158, 104), 9) for s in (-1, 1)]
    for x, w, g in ((-3.6, .5, .5), (-1.1, -.6, .4), (1.7, .7, .55), (3.9, -.4, .45)): L += [ast((x, .55, 0), (x + .15, .55 + g, w * .7), .12, .09, HO, 6), ei((x + .16, .6 + g, w * .74), (.13, .07, .13), HI, 6)]
    L += [ei((x, .8, .02), (.6, .1, .28), (134, 190, 98), 8) for x in (-2.5, .4, 2.9)] + [ei((x, .78, .1), (.4, .09, .24), LILA, 7) for x in (-4.4, 4.6, 1.2)]
    bau('stammquer', L)
    # Stern: dick, rundlich, steht aufrecht
    P, N, C = [], [], []; e = [(math.sin(k * math.pi / 5) * (1 if k % 2 == 0 else .52) * .62, math.cos(k * math.pi / 5) * (1 if k % 2 == 0 else .52) * .62) for k in range(10)]
    for s in (1, -1):
        for k in range(10):
            a, b = e[k], e[(k + 1) % 10]; d = [np.array((0, 0, .24 * s)), np.array((*a, 0)), np.array((*b, 0))]
            if s > 0: d = [d[0], d[2], d[1]]
            n = np.cross(d[1] - d[0], d[2] - d[0]); n = n / np.linalg.norm(n); n = n if n[2] * s > 0 else -n
            P += d; N += [n] * 3; C += [(255, 236, 150, 255) if k % 2 else (*GO, 255)] * 3
    bau('sterngross', [(P, N, C)])
    # Rampe: steigt nach +z an
    L = []
    for k in range(9): f = k / 8; L.append(kasten((0, .12 + 1.25 * f * f, -2.4 + 4.8 * f), (2.5, .09, .33), (HI, HO)[k % 2]))
    L += [ast((s * 2.3, 0, z), (s * 2.3, h, z), .12, .1, HO, 7) for s in (-1, 1) for z, h in ((.6, .6), (2.3, 1.4))] + [kugel((s * 2.3, 1.62, 2.3), .2, (226, 84, 84), 1, 8) for s in (-1, 1)]
    bau('rampe', L)

def wald():
    """Flüsterwald: Tannen, Kobolde, Glocken, Glockenkäfer, Flüsterblumen, Fahnen, Koboldzelt."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H1, H2, H3, GO, GD = (170, 112, 70), (206, 150, 96), (112, 76, 56), (250, 204, 84), (216, 158, 56)
    T = ((52, 122, 104), (66, 142, 114), (86, 164, 124))
    bau('tanne', [scheibe(0, .7, .22, .17, H3, None, 7)] + [scheibe(.45 + .85 * i, 1.35, 1.25 - .3 * i, .08, T[i], None, 9) for i in range(3)])
    bau('tanne_klein', [scheibe(0, .4, .14, .11, H3, None, 6)] + [scheibe(.25 + .55 * i, .9, .78 - .24 * i, .06, T[i + 1], None, 8) for i in range(2)])
    HAUT, HD, MOOS, HUT, LILA = (240, 186, 128), (224, 150, 96), (120, 160, 80), (230, 96, 58), (184, 156, 226)
    for n, art, st in (('kobold', 'böse', 1), ('kobold_froh', 'froh', 0)):  # Blick nach +z, 1,2 m hoch
        L = [ei((s * .15, .09, .05), (.12, .09, .17), HD, 7) for s in (-1, 1)] + [scheibe(.1, .5, .33, .2, MOOS, None, 10), scheibe(.3, .08, .3, .3, H3, None, 10)]
        L += [kugel((0, .82, 0), .33, HAUT, .92, 12), ei((0, .78, .34), (.09, .08, .15), HD, 8)]  # lange Nase
        L += [ast((s * .28, .84, -.02), (s * .72, 1.0, -.1), .12, .02, HAUT, 6) for s in (-1, 1)]  # Ohren
        L += [scheibe(.98, .1, .4, .36, HUT, None, 10), scheibe(1.06, .36, .33, .05, HUT, (250, 160, 90), 10), ei((.12, 1.43, -.04), (.16, .045, .09), MOOS, 6)]  # Hut aus Herbstlaub
        L += [ast((s * .22, .52, .02), (s * .42, .34, .2), .07, .06, HAUT, 6) for s in (-1, 1)] + [kugel((s * .43, .33, .22), .08, HAUT, 1, 6) for s in (-1, 1)]
        L += [ast((.43, .2, .2), (.5, .82, .34), .045, .11, H1, 6)]  # Keule
        if st: L += [ei((-.17, .5, -.2), (.13, .08, .12), LILA, 7), ei((.13, 1.2, -.16), (.14, .08, .12), LILA, 7)]
        bau(n, L + augen(.14, .9, .285, .085, art) + mund(.66, .3, .09, 'böse' if st else 'froh'))
    glocke = lambda m, r: [scheibe(m[1], r * 1.1, r, r * .62, GO, None, 12, 1, (m[0], 0, m[2])), kugel((m[0], m[1] + r * 1.1, m[2]), r * .62, GO, .7, 10), scheibe(m[1] - .02, r * .18, r * 1.1, r * 1.1, GD, None, 12, 1, (m[0], 0, m[2])), kugel((m[0], m[1] - r * .1, m[2]), r * .3, GD, 1, 7), kugel((m[0], m[1] + r * 1.75, m[2]), r * .16, GD, 1, 6)]
    # Glocke hängt an einem gebogenen Stock, der Bogen kommt von hinten
    bogen = [(0, 0, -.62), (0, .9, -.72), (0, 1.55, -.62), (0, 1.86, -.3), (0, 1.74, 0)]
    bau('glocke', [ast(a, b, .075 - .008 * i, .067 - .008 * i, H1, 6) for i, (a, b) in enumerate(zip(bogen, bogen[1:]))] + [kugel((0, .06, -.62), .2, (120, 156, 96), .6, 7), ast((0, 1.74, 0), (0, 1.5, 0), .02, .02, H3, 4)] + glocke((0, .82, 0), .36))
    KA, KD = (92, 98, 176), (64, 66, 128)  # Glockenkäfer, Blick nach +z
    bau('kaefer', [ei((0, .36, -.05), (.46, .34, .58), KA, 12), kugel((0, .34, .55), .25, KD, .95, 9), kasten((0, .66, -.05), (.018, .03, .46), KD)] + [ast((s * .36, .22, z), (s * .66, .02, z * 1.25), .045, .03, KD, 5) for s in (-1, 1) for z in (-.34, .02, .36)] + [ast((s * .08, .5, .68), (s * .22, .82, .92), .02, .018, KD, 4) for s in (-1, 1)] + [kugel((s * .22, .84, .93), .05, GO, 1, 5) for s in (-1, 1)] + glocke((0, .78, -.1), .33) + augen(.11, .42, .73, .08))
    ST, BL, B2 = (92, 168, 122), (120, 226, 222), (196, 250, 240)
    blatt = [ei((s * .2, .1, .08), (.2, .05, .11), ST, 7) for s in (-1, 1)]
    bau('blume_zu', blatt + [ast((0, 0, 0), (0, .55, .02), .045, .04, ST, 6), ast((0, .55, .02), (0, .62, .26), .04, .035, ST, 6), ei((0, .5, .34), (.15, .2, .15), (120, 138, 176), 8)])
    bau('blume_auf', blatt + [ast((0, 0, 0), (0, .8, .05), .045, .04, ST, 6)] + [ei((math.sin(w) * .25, .86, .08 + math.cos(w) * .25), (.17, .05, .17), BL, 7) for w in [q * 1.2566 for q in range(5)]] + [kugel((0, .9, .08), .15, B2, .9, 8)])
    TU, RO = (252, 240, 214), (226, 84, 84)
    def tuch(y, b, h, f, rand):  # flattert nach +x, leicht gewellt
        L = []
        for i in range(5): x = .06 + b * (i + .5) / 5; L.append(kasten((x, y, math.sin(i * 1.3) * .07), (b / 10 + .012, h / 2, .02), f, math.cos(i * 1.3) * .35))
        for i in range(5): x = .06 + b * (i + .5) / 5; L += [kasten((x, y + s * h / 2, math.sin(i * 1.3) * .07), (b / 10 + .014, .05, .028), rand, math.cos(i * 1.3) * .35) for s in (-1, 1)]
        return L
    bau('fahne', [scheibe(0, 2.5, .05, .045, H2, None, 7), kugel((0, 2.54, 0), .1, GO, 1, 8)] + tuch(2.0, 1.15, .74, TU, RO) + [kasten((.6, 2.0, .05), (.19, .19, .035), GO, 0), kasten((.6, 2.0, .05), (.13, .13, .045), RO, 0)])
    bau('wimpel', [scheibe(0, 1.35, .04, .035, H2, None, 6), kugel((0, 1.37, 0), .07, GO, 1, 6)] + [kasten((.1 + .13 * i, 1.14, math.sin(i * 1.4) * .04), (.07, .19 - .045 * i, .018), ((240, 196, 74), (232, 110, 90))[i % 2], .2) for i in range(4)])
    bau('mastplatz', [scheibe(0, .14, 1.5, 1.42, (190, 192, 206), (214, 216, 226), 20), scheibe(.14, .03, 1.05, 1.05, GO, (250, 222, 130), 20)])
    LA, LB = (98, 150, 88), (120, 172, 98)
    bau('zelt', [scheibe(0, 2.3, 1.75, .12, LA, None, 9), scheibe(-.02, 1.35, 1.82, .85, LB, None, 9), kasten((0, .55, 1.42), (.42, .56, .3), (58, 46, 66)), kugel((0, 1.1, 1.36), .42, (58, 46, 66), 1, 9)] + [ast((s * .5, 0, 1.78), (s * .1, 1.7, 1.1), .06, .05, H3, 6) for s in (-1, 1)] + [ast((0, 2.1, 0), (s * .3, 2.75, .1), .045, .03, H3, 5) for s in (-1, 1)] + [ei((math.sin(w) * 1.5, .5, math.cos(w) * 1.5), (.3, .2, .3), LILA if i % 2 else LA, 7) for i, w in enumerate((1.2, 2.2, 3.2, 4.2, 5.1))])

def riesen():
    """Burgtor, Anklopfer, Baumriese, Wanderwurzeln. Alles schaut nach +z."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H1, H2, H3, GO, GD, LILA = (170, 112, 70), (206, 150, 96), (112, 76, 56), (250, 204, 84), (216, 158, 56), (184, 156, 226)
    ST, SH, SD, RO = (164, 168, 190), (196, 200, 218), (124, 128, 156), (226, 84, 84)
    # Burgtor: zwei runde Türme, dazwischen ein Gang mit Dach. Breite entlang x
    tor = []
    for s in (-1, 1):
        x = s * 2.75; tor += [scheibe(0, 3.3, .98, .84, ST, None, 14, 1, (x, 0, 0)), scheibe(0, .35, 1.12, 1.04, SD, None, 14, 1, (x, 0, 0)), scheibe(3.2, .4, 1.04, 1.04, SH, SD, 14, 1, (x, 0, 0))]
        tor += [kasten((x + math.sin(w) * .88, 3.78, math.cos(w) * .88), (.2, .22, .2), SH, w) for w in [q * 1.0472 for q in range(6)]]
        tor += [kasten((x + math.sin(w) * .93, y, math.cos(w) * .93), (.2, .11, .06), (SH, SD)[k % 2], w) for k, (w, y) in enumerate(((.3, .9), (-.5, 1.5), (.6, 2.1), (-.2, 2.7), (1.2, 1.3), (-1.2, 2.2), (1.1, 2.6), (-1.1, .8)))]
        tor += [scheibe(4.0, 1.1, .02 + .9, .05, RO, None, 12, 1, (x, 0, 0)), kugel((x, 5.15, 0), .11, GO, 1, 7)]
    tor += [kasten((0, 3.15, 0), (1.95, .2, .42), H3), kasten((0, 3.45, .34), (1.95, .14, .06), H1), ast((-1.9, 2.55, .1), (-1.2, 3.0, .1), .1, .1, H3, 6), ast((1.9, 2.55, .1), (1.2, 3.0, .1), .1, .1, H3, 6), kasten((0, 2.72, .47), (.42, .38, .05), GO), kasten((0, 2.72, .5), (.34, .3, .05), RO), zacken(np.array((0, 2.72, .58)), .22, .5, .05, GO)]
    bau('burgtor', tor)
    def fluegel(kaputt):  # Scharnier im Nullpunkt, geht nach +x
        L = []
        for i in range(5):
            h = 2.62 - (.0 if not kaputt else (.0, .5, 1.3, .25, .0)[i]); L.append(kasten((.2 + .39 * i, h / 2 + .05, 0), (.18, h / 2, .09), (H1, H2)[i % 2], 0))
        L += [kasten((.98, y, 0), (.96, .11, .13), H3) for y in ((.5, 2.1) if not kaputt else (.5,))] + [kugel((.2 + .39 * i, .5, .13), .06, GD, .9, 6) for i in range(5)]
        if kaputt: L += [ast((.15, 1.7, .12), (1.1, 2.3, .12), .07, .07, H2, 5), ei((.9, .25, .3), (.3, .16, .25), LILA, 7), kasten((1.3, 1.35, .14), (.5, .09, .04), H2, 0)]
        return L
    bau('torfluegel', fluegel(False)); bau('torfluegel_kaputt', fluegel(True))
    bau('brett', [kasten((0, .16, 0), (.62, .06, .15), H2, .5), kasten((0, .29, 0), (.62, .06, .15), H1, -.45), kasten((.02, .41, 0), (.56, .05, .14), H2, .1)] + [kugel((s * .42, .47, 0), .045, (214, 222, 236), .8, 5) for s in (-1, 1)])
    # Anklopfer: breiter Bauch, Eimer über dem Kopf, Riesenfäuste
    HAUT, WE, WD, EI, EH, ED = (240, 196, 160), (92, 128, 176), (66, 94, 138), (158, 164, 186), (196, 202, 220), (108, 112, 138)
    rumpf = [ei((0, .98, 0), (.95, .82, .78), WE, 16), scheibe(.62, .2, .93, .97, H3, None, 18), kasten((0, .73, .93), (.2, .16, .08), GO), kasten((0, .73, .99), (.11, .08, .05), H3), ei((0, 1.5, 0), (.78, .34, .66), WD, 14)] + [kugel((s * .86, 1.52, 0), .34, ED, .9, 10) for s in (-1, 1)] + [kugel((s * .3, 1.12, .7), .07, GO, 1, 6) for s in (-1, 1)]
    eimer = [scheibe(1.62, .98, .6, .46, EI, EH, 16), scheibe(1.6, .13, .65, .64, ED, None, 16), scheibe(2.18, .09, .535, .52, ED, None, 16)] + [ast((math.cos(a) * .62, 1.68 - .62 * math.sin(a) * .5, .1 + math.sin(a) * .62), (math.cos(b) * .62, 1.68 - .62 * math.sin(b) * .5, .1 + math.sin(b) * .62), .035, .035, H3, 5) for a, b in [(q * .5236, (q + 1) * .5236) for q in range(6)]]
    schlitz = [kasten((0, 2.03, .47), (.36, .1, .1), (46, 36, 60))] + [kugel((s * .17, 2.03, .56), .085, (255, 226, 120), 1, 8) for s in (-1, 1)] + [ast((-s * .02, 2.12, .58), (s * .34, 2.24, .5), .05, .05, ED, 5) for s in (-1, 1)]
    staub = [ei((-.4, 1.72, -.42), (.36, .18, .3), LILA, 8), ei((.2, 2.62, -.05), (.34, .13, .3), LILA, 8), ei((.62, .95, .52), (.26, .2, .16), LILA, 8), ei((-.7, .7, .45), (.2, .15, .14), LILA, 8)]
    bau('ak_koerper', rumpf + eimer + schlitz + staub)
    kopf = [kugel((0, 2.02, 0), .52, HAUT, 1, 14), kugel((0, 1.95, .52), .12, (232, 150, 120), 1, 8), ei((0, 1.78, .44), (.3, .11, .12), (150, 92, 54), 9), ei((0, 2.44, -.04), (.44, .16, .42), (150, 92, 54), 10)] + [kugel((s * .53, 2.02, 0), .13, HAUT, 1, 7) for s in (-1, 1)] + [ei((s * .28, 1.92, .42), (.1, .07, .05), (250, 160, 150), 6) for s in (-1, 1)]
    bau('ak_frei', rumpf + kopf + augen(.19, 2.1, .45, .11, ''))
    bau('ak_eimer', [([np.array(q) - (0, 1.62, 0) for q in P], N, C) for P, N, C in eimer])
    bau('ak_arm', [ast((0, 0, 0), (0, -.5, .14), .2, .17, WD, 8), ast((0, -.5, .14), (0, -.82, .42), .19, .2, HAUT, 8), scheibe(-.12, .16, .26, .26, H3, None, 10, 1, (0, -.5, .14)), kugel((0, -.92, .56), .37, HAUT, .95, 12)] + [ei((.2 - .13 * i, -.96, .86), (.075, .16, .1), (226, 176, 140), 6) for i in range(4)])
    bau('ak_fuss', [ei((0, .17, .1), (.3, .2, .44), H3, 10), scheibe(.1, .42, .25, .28, H1, None, 10), kugel((0, .22, .5), .13, GD, .8, 7)])
    bau('ak_stamm', [scheibe(-1.6, 3.2, .42, .42, H1, (226, 186, 130), 12, 0), scheibe(1.55, .08, .3, .3, (206, 160, 104), (206, 160, 104), 10, 0), ast((.5, .3, .1), (.75, .8, .2), .1, .06, H3, 6), ast((-.7, .25, -.2), (-.95, .7, -.4), .1, .06, H3, 6), ei((.85, .95, .22), (.2, .12, .16), (120, 160, 80), 7)] + [scheibe(x, .16, .47, .47, H3, None, 12, 0) for x in (-1.1, .95)])
    # Baumriese: Gesicht im Stamm, Moosbart, Krone aus fünf großen Kugeln, Arme aus Ästen
    RI, RD, RM, MO, MD = (132, 98, 72), (100, 72, 56), (158, 120, 88), (112, 150, 84), (88, 124, 72)
    fuss = [ast((0, .5, 0), (math.sin(w) * 2.3, .02, math.cos(w) * 1.7 + .2), .55, .12, (RI, RD)[k % 2], 8) for k, w in enumerate((-2.2, -1.2, -.45, .5, 1.25, 2.25))]
    holz = [scheibe(0, 3.9, 1.5, 1.12, RI, None, 14), ei((0, .5, 0), (1.72, .7, 1.5), RD, 14)] + [ast((math.sin(w) * 1.42, .5, math.cos(w) * 1.42), (math.sin(w + .1) * 1.12, 3.8, math.cos(w + .1) * 1.12), .15, .12, (RD, RM)[k % 2], 6) for k, w in enumerate((-2.6, -1.9, -1.25, 1.2, 1.8, 2.5))]
    nase = [ei((0, 2.2, 1.42), (.3, .42, .42), RM, 10), ei((0, 2.02, 1.68), (.24, .22, .2), RM, 9)]
    bart = [ei((x, y, z), (r, r * 1.35, r * .7), (MO, MD)[k % 2], 9) for k, (x, y, z, r) in enumerate(((0, 1.12, 1.36, .5), (-.5, 1.3, 1.28, .42), (.5, 1.3, 1.28, .42), (-.24, .75, 1.44, .36), (.26, .72, 1.44, .36), (0, .42, 1.5, .3), (-.86, 1.62, 1.12, .3), (.86, 1.62, 1.12, .3)))]
    brau = lambda a, b: [ast((s * .2, a, 1.36), (s * .92, b, 1.12), .17, .12, MD, 7) for s in (-1, 1)]
    stb = [ei((-.9, 3.3, .85), (.4, .22, .3), LILA, 8), ei((1.1, 2.6, .8), (.3, .22, .24), LILA, 8), ei((.3, 3.72, 1.1), (.42, .2, .28), LILA, 8), ei((-1.2, .75, 1.1), (.36, .24, .3), LILA, 8)]
    lid = [ast((s * .5 - .26, 2.72, 1.3), (s * .5, 2.62, 1.4), .06, .06, RD, 5) for s in (-1, 1)] + [ast((s * .5, 2.62, 1.4), (s * .5 + .26, 2.72, 1.3), .06, .06, RD, 5) for s in (-1, 1)]
    bau('br_schlaf', fuss + holz + nase + bart + stb + brau(3.1, 3.0) + lid + mund(1.62, 1.62, .2, 'offen'))
    bau('br_wach', fuss + holz + nase + bart + stb + augen(.52, 2.78, 1.2, .3, '') + brau(3.0, 3.36) + mund(1.62, 1.6, .34, 'böse'))
    bau('br_wild', fuss + holz + nase + bart + stb + augen(.52, 2.8, 1.18, .38, '', (214, 92, 40)) + brau(3.02, 3.6) + mund(1.6, 1.62, .62, 'offen'))
    bau('br_frei', fuss + holz + nase + bart + augen(.52, 2.7, 1.32, .32, 'froh') + brau(3.3, 3.2) + mund(1.72, 1.7, .42))
    def krone(f, extra, saat):
        K = ((0, 1.1, -.1, 1.75), (-1.75, .25, .1, 1.35), (1.75, .3, .1, 1.4), (-.85, .25, .85, 1.15), (.95, .2, .85, 1.15)); L = [ei((x, y, z), (r, r * .82, r * .9), f[i % 3], 14) for i, (x, y, z, r) in enumerate(K)]; z0 = np.random.default_rng(saat)
        for x, y, z, r in K:
            for q in runde(6, r * .98, -.1, .9, int(z0.integers(99)), 0): L.append(extra(np.array((x, y, z)) + q * (1, .84, .92), z0))
        return [t for x in L for t in (x if isinstance(x, list) else [x])]
    klecks = lambda fa: lambda q, z: ei(q, (.36, .2, .34), fa[int(z.integers(len(fa)))], 7)
    bau('br_krone', krone(((92, 128, 92), (104, 142, 100), (80, 114, 84)), klecks(((120, 158, 110), (120, 158, 110), LILA)), 5))
    bau('br_krone_herbst', krone(((222, 122, 54), (238, 152, 66), (198, 96, 50)), klecks(((250, 190, 84), (226, 92, 60), (250, 190, 84))), 6))
    bau('br_krone_frei', krone(((104, 176, 86), (124, 196, 98), (90, 162, 80)), lambda q, z: [kugel(q + np.array((math.sin(k * 1.257), math.cos(k * 1.257) * .6, math.cos(k * 1.257) * .8)) * .19, .17, ((255, 196, 216), (255, 232, 240))[k % 2], .8, 4) for k in range(5)] + [kugel(q + (0, .05, .05), .11, (255, 226, 110), 1, 4)], 7))
    # Arm: Schulter im Nullpunkt, reicht 4 m nach +z, am Ende eine Hand aus Zweigen
    bau('br_arm', [ast((0, 0, 0), (.18, .22, 1.3), .34, .28, RI, 9), ast((.18, .22, 1.3), (-.08, .08, 2.6), .28, .24, RD, 9), ast((-.08, .08, 2.6), (0, 0, 3.5), .24, .26, RI, 9), kugel((0, 0, 3.6), .42, RM, .8, 10), ast((.18, .22, 1.3), (.6, .7, 1.7), .1, .05, RD, 6), ei((.64, .78, 1.76), (.22, .14, .2), MO, 7)] + [ast((x * .55, 0, 3.7), (x, -.06, 4.3 - abs(x) * .4), .14, .08, RD, 6) for x in (-.62, -.22, .22, .62)])
    # Abgehauen: ein kurzer Stumpf mit heller Schnittfläche und Jahresringen
    bau('br_stumpf', [ast((0, 0, 0), (.1, .12, .72), .36, .33, RI, 10)] + [ast((.1 + .001 * k, .12, .7 + .02 * k), (.1, .12, .73 + .02 * k), r, r, f, 12) for k, (r, f) in enumerate(((.31, (238, 206, 150)), (.21, (206, 164, 108)), (.13, (244, 216, 164))))] + [ast((.1 + math.sin(w) * .27, .12 + math.cos(w) * .27, .66), (.1 + math.sin(w) * .3, .12 + math.cos(w) * .3, .92), .07, .015, RD, 5) for w in (.4, 1.9, 3.1, 4.6)])
    ER, EB = (122, 92, 78), (146, 112, 92)
    bau('wurzelhuegel', [ei((0, 0, 0), (.78, .5, .78), ER, 14), ei((.15, .12, .1), (.5, .46, .5), EB, 12)] + [ei((math.sin(w) * .74, .03, math.cos(w) * .74), (.2, .13, .2), (ER, EB)[k % 2], 7) for k, w in enumerate([q * .785 for q in range(8)])] + [ast((0, .45, .1), (.12, .85, .18), .11, .07, RM, 6), ast((.12, .85, .18), (-.05, 1.08, .3), .07, .03, RM, 6), ei((.3, .9, .16), (.2, .05, .12), MO, 6)])
    def ranke(w, r, h, k): e = np.array((math.sin(w), 0, math.cos(w))); y = np.array((0, 1, 0)); p = [e * r * .3 - y * .1, e * r + y * h * .45, e * r * .95 + y * h * .85, e * r * .45 + y * h]; return [ast(a, b, k * (1 - .27 * i), k * (.73 - .25 * i), (RI, RM, RD)[i], 7) for i, (a, b) in enumerate(zip(p, p[1:]))]
    bau('wurzel_auf', [ei((math.sin(w) * .9, .04, math.cos(w) * .9), (.28, .2, .28), (ER, EB)[k % 2], 7) for k, w in enumerate([q * .7 for q in range(9)])] + sum((ranke(w, .75, 1.7 + .3 * (k % 2), .22) for k, w in enumerate((.3, 1.6, 2.8, 4.1, 5.3))), []))
    bau('wurzelspitze', ranke(0, -.35, 1.0, .13) + [ei((0, .02, 0), (.24, .12, .24), ER, 7)])
    bau('zeiger', [ast((0, .2, 0), (.1, .32, .5), .26, .23, RI, 8), ast((.1, .32, .5), (0, .2, 1.0), .23, .26, RD, 8), ast((.1, .4, .45), (.22, .78, .55), .07, .025, RM, 5), ast((-.05, .3, .75), (-.4, .55, .8), .06, .02, RM, 5)])
    bau('knoten', [kugel((0, .52, 0), .46, GO, .95, 12)] + [ast((math.sin(w) * .4, .1, math.cos(w) * .4), (math.sin(w + 2) * .4, .92, math.cos(w + 2) * .4), .09, .07, RD, 6) for w in (0, 2.1, 4.2)] + augen(.15, .6, .38, .1, 'schwindlig'))
    bau('trommel', [scheibe(0, .62, .5, .5, RO, (252, 244, 226), 18), scheibe(-.02, .1, .54, .54, GO, None, 18), scheibe(.56, .1, .54, .54, GO, (252, 244, 226), 18)] + [ast((math.sin(w) * .52, .08, math.cos(w) * .52), (math.sin(w + .35) * .52, .56, math.cos(w + .35) * .52), .025, .025, (252, 244, 226), 4) for w in [q * .7 for q in range(9)]] + [ast((-.45, .72, -.2), (.35, .72, .25), .04, .035, H2, 5), ast((.45, .72, -.2), (-.35, .74, .25), .04, .035, H2, 5), kugel((.38, .73, .27), .08, H1, 1, 6), kugel((-.38, .75, .27), .08, H1, 1, 6)])
    bau('vogel', [ei((0, .2, 0), (.17, .16, .24), (96, 160, 226), 9), kugel((0, .36, .16), .13, (96, 160, 226), 1, 8), scheibe(0, .12, .045, .005, (250, 180, 70), None, 5, 1, (0, .33, .3)), ei((0, .15, .1), (.12, .11, .15), (252, 244, 226), 7), ei((0, .24, -.3), (.08, .03, .16), (70, 124, 190), 6)] + [ei((s * .26, .24, -.02), (.2, .03, .13), (70, 124, 190), 6) for s in (-1, 1)] + [kugel((s * .07, .39, .26), .025, (40, 34, 50), 1, 5) for s in (-1, 1)])

def bande():
    """Staubbande: Topfling mit Deckel, Trommelmaus, Flatterling mit Flügeln, Pustepilz, zwei Socken. Blick nach +z"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    H1, H2, H3, GO, GD, LILA, SW = (170, 112, 70), (206, 150, 96), (112, 76, 56), (250, 204, 84), (216, 158, 56), (184, 156, 226), (52, 40, 66)
    # Topfling: runder Kerl unter einem Kochtopf, die Augen schauen unter dem Rand heraus
    FELL, FB, TO, TH = (222, 150, 104), (246, 206, 160), (120, 134, 168), (160, 174, 206)
    L = [ei((s * .2, .09, .06), (.15, .1, .2), H3, 7) for s in (-1, 1)] + [ei((0, .48, 0), (.44, .44, .4), FELL, 12), ei((0, .4, .14), (.32, .3, .3), FB, 10)]
    L += [scheibe(.74, .46, .47, .43, TO, TH, 14), scheibe(.7, .08, .53, .53, TH, None, 14), ei((0, 1.2, 0), (.42, .1, .42), TH, 12), kugel((0, 1.32, 0), .07, GO, 1, 7)] + [ast((s * .46, .98, 0), (s * .66, .98, 0), .05, .05, H3, 6) for s in (-1, 1)]
    L += [ast((-.36, .5, .1), (-.5, .42, .34), .09, .08, FELL, 6), ast((.36, .5, .1), (.46, .42, .36), .09, .08, FELL, 6), ei((-.2, 1.24, -.2), (.16, .07, .13), LILA, 7)]
    bau('topfling', L + augen(.17, 1.0, .43, .125, 'böse') + mund(.4, .42, .1, 'böse'))
    # Der Deckel: Bretter, Eisenring, Knauf. Schaut nach vorn, Nullpunkt in der Mitte
    def vorn(T): P, N, C = T; return [np.array((q[0], q[2], q[1])) for q in P], [(q[0], q[2], q[1]) for q in N], C
    def rund(T): P, N, C = vorn(T); return [P[k + j] for k in range(0, len(P), 3) for j in (0, 2, 1)], [N[k + j] for k in range(0, len(N), 3) for j in (0, 2, 1)], C
    bau('topfling_deckel', [rund(scheibe(-.05, .1, .56, .56, H1, H2, 18)), rund(scheibe(-.07, .14, .62, .6, TO, TH, 18)), rund(scheibe(.06, .03, .5, .5, H2, H2, 18)), rund(scheibe(.07, .09, .15, .1, GO, GO, 10))] + [kasten((x, 0, .092), (.012, .46 - abs(x) * .5, .008), H3) for x in (-.3, -.1, .1, .3)] + [kugel((math.sin(w) * .56, math.cos(w) * .56, .08), .04, GD, .8, 6) for w in [q * .7854 for q in range(8)]])
    # Trommelmaus: die Trommel hängt vor dem Bauch
    MA, MB, OHR, RO, CR = (156, 160, 190), (222, 222, 238), (246, 176, 186), (226, 84, 84), (252, 244, 226)
    L = [ei((s * .15, .07, .06), (.11, .08, .17), OHR, 7) for s in (-1, 1)] + [ei((0, .38, -.04), (.3, .36, .28), MA, 11), ei((0, .82, .02), (.3, .27, .3), MA, 12), ei((0, .74, .24), (.16, .12, .16), MB, 9), kugel((0, .78, .41), .055, OHR, 1, 7)]
    for s in (-1, 1): L += [ei((s * .3, 1.12, -.04), (.23, .24, .07), MA, 11), ei((s * .3, 1.12, .015), (.16, .17, .05), OHR, 10), ast((s * .24, .52, .04), (s * .36, .6, .3), .07, .06, MA, 6), ast((s * .36, .6, .3), (s * .16, .56, .54), .025, .025, H2, 5), kugel((s * .15, .56, .55), .06, H1, 1, 6)]
    L += [ast((0, .16, -.28), (.16, .1, -.62), .035, .025, OHR, 5), ast((.16, .1, -.62), (.02, .3, -.84), .025, .015, OHR, 5), ei((.12, 1.02, -.18), (.13, .07, .12), LILA, 7)]
    trommel = [scheibe(.16, .3, .27, .27, RO, CR, 14), scheibe(.14, .06, .3, .3, GO, None, 14), scheibe(.42, .06, .3, .3, GO, CR, 14)] + [ast((math.sin(w) * .285, .2, math.cos(w) * .285), (math.sin(w + .4) * .285, .42, math.cos(w + .4) * .285), .016, .016, CR, 4) for w in [q * .7854 for q in range(8)]]
    L += [([np.array(q) + (0, 0, .42) for q in P], N, C) for P, N, C in trommel]
    bau('trommelmaus', L + augen(.115, .9, .25, .08, 'böse') + mund(.66, .38, .06, 'froh'))
    # Flatterling: kugelrunde Fledermaus, Flügel einzeln, damit sie schlagen. Nullpunkt in der Körpermitte
    FL, FH, FI = (70, 78, 142), (108, 120, 190), (250, 164, 96)
    L = [kugel((0, 0, 0), .36, FL, .95, 13), ei((0, -.08, .13), (.24, .22, .25), FH, 10)] + [ei((s * .11, -.36, .06), (.07, .06, .1), H3, 6) for s in (-1, 1)]
    for s in (-1, 1): L += [ast((s * .17, .26, 0), (s * .28, .58, -.02), .13, .02, FL, 6), ast((s * .175, .3, .06), (s * .265, .5, .04), .07, .012, FI, 5), ast((s * .07, -.13, .37), (s * .065, -.23, .38), .035, .006, (255, 255, 250), 5)]
    bau('flatterling', L + [ei((-.1, .31, -.12), (.15, .07, .12), LILA, 7)] + augen(.135, .06, .29, .105, 'böse') + mund(-.11, .36, .1, 'froh'))
    fl = []
    spitzen = [(0, .06), (.5, .42), (.98, .3), (.8, -.02), (.62, -.2), (.45, -.06), (.3, -.24), (.14, -.1), (0, -.16)]
    P, N, C = [], [], []
    for a, b in zip(spitzen[1:], spitzen[2:]):
        for vz in (1, -1):
            e = [(0, -.02), a, b] if vz < 0 else [(0, -.02), b, a]
            for q in e: P.append(np.array((q[0], q[1], vz * .012 - q[0] * .12))); N.append((0, 0, vz)); C.append((FI if vz > 0 else (226, 132, 74)) + (255,))
    fl.append((P, N, C)); fl += [ast((0, .04, 0), (.5, .42, -.06), .04, .028, FL, 5), ast((.5, .42, -.06), (.98, .3, -.12), .028, .012, FL, 5), ast((.5, .42, -.06), (.62, -.18, -.075), .018, .01, FL, 4), ast((.5, .42, -.06), (.3, -.22, -.036), .018, .01, FL, 4)]
    bau('flatterling_fluegel', fl)
    # Pustepilz: dicke Backen unter einem gepunkteten Hut
    ST, PI, PH, PU = (250, 232, 204), (236, 112, 96), (250, 150, 120), (255, 246, 226)
    L = [ei((s * .15, .07, .06), (.13, .08, .18), H2, 7) for s in (-1, 1)] + [ei((0, .38, 0), (.36, .36, .34), ST, 12)] + [ei((s * .24, .33, .2), (.14, .12, .12), (255, 178, 170), 8) for s in (-1, 1)]
    P, N, C = ei((0, 0, 0), (.6, .46, .6), PI, 16); L += [([q * (1, 1 if q[1] > 0 else .22, 1) + (0, .64, 0) for q in P], N, C), scheibe(.52, .04, .4, .54, PU, None, 14)]
    for w, y, r in ((.95, .5, .11), (1.9, .6, .12), (3.1, .68, .13), (4.3, .5, .12), (5.35, .5, .11), (2.5, .94, .1)):
        c = math.sqrt(1 - y * y); m = np.array((math.sin(w) * c * .59, .64 + y * .455, math.cos(w) * c * .59)); L.append(ei(m, (r, r * .55, r), PU, 8))
    bau('pustepilz', L + [ei((.02, 1.1, -.1), (.17, .06, .14), LILA, 7)] + augen(.2, .8, .5, .135, 'böse') + mund(.36, .35, .13, 'offen'))
    # Socken: die eine rot, die andere blau geringelt, beide mit Loch, aus dem ein Zeh schaut
    for n, A, B in (('socke_rot', (232, 84, 84), (255, 240, 224)), ('socke_blau', (78, 140, 224), (255, 240, 224))):
        L = [ei((0, .19, .16), (.25, .2, .42), A, 12), ei((0, .17, .44), (.235, .185, .2), B, 10), kugel((.08, .2, .63), .07, (250, 200, 160), 1, 7), kugel((0, .22, -.12), .245, B, .95, 10)]
        for k in range(5): L.append(scheibe(.3 + k * .145, .15, .23 + .006 * k, .236 + .006 * k, B if k % 2 else A, None, 14))
        L += [scheibe(1.0, .16, .285, .3, B, (120, 90, 110), 14), scheibe(1.1, .03, .3, .3, A, (120, 90, 110), 14), ei((-.12, 1.0, -.22), (.13, .08, .1), LILA, 7)]
        bau(n, L + augen(.11, .74, .235, .1, 'böse') + mund(.52, .27, .1, 'böse'))

def leute(bau):
    """Dorfleute wie Holzfiguren: Kegel, runder Kopf, dicke Nase."""
    def mensch(kleid, hell, haut, h=1.0, breit=1.0):
        L = [scheibe(0, .95 * h, .46 * breit, .24 * breit, kleid, None, 14), ei((0, .95 * h, 0), (.25 * breit, .1, .25 * breit), kleid, 10), scheibe(0, .1, .49 * breit, .47 * breit, hell, None, 14), kugel((0, 1.24 * h, 0), .32, haut, 1, 12), kugel((0, 1.2 * h, .31), .07, tuple(int(f * .93) for f in haut), 1, 7)]
        for s in (-1, 1): L += [kugel((s * .12, 1.29 * h, .285), .045, (58, 44, 60), 1.25, 6), ei((s * .19, 1.17 * h, .25), (.06, .045, .03), (255, 170, 160), 6), ast((s * .24 * breit, .86 * h, 0), (s * .42 * breit, .56 * h, .16), .085, .07, kleid, 6), kugel((s * .43 * breit, .52 * h, .18), .085, haut, 1, 7)]
        return L + mund(1.1 * h, .3, .09)
    HAUT, EI, EH = (252, 212, 180), (104, 108, 128), (148, 152, 172)
    WE, STROH = (252, 250, 244), (240, 208, 120)
    bau('bewohner', mensch((226, 226, 236), (240, 196, 150), HAUT, .98, 1.2) + [scheibe(1.42, .16, .28, .3, WE, None, 12), kugel((0, 1.66, 0), .33, WE, .62, 10), ei((0, .55, .38), (.24, .32, .08), (250, 236, 206), 8)])  # Bäcker
    bau('bewohner2', mensch((96, 142, 190), (72, 108, 152), HAUT, 1.08, 1) + [scheibe(1.54, .04, .56, .54, STROH, None, 14), scheibe(1.56, .2, .3, .24, STROH, (250, 224, 150), 12), scheibe(1.57, .06, .31, .31, (214, 92, 84), None, 12), ei((0, 1.17, .28), (.17, .07, .07), (180, 120, 70), 7)])  # Bauer mit Schnauzbart
    ROT = (214, 98, 60)
    bau('bewohner3', mensch((238, 170, 84), (250, 220, 160), HAUT, .8, .9) + [kugel((0, 1.06, -.06), .34, ROT, 1, 10)] + [kugel((s * (.34 + .05 * i), .98 - .13 * i, -.04), .1 - .012 * i, ROT, 1, 6) for s in (-1, 1) for i in range(3)] + [kugel((s * .46, .6, -.04), .07, (120, 190, 230), 1, 6) for s in (-1, 1)])  # Kind mit Zöpfen
    # Oma Hild trägt einen Kochtopf als Helm
    bau('oma', mensch((126, 96, 168), (240, 226, 236), HAUT, 1, 1.12) + [ei((0, .52, .36), (.26, .36, .1), (250, 246, 238), 9), kugel((0, 1.27, -.1), .33, (214, 212, 222), 1, 10), kugel((0, 1.12, -.4), .15, (214, 212, 222), 1, 8), scheibe(1.4, .3, .36, .37, EI, EH, 14), scheibe(1.4, .05, .4, .4, EH, None, 14), kugel((0, 1.72, 0), .07, HD_ := (60, 56, 70), 1, 7)] + [ast((s * .36, 1.58, 0), (s * .52, 1.58, 0), .045, .045, HD_, 5) for s in (-1, 1)])

def nahtlos(n, stufen, saat):
    """Weiches Rauschen, das sich ohne Naht wiederholt."""
    r = np.random.default_rng(saat); f = np.zeros((n, n)); fx = np.fft.fftfreq(n) * n; fr = np.hypot(*np.meshgrid(fx, fx))
    for g, st in stufen: q = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n))) * np.exp(-((fr - g) / (g * .35)) ** 2)).real; f += q / q.std() * st
    f = np.argsort(np.argsort(f.ravel())).reshape(n, n) / (n * n - 1); return f

def bodenbilder():
    """Zwei Kacheln, je 8 x 8 m im Spiel: Wiese und Weg. Alpha trägt Rauschen für den ausgefransten Wegrand."""
    n = 1024; r = np.random.default_rng(8); f = nahtlos(n, ((3, 1), (7, .5), (18, .25)), 5); st = (f * 4.99).astype(int) / 4; a, b = np.array([112, 176, 92]), np.array([158, 208, 112])
    im = Image.fromarray((a + (b - a) * st[..., None]).astype(np.uint8)); d = ImageDraw.Draw(im)
    for _ in range(300):
        px, py = r.integers(0, n, 2); fb = (98, 160, 82) if r.random() < .6 else (176, 220, 128)
        for dx in (-n, 0, n):
            for dy in (-n, 0, n):
                for q in (-8, 0, 8): d.line([(px + q + dx, py + dy), (px + q * 1.7 + dx, py - 20 + dy)], fill=fb, width=4)
    rau = nahtlos(n, ((6, 1), (15, .6), (34, .35)), 9); im = im.filter(ImageFilter.GaussianBlur(1.2)).resize((512, 512), Image.LANCZOS); im.putalpha(Image.fromarray((rau * 255).astype(np.uint8)).resize((512, 512))); im.save(f'{ZIEL}/gras.png')
    f = nahtlos(n, ((4, 1), (10, .5)), 21); bild = np.array([222, 196, 142]) - 16.0 * (f[..., None] > .62) + 9 * (f[..., None] < .2); im = Image.fromarray(np.clip(bild, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(im)
    for _ in range(46):
        px, py = r.integers(0, n, 2); w = r.integers(9, 22)
        for dx in (-n, 0, n):
            for dy in (-n, 0, n): d.ellipse((px + dx - w, py + dy - w * .7, px + dx + w, py + dy + w * .7), (200, 174, 124)); d.ellipse((px + dx - w, py + dy - w * .9, px + dx + w, py + dy + w * .5), (236, 216, 170))
    im.filter(ImageFilter.GaussianBlur(1.2)).resize((512, 512), Image.LANCZOS).save(f'{ZIEL}/weg.png')

def weltzeichen():
    """4 x 6 Felder zu 128 px: 0 Fußspur, 1 Note, 2 Doppelnote, 3 Pfeil, 4 Notenblatt, 5 Haken, 6 leeres Feld, 7 Staubhaufen, 8 Truhe, 9 Laterne, 10 Schutzengel, 11 Schloss, 12 Apfelbaum, 13 Kuchen, 14 Flüsterblume, 15 Fahne, 16 Wimpel, 17 Dorfbewohner, 18 Bretter, 19 Wanderwurzel, 20 Glöckchen, 21 Schneehaufen, 22 Mütze, 23 Flocke"""
    k = 256; bl = Image.new('RGBA', (512, 768)); R = (62, 46, 92)
    def ab(i, im): bl.paste(im.resize((128, 128), Image.LANCZOS), (i % 4 * 128, i // 4 * 128))
    def neu(): im = Image.new('RGBA', (k, k)); return im, ImageDraw.Draw(im)
    def umriss(im, b=9, f=R): a = im.getchannel('A').filter(ImageFilter.MaxFilter(2 * b + 1)); u = Image.new('RGBA', (k, k), f + (255,)); u.putalpha(a); u.alpha_composite(im); return u
    W, G = (255, 255, 255), (255, 214, 84)
    im, d = neu(); d.ellipse((84, 92, 172, 214), W); [d.ellipse((x - b, y - b, x + b, y + b), W) for x, y, b in ((84, 72, 19), (118, 50, 21), (154, 54, 20), (182, 82, 17))]; ab(0, im)
    im, d = neu(); d.ellipse((56, 158, 140, 224), G); d.rectangle((122, 40, 140, 192), G); d.polygon([(122, 40), (196, 84), (196, 132), (140, 100)], G); ab(1, umriss(im))
    im, d = neu(); d.ellipse((30, 164, 104, 222), G); d.ellipse((144, 146, 218, 204), G); d.rectangle((88, 60, 104, 194), G); d.rectangle((202, 42, 218, 176), G); d.polygon([(88, 60), (218, 36), (218, 76), (88, 100)], G); ab(2, umriss(im))
    im, d = neu(); d.polygon([(26, 92), (134, 92), (134, 40), (232, 128), (134, 216), (134, 164), (26, 164)], G); ab(3, umriss(im))
    im, d = neu(); d.rounded_rectangle((50, 24, 206, 232), 14, (255, 248, 226)); [d.line([(68, y, ), (188, y)], (150, 130, 170), 4) for y in (66, 82, 98, 114, 150, 166, 182, 198)]; [d.ellipse((x - 11, y - 9, x + 11, y + 9), (220, 84, 110)) for x, y in ((84, 104), (118, 86), (152, 74), (92, 188), (128, 172), (164, 158))]; [d.line([(x + 9, y), (x + 9, y - 34)], (220, 84, 110), 5) for x, y in ((84, 104), (118, 86), (152, 74), (92, 188), (128, 172), (164, 158))]; ab(4, umriss(im))
    im, d = neu(); d.line([(56, 134), (108, 190), (204, 70)], (130, 236, 140), 38, 'curve'); [d.ellipse((x - 19, y - 19, x + 19, y + 19), (130, 236, 140)) for x, y in ((56, 134), (204, 70), (108, 190))]; ab(5, umriss(im))
    im, d = neu(); d.rounded_rectangle((52, 52, 204, 204), 34, (92, 80, 124)); d.rounded_rectangle((70, 70, 186, 186), 24, (62, 50, 92)); ab(6, im)
    im, d = neu(); [d.ellipse((x - b, y - b, x + b, y + b), f) for x, y, b, f in ((78, 164, 46, (150, 116, 204)), (178, 164, 48, (150, 116, 204)), (128, 144, 62, (176, 142, 224)), (134, 96, 40, (204, 176, 242)), (104, 178, 34, (204, 176, 242)))]; ab(7, umriss(im))
    im, d = neu(); d.rounded_rectangle((38, 104, 218, 208), 12, (196, 124, 70)); d.pieslice((38, 40, 218, 170), 180, 360, (222, 150, 88)); d.rectangle((38, 100, 218, 118), G); d.rounded_rectangle((108, 92, 148, 144), 8, G); [d.rectangle((x, 62, x + 16, 208), G) for x in (62, 178)]; ab(8, umriss(im))
    im, d = neu(); d.rounded_rectangle((118, 22, 138, 60), 6, (150, 116, 80)); d.polygon([(128, 40), (196, 92), (60, 92)], (92, 84, 124)); d.rounded_rectangle((72, 92, 184, 204), 12, (255, 226, 140)); d.ellipse((100, 118, 156, 190), (255, 250, 220)); d.rectangle((72, 92, 84, 204), (92, 84, 124)); d.rectangle((172, 92, 184, 204), (92, 84, 124)); d.rounded_rectangle((58, 200, 198, 226), 8, (92, 84, 124)); ab(9, umriss(im))
    im, d = neu(); [d.polygon([(128 + s * x, y) for x, y in ((10, 196), (16, 120), (44, 74), (112, 38), (104, 84), (90, 98), (98, 122), (78, 138), (80, 160), (52, 172), (46, 196))], (255, 252, 240)) for s in (-1, 1)]; d.ellipse((84, 14, 172, 48), G); d.ellipse((98, 22, 158, 40), (0, 0, 0, 0)); d.ellipse((104, 92, 152, 214), (255, 226, 190)); ab(10, umriss(im))
    im, d = neu(); d.arc((76, 28, 180, 160), 180, 360, (206, 200, 224), 24); d.rectangle((76, 92, 100, 130), (206, 200, 224)); d.rectangle((156, 92, 180, 130), (206, 200, 224)); d.rounded_rectangle((52, 116, 204, 224), 18, G); d.ellipse((112, 144, 144, 176), R); d.rectangle((121, 164, 135, 202), R); ab(11, umriss(im))
    im, d = neu(); d.rounded_rectangle((112, 150, 144, 228), 8, (150, 104, 72)); [d.ellipse((x - b, y - b, x + b, y + b), f) for x, y, b, f in ((76, 122, 46, (100, 172, 84)), (180, 122, 46, (100, 172, 84)), (128, 92, 62, (124, 198, 98)))]; [d.ellipse((x - 15, y - 15, x + 15, y + 15), (228, 62, 58)) for x, y in ((92, 84), (150, 66), (134, 122), (66, 134), (188, 128))]; ab(12, umriss(im))
    im, d = neu(); d.ellipse((24, 186, 232, 230), (226, 230, 244)); d.rounded_rectangle((52, 110, 204, 208), 14, (226, 168, 96)); d.rectangle((52, 150, 204, 168), (240, 120, 150)); d.rounded_rectangle((46, 88, 210, 128), 20, (255, 244, 224)); [d.ellipse((x - 15, 112, x + 15, 146), (255, 244, 224)) for x in (68, 104, 152, 188)]; d.ellipse((100, 38, 156, 94), (226, 62, 78)); d.ellipse((112, 48, 128, 62), (255, 190, 190)); ab(13, umriss(im))
    im, d = neu(); d.line([(128, 236), (128, 130)], (92, 168, 122), 18); d.ellipse((60, 176, 128, 212), (92, 168, 122)); d.ellipse((128, 176, 196, 212), (92, 168, 122)); [d.ellipse((128 + 52 * math.sin(w) - 34, 96 - 52 * math.cos(w) - 34, 128 + 52 * math.sin(w) + 34, 96 - 52 * math.cos(w) + 34), (120, 226, 222)) for w in [q * 1.2566 for q in range(5)]]; d.ellipse((98, 66, 158, 126), (226, 255, 246)); ab(14, umriss(im))
    im, d = neu(); d.rounded_rectangle((52, 24, 72, 236), 8, (206, 150, 96)); d.ellipse((44, 12, 80, 48), G); d.polygon([(72, 48), (140, 36), (216, 56), (216, 150), (140, 130), (72, 144)], (252, 240, 214)); d.polygon([(72, 48), (140, 36), (216, 56), (216, 74), (140, 54), (72, 66)], (226, 84, 84)); d.polygon([(72, 126), (140, 112), (216, 132), (216, 150), (140, 130), (72, 144)], (226, 84, 84)); d.ellipse((118, 66, 160, 108), G); ab(15, umriss(im))
    im, d = neu(); d.rounded_rectangle((66, 30, 84, 236), 8, (206, 150, 96)); d.polygon([(84, 48), (212, 100), (84, 152)], (240, 196, 74)); d.polygon([(84, 48), (124, 64), (124, 136), (84, 152)], (232, 110, 90)); ab(16, umriss(im))
    im, d = neu(); d.pieslice((40, 130, 216, 300), 180, 360, (96, 142, 190)); d.ellipse((74, 58, 182, 166), (252, 212, 180)); d.ellipse((30, 62, 226, 96), (240, 208, 120)); d.pieslice((78, 20, 178, 132), 180, 360, (240, 208, 120)); d.rectangle((78, 64, 178, 78), (214, 92, 84)); [d.ellipse((x - 8, 104, x + 8, 122), (58, 44, 60)) for x in (106, 150)]; d.arc((106, 112, 150, 148), 20, 160, (150, 70, 70), 7); ab(17, umriss(im))
    im, d = neu(); [(im.alpha_composite(q.rotate(w, center=(128, 128)))) for w, f in ((32, (206, 150, 96)), (-30, (170, 112, 70))) for q in [Image.new('RGBA', (k, k))] if ImageDraw.Draw(q).rounded_rectangle((22, 98, 234, 158), 8, f) is None]; d = ImageDraw.Draw(im); [d.ellipse((x - 9, y - 9, x + 9, y + 9), (230, 234, 244)) for x, y in ((60, 88), (196, 88), (60, 168), (196, 168))]; ab(18, umriss(im))
    im, d = neu(); d.pieslice((28, 140, 228, 300), 180, 360, (146, 112, 92)); d.line([(118, 150), (112, 104), (140, 70), (170, 74), (178, 102), (160, 112)], (196, 146, 104), 26, 'curve'); d.ellipse((99, 92, 125, 118), (196, 146, 104)); d.ellipse((60, 70, 116, 104), (120, 180, 96)); ab(19, umriss(im))
    im, d = neu(); d.ellipse((108, 178, 148, 218), (214, 150, 60)); d.pieslice((66, 50, 190, 190), 180, 360, G); d.polygon([(66, 118), (190, 118), (214, 188), (42, 188)], G); d.rounded_rectangle((34, 172, 222, 198), 12, (238, 178, 60)); [d.ellipse((128 + q * 34 - 32, 26, 128 + q * 34 + 32, 70), (232, 80, 84)) for q in (-1, 1)]; d.ellipse((112, 32, 144, 64), (196, 58, 72)); ab(20, umriss(im))
    im, d = neu(); [d.ellipse((x - b, y - b * .8, x + b, y + b * .8), f) for x, y, b, f in ((70, 176, 50, (206, 224, 246)), (186, 176, 52, (206, 224, 246)), (128, 150, 74, (240, 247, 255)), (128, 108, 44, (255, 255, 255)))]; [d.line([(x, 104), (x + q, 40)], (134, 178, 96), 20) for x, q in ((104, -14), (152, 14))]; [d.ellipse((x - 20, 24, x + 20, 50), (92, 74, 88)) for x in (84, 172)]; ab(21, umriss(im))
    im, d = neu(); d.polygon([(66, 176), (92, 84), (128, 52), (164, 84), (190, 176)], (236, 84, 90)); d.polygon([(82, 124), (90, 92), (166, 92), (174, 124)], (255, 255, 255)); d.rounded_rectangle((44, 162, 212, 214), 24, (244, 249, 255)); d.ellipse((96, 16, 160, 80), (244, 249, 255)); ab(22, umriss(im))
    im, d = neu()
    for q in range(6):
        c, z = math.cos(q * math.pi / 3 + math.pi / 6), math.sin(q * math.pi / 3 + math.pi / 6); o = lambda a, b: (128 + a * c - b * z, 128 + a * z + b * c)
        d.line([o(0, 0), o(96, 0)], G, 22); [d.line([o(50, 0), o(80, v * 34)], (255, 236, 160), 16) for v in (-1, 1)]
    d.ellipse((104, 104, 152, 152), (255, 248, 214)); ab(23, umriss(im))
    bl.save(f'{ZIEL}/welt.png')

def buchseite():
    """Bilderbuchseite 1280 x 720: Papier mit einem Fenster, durch das man das Bild sieht."""
    s = 2; W, H = 1280 * s, 720 * s; f = np.asarray(Image.fromarray((nahtlos(512, ((3, 1), (9, .4)), 31) * 255).astype(np.uint8)).resize((W, W), Image.BICUBIC))[:H] / 255; bild = np.array([250.0, 238, 210]) - (f[..., None] > .6) * np.array([5, 7, 10])
    y, x = np.mgrid[0:H, 0:W]; rand = np.minimum(np.minimum(x, W - x), np.minimum(y, H - y)) / s; bild -= np.clip(1 - rand / 46, 0, 1)[..., None] ** 2 * np.array([44, 58, 70]); im = Image.fromarray(np.clip(bild, 0, 255).astype(np.uint8)).convert('RGBA')
    a = Image.new('L', (W, H), 255); ImageDraw.Draw(a).rounded_rectangle([q * s for q in (100, 38, 1180, 508)], 40 * s, 0); d = ImageDraw.Draw(im); BR, GO = (134, 92, 70), (232, 184, 84)
    d.rounded_rectangle([q * s for q in (86, 24, 1194, 522)], 52 * s, BR); d.rounded_rectangle([q * s for q in (91, 29, 1189, 517)], 48 * s, GO); d.rounded_rectangle([q * s for q in (96, 34, 1184, 512)], 44 * s, BR)
    for cx, cy in ((104, 42), (1176, 42), (104, 504), (1176, 504)): d.polygon([((cx + math.sin(q * math.pi / 5) * (26 if q % 2 == 0 else 12)) * s, (cy - math.cos(q * math.pi / 5) * (26 if q % 2 == 0 else 12)) * s) for q in range(10)], GO, BR, 3 * s)
    im.putalpha(a); im.resize((1280, 720), Image.LANCZOS).save(f'{ZIEL}/buch.png', optimize=True)

# ---------- Kostüme ----------
# Die Farbbilder der Helden sind acht mal vier Felder mit Farbverlauf. Ein Kostüm färbt Felder um und bringt eigene Teile
# mit, deren Farben in der untersten Reihe liegen (die nutzt keine Heldenfigur).
def kostuem(quell, name, nr, felder, teile):
    """felder: {(Spalte, Reihe): (oben, unten)}. teile: [(Knochen, [Körper])]. Schreibt das Farbbild, gibt die Teile für figur zurück."""
    bild = np.asarray(Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/{quell}.glb')[0]).bild().resize((256, 256), Image.LANCZOS)).astype(float).copy()
    farben = sorted({c[:3] for _, L in teile for x in L for c in x[2]})
    if len(farben) > 64: raise ValueError(f'{name} {nr}: {len(farben)} Farben')
    for (s, r), (o, u) in felder.items():
        y = np.linspace(0, 1, 64)[:, None, None]; feld = np.array(o, float) * (1 - y) + np.array(u, float) * y; bild[r * 64:r * 64 + 64, s * 32:s * 32 + 32] = feld
        bild[r * 64 + 5:r * 64 + 59, s * 32 + 27:s * 32 + 31] = np.array(o, float) * .6 + np.array(u, float) * .4
    ort = {}
    for i, c in enumerate(farben):  # 64 kleine Farbkacheln, 16 breit
        s, z = i % 16, i // 16; bild[192 + z * 16:208 + z * 16, s * 16:s * 16 + 16] = c; ort[c] = ((s + .5) / 16, .75 + (z + .5) / 16)
    Image.fromarray(np.clip(bild, 0, 255).astype(np.uint8)).save(f'{ZIEL}/{name}-k{nr}.png', optimize=True)
    aus = []
    for knochen, L in teile: P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); aus.append((knochen, np.array(P, float), np.array(N, float), np.array([ort[c[:3]] for c in C])))
    return aus

def feder(a, b, r, dick, farbe):
    """Flache Feder von a nach b, Fläche nach vorn."""
    a, b = np.array(a, float), np.array(b, float); d = b - a; l = np.linalg.norm(d); y = d / l; x = np.cross(y, (0, 0, 1)); x = x / np.linalg.norm(x); R = np.array([x, y, np.cross(x, y)]).T
    P, N, C = ei((0, 0, 0), (r, l * .55, dick), farbe, 9); return [R @ p + (a + b) / 2 for p in P], [R @ n for n in N], C

def oberseite(quell, teil):
    """Höhe eines angehefteten Teils über (x, z) in Modellmaßen, damit Verzierungen genau aufliegen."""
    g = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/{quell}.glb')[0]); j = g.j; gel = j['skins'][0]['joints']; ibm = g.acc(j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float); D = []
    for ni, k in enumerate(j['nodes']):
        if k.get('name') != teil: continue
        m = np.eye(4); x = ni
        while x not in gel: m = lokal(j['nodes'][x]) @ m; x = g.vater[x]
        m = np.linalg.inv(ibm[gel.index(x)]) @ m
        for q in j['meshes'][k['mesh']]['primitives']: p = g.acc(q['attributes']['POSITION']).astype(float) @ m[:3, :3].T + m[:3, 3]; D.append(p[g.acc(q['indices']).reshape(-1).astype(int)].reshape(-1, 3, 3))
    D = np.concatenate(D)
    def hoch(x, z):
        best = -9
        for a, b, c in D:
            n = (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2])
            if abs(n) < 1e-9: continue
            u = ((x - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (z - a[2])) / n; v = ((b[0] - a[0]) * (z - a[2]) - (x - a[0]) * (b[2] - a[2])) / n
            if u >= 0 and v >= 0 and u + v <= 1: best = max(best, a[1] + u * (b[1] - a[1]) + v * (c[1] - a[1]))
        return best
    return hoch

def koenigskrone(y, r, neig=0):
    """Krone für die goldenen Kostüme, sitzt auf Hut oder Helm."""
    GO, GD, RT, BL = (255, 220, 96), (222, 160, 48), (232, 72, 92), (88, 160, 246)
    L = [scheibe(y, .1, r, r * 1.02, GD, None, 16)]
    for q in range(8): w = q * math.pi / 4 + math.pi / 8; o = np.array((math.sin(w) * r, y + .08, math.cos(w) * r)); L += [ast(o, o + np.array((math.sin(w) * .05, .2, math.cos(w) * .05)), .075, .03, GO, 5), kugel(o + np.array((math.sin(w) * .05, .24, math.cos(w) * .05)), .045, GO, 1, 6), kugel(o + np.array((math.sin(w) * .02, -.03, math.cos(w) * .02)), .04, RT if q % 2 else BL, 1, 6)]
    return L

def sterne(orte):
    """Kleine goldene Sterne: (Ort, Größe, Blickrichtung um die Hochachse)"""
    L = []
    for m, r, w in orte:
        P, N, C = zacken((0, 0, 0), r, .5, r * .3, (255, 224, 110)); c, s = math.cos(w), math.sin(w); R = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]); L.append(([R @ p + np.array(m) for p in P], [R @ n for n in N], C))
    return L

# ---------- Besondere Kostüme ----------
# Für jeden Helden dieselben sechs: Biene, Eis, Feuer, Schattendrache, Hofnarr, Champion. Hier nur, wo bei wem der Kopf endet und wo der Umhang hängt.
# y, r: Kranz auf dem Kopf. hx, hy: Ansatz der Hörner. z: Rücken. vorn: Stirn. brust: Platz für den Orden, None: Dort hängt schon etwas
BESONDER = {'ritter': dict(y=2.2, r=.47, hx=.36, hy=2.24, z=-.47, vorn=(2.12, .62), brust=.47), 'magier': dict(y=2.0, r=.5, hx=.3, hy=2.3, z=-.4, vorn=(2.1, .5), brust=.42),
            'schuetze': dict(y=2.06, r=.5, hx=.36, hy=2.1, z=-.46, vorn=(2.1, .52), brust=.42), 'schnitzer': dict(y=2.24, r=.42, hx=.2, hy=2.36, z=-.46, vorn=(2.2, .47), brust=None),
            'klapper': dict(y=2.02, r=.37, hx=.24, hy=2.08, z=-.3, vorn=(2.04, .36), brust=.34)}

def haut(ecken, farbe):
    """Dünne Fläche aus einem Fächer um die erste Ecke, von beiden Seiten zu sehen."""
    e = [np.array(q, float) for q in ecken]; P, N, C = [], [], []
    for a, b in zip(e[1:], e[2:]):
        n = np.cross(a - e[0], b - e[0]); n = n / np.linalg.norm(n)
        for v in (1, -1): P += [q + n * .012 * v for q in ((e[0], a, b) if v > 0 else (e[0], b, a))]; N += [n * v] * 3; C += [tuple(farbe) + (255,)] * 3
    return P, N, C

def besondere(held):
    h = BESONDER[held]; y, r, z = h['y'], h['r'], h['z']; hart = held == 'klapper'; m = 5 if hart else 6  # Klapper hat schon viele Ecken
    WE, GO, GD, SW = (255, 255, 250), (255, 214, 92), (222, 160, 48), (48, 40, 62)
    rund = lambda n, ab=0.: [ab + q * 2 * math.pi / n for q in range(n)]
    kopf, brust, huefte = [[] for _ in range(6)], [[] for _ in range(6)], [[] for _ in range(6)]
    # 0 Biene: Fühler, vier Flügel, Streifen auf dem Umhang, Stachel
    GE, BR = (255, 210, 72), (74, 50, 52)
    for s in (-1, 1):
        a, b, c = np.array((s * .13, y + .02, .16)), np.array((s * .24, y + .34, .22)), np.array((s * .4, y + .5, .34))
        kopf[0] += [ast(a, b, .035, .03, BR, 5), ast(b, c, .03, .028, BR, 5), kugel(c, .1, GE, 1, 8)]
        for w, l, d, f in ((.75, .98, .26, (232, 246, 255)), (-.02, .7, .2, (200, 228, 250))): brust[0].append(feder((s * .1, 1.02, z - .04), (s * (.1 + math.cos(w) * l), 1.02 + math.sin(w) * l, z - .26), d, .03, f))
    brust[0] += [ei((0, 1.0 - .24 * k, z - .02 - .02 * k), (.37 + .02 * k, .065, .06), BR, 9) for k in range(3)]
    huefte[0] = [ast((0, .42, z + .02), (0, .36, z - .34), .1, .012, BR, 6)]
    # 1 Eis: Krone aus Kristallen, Kristallflügel, Zapfen auf den Schultern
    E1, E2, E3 = (226, 248, 255), (142, 212, 255), (92, 160, 246)
    kopf[1] = [scheibe(y - .02, .09, r, r * 1.02, E3, E2, 14)]
    for q, w in enumerate(rund(8)): o = np.array((math.sin(w) * r, y + .04, math.cos(w) * r)); g = .46 if q == 0 else .34 if q % 2 == 0 else .22; kopf[1].append(ast(o, o * (1.12, 1, 1.12) + (0, g, 0), .085, .012, E1 if q % 2 == 0 else E2, 5))
    for s in (-1, 1):
        for k, (w, l) in enumerate(((1.15, .82), (.62, .98), (.1, .74), (-.4, .46))): brust[1].append(ast((s * .12, 1.0, z), (s * (.12 + math.cos(w) * l), 1.0 + math.sin(w) * l, z - .2), .1, .012, (E1, E2, E1, E3)[k], 5))
        brust[1] += [ast((s * .4, 1.2, -.02), (s * .62, 1.46, -.06), .1, .012, E1, 5), ast((s * .46, 1.12, .06), (s * .72, 1.24, .06), .08, .012, E2, 5)]
    # 2 Feuer: Flammenkrone und Feuerfedern
    F1, F2, F3 = (255, 232, 110), (255, 158, 52), (238, 74, 44)
    for q, w in enumerate(rund(9)):
        o = np.array((math.sin(w) * r * .92, y - .02, math.cos(w) * r * .92)); g = .5 if q == 0 else (.42, .3, .36)[q % 3]; k = o * (1.1, 1, 1.1) + (0, g * .5, 0); e = o * (.98, 1, .98) + (.05 * (-1) ** q, g, -.04)
        kopf[2] += [ast(o, k, .1, .1, F3, m), ast(k, e, .1, .012, F2, m)]
    kopf[2] += [ast((0, y, 0), (.03, y + .52, -.04), .26, .02, F1, 7)]
    for s in (-1, 1):
        for k, (w, l) in enumerate(((1.25, .74), (.88, .98), (.5, 1.02), (.12, .84), (-.3, .56))): brust[2].append(feder((s * .1, 1.0, z - .02 * k), (s * (.1 + math.cos(w) * l), 1.0 + math.sin(w) * l, z - .22 - .02 * k), .13, .04, (F1, F2, F3, F2, F3)[k]))
        brust[2] += [feder((s * .1, 1.0, z - .06), (s * (.1 + math.cos(w) * .5), 1.0 + math.sin(w) * .5, z - .24), .09, .04, F1) for w in (.85, .3)]
    # 3 Schattendrache: Hörner, Zacken, große Flügel, Schwanz
    D1, D2, D3 = (92, 74, 140), (176, 62, 206), (255, 110, 214)
    hx, hy = h['hx'], h['hy']
    for s in (-1, 1):
        a, b, c = np.array((s * hx, hy, .06)), np.array((s * (hx + .24), hy + .2, -.02)), np.array((s * (hx + .2), hy + .52, .1))
        kopf[3] += [ast(a, b, .11, .085, (236, 222, 236), 6), ast(b, c, .085, .012, (236, 222, 236), 6)]
        A, S = np.array((s * .1, 1.02, z)), np.array((s * .5, 1.62, z - .16)); T = [np.array(q) for q in ((s * 1.22, 1.62, z - .34), (s * 1.16, 1.02, z - .32), (s * .74, .62, z - .26), (s * .14, .56, z - .08))]
        rand = [T[0]]
        for u, v in zip(T, T[1:]): rand += [(u + v) / 2 * .74 + S * .26, v]
        brust[3] += [haut([S] + rand + [A], D2), ast(A, S, .07, .06, D1, m)] + [ast(S, t, .05, .02, D1, 5) for t in T[:3]] + [ast(S, S + (s * .02, .2, .02), .05, .01, (236, 222, 236), 5)]
    kopf[3] += [ast((0, h['vorn'][0] + .16 - .02 * k * k + .06, .3 - .24 * k), (0, h['vorn'][0] + .44 - .05 * k * k, .2 - .27 * k), .1 - .012 * k, .012, D3, 5) for k in range(3)] + [ei((0, h['vorn'][0], h['vorn'][1]), (.09, .12, .05), D3, 7)]
    huefte[3] = [ast((0, .44, z + .12), (.06, .2, z - .34), .15, .11, D1, 7), ast((.06, .2, z - .34), (.24, .26, z - .74), .11, .06, D1, 7), ast((.24, .26, z - .74), (.34, .5, z - .92), .06, .03, D1, 6)] + [haut([(.34, .46, z - .9), (.22, .62, z - .92), (.38, .84, z - .98), (.5, .58, z - .92)], D3)]
    # 4 Hofnarr: Kappe mit drei Zipfeln und Glöckchen, bunter Kragen
    N1, N2, N3 = (240, 76, 146), (52, 196, 196), (255, 206, 72)
    kopf[4] = [ei((s * .035, y - .04, -.02), (r * 1.02, .26, r * 1.02), f, 11) for s, f in ((-1, N1), (1, N2))]
    for f, a, b, c in ((N1, (-.22, y + .1, .04), (-.52, y + .42, .08), (-.86, y + .2, .14)), (N2, (.22, y + .1, .04), (.52, y + .42, .08), (.86, y + .2, .14)), (N3, (0, y + .14, -.08), (0, y + .56, -.22), (0, y + .42, -.6))):
        kopf[4] += [ast(a, b, .2, .13, f, 7), ast(b, c, .13, .045, f, 7), kugel(np.array(c) + (0, -.05, 0), .1, GO, 1, 8), ei(np.array(c) + (0, -.09, .07), (.05, .02, .04), GD, 5)]
    kopf[4] += [ei((math.sin(w) * r * 1.03, y - .1, math.cos(w) * r * 1.03 - .02), (.1, .07, .1), (N3, WE)[q % 2], 6) for q, w in enumerate(rund(10))]
    kr = .34 if hart else .42
    for q, w in enumerate(rund(10)): brust[4] += [ast((math.sin(w) * kr * .7, 1.24, math.cos(w) * kr * .7), (math.sin(w) * kr * 1.35, 1.1, math.cos(w) * kr * 1.35), .13, .03, (N1, N3, N2)[q % 3] if q < 9 else WE, 5)] + ([kugel((math.sin(w) * kr * 1.38, 1.08, math.cos(w) * kr * 1.38), .045, GO, 1, 5)] if q % 2 == 0 else [])
    if not hart: brust[4] += [zacken((x, u, z - .05), .13, .7, .03, f, 4) for x, u, f in ((-.15, .82, N3), (.15, .82, N1), (0, .58, WE), (-.17, .36, N1), (.17, .36, N3))]
    # 5 Champion: Lorbeerkranz, zwei Fahnen auf dem Rücken, Orden
    L1, L2 = (255, 224, 104), (228, 168, 56)
    for s in (-1, 1):
        for k in range(6): w = s * (.32 + .47 * k); o = np.array((math.sin(w) * r * 1.04, y - .03 + .02 * k, math.cos(w) * r * 1.04)); t = np.array((math.sin(w - s * .5) * r * 1.3, y + .17 + .02 * k, math.cos(w - s * .5) * r * 1.3)); kopf[5].append(ast(o, (o + t) / 2, .05, .085, L1 if k % 2 else L2, 5)); kopf[5].append(ast((o + t) / 2, t, .085, .01, L1 if k % 2 else L2, 5))
        a, b = np.array((s * .2, .62, z - .06)), np.array((s * .52, 2.3, z - .2)); q = lambda u, v: a + (b - a) * u + np.array((s * v, 0, -.04 * v)); R1, R2 = (232, 62, 72), (255, 255, 250)
        brust[5] += [ast(a, b, .035, .03, GD, 5), kugel(b, .075, GO, 1, 7), haut([q(.97, 0), q(.99, .56), q(.86, .46), q(.72, .58), q(.7, 0)], R1), haut([q(.68, 0), q(.7, .5), q(.63, .48), q(.61, 0)], R2)]
        P, N, C = zacken((0, 0, 0), .11, .5, .035, GO); mi = q(.855, .24); brust[5].append(([p + mi for p in P], N, C))
    kopf[5] += [ei((0, h['vorn'][0] + .02, h['vorn'][1]), (.1, .1, .06), (232, 62, 72), 8)]
    if h['brust']: brust[5] += [ei((0, .92, h['brust']), (.12, .12, .04), GO, 9), haut([(-.1, 1.16, h['brust'] - .06), (0, .96, h['brust'] + .03), (.1, 1.16, h['brust'] - .06)], (88, 150, 246))]
    # Farben der Figur: haupt (Rüstung, Hut, Fell), stoff, rand
    F = [((255, 216, 88), (238, 160, 40)), ((112, 78, 62), (62, 42, 48)), ((255, 236, 170), (228, 176, 84))], [((226, 246, 255), (126, 184, 238)), ((104, 168, 246), (46, 88, 184)), ((255, 255, 255), (196, 222, 244))], \
        [((255, 138, 66), (200, 44, 40)), ((150, 42, 52), (84, 22, 44)), ((255, 228, 110), (226, 130, 40))], [((86, 70, 128), (38, 30, 68)), ((134, 54, 172), (66, 26, 106)), ((255, 120, 214), (166, 48, 156))], \
        [((244, 84, 150), (176, 40, 112)), ((56, 198, 198), (26, 124, 146)), ((255, 220, 100), (228, 156, 44))], [((255, 252, 240), (222, 206, 184)), ((224, 58, 68), (134, 26, 50)), ((255, 228, 116), (218, 146, 46))]
    felder = []
    for haupt, stoff, rand_ in F:
        felder.append({'ritter': {(3, 0): haupt, (7, 0): haupt, (4, 0): rand_, (6, 0): stoff, (0, 1): stoff, (1, 1): ((255, 255, 255), (206, 214, 234)), (2, 1): rand_, (3, 1): rand_, (5, 1): stoff, (6, 1): haupt, (7, 1): rand_},
                       'magier': {(1, 1): haupt, (0, 1): stoff, (5, 0): stoff, (2, 1): stoff, (4, 0): rand_, (3, 0): rand_}, 'schuetze': {(1, 1): haupt, (0, 1): stoff, (3, 0): rand_, (5, 0): rand_, (6, 0): rand_, (3, 2): stoff},
                       'schnitzer': {(7, 0): haupt, (2, 1): rand_, (0, 1): stoff, (3, 0): rand_, (6, 0): stoff, (3, 2): stoff}, 'klapper': {(1, 1): ((255, 248, 232), (232, 212, 190)), (5, 0): haupt, (6, 0): stoff, (7, 0): stoff, (3, 0): rand_}}[held])
    return [(f, [q for q in (('head', a), ('chest', b), ('hips', c)) if q[1]]) for f, a, b, c in zip(felder, kopf, brust, huefte)]

def helden():
    global SCHATTIERT; SCHATTIERT = False
    MB = {'nacht': ((74, 88, 196), (30, 26, 92)), 'lila': ((168, 120, 236), (84, 48, 160)), 'gold': ((255, 232, 128), (214, 138, 44)), 'gold2': ((240, 184, 76), (160, 92, 34)), 'weiss': ((255, 255, 255), (206, 214, 234)), 'rot': ((236, 80, 92), (138, 28, 60))}
    WE, SW, GO = (255, 255, 250), (48, 40, 62), (255, 214, 92)
    # Runa: Blumenritterin, Paladinin, Sternenritterin, Goldene Runa
    kranz = []
    for q in range(11):
        w = q * 2 * math.pi / 11; o = np.array((math.sin(w) * .6, 1.98 + .03 * (q % 2), math.cos(w) * .58 + (.1 if math.cos(w) > .5 else 0))); f = [(255, 150, 186), (255, 226, 110), (255, 255, 250)][q % 3]
        kranz += [ei(o, (.13, .07, .13), (96, 184, 92), 6)] + [kugel(o + np.array((math.cos(a) * .085 * math.cos(w), math.sin(a) * .085 + .02, -math.cos(a) * .085 * math.sin(w))) + .05 * np.array((math.sin(w), 0, math.cos(w))), .055, f, 1, 5) for a in (0, 1.257, 2.513, 3.77, 5.027)] + [kugel(o + .09 * np.array((math.sin(w), .2, math.cos(w))), .05, (250, 190, 60) if q % 3 != 1 else (240, 130, 70), 1, 5)]
    fluegel = []
    for s in (-1, 1):
        for k, (w, l) in enumerate(((1.2, .66), (.8, .6), (.38, .5), (-.05, .36))): fluegel.append(feder((s * .5, 1.9 - .06 * k, -.02 - .03 * k), (s * (.5 + math.cos(w) * l), 1.9 - .06 * k + math.sin(w) * l, -.1 - .05 * k), .15, .05, WE if k % 2 == 0 else (212, 226, 246)))
        fluegel.append(kugel((s * .56, 1.94, 0), .13, GO, 1, 8))
    runa = [({(3, 0): ((214, 246, 206), (112, 186, 138)), (7, 0): ((214, 246, 206), (112, 186, 138)), (4, 0): ((255, 170, 200), (214, 96, 146)), (0, 1): ((255, 176, 206), (222, 96, 150)), (2, 1): ((255, 236, 150), (232, 178, 80)), (3, 1): ((250, 252, 240), (170, 206, 176)), (5, 1): ((255, 170, 200), (214, 96, 146)), (6, 1): MB['weiss'], (6, 0): ((168, 124, 88), (118, 78, 60))}, [('head', kranz)]),
            ({(3, 0): MB['weiss'], (7, 0): MB['weiss'], (4, 0): MB['gold'], (6, 0): MB['gold2'], (0, 1): ((96, 160, 250), (34, 70, 176)), (1, 1): MB['weiss'], (2, 1): MB['gold'], (3, 1): MB['gold'], (5, 1): ((96, 160, 250), (34, 70, 176)), (6, 1): MB['weiss'], (7, 1): MB['gold2']}, [('head', fluegel + [zacken((0, 2.12, .66), .17, .5, .07, GO)])]),
            ({(3, 0): MB['nacht'], (7, 0): MB['nacht'], (4, 0): MB['lila'], (6, 0): MB['gold2'], (0, 1): MB['lila'], (1, 1): MB['weiss'], (2, 1): MB['gold'], (3, 1): MB['gold'], (5, 1): MB['nacht'], (6, 1): MB['lila'], (7, 1): MB['lila']}, [('head', sterne([((0, 2.66, .06), .3, 0), ((-.5, 2.1, .32), .11, -.9), ((.5, 2.1, .32), .11, .9), ((-.56, 1.72, .12), .08, -1.3), ((.56, 1.72, .12), .08, 1.3)])), ('chest', sterne([((0, .74, -.46), .19, math.pi), ((-.22, .4, -.45), .1, math.pi), ((.2, .34, -.45), .08, math.pi)]))]),
            ({(3, 0): MB['gold'], (7, 0): MB['gold'], (4, 0): MB['gold2'], (6, 0): MB['rot'], (0, 1): MB['rot'], (1, 1): MB['weiss'], (2, 1): MB['gold'], (3, 1): MB['gold'], (5, 1): MB['rot'], (6, 1): MB['gold'], (7, 1): MB['gold2']}, [('head', (koenigskrone(2.24, .47)))])]
    # Pimm: Pilzzauberer, Eulenzauberer, Sternenzauberer, Goldener Pimm
    hoch = oberseite('Mage', 'Mage_Hat'); rand = lambda w, r=.74: np.array((math.sin(w) * r, hoch(math.sin(w) * r, math.cos(w) * r) + .01, math.cos(w) * r))
    punkte = [ei(rand(w), (g, g * .62, g), WE, 8) for w, g in ((.42, .17), (1.35, .15), (2.4, .17), (3.5, .15), (4.55, .17), (5.6, .16))] + [ei(m, (g, g, g * .7), WE, 8) for m, g in (((.12, 2.42, .2), .1), ((-.24, 2.26, .27), .08), ((.3, 2.3, -.05), .09), ((-.2, 2.5, -.12), .08), ((.05, 2.3, -.5), .09))]
    eule = augen(.2, 2.16, .44, .19, wohin=(0, 0)) + [ei((s * .2, 2.16, .38), (.25, .25, .1), (250, 220, 170), 10) for s in (-1, 1)] + [ast((0, 2.1, .56), (0, 1.96, .66), .07, .02, (250, 170, 60), 6)] + [ast((s * .3, 2.3, .22), (s * .46, 2.62, .16), .1, .02, (150, 104, 74), 6) for s in (-1, 1)]
    federn = [ei((s * (.3 + .09 * k), .98 - .17 * k, -.3 - .02 * k), (.1, .2, .05), [(196, 150, 104), (150, 104, 74), (236, 206, 160)][k], 7) for s in (-1, 1) for k in range(3)]
    pimm = [({(1, 1): ((255, 104, 92), (196, 34, 52)), (0, 1): ((255, 240, 212), (212, 172, 128)), (5, 0): ((255, 244, 222), (226, 196, 158)), (2, 1): ((255, 104, 92), (196, 34, 52)), (4, 0): ((188, 132, 92), (124, 80, 60)), (3, 0): MB['gold']}, [('head', punkte)]),
            ({(1, 1): ((190, 142, 100), (112, 76, 58)), (0, 1): ((222, 184, 136), (142, 98, 70)), (5, 0): ((96, 150, 110), (52, 96, 78)), (2, 1): ((190, 142, 100), (112, 76, 58)), (4, 0): ((110, 166, 122), (56, 100, 80)), (3, 0): MB['gold']}, [('head', eule), ('chest', federn)]),
            ({(1, 1): ((44, 40, 120), (96, 206, 224)), (0, 1): ((64, 60, 160), (92, 196, 220)), (5, 0): MB['gold'], (2, 1): MB['nacht'], (4, 0): MB['gold2'], (3, 0): MB['weiss']}, [('head', sterne([(rand(w, .8) + (0, .06, 0), g, w) for w, g in ((.55, .17), (5.6, .14), (1.6, .14), (4.6, .15), (2.6, .15), (3.7, .13))] + [((0, 2.42, .2), .15, 0), ((0, 2.78, -.5), .2, 0)]))]),
            ({(1, 1): MB['gold'], (0, 1): MB['rot'], (5, 0): MB['rot'], (2, 1): MB['gold'], (4, 0): MB['gold2'], (3, 0): MB['weiss']}, [('head', (koenigskrone(2.02, .5)))])]
    # Finn: Fuchs, Pirat, Sternenschütze, Goldener Finn
    OR, CR = (246, 146, 62), (255, 244, 222)
    fuchs = [x for s in (-1, 1) for x in (ast((s * .33, 2.05, .02), (s * .47, 2.58, .02), .2, .02, OR, 7), ast((s * .33, 2.08, .12), (s * .45, 2.46, .08), .12, .015, CR, 6), kugel((s * .475, 2.56, .02), .05, (110, 60, 50), 1, 6))] + [ei((0, 2.02, .52), (.09, .06, .07), SW, 7)]
    schwanz = [ast((0, .52, -.32), (.06, .36, -.66), .09, .17, OR, 8), ast((.06, .36, -.66), (.16, .62, -.98), .17, .2, OR, 8), ast((.16, .62, -.98), (.24, 1.02, -1.02), .2, .05, CR, 8)]
    def krempe(w): return 2.0 + .3 * abs(math.sin(1.5 * w)) ** 1.5
    hut = [ei((0, 2.12, 0), (.46, .34, .44), (52, 46, 74), 12)]
    for q in range(24):
        a, b = q * math.pi / 12, (q + 1) * math.pi / 12; f = lambda w, r, h: np.array((math.sin(w) * r, h, math.cos(w) * r))
        A, B, D, E_ = f(a, .5, 2.0), f(b, .5, 2.0), f(b, .82 - .12 * abs(math.sin(1.5 * b)), krempe(b)), f(a, .82 - .12 * abs(math.sin(1.5 * a)), krempe(a)); n = np.cross(E_ - A, B - A); n = n / np.linalg.norm(n); n = n if n[1] > 0 else -n
        for v in (1, -1):
            e = [A, E_, D, A, D, B] if (np.dot(np.cross(E_ - A, D - A), n) > 0) == (v > 0) else [A, D, E_, A, B, D]; hut.append(([p + n * .012 * v for p in e], [n * v] * 6, [(60, 52, 84, 255)] * 6))
        hut.append(ast(E_, D, .03, .03, GO, 5))
    hut += [ei((0, 2.26, .43), (.12, .11, .05), WE, 8), ei((0, 2.16, .45), (.07, .05, .04), WE, 6)] + [kugel((s * .045, 2.26, .48), .03, SW, 1, 5) for s in (-1, 1)] + [ast((-.17, 2.08, .45), (.17, 2.2, .45), .022, .022, WE, 5), ast((.17, 2.08, .45), (-.17, 2.2, .45), .022, .022, WE, 5)]
    klappe = [ei((-.19, 1.62, .5), (.11, .1, .04), SW, 8), ast((-.12, 1.7, .5), (.4, 1.92, .36), .018, .018, SW, 5), ast((-.28, 1.66, .47), (-.46, 1.76, .3), .018, .018, SW, 5)]
    finn = [({(1, 1): ((255, 172, 90), (214, 92, 40)), (0, 1): ((250, 150, 70), (176, 72, 40)), (1, 0): ((255, 244, 222), (232, 206, 170)), (3, 0): ((255, 244, 222), (226, 196, 158)), (3, 2): ((150, 92, 70), (92, 54, 50)), (5, 0): ((150, 92, 70), (92, 54, 50))}, [('head', fuchs), ('hips', schwanz)]),
            ({(1, 1): ((244, 88, 84), (176, 34, 52)), (0, 1): ((78, 98, 160), (34, 42, 92)), (3, 0): MB['weiss'], (5, 0): ((120, 80, 62), (74, 46, 44)), (6, 0): MB['gold2'], (3, 2): ((78, 98, 160), (34, 42, 92))}, [('head', hut + klappe)]),
            ({(1, 1): MB['nacht'], (0, 1): MB['lila'], (3, 0): MB['gold'], (5, 0): MB['gold2'], (6, 0): MB['gold'], (3, 2): MB['nacht']}, [('head', sterne([((0, 2.12, .52), .17, 0), ((-.46, 2.02, .28), .1, -.9), ((.46, 2.02, .28), .1, .9), ((-.57, 1.66, -.04), .09, -1.5), ((.57, 1.66, -.04), .09, 1.5)])), ('chest', sterne([((0, .74, -.46), .19, math.pi), ((-.22, .4, -.45), .1, math.pi), ((.2, .34, -.45), .08, math.pi)]))]),
            ({(1, 1): MB['gold'], (0, 1): MB['rot'], (3, 0): MB['weiss'], (5, 0): MB['gold2'], (6, 0): MB['gold'], (3, 2): MB['rot']}, [('head', (koenigskrone(2.08, .5)))])]
    # Tamo: Panda, Drache, Sternenbär, Goldener Tamo
    BA, SCHW = (56, 50, 66), (44, 40, 54)
    panda = [ei((s * .44, 2.26, 0), (.2, .2, .13), BA, 9) for s in (-1, 1)] + [ei((s * .22, 2.06, .47), (.13, .11, .08), BA, 8) for s in (-1, 1)] + [kugel((s * .2, 2.08, .55), .035, WE, 1, 5) for s in (-1, 1)]
    bambus = [ast((.02, .5, -.44), (.3, 1.42, -.5), .05, .05, (124, 196, 92), 6)] + [ei(m, (.16, .035, .06), (96, 168, 78), 6) for m in ((.42, 1.38, -.5), (.14, 1.3, -.5), (.34, 1.12, -.52))] + [scheibe(-.03, .05, .06, .06, (88, 150, 72), None, 6, 1, (.02 + .28 * k, .5 + .92 * k, -.44 - .06 * k)) for k in (.3, .62)]
    gelb = (255, 214, 92)
    drache = [ast((0, 2.34 - .02 * k * k, .22 - .26 * k), (0, 2.66 - .06 * k * k, .1 - .3 * k), .12 - .01 * k, .015, gelb, 5) for k in range(4)] + [ast((s * .4, 2.2, -.1), (s * .56, 2.62, -.26), .1, .02, CR, 6) for s in (-1, 1)] + augen(.33, 1.97, .44, .12) + [kugel((s * .13, 1.93, .72), .035, SW, 1, 5) for s in (-1, 1)]
    ruecken = [ast((0, 1.0 - .26 * k, -.36), (0, 1.02 - .26 * k, -.62 + .03 * k), .12, .015, gelb, 5) for k in range(3)]
    dschwanz = [ast((0, .46, -.32), (.05, .22, -.72), .16, .11, (222, 70, 74), 8), ast((.05, .22, -.72), (.2, .3, -1.1), .11, .05, (222, 70, 74), 8), ast((.2, .3, -1.1), (.27, .44, -1.28), .13, .015, gelb, 5)]
    tamo = [({(7, 0): MB['weiss'], (2, 1): ((255, 255, 255), (222, 226, 238)), (0, 1): ((140, 206, 108), (72, 142, 78)), (3, 0): ((110, 176, 96), (58, 112, 70)), (6, 0): (BA, SCHW), (3, 2): (BA, SCHW), (2, 0): (BA, SCHW)}, [('head', panda), ('chest', bambus)]),
            ({(7, 0): ((250, 104, 92), (170, 38, 66)), (2, 1): ((255, 232, 164), (232, 176, 96)), (0, 1): ((96, 72, 120), (52, 38, 80)), (3, 0): MB['gold'], (6, 0): ((206, 62, 70), (128, 32, 56)), (3, 2): ((96, 72, 120), (52, 38, 80))}, [('head', drache), ('chest', ruecken), ('hips', dschwanz)]),
            ({(7, 0): MB['nacht'], (2, 1): MB['lila'], (0, 1): MB['lila'], (3, 0): MB['gold'], (6, 0): MB['gold2'], (3, 2): MB['nacht']}, [('head', sterne([((0, 2.3, .4), .17, 0), ((-.36, 2.02, .5), .09, -.5), ((.36, 2.02, .5), .09, .5), ((-.56, 1.84, .1), .1, -1.4), ((.56, 1.84, .1), .1, 1.4)])), ('chest', sterne([((0, .74, -.46), .19, math.pi), ((-.22, .4, -.45), .1, math.pi), ((.2, .34, -.45), .08, math.pi)]))]),
            ({(7, 0): MB['gold'], (2, 1): MB['weiss'], (0, 1): MB['rot'], (3, 0): MB['gold2'], (6, 0): MB['rot'], (3, 2): MB['rot']}, [('head', (koenigskrone(2.3, .36)))])]
    K = {ziel: [kostuem(quell, ziel, i + 1, f, t) for i, (f, t) in enumerate(L + besondere(ziel))] for quell, ziel, L in (('Knight', 'ritter', runa), ('Mage', 'magier', pimm), ('Rogue_Hooded', 'schuetze', finn), ('Barbarian', 'schnitzer', tamo))}
    lauf = ['Walking_Backwards', 'Running_Strafe_Left', 'Running_Strafe_Right', 'Jump_Idle', 'Jump_Full_Short']
    ritter = ['Idle', 'Running_A', '1H_Melee_Attack_Slice_Diagonal', '1H_Melee_Attack_Slice_Horizontal', '1H_Melee_Attack_Chop', '2H_Melee_Attack_Spin', '2H_Melee_Attack_Spinning', 'Blocking', 'Block_Hit', 'Hit_A', 'Cheer', 'Sit_Floor_Idle', 'Block_Attack', '2H_Melee_Attack_Chop'] + lauf
    schwer = [a for a in ritter if '1H_Melee' not in a]
    kn = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/Knight.glb')[0]).bild(); stoff = [farbe_uv(kn, c) for c in ((150, 100, 64), (176, 184, 200), (232, 176, 70))]
    figur('Knight', 'ritter', {'1H_Sword', 'Badge_Shield', 'Knight_Helmet', 'Knight_Cape'}, ritter, klinge='1H_Sword', kostueme=K['ritter'])
    figur('Knight', 'ritter_hammer', {'Badge_Shield', 'Knight_Helmet', 'Knight_Cape'}, schwer + ['2H_Melee_Attack_Slice'], ('handslot.r', hammer(*stoff)), 'extra', K['ritter'])
    figur('Knight', 'ritter_speer', {'Badge_Shield', 'Knight_Helmet', 'Knight_Cape'}, schwer + ['1H_Melee_Attack_Stab'], ('handslot.r', speer(*stoff)), 'extra', K['ritter'])
    figur('Mage', 'magier', {'2H_Staff', 'Mage_Hat', 'Mage_Cape'}, ['Idle', 'Running_A', 'Spellcast_Shoot', 'Spellcast_Raise', 'Dodge_Forward', 'Hit_A', 'Cheer', 'Sit_Floor_Idle', '2H_Melee_Attack_Chop'] + lauf, kostueme=K['magier'])
    rog = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/Rogue_Hooded.glb')[0]).bild()
    figur('Rogue_Hooded', 'schuetze', {'Rogue_Cape'}, ['Idle', 'Running_A', '1H_Ranged_Aiming', '1H_Ranged_Shoot', 'Spellcast_Raise', 'Rolle', 'Hit_A', 'Cheer', 'Sit_Floor_Idle', 'Throw', '2H_Melee_Attack_Chop'] + lauf, ('handslot.r', bogen(farbe_uv(rog, (150, 95, 60)), farbe_uv(rog, (235, 235, 230)))), kostueme=K['schuetze'])
    SCHATTIERT = True; schnitzer(K['schnitzer'])

def ruestkammer():
    """Dorf: Zelt der Rüstkammer, Waffenständer und Übungspuppe. Vorderseite nach +z"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    BALK, HOLZ, HELL, GO, ST, ROT, WE, STROH = (128, 84, 60), (176, 118, 76), (214, 164, 108), (250, 204, 84), (206, 214, 232), (222, 92, 92), (255, 244, 222), (238, 200, 112)
    def tuch(ecken, f):  # Viereck oder Dreieck, von beiden Seiten zu sehen
        P, N, C = [], [], []; e = [np.array(q, float) for q in ecken]; n = np.cross(e[1] - e[0], e[2] - e[0]); n = n / np.linalg.norm(n)
        for q in ((0, 1, 2), (0, 2, 3)) if len(e) == 4 else ((0, 1, 2),):
            for k in q: P.append(e[k] + n * .02); N.append(n); C.append(tuple(f) + (255,))
            for k in q[::-1]: P.append(e[k] - n * .02); N.append(-n); C.append(tuple(int(c * .8) for c in f) + (255,))
        return P, N, C
    # Zelt: vorn offen, hinten und seitlich Stoffbahnen, spitzes Streifendach mit Zacken am Rand
    X, Z, H, S = 2.55, 1.25, 2.55, 4.0; L = []
    for x in (-X, X):
        for z in (-Z, Z): L += [ast((x, 0, z), (x, H, z), .085, .075, BALK, 7), kugel((x, H + .05, z), .13, GO, 1, 8)]
    n = 10
    for k in range(n):  # Rückwand in Bahnen, leicht gewellt
        a, b = -X + 2 * X * k / n, -X + 2 * X * (k + 1) / n; w = .07 * (k % 2)
        L.append(tuch(((a, .05, -Z - w), (b, .05, -Z - .07 + w), (b, H, -Z), (a, H, -Z)), (240, 214, 178) if k % 2 else (226, 190, 148)))
    for s in (-1, 1):
        for k in range(4): a, b = -Z + 1.7 * k / 4, -Z + 1.7 * (k + 1) / 4; L.append(tuch(((s * X, .05, a), (s * X, .05, b), (s * X, H, b), (s * X, H, a)), (240, 214, 178) if k % 2 else (226, 190, 148)))
        L.append(ast((s * (X - .02), 1.5, Z - .62), (s * (X - .02), 1.5, Z - .3), .1, .1, ROT, 6))  # zusammengebundener Vorhang
    U = X + .35, Z + .4; first = .9
    rand = [(-U[0] + 2 * U[0] * k / 10, U[1]) for k in range(11)]
    for s in (1, -1):
        for k in range(10):
            a, b = rand[k], rand[k + 1]; f = ROT if k % 2 else WE; oa, ob = a[0] / U[0] * first, b[0] / U[0] * first
            e = ((a[0], H, s * a[1]), (b[0], H, s * b[1]), (ob, S, 0), (oa, S, 0)); L.append(tuch(e if s > 0 else e[::-1], f))
            m = ((a[0] + b[0]) / 2, H - .32, s * a[1]); e = ((a[0], H, s * a[1]), m, (b[0], H, s * b[1])); L.append(tuch(e if s > 0 else e[::-1], f))
    for s in (1, -1):
        for k in range(4):
            a, b = -U[1] + 2 * U[1] * k / 4, -U[1] + 2 * U[1] * (k + 1) / 4; f = ROT if k % 2 else WE
            e = ((s * U[0], H, a), (s * U[0], H, b), (s * first, S, 0)); L.append(tuch(e if s < 0 else e[::-1], f))
            e = ((s * U[0], H, a), (s * U[0], H - .32, (a + b) / 2), (s * U[0], H, b)); L.append(tuch(e if s > 0 else e[::-1], f))
    L += [ast((-first, S, 0), (first, S, 0), .08, .08, BALK, 6)] + [ast((s * first, S, 0), (s * first, S + .75, 0), .04, .03, BALK, 5) for s in (-1, 1)] + [tuch(((s * first, S + .75, 0), (s * first, S + .4, 0), (s * first + .55, S + .57, .06)), (104, 164, 246)) for s in (-1, 1)]
    # Schild über dem Eingang: zwei gekreuzte Schwerter auf Rot
    L += [scheibe(0, .07, .5, .5, HOLZ, ROT, 18, 1, (0, 0, 0))]
    P, N, C = L.pop(); R = lambda q: np.array((q[0], -q[2] + H + .32, q[1] + Z + .52)); L.append(([R(q) for q in P], [np.array((q[0], -q[2], q[1])) for q in N], C))
    for s in (-1, 1): L += [ast((-s * .26, H + .04, Z + .62), (s * .28, H + .62, Z + .62), .035, .045, ST, 5), ast((-s * .3, H + .24, Z + .63), (-s * .06, H + .06, Z + .63), .035, .035, GO, 5)]
    bau('rk_zelt', L)
    # Ständer: Schwert, Hammer, Speer, Zauberstab und Bogen lehnen in einem Holzrahmen
    L = [kasten((0, .1, 0), (1.05, .1, .34), BALK), kasten((-.98, .86, -.08), (.07, .8, .09), HOLZ), kasten((.98, .86, -.08), (.07, .8, .09), HOLZ), kasten((0, 1.44, -.12), (1.05, .07, .08), HOLZ), kasten((0, .56, .02), (1.05, .06, .07), HOLZ)]
    L += [kasten((-.74, 1.02, .06), (.085, .62, .025), ST), kasten((-.74, 1.7, .06), (.05, .08, .022), ST), kasten((-.74, .42, .06), (.23, .05, .05), GO), ast((-.74, .16, .06), (-.74, .4, .06), .045, .045, (150, 98, 70), 6)]
    L += [ast((-.34, .2, .08), (-.34, 1.72, .02), .05, .05, HELL, 6), kasten((-.34, 1.76, .02), (.27, .19, .17), (150, 160, 190)), kasten((-.34, 1.76, .02), (.29, .06, .19), GO)]
    L += [ast((.04, .2, .08), (.04, 2.2, 0), .04, .035, HELL, 6), ei((.04, 2.34, 0), (.1, .25, .045), ST, 8), ei((.04, 2.1, 0), (.11, .06, .08), ROT, 8)]
    L += [ast((.4, .2, .08), (.4, 1.8, .02), .045, .05, (150, 98, 70), 6), kugel((.4, 1.98, .02), .16, (150, 120, 255), 1, 10)] + [ast((.4 + .13 * math.cos(q), 1.8, .02 + .13 * math.sin(q)), (.4 + .16 * math.cos(q), 2.0, .02 + .16 * math.sin(q)), .025, .02, GO, 5) for q in (0, 2.1, 4.2)]
    q = [(.76 + .26 * math.sin(math.pi * t), .3 + 1.34 * t, .08) for t in np.linspace(0, 1, 9)]; L += [ast(q[k], q[k + 1], .042, .042, (196, 120, 72), 5) for k in range(8)] + [ast(q[0], q[-1], .012, .012, WE, 4)]
    bau('rk_staender', L)
    # Puppe: Strohleib am Pfahl, Zielscheibe auf dem Bauch, Sackkopf mit aufgemaltem Gesicht und Topf als Helm. Fuß im Nullpunkt
    L = [scheibe(0, .1, .5, .44, BALK, HOLZ, 12), ast((0, .1, 0), (0, 1.0, 0), .08, .08, HOLZ, 7), ei((0, 1.0, 0), (.42, .52, .34), STROH, 12), ast((-.78, 1.3, 0), (.78, 1.3, 0), .09, .09, HELL, 7), kugel((0, 1.82, 0), .34, (236, 206, 160), .96, 12)]
    L += [ast((s * .62, 1.3, 0), (s * (.9 + .05 * a), 1.3 + .13 * a, .1 * b), .05, .02, STROH, 5) for s in (-1, 1) for a in (-1, 0, 1) for b in (-1, 1)] + [ast((.3 * math.cos(w), .62, .25 * math.sin(w)), (.42 * math.cos(w), .36, .36 * math.sin(w)), .06, .02, (222, 178, 92), 5) for w in np.linspace(0, 5.6, 9)]
    for k, (r, f) in enumerate(((.31, ROT), (.21, WE), (.11, ROT))):
        P, N, C = scheibe(0, .02, r, r, f, None, 16); L.append(([np.array((p[0], -p[2] + 1.02, p[1] + .31 + .025 * k)) for p in P], [np.array((p[0], -p[2], p[1])) for p in N], C))
    L += [kugel((s * .12, 1.86, .3), .045, (72, 46, 40), 1, 6) for s in (-1, 1)] + [ast((-.12, 1.7, .29), (0, 1.66, .32), .02, .02, (72, 46, 40), 4), ast((0, 1.66, .32), (.12, 1.7, .29), .02, .02, (72, 46, 40), 4)]
    L += [ast((-.27, 1.54, .12), (.27, 1.54, .12), .07, .07, ROT, 6), scheibe(2.0, .24, .33, .3, (150, 160, 190), (120, 130, 164), 14), scheibe(1.97, .06, .4, .4, (150, 160, 190), None, 14), ast((.33, 2.14, 0), (.58, 2.18, 0), .045, .045, BALK, 5)]
    bau('rk_puppe', L)


# ---------- Dorf: Häuser, Kleiderschrank, Ball, Klangstein, Wimpelkette. Vorderseite nach +z ----------
def satteldach(y, bx, bz, h, dick, farbe, giebel):
    """Dach mit First entlang x, darunter die Giebeldreiecke links und rechts."""
    P, N, C = [], [], []
    def viereck(e, f):
        n = np.cross(e[1] - e[0], e[2] - e[0]); n = n / np.linalg.norm(n)
        for q in (0, 1, 2, 0, 2, 3): P.append(e[q]); N.append(n); C.append(tuple(f) + (255,))
    for s in (1, -1):
        u, o = np.array((0, y, s * bz)), np.array((0, y + h, 0)); a = o - u; quer = np.array((0, abs(a[2]), s * a[1])); quer = quer / np.linalg.norm(quer) * dick; X = np.array((bx, 0, 0)); u = u - a * .12
        for k in range(4):  # vier Reihen Schindeln, jede liegt etwas über der nächsten
            v, b = u + (o - u) * k / 4, u + (o - u) * (k + 1) / 4; f = tuple(int(c * (1 - .07 * (k % 2))) for c in farbe); d1, d2 = quer * 1.5, quer * .9
            e = [v - X * 1.1 + d1, v + X * 1.1 + d1, b + X * 1.1 + d2, b - X * 1.1 + d2]; viereck(e if s > 0 else e[::-1], f)
            e = [v - X * 1.1, v + X * 1.1, v + X * 1.1 + d1, v - X * 1.1 + d1]; viereck(e if s > 0 else e[::-1], tuple(int(c * .74) for c in farbe))
            for r in (1, -1): e = [v + r * X * 1.1, b + r * X * 1.1, b + r * X * 1.1 + d2, v + r * X * 1.1 + d1]; viereck(e if (r > 0) != (s > 0) else e[::-1], tuple(int(c * .74) for c in farbe))
    for r in (1, -1):
        e = [np.array((r * bx * .97, y, bz * .94)), np.array((r * bx * .97, y, -bz * .94)), np.array((r * bx * .97, y + h * .95, 0))]
        for q in (0, 1, 2) if r > 0 else (0, 2, 1): P.append(e[q]); N.append((r, 0, 0)); C.append(giebel + (255,))
    return P, N, C

def dorf():
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    BALK, HOLZ, HELL, GLAS, GO = (128, 84, 60), (176, 118, 76), (214, 164, 108), (255, 232, 150), (250, 204, 84)
    def haus(name, wand, dach, tuer, breit=2.3, schild=None):
        L = [kasten((0, .16, 0), (breit + .12, .16, 1.62), (168, 164, 184)), kasten((0, 1.32, 0), (breit, 1.06, 1.5), wand), satteldach(2.34, breit, 1.5, 1.5, .1, dach, wand)]
        L += [kasten((x, 1.32, 1.51), (.08, 1.06, .05), BALK) for x in (-breit + .06, -breit * .33, breit * .33, breit - .06)] + [kasten((0, y, 1.51), (breit, .07, .05), BALK) for y in (.4, 1.3, 2.3)]
        L += [ast((s * breit * .94, .46, 1.53), (s * breit * .4, 1.24, 1.53), .055, .055, BALK, 5) for s in (-1, 1)]  # Streben
        L += [kasten((0, .92, 1.54), (.44, .74, .05), BALK), kasten((0, .9, 1.58), (.36, .68, .04), tuer), kugel((.24, .88, 1.65), .055, GO, 1, 6), kasten((0, .1, 1.85), (.56, .1, .3), (186, 182, 204)), scheibe(1.52, .06, .36, .36, tuer, None, 14, 1, (0, .12, 1.46))]
        for x in (-breit * .66, breit * .66): L += [kasten((x, 1.8, 1.53), (.36, .34, .05), BALK), kasten((x, 1.8, 1.57), (.29, .27, .03), GLAS), kasten((x, 1.8, 1.6), (.03, .27, .02), BALK), kasten((x, 1.8, 1.6), (.29, .03, .02), BALK), kasten((x, 1.4, 1.68), (.42, .09, .13), HOLZ)] + [kugel((x + (k - 2) * .17, 1.54, 1.7), .1, ((255, 150, 176), (255, 226, 110), (250, 250, 255))[k % 3], 1, 6) for k in range(5)]
        L += [kasten((breit * .55, 3.5, -.5), (.24, .62, .24), (196, 120, 104)), kasten((breit * .55, 4.12, -.5), (.31, .08, .31), (168, 164, 184))]
        bau(name, L + (schild or []))
    brezel = [ast((.95, 2.62, 1.5), (.95, 2.62, 2.2), .05, .05, BALK, 5), ei((.95, 2.2, 2.15), (.36, .3, .08), (222, 160, 92), 10), ei((.95, 2.2, 2.2), (.2, .15, .06), (255, 226, 170), 8)]
    nadel = [ast((-.95, 2.62, 1.5), (-.95, 2.62, 2.2), .05, .05, BALK, 5), scheibe(2.0, .4, .2, .2, (232, 92, 110), None, 10, 1, (-.95, 0, 2.15)), scheibe(1.93, .09, .28, .28, HELL, None, 10, 1, (-.95, 0, 2.15)), scheibe(2.38, .09, .28, .28, HELL, None, 10, 1, (-.95, 0, 2.15))]
    haus('haus1', (255, 238, 206), (222, 98, 84), (104, 158, 196), schild=brezel); haus('haus2', (214, 234, 244), (92, 122, 196), (226, 122, 104), schild=nadel); haus('haus3', (252, 220, 214), (236, 176, 84), (118, 176, 120), 1.9)
    # Kleiderschrank, offen: Kleider an der Stange, Spiegel in der linken Tür, oben ein Stern
    L = [kasten((0, .12, 0), (1.12, .12, .5), BALK), kasten((0, 1.32, -.44), (1.0, 1.12, .05), (112, 74, 58)), kasten((-1.02, 1.32, 0), (.07, 1.16, .48), HOLZ), kasten((1.02, 1.32, 0), (.07, 1.16, .48), HOLZ), kasten((0, 2.5, 0), (1.16, .1, .54), BALK), kasten((0, 2.62, 0), (.8, .06, .42), HOLZ), zacken((0, 2.98, .1), .34, .5, .1, GO), ast((-.96, 2.2, 0), (.96, 2.2, 0), .035, .035, GO, 6)]
    for k, f in enumerate(((255, 120, 120), (255, 204, 96), (120, 200, 140), (104, 164, 246), (184, 128, 240))): x = -.74 + k * .37; L += [ast((x, 2.2, 0), (x, 2.02, 0), .02, .02, BALK, 5), ei((x, 1.94, 0), (.13, .1, .3), f, 8), scheibe(.95 + .12 * (k % 2), .98 - .12 * (k % 2), .17, .12, f, None, 8, 1, (x, 0, 0))]
    L += [ei((-.5, .34, .1), (.26, .13, .2), (150, 98, 70), 8), ei((.45, .36, .12), (.3, .14, .22), (72, 64, 104), 8), kugel((.45, .46, .12), .14, (72, 64, 104), .9, 8)]
    for s in (-1, 1):  # Türen stehen schräg nach außen
        w = s * 1.15; m = np.array((s * (1.05 + .5 * math.cos(1.15)), 1.32, .46 + .5 * math.sin(1.15))); L.append(kasten(m, (.5, 1.1, .05), HOLZ, w * (1 if s < 0 else 1)))
        i = m + np.array((-s * math.sin(1.15) * .06, 0, math.cos(1.15) * .06)); L.append(kasten(i, (.36, .9, .02), (206, 236, 250) if s < 0 else HELL, w)); L.append(kugel(i + (0, 0, .04), .05, GO, 1, 6) if s > 0 else kasten(i + np.array((0, .2, 0)), (.2, .05, .03), (240, 250, 255), w))
    bau('schrank', L)
    # Ball aus bunten Flicken, Mitte im Ursprung
    P, N, C = kugel((0, 0, 0), .4, (255, 255, 255), 1, 12); F = ((240, 90, 96), (255, 250, 240), (92, 160, 246), (255, 250, 240), (255, 206, 88), (255, 250, 240))
    for q in range(0, len(P), 3): m = np.mean(P[q:q + 3], 0); f = F[int((math.atan2(m[2], m[0]) + math.pi) / (2 * math.pi) * 6 - 1e-6) % 6] if abs(m[1]) < .36 else (255, 250, 240); C[q:q + 3] = [f + (255,)] * 3
    bau('ball', [(P, N, C)])
    bau('klangstein', [ast((0, 0, 0), (0, .34, 0), .2, .02, (255, 255, 255), 6), ast((0, 0, 0), (0, -.34, 0), .2, .02, (236, 236, 246), 6)])
    # Wimpelkette zwischen zwei Pfosten, 7 m lang
    L = [stamm(3.5, .1, .08, BALK, 7), kugel((0, 3.55, 0), .15, GO, 1, 8)]; L = [([p + np.array((x, 0, 0)) for p in q[0]], q[1], q[2]) for x in (-3.5, 3.5) for q in L]
    seil = lambda u: np.array((-3.5 + 7 * u, 3.4 - 3.0 * u * (1 - u), 0)); F = ((240, 96, 100), (255, 210, 92), (112, 196, 130), (96, 162, 246), (190, 132, 240))
    for k in range(14): L.append(ast(seil(k / 14), seil((k + 1) / 14), .025, .025, (250, 244, 230), 4))
    for k in range(13):
        m = seil((k + .5) / 13); e = [m + (-.2, 0, 0), m + (0, -.46, .02), m + (.2, 0, 0)]; f = F[k % 5] + (255,); L += [([e[0], e[1], e[2]], [(0, 0, 1)] * 3, [f] * 3), ([e[0], e[2], e[1]], [(0, 0, -1)] * 3, [f] * 3)]
    bau('wimpelkette', L)

def knochlinge():
    sk = ['Idle', 'Walking_D_Skeletons', '1H_Melee_Attack_Chop', 'Hit_A', 'Spawn_Ground_Skeletons', 'Spellcast_Shoot', 'Taunt']
    figur('Skeleton_Minion', 'knochling', set(), sk, ('handslot.r', skelettwaffe('Skeleton_Blade')), 'extra')
    figur('Skeleton_Warrior', 'krieger', {'Skeleton_Warrior_Helmet'}, sk, ('handslot.r', skelettwaffe('Skeleton_Axe')), 'extra')
    figur('Skeleton_Mage', 'zauberer', {'Skeleton_Mage_Hat'}, sk, ('handslot.r', skelettwaffe('Skeleton_Staff')))

def burg():
    """4-1 Die Staubburg: Mauern, Banner und Fackeln aus dem Burgpaket"""
    for t in ('wall', 'wall_arched', 'wall_archedwindow_gated', 'barrier', 'torch_mounted', 'banner_shield_yellow', 'banner_patternB_red'): bauteil(t)
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    S1, S2, S3, GO, GD, H1, H2, DU = (150, 146, 168), (178, 174, 194), (122, 118, 142), (250, 204, 84), (206, 150, 56), (196, 140, 88), (224, 176, 120), (52, 44, 66)
    # Piekser: dunkle Eisenplatte mit Goldrand und Nieten. In neun Fassungen stecken Stahlspitzen, schlank und hell
    lo = [(x * .8, z * .8) for x in (-1, 0, 1) for z in (-1, 0, 1)]
    P1, P2, P3, ST, SH, SW = (74, 68, 100), (92, 86, 122), (58, 52, 80), (148, 158, 190), (206, 214, 234), (250, 252, 255)
    bau('piekser', [kasten((0, .03, 0), (1.3, .045, 1.3), GD), kasten((0, .05, 0), (1.2, .04, 1.2), P3), kasten((0, .062, 0), (1.14, .04, 1.14), P1)]
        + [kasten((s * .4, .066, 0), (.035, .04, 1.14), P2) for s in (-1, 1)] + [kasten((0, .066, s * .4), (1.14, .04, .035), P2) for s in (-1, 1)]
        + [ei((x * 1.25, .08, z * 1.25), (.075, .05, .075), GO, 7) for x in (-1, 0, 1) for z in (-1, 0, 1) if x or z]
        + [scheibe(.085, .05, .235, .215, GD, GD, 12, 1, (x, 0, z)) for x, z in lo] + [scheibe(.112, .01, .175, .175, DU, DU, 12, 1, (x, 0, z)) for x, z in lo])
    bau('stacheln', [t for x, z in lo for t in (scheibe(.3, .6, .15, .13, ST, ST, 10, 1, (x, 0, z)), scheibe(.62, .07, .165, .165, GO, GO, 10, 1, (x, 0, z)), scheibe(.77, .24, .135, .075, SH, SH, 10, 1, (x, 0, z)), scheibe(.98, .18, .075, .02, SW, SW, 10, 1, (x, 0, z)), ei((x, 1.06, z), (.028, .03, .028), SW, 6))])
    # Steinmaul: Löwenkopf, der aus der Wand schaut, das Maul ist ein großes dunkles Loch
    L = [ei((math.sin(w) * 1.28, 1.12 + math.cos(w) * 1.2, .05), (.36, .36, .26), S3 if q % 2 else S1, 8) for q in range(14) for w in (q * 2 * math.pi / 14,)]
    L += [ei((0, 1.15, 0), (1.18, 1.12, .3), S2, 14), ei((0, .92, .2), (.88, .86, .16), DU, 14)]
    L += [ei((s * .46, 1.86, .3), (.2, .23, .12), GO, 9) for s in (-1, 1)] + [ei((s * .46, 1.86, .4), (.08, .13, .06), DU, 7) for s in (-1, 1)] + [ei((s * .5, 2.1, .3), (.32, .1, .16), S3, 8) for s in (-1, 1)]
    L += [ei((0, 1.66, .36), (.26, .17, .16), S3, 9)] + [ei((s * .42, 1.62, .32), (.09, .24, .09), (246, 240, 226), 7) for s in (-1, 1)]
    bau('steinmaul', L)
    # Guckguck-Rüstung: Zierrüstung mit Schild und Federbusch. Im Helm ist es dunkel, nur zwei Augen schauen heraus
    E1, E2, E3, RO, RD, CR = (134, 142, 178), (174, 182, 212), (96, 100, 138), (150, 98, 214), (112, 66, 172), (252, 244, 226)  # lila wie der Staub: Rot tragen nur die Helden
    L = [ei((s * .2, .1, .07), (.16, .12, .25), E3, 8) for s in (-1, 1)] + [ast((s * .19, .16, 0), (s * .2, .5, 0), .13, .15, E1, 8) for s in (-1, 1)] + [kugel((s * .2, .36, .1), .09, GO, .8, 7) for s in (-1, 1)]
    L += [scheibe(.42, .16, .4, .33, E3, None, 14), ei((0, .82, 0), (.42, .4, .34), E2, 14), scheibe(.52, .08, .37, .37, GD, None, 14), ei((0, .86, .27), (.07, .26, .1), E1, 8), kugel((0, 1.0, .33), .07, GO, 1, 8)]
    L += [ei((s * .46, 1.02, 0), (.21, .19, .22), E1, 10) for s in (-1, 1)] + [scheibe(.93, .05, .2, .2, GD, None, 10, 1, (s * .46, 0, 0)) for s in (-1, 1)]
    L += [ast((.48, .98, 0), (.54, .68, .16), .1, .09, E3, 7), kugel((.54, .66, .2), .12, E2, 1, 8), ast((-.48, .98, 0), (-.46, .74, .22), .1, .09, E3, 7), kugel((-.44, .72, .28), .12, E2, 1, 8)]
    L += [ast((.54, .1, .24), (.54, 1.72, .24), .04, .04, H1, 6), ei((.54, 1.86, .24), (.07, .2, .05), E2, 7), ei((.54, 1.52, .4), (.05, .2, .17), E2, 8), kugel((.54, 1.7, .24), .07, GO, 1, 7)]
    def vorn(T): P, N, C = T; return [P2 for k in range(0, len(P), 3) for P2 in (np.array((P[k][0], P[k][2], P[k][1])), np.array((P[k + 2][0], P[k + 2][2], P[k + 2][1])), np.array((P[k + 1][0], P[k + 1][2], P[k + 1][1])))], [n for k in range(0, len(N), 3) for n in ((N[k][0], N[k][2], N[k][1]), (N[k + 2][0], N[k + 2][2], N[k + 2][1]), (N[k + 1][0], N[k + 1][2], N[k + 1][1]))], C
    schild = [vorn(scheibe(0, .07, .36, .36, GD, None, 18)), vorn(scheibe(.05, .05, .31, .31, RO, RO, 18)), vorn(scheibe(.09, .05, .1, .09, GO, GO, 10)), kasten((0, 0, .1), (.045, .29, .012), CR), kasten((0, 0, .1), (.29, .045, .012), CR)]
    L += [([np.array(q) + (-.4, .74, .38) for q in P], N, C) for P, N, C in schild]
    # Helm: hinten und oben Eisen, vorn ein dunkles Loch mit Augen
    L += [ei((0, 1.36, -.04), (.4, .4, .38), E2, 14), scheibe(1.08, .1, .34, .36, GD, None, 14), ei((0, 1.35, .1), (.32, .29, .27), DU, 12), ei((0, 1.4, -.05), (.05, .42, .42), GD, 10)]
    L += [ei((0, 1.86 + .04 * k, -.04 - .13 * k), (.1, .19 - .02 * k, .15), (RO, RD)[k % 2], 8) for k in range(4)] + augen(.14, 1.38, .33, .1, 'böse')
    bau('guckguck', L)
    # Visier, Nullpunkt an den Schrauben. Halbe Schale mit Schlitzen
    P, N, C = ei((0, 0, 0), (.42, .33, .44), E1, 16); V = ([], [], [])
    for k in range(0, len(P), 3):
        m = sum(P[k:k + 3]) / 3
        if m[2] > .05 and m[1] < .2:
            V[0].extend(P[k:k + 3]); V[1].extend(N[k:k + 3]); V[2].extend(C[k:k + 3])
    bau('guckguck_visier', [V] + [ei((s * .13, .07, .41), (.09, .025, .035), DU, 7) for s in (-1, 1)] + [ei((x, -.12, .4 - abs(x) * .3), (.018, .06, .03), DU, 6) for x in (-.16, -.055, .055, .16)] + [kugel((s * .41, 0, .02), .075, GO, .9, 8) for s in (-1, 1)])
    # Rollstein: grob behauene Kugel mit zwei Rillen, damit man sie rollen sieht
    P, N, C = kugel((0, 0, 0), .84, S2, 1, 12); z = np.random.default_rng(5); q = {}
    bau('rollstein', [([np.array(p) * q.setdefault(tuple(np.round(p, 3)), z.uniform(.95, 1.04)) for p in P], N, C), scheibe(-.1, .2, .865, .865, S3, None, 20, 0)] + [ei((s * .74, 0, 0), (.16, .3, .3), GD, 8) for s in (-1, 1)])
    # 4-1 Die Steinkugel, Radius 1: zehn Felder wie bei einem Wasserball, die Pole links und rechts. So sieht man, wie sie rollt
    P, N, C = kugel((0, 0, 0), 1, S1, 1, 40); z = np.random.default_rng(3); q = {}
    P, N = ([np.array((p[0], -p[2], p[1])) for p in L] for L in (P, N))  # Pole nach vorn und hinten, dann sind die Kanten der Felder glatt
    for k in range(0, len(P), 3):
        m = sum(P[k:k + 3]) / 3; w = int(math.atan2(m[1], m[0]) / (2 * math.pi) * 40 % 40); b = int(math.acos(max(-1, min(1, m[2] / np.linalg.norm(m)))) / math.pi * 21); b = min(b, 20 - b)
        f = (126, 98, 190) if b < 4 else GO if b == 4 else (222, 216, 232) if w // 4 % 2 else (150, 144, 174)
        g = q.setdefault((w // 2, int((m[2] + 1) * 3)), z.uniform(.95, 1.03)) if b > 4 else 1
        for i in range(3): C[k + i] = tuple(int(min(255, v * g)) for v in f) + (255,)
    stern = [ei((math.cos(a) * r, math.sin(a) * r, s * .985), (g, g, .03), GO, 8) for s in (-1, 1) for a, r, g in [(0, 0, .13)] + [(k * math.pi / 4, .26, .06) for k in range(8)]]
    niete = [kugel((math.cos(a) * .985 * c, math.sin(a) * .985 * c, y), .04, GO, 1, 6) for k in range(10) for a in (k * math.pi / 5,) for y in (-.45, 0, .45) for c in (math.sqrt(1 - y * y),)]
    bau('sk_kugel', [(P, N, C)] + stern + niete)
    # Loch in der Kugel, Radius 1, gewölbt wie sie: heller Bruchrand, innen immer dunkler
    z = np.random.default_rng(8); n = 18; zack = [z.uniform(.94, 1.08) for _ in range(n)]
    def ring(r1, h1, r2, h2, farbe, zackig):  # von innen nach außen, Höhe h über der Wölbung
        P, N, C = [], [], []
        def pt(r, h, k): w = 2 * math.pi * k / n; q = r * (zack[k % n] if zackig else 1); return np.array([math.cos(w) * q, h - .08 * q * q, math.sin(w) * q])
        for k in range(n):
            e = [pt(r1, h1, k), pt(r1, h1, k + 1), pt(r2, h2, k + 1), pt(r2, h2, k)]
            for f in ((0, 1, 2), (0, 2, 3)):
                q = [e[i] for i in f]; m = np.cross(q[1] - q[0], q[2] - q[0]); l = np.linalg.norm(m)
                if l < 1e-6: continue
                m = m / l * (1 if m[1] >= 0 else -1)
                if np.dot(np.cross(q[1] - q[0], q[2] - q[0]), m) < 0: q = [q[0], q[2], q[1]]
                P += q; N += [m] * 3; C += [tuple(farbe) + (255,)] * 3
        return P, N, C
    bau('sk_loch', [ring(0, .07, .5, .07, (24, 16, 40), 0), ring(.5, .07, .74, .08, (42, 30, 66), 0), ring(.74, .08, .92, .1, (74, 56, 108), 1), ring(.92, .16, 1.06, .16, (250, 240, 224), 1), ring(1.06, .16, 1.2, 0, (150, 144, 174), 1)])
    # Säule, einen Radius breit und einen Meter hoch: wird auf die Höhe der Kugel gestreckt
    L = [scheibe(0, .07, 1.25, 1.2, S3, S2, 14), scheibe(.93, .07, 1.2, 1.28, S3, S2, 14)]
    L += [scheibe(.07 + k * .1433, .1433, .98 + .03 * (k % 2), .98 + .03 * (k % 2), (S2, S1)[k % 2], S1, 14) for k in range(6)] + [scheibe(.45, .045, 1.07, 1.07, GO, GO, 14)]
    bau('sk_saeule', L)
    # Burgturm für die Levelkarte
    LI, LD = (150, 118, 214), (118, 90, 180)
    L = [scheibe(0, .5, 1.6, 1.5, S3, S2, 14)] + [scheibe(.5 + k * .62, .62, 1.32, 1.32, (S1, (166, 162, 184))[k % 2], S1, 14) for k in range(7)] + [scheibe(4.8, .55, 1.4, 1.62, S3, S2, 14)]
    L += [kasten((math.cos(w) * 1.42, 5.55, math.sin(w) * 1.42), (.24, .24, .2), S2, -w) for w in (k * math.pi / 4 for k in range(8))]
    L += [stamm_ for stamm_ in (scheibe(5.3 + k * .5, .5, 1.25 - k * .24, 1.25 - (k + 1) * .24, (LI, LD)[k % 2], None, 14) for k in range(5))] + [kugel((0, 7.9, 0), .16, GO, 1, 8)]
    for w, y in ((.9, 3.4), (1.9, 2.1), (1.5, 4.1)): L += [ei((math.cos(w) * 1.28, y, math.sin(w) * 1.28), (.2, .32, .2), (255, 214, 110), 8)]
    bau('burgturm', L)
    bau('sk_note', [ei((-.2, .2, 0), (.27, .2, .13), GO, 12), kasten((.03, .62, 0), (.05, .45, .06), GO), ast((.03, 1.05, 0), (.4, .78, 0), .1, .05, GO, 8)])

def wachen():
    """4-1: was von den Wachen in der Kugel stecken bleibt: plattgewalzte Haufen aus Schild, Helm und Schwertern. Nullpunkt auf der Kugel, Breite x, schaut nach +z. Farben wie die Guckguck-Rüstung"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def um(T, w, m=(0, 0, 0), achse=0):  # drehen um x (0) oder z (2), dann verschieben
        c, s = math.cos(w), math.sin(w); R = np.array([[1, 0, 0], [0, c, -s], [0, s, c]] if achse == 0 else [[c, -s, 0], [s, c, 0], [0, 0, 1]])
        return [R @ np.array(q) + m for q in T[0]], [R @ np.array(n) for n in T[1]], T[2]
    E1, E2, E3, RO, RD, CR, GO, GD, H1, H2, DU = (134, 142, 178), (174, 182, 212), (96, 100, 138), (150, 98, 214), (112, 66, 172), (252, 244, 226), (250, 204, 84), (206, 150, 56), (176, 116, 68), (212, 158, 100), (44, 36, 60)
    def fein(T):  # jedes Dreieck in vier teilen, damit man es biegen kann
        P, C = [], []
        for k in range(0, len(T[0]), 3):
            a, b, c = (np.array(q, float) for q in T[0][k:k + 3]); d, e, f = (a + b) / 2, (b + c) / 2, (c + a) / 2
            for z in (a, d, f, d, b, e, f, e, c, d, e, f): P.append(z); C.append(T[2][k])
        return P, [np.zeros(3)] * len(P), C
    def biegen(T, w):  # w verschiebt Punkte. Danach bekommt jede Fläche ihre eigene Richtung: So sieht Blech verbeult aus
        P, N = [np.array(w(np.array(q, float)), float) for q in T[0]], []
        for k in range(0, len(P), 3): n = np.cross(P[k + 1] - P[k], P[k + 2] - P[k]); n = n / max(1e-6, np.linalg.norm(n)); N += [n] * 3
        return P, N, T[2]
    def beulen(st, f, ph):  # weiche, feste Beulen
        return lambda q: q + st * np.array((math.sin(f * q[1] + 1.7 * f * q[2] + ph), math.sin(1.3 * f * q[0] - f * q[2] + 2 * ph), math.sin(f * q[0] * 1.6 + f * q[1] + 3 * ph)))
    def knuell(m, r, f, ph): return biegen(ei(m, r, f, 9), beulen(.075, 7, ph))  # zerknülltes Blech
    def lage(L, w, m, achse=0): return [um(t, w, m, achse) for t in L]
    def schwert(k, st):  # liegt entlang x, knickt bei k ab
        w = lambda q: q + np.array((-.35 * st * max(0, q[0] - k), st * max(0, q[0] - k), 0)) if q[0] > k else q
        L = [kasten((x, 0, 0), (.09, .028, .1), E2) for x in (-.36, -.18, 0, .18, .36, .54)] + [ei((.66, 0, 0), (.17, .028, .1), E2, 6)] + [kasten((x, .03, 0), (.09, .008, .025), CR) for x in (-.36, -.18, 0, .18, .36)]
        return [biegen(t, w) for t in L] + [kasten((-.48, 0, 0), (.045, .05, .24), GO), ast((-.5, 0, 0), (-.76, .02, 0), .05, .05, RD, 7), kugel((-.8, .02, 0), .075, GO, 1, 7)]
    def dreh(L, w): c, s = math.cos(w), math.sin(w); R = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]); return [([R @ np.array(q) for q in t[0]], [R @ np.array(n) for n in t[1]], t[2]) for t in L]
    # Haufen 1: ein Schild, in der Mitte gefaltet, darunter Blech, quer ein krummes Schwert
    sch = [scheibe(-.05, .1, .6, .6, GD, GD, 16), scheibe(.05, .05, .53, .51, RO, RO, 16), kasten((0, .1, 0), (.08, .025, .5), CR), kasten((0, .1, 0), (.5, .025, .08), CR), scheibe(.1, .08, .16, .12, GO, GO, 10)]
    falte = lambda q: beulen(.035, 6, .8)(np.array((q[0] * .86, q[1] + .62 * abs(q[0] + .12 * q[2]) - .1 * q[0] * q[0], q[2])))
    L = lage(dreh([biegen(fein(t), falte) for t in sch], .5), .5, (.02, .3, .02))
    L += [knuell((-.46, .1, .1), (.3, .2, .3), E1, .4), knuell((.44, .1, -.12), (.32, .2, .28), E3, 1.9), knuell((.12, .08, .46), (.34, .15, .2), E2, 3.1)]
    bau('sk_schild', L + [([q + np.array((.06, .2, .42)) for q in t[0]], t[1], t[2]) for t in dreh(schwert(.1, .75), .35)])
    # Haufen 2: plattgedrückter Helm mit geknicktem Federbusch zwischen Rüstungsblech
    helm = [ei((0, .22, 0), (.44, .42, .42), E2, 14), scheibe(-.03, .1, .47, .49, GD, None, 14), ei((0, .2, .14), (.34, .25, .29), DU, 12), ei((0, .26, 0), (.06, .44, .45), GD, 10)]
    helm += [kasten((0, .2 + .14 * k, .4 - .03 * k), (.3 - .04 * k, .035, .05), E1) for k in (-1, 0, 1)] + [ei((.05 * k, .64 - .03 * k * k, .02 - .15 * k), (.12, .15, .16), (RO, RD)[k % 2], 8) for k in range(4)]
    platt = lambda q: beulen(.04, 6.5, 1.2)(np.array((q[0] * 1.12 + .22 * q[1], q[1] * .68 - .16 * math.exp(-((q[0] - .2) ** 2 + (q[2] - .1) ** 2) * 14) * (q[1] > .3), q[2])))
    L = dreh(lage([biegen(t, platt) for t in helm], -.35, (-.12, .16, 0)), -.25)
    L += [knuell((.5, .12, .12), (.3, .22, .32), E1, 2.4), knuell((-.56, .08, -.1), (.26, .17, .3), E3, .9), knuell((.2, .08, .48), (.32, .14, .2), RO, 1.3), kugel((.5, .32, .16), .055, GO, 1, 6)]
    bau('sk_helm', L + [([q + np.array((.12, .16, -.36)) for q in t[0]], t[1], t[2]) for t in dreh(schwert(.05, .95), -.3)])
    # Haufen 3: zwei verbogene Schwerter und eine geknickte Hellebarde über einem zerdrückten Brustpanzer
    L = [knuell((0, .12, 0), (.5, .27, .4), E2, .2), knuell((-.5, .07, .16), (.26, .15, .24), E3, 2.2), knuell((.52, .08, -.14), (.26, .16, .26), RO, 1.1), biegen(ei((0, .16, .1), (.1, .27, .38), GD, 9), beulen(.05, 7, .2))]
    knick = lambda q: np.array((q[0], q[1] + .55 * max(0, q[0] - .1), q[2]))
    hell = [ast((x, 0, 0), (x + .2, 0, 0), .06, .06, H1, 7) for x in (-.7, -.5, -.3, -.1, .1, .3)] + [ei((.62, 0, 0), (.2, .06, .1), E2, 7), ei((.45, 0, .2), (.22, .05, .2), E2, 9), ei((.45, 0, .31), (.26, .035, .1), CR, 9), kugel((.45, 0, 0), .095, GO, 1, 7)]
    L += [([q + np.array((0, .4, -.04)) for q in t[0]], t[1], t[2]) for t in dreh([biegen(t, knick) for t in hell], .75)]
    for m, w, k, st in (((.02, .36, .12), -.7, .0, .8), ((.05, .24, .4), .15, .2, 1.1)): L += [([q + np.array(m) for q in t[0]], t[1], t[2]) for t in dreh(schwert(k, st), w)]
    bau('sk_hellebarden', L)

def orgel():
    """4-2: vier Kristalle und die Riesenorgel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    S1, S2, S3, GO, GD, WE, V1, V2, V3, DU = (150, 146, 168), (178, 174, 194), (122, 118, 142), (250, 204, 84), (206, 150, 56), (252, 250, 246), (112, 84, 168), (142, 110, 200), (84, 62, 132), (44, 36, 60)
    # Sockel, darauf schwebt der Kristall. Jeder hat eine eigene Form: Tropfen, Stern, Herz, Raute. Weiß, die Farbe kommt im Spiel
    bau('kr_sockel', [scheibe(0, .16, .95, .9, S3, S2, 8), scheibe(.16, .5, .62, .56, S1, None, 8), scheibe(.66, .14, .76, .82, S2, S1, 8), scheibe(.8, .05, .62, .58, GO, DU, 16)])
    H1, H2 = (255, 255, 255), (236, 236, 246)
    def zweifach(T): return [T, ([np.array((-p[0], p[1], -p[2])) for p in T[0]], [(-n[0], n[1], -n[2]) for n in T[1]], T[2])]
    bau('kr_0', [ei((0, -.12, 0), (.5, .5, .5), H1, 12), scheibe(.16, .62, .42, .02, H2, None, 12), ei((-.17, .02, .4), (.09, .15, .06), H2, 7)])
    bau('kr_1', [zacken((0, 0, 0), .78, .48, .3, H1)])
    bau('kr_2', [ei((s * .24, .16, 0), (.34, .34, .26), H1, 12) for s in (-1, 1)] + [([np.array((p[0], p[1], p[2] * .62)) for p in P], N, C) for P, N, C in (scheibe(-.6, .7, .03, .53, H1, H1, 16),)])
    bau('kr_3', [scheibe(0, .72, .52, .02, H1, None, 6), scheibe(-.72, .72, .02, .52, H2, H1, 6)])
    # Taste: vorn (+z) eine goldene Kante. Zwei Meter breit, knapp fünf tief
    bau('og_taste', [kasten((0, .06, 0), (1.09, .06, 2.4), S3), kasten((0, .17, 0), (1.05, .09, 2.36), WE), kasten((0, .17, 2.37), (1.05, .1, .05), GO), kasten((0, .265, 1.75), (.8, .012, .07), GO)])
    # Gitter im Boden, aus dem es pustet
    bau('og_gitter', [scheibe(0, .07, .98, .94, GD, None, 20), scheibe(.05, .03, .82, .82, DU, DU, 20)] + [kasten((x, .09, 0), (.05, .03, math.sqrt(max(0, .8 - x * x)) * .95), GO) for x in (-.66, -.44, -.22, 0, .22, .44, .66)])
    # Pfeife, einen Meter hoch: wird auf ihre Länge gestreckt. Der Mund kommt extra, damit er nicht verzerrt
    bau('og_rohr', [scheibe(0, 1, .47, .47, (214, 220, 236), DU, 18), scheibe(.985, .015, .52, .52, GO, DU, 18)])
    bau('og_mund', [scheibe(0, .12, .54, .52, GD, None, 18), scheibe(.12, .5, .1, .48, GO, None, 18), ei((0, .92, .42), (.27, .17, .1), DU, 10), ei((0, 1.1, .46), (.29, .05, .07), GO, 8), ei((0, .74, .46), (.29, .05, .07), GO, 8)])
    # Gehäuse unter den Pfeifen, einmal links und einmal rechts vom Tor. Sechs Meter breit
    L = [kasten((0, 1.1, 0), (3.7, 1.1, .9), V1), kasten((0, .14, .06), (3.8, .14, 1.0), V3), kasten((0, 2.26, .04), (3.85, .1, 1.02), GO)]
    for k in range(5): x = -2.96 + k * 1.48; L += [kasten((x, 1.15, .92), (.56, .7, .04), V2), kasten((x, 1.15, .95), (.42, .54, .03), V3), zacken((x, 1.15, 1.0), .26, .5, .05, GO)]
    bau('og_haus', L + [kasten((x, 1.2, .95), (.1, 1.06, .1), GD) for x in (-3.7, 3.7)])
    # Tor in der Mitte mit Empore: Dort sitzt der Hofmusiker
    L = [kasten((s * 1.95, 1.9, 0), (.32, 1.9, .8), V2) for s in (-1, 1)] + [kasten((s * 1.95, .16, .05), (.42, .16, .92), S3) for s in (-1, 1)] + [kasten((0, 3.9, 0), (2.5, .16, 1.1), V1), kasten((0, 4.08, .02), (2.56, .06, 1.16), GO)]
    L += [ast((math.cos(k * math.pi / 8) * 1.7, 2.4 + math.sin(k * math.pi / 8) * 1.3, .4), (math.cos((k + 1) * math.pi / 8) * 1.7, 2.4 + math.sin((k + 1) * math.pi / 8) * 1.3, .4), .15, .15, GO, 6) for k in range(8)]
    L += [ast((x, 4.1, 1.02), (x, 4.62, 1.02), .05, .05, GO, 6) for x in (-2.3, -1.5, -.75, 0, .75, 1.5, 2.3)] + [ast((-2.4, 4.64, 1.02), (2.4, 4.64, 1.02), .07, .07, GD, 7)]
    bau('og_tor', L)
    # Der Hofmusiker: blauer Frack, Schnurrbart, großer Hut mit Feder
    BL, BD, HA, HB = (72, 104, 190), (52, 76, 148), (252, 212, 180), (214, 160, 92)
    L = [scheibe(0, 1.0, .5, .3, BL, None, 14), scheibe(0, .1, .53, .5, GO, None, 14), ei((0, .72, .3), (.2, .3, .12), WE, 9), kugel((0, 1.36, 0), .38, HA, 1, 12), kugel((0, 1.33, .37), .085, (240, 180, 150), 1, 8)]
    L += [t for s in (-1, 1) for t in (ei((s * .14, 1.24, .35), (.16, .05, .07), (120, 78, 54), 8), kugel((s * .28, 1.28, .3), .05, (120, 78, 54), 1, 6), kugel((s * .43, 1.12, -.05), .15, (240, 236, 246), 1, 8), kugel((s * .45, 1.32, -.05), .16, (250, 246, 252), 1, 8))]
    L += augen(.15, 1.46, .32, .085) + [scheibe(1.62, .06, .62, .6, BD, None, 16), scheibe(1.66, .3, .36, .3, BD, BL, 14), scheibe(1.67, .07, .37, .37, GO, None, 14), ei((.3, 1.95, -.05), (.1, .34, .1), (250, 110, 120), 8), ei((.42, 2.2, -.08), (.16, .1, .08), (255, 140, 146), 7)]
    bau('og_musiker', L)
    bau('og_arm', [ast((0, 0, 0), (0, -.42, .12), .11, .09, BL, 7), scheibe(-.46, .08, .12, .12, GO, None, 8, 1, (0, 0, .12)), kugel((0, -.52, .15), .1, HA, 1, 8)])
    # Taktknochling: großer Kopf, Rippen, Füße. Der Hut kommt extra, er trägt die Farbe der Bahn
    K1, K2, K3 = (250, 246, 234), (226, 216, 200), (196, 182, 172)
    L = [ei((0, 1.0, 0), (.48, .43, .44), K1, 11), ei((0, .74, .12), (.32, .17, .3), K2, 7)] + [ei((s * .18, 1.02, .37), (.13, .15, .09), DU, 7) for s in (-1, 1)] + [kugel((s * .17, 1.05, .45), .045, (255, 214, 110), 1, 5) for s in (-1, 1)] + [ei((0, .88, .44), (.05, .04, .03), DU, 6)]
    L += [kasten((x, .72, .41 - abs(x) * .3), (.035, .05, .02), K1) for x in (-.15, -.05, .05, .15)] + [ast((0, .2, 0), (0, .62, 0), .07, .07, K2, 6)] + [scheibe(.3 + k * .12, .07, .25 - .02 * k, .25 - .02 * k, K1 if k % 2 else K2, None, 9) for k in range(3)]
    L += [ei((s * .17, .08, .06), (.12, .08, .18), K1, 6) for s in (-1, 1)] + [ast((s * .26, .56, 0), (s * .46, .74, .05), .055, .05, K2, 6) for s in (-1, 1)] + [kugel((s * .48, .78, .06), .09, K1, 1, 6) for s in (-1, 1)]
    bau('og_knochling', L)
    bau('og_hut', [scheibe(1.3, .06, .52, .5, H1, None, 14), scheibe(1.34, .34, .34, .3, H1, H2, 12), scheibe(1.36, .08, .355, .35, GO, None, 12), kugel((0, 1.76, 0), .11, GO, 1, 8)])
    bau('og_pult', [ast((0, 0, 0), (0, 1.1, 0), .07, .06, GD, 7), scheibe(0, .08, .4, .3, GD, None, 10), kasten((0, 1.3, 0), (.62, .4, .05), V1), kasten((0, .93, .1), (.62, .04, .14), GO)])
    bau('og_blatt', [kasten((0, 0, 0), (.36, .46, .012), (255, 252, 240))] + [kasten((0, .3 - k * .12, .016), (.28, .012, .004), S3) for k in range(5)] + [ei((-.14 + k * .15, .06 + .09 * (k % 2), .022), (.055, .042, .01), DU, 6) for k in range(3)])

def hof():
    """4-3: Torte, Bauplätze, Turmkisten, vier Türme, Tor und Lampions"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    S1, S2, S3, GO, GD, WE, DU = (150, 146, 168), (184, 180, 200), (118, 114, 138), (250, 204, 84), (206, 150, 56), (252, 248, 240), (58, 46, 80)
    H1, H2, H3 = (186, 128, 78), (152, 100, 62), (214, 160, 104)
    ROT, GRUEN, GELB = (232, 92, 84), (108, 200, 104), (250, 200, 70)
    def ring(y, r, d, f, n=20):  # schlichter Reif, eckiger Querschnitt
        P, N, C = [], [], []; q = lambda k, e: (np.array((math.cos(k * 2 * math.pi / n) * (r + d * math.cos(e * math.pi / 2)), y + d * math.sin(e * math.pi / 2), math.sin(k * 2 * math.pi / n) * (r + d * math.cos(e * math.pi / 2)))))
        for k in range(n):
            for e in range(4):
                a, b, c, g = q(k, e), q(k, e + 1), q(k + 1, e + 1), q(k + 1, e); w = (k + .5) * 2 * math.pi / n; v = (e + .5) * math.pi / 2; nn = np.array((math.cos(w) * math.cos(v), math.sin(v), math.sin(w) * math.cos(v)))
                for z in (a, b, c, a, c, g): P.append(z); N.append(nn); C.append(tuple(f) + (255,))
        return [(P, N, C)]
    # Festtisch mit Tischtuch und Tortenplatte
    bau('hf_tisch', [scheibe(0, .74, 1.36, 1.16, WE, None, 20), scheibe(0, .2, 1.4, 1.36, ROT, None, 20), scheibe(.74, .07, 1.24, 1.24, (255, 232, 214), None, 24), scheibe(.81, .1, .3, .2, GO, None, 12), scheibe(.9, .06, 1.12, 1.16, GO, GD, 28)])
    # Ein Stück Torte, 36 Grad, Spitze in der Mitte: Biskuit, Creme, Guss, Kirsche
    def keil(y, h, r, f, oben, i=.0):
        w = math.pi / 10 - .02; P, N, C = [], [], []; rand = [np.array((math.sin(-w + 2 * w * q / 4) * r, 0, math.cos(-w + 2 * w * q / 4) * r)) for q in range(5)]; o = np.array((0, 0, i)); u, d = np.array((0, y, 0)), np.array((0, y + h, 0))
        def drei(a, b, c, farbe):
            n = np.cross(b - a, c - a); n = n / np.linalg.norm(n)
            for q in (a, b, c): P.append(q); N.append(n); C.append(farbe + (255,))
        for q in range(4): drei(o + d, rand[q] + d, rand[q + 1] + d, oben); drei(rand[q] + u, rand[q + 1] + u, rand[q + 1] + d, f); drei(rand[q] + u, rand[q + 1] + d, rand[q] + d, f)
        for a, b in ((rand[0], o), (o, rand[4])): drei(b + u, a + u, a + d, f) if a is rand[0] else drei(b + u, a + u, a + d, f); drei(b + u, a + d, b + d, f)
        return P, N, C
    BI, CR, GU = (244, 204, 138), (255, 244, 230), (255, 142, 176)
    bau('hf_stueck', [keil(0, .2, .98, BI, BI), keil(.2, .1, 1.0, CR, CR), keil(.3, .2, .98, BI, BI), keil(.5, .13, 1.03, GU, (255, 168, 194)), kugel((0, .74, .68), .12, (226, 48, 70), 1, 9), kugel((-.035, .79, .74), .035, WE, 1, 5)] + [kugel((q * .19, .55, .98), .075, CR, 1, 6) for q in (-1, 0, 1)])
    # Bauplatz: runde Platte mit goldenem Rand
    bau('hf_platz', [scheibe(0, .1, 1.18, 1.1, S3, S2, 24), scheibe(.1, .02, .8, .8, S1, S1, 20)] + ring(.12, 1.02, .05, GO, 24))
    # Turmkisten: das Bild steht auf allen Seiten und oben
    def bild(art, m, r, achse):  # achse 0: vorn, 1: oben
        def d(L): return L if not achse else [([np.array((q[0], q[2], -q[1])) for q in P], [(n[0], n[2], -n[1]) for n in N], C) for P, N, C in L]
        if art == 0: L = [kasten((0, -.05, 0), (.05, .22, .03), WE), kasten((-.09, .13, 0), (.13, .045, .03), WE, 0), kasten((.09, .13, 0), (.13, .045, .03), WE, 0), kugel((0, .24, 0), .09, WE, 1, 6)]
        if art == 1: L = [kugel((0, -.04, 0), .19, (70, 62, 92), 1, 12), kasten((.1, .17, 0), (.03, .07, .03), WE), kugel((.12, .27, 0), .07, (255, 190, 80), 1, 7)]
        if art == 2: L = [([np.array((q[0] * math.cos(a) - q[1] * math.sin(a), q[0] * math.sin(a) + q[1] * math.cos(a), q[2])) for q in P], [(n[0] * math.cos(a) - n[1] * math.sin(a), n[0] * math.sin(a) + n[1] * math.cos(a), n[2]) for n in N], C) for a in (0, math.pi / 3, 2 * math.pi / 3) for P, N, C in [kasten((0, 0, 0), (.27, .035, .03), WE)]] + [kugel((0, 0, 0), .07, WE, 1, 7)]
        if art == 3: L = [ei((0, -.06, 0), (.17, .17, .05), WE, 10), ei((0, .1, 0), (.09, .2, .045), WE, 8), ei((0, -.09, .03), (.08, .1, .04), (255, 150, 60), 8)]
        L = d(L); return [([q + np.array(m) for q in P], N, C) for P, N, C in L]
    for art, f in enumerate((GRUEN, (156, 132, 214), (104, 188, 240), (246, 130, 62))):
        dk = tuple(int(q * .78) for q in f)
        L = [kasten((0, .46, 0), (.44, .44, .44), f)] + [kasten((sx * .43, .46, sz * .43), (.07, .48, .07), H2) for sx in (-1, 1) for sz in (-1, 1)]
        L += [kasten((0, y, s * .44), (.46, .055, .05), H1) for y in (.06, .88) for s in (-1, 1)] + [kasten((s * .44, y, 0), (.05, .055, .46), H1) for y in (.06, .88) for s in (-1, 1)]
        L += bild(art, (0, .47, .47), 1, 0) + bild(art, (0, .92, 0), 1, 1)
        bau(f'hf_kiste_{art}', L)
        # Unterbau je Art: Steinring, Holzbeine, Wimpel in der Farbe
        bau(f'hf_turm_{art}', [scheibe(0, .34, .82, .74, S1, S2, 10), scheibe(.34, .86, .6, .54, H1, None, 10), scheibe(1.2, .12, .72, .72, H3, H1, 14), scheibe(.7, .16, .615, .6, f, None, 10), scheibe(.4, .08, .62, .61, GD, None, 10)] + [kasten((math.cos(a) * .66, 1.38, math.sin(a) * .66), (.07, .1, .07), H2) for a in [k * math.pi / 4 for k in range(8)]])
    # Armbrust auf dem Drehkranz, zielt nach +z
    bau('hf_armbrust', [scheibe(0, .16, .3, .24, S3, GD, 12), kasten((0, .3, .08), (.11, .1, .72), H2), kasten((0, .42, .12), (.04, .03, .66), H3)] + [ast((s * .1, .34, .62), (s * .62, .34, .5), .08, .06, ROT, 7) for s in (-1, 1)] + [ast((s * .62, .34, .5), (s * .82, .34, .24), .06, .045, ROT, 7) for s in (-1, 1)] + [ast((s * .82, .34, .24), (0, .42, -.12), .018, .018, WE, 4) for s in (-1, 1)] + [ast((0, .46, -.1), (0, .46, .82), .035, .03, WE, 6), kugel((0, .46, .86), .08, GO, 1, 7), kasten((0, .3, -.72), (.2, .05, .06), GD)])
    # Mörser: dickes kurzes Rohr, liegt um den Nullpunkt gekippt und zielt nach +z
    def schraeg(L, w): c, e = math.cos(w), math.sin(w); return [([np.array((q[0], q[1] * c - q[2] * e, q[1] * e + q[2] * c)) for q in P], [(n[0], n[1] * c - n[2] * e, n[1] * e + n[2] * c) for n in N], C) for P, N, C in L]
    EI, EH = (92, 86, 118), (132, 124, 164)
    bau('hf_moerser', [kasten((s * .5, .26, 0), (.09, .3, .34), H2) for s in (-1, 1)] + schraeg([scheibe(-.12, .2, .34, .44, EI, None, 16), scheibe(.08, .62, .44, .5, EI, None, 16), scheibe(.66, .14, .56, .54, EH, (34, 26, 44), 18), scheibe(.3, .08, .5, .5, GO, None, 18), scheibe(.795, .02, .42, .4, (30, 22, 40), (30, 22, 40), 16)], .62))
    bau('hf_kugel', [kugel((0, 0, 0), .26, (64, 56, 84), 1, 14), kugel((.09, .1, .14), .07, (120, 112, 150), 1, 6), ast((0, .22, 0), (.05, .36, 0), .035, .03, H3, 6), kugel((.06, .39, 0), .08, (255, 196, 84), 1, 7)])
    # Eis: großer Kristall mit kleinen ringsum
    def kristall(m, r, h, f, g): return [([np.array(q) for q in P], N, C) for P, N, C in [scheibe(m[1], h * .62, r * .72, r, f, None, 6, 1, (m[0], 0, m[2])), scheibe(m[1] + h * .62, h * .38, r, .01, g, None, 6, 1, (m[0], 0, m[2]))]]
    bau('hf_eis', kristall((0, .02, 0), .34, 1.25, (120, 200, 248), (206, 240, 255)) + [t for k in range(5) for t in kristall((math.cos(k * 1.257) * .42, 0, math.sin(k * 1.257) * .42), .15, .46 + .12 * (k % 2), (150, 216, 252), (226, 247, 255))])
    # Feuer: Schale auf Drachenfüßen, die Flamme malt das Spiel
    bau('hf_feuer', [scheibe(0, .14, .3, .24, GD, None, 12), scheibe(.14, .34, .26, .6, (120, 84, 92), None, 16), scheibe(.46, .1, .64, .64, GO, (90, 40, 40), 18), scheibe(.565, .02, .5, .5, (255, 150, 60), (255, 190, 90), 16)] + [zacken((math.cos(a) * .62, .5, math.sin(a) * .62), .1, .26, .05, GO) for a in [k * math.pi / 3 for k in range(6)]])
    # Krone für große Türme
    bau('hf_krone', ring(0, .7, .06, GO, 16) + [zacken((math.cos(a) * .72, .16, math.sin(a) * .72), .2, .45, .05, GO) for a in [k * math.pi / 3 for k in range(6)]])
    bau('hf_bolzen', [ast((0, 0, -.42), (0, 0, .36), .05, .045, H3, 6), kugel((0, 0, .42), .1, GO, 1, 7), kasten((0, 0, -.4), (.12, .02, .1), ROT), kasten((0, 0, -.4), (.02, .12, .1), ROT)])
    # Tor, aus dem sie kommen: Steinbogen mit dunklem Staub darin
    L = [kasten((s * 1.3, 1.0, 0), (.3, 1.0, .42), S1) for s in (-1, 1)] + [kasten((s * 1.3, .14, 0), (.4, .14, .52), S3) for s in (-1, 1)] + [ei((0, 1.4, -.1), (1.12, 1.3, .1), (74, 50, 112), 14), kasten((0, .7, -.12), (1.1, .7, .06), (74, 50, 112))]
    L += [kasten((math.cos(a) * 1.3, 2 + math.sin(a) * .98, 0), (.27, .24, .4), S2 if k % 2 else S1) for k, a in [(k, (k + .5) * math.pi / 7) for k in range(7)]] + [ei((s * .34, 1.7, .02), (.13, .17, .05), (214, 160, 255), 8) for s in (-1, 1)]
    bau('hf_tor', L)
    # Pflasterstein-Platte, zwei Meter breit
    bau('hf_pflaster', [kasten((x, .02, z), (.3, .035, .27), f) for x, z, f in ((-.64, -.3, (206, 186, 164)), (0, -.32, (190, 170, 152)), (.63, -.28, (214, 196, 172)), (-.34, .3, (196, 176, 156)), (.33, .31, (210, 190, 166)), (-.94, .28, (186, 168, 150)), (.95, .3, (198, 180, 158)))])
    bau('hf_lampion', [ei((0, -.32, 0), (.24, .28, .24), WE, 12), scheibe(-.08, .07, .11, .09, GD, None, 10), scheibe(-.64, .07, .09, .11, GD, None, 10), ast((0, 0, 0), (0, -.05, 0), .02, .02, DU, 4)])
    # Karren, mit dem die Kisten kommen
    bau('hf_karren', [kasten((0, .62, 0), (1.5, .07, .78), H1)] + [kasten((0, .84, s * .78), (1.5, .16, .05), H3) for s in (-1, 1)] + [kasten((-1.5, .84, 0), (.05, .16, .78), H3)] + [([np.array((q[0], q[2], -q[1])) + np.array((x, .42, s * .9)) for q in P], [(n[0], n[2], -n[1]) for n in N], C) for x in (-.8, .8) for s in (-1, 1) for P, N, C in (scheibe(-.06, .12, .42, .42, H2, H2, 14), scheibe(-.08, .16, .14, .14, GO, GO, 10))] + [ast((1.5, .62, s * .4), (2.5, .5, s * .2), .05, .05, H2, 6) for s in (-1, 1)])

def meister():
    """Die Meister der Arena und ihre Waffen. Waffen liegen einzeln: Griff im Nullpunkt, Spitze nach +Y"""
    global SCHATTIERT; war = SCHATTIERT; SCHATTIERT = False
    GO, GD, WE, SW, RO = (255, 214, 92), (214, 150, 48), (255, 255, 250), (48, 40, 62), (232, 72, 92)
    GOLD, GOLD2, NACHT = ((255, 236, 140), (222, 148, 44)), ((236, 180, 74), (160, 92, 34)), ((92, 84, 170), (40, 32, 88))
    griff = lambda: ('handslot.r', quader(0, .85, 0, 0, 1.7, 0, (.02, .98)))  # unsichtbar, zeigt nur, wo die Waffe sitzt
    teile = ['Idle', 'Walking_A', 'Hit_A', 'Cheer', 'Sit_Floor_Idle', 'Throw', '2H_Melee_Attack_Chop', '2H_Melee_Attack_Slice', '2H_Melee_Idle', '1H_Melee_Attack_Slice_Diagonal', 'Running_A', 'Spellcast_Raise', '2H_Melee_Attack_Spinning']
    # Kettenkarl: Kettenglieder quer über der Brust, türkiser Umhang, Hörner aus Gold
    glieder = [scheibe(-.035, .07, .1, .1, (150, 158, 184) if q % 2 else (196, 204, 224), None, 10, 0, (0, 0, 0)) for q in range(9)]
    def leg(t, m, w): c, z = math.cos(w), math.sin(w); return ([np.array((x[0] * c + x[2] * z + m[0], x[1] + m[1], -x[0] * z + x[2] * c + m[2])) for x in t[0]], [(x[0] * c + x[2] * z, x[1], -x[0] * z + x[2] * c) for x in t[1]], t[2])
    kette = [leg(t, (-.36 + .09 * q, 1.12 - .062 * q, .3 + .07 * math.sin(q * math.pi / 8)), (.9 if q % 2 else -.5) + 1.2) for q, t in enumerate(glieder)]
    karl = kostuem('Skeleton_Warrior', 'meister_kette', 1, {(3, 0): ((104, 116, 156), (56, 60, 98)), (2, 2): ((78, 214, 200), (24, 116, 140)), (4, 0): ((255, 214, 92), (190, 122, 40)), (6, 2): GOLD2, (7, 0): ((150, 104, 82), (92, 60, 58)), (6, 0): GOLD2}, [('chest', kette)])
    figur('Skeleton_Warrior', 'meister_kette', {'Skeleton_Warrior_Helmet'}, teile, griff(), 'extra', [karl])
    # Hammerhans: Schmied mit Bärenmütze, rotem Bart und Lederschürze
    hans = kostuem('Barbarian', 'meister_hammer', 1, {(1, 0): ((255, 146, 72), (198, 78, 40)), (0, 1): ((150, 98, 70), (96, 58, 50)), (1, 1): ((214, 224, 240), (140, 150, 180)), (2, 1): ((255, 196, 96), (222, 120, 50)), (2, 2): ((206, 74, 66), (138, 36, 52)), (7, 0): ((134, 92, 74), (78, 50, 48)), (3, 2): ((92, 88, 130), (54, 48, 86)), (6, 0): ((168, 104, 70), (108, 62, 48))}, [('chest', [scheibe(1.0, .02, .001, .001, GO, None, 3)])])
    figur('Barbarian', 'meister_hammer', {'Barbarian_Hat'}, teile, griff(), 'extra', [hans])
    # Bumerang-Bert: Schlapphut mit Feder über der Kapuze
    oben = oberseite('Skeleton_Rogue', 'Skeleton_Rogue_Hood'); y = max(oben(x, z) for x in (-.2, 0, .2) for z in (-.1, .1)) - .16; HU, HB = (122, 190, 84), (84, 146, 66)
    hut = [scheibe(y, .06, .86, .8, HB, HU, 18), scheibe(y + .05, .3, .5, .36, HU, None, 14), scheibe(y + .06, .09, .52, .5, (226, 92, 70), None, 14), feder((.42, y + .12, .1), (.86, y + .78, -.35), .15, .05, (255, 240, 220)), feder((.4, y + .1, 0), (.98, y + .5, -.45), .11, .04, (250, 170, 70))]
    bert = kostuem('Skeleton_Rogue', 'meister_bumerang', 1, {(2, 2): ((150, 206, 96), (66, 126, 72)), (7, 0): ((198, 140, 92), (132, 82, 62)), (3, 0): ((226, 122, 82), (152, 66, 60)), (6, 0): GOLD2}, [('head', hut)])
    figur('Skeleton_Rogue', 'meister_bumerang', set(), teile, griff(), 'extra', [bert])
    # Goldritter: ganz aus Gold, nachtblauer Umhang, roter Federbusch, Flügel am Helm
    busch = [feder((0, 2.2 - .04 * k, .16 - .16 * k), (0, 2.86 - .16 * k, -.16 - .3 * k), .2, .1, RO if k % 2 == 0 else (255, 130, 120)) for k in range(4)]
    for s in (-1, 1):
        for k, (w, l) in enumerate(((1.1, .6), (.7, .54), (.3, .44))): busch.append(feder((s * .52, 1.88 - .06 * k, -.02), (s * (.52 + math.cos(w) * l), 1.88 - .06 * k + math.sin(w) * l, -.12 - .05 * k), .15, .05, WE if k % 2 == 0 else (255, 236, 180)))
        busch.append(kugel((s * .57, 1.92, 0), .13, RO, 1, 8))
    ritter = kostuem('Knight', 'meister_gold', 1, {(3, 0): GOLD, (7, 0): GOLD, (4, 0): GOLD2, (6, 0): NACHT, (0, 1): NACHT, (1, 1): (WE, (206, 214, 234)), (2, 1): GOLD, (3, 1): GOLD, (5, 1): NACHT, (6, 1): GOLD, (7, 1): GOLD2}, [('head', busch)])
    figur('Knight', 'meister_gold', {'Knight_Helmet', 'Knight_Cape'}, teile, griff(), 'extra', [ritter])
    # Klunkerkönig: rot und golden, hohe Zackenkrone voller Edelsteine, dicke Halskette, weißer Pelzkragen
    ED = [(232, 72, 92), (92, 196, 255), (120, 226, 140), (206, 130, 255)]
    krone = [scheibe(1.98, .2, .57, .6, GD, None, 18), scheibe(2.0, .13, .6, .62, GO, None, 18)]
    for k in range(8):
        w = k * math.pi / 4; x, z = math.sin(w), math.cos(w)
        krone += [ast((x * .55, 2.12, z * .55), (x * .66, 2.62 if k % 2 == 0 else 2.42, z * .66), .13, .045, GO, 7), kugel((x * .68, 2.68 if k % 2 == 0 else 2.47, z * .68), .085, ED[k // 2] if k % 2 == 0 else WE, 1, 8), ei((x * .62, 2.08, z * .62), (.09, .08, .09), ED[(k + 1) % 4], 7)]
    schmuck = [ei((math.sin(w) * .36, 1.17 - .13 * math.cos(w), .16 + .2 * math.cos(w)), (.07, .07, .07), GO, 7) for w in [(-1.4 + .35 * k) for k in range(9)]] + [scheibe(0, .07, .15, .15, GD, GO, 14, 0, (0, 0, 0))]
    P, N, C = schmuck.pop(); schmuck.append(([np.array((q[2], q[1] + .98, q[0] + .4)) for q in P], [(n[2], n[1], n[0]) for n in N], C)); schmuck.append(ei((0, .98, .48), (.085, .085, .05), ED[0], 9))
    kragen = [ei((math.sin(w) * .42, 1.24, math.cos(w) * .34 - .04), (.14, .11, .13), WE, 8) for w in [math.pi * (.35 + 1.3 * k / 9) for k in range(10)]]
    PUR = ((222, 66, 86), (132, 26, 66))
    koenig = kostuem('Knight', 'meister_koenig', 1, {(3, 0): PUR, (7, 0): GOLD, (4, 0): GOLD2, (6, 0): PUR, (0, 1): PUR, (1, 1): (WE, (206, 214, 234)), (2, 1): GOLD, (3, 1): GOLD, (5, 1): PUR, (6, 1): GOLD, (7, 1): GOLD2}, [('head', krone), ('chest', schmuck + kragen)])
    figur('Knight', 'meister_koenig', {'Knight_Helmet', 'Knight_Cape'}, teile, griff(), 'extra', [koenig])
    SCHATTIERT = war
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    E1, E2, E3, H1, H2 = (110, 114, 146), (164, 170, 200), (78, 78, 108), (170, 112, 70), (112, 76, 56)
    # Riesenhammer: Kopf quer, goldene Ringe, auf beiden Seiten ein Stern
    bau('m_hammer', [scheibe(-.55, 2.2, .075, .085, H1, None, 9), scheibe(-.62, .12, .13, .13, GD, GO, 9), scheibe(-.2, .5, .1, .1, (206, 74, 66), None, 9), scheibe(-.72, 1.44, .46, .46, E1, E2, 14, 0, (0, 1.72, 0)), scheibe(-.78, .16, .52, .52, GD, GO, 14, 0, (0, 1.72, 0)), scheibe(.62, .16, .52, .52, GD, GO, 14, 0, (0, 1.72, 0)), scheibe(-.1, .2, .49, .49, GD, None, 14, 0, (0, 1.72, 0))])
    # Kettenkugel: dunkles Eisen, stumpfe goldene Noppen, müdes Gesicht
    noppen = [np.array((math.cos(b) * math.sin(a), math.sin(b), math.cos(b) * math.cos(a))) for b, n in ((1.57, 1), (.62, 5), (-.55, 5)) for a in [2 * math.pi * k / n + (.63 if b > 0 else 0) for k in range(n)]]
    bau('m_kugel', [kugel((0, 0, 0), .52, E1, 1, 14)] + [ast(o * .46, o * .7, .13, .08, GO, 7) for o in noppen] + augen(.16, .1, .46, .1, 'müde') + mund(-.14, .48, .1))
    bau('m_glied', [ast((0, -.13, .075), (0, .13, .075), .036, .036, E2, 6), ast((0, -.13, -.075), (0, .13, -.075), .036, .036, E2, 6), ast((0, .13, .085), (0, .13, -.085), .036, .036, E2, 6), ast((0, -.13, .085), (0, -.13, -.085), .036, .036, E2, 6)])
    bau('m_glied2', [ast((.075, -.13, 0), (.075, .13, 0), .036, .036, E2, 6), ast((-.075, -.13, 0), (-.075, .13, 0), .036, .036, E2, 6), ast((.085, .13, 0), (-.085, .13, 0), .036, .036, E2, 6), ast((.085, -.13, 0), (-.085, -.13, 0), .036, .036, E2, 6)])
    bau('m_griff', [scheibe(-.2, .5, .07, .07, H1, None, 8), scheibe(-.24, .09, .1, .1, GD, GO, 8), scheibe(.28, .09, .1, .1, GD, GO, 8)])
    # Bumerang: liegt flach, Mitte im Nullpunkt, Spitzen gestreift
    arm = lambda s: [ast((0, 0, -.18), (s * .72, 0, .42), .17, .12, (240, 130, 60), 8), ast((s * .5, 0, .235), (s * .62, 0, .337), .155, .148, WE, 8), ei((s * .72, 0, .42), (.13, .12, .13), (226, 72, 66), 8)]
    flach = lambda L: [([np.array((p[0], p[1] * .5, p[2])) for p in P], N, C) for P, N, C in L]
    bau('m_bumerang', flach(arm(-1) + arm(1) + [kugel((0, 0, -.18), .19, (250, 176, 72), 1, 9)]) + [zacken((0, 0, 0), .001, .5, .001, GO)])
    # Langes Schwert, stumpf und rund an der Spitze
    bau('m_schwert', [scheibe(-.3, .42, .06, .06, H2, None, 8), kugel((0, -.34, 0), .11, RO, 1, 8), kasten((0, .16, 0), (.36, .055, .09), GO), kasten((0, .92, 0), (.115, .72, .035), (236, 240, 252)), kasten((0, .9, 0), (.035, .66, .05), (255, 226, 130)), ei((0, 1.64, 0), (.115, .14, .035), (236, 240, 252), 8)])
    # Helm von Hammerhans, sitzt auf dem Kopf (Nullpunkt: Rand). Und ein Edelstein vom Mantel des Klunkerkönigs in seiner Fassung
    bau('m_helm', [scheibe(0, .26, .7, .68, E2, None, 20), scheibe(.26, .22, .68, .55, E2, None, 20), scheibe(.48, .16, .55, .33, E2, None, 20), scheibe(.64, .07, .33, .08, E2, E2, 20), scheibe(-.08, .17, .76, .76, GD, GO, 20), kasten((0, -.2, .7), (.1, .26, .05), GO), scheibe(.66, .14, .15, .1, GD, GO, 10), kugel((0, .88, 0), .17, (226, 72, 66), 1, 10)] + [kasten((s * .69, -.26, -.05), (.06, .27, .26), E1) for s in (-1, 1)] + [ei((math.sin(w) * .77, 0, math.cos(w) * .77), (.07, .07, .07), WE, 7) for w in [k * math.tau / 10 for k in range(10)]])
    bau('m_klunker', [scheibe(.02, .24, .5, .33, (150, 222, 255), (226, 248, 255), 6), scheibe(-.56, .58, .05, .5, (70, 168, 246), None, 6), scheibe(-.62, .2, .1, .24, GD, GO, 8)] + [ast((math.sin(w) * .16, -.52, math.cos(w) * .16), (math.sin(w) * .5, .04, math.cos(w) * .5), .06, .05, GO, 6) for w in (.52, 2.62, 4.71)])

def schanze():
    """4-3: Riesenarmbrust, Mauersteine, Schild, Rollturm mit Zielscheiben und Staubwolke"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def vor(L, m=(0, 0, 0)): return [([np.array((q[0], -q[2], q[1])) + np.array(m) for q in P], [(n[0], -n[2], n[1]) for n in N], C) for P, N, C in L]  # stehendes schaut danach nach vorn
    S1, S2, S3, GO, GD, WE, DU = (150, 146, 168), (184, 180, 200), (118, 114, 138), (250, 204, 84), (206, 150, 56), (252, 248, 240), (58, 46, 80)
    H1, H2, H3, ROT, LILA = (186, 128, 78), (152, 100, 62), (214, 160, 104), (232, 92, 84), (128, 98, 184)
    # Fuß bleibt stehen, der Bogen dreht sich und zielt nach +z. Weiß sind die Teile, die im Spiel die Farbe des Spielers bekommen
    bau('ab_fuss', [scheibe(0, .16, .72, .64, S3, S2, 14), scheibe(.16, .1, .5, .44, GD, GO, 14), ast((0, .2, 0), (0, .82, 0), .17, .14, H2, 8)] + [ast((math.cos(a) * .55, .16, math.sin(a) * .55), (math.cos(a) * .12, .66, math.sin(a) * .12), .07, .06, H1, 6) for a in [k * math.pi / 2 + .78 for k in range(4)]])
    bau('ab_bogen', [kasten((0, .95, .15), (.16, .13, 1.15), H2), kasten((0, 1.09, .2), (.06, .03, 1.1), H3), kasten((0, .95, 1.22), (.2, .17, .1), GO), kasten((0, .95, -.95), (.2, .16, .08), GD), scheibe(.78, .08, .22, .22, GO, None, 10)] + [ast((s * .3, .92, -.9), (s * .3, 1.2, -.9), .05, .05, GD, 6) for s in (-1, 1)] + [ast((-.3, 1.2, -.9), (.3, 1.2, -.9), .05, .05, GD, 6)])
    bau('ab_arme', [ast((s * .12, 0, .06), (s * .78, 0, -.02), .13, .1, WE, 8) for s in (-1, 1)] + [ast((s * .78, 0, -.02), (s * 1.18, 0, -.3), .1, .07, WE, 8) for s in (-1, 1)] + [kugel((s * 1.2, 0, -.32), .1, GO, 1, 8) for s in (-1, 1)])
    bau('ab_sehne', [ast((-.5, 0, 0), (.5, 0, 0), .03, .03, (255, 250, 236), 5)])
    bau('ab_bolzen', [ast((0, 0, -.8), (0, 0, .62), .075, .07, H3, 8), ei((0, 0, .7), (.17, .17, .36), GO, 10)] + [kasten((0, 0, -.62), g, WE) for g in ((.16, .025, .24), (.025, .16, .24))])
    # Mauer: niedriger Sockel, darauf die Steine, die geklaut werden können
    bau('ab_sockel', [kasten((0, .24, 0), (1.12, .24, .42), S3), kasten((0, .5, 0), (1.14, .05, .5), S2)] + [kasten((x, y, .43), (.34, .09, .02), S1) for x, y in ((-.72, .32), (.1, .32), (.82, .32), (-.35, .12), (.45, .12))])
    bau('ab_stein', [kasten((0, .4, 0), (.62, .4, .36), S2), kasten((0, .83, 0), (.56, .04, .3), WE), kasten((0, .4, .37), (.48, .28, .02), (206, 202, 220)), zacken((0, .4, .41), .2, .5, .04, GO)])
    # Schild der Knochlinge: runder Holzdeckel mit Buckel
    bau('ab_schild', vor([scheibe(0, .1, .62, .58, H2, H1, 18), scheibe(.06, .06, .64, .64, GD, None, 18), scheibe(.1, .02, .4, .4, H3, H3, 16)]) + [ei((0, 0, .14), (.17, .17, .12), GO, 10)] + [kugel((math.cos(a) * .5, math.sin(a) * .5, .1), .05, GO, 1, 6) for a in [k * math.pi / 3 for k in range(6)]])
    # Rollturm, schaut nach +z: Wagen mit Rädern, zwei gleiche Stockwerke, Dach mit Fahne
    rad = lambda m: [([np.array((q[1], q[0], q[2])) + np.array(m) for q in P], [(n[1], n[0], n[2]) for n in N], C) for P, N, C in (scheibe(-.16, .32, .72, .72, H2, H1, 16), scheibe(-.2, .4, .24, .24, GO, GO, 10))]
    bau('ab_wagen', [kasten((0, .95, 0), (3.9, .22, 1.5), H2), kasten((0, 1.2, 0), (4.0, .06, 1.6), GD)] + [t for x in (-3.5, -1.2, 1.2, 3.5) for t in rad((x, .72, 1.45))] + [kasten((0, .5, .9), (3.6, .1, .1), H3)])
    L = [kasten((0, 1.35, 0), (3.6, 1.35, 1.25), LILA)] + [kasten((x, 1.35, 1.27), (.09, 1.35, .05), (106, 78, 158)) for x in (-2.7, -1.8, -.9, 0, .9, 1.8, 2.7)]
    L += [kasten((s * 3.6, 1.35, s2 * 1.2), (.17, 1.4, .17), H2) for s in (-1, 1) for s2 in (-1, 1)] + [kasten((0, y, s * 1.28), (3.75, .13, .1), H1) for y in (.13, 2.62) for s in (-1, 1)] + [kasten((s * 3.65, y, 0), (.1, .13, 1.3), H1) for y in (.13, 2.62) for s in (-1, 1)]
    bau('ab_stock', L)
    L = [kasten((0, .1, 0), (3.95, .1, 1.6), H1)] + [kasten((x, .5, 1.5), (.36, .32, .1), H3) for x in (-3.4, -2.04, -.68, .68, 2.04, 3.4)] + [kasten((s * 3.85, .5, z), (.1, .32, .34), H3) for s in (-1, 1) for z in (-.8, .6)]
    bau('ab_dach', L + [ast((0, .2, -.6), (0, 3.0, -.6), .08, .06, GD, 7), kugel((0, 3.1, -.6), .14, GO, 1, 8), kasten((.72, 2.5, -.6), (.66, .38, .03), ROT), ei((.72, 2.54, -.55), (.17, .16, .04), WE, 9)] + [ei((.72 + s * .06, 2.55, -.52), (.04, .05, .03), DU, 6) for s in (-1, 1)])
    bau('ab_ziel', vor([scheibe(0, .1, .74, .74, GD, None, 22), scheibe(.02, .1, .68, .68, ROT, ROT, 22), scheibe(.12, .02, .47, .47, WE, WE, 20), scheibe(.14, .02, .26, .26, ROT, ROT, 16)]))
    bau('ab_auf', vor([scheibe(0, .1, .74, .74, GO, None, 22), scheibe(.02, .1, .68, .68, (112, 206, 112), (128, 222, 124), 22)]) + [zacken((0, 0, .16), .46, .48, .08, (255, 236, 150))])
    # Staubwolke, aus der alle kommen. Vier Meter breit
    F = (206, 178, 236)
    bau('ab_wolke', [ei((x, y, z), (r, r * .82, r * .8), tuple(int(q * (.84 + .16 * y / 1.8)) for q in F), 12) for x, y, z, r in ((-1.5, .7, 0, 1.05), (0, .95, .1, 1.35), (1.5, .75, -.05, 1.1), (-.8, 1.7, -.2, .95), (.9, 1.75, -.15, 1.0), (0, 2.3, -.3, .75), (-2.2, .4, .3, .6), (2.2, .4, .25, .62))])

def klassiker():
    """Menüspiele S-2 bis S-4: Wehrgang über dem Tal mit leichten Fliegern, der große Käse mit neun Löchern und Huhn, Staubsteine mit Kugel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    r = np.random.default_rng(12); S1, S2, S3, S4 = (134, 126, 160), (168, 160, 190), (196, 188, 214), (104, 96, 130)
    H1, H2, H3, GO, GD, ROT, WE, DU = (170, 112, 70), (206, 150, 96), (124, 80, 54), (255, 212, 98), (216, 158, 56), (222, 84, 84), (255, 250, 240), (52, 40, 66)
    # Wehrgang: Platten in zwei Tönen, vorn Zinnen, hinten eine Brüstung, darunter geht es tief hinunter. An den Enden je ein Turm
    L = [kasten((0, -7.2, .1), (11.6, 7, 3.0), S4), kasten((0, -.5, .1), (11.7, .3, 3.12), S1)]
    for a in range(16):
        for b in range(4): v = .94 + .1 * r.random(); f = (S2, S3)[(a + b) % 2]; L.append(kasten((-10.9 + a * 1.453, -.11, -2.15 + b * 1.5), (.7, .11, .72), tuple(int(q * v) for q in f)))
    L += [kasten((x, .22, -2.72), (.52, .34, .2), S2) for x in np.linspace(-10.6, 10.6, 12)] + [kasten((x, .6, -2.72), (.58, .07, .27), S3) for x in np.linspace(-10.6, 10.6, 12)] + [kasten((0, .02, -2.72), (11.6, .12, .2), S1)]
    L += [kasten((0, .16, 3.0), (11.6, .2, .16), S1), kasten((0, .4, 3.0), (11.6, .06, .24), S3)]
    for q in range(26): L.append(kasten((-10.8 + r.random() * 21.6, -1 - r.random() * 8, 3.1), (.3 + r.random() * .3, .14, .04), S1))
    for s in (-1, 1):
        x = s * 13.1
        L += [scheibe(-14, 14.2, 2.1, 1.85, S4, None, 14, 1, (x, 0, 0)), scheibe(.2, .5, 2.15, 2.15, S2, S3, 14, 1, (x, 0, 0)), scheibe(.7, 1.0, 1.7, 1.7, S1, None, 14, 1, (x, 0, 0)), scheibe(1.7, 2.3, 2.15, .08, (126, 98, 190), None, 14, 1, (x, 0, 0)), kugel((x, 4.05, 0), .17, GO, 1, 8), ast((x, 4, 0), (x, 5.2, 0), .05, .04, GD, 6), kasten((x + .45, 4.85, 0), (.42, .25, .03), ROT)]
        L += [kasten((x, 1.2, 1.7), (.28, .32, .06), (255, 220, 130))]
    bau('gw_mauer', L)
    # Kleiner Flieger: wie der Flatterling, aber leicht, denn davon kommen viele. Nullpunkt in der Körpermitte, Flügel einzeln
    FL, FH, FI = (104, 112, 196), (150, 160, 232), (250, 164, 96)
    L = [kugel((0, 0, 0), .4, FL, .95, 9), ei((0, -.06, .16), (.26, .24, .25), FH, 7)]
    for s in (-1, 1): L += [ast((s * .18, .28, 0), (s * .32, .64, -.02), .14, .02, FL, 5), kugel((s * .14, .08, .33), .125, (255, 255, 250), 1, 7), kugel((s * .13, .08, .43), .06, DU, 1, 6), ast((s * .26, .27, .36), (s * .05, .17, .44), .025, .025, DU, 4)]
    bau('gw_klein', L)
    P, N, C = [], [], []; sp = [(0, .08), (.5, .5), (1.05, .34), (.84, -.04), (.62, -.24), (.45, -.08), (.28, -.28), (0, -.18)]
    for a, b in zip(sp, sp[1:]):
        for vz in (1, -1):
            for q in ([(0, 0), a, b] if vz < 0 else [(0, 0), b, a]): P.append(np.array((q[0], q[1], vz * .012 - q[0] * .1))); N.append((0, 0, vz)); C.append((FI if vz > 0 else (226, 132, 74)) + (255,))
    bau('gw_fluegel', [(P, N, C)])
    # Heuballen, liegt quer. Zerbröselt, indem er kleiner wird
    L = [kasten((0, .42, 0), (1.12, .4, .5), (236, 196, 104)), ei((0, .8, 0), (1.05, .13, .44), (250, 216, 126), 9)] + [kasten((x, .43, 0), (.05, .43, .53), H1) for x in (-.55, .55)]
    for q in range(16): x = -1.05 + r.random() * 2.1; L.append(ast((x, .15 + r.random() * .6, .48), (x + r.random() * .4 - .2, .1 + r.random() * .7, .62), .025, .015, (255, 228, 140), 4))
    bau('gw_heu', L)
    bau('gw_staub', [ei((0, 0, 0), (.27, .27, .27), (186, 156, 232), 8), ei((.14, .1, -.08), (.17, .17, .17), (212, 188, 246), 7), ei((-.13, .08, -.1), (.18, .18, .18), (164, 132, 214), 7), ei((0, .1, -.32), (.13, .13, .2), (212, 188, 246), 6)])
    # Der große Käse: gelber Laib mit roter Rinde, kleine Grübchen, neun Löcher mit Rand. Ein Stück fehlt und liegt daneben
    K1, K2, K3, RI, RD = (255, 214, 96), (255, 228, 134), (238, 184, 66), (226, 96, 72), (190, 66, 60)
    L = [scheibe(-1.7, .3, 8.9, 9.3, RD, None, 48), scheibe(-1.4, 1.1, 9.3, 9.3, RI, None, 48), scheibe(-.3, .3, 9.3, 9.0, RI, K1, 48)]
    loch = [(x * 4.5, z * 4.5) for x in (-1, 0, 1) for z in (-1, 0, 1)]
    for x, z in loch: L += [scheibe(.0, .035, 1.32, 1.26, K3, K3, 22, 1, (x, 0, z)), scheibe(.02, .04, 1.1, 1.06, (150, 92, 50), (104, 60, 44), 22, 1, (x, 0, z)), scheibe(.05, .015, .82, .8, (74, 42, 40), (58, 34, 40), 20, 1, (x, 0, z))]
    n = 0
    while n < 46:
        w, d, g = r.random() * 6.283, 8.5 * math.sqrt(r.random()), .1 + r.random() * .26; x, z = math.sin(w) * d, math.cos(w) * d
        if any(math.hypot(x - a, z - b) < 1.45 + g for a, b in loch): continue
        L.append(scheibe(.004 + n * .0002, .012, g, g * .95, K3, (244, 196, 80) if n % 3 else K2, 10, 1, (x, 0, z))); n += 1
    for q in range(20): w = q * 2 * math.pi / 20; L.append(scheibe(-.02, .05, .16, .13, K2, K2, 8, 1, (math.sin(w) * 8.78, 0, math.cos(w) * 8.78)))
    for q in range(3): w = 2.2 + q * 2.1; L.append(ei((math.sin(w) * 9.32, -.75, math.cos(w) * 9.32), (1.0, .42, 1.0), WE, 10))
    bau('lo_kaese', L)
    # Huhn: rund und weiß, roter Kamm, schaut nach +z
    L = [ei((0, .55, -.05), (.46, .5, .5), WE, 12), ei((0, 1.08, .12), (.3, .34, .3), WE, 11), ast((0, 1.06, .38), (0, 1.0, .62), .1, .02, (255, 170, 60), 7), ei((0, .86, .42), (.07, .13, .06), ROT, 7)]
    L += [ei((0, 1.42 - abs(q) * .06, .12 - q * .16), (.06, .14, .11), ROT, 7) for q in (-1, 0, 1)] + [ei((s * .42, .58, -.06), (.12, .3, .34), (232, 222, 226), 9) for s in (-1, 1)] + [ast((0, .75, -.42), (q * .16, 1.12, -.66), .1, .05, (232, 222, 226), 6) for q in (-1, 0, 1)]
    bau('lo_huhn', L + augen(.15, 1.16, .33, .08))
    # Staubsteine: glatt, mit Eisenband, mit einer Kugel darin. Null unten, 1,46 breit
    def stein(f, h): return [kasten((0, .36, 0), (.7, .36, .41), f), kasten((0, .74, 0), (.62, .04, .33), h)]
    L1, L2, L3 = (176, 146, 226), (212, 190, 248), (142, 112, 196)
    bau('mb_stein', stein(L1, L2) + [ei((-.3, .74, .1), (.2, .08, .14), (232, 216, 255), 7), ei((.34, .72, -.12), (.17, .08, .13), (232, 216, 255), 7)] + [kasten((x, y, .42), (.2, .08, .02), L3) for x, y in ((-.3, .5), (.25, .24))])
    bau('mb_hart', stein((122, 128, 160), (160, 168, 202)) + [kasten((x, .4, 0), (.09, .42, .45), (84, 88, 118)) for x in (-.42, .42)] + [kugel((x, .82, z), .07, (214, 220, 240), .8, 6) for x in (-.42, .42) for z in (-.24, .24)])
    bau('mb_drin', stein((246, 190, 92), (255, 222, 140)) + [kugel((0, .76, 0), .27, ROT, .8, 10), scheibe(.76, .03, .36, .34, GD, GD, 14)])
    # Kugel: rot und weiß in Vierteln, damit man sie rollen sieht. Nullpunkt in der Mitte
    P, N, C = kugel((0, 0, 0), .46, ROT, 1, 16); C = [((255, 246, 226) if (N[q // 3 * 3][0] + N[q // 3 * 3 + 1][0] + N[q // 3 * 3 + 2][0] > 0) == (N[q // 3 * 3][2] + N[q // 3 * 3 + 1][2] + N[q // 3 * 3 + 2][2] > 0) else (232, 84, 84)) + (255,) for q in range(len(P))]
    bau('mb_kugel', [(P, N, C)] + [kugel((0, s * .42, 0), .1, GO, .7, 8) for s in (-1, 1)])

def koerper(quell, teile, null, bild=None):
    """Netze einer Figur in Ruhelage als Körper mit Punktfarben aus dem Farbbild, null wird zum Nullpunkt."""
    g = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/{quell}.glb')[0]); j = g.j; b = np.asarray(bild or g.bild().convert('RGB')); gel = j['skins'][0]['joints']; ibm = g.acc(j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float); L = []
    for ni, k in enumerate(j['nodes']):
        if 'mesh' not in k or k['name'] not in teile: continue
        for q in j['meshes'][k['mesh']]['primitives']:
            a = q['attributes']; p = g.acc(a['POSITION']).astype(float); n = g.acc(a['NORMAL']).astype(float); u = g.acc(a['TEXCOORD_0']).astype(float); idx = g.acc(q['indices']).reshape(-1).astype(int)
            if 'skin' not in k:
                m = np.eye(4); x = ni
                while x not in gel: m = lokal(j['nodes'][x]) @ m; x = g.vater[x]
                m = np.linalg.inv(ibm[gel.index(x)]) @ m; p = p @ m[:3, :3].T + m[:3, 3]; n = n @ np.linalg.inv(m[:3, :3]); n /= np.linalg.norm(n, axis=1, keepdims=True)
            c = b[np.clip((u[:, 1] % 1 * b.shape[0]).astype(int), 0, b.shape[0] - 1), np.clip((u[:, 0] % 1 * b.shape[1]).astype(int), 0, b.shape[1] - 1)]
            L.append((list(p[idx] - null), list(n[idx]), [tuple(int(z) for z in x) + (255,) for x in c[idx]]))
    return L

def garten():
    """S-5: Hecken in drei Formen, Kiesboden, Geisterlaube, Staubgeist mit Gesichtern und vier Erkennungszeichen, goldene Glocke auf dem Sockel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    r = np.random.default_rng(31); G1, G2, G3, G4 = (62, 128, 84), (84, 156, 96), (112, 184, 108), (42, 92, 70)
    GO, GD, WE, DU, ROT, ST, SD, KI, KD = (255, 212, 98), (216, 158, 56), (255, 250, 240), (52, 40, 66), (232, 80, 96), (176, 168, 196), (128, 120, 156), (222, 204, 172), (204, 184, 152)
    # Hecke: ein Kasten von 2 m, der an den Nachbarn anschließt, oben und an den Seiten Laubbüschel. Drei verschiedene, eine blüht
    for nr in range(3):
        L = [kasten((0, .55, 0), (1.0, .55, 1.0), G1), kasten((0, .06, 0), (1.03, .08, 1.03), G4)]
        for a in range(3):
            for b in range(3): m = np.array(((a - 1) * .64 + r.uniform(-.08, .08), 1.08, (b - 1) * .64 + r.uniform(-.08, .08))); L.append(ei(m, (.4 + r.uniform(-.04, .06), .2 + r.uniform(0, .09), .4 + r.uniform(-.04, .06)), (G2, G3, G2, G1)[int(r.integers(4))], 7))
        for s in (-1, 1):
            for q in range(3): v = (q - 1) * .64 + r.uniform(-.1, .1); L += [ei((v, .5 + r.uniform(-.14, .24), s * .97), (.3, .27, .12), (G2, G1)[q % 2], 6), ei((s * .97, .5 + r.uniform(-.14, .24), v), (.12, .27, .3), (G1, G2)[q % 2], 6)]
        if nr == 1:
            for q in range(6): x, z = r.uniform(-.75, .75), r.uniform(-.75, .75); f = ((255, 170, 196), (255, 236, 170), (214, 190, 255))[q % 3]; L += [ei((x, 1.34, z), (.13, .06, .13), f, 6), kugel((x, 1.39, z), .05, GO, 1, 5)]
        bau('ga_hecke%d' % nr, L)
    # Kiesboden für das ganze Labyrinth, helle und dunklere Felder, Rand aus Steinen
    L = [kasten((0, -.09, 0), (15.1, .1, 9.1), KD)]
    for z in range(9):
        for x in range(15): v = .96 + .07 * r.random(); f = KI if (x + z) % 2 else (214, 195, 162); L.append(kasten(((x - 7) * 2, .005, (z - 4) * 2), (.985, .015, .985), tuple(int(q * v) for q in f)))
    bau('ga_boden', L)
    # Laube: sechs Felder breit drei mal zwei, vier Pfosten mit Lichterkette, niedriger Zaun, nach hinten offen
    L = [kasten((0, .03, 0), (2.98, .03, 1.98), (96, 78, 132)), ei((0, .05, 0), (2.5, .05, 1.5), (132, 108, 178), 14)]
    for sx in (-1, 1):
        for sz in (-1, 1): L += [ast((sx * 2.8, 0, sz * 1.8), (sx * 2.8, 2.5, sz * 1.8), .1, .08, ST, 7), kugel((sx * 2.8, 2.62, sz * 1.8), .17, GO, 1, 8), scheibe(0, .16, .24, .2, SD, None, 8, 1, (sx * 2.8, 0, sz * 1.8))]
        for q in range(5): L.append(kasten((sx * 2.8, .32, -1.5 + q * .75), (.05, .3, .09), WE))
        L += [kasten((sx * 2.8, .45, 0), (.04, .05, 1.75), WE)]
    for q in range(9): L.append(kasten((-2.4 + q * .6, .32, 1.8), (.09, .3, .05), WE))
    L.append(kasten((0, .45, 1.8), (2.75, .05, .04), WE))
    for sz in (-1.8, 1.8):
        for q in range(9):
            u = (q + .5) / 9; x = -2.8 + 5.6 * u; y = 2.5 - 1.1 * (1 - (2 * u - 1) ** 2) * .55
            L.append(kugel((x, y, sz), .085, ((255, 224, 130), (255, 170, 190), (160, 226, 255))[q % 3], 1, 6))
    bau('ga_laube', L)
    # Staubgeist: ein Tuch mit welligem Saum, zwei Ärmchen. Weiß, die Farbe kommt im Spiel. Nullpunkt am Boden
    P, N, C = [], [], []; ringe = [(.0, .55), (.14, .56), (.34, .52), (.62, .49), (.88, .43), (1.08, .31), (1.2, .15), (1.24, 0.0)]; n = 20
    def punkt(k, w): y, R = ringe[k]; q = 2 * math.pi * w / n; wl = (1 - k / 3) if k < 3 else 0; return np.array(((R + .06 * wl * math.sin(5 * q)) * math.sin(q), y + (.09 * math.sin(5 * q + 1) + .02) * (k == 0), (R + .06 * wl * math.sin(5 * q)) * math.cos(q)))
    for k in range(len(ringe) - 1):
        for w in range(n):
            a, b, c, d = punkt(k, w), punkt(k, w + 1), punkt(k + 1, w + 1), punkt(k + 1, w); h = .8 + .2 * min(1, (k + 1) / 4); f = tuple(int(q * h) for q in (255, 255, 255)) + (255,)
            for t in ((a, b, c), (a, c, d)):
                no = np.cross(t[1] - t[0], t[2] - t[0]); l = np.linalg.norm(no)
                if l < 1e-9: continue
                for q in t: m = np.array((q[0], (q[1] - .55) * .55, q[2])); m = m / max(1e-6, np.linalg.norm(m)); P.append(q); N.append(m); C.append(f)
    bau('ga_geist', [(P, N, C)] + [ei((s * .52, .62, .12), (.13, .1, .17), (255, 255, 255), 8) for s in (-1, 1)])
    # Gesichter: frech, erschrocken, schwindlig, froh. Sie sitzen auf dem Tuch
    auge = lambda s, g=1: [ei((s * .17, .84, .42), (.105 * g, .14 * g, .06), DU, 10), kugel((s * .17 + .035, .89, .475), .035, WE, 1, 6)]
    bau('ga_frech', auge(-1) + auge(1) + [ast((-.12, .6, .485), (.0, .56, .5), .028, .028, DU, 5), ast((0, .56, .5), (.12, .6, .485), .028, .028, DU, 5), ei((0, .53, .495), (.05, .06, .03), (240, 120, 150), 7)])
    bau('ga_bang', [ei((s * .17, .86, .41), (.14, .17, .07), WE, 10) for s in (-1, 1)] + [kugel((s * .16, .85, .475), .045, DU, 1, 6) for s in (-1, 1)] + [ei((0, .56, .49), (.07, .1, .035), DU, 8)] + [ei((.36, 1.0, .3), (.05, .09, .04), (150, 220, 255), 6)])
    bau('ga_wirr', [t for s in (-1, 1) for t in (ast((s * .17 - .09, .93, .43), (s * .17 + .09, .77, .46), .028, .028, DU, 5), ast((s * .17 + .09, .93, .43), (s * .17 - .09, .77, .46), .028, .028, DU, 5))] + [ast((-.1 + q * .066, .56 + .03 * (q % 2), .49), (-.034 + q * .066, .56 + .03 * ((q + 1) % 2), .49), .024, .024, DU, 5) for q in range(3)])
    bau('ga_froh', augen(.17, .82, .44, .13, 'froh') + [ei((0, .6, .47), (.1, .07, .045), (200, 70, 96), 9)] + [ei((s * .3, .7, .4), (.07, .045, .03), (255, 176, 190), 7) for s in (-1, 1)])
    # Woran man sie erkennt: Schleife, Brille, Schlafmütze, Blume
    bau('ga_ding0', [ei((s * .16, 1.27, .08), (.17, .12, .07), ROT, 8) for s in (-1, 1)] + [kugel((0, 1.27, .1), .075, (255, 130, 140), 1, 7)])
    brille = lambda s: [tuple(x[:36] for x in ast((s * .175 + math.cos(w) * .165, .85 + math.sin(w) * .165, .49), (s * .175 + math.cos(w + .5236) * .165, .85 + math.sin(w + .5236) * .165, .49), .026, .026, GO, 5)) for w in (q * .5236 for q in range(12))]
    bau('ga_ding1', brille(-1) + brille(1) + [ast((-.02, .88, .52), (.02, .88, .52), .026, .026, GO, 5)])
    muetze = [(0, 1.02, -.02, .36), (.03, 1.24, -.06, .27), (.12, 1.42, -.12, .18), (.27, 1.5, -.16, .1)]
    bau('ga_ding2', [ast(a[:3], b[:3], a[3], b[3], ((96, 130, 226), (240, 244, 255))[k % 2], 10) for k, (a, b) in enumerate(zip(muetze, muetze[1:]))] + [kugel((.36, 1.42, -.16), .11, WE, 1, 8), scheibe(.97, .1, .39, .37, WE, None, 14, 1, (0, 0, -.02))])
    bau('ga_ding3', [ast((0, 1.2, 0), (.05, 1.42, 0), .025, .022, G2, 5)] + [ei((.05 + math.cos(w) * .12, 1.5 + math.sin(w) * .12, .02), (.075, .075, .035), WE, 7) for w in np.arange(6) * 1.0472] + [kugel((.05, 1.5, .045), .07, GO, 1, 7)])
    # Glocke auf einem Steinsockel, sie selbst einzeln, damit sie schwingt. Ihr Nullpunkt ist die Aufhängung
    L = [scheibe(0, .16, .62, .56, SD, ST, 14), scheibe(.16, .14, .46, .42, ST, WE, 14)]
    for s in (-1, 1): L += [ast((s * .42, .2, 0), (s * .42, 1.3, 0), .06, .05, WE, 7), kugel((s * .42, 1.36, 0), .09, GO, 1, 7)]
    L.append(ast((-.42, 1.26, 0), (.42, 1.26, 0), .045, .045, GD, 7)); bau('ga_sockel', L)
    bau('ga_glocke', [scheibe(-.2, .16, .2, .1, GO, None, 14), kugel((0, -.06, 0), .11, GO, .9, 10), scheibe(-.52, .32, .28, .2, GO, None, 14), scheibe(-.6, .08, .35, .29, GD, GD, 14), kugel((0, -.64, 0), .09, GD, 1, 7)])

def klapper():
    """Der fünfte Held: ein freundlicher Knochling mit Mütze und Schal. Kopf und Arm gibt es noch einmal einzeln, wenn sie unterwegs sind"""
    global SCHATTIERT; war = SCHATTIERT; SCHATTIERT = False
    WE, SW, GO, GD = (255, 255, 250), (48, 40, 62), (255, 214, 92), (214, 150, 48); T1, T2 = (72, 206, 204), (34, 140, 160)
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def ring(y, R, d, F, n=14, z=0, m=6):  # Wulst um die Hochachse, Farben in Streifen
        ort = lambda q, k: np.array(((R + d * math.cos(k * 6.2832 / m)) * math.cos(q * 6.2832 / n), y + d * math.sin(k * 6.2832 / m), z + (R + d * math.cos(k * 6.2832 / m)) * math.sin(q * 6.2832 / n))); mi = lambda q: np.array((R * math.cos(q * 6.2832 / n), y, z + R * math.sin(q * 6.2832 / n)))
        P, N, C = [], [], []
        for q in range(n):
            for k in range(m):
                for a, b in ((q, k), (q, k + 1), (q + 1, k), (q + 1, k), (q, k + 1), (q + 1, k + 1)): p = ort(a, b); r = p - mi(a); P.append(p); N.append(r / np.linalg.norm(r)); C.append(F[q // 2 % len(F)] + (255,))
        return [(P, N, C)]
    # große freundliche Augen in den Höhlen, rote Backen. Der Schädel reicht von y 1.31 bis 2.17
    # die Höhlen sind schräg, das sähe böse aus: zugesetzt, davor runde Augen und ein Lächeln
    gesicht = lambda f=SW, k=(255, 248, 232): [ei((s * .15, 1.665, .27), (.17, .135, .14), k, 10) for s in (-1, 1)] + augen(.17, 1.67, .375, .135, '', f) + [ei((s * .335, 1.47, .3), (.075, .045, .03), (255, 150, 140), 7) for s in (-1, 1)]
    def schal(a, b, ende=1):
        L = ring(1.27, .3, .1, (a, b), 16)
        if ende: L += [ast((.16 + .03 * k, 1.2 - .02 * k, -.3 - .14 * k), (.19 + .03 * k, 1.18 - .05 * k, -.44 - .14 * k), .085, .09, (a, b)[k % 2], 6) for k in range(4)]
        return L
    muetze = [ei((0, 1.99, -.03), (.475, .36, .475), T1, 12)] + ring(1.93, .45, .075, (WE, (206, 240, 242)), 14, -.02) + [ei((0, 2.42, -.06), (.17, .16, .17), WE, 8)]
    KH = {(1, 1): ((255, 248, 232), (232, 212, 190))}  # heller, freundlicher Knochen
    felder = [
        {**KH, (5, 0): (T1, T2), (6, 0): ((96, 88, 150), (58, 50, 104)), (7, 0): ((150, 96, 70), (100, 62, 52)), (3, 0): (GO, GD)},
        {**KH, (5, 0): ((108, 190, 92), (52, 124, 66)), (6, 0): ((240, 140, 52), (190, 84, 34)), (7, 0): ((120, 74, 56), (84, 50, 46)), (3, 0): ((108, 190, 92), (52, 124, 66))},
        {**KH, (5, 0): ((74, 62, 108), (38, 30, 62)), (6, 0): ((74, 62, 108), (38, 30, 62)), (7, 0): ((60, 50, 84), (30, 24, 48)), (3, 0): ((236, 80, 92), (138, 28, 60))},
        {**KH, (5, 0): ((74, 88, 196), (30, 26, 92)), (6, 0): ((168, 120, 236), (84, 48, 160)), (7, 0): ((74, 88, 196), (30, 26, 92)), (3, 0): (GO, GD)},
        {(1, 1): ((255, 236, 150), (232, 170, 72)), (5, 0): ((236, 80, 92), (138, 28, 60)), (6, 0): ((255, 255, 255), (206, 214, 234)), (7, 0): ((240, 184, 76), (160, 92, 34)), (3, 0): ((236, 80, 92), (138, 28, 60))}]
    OR, OD, GR = (255, 158, 60), (232, 120, 40), (108, 190, 92)
    kuerbis = [ei((math.sin(w) * .2, 1.99, math.cos(w) * .2 - .03), (.3, .33, .3), OR if q % 2 else OD, 9) for q, w in enumerate(k * 1.0472 for k in range(6))] + [ast((0, 2.26, -.03), (.05, 2.46, -.1), .075, .05, (112, 150, 70), 7), ast((.05, 2.46, -.1), (.16, 2.5, -.12), .05, .04, (112, 150, 70), 6), ei((-.2, 2.33, .03), (.17, .03, .1), GR, 8)]
    zylinder = [scheibe(1.98, .05, .62, .62, (58, 48, 86), (74, 62, 108), 22), scheibe(2.02, .46, .37, .42, (58, 48, 86), (84, 72, 122), 20), scheibe(2.04, .11, .385, .39, (236, 80, 92), None, 20), ei((.33, 2.12, .2), (.07, .13, .04), WE, 7)]
    fliege = [ei((s * .13, 1.2, .37), (.12, .085, .05), (236, 80, 92), 8) for s in (-1, 1)] + [kugel((0, 1.2, .4), .05, GO, 1, 7)]
    kappe = [ei((0, 1.99, -.03), (.475, .33, .475), (74, 88, 196), 12)] + ring(1.93, .45, .06, (GO, GD), 14, -.02) + sterne([((0, 2.12, .44), .14, 0), ((-.36, 2.1, .24), .08, -1.0), ((.36, 2.1, .24), .08, 1.0)]) + [ast((0, 2.28, -.05), (0, 2.46, -.05), .025, .02, GD, 5)] + sterne([((0, 2.55, -.05), .13, 0)])
    kopf = [gesicht() + muetze, gesicht() + kuerbis, gesicht() + zylinder, gesicht((56, 60, 150)) + kappe, gesicht((120, 60, 40), (255, 236, 150)) + koenigskrone(2.03, .36)]
    hals = [schal(WE, T1), [ei((math.sin(w) * .3, 1.25, math.cos(w) * .3), (.15, .05, .15), GR if q % 2 else (78, 156, 78), 7) for q, w in enumerate(k * .7854 for k in range(8))], fliege, schal((168, 120, 236), GO), schal((236, 80, 92), WE)]
    extra = besondere('klapper'); augenfarbe = [SW, (46, 84, 170), (170, 44, 30), (150, 30, 130), SW, SW]
    for n, (f, t) in enumerate(extra): t[0] = ('head', gesicht(augenfarbe[n]) + t[0][1]); felder.append(f); kopf.append(t[0][1])
    teile = [kostuem('Skeleton_Minion', 'klapper', n, felder[n], [('head', kopf[n]), ('chest', hals[n])]) for n in range(5)] + [kostuem('Skeleton_Minion', 'klapper', n + 5, f, t) for n, (f, t) in enumerate(extra)]
    arme = [k + s for s in ('.r', '.l') for k in ('upperarm', 'lowerarm', 'wrist', 'hand')]
    figur('Skeleton_Minion', 'klapper', set(), ['Idle', 'Running_A', 'Throw', 'Taunt', 'Death_C_Skeletons', 'Death_C_Skeletons_Resurrect', 'Spellcast_Raise', '2H_Melee_Attack_Chop', 'Rolle', 'Hit_A', 'Cheer', 'Sit_Floor_Idle', 'Walking_Backwards', 'Running_Strafe_Left', 'Running_Strafe_Right', 'Jump_Idle', 'Jump_Full_Short'],
          kostueme=teile[1:], ohne={'Skeleton_Minion_Eyes'}, punkte=[(k, (0, 0, 1)) for k in ['head'] + arme + ['chest', 'spine', 'hips'] + [k + s for s in ('.l', '.r') for k in ('upperleg', 'lowerleg', 'foot', 'toes')]], ohnekleid=teile[0])
    os.replace(f'{ZIEL}/klapper-k0.png', f'{ZIEL}/klapper.png'); SCHATTIERT = war
    mitte = np.array((0, 1.74, 0))
    for n in range(len(kopf)):
        b = Image.open(f'{ZIEL}/klapper{f"-k{n}" if n else ""}.png').convert('RGB')
        bau(f'klapper_kopf{n}', koerper('Skeleton_Minion', {'Skeleton_Minion_Head', 'Skeleton_Minion_Jaw'}, mitte, b) + [([np.array(p) - mitte for p in P], N, C) for P, N, C in kopf[n]])
    bau('klapper_arm', koerper('Skeleton_Minion', {'Skeleton_Minion_ArmRight'}, np.array((-.56, 1.11, 0)), Image.open(f'{ZIEL}/klapper.png').convert('RGB')))

def turnier():
    """4-5: Der Knochenritter mit abnehmbarem Kopf, Schwert und Schild, dazu Ponys, Knochengaul, Hürden, Schranke, Möhre, Polsterhammer und die Mauer, die mitläuft"""
    global SCHATTIERT; war = SCHATTIERT; SCHATTIERT = False
    GO, GD, WE, ROT, RD, DU = (255, 214, 92), (214, 150, 48), (255, 250, 238), (226, 72, 86), (150, 40, 70), (48, 40, 62)
    griff = ('handslot.r', quader(0, .85, 0, 0, 1.7, 0, (.02, .98)))
    teile = ['Idle', 'Idle_Combat', 'Walking_A', 'Hit_A', 'Cheer', 'Taunt', 'Sit_Floor_Idle', 'Sit_Chair_Idle', 'Throw', 'Blocking', 'Block_Attack', '1H_Melee_Attack_Chop', '1H_Melee_Attack_Slice_Horizontal', '1H_Melee_Attack_Slice_Diagonal', '2H_Melee_Attack_Chop', '2H_Melee_Attack_Spinning', 'Running_A']
    S1, S2, S3 = (204, 212, 232), (150, 160, 192), (96, 102, 140)
    # Brustpanzer mit Wappen, Halskragen, große Schulterkugeln, Gürtel mit Schnalle
    panzer = [ei((0, 1.02, .04), (.44, .36, .36), S1, 14), kasten((0, 1.04, .385), (.045, .24, .03), GO), kasten((0, 1.1, .39), (.17, .045, .03), GO), scheibe(1.3, .1, .3, .24, S2, DU, 14), scheibe(1.3, .035, .32, .32, GO, None, 14), scheibe(.68, .1, .37, .38, RD, None, 14), kasten((0, .73, .37), (.09, .08, .04), GO)]
    schulter = lambda s: [ei((s * .5, 1.22, 0), (.25, .22, .26), S1, 11), ei((s * .54, 1.13, 0), (.27, .1, .28), S2, 10), kugel((s * .56, 1.4, 0), .07, GO, 1, 7)]
    r = kostuem('Skeleton_Warrior', 'knochenritter', 1, {(3, 0): (S1, S3), (2, 2): ((236, 84, 92), (140, 34, 72)), (4, 0): ((255, 226, 120), (206, 140, 48)), (6, 2): (S1, S2), (7, 0): (S2, S3), (6, 0): (S1, S2)}, [('chest', panzer + schulter(1) + schulter(-1))])
    figur('Skeleton_Warrior', 'knochenritter', set(), teile, griff, 'extra', [r], ohne={'Skeleton_Warrior_Head', 'Skeleton_Warrior_Eyes', 'Skeleton_Warrior_Jaw'}, punkte=[('head', (0, 0, 1)), ('handslot.l', (0, 0, 1))])
    SCHATTIERT = war
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def ring(y, R, d, f, n=18): return [tuple(x[:36] for x in ast((math.cos(w) * R, y, math.sin(w) * R), (math.cos(w + 6.2832 / n) * R, y, math.sin(w + 6.2832 / n) * R), d, d, f, 6)) for w in (q * 6.2832 / n for q in range(n))]
    def steh(L): return [([np.array((q[0], q[2], -q[1])) for q in P], [np.array((n[0], n[2], -n[1])) for n in N], C) for P, N, C in L]  # liegende Ringe aufstellen, Achse nach vorn
    # Der Kopf: Schädel aus dem Baukasten, darüber ein übergroßer Helm mit offenem Visier und rotem Federbusch. Nullpunkt am Hals
    g = Glb(glob.glob(f'{QUELLE}/KayKit-Character*/addons/*/Characters/gltf/Skeleton_Warrior.glb')[0]); s = g.j['skins'][0]; m = g.acc(s['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float)[[g.j['nodes'][x]['name'] for x in s['joints']].index('head')]
    hals = np.linalg.inv(m)[:3, 3]; kopf = koerper('Skeleton_Warrior', {'Skeleton_Warrior_Head', 'Skeleton_Warrior_Eyes', 'Skeleton_Warrior_Jaw'}, hals); q = np.concatenate([np.array(x[0]) for x in kopf]); a, b = q.min(0), q.max(0); mi, ha = (a + b) / 2, (b - a) / 2
    print('Kopf von', a.round(2), 'bis', b.round(2), 'Hals', hals.round(2))
    X, Y, Z = ha * 1.12; oben = mi[1] + ha[1] * .28
    L = kopf + [scheibe(oben, Y * .3, X * 1.06, X * 1.04, S1, None, 20), scheibe(oben - .05, .1, X * 1.12, X * 1.12, GO, None, 20), ei((0, oben + Y * .3, mi[2]), (X * 1.04, Y * .78, Z * 1.02), S1, 16), kasten((0, oben + Y * .7, mi[2] + Z * .72), (.05, Y * .36, .1), GO)]
    for v in (-1, 1): L += [scheibe(-.05, .1, .13, .13, GD, GO, 10, 0, (v * X * 1.06, oben + .1, mi[2])), kasten((v * X * .99, oben - Y * .5, mi[2] - Z * .05), (.05, Y * .52, Z * .5), S2)]
    L += [t for v in (-1, 1) for t in (ei((v * X * .4, mi[1] + ha[1] * .0, mi[2] + Z * .93), (X * .3, Y * .25, .09), DU, 12), ei((v * X * .4, mi[1] - .0, mi[2] + Z * .99), (X * .19, Y * .17, .08), (120, 226, 255), 10), kugel((v * X * .4 + .035, mi[1] + .05, mi[2] + Z * 1.06), .03, WE, 1, 6))]
    L += [ei((0, oben - Y * .42, mi[2] - Z * .72), (X * .92, Y * .72, Z * .34), S2, 12), kasten((0, oben + Y * .5, mi[2] + Z * 1.0), (X * .74, .05, .05), S3), kasten((0, oben + Y * .32, mi[2] + Z * 1.08), (X * .8, .05, .05), S3)]
    y = oben + Y * 1.02
    L += [scheibe(y - .04, .14, .09, .07, GO, None, 9)] + [feder((0, y + .06, mi[2] + .1 - .12 * k), (0, y + .92 - .17 * k, mi[2] - .12 - .34 * k), .17, .15, ROT if k % 2 == 0 else (255, 126, 120)) for k in range(4)]
    bau('ri_kopf', L)
    # Schwert so lang wie er, Schild mit Krone und lachendem Knochen. Griff im Nullpunkt, Spitze nach +y; Schild schaut nach +z
    bau('ri_schwert', [scheibe(-.24, .36, .055, .055, RD, None, 8), kugel((0, -.3, 0), .1, GO, 1, 8), kasten((0, .16, 0), (.36, .055, .07), GO), kugel((.36, .16, 0), .08, GO, 1, 7), kugel((-.36, .16, 0), .08, GO, 1, 7), kasten((0, 1.02, 0), (.13, .82, .035), S1), kasten((0, 1.0, 0), (.035, .78, .045), WE), kasten((0, 1.9, 0), (.09, .09, .03), S1), kasten((0, 2.0, 0), (.045, .06, .025), WE), kugel((0, .16, .08), .055, ROT, 1, 7)])
    L = steh([scheibe(-.05, .1, .6, .6, S2, ROT, 24), scheibe(.05, .035, .38, .36, RD, GO, 20)] + ring(.05, .6, .055, GO, 22)) + [ast((-.17, -.17, -.1), (.17, .17, -.1), .045, .045, WE, 6), ast((.17, -.17, -.1), (-.17, .17, -.1), .045, .045, WE, 6)] + [kugel((x_, y_, -.1), .07, WE, 1, 7) for x_ in (-.19, .19) for y_ in (-.19, .19)]
    bau('ri_schild', [([np.array((-q[0], q[1], -q[2])) for q in P], [np.array((-n[0], n[1], -n[2])) for n in N], C) for P, N, C in L])
    # Pony: rund und kurzbeinig, Mähne und Decke weiß, sie bekommen die Farbe des Helden. Schaut nach +z, Sattel bei y .98
    F1, F2, F3 = (214, 160, 110), (240, 200, 156), (120, 78, 58)
    bau('lz_pony', [ei((0, .78, -.05), (.36, .34, .62), F1, 14), ei((0, .7, -.02), (.31, .3, .52), F2, 12), ast((0, .92, .42), (0, 1.32, .66), .24, .19, F1, 10), ei((0, 1.42, .82), (.21, .22, .3), F1, 12), ei((0, 1.34, 1.04), (.18, .16, .17), F2, 10)] + [t for v in (-1, 1) for t in (ei((v * .13, 1.66, .7), (.06, .13, .05), F1, 7), ei((v * .19, 1.5, .92), (.045, .07, .05), DU, 8), kugel((v * .205, 1.53, .95), .02, WE, 1, 5), ei((v * .08, 1.36, 1.2), (.025, .03, .02), F3, 5))] + [kasten((0, 1.02, -.08), (.2, .05, .24), F3), kasten((0, 1.1, -.3), (.19, .1, .045), F3), kasten((0, 1.09, .14), (.09, .08, .05), GO)])
    bau('lz_maehne', [ei((0, 1.72 - .15 * k, .74 - .1 * k), (.085, .16, .15), WE, 8) for k in range(5)] + [ei((0, 1.66, .92), (.09, .1, .13), WE, 8)] + [ei((0, .8, -.06), (.385, .345, .34), WE, 14)] + [kugel((v * .385, .58, -.28 + .15 * k), .045, (236, 226, 226), 1, 6) for v in (-1, 1) for k in range(4)])
    bau('lz_schweif', [ei((0, -.1 - .16 * k, -.07 - .09 * k + .02 * k * k), (.12 - .012 * k, .17, .11), WE, 8) for k in range(4)])
    bau('lz_bein', [ast((0, 0, 0), (0, -.34, 0), .13, .1, F1, 8), scheibe(-.52, .15, .125, .11, F3, F3, 9)])
    # Knochengaul: Rippen, Schädel mit gutmütigen Augen, zerzauste lila Mähne, rote Turnierdecke mit goldenem Rand
    K1, K2, LI = (250, 240, 218), (222, 206, 184), (154, 112, 222)
    L = [ast((0, 1.22, -.72), (0, 1.26, .5), .1, .1, K1, 8)] + [ast((0, 1.3, .5), (0, 1.86, .84), .12, .1, K1, 8), ei((0, 2.0, 1.02), (.23, .23, .3), K1, 12), ei((0, 1.88, 1.34), (.17, .13, .24), K1, 10), ei((0, 1.76, 1.28), (.14, .06, .24), K2, 8)]
    for k in range(5):
        z = .42 - .27 * k
        L += [tuple(x[:36] for x in ast((math.cos(w) * .36, .94 + math.sin(w) * .32, z), (math.cos(w + .5236) * .36, .94 + math.sin(w + .5236) * .32, z), .055, .055, K2 if k % 2 else K1, 6)) for w in (q * .5236 for q in range(12))]
    L += [t for v in (-1, 1) for t in (ei((v * .16, 2.06, 1.18), (.075, .085, .06), DU, 8), kugel((v * .165, 2.07, 1.23), .035, (130, 230, 255), 1, 6), ei((v * .07, 1.92, 1.56), (.03, .04, .03), DU, 6), ast((v * .13, 2.18, .92), (v * .18, 2.42, .86), .06, .025, K2, 6))]
    L += [ei((0, 2.26 - .17 * k, .86 - .12 * k), (.07, .19, .16), LI if k % 2 else (186, 146, 244), 7) for k in range(6)] + [kasten((0, 1.38, -.08), (.24, .06, .3), RD), kasten((0, 1.5, -.36), (.23, .14, .05), RD), kasten((0, 1.65, -.36), (.23, .03, .06), GO)]
    for v in (-1, 1): L += [kasten((v * .42, .98, -.1), (.03, .36, .58), ROT), kasten((v * .43, .63, -.1), (.035, .045, .6), GO)] + [zacken((v * .462, 1.02, -.1), .001, .5, .001, GO)]
    bau('lz_gaul', L)
    bau('lz_gaulbein', [kugel((0, 0, 0), .11, K1, 1, 8), ast((0, 0, 0), (0, -.36, .02), .06, .05, K1, 7), kugel((0, -.38, .02), .085, K2, 1, 7), ast((0, -.38, .02), (0, -.74, 0), .05, .05, K1, 7), scheibe(-.88, .16, .13, .1, DU, DU, 9)])
    # Schranke, 4 m lang: Pfosten und zwei gestreifte Balken, darüber Wimpel. Hürde quer zur Bahn
    bau('lz_schranke', [kasten((-1.75 + .5 * k, h_, 0), (.25, .11, .06), (ROT if (k + (h_ > .5)) % 2 else WE)) for k in range(8) for h_ in (.38, .82)] + [t for x_ in (-2, 0) for t in (kasten((x_, .55, 0), (.09, .55, .09), (170, 112, 70)), kugel((x_, 1.17, 0), .13, GO, 1, 8))])
    bau('lz_huerde', [ast((0, .3, -1.7), (0, .3, 1.7), .085, .085, WE, 8), ast((0, .56, -1.7), (0, .56, 1.7), .085, .085, WE, 8)] + [ast((0, h_, z), (0, h_, z + .42), .095, .095, ROT, 8) for h_, o_ in ((.3, 0), (.56, .42)) for z in (-1.68 + o_, -.84 + o_, 0 + o_, .84 + o_)] + [t for v in (-1, 1) for t in (kasten((0, .4, v * 1.72), (.1, .4, .08), (170, 112, 70)), kugel((0, .88, v * 1.72), .13, GO, 1, 8))])
    # Möhre, liegt schräg und schaut nach +y; Polsterhammer mit dem Griff im Nullpunkt; Burgmauer, 6 m breit, Vorderseite nach +z
    MO, MD, KR = (255, 142, 40), (236, 108, 24), (96, 200, 84)
    bau('pj_moehre', [ast((0, -.5, 0), (0, .22, 0), .05, .2, MO, 12), ei((0, .24, 0), (.2, .1, .2), MO, 12)] + [ei((0, -.26 + .16 * k, 0), (.105 + .034 * k, .018, .105 + .034 * k), MD, 10) for k in range(3)] + [ast((0, .28, 0), (.2 * math.sin(k * 1.257), .74 + .08 * (k % 2), .2 * math.cos(k * 1.257)), .055, .03, KR, 7) for k in range(5)] + [ei((.2 * math.sin(k * 1.257), .74 + .08 * (k % 2), .2 * math.cos(k * 1.257)), (.09, .12, .09), (130, 224, 104), 8) for k in range(5)])
    bau('pj_hammer', [ast((0, -.3, 0), (0, 1.05, 0), .06, .055, (190, 128, 78), 8), kugel((0, -.33, 0), .09, GO, 1, 8), ast((0, 1.2, -.42), (0, 1.2, .42), .3, .3, WE, 14), ei((0, 1.2, -.44), (.3, .3, .14), (240, 110, 112), 12), ei((0, 1.2, .44), (.3, .3, .14), (240, 110, 112), 12)] + [ast((0, 1.2, z - .04), (0, 1.2, z + .04), .32, .32, GO, 14) for z in (-.2, .2)])
    G1, G2, G3 = (132, 136, 162), (116, 120, 148), (150, 154, 180); L = [kasten((0, 1.7, -.2), (3, 1.7, .16), (86, 88, 116))]
    for r_ in range(5):
        for k in range(5 + r_ % 2):
            a, b = max(-3, -3 + 1.2 * k - .6 * (r_ % 2)) + .03, min(3, -3 + 1.2 * (k + 1) - .6 * (r_ % 2)) - .03
            L.append(kasten(((a + b) / 2, .34 + .68 * r_, 0), ((b - a) / 2, .31, .12), (G1, G2, G3)[(k * 2 + r_) % 3]))
    L += [kasten((-2.25 + 1.5 * k, 3.72, 0), (.45, .34, .18), G3) for k in range(4)] + [kasten((0, 3.42, .02), (3, .07, .2), G2)]
    L += [kasten((0, 2.35, .17), (.62, .85, .03), (92, 84, 176)), kasten((0, 3.24, .2), (.74, .06, .05), GO), kasten((-.31, 1.38, .17), (.31, .18, .03), (92, 84, 176)), kasten((.31, 1.38, .17), (.31, .18, .03), (92, 84, 176)), ei((0, 2.5, .22), (.3, .27, .05), WE, 12), kasten((0, 2.2, .22), (.16, .1, .04), WE), ei((-.12, 2.5, .27), (.08, .09, .03), DU, 8), ei((.12, 2.5, .27), (.08, .09, .03), DU, 8)]
    bau('pj_mauer', L)
    # Tribüne, 6 m breit: drei Stufen, rotes Tuch, darüber ein gestreiftes Dach
    L = [kasten((0, .3 + .5 * k, -.9 * k), (3, .3, .45), ((196, 132, 86), (170, 112, 70), (150, 96, 64))[k]) for k in range(3)] + [kasten((0, .42, .47), (3, .18, .03), ROT), kasten((0, .22, .48), (3, .035, .04), GO), kasten((0, 1.9, -2.72), (3, 1.9, .06), (150, 58, 78))]
    L += [kasten((-2.7 + .6 * k, 3.75, -1.95), (.3, .06, .85), ROT if k % 2 else WE) for k in range(10)] + [kasten((-2.7 + .6 * k, 3.58, -1.1), (.3, .16, .04), ROT if k % 2 else WE) for k in range(10)] + [kasten((v * 2.9, 1.9, z), (.07, 1.9, .07), GD) for v in (-1, 1) for z in (-1.2, -2.7)]
    bau('lz_tribuene', L)
    # Zuschauer: Knochlinge mit Schal, und die Trompete für danach
    m = koerper('Skeleton_Minion', {'Skeleton_Minion_Head', 'Skeleton_Minion_Eyes', 'Skeleton_Minion_Jaw'}, np.zeros(3)); q = np.concatenate([np.array(x[0]) for x in m]); u = np.array((0, q[:, 1].min() - .5, 0))
    bau('lz_fan', [([np.array(p) - u for p in P], N, C) for P, N, C in m] + [ei((0, .26, 0), (.3, .34, .24), WE, 9), scheibe(.46, .12, .26, .24, (236, 226, 226), None, 10)] + [ast((v * .26, .36, 0), (v * .52, .78, .06), .07, .06, K1, 6) for v in (-1, 1)])
    bau('ri_trompete', [ast((0, 0, -.7), (0, 0, .55), .05, .05, GO, 8)] + [ei((0, 0, .62 + .07 * k), (.08 + .055 * k, .08 + .055 * k, .06), GO if k < 4 else GD, 12) for k in range(5)] + [ast((0, -.16, -.3), (0, -.16, .3), .04, .04, GD, 7), ast((0, 0, .3), (0, -.16, .3), .04, .04, GD, 7), ast((0, 0, -.3), (0, -.16, -.3), .04, .04, GD, 7)] + [ast((0, .02, -.12 + .13 * k), (0, .2, -.12 + .13 * k), .035, .045, ROT, 7) for k in range(3)] + [kasten((0, -.42, -.0), (.015, .22, .26), ROT), kasten((0, -.42, .0), (.02, .07, .08), GO), kugel((0, 0, -.74), .07, GD, 1, 7)])
    bau('lz_brust', [ei((0, 0, 0), (.44, .36, .3), S1, 12), kasten((0, .02, .29), (.045, .24, .03), GO), kasten((0, .08, .3), (.17, .045, .03), GO)]); bau('lz_schulter', [ei((0, 0, 0), (.25, .22, .26), S1, 11), kugel((0, .2, 0), .07, GO, 1, 7)])

def kueche():
    """4-4: Kessel, Zutaten, Regale und Mäuse der Burgküche, dazu Teller, Küchenmeister und das riesige Gedeck auf der Tafel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    r = np.random.default_rng(21); H1, H2, H3, GO, GD, ROT, WE, DU = (170, 112, 70), (206, 150, 96), (124, 80, 54), (255, 212, 98), (216, 158, 56), (222, 84, 84), (255, 250, 240), (52, 40, 66)
    E1, E2, E3, GR, GH, OR, OH = (78, 76, 104), (112, 110, 144), (58, 54, 80), (104, 178, 88), (150, 212, 112), (246, 146, 58), (255, 184, 98)
    def ring(y, R, d, f, n=22): return [tuple(x[:36] for x in ast((math.cos(w) * R, y, math.sin(w) * R), (math.cos(w + 6.2832 / n) * R, y, math.sin(w + 6.2832 / n) * R), d, d, f, 6)) for w in (q * 6.2832 / n for q in range(n))]  # ohne Kugeln an den Enden
    # Kessel: dicker Bauch, oben offen, goldener Rand, zwei Henkel, darunter Holzscheite. Die Suppe liegt einzeln darin, damit sie die Farbe wechseln kann
    prof = [(.35, .9), (.5, 1.35), (.85, 1.7), (1.25, 1.72), (1.6, 1.55)]
    L = [scheibe(a, b - a, ra, rb, E1 if q % 2 else (88, 86, 116), None, 26) for q, ((a, ra), (b, rb)) in enumerate(zip(prof, prof[1:]))]
    L += ring(1.64, 1.56, .12, GO) + ring(1.0, 1.73, .06, E2)
    for s_ in (-1, 1): L += [ast((s_ * 1.66, 1.35, -.32), (s_ * 2.0, 1.5, -.2), .07, .07, E2, 6), ast((s_ * 2.0, 1.5, -.2), (s_ * 2.0, 1.5, .2), .07, .07, E2, 6), ast((s_ * 2.0, 1.5, .2), (s_ * 1.66, 1.35, .32), .07, .07, E2, 6)]
    for q in range(3): w = q * 2.094 + .52; L.append(ast((math.cos(w) * 1.1, .55, math.sin(w) * 1.1), (math.cos(w) * 1.35, .02, math.sin(w) * 1.35), .16, .12, E3, 7))
    for q in range(6): w = q * 1.047; L.append(ast((math.cos(w) * .3, .16, math.sin(w) * .3), (math.cos(w) * 1.5, .1, math.sin(w) * 1.5), .12, .13, H3 if q % 2 else H1, 7))
    bau('ku_kessel', L)
    bau('ku_suppe', [scheibe(-.04, .04, 1.48, 1.48, WE, WE, 26)] + [ei((math.cos(w) * d, .0, math.sin(w) * d), (g, g * .4, g), WE, 8) for w, d, g in ((.4, .9, .16), (2.2, .6, .12), (3.6, 1.05, .18), (5.2, .75, .13), (1.4, 1.15, .1))])
    bau('ku_loeffel', [ast((0, -.2, 0), (.5, 2.3, 0), .09, .11, H2, 7), ei((-.03, -.3, 0), (.3, .42, .13), H2, 9), kugel((.5, 2.34, 0), .16, H1, 1, 8)])
    # Sechs Zutaten, etwa kniehoch, Nullpunkt am Boden in der Mitte
    bau('ku_z0', [ast((0, .16, .42), (0, .3, -.34), .05, .25, OR, 10), kugel((0, .3, -.36), .25, OR, 1, 10)] + [ast((0, .34, -.5), (x, .62 + abs(x) * .3, -.86), .06, .03, GR if x else GH, 6) for x in (-.24, 0, .24)] + [kasten((s_ * .08, .4 - q * .06, -.12 + q * .2), (.08, .015, .015), (222, 116, 40)) for q in range(3) for s_ in (-1, 1)])
    bau('ku_z1', [scheibe(0, .42, .17, .14, (250, 234, 206), None, 10), ei((0, .5, 0), (.46, .32, .46), ROT, 12)] + [ei((math.cos(w) * d, .5 + .3 * math.sqrt(max(0, 1 - (d / .46) ** 2)), math.sin(w) * d), (g, g * .5, g), WE, 7) for w, d, g in ((.3, .24, .1), (2.3, .28, .09), (4.2, .26, .1), (5.3, .08, .07))])
    P, N, C = [], [], []; K1, K2, K3 = (255, 214, 96), (255, 230, 140), (236, 176, 62); a, b, c = (np.array(q, float) for q in ((-.52, 0, .34), (.52, 0, .34), (0, 0, -.52))); h = np.array((0, .5, 0))
    for e, f in (((a + h, b + h, c + h), K2), ((a, b, b + h), K1), ((a, b + h, a + h), K1), ((b, c, c + h), K3), ((b, c + h, b + h), K3), ((c, a, a + h), K1), ((c, a + h, c + h), K1)):
        nn = np.cross(e[1] - e[0], e[2] - e[0]); nn = nn / np.linalg.norm(nn)
        for q in e: P.append(q); N.append(nn); C.append(f + (255,))
    bau('ku_z2', [(P, N, C)] + [ei(m, g, K3, 8) for m, g in (((-.2, .28, .34), (.1, .1, .03)), ((.16, .16, .34), (.08, .08, .03)), ((.24, .36, .34), (.06, .06, .03)), ((0, .5, .08), (.11, .02, .11)), ((-.14, .5, .24), (.07, .02, .07)))])
    F1, F2 = (106, 168, 226), (176, 216, 248)
    bau('ku_z3', [ei((0, .26, 0), (.55, .25, .2), F1, 12), ei((.04, .2, .03), (.44, .17, .19), F2, 10), ast((-.48, .26, 0), (-.74, .46, 0), .06, .1, F1, 6), ast((-.48, .26, 0), (-.74, .08, 0), .06, .1, F1, 6), ast((-.05, .46, 0), (-.2, .62, 0), .1, .03, F1, 6), kugel((.34, .33, .16), .075, WE, 1, 7), kugel((.36, .33, .21), .04, DU, 1, 6), ei((.55, .22, 0), (.05, .06, .08), (240, 150, 150), 6)])
    bau('ku_z4', [ei((0, .32, 0), (.4, .34, .4), (232, 178, 214), 12), ast((0, .56, 0), (.04, .84, 0), .15, .04, (244, 214, 232), 8)] + [ast((math.cos(w) * .3, .1, math.sin(w) * .3), (math.cos(w) * .22, .58, math.sin(w) * .22), .035, .03, (204, 134, 186), 5) for w in (q * .785 for q in range(8))] + [ast((.04, .8, 0), (.04 + x, 1.0, .02), .04, .02, GR, 5) for x in (-.12, .12)])
    bau('ku_z5', [ei((math.cos(w) * .3, .44, math.sin(w) * .3), (.42, .43, .42), OR if q % 2 else OH, 10) for q, w in enumerate(k * .785 for k in range(8))] + [ast((0, .78, 0), (.1, 1.12, .05), .11, .07, (110, 150, 74), 7), ei((.3, .9, .16), (.24, .04, .16), GR, 8)])
    # Regal auf Rollen, darauf liegt groß die Zutat. Das Schild vorn und das Tuch sind weiß und bekommen die Farbe erst im Spiel
    L = [kasten((0, .62, 0), (.98, .07, .62), H2), kasten((0, .3, 0), (.9, .05, .55), H1), kasten((0, .82, .58), (.98, .16, .05), H1), kasten((0, .82, -.58), (.98, .16, .05), H1)] + [kasten((s_ * .94, .82, 0), (.05, .16, .6), H3) for s_ in (-1, 1)]
    for x in (-.86, .86):
        for z in (-.52, .52): L += [kasten((x, .4, z), (.07, .3, .07), H3), scheibe(-.05, .1, .15, .15, E1, GO, 10, 0, (x, .15, z))]
    bau('ku_regal', L); bau('ku_tuch', [kasten((-.84 + q * .42, .52, .66), (.2, .16 + .03 * (q % 2), .02), WE if q % 2 else (222, 218, 226)) for q in range(5)])
    # Küchenmaus: grau, runde Ohren, langer Schwanz, kleine Kochmütze. Schaut nach +z
    M1, M2 = (166, 158, 184), (244, 186, 196)
    bau('ku_maus', [ei((0, .3, -.06), (.27, .26, .36), M1, 11), ei((0, .42, .28), (.21, .19, .24), M1, 10), kugel((0, .4, .52), .055, (232, 120, 136), 1, 7), ast((0, .2, -.36), (.22, .14, -.72), .045, .03, M2, 5), ast((.22, .14, -.72), (.1, .3, -.98), .03, .02, M2, 5), scheibe(.58, .14, .11, .12, WE, None, 10, 1, (0, 0, .2)), ei((0, .78, .2), (.2, .11, .2), WE, 9)] + [ei((s_ * .19, .6, .16), (.13, .14, .05), M1, 8) for s_ in (-1, 1)] + [ei((s_ * .19, .6, .2), (.08, .09, .03), M2, 7) for s_ in (-1, 1)] + [ei((s_ * .14, .06, .1), (.07, .06, .11), M2, 6) for s_ in (-1, 1)] + augen(.09, .47, .45, .055))
    # Teller: Nullpunkt unten in der Mitte. Riesenteller mit Goldrand, heiße Kartoffel, die große Torte
    def teller(R, f, rand, h=.1): return [scheibe(0, h * .5, R * .55, R * .62, f, None, 24), scheibe(h * .5, h, R * .62, R, f, rand, 24), scheibe(h * 1.42, .014, R * .84, R * .82, f, f, 24)]
    bau('te_teller', teller(.62, (250, 246, 255), (118, 160, 232)))
    bau('te_riese', teller(1.5, (255, 252, 244), GO, .2) + [scheibe(.3, .012, .5, .48, GO, GO, 20)])
    bau('te_kartoffel', [ei((0, .38, 0), (.56, .38, .42), (214, 160, 96), 11), ei((.1, .46, .08), (.42, .3, .32), (232, 184, 116), 9)] + [ei(m, (.05, .03, .05), (160, 108, 64), 6) for m in ((.3, .68, .1), (-.2, .7, .12), (.0, .64, .32), (-.42, .5, .2), (.42, .5, .24))])
    T1, T2, SA = (246, 206, 150), (255, 238, 240), (250, 150, 178)
    bau('te_torte', teller(1.9, (255, 252, 244), GO, .16) + [scheibe(.2, .55, 1.4, 1.4, T1, T2, 26), scheibe(.42, .12, 1.43, 1.43, SA, SA, 26), scheibe(.75, .5, 1.0, 1.0, T1, T2, 24), scheibe(.94, .1, 1.03, 1.03, SA, SA, 24), scheibe(1.25, .42, .6, .6, T1, T2, 20)] + [ei((math.cos(w) * R, y, math.sin(w) * R), (.16, .17, .16), ROT if q % 2 else WE, 7) for y, R, n in ((.8, 1.2, 12), (1.3, .8, 8), (1.72, .4, 5)) for q, w in enumerate(k * 6.2832 / n for k in range(n))] + [ast((0, 1.66, 0), (0, 2.1, 0), .06, .06, F2, 6), ei((0, 2.24, 0), (.08, .15, .08), GO, 7)])
    # Küchenmeister, riesengroß hinter dem Tisch. Nullpunkt an der Tischkante, Blick nach +z. Arm und Mütze einzeln
    HA, WS, BL, BD = (250, 200, 164), (252, 250, 255), (120, 74, 56), (96, 58, 46)
    L = [ei((0, 1.2, -1.6), (4.4, 4.6, 3.0), WS, 18), ei((0, 1.0, .1), (3.1, 3.7, 1.55), (238, 234, 248), 16), ei((0, 5.9, -1.5), (2.3, .7, 1.7), ROT, 14), ei((0, 5.5, .15), (.55, .45, .4), ROT, 9)]
    L += [ei((s_ * .9, 2.9 - q * 1.3, 1.62 - q * .12 - .2 * (q == 0)), (.2, .2, .12), GO, 8) for q in range(3) for s_ in (-1, 1)]
    bau('te_koch', L)
    def kopf(art):
        return [ei((0, 0, 0), (2.25, 2.1, 1.95), HA, 18), ei((0, -.25, 1.85), (.55, .5, .5), (244, 160, 136), 11)] + [ei((s_ * 1.45, -.45, 1.2), (.55, .42, .3), (248, 168, 146), 9) for s_ in (-1, 1)] + [ei((s_ * 2.2, .05, -.1), (.35, .55, .4), HA, 9) for s_ in (-1, 1)] + [ast((s_ * .2, -.72, 1.85), (s_ * 1.0, -.86, 1.65), .3, .24, BL, 9) for s_ in (-1, 1)] + [ast((s_ * 1.0, -.86, 1.65), (s_ * 1.62, -.42, 1.35), .24, .07, BL, 8) for s_ in (-1, 1)] + [ast((s_ * .5, .98 if art == 'böse' else 1.42, 1.6 if art == 'böse' else 1.45), (s_ * 1.2, 1.25 if art == 'böse' else 1.12, 1.35), .14, .12, BD, 7) for s_ in (-1, 1)] + augen(.78, .42, 1.58, .38, art if art == 'froh' else '') + ([ei((0, -1.22, 1.5), (.6, .32, .3), (150, 62, 74), 9)] if art == 'froh' else [])
    bau('te_kopf', kopf('böse')); bau('te_kopf_froh', kopf('froh'))
    bau('te_muetze', [scheibe(0, 1.1, 1.75, 1.8, WS, None, 20), ei((0, 1.9, 0), (2.2, 1.05, 2.1), WS, 14)] + [ei((math.cos(w) * 1.35, 2.0, math.sin(w) * 1.3), (.95, .85, .95), WS if q % 2 else (236, 232, 246), 10) for q, w in enumerate(k * 1.047 for k in range(6))])
    # Arm: hängt aus der Schulter nach -y, der Teller liegt auf der Hand
    bau('te_arm', [ast((0, 0, 0), (0, -2.6, 0), 1.0, .72, WS, 12), scheibe(-2.95, .5, .82, .86, (232, 228, 244), None, 14), ei((0, -3.5, 0), (.8, .72, .62), HA, 11)] + [ast((x, -3.8, .1), (x * 1.25, -4.4, .28), .22, .19, HA, 6) for x in (-.48, -.16, .16, .48)] + [ast((.6, -3.3, .1), (1.05, -3.7, .4), .22, .18, HA, 6)])
    # Gedeck auf der Tafel, alles riesig
    S1, S2 = (196, 202, 226), (232, 236, 250)
    bau('ta_gabel', [ast((-4, .2, 0), (1.4, .16, 0), .3, .2, S1, 8), ei((2.0, .18, 0), (.8, .14, .75), S2, 11)] + [ast((2.6, .18, z), (4.4, .24, z * 1.05), .13, .08, S2, 6) for z in (-.6, -.2, .2, .6)])
    bau('ta_messer', [ast((-4, .24, 0), (-.6, .24, 0), .34, .34, H1, 9), kasten((-.5, .24, 0), (.14, .34, .4), GO), ei((2.0, .2, .1), (2.6, .1, .5), S2, 12)])
    bau('ta_loeffel', [ast((-3.6, .22, 0), (1.5, .2, 0), .26, .2, S1, 8), ei((2.6, .2, 0), (1.35, .2, .95), S2, 13), ei((2.6, .32, 0), (1.05, .12, .7), S1, 12)])
    bau('ta_becher', [scheibe(0, .3, 1.35, 1.45, H3, None, 18), scheibe(.3, 2.6, 1.45, 1.5, H2, None, 18), scheibe(2.88, .06, 1.34, 1.34, (255, 250, 236), (255, 250, 236), 18)] + ring(.7, 1.5, .12, GO, 18) + ring(2.4, 1.53, .12, GO, 18) + ring(2.92, 1.46, .13, H1, 18) + [ei((math.cos(w) * .8, 3.0, math.sin(w) * .8), (.6, .32, .6), WE, 9) for w in (.4, 1.9, 3.3, 4.8)] + [ast((1.5, 2.3, 0), (2.4, 2.0, 0), .2, .2, H1, 8), ast((2.4, 2.0, 0), (2.4, 1.1, 0), .2, .2, H1, 8), ast((2.4, 1.1, 0), (1.5, .8, 0), .2, .2, H1, 8)])
    bau('ta_kerze', [scheibe(0, .25, 1.5, 1.6, GD, GO, 20), scheibe(.25, .5, .75, .7, GO, GD, 16), scheibe(.5, 3.2, .62, .55, (255, 244, 220), (255, 250, 236), 16), ast((0, 3.7, 0), (.04, 3.95, 0), .06, .05, DU, 5)] + [ei((math.cos(w) * .58, y, math.sin(w) * .58), (.16, .34, .16), (255, 250, 236), 7) for w, y in ((.5, 3.2), (2.2, 2.7), (4.0, 3.3), (5.3, 2.4))])
    bau('ta_brot', [ei((0, .9, 0), (2.5, 1.15, 1.35), (214, 144, 78), 16), ei((0, 1.02, .05), (2.3, 1.1, 1.2), (236, 176, 104), 14)] + [ast((x - .25, 1.98, -.6), (x + .25, 2.06, .7), .14, .14, (255, 222, 164), 6) for x in (-1.2, -.4, .4, 1.2)])
    bau('ta_teller', teller(3.4, (250, 246, 255), (118, 160, 232), .3) + [ei((-.8, .75, .3), (.9, .55, .7), GR, 10), ei((.5, .7, -.7), (.8, .5, .8), OR, 10), ei((.9, .65, .8), (.6, .4, .6), GH, 9)])
    bau('ta_salz', [scheibe(0, 2.0, .85, .62, (206, 230, 250), None, 12), scheibe(2.0, .5, .66, .5, S1, S2, 12)] + [kugel((math.cos(w) * .24, 2.5, math.sin(w) * .24), .06, DU, 1, 5) for w in (0, 2.1, 4.2)])
    bau('ta_wuerfel', [kasten((0, .55, 0), (.55, .55, .55), WE), kasten((.9, .4, .9), (.4, .4, .4), (244, 240, 250), .5)])
    # Fransen am Tischtuch und die Holzkante darunter, 4 m lang, hängt nach unten
    bau('ta_kante', [kasten((0, -.75, -.12), (2.0, .7, .1), (58, 110, 122)), kasten((0, -.13, -.12), (2.0, .1, .16), (250, 236, 206)), kasten((0, -1.5, -.12), (2.0, .09, .12), (250, 236, 206)), kasten((0, -2.2, -.6), (2.0, .8, .3), H3)] + [ast((x, -1.6, -.1), (x, -1.95, -.06), .06, .1, GO, 5) for x in np.linspace(-1.75, 1.75, 8)])

def strand():
    """Welt 5: Krabbe, Buddler, Floß, Planken, Palmen, Muscheln, dazu Fiete, seine Möwe und die Flaschenpost"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    r = np.random.default_rng(51); H1, H2, H3, WE, GO, GD, DU = (178, 126, 84), (214, 166, 112), (128, 88, 62), (255, 250, 238), (255, 212, 98), (216, 158, 56), (52, 40, 66)
    SA, SD, SH = (238, 208, 148), (214, 176, 118), (252, 232, 186)
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    # Schnappkrabbe: breiter Panzer mit Muscheln darauf, Stielaugen, sechs Beinchen. Die Scheren sitzen einzeln daran, Gelenk im Nullpunkt, Schere nach +z
    K1, K2, K3 = (240, 104, 84), (255, 150, 112), (196, 66, 70)
    L = [ei((0, .42, 0), (.66, .34, .48), K1, 16), ei((0, .3, .03), (.58, .24, .44), (255, 214, 176), 14)] + [ei((x, .68, z), (.1, .05, .1), K2, 7) for x, z in ((-.32, .06), (.3, -.08), (.02, -.22), (0, .16))]
    L += [t for v in (-1, 1) for k in range(3) for t in (ast((v * .5, .3, .2 - .24 * k), (v * .86, .4, .26 - .3 * k), .075, .06, K3, 6), ast((v * .86, .4, .26 - .3 * k), (v * .98, .02, .3 - .36 * k), .06, .035, K3, 6))]
    L += [t for v in (-1, 1) for t in (ast((v * .2, .66, .28), (v * .23, .92, .36), .05, .045, K1, 6),)] + [([np.array(p) for p in P], N, C) for P, N, C in augen(.23, 1.0, .38, .15)] + mund(.42, .47, .15)
    bau('krabbe', L)
    bau('krabbe_schere', [ast((0, 0, 0), (.1, .06, .3), .09, .08, K3, 7), ei((.1, .08, .56), (.21, .15, .28), K1, 10), ei((.0, .1, .9), (.09, .1, .27), K2, 8), ei((.22, .1, .88), (.075, .09, .22), K2, 8)] + [kugel((x, .1, z), .035, WE, 1, 5) for x, z in ((.075, .8), (.15, .8), (.08, .92), (.155, .92))])
    # Buddler: runder Maulwurf im Sand, Taucherbrille, rosa Nase, riesige Schaufelpfoten
    M1, M2 = (112, 96, 150), (142, 124, 182)
    L = [ei((0, .52, 0), (.46, .54, .42), M1, 14), ei((0, .42, .16), (.33, .38, .3), (214, 196, 226), 12), ei((0, .64, .46), (.17, .12, .14), (226, 204, 226), 9), kugel((0, .68, .6), .085, (255, 128, 148), 1, 8)]
    L += [t for v in (-1, 1) for t in (ei((v * .46, .4, .22), (.17, .1, .22), (250, 170, 168), 9), *[ast((v * .46 + (k - 1) * .09, .4, .38), (v * .46 + (k - 1) * .11, .37, .52), .035, .015, WE, 5) for k in range(3)], ei((v * .22, .06, .16), (.16, .08, .22), (250, 170, 168), 8))]
    L += [t for v in (-1, 1) for t in (scheibe(.0, .07, .17, .165, GO, (150, 224, 250), 14, 1, (0, 0, 0)),)][:0]
    for v in (-1, 1): L += an(rx([scheibe(0, .08, .175, .165, GO, (196, 240, 255), 14)], math.pi / 2 - .12), np.array((v * .18, .86, .33))) + [kugel((v * .18, .86, .405), .055, DU, 1, 7)]
    L += [ast((-.03, .87, .37), (.03, .87, .37), .03, .03, GO, 5)] + [ast((v * .33, .88, .3), (v * .44, .84, -.02), .035, .035, DU, 5) for v in (-1, 1)] + [ei((0, 1.05, -.02), (.12, .08, .12), M2, 7)]
    bau('buddler', L)
    # Sandhügel: zieht hinter dem Buddler her, dazu das Loch, aus dem er auftaucht
    bau('sandhuegel', [ei((0, .04, 0), (.62, .3, .56), SA, 12), ei((.24, .1, .2), (.26, .2, .24), SH, 8), ei((-.26, .1, .1), (.28, .2, .26), SD, 8), ei((.03, .16, -.24), (.28, .18, .26), SA, 8)])
    bau('sandloch', [scheibe(.015, .02, .5, .48, (150, 112, 76), (128, 92, 66), 16)] + [ei((math.cos(w) * .6, .05, math.sin(w) * .55), (.2 + .06 * r.random(), .15 + .05 * r.random(), .2), (SA, SD, SH)[q % 3], 7) for q in range(10) for w in (q * .6283 + .1 * r.random(),)])
    # Palmen: geschwungener Stamm, sechs Wedel, Kokosnüsse. Dünengras, Muscheln, Seestern, Steine, Treibholz, Sonnenschirm
    G1, G2, G3 = (96, 182, 96), (138, 212, 106), (70, 150, 88)
    def wedel(o, w, l, f, haengt):
        L = []; q = np.array((math.sin(w), 0, math.cos(w))); quer = np.array((q[2], 0, -q[0])); punkte = [np.array(o) + q * l * t + np.array((0, .34 * math.sin(t * 2.2) * l * .5 - haengt * t * t, 0)) for t in (0, .25, .5, .75, 1)]
        for k in range(4):
            a, b = punkte[k], punkte[k + 1]; ba, bb = (.05, .3, .34, .22)[k], (.3, .34, .22, .02)[k]
            for v in (-1, 1):
                e = [a, a + quer * v * ba - (0, ba * .35, 0), b + quer * v * bb - (0, bb * .35, 0), b]; n = np.array((quer[0] * v * .35, .94, quer[2] * v * .35))
                for hoch in (1, -1):
                    idx = (0, 1, 2, 0, 2, 3) if (v > 0) == (hoch > 0) else (0, 2, 1, 0, 3, 2); L.append(([e[i] for i in idx], [n * hoch] * 6, [tuple(f) + (255,)] * 6))
        return L
    for name, kr, h, gr in (('palme', 1.0, 3.5, 1.0), ('palme2', -.7, 2.6, .85)):
        z = [np.array((kr * (k / 5) ** 2, h * k / 5, 0)) for k in range(6)]; L = [ast(z[k], z[k + 1], .24 - .025 * k, .225 - .025 * k, H1 if k % 2 else (196, 146, 98), 8) for k in range(5)]
        for k in range(7): L += wedel(z[5] + (0, .02, 0), k * .8976 + .2, (1.75 + .2 * (k % 2)) * gr, (G1, G2, G3)[k % 3], 1.0 * gr)
        bau(name, L + [kugel(z[5] + (math.cos(w) * .2, -.13, math.sin(w) * .2), .15, (132, 90, 62), 1, 7) for w in (.4, 2.4, 4.6)])
    halme = []
    for k in range(11):
        w = k * .571 + .2 * r.random(); a = r.uniform(.03, .22); h = r.uniform(.45, .85); o = np.array((math.cos(w) * a, 0, math.sin(w) * a)); q = o * (1 + 2.2 * h) + (0, h, 0); b = np.array((math.sin(w), 0, -math.cos(w))) * .055; n = np.array((math.cos(w) * .5, .8, math.sin(w) * .5)); halme.append(([o - b, o + b, q, o - b, q, o + b], [n] * 6, [(G2, (196, 214, 120), G1)[k % 3] + (255,)] * 6))
    bau('duenengras', [ei((0, .02, 0), (.42, .14, .4), SH, 8)] + halme)
    bau('strandstein', [ei((0, .2, 0), (.62, .42, .5), (176, 166, 176), 9), ei((.42, .12, .2), (.34, .26, .3), (150, 142, 158), 8), ei((-.1, .5, .02), (.34, .14, .28), (112, 176, 122), 8)])
    bau('treibholz', [ast((-.85, .12, .1), (.75, .16, -.12), .13, .1, (190, 168, 142), 7), ast((.2, .16, -.03), (.62, .46, .24), .07, .035, (206, 186, 160), 6), ast((-.35, .15, .04), (-.6, .4, -.26), .06, .03, (206, 186, 160), 6)])
    bau('seestern', [ei((0, .05, 0), (.13, .07, .13), (255, 156, 92), 8)] + [ast((0, .05, 0), (math.sin(k * 1.2566) * .33, .03, math.cos(k * 1.2566) * .33), .09, .04, (255, 140, 84), 6) for k in range(5)] + [kugel((math.sin(k * 1.2566) * .17, .11, math.cos(k * 1.2566) * .17), .025, (255, 220, 160), 1, 5) for k in range(5)])
    def muschel(f, g, m=(0, 0, 0)): return [ei((m[0] + math.sin((k - 2) * .36) * .13 * g, m[1] + .07 * g, m[2] + math.cos((k - 2) * .36) * .13 * g), (.06 * g, .07 * g, .17 * g), f if k % 2 else tuple(min(255, q + 22) for q in f), 7) for k in range(5)] + [ei((m[0], m[1] + .05 * g, m[2] - .05 * g), (.08 * g, .05 * g, .06 * g), f, 6)]
    bau('muscheln', muschel((255, 196, 186), 1) + muschel((250, 226, 178), .75, (.36, 0, .16)) + muschel((214, 196, 240), .6, (-.26, 0, .24)))
    bau('glueh_muschel', an(rx(muschel((255, 142, 190), 2.6), -.7), np.array((0, .16, 0))) + [kugel((0, .34, .2), .13, (255, 252, 226), 1, 9)])
    bau('sonnenschirm', [ast((0, 0, 0), (.16, 2.1, 0), .045, .045, WE, 6)] + [([np.array((.16, 2.35, 0)), np.array((.16 + math.cos(a) * 1.35, 1.78, math.sin(a) * 1.35)), np.array((.16 + math.cos(b) * 1.35, 1.78, math.sin(b) * 1.35))][::o_], [np.array((math.cos(a) * .4, .9 * o_, math.sin(a) * .4))] * 3, [((236, 92, 92) if k % 2 else WE) + (255,)] * 3) for k in range(10) for a, b in ((k * .6283, (k + 1) * .6283),) for o_ in (1, -1)] + [kugel((.16, 2.38, 0), .08, GO, 1, 7)])
    # Steg: 2 m lang (x), 1 m breit (z), wird aneinandergesetzt. Oben bei y .06, die Pfähle stehen im Wasser. Pfosten mit Tau an den Rändern
    bau('steg', [kasten((-.75 + .5 * k, .0, 0), (.235, .06, .5), H2 if k % 2 else (202, 152, 100)) for k in range(4)] + [kasten((-.75 + .5 * k, .065, v * .32), (.03, .008, .03), H3) for k in range(4) for v in (-1, 1)])
    bau('steg_pfosten', [ast((0, -.7, 0), (0, .62, 0), .13, .115, H3, 8), scheibe(.62, .07, .14, .12, H2, WE, 8), scheibe(.36, .1, .15, .15, (236, 214, 170), None, 8)])
    bau('steg_tau', [ast((-1 + .5 * k, .42 - .16 * (1 - (abs(k - 2) / 2) ** 2), 0), (-.5 + .5 * k, .42 - .16 * (1 - (abs(k - 1) / 2) ** 2), 0), .04, .04, (236, 214, 170), 5) for k in range(4)])
    # Planke, Maße 1 × 1 (wird gestreckt), Oberseite bei y 0
    bau('planke', [kasten((-.375 + .25 * k, -.09, 0), (.118, .09, .5 - .02 * (k % 2)), (H2, (222, 176, 122), (202, 152, 100), H2)[k]) for k in range(4)] + [kasten((0, .012, v * .33), (.49, .014, .035), H3) for v in (-1, 1)])
    bau('treibfass', [([np.array((p[1], p[2], p[0])) for p in P], [np.array((n[1], n[2], n[0])) for n in N], C) for P, N, C in [scheibe(-.5, .5, .82, 1.0, H1, H2, 16, 0), scheibe(0, .5, 1.0, .82, H1, H2, 16, 0)] + [scheibe(a, .06, 1.03 - abs(a + .03) * .36, 1.03 - abs(a + .03) * .36, GD, None, 16, 0) for a in (-.36, .3)] + [kasten((0, math.cos(q * .7854) * .985, math.sin(q * .7854) * .985), (.3, .05, .05), WE if q % 2 else (236, 92, 92)) for q in range(8)]])
    # Floß, 7 × 4,8 m, Deck bei y .12: Stämme quer, Taue, Fähnchen am Mast, Kiste. Nullpunkt in der Mitte auf dem Wasser
    L = [([np.array((p[0], p[1], p[2])) for p in P], N, C) for k in range(12) for P, N, C in [ast((-3.2 + .582 * k, -.12, -2.22 - .12 * (k % 2)), (-3.2 + .582 * k, -.12, 2.22 + .12 * (k % 2)), .3, .3, (H1, H2, (196, 146, 98))[k % 3], 9)]]
    L += [kasten((0, .1, v * 1.75), (3.45, .06, .14), H3) for v in (-1, 1)] + [kasten((0, .13, v * 1.75), (.08, .06, .17), SH) for v in ()] + [ei((-3.2 + .582 * k, .13, v * 1.75), (.13, .07, .19), (240, 220, 176), 6) for k in range(12) for v in (-1, 1)]
    bau('floss', L)
    bau('floss_mast', [ast((0, 0, 0), (0, 2.5, 0), .1, .075, H3, 8), scheibe(0, .16, .26, .22, H1, H2, 10), kugel((0, 2.6, 0), .12, GO, 1, 8), ast((0, 1.72, 0), (.5, 1.72, 0), .035, .035, H3, 5), kugel((.5, 1.55, 0), .13, (255, 236, 150), 1.2, 8), scheibe(1.66, .06, .13, .05, DU, None, 8, 1, (.5, 0, 0))])
    bau('floss_wimpel', [([np.array(p) for p in ((0, .25, 0), (0, -.25, 0), (.95, 0, 0))][::o_], [np.array((0, 0, o_ * -1.))] * 3, [(236, 92, 92, 255)] * 3) for o_ in (1, -1)])
    # Im Meer: Fels mit Tang und Schaum, Glockenboje, Schaumwalze der Flutwelle (2 m breit, rollt nach +z)
    ST = ((150, 146, 172), (126, 120, 150), (176, 172, 194))
    bau('seefels', [ei((0, .3, 0), (.82, .95, .72), ST[0], 9), ei((.5, .1, .3), (.52, .55, .46), ST[1], 8), ei((-.5, .1, -.1), (.5, .62, .5), ST[2], 8), ei((-.05, 1.05, .0), (.4, .3, .34), ST[2], 7), ei((.15, .5, .62), (.3, .3, .12), (96, 168, 112), 7)] + [ei((math.cos(w) * 1.02, .03, math.sin(w) * .92), (.26, .08, .22), WE, 7) for w in (q * .5712 for q in range(11))])
    bau('boje', [ei((0, .06, 0), (.5, .28, .5), (236, 92, 92), 12), scheibe(.12, .1, .5, .48, WE, None, 14)] + [ast((v * .34, .28, 0), (v * .12, 1.0, 0), .04, .04, H3, 5) for v in (-1, 1)] + [ast((0, .28, v * .34), (0, 1.0, v * .12), .04, .04, H3, 5) for v in (-1, 1)] + [kugel((0, 1.06, 0), .09, GD, 1, 7)])
    bau('bojenglocke', [scheibe(-.34, .1, .24, .19, GD, GD, 12), scheibe(-.24, .16, .19, .14, GO, None, 12), ei((0, -.08, 0), (.14, .1, .14), GO, 10), kugel((0, -.36, 0), .06, DU, 1, 6)])
    SCH = ((255, 255, 255), (228, 246, 252), (150, 220, 232))
    bau('schaumwalze', [ei((-.85 + .34 * k, .16 + .05 * (k % 2), .02 * (k % 3)), (.3, .22 + .04 * (k % 3), .26), SCH[k % 2], 7) for k in range(6)] + [ei((-.7 + .7 * k, .1, -.3), (.46, .2, .34), SCH[2], 7) for k in range(3)])
    # Fiete: gelber Regenmantel, Südwester, weißer Bart, Pfeife ohne Rauch. Seine Möwe trägt einen Schal
    HA, GE = (250, 208, 176), (252, 200, 74)
    bau('fiete', [scheibe(.0, .5, .5, .44, GE, None, 14), scheibe(.5, .62, .44, .32, GE, None, 14), kasten((0, .6, .4), (.03, .4, .04), GD)] + [kugel((0, .8 - .24 * k, .45 - .0 * k), .045, WE, 1, 6) for k in range(3)] + [ei((0, 1.36, 0), (.33, .33, .31), HA, 12), ei((0, 1.2, .16), (.3, .26, .22), WE, 11), ei((0, 1.0, .24), (.2, .2, .13), WE, 9), kugel((0, 1.37, .32), .085, (244, 164, 140), 1, 7), scheibe(1.5, .05, .55, .5, GE, None, 16), ei((0, 1.58, -.04), (.36, .27, .35), GE, 12), ei((0, 1.46, -.34), (.3, .1, .26), GE, 8), ast((.1, 1.23, .36), (.24, 1.2, .56), .025, .025, H3, 5), scheibe(1.18, .12, .055, .065, H3, DU, 7, 1, (.26, 0, .6))] + augen(.13, 1.46, .28, .05) + [t for v in (-1, 1) for t in (ast((v * .36, 1.02, 0), (v * .5, .62, .14), .13, .11, GE, 8), kugel((v * .51, .55, .16), .1, HA, 1, 7), ei((v * .2, .05, .1), (.17, .09, .25), (70, 92, 140), 8))])
    bau('moewe', [ei((0, .42, -.05), (.25, .24, .36), WE, 12), ei((0, .47, -.12), (.27, .2, .32), (186, 196, 214), 10), kugel((0, .78, .16), .2, WE, 1, 10), ast((0, .75, .33), (0, .7, .54), .06, .025, (255, 176, 60), 6), ei((0, .5, -.45), (.1, .05, .2), DU, 7), scheibe(.56, .1, .19, .17, (236, 92, 92), None, 10, 1, (0, 0, .1)), ei((.1, .46, .28), (.06, .14, .04), (236, 92, 92), 6)] + augen(.09, .84, .3, .05) + [t for v in (-1, 1) for t in (ast((v * .09, .2, 0), (v * .09, .03, .02), .025, .025, (255, 176, 60), 5), ei((v * .09, .02, .07), (.07, .02, .1), (255, 176, 60), 6))])
    GR = (124, 206, 170)
    bau('flaschenpost', an(rx([scheibe(-.42, .56, .19, .19, GR, None, 12), scheibe(.14, .14, .19, .075, GR, None, 12), scheibe(.28, .2, .075, .075, GR, None, 9), scheibe(.44, .12, .07, .08, H2, H1, 8), scheibe(-.28, .3, .196, .196, (255, 244, 214), None, 12), scheibe(-.16, .06, .2, .2, (236, 92, 92), None, 12)], 1.25), np.array((0, .2, 0))))

def kanonen():
    """5-4: Schiff mit Steuerrad, Kanonen und Kugelkiste, Felsenturm, Fass und Festung aus Staub, dazu die drei Kanonengolems"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    def ry(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c + p[2] * s_, p[1], -p[0] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def ring(m, R, d, f, n=16, achse='z'):
        o = (lambda w: (math.cos(w) * R, 0, math.sin(w) * R)) if achse == 'y' else (lambda w: (math.cos(w) * R, math.sin(w) * R, 0))
        return an([tuple(x[:36] for x in ast(o(w), o(w + 6.2832 / n), d, d, f, 6)) for w in (q * 6.2832 / n for q in range(n))], np.array(m, float))
    def flach(P, f, n=(0, 1., 0)):  # Fläche, von beiden Seiten zu sehen
        return [([np.array(P[i], float) for i in z], [np.array(n)] * len(z), [f + (255,)] * len(z)) for k in range(1, len(P) - 1) for z in ((0, k, k + 1), (0, k + 1, k))]
    H1, H2, H3, H4 = (178, 126, 84), (214, 166, 112), (128, 88, 62), (232, 192, 140)
    ST, S2, S3, EI, E2, E3 = (150, 146, 172), (176, 172, 194), (120, 114, 146), (74, 72, 98), (112, 112, 142), (46, 42, 62)
    GO, GD, ROT, RD, WE, DU = (255, 206, 92), (226, 168, 62), (232, 92, 88), (190, 62, 72), (255, 250, 238), (52, 40, 66)
    # Der Rumpf: Bug bei +x. An Deck ist y 0, das Wasser liegt darunter
    HECK, BUG, HB = -7.9, 9.3, 3.0
    def breit(x):
        if x < -6.8: return HB * (.84 + .16 * (x - HECK) / (-6.8 - HECK))
        s_ = max(0., (x - 4.0) / (BUG - 4.0)); return HB * max(0., 1 - s_ ** 2.3)
    X = [HECK, -6.8, -5, -3, -1, 1, 3, 4, 5, 6, 7, 7.8, 8.5, 9.0, BUG]
    L = []
    for q in range(-7, 7):  # Planken
        z0, z1 = q * .43, (q + 1) * .43; aus = max(abs(z0), abs(z1)); xs = [x for x in np.arange(HECK + .05, BUG, .1) if breit(x) > aus - .22]
        a, b = xs[0], xs[-1]; f = (H2, H4, (222, 178, 124))[(q * 5) % 3]
        L += flach([(a, 0, z0 + .015), (b, 0, z0 + .015), (b, 0, z1 - .015), (a, 0, z1 - .015)], f)
        for v in range(4):
            x = a + (b - a) * (.12 + .22 * v + .07 * ((q * 3) % 3)); L += flach([(x, .006, z0 + .02), (x + .05, .006, z0 + .02), (x + .05, .006, z1 - .02), (x, .006, z1 - .02)], H1)
    L += flach([(x, -.02, breit(x)) for x in X] + [(x, -.02, -breit(x)) for x in reversed(X)], H3)
    for v in (-1, 1):  # Bordwände in Streifen, unten schmaler
        for (y0, k0), (y1, k1), f in (((.42, 1.03), (.12, 1.03), RD), ((.12, 1.03), (-.35, .99), H2), ((-.35, .99), (-.8, .92), H1), ((-.8, .92), (-1.5, .78), H3)):
            for a, b in zip(X, X[1:]):
                P = [(a, y0, v * breit(a) * k0), (b, y0, v * breit(b) * k0), (b, y1, v * breit(b) * k1), (a, y1, v * breit(a) * k1)]
                d = np.array((b - a, 0, v * (breit(b) - breit(a)))); n = np.array((-d[2] * v, 0, d[0] * v)) * v; n = np.array((-(breit(b) - breit(a)), -.1, v * (b - a))); L += flach(P, f, n / np.linalg.norm(n))
        for a, b in zip(X, X[1:]): L += [ast((a, .46, v * breit(a) * 1.02), (b, .46, v * breit(b) * 1.02), .1, .1, H4, 6)]
        for x in (-6.8, -5, -3, -.2, 3.8, 5.4, 7): L += [ast((x, -.02, v * breit(x) * .98), (x, .56, v * breit(x) * .98), .085, .08, H3, 6), kugel((x, .6, v * breit(x) * .98), .11, GO, 1, 7)]
        for x in (-4, -2.4, .9, 2.4): L += an(ring((0, 0, 0), .2, .05, GD, 10) + [scheibe(-.02, .04, .18, .18, (120, 200, 236), None, 10)], np.array((x, -.42, v * (breit(x) * .99 + .02)))) if v > 0 else []
    L += [kasten((HECK, -.3, 0), (.08, .72, HB * .82), H1), kasten((HECK - .06, .2, 0), (.07, .2, HB * .84), RD), ast((HECK, .5, -HB * .84), (HECK, .5, HB * .84), .12, .12, H4, 7)]
    for z in (-1.7, 1.7): L += [ast((HECK, .4, z), (HECK - .1, 1.25, z), .06, .05, H3, 6), kugel((HECK - .1, 1.45, z), .2, (255, 226, 130), 1.1, 9), scheibe(1.62, .1, .2, .06, RD, None, 8, 1, (HECK - .1, 0, z))]
    # Bugspriet mit goldenem Stern, Mast mit gerefftem Segel und Wimpel
    L += [ast((7.9, .2, 0), (11.2, 1.25, 0), .16, .09, H1, 8), kugel((11.25, 1.28, 0), .16, GO, 1, 8), ei((9.5, .1, 0), (.34, .3, .24), GO, 9)] + [ast((9.5, .1, 0), (9.5 + .62 * math.cos(w), .1 + .62 * math.sin(w), 0), .13, .04, GO, 6) for w in (q * 1.2566 + .3 for q in range(5))]
    L += [scheibe(0, .16, .42, .36, H3, None, 10, 1, (.3, 0, 0)), ast((.3, 0, 0), (.3, 5.6, 0), .19, .12, H1, 9), kugel((.3, 5.7, 0), .19, GO, 1, 8)] + ring((.3, 1.1, 0), .19, .05, WE, 10, 'y') + ring((.3, 1.25, 0), .19, .05, WE, 10, 'y')
    L += [ast((-2.3, 4.5, .06), (2.9, 4.5, .06), .09, .09, H3, 7)] + [ei((-2.2 + .62 * q + .3, 4.32 - .05 * (q % 2), .1), (.4, .24, .26), WE if q % 2 else (244, 226, 200), 8) for q in range(8)] + [ast((-2.2 + 1.24 * q, 4.6, .1), (-2.2 + 1.24 * q, 4.05, .16), .035, .035, GD, 5) for q in range(5)]
    L += flach([(.3, 5.5, 0), (.3, 4.95, 0), (-1.5, 5.24, 0)], ROT, (0, 0, 1.)) + [ast((.3, 4.4, 0), (6.9, .5, v * 1.7), .025, .025, H4, 4) for v in (-1, 1)] + [ast((.3, 4.4, 0), (-6.6, .5, v * 2.7), .025, .025, H4, 4) for v in (-1, 1)]
    bau('kb_schiff', L)
    # Steuerrad auf seinem Bock. Es dreht sich um z, der Nullpunkt liegt in der Nabe
    bau('kb_bock', [kasten((0, .08, 0), (.42, .08, .3), H3), ast((0, .1, -.06), (0, .95, -.06), .16, .11, H1, 8), kugel((0, 1, -.06), .16, GO, 1, 8)])
    bau('kb_rad', ring((0, 0, 0), .52, .07, H1, 18) + ring((0, 0, .02), .3, .04, GD, 14) + [ast((math.cos(w) * .1, math.sin(w) * .1, 0), (math.cos(w) * .8, math.sin(w) * .8, 0), .05, .045, H2, 6) for w in (q * .7854 for q in range(8))] + [kugel((math.cos(w) * .82, math.sin(w) * .82, 0), .085, RD if q == 2 else GO, 1, 7) for q in range(8) for w in (q * .7854,)] + [kugel((0, 0, .05), .15, GO, .8, 9)])
    # Schiffskanone: Lafette bleibt stehen, das Rohr (Nullpunkt an der Achse, Mündung nach +z) fährt beim Schuss zurück
    bau('kb_lafette', [kasten((v * .33, .34, -.1), (.07, .2, .62), RD) for v in (-1, 1)] + [kasten((0, .2, -.1), (.34, .06, .6), H3)] + [scheibe(-.06, .12, .2, .2, H3, H2, 10, 0, (v * .46, .2, z)) for v in (-1, 1) for z in (-.5, .3)] + [kugel((v * .55, .2, z), .06, GO, 1, 6) for v in (-1, 1) for z in (-.5, .3)])
    rohr = lambda f, g: rx([scheibe(-.75, 1.35, .33, .25, f, None, 14), scheibe(.52, .16, .33, .33, g, E3, 14), scheibe(-.5, .12, .37, .36, g, None, 14), scheibe(.05, .1, .32, .31, g, None, 14), kugel((0, -.8, 0), .3, f, .7, 12), kugel((0, -1.05, 0), .1, g, 1, 7)], math.pi / 2)
    bau('kb_rohr', rohr(EI, GD))
    # Kugelkiste und die Kugel
    ku = lambda m, r: [kugel(m, r, EI, 1, 12), kugel(np.array(m) + (-.35 * r, .55 * r, .45 * r), .26 * r, (170, 172, 206), 1, 6)]
    bau('kb_kiste', [kasten((0, .06, 0), (.62, .06, .62), H3)] + [kasten((v * .6, .26, 0), (.06, .24, .66), H1) for v in (-1, 1)] + [kasten((0, .26, v * .6), (.66, .24, .06), H2) for v in (-1, 1)] + [kasten((x * .62, .28, z * .62), (.09, .3, .09), H3) for x in (-1, 1) for z in (-1, 1)] + sum((ku((x, .34, z), .27) for x in (-.27, .27) for z in (-.27, .27)), []) + ku((0, .72, 0), .27))
    bau('kb_kugel', ku((0, 0, 0), .34))
    # Zischende Kugel der Golems: größer, mit Zündschnur und frechem Gesicht
    bau('kb_bombe', [kugel((0, .5, 0), .5, (92, 82, 132), 1, 14), kugel((-.18, .8, .2), .1, (190, 180, 226), 1, 6), scheibe(.93, .16, .15, .13, GD, None, 9), ast((0, 1.05, 0), (.1, 1.26, .04), .045, .04, H4, 5), ast((.1, 1.26, .04), (.26, 1.34, .02), .04, .035, H4, 5)] + augen(.17, .56, .4, .11, 'böse') + mund(.33, .46, .12, 'böse'))
    # Leck: gesplitterte Planken um ein dunkles Loch
    import random; r = random.Random(5); bau('kb_leck', flach([(math.cos(q * .7854) * (.42 if q % 2 else .56), .02, math.sin(q * .7854) * (.4 if q % 2 else .52)) for q in range(8)], (40, 74, 112)) + [ast((math.cos(w) * .5, .03, math.sin(w) * .48), (math.cos(w + .3) * (.62 + .2 * r.random()), .12 + .12 * r.random(), math.sin(w + .3) * (.6 + .2 * r.random())), .06, .02, (H4, H1)[q % 2], 4) for q in range(8) for w in (q * .7854 + .2,)])
    bau('kb_flicken', [kasten((0, .05, -.17), (.72, .035, .15), H4, .12), kasten((0, .06, .17), (.72, .035, .15), H2, -.08), kasten((0, .1, 0), (.13, .03, .5), H1, .1)] + [kugel((x, .1, z), .045, GO, 1, 6) for x in (-.55, .55) for z in (-.17, .17)])
    # Felsenturm im Wasser mit einer Kanone aus Staub. Wasser bei y 0, das Rohr hat Nullpunkt an der Achse wie auf dem Schiff
    r = random.Random(9); V1, V2_, V3 = (150, 132, 196), (196, 180, 230), (112, 94, 160)
    F = [ei((math.cos(w) * .95, .1, math.sin(w) * .95), (.62, .55 + .2 * r.random(), .6), (ST, S3, S2)[q % 3], 7) for q in range(7) for w in (q * .8976,)] + [scheibe(-.2, 1.25, 1.12, .92, ST, S2, 9)]
    bau('kb_turm', F + [scheibe(1.05, .2, 1.06, 1.06, S2, S3, 9)] + [kasten((math.cos(w) * .92, 1.42, math.sin(w) * .92), (.2, .2, .16), S2, -w + 1.57) for w in (q * 1.0472 + .5236 for q in range(6))] + [ei((.2, 1.25, .1), (.5, .16, .5), V1, 8), ei((-.95, .55, .6), (.22, .2, .2), (112, 176, 122), 7)])
    bau('kb_staubrohr', rohr(V3, V2_) + an(augen(.15, 0, 0, .12, 'böse'), np.array((0, .34, -.28))))
    bau('kb_fass', an(rx([scheibe(-.45, .3, .36, .43, H1, None, 12), scheibe(-.15, .3, .43, .43, H2, None, 12), scheibe(.15, .3, .43, .36, H1, H3, 12), scheibe(-.2, .07, .45, .45, GD, None, 12), scheibe(.15, .07, .45, .45, GD, None, 12)], 1.25), np.array((0, .22, 0))) + ring((0, .06, 0), .62, .07, WE, 14, 'y') + [kugel((.1, .72, .1), .14, GO, 1, 7), kugel((-.12, .7, -.05), .11, ROT, 1, 7)])
    # Festung: breites Mauerstück mit zwei Türmchen und zwei Augen, treibt vor der Kanone hin und her
    L = [ei((x, -.05, z), (.8, .5, .7), (ST, S3)[q % 2], 7) for q, (x, z) in enumerate(((-2, .7), (-.8, 1.1), (.6, 1.15), (1.9, .7), (-2.2, -.6), (2.2, -.6), (0, -1.1)))] + [kasten((0, .85, 0), (1.75, .95, .8), S2)] + [kasten((x, 1.95, z), (.2, .18, .16), ST) for x in np.arange(-1.4, 1.5, .56) for z in (-.66, .66)] + [kasten((0, 1.82, 0), (1.8, .06, .86), S3)]
    for v in (-1, 1): L += [scheibe(-.2, 2.6, .78, .7, ST, S3, 12, 1, (v * 1.9, 0, 0)), scheibe(2.4, .22, .84, .84, S2, S3, 12, 1, (v * 1.9, 0, 0)), scheibe(2.62, 1.05, .8, .05, V1, None, 12, 1, (v * 1.9, 0, 0)), ast((v * 1.9, 3.6, 0), (v * 1.9, 4.2, 0), .04, .035, H3, 5)] + flach([(v * 1.9, 4.18, 0), (v * 1.9, 3.8, 0), (v * 1.9 + .7, 3.99, 0)], V2_, (0, 0, 1.))
    L += [ei((x, .3 + .3 * r.random(), .84), (.24, .16, .06), S3, 6) for x in (-1.2, -.2, 1.1)]
    bau('kb_festung', L + an(augen(.62, 1.28, .84, .26, 'böse'), np.zeros(3)))
    # Die Kanonengolems: Würfel mit runden Ecken, Füßen und einem Rohr als Nase. Farbe und Zeichen oben und an der Seite sind verschieden
    for nr, (f, hell, dunkel) in enumerate((((226, 104, 96), (255, 150, 132), (176, 66, 76)), ((92, 150, 224), (142, 196, 250), (62, 104, 180)), ((240, 188, 84), (255, 222, 134), (198, 138, 58)))):
        k = .62; L = [kasten((0, .95, 0), (.74, k, k), f), kasten((0, .95, 0), (k, .74, k), f), kasten((0, .95, 0), (k, k, .74), f)] + [ei((a * k, .95 + b * k, c * k), (.13, .13, .13), hell if b > 0 else dunkel, 8) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)]
        L += [ast(np.array((0, .95, 0)) + np.array(p) * k, np.array((0, .95, 0)) + np.array(q) * k, .125, .125, hell if p[1] > 0 and q[1] > 0 else f, 7) for p in ((a, b, c) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)) for i in range(3) for q in (tuple(-p[j] if j == i else p[j] for j in range(3)),) if p < q]
        L += [ei((v * .4, .12, .1), (.28, .14, .36), dunkel, 9) for v in (-1, 1)] + [kasten((0, .4, v * .745), (.6, .05, .02), dunkel) for v in (-1, 1)] + [kasten((v * .745, .4, 0), (.02, .05, .6), dunkel) for v in (-1, 1)]
        L += [ei((v * .82, .8, .05), (.14, .2, .2), hell, 8) for v in (-1, 1)] + augen(.27, 1.32, .74, .17, '')
        zeichen = [[(math.cos(w) * .34, 0, math.sin(w) * .34) for w in (q * .5236 for q in range(12))], [(-.3, 0, -.3), (.3, 0, -.3), (.3, 0, .3), (-.3, 0, .3)], [(0, 0, -.38), (.36, 0, .26), (-.36, 0, .26)]][nr]
        L += [t for P in (zeichen,) for t in flach([(p[0], 1.695, p[2]) for p in P], WE)] + [t for v in (-1, 1) for t in flach([(v * .75, .98 - p[2] * .8, p[0] * .8) for p in zeichen], WE, (float(v), 0, 0))]
        bau(f'go_{nr}', L)
    bau('go_rohr', an(rx([scheibe(0, .62, .3, .25, EI, None, 14), scheibe(.56, .14, .33, .33, GD, E3, 14), scheibe(.02, .12, .37, .35, GD, None, 14)], math.pi / 2), np.array((0, .86, .66))))
    bau('go_brauen', [ast((v * .1, 1.47, .9), (v * .47, 1.63, .82), .055, .045, (92, 62, 104), 6) for v in (-1, 1)])
    bau('go_lider', [ei((v * .27, 1.36, .78), (.2, .17, .15), (176, 160, 200), 9) for v in (-1, 1)])

def turm():
    """5-3: Drehspiegel, Laterne, Kristalle und Staubmotte, dazu der Leuchtturm von außen und oben mit Schiffen aus Staub"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    def ry(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c + p[2] * s_, p[1], -p[0] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def ring(m, R, d, f, n=16, achse='y'):
        o = (lambda w: (math.cos(w) * R, 0, math.sin(w) * R)) if achse == 'y' else (lambda w: (math.cos(w) * R, math.sin(w) * R, 0))
        return an([tuple(x[:36] for x in ast(o(w), o(w + 6.2832 / n), d, d, f, 6)) for w in (q * 6.2832 / n for q in range(n))], np.array(m, float))
    def flach(P, f):  # Fläche nach oben, von beiden Seiten zu sehen
        return [([np.array(P[i], float) for i in z], [np.array((0, 1., 0))] * len(z), [f + (255,)] * len(z)) for k in range(1, len(P) - 1) for z in ((0, k, k + 1), (0, k + 1, k))]
    MS, MD, MH, GL, GW, DU, WE = (226, 168, 78), (170, 112, 56), (255, 216, 128), (150, 214, 246), (224, 246, 255), (52, 40, 66), (255, 250, 238)
    H1, H2, H3, ST, S2, S3, ROT, RD = (178, 126, 84), (214, 166, 112), (128, 88, 62), (150, 146, 172), (176, 172, 194), (120, 114, 146), (232, 92, 88), (190, 62, 72)
    # Ein Spiegel schaut nach vorn (+z), davor liegt sein Pfeil am Boden
    def glas(): return an(rx([scheibe(-.05, .1, .62, .62, MD, MS, 20)] + ring((0, .03, 0), .62, .075, MS, 20) + [scheibe(.045, .03, .55, .55, GL, GL, 20)] + flach([(-.38, .08, -.18), (-.2, .08, -.36), (.3, .08, .1), (.12, .08, .3)], GW) + flach([(-.42, .08, .1), (-.34, .08, .0), (.02, .08, .36), (-.08, .08, .42)], GW), 1.2), np.array((0, 1.12, .1)))
    def pfeil(): return flach([(-.13, .07, .62), (-.13, .07, .98), (.13, .07, .98), (.13, .07, .62)], MH) + flach([(-.36, .07, .96), (0, .07, 1.42), (.36, .07, .96)], MH) + flach([(-.2, .06, .56), (-.2, .06, .92), (-.52, .06, .9), (0, .06, 1.56), (.52, .06, .9), (.2, .06, .92), (.2, .06, .56)], DU)
    fuss = [scheibe(0, .16, .56, .5, ST, S2, 8), scheibe(.16, .1, .4, .34, MD, MS, 12), scheibe(.26, .3, .13, .1, MS, MH, 9)]
    gabel = [ast((v * .1, .5, 0), (v * .72, .82, 0), .06, .055, MD, 6) for v in (-1, 1)] + [ast((v * .72, .82, 0), (v * .72, 1.14, 0), .055, .05, MS, 6) for v in (-1, 1)] + [kugel((v * .72, 1.14, 0), .09, MH, 1, 7) for v in (-1, 1)]
    bau('lt_spiegel', fuss + gabel + glas() + pfeil())
    bau('lt_doppel', fuss + [t for w in (0, -1.5708) for t in ry(an(gabel, np.array((0, 0, .16))) + an(glas(), np.array((0, 0, .3))) + pfeil(), w)] + [kugel((0, 1.72, 0), .14, ROT, 1, 8), ast((0, .5, 0), (0, 1.7, 0), .07, .05, MS, 7)])
    bau('lt_schiene', [kasten((0, .05, z), (.62, .05, .13), H3 if q % 2 else H1) for q, z in enumerate(np.arange(-.6, 6.7, .62))] + [kasten((v * .34, .13, 3), (.06, .045, 3.75), S2) for v in (-1, 1)] + [kasten((0, .24, z), (.5, .16, .09), RD) for z in (-.78, 6.78)])
    # Kristall am Tor: leuchtet, sobald Licht hineinfällt
    bau('lt_glas', [scheibe(0, .22, .52, .46, ST, S2, 8), scheibe(.22, .5, .24, .2, S3, None, 8), scheibe(.72, .12, .36, .4, MD, MS, 10)] + [ast((math.cos(w) * .34, .82, math.sin(w) * .34), (math.cos(w) * .42, 1.2, math.sin(w) * .42), .05, .035, MS, 5) for w in (q * 1.571 + .785 for q in range(4))])
    bau('lt_kristall', [([np.array(p) for p in (a, o, b)], [n] * 3, [f + (255,)] * 3) for q in range(6) for w, v in ((q * 1.0472, (q + 1) * 1.0472),) for a, b in (((math.cos(w) * .34, 0, math.sin(w) * .34), (math.cos(v) * .34, 0, math.sin(v) * .34)),) for o, vz in (((0, .58, 0), 1), ((0, -.4, 0), -1)) for n in (np.array((math.cos((w + v) / 2) * .8, .5 * vz, math.sin((w + v) / 2) * .8)),) for f in ((((196, 236, 255), (150, 210, 250), (224, 246, 255))[q % 3]),)])
    # Laterne auf drei Beinen, die Linse schaut nach vorn
    bau('lt_laterne', [ast((math.cos(w) * .55, 0, math.sin(w) * .55), (math.cos(w) * .14, .8, math.sin(w) * .14), .07, .055, H3, 6) for w in (.5, 2.6, 4.7)] + [scheibe(.78, .1, .42, .42, MD, MS, 12), scheibe(.88, .62, .34, .34, (255, 232, 150), None, 12), scheibe(1.5, .1, .42, .36, MD, None, 12), scheibe(1.6, .26, .36, .08, ROT, None, 12)] + ring((0, 1.94, 0), .11, .03, MS, 9, 'z') + [ast((math.cos(w) * .36, .88, math.sin(w) * .36), (math.cos(w) * .36, 1.5, math.sin(w) * .36), .035, .035, MD, 5) for w in (q * 1.047 for q in range(6))] + an(rx([scheibe(0, .16, .3, .24, MS, WE, 14)], 1.5708), np.array((0, 1.18, .32))))
    # Staubmotte: Flügel schlagen, indem die Ansicht sie schmal und breit zieht
    L1, L2, L3 = (150, 132, 196), (196, 180, 230), (112, 94, 160)
    bau('lt_motte', [ei((0, .0, 0), (.2, .19, .34), L1, 10), ei((0, .06, .26), (.19, .18, .18), L2, 9), ei((0, .1, -.12), (.23, .14, .16), L2, 8)] + augen(.09, .1, .41, .075) + [t for v in (-1, 1) for t in (ast((v * .06, .2, .34), (v * .22, .46, .5), .022, .016, L3, 5), kugel((v * .23, .48, .51), .05, L2, 1, 6))])
    bau('lt_fluegel', [t for v in (-1, 1) for t in (ei((v * .5, .05, .08), (.44, .035, .32), L2, 10), ei((v * .42, .04, -.34), (.32, .03, .25), L1, 9), ei((v * .58, .09, .1), (.15, .02, .13), WE, 7), ei((v * .6, .105, .1), (.075, .02, .065), L3, 6), ei((v * .45, .075, -.35), (.09, .02, .08), WE, 6))])
    # Der Leuchtturm von außen, Tür nach vorn
    L = [scheibe(0, .5, 2.75, 2.6, ST, S2, 16)]
    r = [2.15 - .075 * k for k in range(13)]
    for k in range(6): L.append(scheibe(.5 + k * 1.25, 1.25, 2.12 - k * .15, 2.12 - (k + 1) * .15, ROT if k % 2 else WE, None, 20))
    L += [scheibe(8, .28, 1.75, 1.75, S3, S2, 20)] + ring((0, 8.85, 0), 1.66, .05, DU, 20) + [ast((math.cos(w) * 1.66, 8.2, math.sin(w) * 1.66), (math.cos(w) * 1.66, 8.85, math.sin(w) * 1.66), .04, .04, DU, 5) for w in (q * .5236 for q in range(12))]
    L += [scheibe(8.28, 1.35, .85, .85, (255, 238, 170), None, 14), scheibe(9.6, .16, 1.15, 1.1, RD, None, 16), scheibe(9.76, .85, 1.05, .08, ROT, None, 16), kugel((0, 10.7, 0), .16, MS, 1, 8)] + [ast((math.cos(w) * .87, 8.28, math.sin(w) * .87), (math.cos(w) * .87, 9.62, math.sin(w) * .87), .05, .05, DU, 5) for w in (q * .785 for q in range(8))]
    L += [kasten((0, 1.25, 2.02), (.62, .85, .16), H3), kasten((0, 1.2, 2.12), (.5, .74, .12), H1), *an(rx([scheibe(-.1, .26, .62, .62, H3, H3, 14)], 1.5708), np.array((0, 2.08, 2.06))), kugel((.34, 1.15, 2.27), .07, MS, 1, 6), kasten((0, .2, 2.9), (.8, .2, .4), S2)] + [kasten((0, y, z), (.24, .34, .1), DU) for y, z in ((4.2, 1.66), (6.4, 1.4))] + [kasten((0, y, z), (.17, .26, .1), (255, 226, 140)) for y, z in ((4.2, 1.7), (6.4, 1.44))]
    bau('lt_turm', L)
    # Oben: runde Plattform mit Geländer, darunter der Schaft und Felsen in der Brandung
    L = [scheibe(-.34, .33, 6.05, 6.05, S3, (206, 198, 214), 36), scheibe(-3.6, 3.3, 4.6, 4.3, WE, None, 28), scheibe(-1.5, .9, 4.43, 4.36, ROT, None, 28)] + [scheibe(-.004, .008, R, R, S3, f, 36) for R, f in ((3.95, (188, 180, 202)), (3.85, (216, 208, 222)))]
    L += [kasten((math.cos(w) * 5.05, .0, math.sin(w) * 5.05), (.98, .006, .03), (176, 168, 192), -w) for w in (q * .3927 for q in range(16))]
    L += ring((0, .95, 0), 5.98, .075, MD, 36) + ring((0, .5, 0), 5.98, .04, MD, 36) + [t for q in range(18) for w in (q * .3491,) for t in (ast((math.cos(w) * 5.98, -.05, math.sin(w) * 5.98), (math.cos(w) * 5.98, 1.0, math.sin(w) * 5.98), .06, .06, MD, 6), kugel((math.cos(w) * 5.98, 1.06, math.sin(w) * 5.98), .11, MS, 1, 6))]
    z = np.random.default_rng(53)
    L += [ei((math.cos(w) * z.uniform(5, 6.4), -3.2, math.sin(w) * z.uniform(5, 6.2)), (z.uniform(.9, 1.7), z.uniform(.7, 1.3), z.uniform(.8, 1.5)), (ST, S2, S3)[q % 3], 7) for q in range(15) for w in (q * .42,)]
    bau('lt_plattform', L)
    # Die Lampe: Sockel in der Mitte steht, der Kranz mit Griffen und Linse dreht sich
    bau('lt_lampe', [scheibe(0, .3, 1.2, 1.1, S3, S2, 18), scheibe(.3, .5, .78, .7, MD, MS, 16), scheibe(.8, .95, .42, .42, (255, 240, 170), None, 14)])
    L = [scheibe(1.78, .14, .92, .86, MD, None, 18), scheibe(1.92, .42, .86, .1, MS, MH, 18), kugel((0, 2.42, 0), .15, MH, 1, 8)] + [ast((math.cos(w) * .78, .82, math.sin(w) * .78), (math.cos(w) * .78, 1.8, math.sin(w) * .78), .055, .055, MD, 6) for w in (-.5, .6, 2.54, 3.64, 4.71)] + ring((0, .84, 0), .8, .07, MS, 18)
    L += an(rx([scheibe(0, .16, .52, .4, MS, WE, 18)], 1.5708), np.array((0, 1.3, .72))) + ring((0, 1.3, .8), .5, .07, MH, 18, 'z')
    L += ring((0, .72, 0), 2.35, .1, H1, 28) + [t for q in range(8) for w in (q * .7854 + .39,) for t in (ast((math.cos(w) * .8, .78, math.sin(w) * .8), (math.cos(w) * 2.95, .72, math.sin(w) * 2.95), .065, .055, H2, 6), ei((math.cos(w) * 3.0, .72, math.sin(w) * 3.0), (.12, .11, .12), ROT, 8))]
    bau('lt_kranz', L)
    # Staubschiff: bauchiger Rumpf, zerrissenes Segel, leuchtende Augen vorn. Bug nach vorn (+z)
    T1, T2, T3, AU = (128, 112, 170), (166, 150, 204), (92, 78, 134), (255, 236, 150)
    def rumpf(f1, f2, f3, b=1): return [ei((0, .22, 0), (.62 * b, .4, 1.35), f1, 14), ei((0, .5, -.1), (.58 * b, .16, 1.2), f3, 12), *ring((0, 0, 0), .001, .001, f3, 3), ast((0, .42, 1.1), (0, .8, 1.75), .12, .05, f2, 6)] + [ast((v * .56 * b * math.cos(a), .56, 1.2 * math.sin(a)), (v * .56 * b * math.cos(c), .56, 1.2 * math.sin(c)), .07, .07, f2, 6) for v in (-1, 1) for a, c in ((-1.2, -.6), (-.6, 0), (0, .6), (.6, 1.25))]
    def segel(x, y, z, b, h, f): e = [np.array(q, float) for q in ((x - b, y + h, z), (x + b, y + h, z), (x + b * .85, y + .12, z + .3), (x + b * .3, y + .3, z + .34), (x - .1, y, z + .34), (x - b * .5, y + .26, z + .34), (x - b * .95, y + .04, z + .28))]; return [([e[i] for i in q], [np.array((0, .2, vz))] * 3, [f + (255,)] * 3) for k in range(1, 6) for q, vz in (((0, k, k + 1), 1.), ((0, k + 1, k), -1.))]
    bau('lt_schiff', rumpf(T1, T2, T3) + [ast((0, .5, .1), (0, 2.6, -.05), .07, .05, T3, 6), ast((-.85, 2.35, .0), (.85, 2.35, .0), .045, .045, T3, 5), ast((0, .5, -.75), (0, 1.9, -.85), .06, .04, T3, 6)] + segel(0, .95, .04, .8, 1.4, T2) + segel(0, .9, -.8, .5, .9, T2) + [kugel((v * .27, .5, 1.12), .13, AU, 1, 8) for v in (-1, 1)] + [ei((z.uniform(-.7, .7), .1, z.uniform(-1.3, 1.1)), (.3, .22, .3), T2, 7) for q in range(6)])
    # Fischerboot: Holz, blaues Segel, Fischer mit Laterne
    BL = (92, 178, 226)
    bau('lt_boot', rumpf(H1, WE, H3) + [ast((0, .5, -.15), (0, 2.3, -.15), .06, .045, H3, 6)] + [([np.array(p) for p in q], [np.array((vz, .2, 0))] * 3, [BL + (255,)] * 3) for q, vz in ((((0, 2.25, -.2), (0, .85, -.2), (0, .85, -1.25)), 1.), (((0, 2.25, -.2), (0, .85, -1.25), (0, .85, -.2)), -1.))] + [ei((0, .82, .42), (.24, .3, .2), (250, 206, 84), 9), kugel((0, 1.22, .44), .2, (244, 204, 170), 1, 9), scheibe(1.3, .05, .3, .3, (250, 206, 84), None, 10, 1, (0, 0, .42)), scheibe(1.33, .16, .19, .13, (250, 206, 84), None, 10, 1, (0, 0, .42)), ast((0, .6, 1.05), (0, 1.25, 1.2), .04, .035, H3, 5), kugel((0, 1.3, 1.22), .13, AU, 1, 8)])
def tiefe():
    """5-2: Fietes Strandgut und sein Karren, dazu Muscheln, Schätze, Quallen und Korallen am Meeresgrund"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    r = np.random.default_rng(52); H1, H2, H3, WE, GO, GD, DU = (178, 126, 84), (214, 166, 112), (128, 88, 62), (255, 250, 238), (255, 212, 98), (216, 158, 56), (52, 40, 66)
    ROT, E1, E2, E3 = (236, 92, 92), (104, 112, 146), (146, 156, 190), (76, 82, 112)
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    def ring(m, R, d, f, n=16, achse='y'):  # Reifen um die Achse y oder z
        o = (lambda w: (math.cos(w) * R, 0, math.sin(w) * R)) if achse == 'y' else (lambda w: (math.cos(w) * R, math.sin(w) * R, 0))
        return an([tuple(x[:36] for x in ast(o(w), o(w + 6.2832 / n), d, d, f, 6)) for w in (q * 6.2832 / n for q in range(n))], np.array(m, float))
    # Strandgut: 0 Flasche mit Brief, 1 Gummistiefel, 2 Netz mit Korken, 3 Anker, 4 Steuerrad, 5 Seekiste. Nullpunkt am Boden in der Mitte
    GR = (124, 206, 170)
    bau('sg_0', an(rx([scheibe(-.5, .66, .24, .24, GR, None, 12), scheibe(.16, .16, .24, .09, GR, None, 12), scheibe(.32, .24, .09, .09, GR, None, 9), scheibe(.52, .14, .085, .1, H2, H1, 8), scheibe(-.34, .36, .247, .247, (255, 244, 214), None, 12), scheibe(-.2, .07, .252, .252, ROT, None, 12)], 1.35), np.array((0, .27, -.02))))
    GE, GH = (252, 200, 74), (255, 224, 130)
    bau('sg_1', [t for x, z, w in ((-.2, 0, .1), (.22, -.08, -.18)) for t in (scheibe(.12, .56, .155, .19, GE, DU, 11, 1, (x, 0, z)), scheibe(.62, .09, .2, .205, GH, DU, 11, 1, (x, 0, z)), ei((x + w * .4, .14, z + .17), (.155, .14, .27), GE, 10), ei((x + w * .4, .04, z + .13), (.17, .05, .3), (120, 92, 74), 9))])
    L = [ei((0, .2, 0), (.5, .22, .42), (96, 150, 156), 11)] + [ast((math.cos(w) * .5, .1, math.sin(w) * .42), (math.cos(w + 2.3) * .4, .3, math.sin(w + 2.3) * .34), .025, .025, (206, 232, 222), 5) for w in (q * .628 for q in range(10))]
    L += [t for q in range(6) for w in (q * 1.047,) for t in (ei((math.cos(w) * .5, .12, math.sin(w) * .44), (.1, .09, .1), ROT if q % 2 else WE, 7),)] + ring((0, .42, 0), .22, .035, (206, 232, 222), 10)
    bau('sg_2', L)
    L = [ast((0, .14, .62), (0, .2, -.72), .085, .075, E1, 8), ast((-.42, .22, -.5), (.42, .22, -.5), .06, .06, H1, 7), kugel((-.44, .22, -.5), .085, H2, 1, 7), kugel((.44, .22, -.5), .085, H2, 1, 7)] + ring((0, .22, -.9), .16, .05, E2, 10)
    L += [ast((math.sin(a) * .72, .13, math.cos(a) * .72 - .06), (math.sin(b) * .72, .13, math.cos(b) * .72 - .06), .1 - .018 * abs(k), .1 - .018 * abs(k + 1 if k >= 0 else k), E1, 7) for k in range(-3, 3) for a, b in ((k * .42, (k + 1) * .42),)]
    L += [([np.array(q) for q in P], N, C) for v in (-1, 1) for P, N, C in (ei((v * .7, .14, .12), (.17, .07, .2), E2, 8), ast((v * .7, .14, .12), (v * .82, .16, -.12), .1, .03, E2, 6))]
    L += [ast((math.cos(w) * .13, .2, .2 + math.sin(w) * .13), (math.cos(w + .9) * .13, .24, .2 + math.sin(w + .9) * .13), .035, .035, (236, 214, 170), 5) for w in (q * .9 for q in range(7))]
    bau('sg_3', L)
    L = ring((0, .12, 0), .62, .075, H1, 18) + ring((0, .16, 0), .62, .035, GO, 18) + [scheibe(.04, .2, .17, .15, H3, GO, 12)] + [t for q in range(8) for w in (q * .7854,) for t in (ast((math.cos(w) * .1, .13, math.sin(w) * .1), (math.cos(w) * .72, .13, math.sin(w) * .72), .04, .045, H2, 6), ei((math.cos(w) * .82, .13, math.sin(w) * .82), (.09, .07, .09), H1, 7))]
    bau('sg_4', L)
    def kiste(offen=False):
        L = [kasten((0, .26, 0), (.56, .24, .38), H1), kasten((0, .04, 0), (.6, .05, .42), H3)] + [([np.array((p[0], p[1] * .75 + .5, p[2])) for p in P], N, C) for P, N, C in [scheibe(-.56, 1.12, .385, .385, H2, H1, 14, 0)]]
        return L + [([np.array((p[0], p[1] * .75 + .5, p[2])) for p in P], N, C) for x in (-.42, .34) for P, N, C in [scheibe(x, .1, .41, .41, GO, GD, 14, 0)]] + [kasten((v * .38, .26, .39), (.05, .24, .02), GO) for v in (-1, 1)] + [kasten((0, .46, .4), (.1, .11, .04), GO), kugel((0, .45, .45), .035, DU, 1, 6), ei((.36, .72, .22), (.14, .05, .1), (112, 176, 122), 7)] + ring((-.62, .3, 0), .1, .03, GD, 8)
    bau('sg_5', kiste())
    # Fietes Handkarren: Kasten auf zwei Rädern, Griff nach hinten, Fähnchen mit Fisch
    L = [kasten((0, .55, 0), (1.15, .07, .8), H2)] + [kasten((0, .82, v * .8), (1.18, .2, .05), H1) for v in (-1, 1)] + [kasten((v * 1.15, .82, 0), (.05, .2, .8), H1) for v in (-1, 1)] + [kasten((x, .84, v * .86), (.05, .27, .03), H3) for x in (-.9, 0, .9) for v in (-1, 1)]
    for v in (-1, 1):
        L += an(ring((0, 0, 0), .46, .065, H3, 16, 'z') + ring((0, 0, 0), .5, .025, E2, 16, 'z') + [ast((0, 0, 0), (math.cos(w) * .44, math.sin(w) * .44, 0), .04, .035, H2, 5) for w in (q * 1.047 for q in range(6))] + [kugel((0, 0, v * .04), .11, GO, 1, 7)], np.array((.1, .5, v * .97)))
    L += [ast((1.15, .62, v * .5), (2.05, .82, v * .4), .05, .045, H3, 6) for v in (-1, 1)] + [ast((2.05, .82, -.44), (2.05, .82, .44), .05, .05, H2, 6)] + [ast((-1.1, .7, -.72), (-1.1, 2.35, -.72), .04, .035, H3, 6), kugel((-1.1, 2.4, -.72), .08, GO, 1, 7)]
    L += [([np.array(p) for p in ((-1.08, 2.28, -.72), (-1.08, 1.7, -.72), (-.2, 1.99, -.72))][::o_], [np.array((0, 0, float(o_)))] * 3, [(86, 176, 220, 255)] * 3) for o_ in (1, -1)]
    bau('sg_karren', L)
    # Riesenmuschel: untere Schale mit rosa Bett, der Deckel hängt am Gelenk hinten (Nullpunkt) und geht nach oben auf
    S1, S2, S3 = (238, 122, 152), (255, 182, 190), (255, 238, 226)
    def schale(vz):
        L = []
        for k in range(9):
            w = (k - 4) * .33; q = np.array((math.sin(w), 0, math.cos(w))); L.append(ei((q[0] * .62, vz * .13, .1 + q[2] * .62), (.2 if k % 2 else .23, .2, .26), S1 if k % 2 else S2, 8))
        return L + [ei((0, vz * .12, .42), (.72, .2, .62), S1, 12)]
    bau('ta_muschel', an(schale(-1), np.array((0, .24, -.45))) + [ei((0, .26, 0), (.62, .1, .5), S3, 12), ei((0, .1, -.55), (.3, .16, .16), S2, 8)])
    bau('ta_deckel', schale(1) + [ei((0, .0, .42), (.62, .08, .52), S3, 10)])
    bau('ta_s0', [kugel((0, .3, 0), .29, (255, 246, 252), 1, 12), kugel((-.1, .42, .14), .08, (255, 255, 255), 1, 6)])
    bau('ta_s1', [scheibe(0, .07, .22, .16, GO, None, 12), scheibe(.07, .2, .055, .06, GD, None, 8), scheibe(.27, .14, .12, .25, GO, None, 12), scheibe(.41, .2, .25, .28, GO, (180, 110, 60), 12)] + [kugel((math.cos(w) * .26, .5, math.sin(w) * .26), .05, f, 1, 6) for w, f in ((.5, ROT), (1.6, (96, 190, 240)), (2.7, (130, 214, 120)), (3.8, ROT), (4.9, (96, 190, 240)), (6.0, (130, 214, 120)))])
    bau('ta_s2', [an(rx([scheibe(-.025, .05, .15, .15, GO if q % 2 else GD, (255, 230, 140), 10)], .3 * r.random()), np.array((math.cos(q * 2.4) * .05 * (q % 5), .04 + .05 * (q // 3), math.sin(q * 2.4) * .06 * (q % 5))))[0] for q in range(13)] + [ei((0, .06, 0), (.34, .1, .3), GD, 10)])
    # Der Korb hängt an einem Tau, das nach oben ins Licht führt. Boden bei y 0
    KO, KD = (226, 180, 110), (186, 138, 80)
    L = [scheibe(0, .1, 1.0, 1.04, KD, None, 18)] + [scheibe(.1 + .16 * q, .16, 1.04 + .05 * q, 1.09 + .05 * q, KO if q % 2 else KD, KD, 18) for q in range(4)] + ring((0, .78, 0), 1.24, .09, H2, 20) + ring((0, .42, 0), 1.18, .045, WE, 20)
    L += [ast((math.cos(w) * 1.2, .8, math.sin(w) * 1.2), (0, 2.7, 0), .035, .035, (240, 224, 186), 5) for w in (q * 1.571 + .785 for q in range(4))] + [ast((0, 2.7, 0), (0, 9, 0), .05, .05, (240, 224, 186), 6), kugel((0, 2.72, 0), .13, GO, 1, 8)]
    bau('ta_korb', L)
    # Qualle: leuchtende Glocke mit Gesicht, Fransen schwingen beim Strecken mit
    Q1, Q2, Q3 = (255, 166, 214), (255, 206, 234), (200, 140, 236)
    L = [ei((0, .62, 0), (.52, .42, .52), Q1, 14), ei((0, .5, 0), (.56, .16, .56), Q2, 14), ei((.16, .92, .1), (.12, .06, .1), WE, 7)] + augen(.17, .62, .45, .1) + mund(.47, .55, .1)
    for q in range(8):
        w = q * .7854 + .2; o = np.array((math.cos(w) * .38, .46, math.sin(w) * .38)); b = o + (.06 * math.cos(w * 3), -.32, .06 * math.sin(w * 2)); L += [ast(o, b, .06, .05, Q3 if q % 2 else Q2, 5), ast(b, b + (-.07 * math.cos(w * 3), -.3, -.05), .05, .025, Q3 if q % 2 else Q2, 5)]
    bau('ta_qualle', L)
    # Blasenloch im Sand, Korallen, Seegras
    ST = ((150, 146, 172), (126, 120, 150), (176, 172, 194))
    bau('ta_loch', [ei((math.cos(w) * .55, .1, math.sin(w) * .55), (.28, .2 + .1 * r.random(), .26), ST[q % 3], 8) for q in range(8) for w in (q * .7854 + .1,)] + [scheibe(.0, .1, .42, .4, DU, (70, 110, 160), 14)])
    def koralle(f, h, o, w, d, n):
        q = np.array(o, float); e = q + np.array((math.sin(w) * math.cos(d), 1.2, math.sin(w) * math.sin(d))) * h; L = [ast(q, e, .05 + .05 * n, .035 + .05 * n, f[n % len(f)], 6)]
        if n: L += [t for k in range(2 + (n > 1)) for t in koralle(f, h * .72, e - (e - q) * .2 * k, w * .6 + .5, d + k * 2.2 + r.random(), n - 1)]
        else: L.append(kugel(e, .065, WE, 1, 5))
        return L
    bau('koralle', [ei((0, .08, 0), (.36, .2, .34), ST[1], 8)] + koralle(((255, 122, 122), (255, 150, 132), (240, 96, 112)), .52, (0, .1, 0), .1, .4, 2))
    bau('koralle2', [ei((0, .06, 0), (.5, .16, .42), ST[0], 8)] + [t for x, z, h, k in ((-.22, .02, .7, 1.0), (.2, -.08, .95, 1.1), (.05, .26, .45, .9), (.38, .2, .4, .7)) for t in (scheibe(.05, h, .13 * k, .17 * k, (255, 196, 92), (150, 92, 60), 9, 1, (x, 0, z)), *an(ring((0, 0, 0), .17 * k, .045, (255, 220, 140), 9), np.array((x, h + .05, z))))])
    L = []
    for k in range(7):
        w = k * .9 + r.random() * .3; a = r.uniform(.04, .26); h = r.uniform(.9, 1.7); o = np.array((math.cos(w) * a, 0, math.sin(w) * a)); f = ((64, 168, 120), (104, 204, 128), (48, 140, 112))[k % 3]; b = np.array((math.cos(k * 1.3), 0, math.sin(k * 1.3))) * .1; n = np.array((-b[2], .2, b[0])); n /= np.linalg.norm(n); z = [o + np.array((.1 * math.sin(q * 1.6 + k), h * q / 3, .07 * math.cos(q * 1.4 + k))) for q in range(4)]
        for q in range(3):
            u, v = (1, .95, .7, .05)[q], (1, .95, .7, .05)[q + 1]; e = [z[q] - b * u, z[q] + b * u, z[q + 1] + b * v, z[q + 1] - b * v]
            for hoch in (1, -1): L.append(([e[i] for i in ((0, 1, 2, 0, 2, 3) if hoch > 0 else (0, 2, 1, 0, 3, 2))], [n * -hoch] * 6, [f + (255,)] * 6))
    bau('seegras', L)
    # Die Linse des Leuchtturms: dickes Glas im goldenen Reifen, steht aufrecht
    L = [ei((0, .72, 0), (.5, .5, .2), (156, 220, 255), 16), ei((0, .72, .06), (.32, .32, .17), (206, 242, 255), 12), ei((-.14, .9, .18), (.1, .07, .05), WE, 7)] + ring((0, .72, 0), .54, .075, GO, 20, 'z') + [scheibe(0, .1, .34, .26, GD, GO, 14), scheibe(.1, .1, .12, .1, GO, None, 10)] + [ast((math.cos(w) * .58, .72 + math.sin(w) * .58, 0), (math.cos(w) * .8, .72 + math.sin(w) * .8, 0), .05, .02, GO, 5) for w in (q * .7854 for q in range(8)) if math.sin(w) > -.9]
    bau('linse', L)

def einsiedler_ziel(bau, kasten, ast, ei, kugel, bogen):
    """Was an seinen Häusern kaputtgeht: Vorhängeschloss (Mitte im Nullpunkt), Risse in der Kanne, Löcher im Schiff."""
    ST, S2, DU, GO, HO = (170, 178, 204), (214, 220, 238), (44, 34, 58), (226, 168, 62), (238, 200, 146)
    bau('es_schloss', [kasten((0, 0, 0), (.36, .31, .15), ST), kasten((0, .27, 0), (.39, .06, .18), GO), kasten((0, -.27, 0), (.39, .06, .18), GO), kugel((0, .05, .16), .09, DU, 1, 8), ast((0, .02, .17), (0, -.15, .17), .045, .06, DU, 6), ei((-.18, .13, .15), (.07, .05, .02), S2, 6)]
        + bogen([(-.22, .3, 0), (-.23, .56, 0), (-.12, .74, 0), (.12, .74, 0), (.23, .56, 0), (.22, .3, 0)], (.075,) * 6, S2, 8))
    def auf(w, h, k=1.015):  # Punkt auf der Kanne: Winkel rundum, Höhe von 0 (Bauch) bis 1 (oben)
        r = math.cos(h * math.pi / 2); return (math.sin(w) * 1.42 * r * k, 1.32 + 1.22 * math.sin(h * math.pi / 2) * k, -.62 + math.cos(w) * 1.24 * r * k)
    for nr, start in ((1, .9), (2, 2.0)):
        L = []
        for s in range(3):
            w = start + s * 2.1; P = [auf(w + d, h) for d, h in ((0, .74), (.16, .58), (-.1, .42), (.14, .24), (-.04, .06), (.1, -.14))]
            L += bogen(P, (.03, .075, .08, .07, .055, .02), DU, 4) + bogen([P[2], auf(w - .32, .36), auf(w - .42, .2)], (.06, .045, .015), DU, 4) + bogen([P[3], auf(w + .36, .16), auf(w + .44, -.02)], (.055, .04, .015), DU, 4)
        bau(f'es_risse_{nr}', L)
    for nr, v in ((1, 1), (2, -1)):
        L = [ei((v * .62, 1.8, -1.75), (.44, .07, .42), DU, 12), ei((v * 1.42, 1.2, -1.3), (.14, .3, .36), DU, 10)]
        for w in range(7): L += [ast((v * .62 + math.cos(w * .9) * .5, 1.82, -1.75 + math.sin(w * .9) * .48), (v * .62 + math.cos(w * .9 + .3) * .3, 1.98 + .1 * (w % 2), -1.75 + math.sin(w * .9 + .3) * .28), .07, .02, HO, 5)]
        for w in range(6): L += [ast((v * 1.5, 1.2 + math.sin(w * 1.05) * .34, -1.3 + math.cos(w * 1.05) * .42), (v * 1.68, 1.2 + math.sin(w * 1.05 + .3) * .16, -1.3 + math.cos(w * 1.05 + .3) * .2), .06, .02, HO, 5)]
        bau(f'es_loch_{nr}', L)

def einsiedler():
    """5-5: der Einsiedlerkrebs mit seinen drei Häusern, die Krebskinder und alles für die Sandburg"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    def ry(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c + p[2] * s_, p[1], -p[0] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def ring(m, R, d, f, n=16, achse='y'):
        o = (lambda w: (math.cos(w) * R, 0, math.sin(w) * R)) if achse == 'y' else (lambda w: (math.cos(w) * R, math.sin(w) * R, 0))
        return an([tuple(x[:36] for x in ast(o(w), o(w + 6.2832 / n), d, d, f, 6)) for w in (q * 6.2832 / n for q in range(n))], np.array(m, float))
    def flach(P, f, n=(0, 1., 0)): return [([np.array(P[i], float) for i in z], [np.array(n)] * len(z), [f + (255,)] * len(z)) for k in range(1, len(P) - 1) for z in ((0, k, k + 1), (0, k + 1, k))]
    def bogen(P, r, f, n=7): return [ast(a, b, ra, rb, f, n) for a, b, ra, rb in zip(P, P[1:], r, r[1:])]
    import random; r = random.Random(55)
    K1, K2, K3, K4 = (242, 112, 74), (255, 164, 112), (196, 66, 62), (255, 220, 178)
    H1, H2, H3, H4 = (178, 126, 84), (214, 166, 112), (128, 88, 62), (232, 192, 140)
    GO, GD, ROT, WE, DU, EI, E3 = (255, 206, 92), (226, 168, 62), (232, 92, 88), (255, 250, 238), (52, 40, 66), (92, 92, 122), (46, 42, 62)
    S1, S2, S3, S4 = (226, 182, 112), (246, 214, 150), (192, 146, 86), (170, 124, 72)  # nasser Sand, dunkler als der Strand
    # Der Krebs selbst: rundes Vorderteil mit Bäckchen und Stielaugen, Fühler. Beine und Scheren sind eigene Teile
    L = [ei((0, .92, .42), (.98, .74, .86), K1, 18), ei((0, .66, .62), (.84, .5, .78), K4, 16), ei((0, 1.42, .3), (.62, .3, .5), K2, 12)]
    L += [ei((x, 1.46 - .3 * abs(x), z), (.13, .07, .12), K3, 7) for x, z in ((-.5, .2), (.52, .1), (0, .02), (-.24, -.12), (.3, -.2))] + [ei((v * .62, .86, 1.12), (.15, .1, .07), (255, 150, 140), 8) for v in (-1, 1)]
    L += [ast((v * .3, 1.3, .8), (v * .38, 1.98, .98), .12, .1, K1, 7) for v in (-1, 1)] + an(augen(.38, 2.12, 1.04, .27), np.zeros(3)) + mund(1.08, 1.33, .24)
    L += [t for v in (-1, 1) for t in bogen([(v * .16, 1.3, 1.05), (v * .5, 1.62, 1.5), (v * .95, 1.56, 1.85), (v * 1.35, 1.2, 1.95)], (.05, .04, .03, .02), K3, 5)]
    bau('es_krebs', L)
    bau('es_brauen', [ast((v * .1, 2.36, 1.24), (v * .62, 2.62, 1.12), .07, .07, K3, 6) for v in (-1, 1)])
    bau('es_lider', [ei((v * .38, 2.17, 1.07), (.3, .27, .23), K1, 10) for v in (-1, 1)])
    for nr in range(2):  # je drei Beine, die im Wechsel laufen
        L = []
        for k in range(3):
            v = 1 if (k + nr) % 2 else -1; z = .62 - .46 * k; a, b, c = (v * .7, .74, z), (v * 1.42, .98 - .06 * k, z + .22 - .22 * k), (v * 1.72, .04, z + .3 - .3 * k)
            L += [ast(a, b, .17, .13, K1, 7), ast(b, c, .13, .06, K3, 7), kugel(b, .15, K2, 1, 7)]
        bau(f'es_beine_{nr}', L)
    # Schere: Gelenk im Nullpunkt, zeigt nach +z. Der obere Finger geht einzeln auf und zu
    bau('es_schere', [ast((0, 0, 0), (0, .06, .46), .17, .15, K3, 8), ei((0, .1, .98), (.42, .3, .56), K1, 14), ei((0, .24, .92), (.3, .2, .4), K2, 10), ei((0, -.04, 1.62), (.2, .13, .42), K1, 9)] + [kugel((x, .07, 1.42 + .2 * q), .06, WE, 1, 5) for q in range(3) for x in (-.06, .08)])
    bau('es_zange', [ei((0, .1, .42), (.24, .17, .52), K2, 10), ei((0, .06, .84), (.13, .12, .22), K1, 8)] + [kugel((x, -.05, .3 + .2 * q), .06, WE, 1, 5) for q in range(3) for x in (-.06, .08)])
    # Ohne Haus: rosa Ringelschwanz
    RO, R2 = (255, 176, 164), (255, 206, 192)
    bau('es_schwanz', [ei((0, .82, -.42), (.7, .56, .5), RO, 12), ei((.02, .74, -.92), (.56, .46, .42), R2, 11), ei((.1, .68, -1.34), (.43, .37, .36), RO, 10), ei((.28, .66, -1.66), (.31, .28, .27), R2, 9), ei((.52, .68, -1.78), (.2, .19, .18), RO, 8)])
    # Haus 1: dicke Teekanne, liegt schräg, hinten der Henkel, oben die Tülle
    PO, P2, BL = (150, 206, 226), (232, 246, 250), (76, 130, 190)
    L = [scheibe(0, .3, .82, .7, BL, None, 16, 1, (0, 0, -.62)), ei((0, 1.32, -.62), (1.42, 1.22, 1.24), PO, 22), ei((0, 1.32, -.62), (1.445, .3, 1.265), P2, 22)] + ring((0, 2.42, -.62), .62, .1, BL, 16) + [ei((0, 2.44, -.62), (.62, .24, .6), P2, 14), kugel((0, 2.78, -.62), .19, GO, 1, 9)]
    L += bogen([(0, 1.9, -1.72), (0, 2.16, -2.3), (0, 1.7, -2.66), (0, 1.0, -2.46), (0, .72, -1.7)], (.17, .16, .16, .16, .15), BL, 8)
    for v in (1,): L += bogen([(v * 1.2, 1.3, -.5), (v * 1.78, 1.72, -.34), (v * 1.98, 2.3, -.2)], (.36, .24, .17), PO, 9) + ring((v * 2.0, 2.36, -.18), .17, .055, GO, 10)
    for w in (math.pi * q / 4 + .4 for q in range(8)):  # aufgemalte Blümchen
        m = np.array((math.sin(w) * 1.43, 1.32, -.62 + math.cos(w) * 1.25))
        if m[2] < .3: L += [ei(m, (.12, .12, .12), GO, 6)] + [ei(m + (math.cos(w) * .17 * math.cos(u), .17 * math.sin(u), -math.sin(w) * .17 * math.cos(u)), (.1, .1, .1), BL, 6) for u in (0, 1.57, 3.14, 4.71)]
    L += [ei((-.6, 2.08, .02), (.26, .12, .12), WE, 7)]
    bau('es_kanne', L)
    # Haus 2: Schatztruhe mit Goldbändern. Der Deckel (Scharnier im Nullpunkt, hinten) klappt
    L = [kasten((0, .72, -.7), (1.42, .72, 1.06), H1), kasten((0, .16, -.7), (1.48, .12, 1.12), H3)] + [kasten((x, .74, -.7), (.12, .75, 1.1), GD) for x in (-.96, .96)] + [kasten((v * 1.44, .72, -.7), (.05, .74, .09), GO) for v in (-1, 1)]
    L += [kasten((0, y, .37), (1.36, .025, .02), H3) for y in (.5, .92)] + [kasten((v * 1.42, .72, z), (.09, .74, .09), GO) for v in (-1, 1) for z in (.32, -1.72)] + [ei((x, 1.42, z), (.28, .2, .28), GO, 9) for x, z in ((-.8, -.4), (-.3, -1.1), (.4, -.9), (.85, -.5), (0, -.5))]
    bau('es_truhe', L)
    n = 8; L = []
    for q in range(n):  # gewölbter Deckel aus Latten
        a, b = math.pi * q / n, math.pi * (q + 1) / n; pt = lambda w, x: (x, math.sin(w) * .74, 1.06 - math.cos(w) * 1.08); no = np.array((0, math.sin((a + b) / 2), -math.cos((a + b) / 2)))
        for x0, x1, f, u in ((-1.44, 1.44, (H1, H2)[q % 2], 1), (-1.1, -.82, GD, 1.03), (.82, 1.1, GD, 1.03), (-1.52, -1.36, GO, 1.04), (1.36, 1.52, GO, 1.04)):
            L += flach([(p[0], p[1] * u, 1.06 + (p[2] - 1.06) * u) for p in (pt(a, x0), pt(a, x1), pt(b, x1), pt(b, x0))], f, no)
        for v in (-1, 1): L += flach([(v * 1.44, 0, 1.06), pt(a, v * 1.44), pt(b, v * 1.44)], H1, (float(v), 0, 0))
    L += [kasten((0, .04, 2.18), (.24, .26, .08), GO), kugel((0, .0, 2.28), .08, DU, 1, 6)] + flach([(-1.44, 0, -.02), (1.44, 0, -.02), (1.44, 0, 2.14), (-1.44, 0, 2.14)], H3, (0, -1., 0))
    bau('es_deckel', L)
    # Haus 3: Heck eines kleinen Schiffs mit Mast, Segelfetzen und je zwei Kanonen
    L = []
    for q in range(7):  # Rumpf aus Spanten, hinten breit und hoch, vorn (beim Krebs) offen
        z0, z1 = .2 - .42 * q, .2 - .42 * (q + 1); b0, b1 = 1.12 + .09 * q, 1.12 + .09 * (q + 1); h0, h1 = 1.35 + .07 * q, 1.35 + .07 * (q + 1); f = (H1, H2)[q % 2]
        for v in (-1, 1):
            for (y0, k0), (y1, k1), g in (((0, .62), (.5, .95), H3), ((.5, .95), (1, 1.05), f), ((1, 1.05), (1.18, 1.05), ROT)): L += flach([(v * b0 * k0, .12 + h0 * y0, z0), (v * b1 * k0, .12 + h1 * y0, z1), (v * b1 * k1, .12 + h1 * y1, z1), (v * b0 * k1, .12 + h0 * y1, z0)], g, (float(v), .1, 0))
        L += flach([(-b0, .1 + h0, z0), (b0, .1 + h0, z0), (b1, .1 + h1, z1), (-b1, .1 + h1, z1)], (H2, H4)[q % 2]) + [ast((v * b0 * 1.05, .14 + h0 * 1.18, z0), (v * b1 * 1.05, .14 + h1 * 1.18, z1), .09, .09, H4, 6) for v in (-1, 1)]
    L += flach([(-.69, .12, .2), (.69, .12, .2), (1.06, .8, .2), (1.18, 1.72, .2), (-1.18, 1.72, .2), (-1.06, .8, .2)], H1, (0, 0, 1.)) + [kasten((0, 1.5, .24), (1.14, .09, .05), H4)]
    L += [kasten((0, 1.12, -2.72), (1.62, 1.12, .1), H1), kasten((0, 2.18, -2.72), (1.76, .12, .16), GO), kasten((0, 1.3, -2.83), (1.2, .1, .05), GD)] + [kasten((v * .7, 1.68, -2.84), (.34, .28, .04), (255, 232, 140)) for v in (-1, 1)] + [kugel((v * 1.7, 2.42, -2.72), .2, (255, 226, 130), 1.1, 9) for v in (-1, 1)]
    L += [ast((0, 1.5, -1.2), (.12, 4.1, -1.3), .15, .09, H3, 8), kugel((.12, 4.2, -1.3), .15, GO, 1, 8), ast((-1.05, 3.4, -1.18), (1.3, 3.55, -1.18), .07, .07, H1, 6)]
    L += flach([(-.98, 3.38, -1.12), (1.2, 3.52, -1.12), (1.14, 2.5, -.96), (.72, 2.74, -.96), (.3, 2.3, -.92), (-.2, 2.62, -.94), (-.9, 2.36, -.98)], WE, (0, .2, 1.)) + flach([(-.98, 2.98, -1.0), (1.17, 3.08, -1.0), (1.15, 2.84, -.97), (-.95, 2.72, -.97)], ROT, (0, .2, 1.)) + flach([(.12, 4.05, -1.3), (.12, 3.6, -1.3), (-.85, 3.86, -1.3)], ROT, (0, 0, 1.))
    for v in (-1, 1):
        for z in (-.75, -1.85): L += [scheibe(1.0, .95, .2, .17, EI, E3, 10, 0, (0, .98, z)) if v > 0 else scheibe(-1.95, .95, .17, .2, EI, EI, 10, 0, (0, .98, z)), scheibe(v * 1.9 - .06, .12, .24, .24, GD, E3, 10, 0, (0, .98, z))]
    bau('es_schiff', L)
    # Anker (Ring im Nullpunkt, zeigt nach +z) und ein Kettenglied
    bau('es_anker', ring((0, 0, 0), .2, .07, EI, 10) + [ast((0, 0, .2), (0, 0, 1.3), .1, .1, EI, 7), ast((-.42, 0, .42), (.42, 0, .42), .08, .08, GD, 6)] + bogen([(-.66, 0, .78), (-.42, 0, 1.2), (0, 0, 1.36), (.42, 0, 1.2), (.66, 0, .78)], (.05, .11, .13, .11, .05), EI, 7) + [ei((v * .66, 0, .76), (.16, .08, .16), E3, 7) for v in (-1, 1)])
    bau('es_glied', [ei((0, .0, 0), (.09, .07, .17), EI, 7)])
    einsiedler_ziel(bau, kasten, ast, ei, kugel, bogen)
    # Krebskind: winzig, große Augen, kein Haus
    bau('es_kind', [ei((0, .26, 0), (.3, .22, .24), (255, 150, 130), 12), ei((0, .2, .06), (.24, .14, .2), K4, 10), ei((.0, .22, -.26), (.17, .14, .15), RO, 8)] + [ast((v * .1, .4, .1), (v * .13, .56, .15), .04, .035, (255, 150, 130), 5) for v in (-1, 1)] + augen(.135, .62, .17, .11) + mund(.27, .235, .07) + [t for v in (-1, 1) for t in (ei((v * .36, .24, .2), (.12, .09, .15), K1, 7), ast((v * .24, .16, .02), (v * .44, .02, .06), .035, .02, K3, 4), ast((v * .22, .16, -.1), (v * .4, .02, -.16), .035, .02, K3, 4))])
    # Nest: Muscheln im Kreis, Seegras in der Mitte
    L = [scheibe(.0, .05, 1.75, 1.6, S3, (178, 214, 160), 18)] + [ei((math.cos(w) * .7 * u, .06, math.sin(w) * .6 * u), (.5, .05, .4), ((146, 198, 138), (120, 178, 124))[q % 2], 8) for q, (w, u) in enumerate(((.3, 1), (1.7, .9), (3.0, 1), (4.4, .9), (5.5, .8), (0, 0)))]
    for q in range(11):
        w = q * .5712; m = np.array((math.sin(w) * 1.72, .1, math.cos(w) * 1.55)); f, g = (((255, 196, 206), (240, 150, 172)), ((255, 236, 206), (232, 190, 140)), ((206, 214, 255), (156, 164, 226)))[q % 3]
        L += [ei(m + (0, .06, 0), (.3, .2, .24), f, 9)] + [ast(m + (0, .28, 0), m + (math.cos(w) * .24 * u, .06, .2 * math.cos(u * 2)), .035, .03, g, 4) for u in (-1, 0, 1)]
    bau('es_nest', L)
    # Der Wall: ein Stück ist 3,4 m breit. Drei Höhen, die dritte mit Zinnen und Muscheln. Dazu Muschelband (festgeklopft) und Rest
    def lage_(y, h, b0, b1, t0, t1, f, dk):
        P = [(-b0, y, -t0), (b0, y, -t0), (b0, y, t0), (-b0, y, t0)]; Q = [(-b1, y + h, -t1), (b1, y + h, -t1), (b1, y + h, t1), (-b1, y + h, t1)]
        return [x for i in range(4) for x in flach([P[i], P[(i + 1) % 4], Q[(i + 1) % 4], Q[i]], f, ((0, .3, -1.), (1., .3, 0), (0, .3, 1.), (-1., .3, 0))[i])] + flach(Q, dk)
    tuerme = lambda h, hoch: [t for v in (-1, 1) for t in (scheibe(0, h, .5, .42, S1, S2, 12, 1, (v * 1.42, 0, 0)), *( [scheibe(h, .3, .3, .02, S3, None, 10, 1, (v * 1.42, 0, 0))] if hoch else []))]
    streif = lambda y, t: [kasten((0, y, t), (1.3, .03, .02), S3), kasten((0, y, -t), (1.3, .03, .02), S3)]
    klecks = lambda n, h, t: [ei((r.uniform(-1.5, 1.5), .04, v * r.uniform(t, t + .16)), (r.uniform(.12, .26), .1, .12), (S1, S3)[q % 2], 6) for q in range(n) for v in (1, -1)]
    bau('wl_1', lage_(0, .5, 1.7, 1.66, .62, .5, S1, S2) + streif(.3, .57) + klecks(4, .5, .56))
    bau('wl_2', lage_(0, .55, 1.7, 1.68, .66, .56, S1, S2) + lage_(.55, .5, 1.6, 1.56, .5, .42, S2, S2) + streif(.3, .62) + streif(.82, .47) + klecks(4, .5, .62) + [scheibe(1.03, .12, .16, .13, S1, S2, 8, 1, (x, 0, 0)) for x in (-1.1, -.37, .37, 1.1)])
    L = lage_(0, .55, 1.7, 1.68, .7, .58, S1, S2) + lage_(.55, .5, 1.66, 1.62, .54, .46, S2, S2) + lage_(1.05, .45, 1.55, 1.52, .42, .38, S1, S2) + streif(.3, .66) + streif(.82, .51) + klecks(4, .5, .66) + tuerme(1.72, True)
    L += [kasten((x, 1.62, 0), (.17, .15, .3), S2) for x in (-.8, -.27, .27, .8)] + [ast((0, 1.6, 0), (0, 2.35, 0), .035, .03, H3, 5)] + flach([(0, 2.34, 0), (0, 2.02, 0), (.5, 2.18, 0)], ROT, (0, 0, 1.)) + [ei((x, 1.28, .43), (.13, .11, .06), f, 7) for x, f in ((-.7, (255, 196, 206)), (0, (206, 214, 255)), (.7, (255, 236, 206)))]
    bau('wl_3', L)
    bau('wl_band', [t for q in range(9) for x in (-1.52 + .38 * q,) for t in (ei((x, .34, .66), (.15, .13, .07), ((255, 186, 200), (255, 244, 220), (186, 200, 255))[q % 3], 7),)] + [kasten((0, .16, .64), (1.66, .05, .06), S4)])
    bau('wl_rest', [ei((x, .02, z), (g, .1, g * .7), (S1, S3)[q % 2], 7) for q, (x, z, g) in enumerate(((-1.3, .1, .3), (-.7, -.1, .36), (0, .08, .3), (.6, -.06, .38), (1.25, .05, .3)))])
    # Sandhaufen mit Schaufel, Eimer voll Sand
    bau('wl_haufen', [ei((0, .1, 0), (1.35, .72, 1.1), S1, 14), ei((.5, .1, .4), (.8, .42, .66), S2, 11), ei((-.66, .06, .3), (.66, .36, .6), S3, 10), ei((-.1, .72, -.1), (.4, .2, .36), S2, 9)] + [ast((.62, .5, -.1), (1.02, 1.55, -.34), .055, .05, H2, 6), ast((.86, 1.6, -.36), (1.2, 1.55, -.34), .07, .07, ROT, 6), kasten((.55, .36, -.06), (.2, .22, .06), (110, 170, 230), .3)])
    bau('wl_eimer', [scheibe(0, .42, .2, .29, ROT, S2, 12), scheibe(.36, .07, .31, .31, WE, S2, 12), ei((0, .45, 0), (.26, .14, .26), S2, 9), kugel((0, .22, .25), .07, GO, .8, 7)] + bogen([(-.3, .42, 0), (-.22, .7, 0), (0, .8, 0), (.22, .7, 0), (.3, .42, 0)], (.028,) * 5, WE, 4))
    # Schluss: ein Haus aus Sand und Muscheln, das ihm wirklich passt
    L = [ei((0, 1.0, -.72), (1.5, 1.05, 1.24), S1, 18)] + [scheibe(.6, 1.5, .5, .42, S2, S1, 12, 1, (x, 0, z)) for x, z in ((-.95, -.9), (.95, -.9))] + [scheibe(1.3, 1.5, .62, .5, S1, S2, 14, 1, (0, 0, -.95))] + [scheibe(y, .62, .56 * g, .02, f, None, 12, 1, (x, 0, z)) for x, z, y, g, f in ((-.95, -.9, 2.1, 1, (255, 150, 160)), (.95, -.9, 2.1, 1, (150, 176, 250)), (0, -.95, 2.8, 1.2, (255, 206, 110)))]
    L += [ast((0, 3.4, -.95), (0, 4.2, -.95), .04, .035, H3, 5)] + flach([(0, 4.18, -.95), (0, 3.76, -.95), (.68, 3.98, -.95)], ROT, (0, 0, 1.)) + [kasten((x, 2.86, z), (.13, .12, .13), S2) for x, z in ((-.42, -.6), (.42, -.6), (-.42, -1.3), (.42, -1.3))]
    for q in range(9):
        w = -2.5 + q * .625; m = np.array((math.sin(w) * 1.44, .62 + .16 * (q % 2), -.72 - math.cos(w) * 1.2)); L.append(ei(m, (.22, .19, .22), ((255, 186, 200), (255, 244, 220), (186, 200, 255))[q % 3], 8))
    L += ring((0, .98, .3), .9, .13, S3, 18, 'z') + [ei((math.cos(w) * .92, .98 + math.sin(w) * .92, .42), (.14, .14, .09), ((255, 186, 200), (255, 244, 220), (186, 200, 255))[q % 3], 7) for q in range(9) for w in (.1 + q * .37,)]
    bau('es_burg', L)
    # Klangstein 5: das Akkordeon
    L = [kasten((v * .62, .5, 0), (.16, .46, .3), ROT) for v in (-1, 1)] + [kasten((v * .62, y, 0), (.19, .05, .33), GO) for v in (-1, 1) for y in (.06, .94)] + [kasten((-.46 + .115 * q + .0, .5, 0), (.05, .4 - .05 * (q % 2), .27 - .04 * (q % 2)), (WE, (70, 56, 96))[q % 2]) for q in range(9)]
    L += [kasten((.62, .22 + .095 * q, .33), (.12, .04, .03), WE) for q in range(7)] + [kugel((-.62 + .09 * (q % 3 - 1), .24 + .17 * (q // 3), .31), .04, WE, 1, 5) for q in range(12)] + [ei((v * .62, 1.03, 0), (.12, .05, .16), GD, 7) for v in (-1, 1)]
    bau('es_akkordeon', L)

def glut():
    """Welt 6, der Glutberg: Dampfschlot, Magmurmel, Glutkäfer, Grubenmäuse, Geröll, Loren und die Kulisse"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    def ry(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c + p[2] * s_, p[1], -p[0] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def rz(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c - p[1] * s_, p[0] * s_ + p[1] * c, p[2])); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def flach(P, f, n=(0, 1., 0)): return [([np.array(P[i], float) for i in z], [np.array(n)] * len(z), [f + (255,)] * len(z)) for k in range(1, len(P) - 1) for z in ((0, k, k + 1), (0, k + 1, k))]
    import random; r = random.Random(66)
    def kante(m, g, f, k, n=7):  # kantiger Brocken: Flächen statt Rundung
        z = np.random.default_rng(k); P, _, _ = kugel((0, 0, 0), 1, f, 1, n); q = {}; P = [np.array(p) * q.setdefault(tuple(np.round(p, 3)), z.uniform(.82, 1.12)) * g + m for p in P]; N, C = [], []
        for i in range(0, len(P), 3):
            nn = np.cross(P[i + 1] - P[i], P[i + 2] - P[i]); l = np.linalg.norm(nn); nn = nn / l if l > 1e-9 else np.array((0, 1., 0)); mitte = (P[i] + P[i + 1] + P[i + 2]) / 3 - m; nn = nn if nn @ mitte > 0 else -nn
            h = .84 + .22 * max(0, nn[1]) + .06 * (z.random() - .5); N += [nn] * 3; C += [tuple(int(min(255, c * h)) for c in f) + (255,)] * 3
        return P, N, C
    def saeule(x, z, h, r_, f, o, w=0): return ry([scheibe(0, h, r_ * 1.04, r_, f, o, 6)], w) and an(ry([scheibe(0, h, r_ * 1.04, r_, f, o, 6)], w), np.array((x, 0, z)))
    B1, B2, B3, B4 = (112, 92, 112), (88, 72, 94), (142, 118, 132), (170, 142, 146)  # Basalt
    G1, G2, G3, G4 = (255, 128, 48), (255, 186, 70), (255, 232, 140), (232, 78, 44)  # Glut
    H1, H2, H3, H4 = (178, 126, 84), (214, 166, 112), (128, 88, 62), (232, 192, 140)
    E1, E2, E3 = (126, 132, 158), (170, 178, 204), (84, 88, 116)
    GO, GD, WE, DU, RO = (255, 206, 92), (226, 168, 62), (255, 250, 238), (52, 40, 66), (232, 92, 88)
    # Dampfschlot: Steinring, innen Glut
    L = [kante(np.array((math.sin(w) * 1.12, .06, math.cos(w) * 1.12)), np.array((.3, .2 + .05 * (q % 2), .26)), (B1, B3, B2)[q % 3], q) for q in range(12) for w in (q * .5236 + .1,)]
    L += [scheibe(.0, .07, 1.05, .98, B2, B2, 20), scheibe(.03, .05, .84, .84, G4, G4, 20), scheibe(.05, .04, .66, .66, G1, G1, 18), scheibe(.07, .03, .42, .42, G2, G2, 16)] + [scheibe(.03, .075, a, a * .9, B2, B1, 9, 1, (x, 0, z)) for a, x, z in ((.16, .38, .3), (.13, -.42, .22), (.15, .06, -.46))]
    bau('gl_schlot', L)
    # Magmurmel: ein dicker Tropfen mit Kruste als Mütze
    L = [ei((0, .52, 0), (.62, .54, .6), G1, 14), ei((0, .24, .05), (.66, .25, .64), G2, 14), ei((0, .96, -.04), (.2, .2, .2), G1, 9), kugel((.02, 1.14, -.06), .1, G2, 1, 7)]
    L += [kante(np.array(m), np.array(g), f, k, 6) for k, (m, g, f) in enumerate((((-.3, .9, -.1), (.24, .1, .22), B2), ((.28, .88, -.16), (.22, .1, .2), B1), ((0, .92, -.36), (.26, .12, .2), B2), ((-.56, .55, -.2), (.12, .2, .2), B1), ((.57, .5, -.12), (.11, .18, .2), B2), ((.12, .5, -.58), (.26, .2, .1), B1), ((-.3, .34, -.5), (.16, .12, .12), B2)))]
    L += augen(.21, .6, .5, .15) + mund(.37, .67, .2, 'offen', (150, 40, 30)) + [ei((v * .4, .42, .5), (.09, .06, .05), (255, 214, 120), 7) for v in (-1, 1)]
    bau('gl_murmel', L)
    # Glutkäfer: runder Panzer, sechs Beine, kleine Zange. Kalt schwarz, heiß leuchtet er
    for name, p1, p2, naht in (('gl_kaefer', (74, 66, 88), (98, 88, 114), (176, 72, 58)), ('gl_kaefer_heiss', (255, 116, 40), (255, 158, 56), (255, 240, 160))):
        L = [ei((v * .13, .6, -.1), (.58, .5, .74), p1, 12) for v in (-1, 1)] + [ei((v * .3, .84, -.05), (.3, .31, .48), p2, 11) for v in (-1, 1)]
        L += [ast((0, 1.08, .42 - q * .2), (0, 1.12 - .035 * (q - 1) ** 2, .22 - q * .2), .05, .05, naht, 6) for q in range(5)]
        for v in (-1, 1): L += [ast((v * a, b, c), (v * d, e, f), .035, .03, naht, 5) for a, b, c, d, e, f in ((.3, 1.14, .12, .56, .98, .26), (.56, .98, .26, .69, .72, .12), (.3, 1.13, -.3, .56, .93, -.48), (.56, .93, -.48, .68, .66, -.42))]
        L += [ei((0, .5, .68), (.36, .3, .28), B3, 11), ei((0, .32, .7), (.28, .14, .24), B4, 9)] + augen(.17, .56, .88, .12, 'böse') + [ast((v * .16, .36, .9), (v * .25, .3, 1.12), .06, .05, B2, 6) for v in (-1, 1)] + [ast((v * .25, .3, 1.12), (v * .08, .28, 1.24), .05, .015, B2, 6) for v in (-1, 1)]
        L += [ast((v * .12, .76, .84), (v * .3, 1.06, 1.02), .025, .02, B2, 5) for v in (-1, 1)] + [kugel((v * .31, 1.09, 1.04), .06, naht, 1, 6) for v in (-1, 1)]
        for v in (-1, 1):
            for z in (.36, -.08, -.5): L += [ast((v * .45, .34, z), (v * .82, .36, z * 1.15), .07, .055, B2, 6), ast((v * .82, .36, z * 1.15), (v * .94, .03, z * 1.25), .055, .04, B1, 6)]
        bau(name, L)
    # Grubenmaus: große Ohren, Helm mit Lampe, Latzhose
    F1, F2, OH = (196, 170, 156), (240, 222, 206), (250, 176, 176)
    L = [ei((0, .3, 0), (.25, .28, .22), F1, 11), ei((0, .26, .03), (.265, .2, .225), (86, 122, 190), 11), kasten((0, .4, .2), (.12, .1, .03), (86, 122, 190))] + [ast((v * .1, .48, .19), (v * .14, .56, .06), .025, .025, (66, 98, 164), 5) for v in (-1, 1)] + [kugel((v * .08, .45, .235), .025, GO, 1, 5) for v in (-1, 1)]
    L += [ei((0, .72, .04), (.27, .24, .25), F1, 12), ei((0, .66, .24), (.14, .11, .12), F2, 9), kugel((0, .69, .37), .045, (240, 110, 120), 1, 7)] + [t for v in (-1, 1) for t in (ei((v * .29, .86, -.06), (.17, .18, .05), F1, 10), ei((v * .29, .86, -.02), (.12, .13, .04), OH, 9))]
    L += augen(.105, .76, .25, .062) + [kasten((v * .025, .585, .33), (.02, .035, .012), WE) for v in (-1, 1)] + [ast((v * .06, .66, .34), (v * .24, .68 + .04 * q, .33), .008, .006, (120, 100, 96), 4) for v in (-1, 1) for q in (-1, 1)]
    L += [ei((0, .89, .0), (.235, .15, .235), GO, 12), scheibe(.86, .03, .28, .27, GD, GD, 14, 1, (0, 0, .03)), kasten((0, .98, .0), (.03, .05, .2), GD), *an([scheibe(-.05, .08, .07, .08, E1, (255, 250, 200), 10)], np.array((0, .95, .24))), kugel((0, .95, .25), .065, (255, 248, 190), 1, 8)]
    L += [ei((v * .11, .05, .06), (.09, .06, .13), F2, 7) for v in (-1, 1)] + [ast((v * .22, .42, .05), (v * .3, .27, .16), .055, .05, F1, 6) for v in (-1, 1)] + [ast(a, b, .03, .022, OH, 5) for a, b in (((0, .12, -.2), (.08, .08, -.38)), ((.08, .08, -.38), (.02, .16, -.52)), ((.02, .16, -.52), (-.06, .28, -.56)))]
    bau('gl_maus', L)
    # Geröll quer über den Weg, 3,3 m breit
    for nr in range(2):
        L = [kante(np.array((x, y, z)), np.array(g), f, nr * 20 + k) for k, (x, y, z, g, f) in enumerate(((0, .5, .9, (.75, .62, .72), B1), (.1, .55, -.55, (.72, .68, .8), B3), (-.1, .45, -1.35, (.55, .5, .42), B2), (.35, .3, .15, (.4, .36, .4), B2), (-.4, .32, .2, (.42, .36, .42), B4), (0, 1.12, .15, (.5, .42, .55), B2 if nr else B1), (.05, .95, -.95, (.4, .34, .42), B4), (.4, .22, -1.2, (.3, .26, .3), B1), (-.45, .22, 1.35, (.3, .26, .28), B2)))]
        L += [ast((.62, .5, .5), (.7, .75, .95), .035, .03, G1, 5), ast((.7, .75, .95), (.6, .95, 1.1), .03, .02, G2, 5), ast((.72, .45, -.8), (.66, .8, -.5), .035, .025, G1, 5), ast((-.2, 1.2, .55), (.2, 1.42, .3), .03, .03, G1, 5)]
        bau(f'gl_geroell{nr + 1}', ry(L, math.pi * nr))
    bau('gl_brocken', [kante(np.array((0, 0, 0)), np.array((.62, .56, .6)), B1, 5, 8), kante(np.array((.3, .25, .2)), np.array((.3, .26, .3)), B3, 6, 6), ast((-.3, .3, .45), (.05, .1, .62), .05, .04, G1, 5), ast((.05, .1, .62), (.25, -.2, .55), .04, .03, G2, 5)])
    # Kulisse
    for nr, (S, k) in enumerate((((( 0, 0, 2.9, .52), (.8, .25, 2.1, .46), (-.76, .2, 2.4, .48), (.35, .82, 1.3, .44), (-.45, .86, 1.0, .42), (.4, -.75, 1.9, .46), (1.45, .65, .8, .4), (-1.4, .75, .6, .4)), 0), (((0, 0, 1.5, .5), (.82, .12, 1.0, .44), (-.7, .4, .8, .42), (.2, .8, .5, .4)), 1), (((0, 0, 4.6, .7), (1.05, .3, 3.6, .62), (-1.0, .4, 3.9, .64), (.4, 1.05, 2.3, .58), (-.6, 1.2, 1.6, .54), (1.75, 1.05, 1.5, .5), (.1, -1.0, 3.2, .6)), 2))):
        L = []
        for q, (x, z, h, g) in enumerate(S): L += saeule(x, z, h, g, (B1, B2, B3)[(q + k) % 3], (B3, B4, B3)[q % 3], .3 * q)
        L += [ei((x * 1.1, .04, z + g * .9), (.34, .07, .2), (255, 150, 62), 7) for x, z, h, g in S[1:4]]
        bau(('gl_fels', 'gl_stein', 'gl_turmfels')[nr], L)
    def baum(name, aeste, laub):
        L = [ast((0, 0, 0), (.08, 1.1, 0), .24, .17, (84, 64, 74), 8), ast((.08, 1.1, 0), (-.04, 2.1, .06), .17, .11, (96, 74, 82), 8)] + [ast((math.sin(w) * .2, .05, math.cos(w) * .2), (math.sin(w) * .55, .0, math.cos(w) * .55), .1, .05, (84, 64, 74), 5) for w in (.4, 1.9, 3.3, 4.8)]
        for a, b, g in aeste: L += [ast(a, b, .09, .05, (96, 74, 82), 6)] + laub(np.array(b, float), g)
        bau(name, L)
    A = (((0, 1.9, 0), (0, 2.55, 0), 1.), ((.05, 1.4, 0), (.85, 2.0, .2), .78), ((0, 1.6, 0), (-.8, 2.2, -.1), .8), ((.02, 1.5, 0), (.1, 2.05, .75), .68), ((0, 1.7, 0), (.2, 2.3, -.7), .7))
    baum('gl_baum', A, lambda b, g: [ei(b + (0, .1, 0), (.62 * g, .44 * g, .6 * g), (214, 84, 58), 9), ei(b + (.06, .3 * g, .02), (.46 * g, .3 * g, .44 * g), (246, 132, 66), 9), ei(b + (.05, .48 * g, 0), (.24 * g, .15 * g, .24 * g), (255, 190, 92), 7)])
    baum('gl_baum_kahl', A[1:] + (((-.02, 2.0, .05), (.05, 2.7, .1), .5),), lambda b, g: [ast(b, b + ((r.random() - .5) * .5, .45, (r.random() - .5) * .5), .045, .02, (96, 74, 82), 5) for _ in range(2)])
    bau('gl_kristall', [ast((x * .3, 0, z * .3), (x, h, z), .02 + g, g, f, 6) for x, z, h, g, f in ((0, 0, .95, .17, G1), (.4, .1, .6, .12, G2), (-.36, .14, .7, .13, G4), (.1, .38, .42, .1, G2), (-.12, -.36, .5, .11, G1))] + [kugel((x, h, z), g * 1.02, G3, 1.5, 6) for x, z, h, g in ((0, 0, .95, .17), (.4, .1, .6, .12), (-.36, .14, .7, .13), (.1, .38, .42, .1))] + [kante(np.array((0, .06, 0)), np.array((.5, .14, .45)), B2, 3)])
    bau('gl_gras', [ast((x, 0, z), (x * 1.9 + .04, h, z * 1.9), .05, .012, f, 5) for x, z, h, f in ((0, 0, .5, (206, 96, 74)), (.1, .04, .42, (232, 128, 84)), (-.1, .03, .44, (176, 78, 74)), (.03, .11, .36, (246, 158, 96)), (-.05, -.1, .4, (206, 96, 74)), (.13, -.08, .3, (232, 128, 84)))])
    bau('gl_pilz', [t for x, z, h, g in ((0, 0, .42, .34), (.42, .16, .26, .22), (-.32, .24, .2, .18)) for t in (ast((x, 0, z), (x, h, z), .09 * g / .3, .07 * g / .3, (250, 226, 196), 7), ei((x, h + .02, z), (g, g * .62, g), G4, 10), ei((x, h - .02, z), (g * .9, g * .16, g * .9), (255, 206, 130), 10), kugel((x + g * .3, h + g * .46, z + g * .3), g * .17, G3, .6, 6), kugel((x - g * .45, h + g * .38, z + g * .15), g * .13, G3, .6, 6), kugel((x + .02, h + g * .6, z - g * .2), g * .14, G3, .5, 6))])
    # Laterne der Grubenmäuse
    L = [ast((0, 0, 0), (0, 1.75, 0), .08, .065, H3, 7), ast((0, 1.68, 0), (.42, 1.82, 0), .05, .045, H3, 6), ast((.4, 1.8, 0), (.4, 1.62, 0), .02, .02, DU, 4), scheibe(1.55, .1, .1, .04, E3, E3, 8, 1, (.4, 0, 0)), scheibe(1.3, .25, .12, .12, (255, 240, 170), None, 8, 1, (.4, 0, 0)), scheibe(1.24, .06, .15, .15, E3, E3, 8, 1, (.4, 0, 0)), kante(np.array((0, .06, 0)), np.array((.24, .12, .22)), B2, 9)] + [ast((.4 + .12 * math.cos(w), 1.3, .12 * math.sin(w)), (.4 + .12 * math.cos(w), 1.55, .12 * math.sin(w)), .016, .016, E3, 4) for w in (.8, 2.4, 3.9, 5.5)]
    bau('gl_laterne', L)
    # Hinaufspringen: Basaltsäulen. Je Pfeil ein Sprung, bei dreien hilft nur der Dampf
    for nr, h in ((1, .95), (2, 1.75), (3, 2.9)):
        L = [scheibe(0, h - .1, 1.3, 1.2, B1, None, 8), scheibe(h - .1, .1, 1.28, 1.22, B3, B4, 16), scheibe(h, .006, .92, .92, B3, B3, 20), scheibe(h + .006, .006, .8, .8, B4, B4, 20), scheibe(h + .012, .006, .5, .5, B3, B3, 18), scheibe(h + .018, .006, .38, .38, (196, 168, 164), (196, 168, 164), 16)]
        for q in range(7):
            w = q * .8976 + .45
            if abs(math.sin(w / 2)) > .3: L += saeule(math.sin(w) * 1.2, math.cos(w) * 1.2, h * (.3 + .5 * ((q * 3) % 5) / 5), .34, (B2, B3, B1)[q % 3], B4, q)
        L += [zacken((0, .5 + k * .62 + (0 if nr == 1 else -.02), 1.24), .32, .5, .12, GO if nr < 3 else G2, 3) for k in range(nr)] + [ei((math.sin(w) * 1.3, .05, math.cos(w) * 1.3), (.3, .07, .2), G1, 7) for w in (.9, -1., 2.4)]
        bau(f'gl_podest{nr}', L)
    # Lorenfahrt: Fahrtrichtung +x
    L = [kasten((0, .62, 0), (.72, .3, .5), H1), kasten((0, .36, 0), (.6, .06, .42), H3)] + [kasten((x, .62, z), (.05, .34, .04), E3) for x in (-.66, -.0, .66) for z in (-.51, .51)] + [kasten((0, y, z), (.76, .045, .035), E1) for y in (.36, .92) for z in (-.52, .52)] + [kasten((x, y, 0), (.035, .045, .54), E1) for x in (-.75, .75) for y in (.36, .92)]
    L += [kasten((0, .905, 0), (.64, .03, .42), (96, 66, 54))] + [t for x in (-.42, .42) for z in (-.5, .5) for t in (scheibe(-.05, .1, .2, .2, E3, E3, 14, 1, (0, 0, 0)),) for t in an([([np.array((p[0], p[2], p[1])) for p in t[0]], [np.array((n[0], n[2], n[1])) for n in t[1]], t[2])], np.array((x, .2, z)))]
    L += [kugel((x, .2, z * 1.12), .06, GO, 1, 6) for x in (-.42, .42) for z in (-.5, .5)] + [ast((.78, .72, 0), (.92, .74, 0), .1, .12, E1, 8), kugel((.93, .74, 0), .11, (255, 246, 180), 1, 9)]
    bau('lr_lore', L)
    L = [kasten((0, -.02, v * .45), (1.02, .035, .05), E2) for v in (-1, 1)] + [kasten((x, -.09, 0), (.13, .05, .78), H1 if q % 2 else H3) for q, x in enumerate((-.75, -.25, .25, .75))] + [kasten((0, -.2, v * .62), (1.02, .07, .07), H3) for v in (-1, 1)]
    bau('lr_gleis', L); G6 = an(L, np.array((-2., 0, 0))) + L + an(L, np.array((2., 0, 0)))
    L = [ast((0, -.2, v * .62), (0, -2.6, v * .95), .1, .12, H3, 6) for v in (-1, 1)] + [ast((0, -.5, -.66), (0, -1.9, .84), .06, .06, H1, 5), ast((0, -.5, .66), (0, -1.9, -.84), .06, .06, H1, 5), kasten((0, -.34, 0), (.1, .08, .95), H1)]
    bau('lr_bock', L); bau('lr_lang', G6 + L)  # sechs Meter am Stück mit Stütze
    # Gleisende am Loch: nur gebrochene Schwellen und Splitter. Ein Querbalken sah wie ein Hindernis aus
    bau('lr_ende', [kasten((.04, -.13, z), (.09, .05, .17), H3 if z < 0 else H1) for z in (-.55, .42)] + [ast((.0, -.12, z), (.42, -.24 - .08 * q, z + .05), .07, .02, H2, 5) for q, z in enumerate((-.5, -.05, .4))])
    L = [kante(np.array((0, .55, 0)), np.array((.62, .7, .78)), B1, 31, 8), kante(np.array((.1, 1.05, .2)), np.array((.42, .4, .45)), B3, 32), kante(np.array((-.1, .9, -.4)), np.array((.4, .4, .36)), B2, 33), kante(np.array((-.35, .25, .5)), np.array((.34, .3, .34)), B4, 34)] + [ast((-.5, .5, .35), (-.55, .95, .1), .05, .04, G1, 5), ast((-.55, .95, .1), (-.4, 1.2, .15), .04, .03, G2, 5)]
    bau('lr_fels', L)
    # Balken über zwei Gleise: gestreift, mit Warnlampen
    L = [ast((v * .16, .9 + v * .32, -2.35), (v * -.1, .9 + v * .32, 2.35), .2, .2, H1, 8) for v in (-1, 1)]
    for k in range(6): L.append(kasten((-.02, .9, -1.95 + k * .78), (.24, .62, .2), RO if k % 2 else WE))
    L += [ast((.2, -.1, z), (0, 1.75, z), .13, .11, H3, 7) for z in (-2.2, 2.2)] + [kugel((0, 1.9, z), .19, (255, 220, 110), 1, 9) for z in (-2.2, 2.2)] + [scheibe(1.76, .06, .16, .16, E3, E3, 9, 1, (0, 0, z)) for z in (-2.2, 2.2)]
    bau('lr_balken', L)
    def stein(f, g): 
        P = [(0, .42, 0), (0, -.42, 0)] + [(math.cos(q * 1.0472) * .3, .1, math.sin(q * 1.0472) * .3) for q in range(6)]; L = []
        for q in range(6):
            for s_, t in ((0, (0, 2 + q, 2 + (q + 1) % 6)), (1, (1, 2 + (q + 1) % 6, 2 + q))):
                e = [np.array(P[i], float) for i in t]; nn = np.cross(e[1] - e[0], e[2] - e[0]); nn /= np.linalg.norm(nn); nn = nn if nn @ (sum(e) / 3) > 0 else -nn; L.append((e, [nn] * 3, [(f if (q + s_) % 2 else g) + (255,)] * 3))
        return L
    bau('lr_stein', stein((86, 214, 236), (168, 246, 255)))
    # Fledermaus: rund und frech, die Flügel sitzen extra
    V1, V2_, V3 = (142, 110, 176), (110, 84, 146), (206, 170, 226)
    bau('lr_fleder', [ei((0, 0, 0), (.32, .3, .28), V1, 11), ei((0, -.07, .14), (.22, .18, .18), V3, 9)] + augen(.12, .07, .24, .085, 'böse') + [t for v in (-1, 1) for t in (ast((v * .17, .2, 0), (v * .27, .48, -.02), .11, .03, V1, 6), ast((v * .17, .22, .04), (v * .255, .42, .03), .06, .02, (246, 170, 190), 5), kasten((v * .05, -.11, .31), (.022, .04, .015), WE), ast((v * .09, -.26, .02), (v * .1, -.38, .05), .035, .025, V2_, 5))])
    def fluegel(f, y): return [(0, y, .1), (.32, y + .1, .2), (.78, y + .06, .1), (.95, y, -.12), (.7, y, -.06), (.55, y, -.24), (.36, y, -.12), (.18, y, -.22), (0, y, -.1)]
    bau('lr_fluegel', flach(fluegel(V1, 0), V2_) + flach([(a * .88 + .04, b + .012, c * .8) for a, b, c in fluegel(V1, 0)], V1) + [ast((0, 0, .1), (.32, .1, .2), .035, .03, V3, 5), ast((.32, .1, .2), (.95, 0, -.12), .03, .015, V3, 5)])
    # Tor der Steinkammer
    L = [t for v in (-1, 1) for t in (kasten((0, 1.9, v * 6.6), (.4, 2.1, .4), H3), kasten((0, 3.9, v * 6.6), (.5, .18, .5), H1), kasten((0, .1, v * 6.6), (.52, .3, .52), B1), ast((0, 2.9, v * 6.5), (0, 3.7, v * 5.4), .14, .14, H1, 6))] + [kasten((0, 4.15, 0), (.32, .24, 7.1), H1), kasten((-.34, 4.15, 0), (.05, .55, 1.6), H2)] + an(rz(stein((86, 214, 236), (168, 246, 255)), 0), np.array((-.42, 4.15, 0))) + [kugel((-.3, 3.7, z), .17, (255, 236, 150), 1, 8) for z in (-4.2, -2.4, 2.4, 4.2)]
    bau('lr_tor', L)
    # Eimerkette: Eimer leer und voll, die Quelle mit dem alten Hahn, der weiche Aschehaufen, die Lavablase
    W1, W2, W3 = (72, 172, 226), (150, 222, 246), (240, 252, 255)
    def eimer(voll):
        L = []
        for q in range(14):  # Dauben, nach unten schmaler
            w = q * math.pi / 7; P, N, C = kasten((math.sin(w) * .43, .37, math.cos(w) * .43), (.098, .34, .04), (H1, H2)[q % 2], w); L.append(([np.array((p[0] * (.76 + .34 * p[1]), p[1], p[2] * (.76 + .34 * p[1]))) for p in P], N, C))
        L += [scheibe(y, .075, r_, r_ + .015, E1, E1, 18) for y, r_ in ((.14, .395), (.5, .455))] + [scheibe(.03, .03, .33, .33, H3, H3, 14)]
        L += [scheibe(.6, .08, .37, .37, W1, W1, 18), scheibe(.685, .012, .3, .3, W2, W2, 16), ei((-.1, .7, .08), (.1, .02, .05), W3, 6)] if voll else [scheibe(.58, .02, .35, .35, (74, 50, 44), (74, 50, 44), 16)]
        L += [ast(a, b, .028, .028, E2, 5) for a, b in zip([(math.cos(t) * .48, .62 + math.sin(t) * .36, -.05 + math.sin(t) * .1) for t in np.linspace(0, math.pi, 8)], [(math.cos(t) * .48, .62 + math.sin(t) * .36, -.05 + math.sin(t) * .1) for t in np.linspace(0, math.pi, 8)][1:])] + [kugel((v * .49, .62, -.05), .06, GO, 1, 6) for v in (-1, 1)]
        return L
    bau('ei_eimer', eimer(False)); bau('ei_voll', eimer(True))
    L = [kante(np.array(m), np.array(g), f, 60 + k) for k, (m, g, f) in enumerate((((0, .75, -.75), (.95, .95, .55), B1), ((-.85, .5, -.6), (.5, .6, .5), B3), ((.9, .45, -.62), (.48, .55, .5), B2), ((.1, 1.55, -.8), (.6, .42, .42), B3), ((-.45, 1.3, -.6), (.36, .4, .35), B2)))]
    L += [scheibe(0, .42, .98, 1.06, B4, None, 16, 1, (0, 0, .35)), scheibe(.34, .1, 1.08, 1.08, B3, B3, 16, 1, (0, 0, .35)), scheibe(.42, .035, .86, .86, W1, W1, 18, 1, (0, 0, .35)), scheibe(.455, .008, .5, .5, W2, W2, 16, 1, (0, 0, .4))]
    L += [ast((0, 1.32, -.4), (0, 1.32, .22), .13, .12, GD, 9), ast((0, 1.32, .2), (0, 1.02, .34), .12, .1, GO, 9), scheibe(.93, .1, .13, .12, GD, GD, 10, 1, (0, 0, .36)), ast((0, 1.4, .02), (0, 1.62, .02), .05, .05, GD, 6)] + [ast((-.22, 1.66, .02), (.22, 1.66, .02), .06, .06, RO, 7), ast((0, 1.66, -.2), (0, 1.66, .24), .06, .06, RO, 7)]
    L += [ast((x, 1.5 + y, -.4 + z), (x * 1.3, 1.28 + y, -.2 + z), .09, .05, (120, 186, 118), 6) for x, y, z in ((-.5, .28, .1), (.36, .45, .12), (.6, .2, .1))] + [ei((x, y, z), (.2, .1, .16), (120, 186, 118), 7) for x, y, z in ((-.8, 1.06, -.45), (.85, .98, -.42), (.12, 1.95, -.75))]
    bau('ei_hahn', L)
    A1, A2, A3 = (206, 194, 200), (230, 220, 222), (176, 160, 172)
    L = [ei((0, .02, 0), (1.45, .42, 1.3), A1, 16), ei((-.35, .16, .15), (.85, .42, .8), A2, 13), ei((.5, .12, -.2), (.7, .36, .66), A1, 12), ei((.1, .3, -.3), (.62, .3, .5), A2, 11)] + [ei((math.sin(w) * 1.35, .02, math.cos(w) * 1.2), (.28, .12, .24), A3, 7) for w in (.3, 1.4, 2.6, 3.9, 5.2)]
    L += [ast((1.05, .1, -.75), (1.05, 1.5, -.75), .05, .04, H3, 6)] + flach([(1.05, 1.45, -.75), (1.75, 1.28, -.72), (1.05, 1.06, -.75)], GO) + [kugel((1.05, 1.54, -.75), .08, RO, 1, 7)]
    bau('ei_asche', L)
    L = [ei((0, 0, 0), (1, .82, 1), G1, 16), ei((-.1, .16, .1), (.82, .72, .82), G2, 14), ei((-.3, .56, .34), (.24, .16, .2), G3, 8), ei((.36, .5, .42), (.12, .09, .1), G3, 7)] + [ei((math.sin(w) * .98, .02, math.cos(w) * .98), (.3, .1, .26), G4, 7) for w in (q * .785 for q in range(8))]
    bau('ei_blase', L)
    # Glutgeist: eine freche Flamme. Vom Pusten erstarrt er blau, gefangen schläft er als Kohle
    def geist(f1, f2, f3, f4, kalt):
        L = [ei((0, .5, 0), (.52, .5, .5), f1, 14), ei((0, .36, .1), (.42, .34, .42), f2, 12), ei((0, .28, .2), (.27, .2, .28), f3, 10)]
        for m, g, l, n_ in (((0, .85, -.06), .34, (.16, .78, -.12), 0), ((-.32, .66, -.06), .2, (-.2, .5, -.06), 1), ((.34, .64, -.06), .19, (.22, .4, -.08), 2)):  # drei Zungen, jede in zwei Stücken
            a, b = np.array(m, float), np.array(l, float); L += [ast(a, a + b * .55, g, g * .62, f1, 8), ast(a + b * .55, a + b + (-.1 * (1 if n_ != 1 else -1), 0, 0), g * .6, .035, f4 if not kalt else f3, 7)]
        L += [ei((v * .56, .44, .1), (.15, .12, .14), f2, 8) for v in (-1, 1)] + augen(.19, .62, .4, .145, 'schwindlig' if kalt else 'böse') + mund(.37, .5, .17, 'offen' if kalt else 'froh', (120, 40, 40) if not kalt else (60, 80, 140)) + [ei((v * .36, .46, .4), (.08, .05, .05), f3, 6) for v in (-1, 1)]
        if kalt: L += [ast((x, .14, z), (x * 1.05, -.0 + .02, z * 1.05), .07, .02, f3, 5) for x, z in ((.3, .3), (-.28, .32), (.02, .46), (-.44, .02), (.45, .0))] + [kante(np.array((0, .06, 0)), np.array((.62, .1, .58)), (206, 238, 250), 70, 9)]
        return L
    bau('fr_geist', geist((204, 92, 220), (238, 146, 238), (255, 214, 250), (122, 62, 172), False)); bau('fr_starr', geist((108, 176, 226), (164, 214, 242), (226, 246, 255), (86, 140, 204), True))
    L = [kante(np.array((0, .27, 0)), np.array((.44, .32, .42)), (98, 88, 104), 71, 11), kante(np.array((-.3, .14, .18)), np.array((.22, .16, .2)), (84, 74, 92), 72, 7), kante(np.array((.32, .12, .1)), np.array((.2, .14, .2)), (112, 102, 118), 73, 7), ast((-.05, .52, 0), (.02, .8, -.02), .11, .02, G2, 7)]
    L += [ast((x - .08, .37, .4), (x, .33, .43), .02, .02, (240, 232, 236), 5) for x in (-.13, .19)] + [ast((x, .33, .43), (x + .08, .37, .4), .02, .02, (240, 232, 236), 5) for x in (-.13, .19)] + [ei((.03, .21, .43), (.05, .04, .03), (240, 232, 236), 6), ast((-.2, .5, .22), (.1, .56, .2), .02, .015, G1, 4), ast((.22, .42, .3), (.34, .24, .3), .02, .015, G1, 4)]
    bau('fr_schlaf', L)
    # 6-3: Mäusehäuser hell und dunkel, Funken, Rakete, Eisstapel, Drachentor, Augen im Dunkeln
    S1, S2, S3 = (240, 200, 108), (222, 176, 86), (198, 150, 74)
    for name, licht in (('fw_haus', True), ('fw_haus_aus', False)):
        d1, d2, d3 = (S1, S2, S3) if licht else ((150, 124, 104), (132, 108, 94), (112, 92, 84)); fe = (255, 226, 120) if licht else (58, 50, 74)
        L = [scheibe(0, .95, 1.02, .94, (232, 212, 196) if licht else (176, 158, 156), None, 16)] + [kante(np.array((math.sin(w) * 1.02, .08, math.cos(w) * 1.02)), np.array((.22, .14, .18)), (B1, B3, B2)[q % 3], 200 + q, 6) for q in range(12) for w in (q * .5236,)]
        for q in range(4): L += [scheibe(.86 + q * .3, .36, 1.42 - q * .33, 1.02 - q * .33, (d1, d2)[q % 2], d3, 16)]  # Strohdach in vier Lagen
        L += [ast((math.sin(w) * 1.3, .84, math.cos(w) * 1.3), (math.sin(w) * 1.46, .7, math.cos(w) * 1.46), .1, .03, d3 if q % 2 else d2, 5) for q in range(18) for w in (q * .349,)] + [ei((0, 2.1, 0), (.2, .18, .2), d1, 9), ast((0, 2.15, 0), (.06, 2.42, .02), .06, .02, d3, 5)]
        L += [ei((0, .36, .93), (.3, .42, .12), H3, 12), ei((0, .34, 1.0), (.23, .35, .09), H1, 12), kugel((.13, .34, 1.09), .035, GO, 1, 6)]
        for v in (-1, 1):  # Fenster rechts und links der Tür
            m = np.array((v * .56, .58, .76)); L += [ei(m, (.2, .2, .1), H3, 12), ei(m + (v * .03, 0, .05), (.15, .15, .08), fe, 11)] + [ast(m + (v * .05, -.14, .13), m + (v * .05, .14, .13), .018, .018, H3, 4), ast(m + (v * .05 - .14, 0, .13), m + (v * .05 + .14, 0, .13), .018, .018, H3, 4)]
        L += [ast((.62, 1.1, -.5), (.62, 1.86, -.5), .15, .13, B1, 7), scheibe(1.82, .08, .17, .17, B4, DU, 8, 1, (.62, 0, -.5))]
        for v in (-1, 1): L += [ei((v * .62, 1.98, -.05), (.44, .46, .12), F1 if licht else (128, 112, 114), 13), ei((v * .62, 1.97, .05), (.31, .33, .09), OH if licht else (150, 116, 124), 12), ei((v * .46, 1.33, .84), (.3, .3, .2), H3, 13), ei((v * .46, 1.35, .93), (.235, .235, .17), fe, 13)]  # zwei runde Dachfenster als Augen
        L += [kugel((0, 1.04, 1.3), .13, (240, 110, 120) if licht else (150, 92, 104), 1, 9)] + [ast((v * .1, 1.03, 1.3), (v * .66, 1.03 + .09 * q, 1.32), .016, .01, H3, 4) for v in (-1, 1) for q in (-1, 1)]
        bau(name, L)
    bau('fw_funke', [ei((0, 0, 0), (.42, .42, .42), G1, 12), ei((.02, .1, .1), (.31, .31, .31), G2, 10), ei((.04, .16, .22), (.18, .18, .16), G3, 8)] + [ast(np.array((math.sin(w) * .3, math.cos(w * 1.7) * .18, math.cos(w) * .3)), np.array((math.sin(w) * .66, math.cos(w * 1.7) * .34, math.cos(w) * .66)), .13, .02, (G1, G4)[q % 2], 5) for q in range(7) for w in (q * .898,)])
    L = [kante(np.array((math.sin(w) * .4, .0 + .1 * (q == 1), math.cos(w) * .4)), np.array((.46, .44, .46)), (B1, B2, B1)[q], 90 + q, 8) for q in range(3) for w in (q * 2.094 + .5,)] + [ei((math.sin(w) * .24, .14, math.cos(w) * .24), (.34, .3, .34), G1, 9) for q in range(3) for w in (q * 2.094 + 1.55,)] + [ei((0, .26, 0), (.26, .22, .26), G2, 9)]
    bau('fw_brocken', L + [ast((math.sin(w) * .3, .4, math.cos(w) * .3), (math.sin(w) * .72, .16, math.cos(w) * .72), .06, .03, G2, 5) for q in range(3) for w in (q * 2.094 + .5,)])
    L = [ei((0, 0, 0), (1.05, 1, 1.02), G4, 18), ei((0, .1, .16), (.92, .86, .9), G1, 16), ei((0, -.2, .4), (.62, .46, .56), G2, 12)] + [kante(np.array(m), np.array(g), f, 100 + k, 7) for k, (m, g, f) in enumerate((((-.5, .72, -.2), (.44, .24, .42), B2), ((.48, .74, -.24), (.42, .24, .4), B1), ((0, .82, -.52), (.46, .3, .36), B2), ((-.86, .1, -.42), (.26, .4, .36), B1), ((.88, .06, -.4), (.24, .38, .36), B2)))]
    bau('fw_riese', L + augen(.34, .26, .84, .25, 'böse') + mund(-.18, .98, .32, 'offen', (150, 40, 30)) + [ei((v * .64, -.08, .72), (.16, .1, .09), G3, 8) for v in (-1, 1)] + [ast((x, .95, z), (x * 1.3, 1.5, z - .1), .2, .03, G1, 6) for x, z in ((-.2, 0), (.22, .1), (0, -.3))])
    bau('fw_rakete', [scheibe(-.34, .62, .15, .15, RO, None, 10), scheibe(-.2, .12, .157, .157, WE, None, 10), scheibe(.06, .12, .157, .157, WE, None, 10), ast((0, .26, 0), (0, .6, 0), .2, .01, GO, 10), scheibe(-.36, .04, .1, .15, DU, DU, 10), ast((.15, -.1, 0), (.15, -1.1, 0), .025, .02, H2, 5)] + [kasten((v * .17, -.24, 0), (.14, .2, .03), GO) for v in (-1, 1)])
    K1, K2, K3 = (150, 210, 240), (192, 232, 250), (232, 248, 255)
    def block(m, g, w): return an(ry([kante(np.array((0, 0, 0)), np.array((g, g, g)), K1, int(abs(w) * 50) + 3, 4), kasten((0, 0, 0), (g * 1.5, g * 1.36, g * 1.5), K2), kasten((-.0, g * .69, 0), (g * 1.24, .02, g * 1.24), K3), kasten((g * .1, g * .1, g * .76), (g * .7, g * .16, .02), K3)], w), np.array(m, float))
    bau('zg_eis', block((0, .42, 0), .56, .3))
    L = [ei((0, .02, 0), (1.5, .12, 1.25), S2, 14)] + [ast((math.sin(w) * 1.1, .06, math.cos(w) * .95), (math.sin(w + .3) * 1.6, .1, math.cos(w + .3) * 1.35), .05, .02, (S1, S3)[q % 2], 4) for q in range(16) for w in (q * .3927,)]
    bau('zg_eisstapel', L + block((-.62, .5, .1), .56, .2) + block((.55, .5, .28), .56, -.25) + block((.05, .5, -.6), .54, .6) + block((-.02, 1.28, -.05), .52, .1))
    # Das Tor: ein Bogen aus Basalt mit Drachenhörnern, darin steckt ein runder Fels
    L = []
    for v in (-1, 1):
        for q, (y, g) in enumerate(((.6, (1.15, .8, .95)), (1.9, (1.05, .8, .85)), (3.1, (.98, .75, .8)))): L += [kante(np.array((0, y, v * (3.7 - .06 * q))), np.array(g), (B1, B3, B2)[q], 110 + q + 5 * (v > 0), 8)]
        L += [ast((0, 4.7, v * 2.5), (-.1, 6.1, v * 3.5), .42, .26, B4, 8), ast((-.1, 6.1, v * 3.5), (-.35, 7.0, v * 3.2), .26, .03, (226, 206, 196), 8)] + [ei((-.95, 1.5, v * 3.7), (.12, .2, .14), G1, 7), ei((-.92, 2.7, v * 3.55), (.1, .16, .12), G2, 7)]
    L += [kante(np.array((0, 4.0 + .75 * math.cos(w), 3.3 * math.sin(w))), np.array((.95, .66, .85)), (B1, B2, B3)[q % 3], 130 + q, 8) for q in range(5) for w in ((q - 2) * .5,)]
    bau('zg_bogen', L)
    for nr in range(3):
        L = [kante(np.array((0, 1.95, 0)), np.array((.95, 2.25, 2.75)), (134, 114, 132), 150, 11)]
        if nr < 2: L += [kante(np.array((-.45, 2.9, -1.1)), np.array((.7, .8, .9)), B3, 151, 8), kante(np.array((-.5, 1.1, 1.3)), np.array((.7, .8, .95)), B4, 152, 8)]
        def riss(P, d): return [ast(P[i], P[i + 1], d * (1 - .15 * i), d * (.85 - .15 * i), G2 if i % 2 else G1, 5) for i in range(len(P) - 1)]
        if nr: L += riss([(-1.25, 3.7, .2), (-1.32, 2.9, -.15), (-1.32, 2.1, .3), (-1.27, 1.2, -.1), (-1.12, .4, .25)], .1) + riss([(-.7, 4.2, .1), (0, 4.42, -.1), (.7, 4.2, .15)], .09)
        if nr > 1: L += riss([(-1.32, 2.1, .3), (-1.27, 2.4, 1.1), (-1.12, 2.1, 1.9)], .1) + riss([(-1.32, 2.9, -.15), (-1.27, 2.5, -1.1), (-1.07, 2.9, -2.0)], .1) + riss([(-1.27, 1.2, -.1), (-1.22, .9, -1.1), (-1.02, 1.1, -1.9)], .09)
        bau(f'zg_fels{nr}', L)
    L = [ei((0, 1.2, -.7), (2.6, 1.75, 1.2), (44, 34, 62), 18), ei((0, .55, .2), (1.35, .72, .95), (54, 42, 74), 16), ei((0, .82, 1.0), (.42, .3, .3), (238, 92, 92), 13), ei((-.12, .94, 1.22), (.12, .08, .06), (255, 190, 184), 7)] + [ei((v * .5, .48, 1.0), (.17, .13, .1), (30, 22, 44), 9) for v in (-1, 1)]
    for v in (-1, 1):  # müde Augen mit schweren Lidern
        L += [ei((v * 1.12, 1.75, .32), (.5, .44, .24), (255, 214, 96), 15), ei((v * 1.04, 1.62, .5), (.17, .26, .12), DU, 10), ei((v * .96, 1.78, .6), (.06, .07, .04), WE, 7), ei((v * 1.14, 2.02, .36), (.56, .3, .28), (60, 48, 82), 13), ast((v * 1.5, 2.6, -.6), (v * 2.1, 3.5, -.9), .3, .05, (120, 100, 128), 8)]
    bau('dr_augen', L + [ei((.62, .22, 1.1), (.1, .2, .09), (168, 226, 214), 8)])

def drache():
    """6-4: der verschnupfte Drache in Teilen, Felsen, Taschentuch, sein Rücken im Flug, Flusen, Wolken und das Staubschloss"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + m for p in P], N, C) for P, N, C in L]
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def rz(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c - p[1] * s_, p[0] * s_ + p[1] * c, p[2])); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def flaeche(P, f):  # von beiden Seiten zu sehen
        P = [np.array(p, float) for p in P]; n = np.cross(P[1] - P[0], P[2] - P[0]); n = n / max(1e-9, np.linalg.norm(n)); n = n if n[1] >= 0 else -n; L = []
        for k in range(1, len(P) - 1):
            for z in ((0, k, k + 1), (0, k + 1, k)): L.append(([P[i] for i in z], [n] * 3, [f + (255,)] * 3))
        return L
    def reif(R, d, F, n=18, z=0.): return [ast((math.cos(w) * R, math.sin(w) * R, z), (math.cos(w + 6.2832 / n) * R, math.sin(w + 6.2832 / n) * R, z), d, d, F[q % len(F)], 6) for q in range(n) for w in (q * 6.2832 / n,)]
    TK, TD, TH, BA, BD = (74, 190, 178), (44, 146, 146), (124, 220, 200), (232, 244, 206), (198, 222, 176)
    HO, HD, NR, NH, WE, DU = (252, 226, 160), (226, 186, 116), (240, 84, 78), (255, 176, 160), (255, 252, 242), (52, 40, 66)
    WA, RO, LI = (255, 150, 140), (226, 78, 92), (54, 160, 156)
    def zacke(x, y, z, h, w=0.): return an(rx([ast((0, -.1, 0), (0, h, -h * .3), h * .42, h * .1, HO, 7)], w), np.array((x, y, z)))
    # Kopf: schaut nach +z, Drehpunkt am Hals. Große müde Augen, breite helle Schnauze. Die Nase ist ein eigenes Teil, sie schwillt an
    def kopf(auge):
        L = [ei((0, 1.42, -.2), (1.36, 1.18, 1.2), TK, 18), ei((0, 1.0, .95), (1.12, .74, 1.0), TH, 18), ei((0, .62, .9), (1.0, .46, .92), BA, 16)]
        for v in (-1, 1):
            L += [ast((v * .62, 2.3, -.5), (v * .92, 3.0, -.85), .24, .15, HO, 9), ast((v * .92, 3.0, -.85), (v * .86, 3.5, -1.0), .15, .05, HD, 8)]
            L += [ast((v * 1.1, 1.75, -.6), (v * 1.95, 2.05, -.95), .3, .1, TD, 8), ast((v * 1.2, 1.7, -.5), (v * 1.75, 1.92, -.78), .17, .06, WA, 7)]
            L += [ei((v * .98, 1.02, .62), (.26, .2, .22), WA, 10), ei((v * .36, 1.52, 1.58), (.14, .1, .12), TD, 8)]
        L += zacke(0, 2.52, -.35, .5) + zacke(0, 2.3, -.95, .46, -.5) + zacke(0, 1.8, -1.35, .4, -1.0)
        for x, y, z, r_ in ((.5, 2.42, -.1, .13), (-.62, 2.32, .05, .1), (.2, 2.56, .2, .08), (-.24, 2.5, -.0, .07)): L.append(ei((x, y, z), (r_, r_ * .5, r_), TD, 7))
        if auge == 'zu':
            for v in (-1, 1): L += [ei((v * .66, 1.95, .62), (.42, .4, .3), LI, 12), ast((v * .3, 1.98, .92), (v * .62, 1.84, 1.0), .05, .05, DU, 5), ast((v * .62, 1.84, 1.0), (v * .98, 2.02, .82), .05, .05, DU, 5)]
            L += [ei((0, .62, 1.66), (.6, .42, .34), (112, 40, 62), 14), ei((0, .42, 1.76), (.36, .18, .24), (244, 120, 130), 10)]
        else:
            for v in (-1, 1):
                L += [ei((v * .64, 1.98, .6), (.44, .5, .32), WE, 14), ei((v * .56, 1.9, .82), (.22, .28, .16), DU, 12), ei((v * .56 - .07, 2.02, .95), (.08, .09, .05), WE, 7)]
                L += [ei((v * .67, 2.26, .56), (.5, .3, .38), LI, 12)] if auge == 'muede' else [ei((v * .67, 2.42, .5), (.44, .16, .3), LI, 10)]
            if auge == 'muede': L += [ast((q * .3, .62 - abs(q + .5) * .0 + (.05 if q in (-1, 1) else 0), 1.86 - abs(q) * .12), ((q + 1) * .3, .62 + (.05 if q + 1 in (-1, 1) else 0), 1.86 - abs(q + 1) * .12), .045, .045, (120, 56, 74), 5) for q in (-2, -1, 0, 1)]
            else: L += [ei((0, .6, 1.72), (.52, .26, .26), (112, 40, 62), 14), ei((0, .48, 1.82), (.32, .12, .16), (244, 120, 130), 10)] + [ei((v * .3, .8, 1.86), (.09, .13, .07), WE, 7) for v in (-1, 1)]
        return L
    bau('dr_kopf', kopf('muede')); bau('dr_kopf_zu', kopf('zu')); bau('dr_kopf_froh', kopf('froh'))
    bau('dr_nase', [ei((0, 0, 0), (.46, .4, .38), NR, 14), ei((-.14, .16, .24), (.13, .09, .08), NH, 8)])
    bau('dr_tropfen', [ei((0, -.26, 0), (.13, .17, .13), (150, 226, 236), 9), ast((0, 0, 0), (0, -.2, 0), .04, .09, (150, 226, 236), 6)])
    # Hals und Schwanz bestehen aus Gliedern, die das Spiel aneinanderreiht (Achse z)
    bau('dr_glied', [ei((0, 0, 0), (.86, .84, .72), TK, 14), ei((0, -.24, .06), (.66, .66, .7), BA, 12)] + zacke(0, .74, 0, .42))
    bau('dr_schal', reif(.98, .27, (RO, RO, WE), 18) + [ast((.5, -.9, .1), (.72, -1.6, .55), .2, .24, RO, 7), ast((.72, -1.6, .55), (.76, -1.95, .72), .24, .22, WE, 7), ast((.2, -.95, .1), (.16, -1.5, .5), .18, .2, RO, 7)])
    bau('dr_spitze', [ast((0, 0, -3.2), (0, .1, 0), .72, .6, TK, 12), ast((0, .1, 0), (0, .2, 2.6), .6, .34, TK, 12), ei((0, .25, 3.0), (.95, .3, .75), HO, 12), ast((0, .3, 3.2), (0, .3, 4.1), .42, .06, HO, 8)] + sum((zacke(0, .55 - .06 * k, -2.4 + 1.3 * k, .5 - .05 * k) for k in range(4)), []))
    # Der Körper liegt hinter dem Rand. Ursprung: dort, wo der Hals beginnt
    L = [ei((0, 1.9, -4.1), (3.3, 2.5, 3.9), TK, 24), ei((0, 1.3, -2.6), (2.5, 1.7, 2.9), BA, 20), ei((0, 2.0, -.9), (1.5, 1.35, 1.5), TK, 16)]
    for v in (-1, 1):
        L += [ei((v * 2.9, 1.2, -5.4), (1.5, 1.35, 2.0), TD, 16), ei((v * 3.3, .38, -3.7), (.85, .42, 1.1), TK, 12), ast((v * 1.9, 1.4, -1.5), (v * 2.5, .5, -.1), .75, .5, TK, 10), ei((v * 2.55, .36, .25), (.75, .4, .8), TK, 12)]
        L += [ei((v * 2.55 + q * .36, .22, .98), (.15, .15, .22), HO, 7) for q in (-1, 0, 1)] + [ei((v * 3.3 + q * .4, .2, -2.68), (.15, .15, .22), HO, 7) for q in (-1, 0, 1)]
    for k in range(7): w = -.75 + k * .36; L += zacke(0, 1.9 + 2.42 * math.cos(w), -4.1 - 3.8 * math.sin(w), .85 - .08 * abs(k - 2), -w)
    for x, y, z, r_ in ((1.5, 3.95, -3.6, .42), (-1.7, 3.8, -4.4, .5), (2.4, 3.2, -4.8, .36), (-1.1, 4.1, -2.9, .3), (-2.5, 3.0, -3.0, .34), (1.3, 3.9, -5.6, .36)): L.append(ei((x, y, z), (r_, r_ * .5, r_), TD, 9))
    bau('dr_rumpf', L)
    # Flügel nach +x, einmal je Seite
    for nr, v in (('r', 1), ('l', -1)):
        A, S = (0, 0, 0), [(3.9 * v, .5, .9), (4.4 * v, .3, -1.0), (3.4 * v, .1, -2.7), (1.5 * v, 0, -3.1)]
        L = [ast(A, (1.9 * v, .7, .9), .3, .22, TD, 8), ast((1.9 * v, .7, .9), S[0], .22, .1, TD, 8)] + [ast((1.9 * v, .68, .85), q, .13, .06, TD, 7) for q in S[1:]] + [ast(S[0], (4.3 * v, .62, 1.35), .12, .03, HO, 6)]
        for a, b in zip(S, S[1:]): m = tuple((np.array(a) + np.array(b)) / 2 * .86 + np.array((1.9 * v, .68, .85)) * .14); L += flaeche([(1.9 * v, .66, .85), a, m], (255, 206, 150)) + flaeche([(1.9 * v, .66, .85), m, b], (250, 186, 132))
        L += flaeche([A, (1.9 * v, .66, .85), S[3], (.1 * v, 0, -1.9)], (255, 206, 150)); bau('dr_fluegel_' + nr, L)
    # Felsen, die von der Decke fallen: hoch genug, um sich dahinter zu ducken
    z = np.random.default_rng(64); F1, F2, F3 = (150, 126, 150), (124, 102, 130), (184, 160, 176)
    def brocken(m, g, f, k):
        q = np.random.default_rng(k); P, _, _ = kugel((0, 0, 0), 1, f, 1, 8); w = {}; P = [np.array(p) * w.setdefault(tuple(np.round(p, 3)), q.uniform(.84, 1.12)) * np.array(g) + np.array(m) for p in P]; N, C = [], []
        for i in range(0, len(P), 3):
            nn = np.cross(P[i + 1] - P[i], P[i + 2] - P[i]); l = np.linalg.norm(nn); nn = nn / l if l > 1e-9 else np.array((0, 1., 0)); nn = nn if nn @ ((P[i] + P[i + 1] + P[i + 2]) / 3 - np.array(m)) > 0 else -nn
            h = .84 + .24 * max(0, nn[1]) + .06 * (q.random() - .5); N += [nn] * 3; C += [tuple(int(min(255, c * h)) for c in f) + (255,)] * 3
        return P, N, C
    L = [brocken((0, 1.0, 0), (.98, 1.25, .86), F1, 3), brocken((.5, .5, .34), (.52, .6, .48), F2, 4), brocken((-.52, .42, .3), (.46, .5, .44), F3, 5), brocken((.12, 1.95, -.05), (.5, .5, .46), F3, 6)]
    bau('dr_fels', L); R = [((-.3, 2.1, .52), (.05, 1.6, .84)), ((.05, 1.6, .84), (-.24, 1.15, .92)), ((-.24, 1.15, .92), (.1, .7, .95)), ((.05, 1.6, .84), (.45, 1.35, .76)), ((-.24, 1.15, .92), (-.62, .95, .76))]
    bau('dr_fels_riss', L + [ast(a, b, .06, .045, (64, 48, 78), 5) for a, b in R])
    # Taschentuch: kariert, mit Falten. Dazu zerknüllte
    n = 9; h = lambda x, y: .12 * math.sin(x * 2.6) + .1 * math.sin(y * 3.1 + x)
    L = []
    for i in range(n):
        for k in range(n):
            x, y = [(-1.7 + 3.4 * (i + a) / n, -1.3 + 2.6 * (k + b) / n) for a, b in ((0, 0), (1, 1))]; e = [(x[0], h(x[0], x[1]), x[1]), (x[0], h(x[0], y[1]), y[1]), (y[0], h(y[0], y[1]), y[1]), (y[0], h(y[0], x[1]), x[1])]
            L += flaeche(e, (236, 96, 100) if i in (0, n - 1) or k in (0, n - 1) else (255, 214, 208) if (i + k) % 2 else WE)
    bau('dr_tuch', L)
    bau('dr_knuell', [brocken((0, .42, 0), (.62, .46, .56), (252, 246, 236), 11), brocken((.34, .3, .2), (.36, .32, .34), (238, 230, 222), 12), brocken((-.3, .34, .16), (.34, .34, .32), (255, 252, 244), 13)])
    # Der Rücken im Flug: oben auf Höhe 0, Kopf nach +x. Breiter als der Rand, an dem alle stehen bleiben
    def breit(x): return 3.3 - (.22 * max(0, x - 3) + .24 * max(0, -3 - x))
    nx, nz = 34, 14; X = [-10.4 + 19.6 * i / nx for i in range(nx + 1)]
    def pt(i, k):
        x, u = X[i], -1 + 2 * k / nz; w = u * 1.75; b = breit(x) * (1 if x < 7.6 else max(.5, 1 - (x - 7.6) * .3)); return np.array((x, -2.3 * abs(u) ** 3.2 - (.5 * max(0, x - 7.8)), b * math.sin(w) / math.sin(1.75) * (1.06 if abs(u) < .85 else 1)))
    P, N, C = [], [], []; G = [[pt(i, k) for k in range(nz + 1)] for i in range(nx + 1)]
    def nrm(i, k): a = G[min(nx, i + 1)][k] - G[max(0, i - 1)][k]; b = G[i][min(nz, k + 1)] - G[i][max(0, k - 1)]; m = np.cross(b, a); return m / np.linalg.norm(m)
    for i in range(nx):
        for k in range(nz):
            for a, b in ((0, 0), (0, 1), (1, 1), (0, 0), (1, 1), (1, 0)):
                P.append(G[i + a][k + b]); N.append(nrm(i + a, k + b)); u = abs(-1 + 2 * (k + b) / nz); f = TK if u < .7 else TD; C.append(f + (255,))
    L = [(P, N, C)]
    for x, y, r_ in ((-6.6, 1.0, .3), (-4.1, -1.7, .42), (-3.4, 1.9, .36), (-.2, 1.6, .46), (.5, -1.9, .34), (3.4, 1.7, .4), (3.7, -1.5, .3), (6.3, .9, .3), (-7.4, -.8, .26), (-1.1, -1.2, .24)): L.append(ei((x, -.03, y), (r_, .05, r_), TD, 9))
    for x in (-5.4, -1.8, 1.8, 5.4): L += [ei((x, .0, 0), (.62, .16, .5), TH, 10), ast((x + .1, .05, 0), (x - .2, 1.35, 0), .4, .08, HO, 9), ast((x + .1, .05, 0), (x + .02, .42, 0), .44, .36, HD, 9)]
    bau('dr_ruecken', L)
    bau('dr_welle', [ei((0, 0, 0), (.75, .8, 1), TH, 16), ei((0, .1, 0), (.42, .8, .9), (190, 244, 224), 14)])  # der Hicks läuft als Beule über den Rücken
    # Staubfluse: puschelig, mürrisch
    q = np.random.default_rng(5); S1, S2, S3 = (146, 126, 150), (120, 102, 128), (172, 152, 174)
    L = [ei((0, .42, 0), (.46, .42, .44), S1, 12)] + [ei((math.sin(w) * .36, .42 + .28 * math.sin(k * 2.1), math.cos(w) * .34), (.2, .19, .2), (S2, S3, S1)[k % 3], 7) for k in range(11) for w in (k * 2.4 + .8,) if math.cos(w) < .75]
    bau('df_fluse', L + augen(.17, .5, .36, .115, 'böse') + mund(.26, .46, .1, 'böse'))
    W1, W2 = (255, 250, 246), (236, 226, 240)
    wolke = [ei((x, y, z_), r_, W1 if y > .3 else W2, 12) for x, y, z_, r_ in ((0, .34, 0, (.92, .56, .76)), (-.82, .2, .1, (.6, .42, .56)), (.84, .22, .06, (.62, .44, .58)), (.34, .56, -.2, (.56, .46, .5)), (-.36, .5, -.24, (.5, .42, .46)))]
    bau('df_wolke', wolke); bau('df_wolkchen', wolke + augen(.24, .42, .72, .1, 'froh') + mund(.24, .8, .13))
    # Das Schloss des Staubkönigs: grau verstaubt, die Fenster glimmen
    M1, M2, M3, FE = (146, 130, 160), (118, 102, 136), (176, 160, 184), (255, 214, 120)
    def tm(x, z_, r_, h, d): return [scheibe(0, h, r_ * 1.08, r_, M1, M3, 12, 1, (x, 0, z_)), scheibe(h, .22, r_ * 1.24, r_ * 1.24, M3, M3, 12, 1, (x, 0, z_)), scheibe(h + .2, d, r_ * 1.2, .03, M2, None, 12, 1, (x, 0, z_)), ei((x, h + .25 + d, z_), .1, FE, 6)] + [kasten((x, h * u, z_ + r_ * 1.02), (.12, .2, .05), FE) for u in (.45, .75)]
    L = [ei((x, -.1, z_), r_, S1 if k % 2 else S3, 12) for k, (x, z_, r_) in enumerate(((0, .4, (3.3, .75, 1.6)), (-2.4, .6, (1.5, .7, 1.2)), (2.4, .6, (1.6, .8, 1.2)), (.8, 1.2, (1.6, .6, 1.0)), (-1.0, 1.3, (1.4, .55, .9))))]
    L += tm(0, -.4, .85, 4.2, 1.7) + tm(-1.7, 0, .6, 2.7, 1.2) + tm(1.7, 0, .62, 3.1, 1.3) + tm(-2.7, .3, .42, 1.7, .9) + tm(2.75, .3, .42, 1.9, .9) + [kasten((0, 1.0, .3), (2.5, 1.0, .5), M1), kasten((0, .75, .82), (.42, .72, .05), (62, 48, 78)), ei((0, 1.5, .8), (.42, .34, .06), (62, 48, 78), 10)]
    L += [kasten((-2.3 + .66 * k, 2.12, .62), (.18, .16, .14), M3) for k in range(8)]; bau('df_schloss', L)
    # Der sechste Klangstein: die Geige
    GB, GH, GD = (206, 120, 62), (236, 164, 92), (96, 56, 44)
    L = [ei((0, .42, 0), (.46, .42, .13), GB, 14), ei((0, .98, 0), (.36, .34, .12), GB, 14), ei((0, .7, 0), (.26, .3, .12), GB, 10), ei((0, .42, .06), (.4, .36, .1), GH, 14), ei((0, .98, .055), (.31, .29, .09), GH, 14), kasten((0, 1.3, .13), (.07, .52, .03), GD), ast((0, 1.8, .1), (0, 2.02, .06), .08, .1, GD, 7), kasten((0, .3, .17), (.07, .15, .03), GD), kasten((0, .62, .17), (.17, .025, .035), GD)]
    L += [ast((v * .1, 1.86, .1), (v * .24, 1.9, .1), .035, .05, HO, 6) for v in (-1, 1)] + [ast((v * .025 * 1.6, .3, .21), (v * .02, 1.84, .17), .008, .008, WE, 4) for v in (-1, 1)] + [ast((v * .24, .52, .15), (v * .2, .8, .15), .02, .02, GD, 5) for v in (-1, 1)] + [ei((v * .13, 1.02, .15), (.05, .06, .02), DU, 7) for v in (-1, 1)] + mund(.86, .15, .09)
    bau('df_geige', L + [ast((.78, .1, .1), (.5, 2.0, .16), .035, .03, GD, 6), ast((.73, .1, .16), (.45, 2.0, .22), .012, .012, WE, 4)])

def zauberkugel():
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    # Zauberkugel (Radius 1, Farbe kommt im Spiel) mit drei Wirbelbändern, dazu der große Lichtpfeil
    L = [ei((0, 0, 0), (.94, .94, .94), (236, 236, 244), 18)]
    for b in range(3):
        for k in range(16):
            w, h = b * 2.094 + k * .16, -.8 + k * .105; q = math.sqrt(1 - min(.98, h * h)); L.append(ei((math.sin(w) * q * .9, h * .92, math.cos(w) * q * .9), (.15, .1, .15), (255, 255, 255), 6))
    bau('zauberkugel', L)
    bau('lichtpfeil', [ast((0, 0, -.75), (0, 0, .5), .07, .07, (250, 214, 110), 8), ast((0, 0, .45), (0, 0, 1.0), .24, .01, (255, 246, 190), 8), ast((0, 0, .4), (0, 0, .5), .1, .24, (255, 176, 60), 8)]
        + [kasten((v * .12 * (1 - e), v * .12 * e, -.62), (.12 if not e else .015, .12 if e else .015, .2), (255, 150, 60)) for v in (-1, 1) for e in (0, 1)])

def koenig():
    """6-5: der Staubkönig als Leisemacher, seine Hand, der Staubriese, der Junge im zu großen Mantel, Flöte, Spieluhr und Spiegel"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m, g=1.): return [([np.array(p) * g + m for p in P], N, C) for P, N, C in L]
    MA, MD, ML, SA_, GO, GD = (126, 104, 164), (92, 74, 128), (164, 142, 196), (214, 82, 108), (255, 206, 84), (214, 150, 52)
    DU, WE, HA_, S1, S2, S3 = (50, 38, 66), (255, 252, 242), (236, 228, 244), (158, 138, 168), (128, 110, 142), (190, 172, 198)
    def krone(m, r, h, n=7, d=.05):  # schmal, mit Kugeln auf den Zacken
        L = [scheibe(0, h * .45, r, r * 1.04, GO, GD, 18, 1, m)]
        for k in range(n): w = k * 6.2832 / n; q = np.array((math.sin(w) * r * 1.02, h * .4, math.cos(w) * r * 1.02)) + m; L += [ast(q, q + (0, h * .55, 0), r * .24, r * .06, GO, 6), ei(q + (0, h * .62, 0), (d * 1.5,) * 3, SA_ if k % 2 else WE, 7)]
        return L
    def traurig(y, z, a, g, zu=False):  # große Augen, die Brauen außen tief
        L = []
        for v in (-1, 1):
            if zu: L += [ast((v * (a - g * .9), y + g * .1, z), (v * a, y - g * .16, z + .04), g * .16, g * .16, WE, 5), ast((v * a, y - g * .16, z + .04), (v * (a + g * .9), y + g * .1, z - .04), g * .16, g * .16, WE, 5)]
            else: L += [ei((v * a, y, z), (g * .8, g, g * .4), WE, 12), ei((v * (a - g * .1), y - g * .2, z + g * .28), (g * .42, g * .56, g * .2), (96, 78, 170), 10), ei((v * (a - g * .22), y + g * .12, z + g * .46), (g * .17, g * .2, g * .08), WE, 6)]
            L.append(ast((v * (a - g * .7), y + g * 1.5, z + .02), (v * (a + g), y + g * 1.02, z - .06), g * .16, g * .1, ML, 6))
        return L
    # Der Mantel ist viel zu groß und unten ausgefranst. Er schwebt, darum gibt es keine Füße
    def mantel(zu):
        L = [scheibe(.45, .9, 1.02, .74, MA, None, 20), scheibe(1.35, .75, .74, .46, MA, None, 20), scheibe(.4, .1, 1.05, 1.04, GD, None, 20)]
        for k in range(12): w = k * 6.2832 / 12; L.append(ast((math.sin(w) * .92, .46, math.cos(w) * .92), (math.sin(w + .15) * .98, .02 + .16 * (k % 3), math.cos(w + .15) * .98), .27, .05, MA if k % 2 else MD, 6))
        for k in range(7): w = -1.8 + .6 * k; L.append(ast((math.sin(w) * .5, 2.0, math.cos(w) * .46), (math.sin(w) * 1.0, .55, math.cos(w) * 1.0), .07, .1, MD, 6))
        L += [ei((0, 2.05, 0), (.72, .3, .62), ML, 16), ei((0, 2.05, .52), (.15, .15, .1), GO, 9)]  # Kragen und Spange
        L += [ei((0, 2.62, -.08), (.74, .74, .7), MA, 18), ast((0, 2.95, -.45), (0, 2.75, -1.15), .42, .08, MA, 10), ei((0, 2.56, .3), (.56, .54, .4), DU, 16)] + an(traurig(0, 0, .21, .17, zu), np.array((0, 2.6, .66)))
        for v in (-1, 1): L += [ast((v * .55, 1.95, 0), (v * 1.0, 1.35, .3), .26, .36, MA, 10), ei((v * 1.02, 1.3, .32), (.34, .2, .32), MD, 10)]
        if zu: L.append(ei((0, 2.36, .69), (.13, .1, .05), (112, 40, 62), 9))
        else: L += [ast((-.12, 2.33, .7), (0, 2.39, .72), .03, .03, WE, 5), ast((0, 2.39, .72), (.12, 2.33, .7), .03, .03, WE, 5)]
        return L + krone(np.array((0, 3.2, -.08)), .4, .42)
    bau('stk_mantel', mantel(False)); bau('stk_mantel_zu', mantel(True))
    # Hand im weißen Handschuh: Handfläche nach unten, Finger nach +z, Daumen nach +x. Groß skaliert ist es die Pranke
    L = [ei((0, 0, 0), (.5, .2, .46), HA_, 14), ast((0, 0, -.95), (0, 0, -.4), .46, .33, MD, 14), ast((0, 0, -1.02), (0, 0, -.88), .5, .5, GO, 14)]
    for k, l in enumerate((.42, .52, .5, .38)): x = -.36 + .24 * k; L += [ast((x, .02, .3), (x * 1.18, -.04, .42 + l), .15, .12, HA_, 9), ei((x * 1.18, -.04, .42 + l), (.125, .12, .13), HA_, 8)]
    L += [ast((.36, 0, -.05), (.78, -.04, .26), .16, .13, HA_, 9), ei((.78, -.04, .26), (.14, .13, .14), HA_, 8)] + [ast((x, .17, .06), (x, .15, .3), .03, .02, S1, 5) for x in (-.2, 0, .2)]
    bau('stk_hand', L)
    # Der Riese ist aus allem Staub des Landes: Oberkörper hinter dem Rand, die Krone sitzt noch
    q = np.random.default_rng(65); L = []
    for (m, g, f, n) in (((0, 1.5, -1.6), (4.2, 2.6, 2.2), S1, 20), ((0, 3.2, -1.9), (3.1, 1.9, 1.8), S1, 18), ((-3.5, 3.0, -1.5), (1.7, 1.5, 1.5), S2, 14), ((3.5, 3.0, -1.5), (1.7, 1.5, 1.5), S2, 14), ((0, 5.3, -1.5), (2.0, 1.75, 1.7), S1, 20)): L.append(ei(m, g, f, n))
    for k in range(34):
        w = q.uniform(-1.9, 1.9); h = q.uniform(.2, 3.9); b = 4.3 - .55 * h; g = q.uniform(.55, 1.05); L.append(ei((math.sin(w) * b, h, -1.7 + math.cos(w) * 2.0), (g, g * .86, g * .8), (S1, S2, S3)[k % 3], 9))
    for k in range(16): w = k * .3927; L.append(ei((math.sin(w) * 1.85, 5.3 + .9 * math.sin(k * 1.9), -1.6 + math.cos(w) * 1.25 * (1 if math.cos(w) < .3 else .72)), (.62, .56, .5), (S3, S2, S1)[k % 3], 9))
    L += [ei((0, 5.25, -.1), (1.42, 1.12, .5), DU, 16)] + an(traurig(0, 0, .58, .46), np.array((0, 5.36, .3))) + [ast((-.38, 4.62, .36), (0, 4.78, .42), .07, .07, WE, 6), ast((0, 4.78, .42), (.38, 4.62, .36), .07, .07, WE, 6)]
    L += [ei((0, 3.5, .05), (2.2, .6, .7), S3, 14), ei((0, 3.4, .72), (.42, .42, .22), GO, 12)] + krone(np.array((0, 6.75, -1.5)), 1.15, 1.2, 7, .13)
    bau('stk_riese', L)
    # Übrig bleibt ein kleiner Junge. Der Mantel liegt wie ein See um ihn herum
    HT, HR, HB = (250, 206, 172), (118, 84, 78), (146, 104, 92)
    def junge(froh):
        L = [scheibe(0, .16, 1.05, .8, MA, ML, 18), scheibe(.14, .5, .56, .3, MA, None, 16), ei((0, .66, 0), (.36, .13, .32), ML, 12), ei((0, .64, .27), (.08, .08, .05), GO, 8)]
        for k in range(9): w = k * .698; L.append(ei((math.sin(w) * .86, .1, math.cos(w) * .8), (.32, .12, .28), MA if k % 2 else MD, 8))
        L += [ei((0, 1.05, 0), (.37, .36, .34), HT, 16), ei((0, 1.2, -.08), (.4, .3, .36), HR, 14), ei((-.2, 1.3, .16), (.2, .13, .16), HB, 9), ei((.16, 1.34, .17), (.22, .12, .16), HR, 9), ei((.02, 1.45, 0), (.18, .14, .18), HB, 8)]
        L += [ei((v * .37, 1.04, 0), (.07, .09, .06), HT, 8) for v in (-1, 1)] + [ei((v * .23, .95, .28), (.07, .05, .04), (255, 160, 150), 8) for v in (-1, 1)] + [ei((0, 1.0, .35), (.045, .04, .04), (238, 180, 150), 7)]
        if froh:
            L += [ast((v * .14 - .06, 1.06, .33), (v * .14, 1.11, .345), .02, .02, DU, 5) for v in (-1, 1)] + [ast((v * .14, 1.11, .345), (v * .14 + .06, 1.06, .33), .02, .02, DU, 5) for v in (-1, 1)] + [ei((0, .89, .31), (.11, .07, .05), (150, 52, 70), 10)]
            for v in (-1, 1): L += [ast((v * .3, .55, .06), (v * .66, 1.12, .12), .12, .17, MA, 9), ei((v * .7, 1.2, .13), (.1, .1, .09), HT, 8)]
        else:
            L += [ei((v * .14, 1.07, .31), (.065, .085, .05), DU, 10) for v in (-1, 1)] + [ei((v * .14 - .02, 1.1, .355), (.022, .026, .014), WE, 6) for v in (-1, 1)] + [ast((v * .08, 1.215, .325), (v * .21, 1.17, .3), .017, .013, HR, 5) for v in (-1, 1)]
            L += [ast((-.06, .87, .325), (0, .895, .335), .016, .016, (150, 72, 80), 5), ast((0, .895, .335), (.06, .87, .325), .016, .016, (150, 72, 80), 5), ei((.2, .97, .32), (.03, .045, .02), (170, 220, 250), 7)]
            for v in (-1, 1): L += [ast((v * .3, .5, .08), (v * .13, .4, .4), .13, .15, MA, 9)]
        K = krone(np.array((0., 0., 0.)), .2, .22, 6, .025); w = .28 if not froh else -.12; c, s_ = math.cos(w), math.sin(w)
        return L + [([np.array((p[0] * c - p[1] * s_, p[0] * s_ + p[1] * c, p[2])) + (-.05 if froh else .1, 1.5, 0) for p in P], N, C) for P, N, C in K]
    bau('stk_junge', junge(False)); bau('stk_junge_froh', junge(True))
    # Die Flöte: der erste Klangstein
    H1, H2 = (232, 178, 104), (176, 112, 64)
    bau('stk_floete', [ast((0, .1, 0), (0, 1.5, 0), .13, .15, H1, 12), ast((0, 1.5, 0), (0, 1.92, 0), .17, .11, H2, 12), ast((0, .02, 0), (0, .2, 0), .19, .15, H2, 12), ast((0, 1.46, 0), (0, 1.54, 0), .19, .19, GO, 12), kasten((0, 1.66, .13), (.1, .07, .06), DU)] + [ei((0, .36 + .17 * k, .135), (.045, .045, .03), DU, 7) for k in range(6)])
    # Seine alte Spieluhr und die Spiegel im Saal
    bau('stk_uhr', [kasten((0, .22, 0), (.42, .22, .32), H2), kasten((0, .46, 0), (.47, .04, .37), GO), kasten((0, .22, .33), (.2, .1, .02), GO), ast((.42, .25, 0), (.62, .25, 0), .035, .035, GD, 6), ast((.62, .25, 0), (.62, .48, 0), .035, .035, GD, 6), ei((.62, .52, 0), (.06, .06, .06), SA_, 7), scheibe(.5, .05, .2, .2, WE, WE, 14), ast((0, .55, 0), (0, .72, 0), .16, .07, (255, 150, 170), 10), ei((0, .82, 0), (.09, .1, .09), HT, 9), ei((0, .87, -.02), (.1, .08, .1), HR, 8)] + [ast((v * .07, .7, 0), (v * .2, .86, .03), .025, .02, HT, 5) for v in (-1, 1)])
    L = [ei((0, 1.55, 0), (.86, 1.5, .1), GO, 26), ei((0, 1.55, .06), (.72, 1.34, .08), (196, 214, 238), 26), kasten((0, .1, 0), (.7, .1, .3), GD), ei((0, 3.1, .02), (.24, .2, .1), GO, 10), ei((0, 3.1, .1), (.1, .1, .06), SA_, 8)]
    L += [ast((-.42, 1.7, .14), (-.1, 2.35, .14), .05, .03, WE, 5), ast((-.3, 1.4, .145), (.12, 2.2, .145), .03, .02, WE, 5)] + [ei((v * .84, 1.55 + h, .02), (.12, .16, .08), GD, 8) for v in (-1, 1) for h in (-.7, .7)]
    bau('stk_spiegel', L)

def portal():
    """Arena: der Steinring zur nächsten Karte und das Licht darin, das sich dreht"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    S1, S2, S3, GO, GD = (176, 164, 188), (146, 132, 162), (206, 196, 214), (255, 206, 84), (214, 150, 52)
    L = [scheibe(0, .16, 1.75, 1.6, S2, S1, 22), scheibe(.16, .14, 1.35, 1.22, S1, S3, 20)]
    for k in range(16):
        w = k * 6.2832 / 16 + .196; x, y = math.sin(w), math.cos(w)
        if y < -.86: continue
        L.append(ei((x * 1.42, 1.72 + y * 1.42, 0), (.33, .31, .3), (S1, S2, S3)[k % 3], 9))
    for k, c in enumerate(((132, 214, 110), (96, 176, 140), (170, 222, 255), (255, 206, 84), (206, 150, 240), (255, 150, 96), (255, 120, 140))):  # je Karte ein Stein
        w = (k - 3) * .52; L.append(ei((math.sin(w) * 1.42, 1.72 + math.cos(w) * 1.42, .27), (.13, .13, .1), c, 9))
    for v in (-1, 1): L += [kasten((v * 1.12, .52, 0), (.34, .4, .36), S2), kasten((v * 1.12, .96, 0), (.4, .07, .42), GO), ei((v * 1.12, .55, .36), (.14, .14, .06), GD, 8)]
    L += [ei((0, 3.3, 0), (.3, .34, .28), GO, 10), ei((0, 3.3, .24), (.13, .16, .1), (255, 244, 200), 8)]
    bau('portal', L)
    L = [ei((0, 0, 0), (1.16, 1.16, .05), (112, 84, 206), 26), ei((0, 0, .03), (.86, .86, .05), (146, 116, 236), 22)]
    for a in range(3):
        for k in range(10): w = a * 2.0944 + k * .36; r = .12 + k * .102; g = .2 - .012 * k; L.append(ei((math.sin(w) * r, math.cos(w) * r, .07), (g, g, .05), ((226, 214, 255), (182, 232, 255), (255, 226, 160))[a], 8))
    L.append(ei((0, 0, .1), (.2, .2, .06), (255, 255, 246), 10))
    bau('portal_licht', L)
    # Krone über den Starken: dick, rot-golden, von oben gut zu sehen
    L = [scheibe(0, .16, .34, .37, GO, GD, 16)]
    for k in range(6): w = k * 1.0472; q = np.array((math.sin(w) * .35, .14, math.cos(w) * .35)); L += [ast(q, q * (1.18, 1, 1.18) + (0, .3, 0), .11, .03, GO, 6), ei(q * (1.2, 1, 1.2) + (0, .33, 0), (.07, .07, .07), (238, 84, 96), 7)]
    bau('starkkrone', L)

def wilde():
    """Arena: Bombenträger, Kippstein und Golem"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    DU, WE, GO, RO = (50, 38, 66), (255, 252, 242), (255, 206, 84), (238, 92, 84)
    def auge(x, y, z, g, pup=DU): return [ei((x, y, z), (g, g * 1.15, g * .55), WE, 10), ei((x * .92, y - g * .1, z + g * .4), (g * .5, g * .62, g * .3), pup, 8)]
    # Bombenträger: runder kleiner Kerl mit Topfschnitt, die Arme hoch. Die Bombe liegt darüber und ist ein eigenes Teil
    HA, HD, HO = (246, 178, 96), (222, 142, 66), (104, 86, 170)
    L = [ei((0, .5, 0), (.42, .4, .36), HA, 14), ei((0, .3, .02), (.44, .26, .38), HO, 14), ast((-.42, .3, 0), (-.1, .72, .3), .05, .05, GO, 6), ast((.42, .3, 0), (.1, .72, .3), .05, .05, GO, 6)]
    L += [ei((v * .2, .07, .06), (.16, .1, .22), DU, 9) for v in (-1, 1)] + [ei((0, .92, .02), (.4, .34, .36), HA, 14)] + auge(-.15, .97, .31, .11) + auge(.15, .97, .31, .11)
    L += [ei((0, .82, .36), (.13, .07, .05), (120, 40, 56), 9), kasten((-.04, .85, .39), (.035, .03, .02), WE), kasten((.05, .85, .39), (.035, .03, .02), WE)]  # breites Grinsen mit zwei Zähnen
    for v in (-1, 1): L += [ast((v * .36, .62, 0), (v * .5, 1.05, .03), .1, .09, HA, 9), ast((v * .5, 1.05, .03), (v * .36, 1.42, .04), .09, .08, HA, 9), ei((v * .35, 1.46, .04), (.12, .1, .12), HD, 9), ast((v * .26, 1.12, -.06), (v * .5, 1.3, -.16), .13, .03, HD, 8)]
    bau('wl_traeger', L)
    L = [ei((0, .52, 0), (.52, .52, .52), (62, 56, 84), 18), ei((-.18, .74, .3), (.13, .1, .08), (168, 166, 200), 9), ei((0, .55, .5), (.17, .17, .05), RO, 10), ei((0, .55, .54), (.07, .08, .03), WE, 8), ast((0, .98, 0), (0, 1.12, 0), .15, .13, GO, 10), ast((0, 1.1, 0), (.12, 1.3, 0), .045, .04, (226, 206, 170), 6), ast((.12, 1.3, 0), (.26, 1.36, 0), .04, .035, (226, 206, 170), 6)]
    bau('wl_bombe', L)
    # Kippstein: hohe Platte, vorn ein Gesicht, hinten eine Zielscheibe aus Moos. Der Fuß steht bei y 0
    S1, S2, S3, MO, MH = (170, 168, 190), (142, 138, 164), (196, 196, 212), (124, 190, 104), (166, 220, 128)
    q = np.random.default_rng(31)
    L = [kasten((0, 1.3, 0), (.7, 1.25, .3), S1), ei((0, 2.5, 0), (.7, .42, .3), S1, 14), kasten((0, .12, 0), (.78, .14, .38), S2)]
    for k in range(16): v = -1 if k % 2 else 1; L.append(ei((v * (.66 + q.uniform(0, .08)), .3 + .15 * k, q.uniform(-.12, .12)), (q.uniform(.12, .2), q.uniform(.13, .22), q.uniform(.22, .32)), (S1, S2, S3)[k % 3], 8))
    L += auge(-.3, 1.92, .3, .17) + auge(.3, 1.92, .3, .17) + [ast((-.52, 2.3, .32), (-.12, 2.14, .34), .07, .06, S2, 6), ast((.52, 2.3, .32), (.12, 2.14, .34), .07, .06, S2, 6)]
    L += [ast((-.3, 1.34, .3), (0, 1.44, .32), .055, .055, DU, 6), ast((0, 1.44, .32), (.3, 1.34, .3), .055, .055, DU, 6), ei((-.16, 1.64, .33), (.11, .08, .06), S3, 7), ei((.05, 1.62, .33), (.12, .09, .07), S3, 7)]
    L += [ei((0, 1.4, -.3), (.56, .6, .05), MO, 18), ei((0, 1.4, -.33), (.38, .41, .05), WE, 16), ei((0, 1.4, -.36), (.22, .24, .05), RO, 14)]  # hierher springen
    L += [ei((-.35, 2.78, -.05), (.3, .13, .28), MO, 9), ei((.1, 2.88, 0), (.36, .13, .3), MH, 9), ei((.42, 2.72, .06), (.2, .1, .22), MO, 8)]
    bau('wl_kipp', L)
    # Golem: Felsbrocken mit Moosschultern und glühendem Kern, der Arm ist ein eigenes Teil mit der Schulter bei 0
    B1, B2, B3, KE = (150, 132, 142), (124, 108, 122), (176, 160, 164), (126, 230, 226)
    L = [ei((0, 1.55, 0), (1.0, .85, .72), B1, 14), ei((0, .95, 0), (.74, .5, .58), B2, 13), ei((-.62, 1.95, 0), (.55, .46, .5), B3, 11), ei((.62, 1.95, 0), (.55, .46, .5), B3, 11), ei((-.6, 2.28, -.03), (.44, .16, .42), MO, 10), ei((.6, 2.28, -.03), (.44, .16, .42), MO, 10), ei((.36, 2.36, .1), (.2, .12, .2), MH, 8)]
    L += [ei((0, 2.42, .12), (.44, .4, .4), B1, 13), ei((0, 2.3, .34), (.4, .22, .24), B3, 11), ast((-.4, 2.62, .42), (.4, 2.62, .42), .1, .1, B2, 8)] + [ei((v * .17, 2.46, .5), (.09, .1, .05), KE, 9) for v in (-1, 1)] + [ast((-.18, 2.18, .55), (.18, 2.18, .55), .035, .035, DU, 6)]
    L += [ei((v * .42, .3, .04), (.34, .36, .38), B2, 11) for v in (-1, 1)] + [ei((v * .42, .08, .1), (.38, .12, .44), B1, 11) for v in (-1, 1)]
    for a, b in (((-.5, 1.2, .62), (-.2, 1.5, .72)), ((.52, 1.75, .6), (.3, 1.5, .7)), ((.1, 1.0, .58), (.05, 1.25, .72))): L.append(ast(a, b, .035, .045, KE, 5))
    bau('wl_golem', L)
    bau('wl_kern', [ei((0, 1.52, .66), (.3, .3, .16), KE, 13), ei((0, 1.52, .78), (.16, .16, .07), WE, 10)])
    bau('wl_arm', [ei((0, 0, 0), (.32, .32, .32), B2, 10), ast((0, -.1, 0), (0, -.72, .1), .24, .27, B1, 10), ei((0, -1.08, .16), (.46, .42, .46), B3, 12)] + [ei((x, -1.32, .42), (.13, .15, .16), B1, 8) for x in (-.22, 0, .22)] + [ei((0, -.98, -.2), (.3, .2, .16), MO, 8)])
    bau('wl_fels', [ei((0, .55, 0), (.62, .56, .58), B1, 9), ei((.3, .7, .2), (.36, .34, .34), B3, 7), ei((-.3, .45, .16), (.34, .3, .36), B2, 7), ei((-.06, 1.0, 0), (.36, .14, .32), MO, 8)])

def jux():
    """Spaß-Level der Arena: Torten, Riesenkrug, Vielfraß, Ballons, Piñata, Hüpfburg, bunte Buden. Weiß ist, was im Spiel eine Farbe bekommt"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def kreis(n, f): return [f(2 * math.pi * k / n, k) for k in range(n)]
    GO, GD, WE, RO, DU, H1, H2 = (255, 210, 90), (214, 152, 56), (255, 252, 244), (238, 84, 96), (58, 42, 70), (196, 134, 80), (132, 84, 54)
    BUNT = [(255, 122, 140), (255, 206, 96), (126, 214, 150), (120, 190, 255), (206, 150, 255)]
    CR, ROSA, BI = (255, 248, 236), (255, 164, 194), (240, 196, 128)
    # Torte zum Werfen, liegt flach, Mitte im Nullpunkt
    bau('ju_torte', [scheibe(-.2, .05, .5, .5, GD, GO, 16), scheibe(-.15, .17, .42, .42, BI, None, 16), scheibe(.02, .12, .43, .4, ROSA, CR, 16)] + kreis(8, lambda w, k: ei((math.sin(w) * .33, .17, math.cos(w) * .33), (.1, .08, .1), CR, 7)) + [ei((0, .18, 0), (.17, .1, .17), CR, 9), kugel((0, .32, 0), .1, RO, 1, 8), ast((0, .38, 0), (.05, .52, 0), .014, .012, (96, 150, 78), 5)])
    # Sahnegesicht: Klecks, schaut nach +z, zwei Gucklöcher und eine Kirsche obendrauf
    bau('ju_sahne', [ei((0, 0, 0), (.36, .34, .17), CR, 12)] + kreis(7, lambda w, k: ei((math.sin(w) * .32, math.cos(w) * .3, -.02), (.13 + .03 * (k % 2), .12, .12), CR, 8)) + [ei((-.12, -.36, .02), (.06, .13, .06), CR, 7), ei((.16, -.32, .02), (.05, .1, .05), CR, 7), ei((.02, .1, .15), (.1, .08, .07), ROSA, 8), kugel((-.08, .24, .12), .075, RO, 1, 8)] + [ei((x, .03, .16), (.055, .075, .04), DU, 7) for x in (-.14, .14)])
    bau('ju_klecks', [ei((0, .03, 0), (.5, .06, .44), CR, 12)] + kreis(6, lambda w, k: ei((math.sin(w) * (.5 + .12 * (k % 2)), .025, math.cos(w) * (.46 + .1 * (k % 2))), (.16, .045, .14), CR, 7)) + [ei((.1, .08, .06), (.15, .07, .13), ROSA, 8), kugel((-.16, .12, .1), .08, RO, 1, 7)])
    # Goldene Vase und Knallkrug
    bau('ju_vase', [scheibe(0, .07, .24, .24, GD, None, 14), scheibe(.07, .3, .2, .4, GO, None, 14), scheibe(.37, .22, .4, .36, GO, None, 14), scheibe(.59, .22, .36, .16, GO, None, 14), scheibe(.81, .16, .16, .27, GO, (120, 74, 40), 14)] + [scheibe(.42, .1, .415, .41, RO, None, 14)] + kreis(6, lambda w, k: ei((math.sin(w) * .41, .47, math.cos(w) * .41), (.06, .06, .06), WE, 6)) + [ast((v * .3, .74, 0), (v * .46, .56, 0), .045, .045, GD, 7) for v in (-1, 1)] + [ast((v * .46, .56, 0), (v * .38, .4, 0), .045, .045, GD, 7) for v in (-1, 1)])
    bau('ju_knall', [scheibe(0, .14, .26, .4, (226, 78, 78), None, 14), scheibe(.14, .32, .4, .5, (238, 96, 88), None, 14), scheibe(.46, .16, .5, .38, (238, 96, 88), None, 14), scheibe(.62, .1, .38, .26, (226, 78, 78), (96, 40, 60), 14), scheibe(.7, .06, .3, .3, GO, None, 14), ast((0, .7, 0), (.1, .98, .04), .035, .03, (240, 226, 190), 6), zacken((0, .38, .5), .2, .46, .05, GO), zacken((0, .38, -.5), .2, .46, .05, GO)])
    # Riesenkrug mit Flicken, darin schnarcht ein Kobold (die Mütze schaut heraus). Drei Risse kommen einzeln dazu
    T1, T2, BL = (226, 138, 90), (246, 176, 116), (120, 196, 226)
    bau('ju_riese', [scheibe(0, .3, .9, 1.3, T1, None, 22), scheibe(.3, .55, 1.3, 1.62, T1, None, 22), scheibe(.85, .36, 1.62, 1.66, (252, 236, 204), None, 22), scheibe(1.21, .62, 1.66, 1.4, T1, None, 22), scheibe(1.83, .42, 1.4, .98, T1, None, 22), scheibe(2.25, .2, .94, 1.0, T2, None, 22), scheibe(2.45, .18, 1.16, 1.12, T2, (74, 44, 48), 22)] + kreis(10, lambda w, k: ei((math.sin(w) * 1.66, 1.03, math.cos(w) * 1.66), (.13, .13, .13), BL if k % 2 else RO, 8)) + [ast((v * 1.3, 1.95, 0), (v * 1.86, 1.7, 0), .13, .13, T2, 8) for v in (-1, 1)] + [ast((v * 1.86, 1.7, 0), (v * 1.66, 1.2, 0), .13, .13, T2, 8) for v in (-1, 1)])
    def riss(w, y, n): x = [(w + .1 * ((k * 7) % 3 - 1), y - .24 * k) for k in range(n)]; r = lambda yy: 1.66 if .85 < yy < 1.25 else 1.66 - abs(yy - 1.05) * .36; return [ast((math.sin(a) * r(b), b, math.cos(a) * r(b)), (math.sin(c) * r(d), d, math.cos(c) * r(d)), .055, .045, (96, 46, 50), 5) for (a, b), (c, d) in zip(x, x[1:])]
    bau('ju_riss1', riss(.2, 1.9, 5) + riss(2.6, 1.7, 4)); bau('ju_riss2', riss(-.5, 1.75, 6) + riss(1.1, 1.5, 4)); bau('ju_riss3', riss(.65, 2.0, 7) + riss(-1.2, 1.9, 6) + riss(3.4, 1.8, 5))
    # Vielfraß: runder Kerl mit Lätzchen, Mund offen, Mund zu mit dicken Backen, satt
    F, FD, FL = (150, 128, 214), (116, 96, 178), (196, 178, 240)
    leib = [ei((0, 1.55, 0), (1.62, 1.5, 1.4), F, 20), ei((0, 1.2, .62), (1.12, 1.02, .95), FL, 16)] + [ei((v * .66, .16, .5), (.46, .2, .62), FD, 11) for v in (-1, 1)] + [ei((v * 1.62, 1.5, .3), (.34, .62, .36), F, 11) for v in (-1, 1)] + [ei((v * 1.66, .98, .62), (.27, .25, .27), FL, 10) for v in (-1, 1)]
    leib += [ast((v * .74, 2.86, -.06), (v * 1.02, 3.36, -.1), .2, .05, (255, 226, 150), 8) for v in (-1, 1)] + [ei((0, 3.05, -.1), (.34, .3, .3), (238, 112, 96), 10), ei((.14, 3.25, -.12), (.2, .24, .2), (250, 140, 110), 9)]
    latz = [ei((0, 1.16, 1.28), (.62, .56, .32), WE, 14), zacken((0, 1.16, 1.62), .3, .48, .05, RO)]
    def guck(y, g): return [ei((v * .42, y, 1.02), (g, g * 1.15, g * .6), WE, 11) for v in (-1, 1)] + [ei((v * .38, y - .02, 1.02 + g * .5), (g * .5, g * .6, g * .3), DU, 9) for v in (-1, 1)]
    bau('ju_viel_auf', leib + latz + guck(2.55, .26) + [ei((0, 1.98, 1.06), (.66, .48, .44), (92, 38, 62), 16), ei((0, 1.76, 1.3), (.4, .16, .22), (240, 118, 134), 11)] + [ei((x, 2.32, 1.38), (.12, .12, .08), WE, 8) for x in (-.3, 0, .3)])
    bau('ju_viel_zu', leib + latz + guck(2.55, .24) + [ei((v * .72, 2.0, 1.0), (.42, .38, .36), FL, 12) for v in (-1, 1)] + [ei((v * .72, 2.02, 1.32), (.17, .11, .06), (255, 150, 170), 8) for v in (-1, 1)] + mund(2.0, 1.42, .2, 'offen'))
    bau('ju_viel_satt', leib + latz + augen(.42, 2.5, 1.1, .26, 'froh') + [ei((v * .78, 2.12, 1.12), (.2, .13, .08), (255, 150, 170), 8) for v in (-1, 1)] + mund(2.02, 1.38, .44, 'froh') + [ei((.2, 1.7, 1.4), (.14, .08, .06), CR, 7), ei((-.3, 1.86, 1.36), (.1, .07, .06), CR, 7)])
    # Ballon mit Knoten und Schnur, weiß. Goldener mit Stern, Konfettiballon mit Punkten
    kn = lambda f: [ast((0, -.5, 0), (0, -.6, 0), .04, .09, f, 6), ast((0, -.6, 0), (.05, -.9, .02), .016, .016, (150, 140, 160), 4), ast((.05, -.9, .02), (-.03, -1.25, 0), .016, .016, (150, 140, 160), 4)]
    bau('ju_ballon', [ei((0, 0, 0), (.42, .5, .42), WE, 14), ei((-.15, .2, .3), (.08, .12, .05), (255, 255, 255), 6)] + kn(WE))
    bau('ju_ballon_gold', [ei((0, 0, 0), (.46, .52, .46), GO, 14), zacken((0, .02, .44), .26, .48, .06, WE), zacken((0, .02, -.44), .26, .48, .06, WE)] + kn(GD))
    bau('ju_ballon_bunt', [ei((0, 0, 0), (.5, .54, .5), WE, 14)] + [ei((math.sin(w) * math.cos(h) * .48, math.sin(h) * .52, math.cos(w) * math.cos(h) * .48), (.09, .09, .09), BUNT[k % 5], 7) for k, (w, h) in enumerate([(k * 2.4, -1 + k * .16) for k in range(13)])] + kn(RO))
    # Piñata: ein dickes Zuckerpony aus bunten Fransen, hängt an der Schnur
    P = [ei((0, 0, 0), (1.35, .8, .72), BUNT[0], 16), ei((1.28, .72, 0), (.52, .62, .46), BUNT[1], 13), ei((1.72, .52, 0), (.42, .32, .36), CR, 11)]
    P += [ei((-1.02 + .41 * k, .05, 0), (.17, .84 - .05 * abs(k - 2.5), .76 - .05 * abs(k - 2.5)), BUNT[(k + 1) % 5], 14) for k in range(6)]
    P += [scheibe(-1.36, .72, .27, .24, BUNT[k % 5], None, 10, 1, (x, 0, z)) for k, (x, z) in enumerate(((-.78, .34), (-.78, -.34), (.72, .34), (.72, -.34)))] + [scheibe(-1.46, .16, .28, .28, GO, None, 10, 1, (x, 0, z)) for x in (-.78, .72) for z in (-.34, .34)]
    P += [ei((1.0 - .2 * k, 1.16 - .13 * k, 0), (.2, .24, .17), BUNT[(k + 3) % 5], 9) for k in range(5)] + [ast((-1.28, .2, 0), (-1.74, -.32, 0), .2, .1, BUNT[4], 8), ast((-1.24, .3, 0), (-1.86, .02, 0), .16, .08, BUNT[2], 8)]
    P += [ei((1.42, .86, v * .4), (.09, .12, .06), DU, 8) for v in (-1, 1)] + [ast((1.1, 1.2, v * .24), (1.06, 1.52, v * .32), .12, .04, BUNT[1], 7) for v in (-1, 1)] + [ast((.05, .7, 0), (0, 1.25, 0), .05, .05, H2, 6)]
    bau('ju_pinata', P)
    bau('ju_seil', [ast((0, 0, 0), (0, 1, 0), .05, .05, (222, 184, 130), 6)])
    for nr, f in (('', BUNT[0]), ('2', BUNT[1]), ('3', BUNT[3])): bau('ju_bonbon' + nr, [ei((0, 0, 0), (.15, .13, .13), f, 9), ei((0, 0, 0), (.05, .14, .14), WE, 9), ast((.12, 0, 0), (.28, 0, 0), .03, .11, f, 6), ast((-.12, 0, 0), (-.28, 0, 0), .03, .11, f, 6)])
    # Hüpfburg: Wulst für den Rand (zwei Meter), Eckturm mit Fähnchen
    bau('ju_wulst', [ast((-.86, .5, 0), (.86, .5, 0), .52, .52, WE, 14)])
    bau('ju_turm', [scheibe(0, 2.6, .8, .74, WE, None, 16)] + [ei((0, y, 0), (.88, .24, .88), WE, 14) for y in (.2, .95, 1.7, 2.45)] + [scheibe(2.6, 1.15, .96, .06, RO, None, 16), ast((0, 3.7, 0), (0, 4.4, 0), .035, .03, GD, 5), kasten((.32, 4.18, 0), (.3, .19, .02), GO)])
    # Bude mit gestreifter Markise und Wimpel für den Jahrmarkt, schaut nach +z
    S = [kasten((0, .55, 0), (1.5, .55, .7), H1), kasten((0, 1.14, .1), (1.62, .07, .86), H2)] + [kasten((v * 1.44, 1.6, z), (.07, 1.05, .07), H2) for v in (-1, 1) for z in (-.6, .7)]
    S += [([np.array((x[0], x[1] * math.cos(.42) - x[2] * math.sin(.42) + 2.75, x[1] * math.sin(.42) + x[2] * math.cos(.42) + .15)) for x in P2], N2, C2) for k in range(8) for P2, N2, C2 in (kasten((-1.575 + .45 * k, 0, 0), (.225, .05, 1.05), RO if k % 2 else WE),)]
    S += [ei((-1.575 + .45 * k, 2.3, 1.12), (.225, .16, .06), RO if k % 2 else WE, 8) for k in range(8)] + [ei((-1 + .5 * k, 1.36, .3), (.17, .17, .17), BUNT[k], 8) for k in range(5)]
    bau('ju_bude', S)
    bau('ju_mast', [scheibe(0, 4.4, .09, .06, WE, None, 8), kugel((0, 4.5, 0), .16, GO, 1, 9), scheibe(0, .16, .3, .22, H2, None, 10)] + [ast((math.sin(k * 1.4) * .085, .5 + k * .52, math.cos(k * 1.4) * .085), (math.sin(k * 1.4 + 1.2) * .085, .76 + k * .52, math.cos(k * 1.4 + 1.2) * .085), .035, .035, RO, 5) for k in range(7)])
    bau('ju_faehnchen', [kasten((0, -.05, 0), (.17, .05, .02), WE), kasten((0, -.15, 0), (.12, .05, .02), WE), kasten((0, -.25, 0), (.07, .05, .02), WE), kasten((0, -.33, 0), (.03, .04, .02), WE)])

def staubkristalle():
    """Staubkristall zum Einsammeln: geschliffene Spitze oben und unten, violett. Golden: zählt fünf"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def spitze(m, r, oben, unten, F, schief=(0, 0)):
        L = []
        for q in range(6):
            a, b = q * math.pi / 3, (q + 1) * math.pi / 3; A, B = ([math.cos(w) * r, 0, math.sin(w) * r] for w in (a, b)); w = (a + b) / 2
            for hoch, vz in ((oben, 1), (-unten, -1)):
                o = np.array((schief[0] * vz, hoch, schief[1] * vz)); n = np.array((math.cos(w) * .8, .55 * vz, math.sin(w) * .8))
                E = [np.array(A), o, np.array(B)]
                if np.dot(np.cross(E[1] - E[0], E[2] - E[0]), n) < 0: E.reverse()  # sonst sieht man nur die Rückseite
                L.append(([np.array(m) + p for p in E], [n] * 3, [F[(q * 2 + (vz < 0)) % len(F)] + (255,)] * 3))
        return L
    for name, F in (('staubkristall', ((206, 158, 255), (244, 226, 255), (166, 112, 246), (224, 190, 255), (150, 98, 232))), ('staubgold', ((255, 214, 96), (255, 246, 190), (246, 176, 58), (255, 230, 140), (232, 156, 44)))):
        bau(name, spitze((0, 0, 0), .3, .52, .4, F) + spitze((.27, -.12, .1), .13, .26, .2, F, (.05, .02)) + spitze((-.24, -.16, -.12), .11, .22, .18, F, (-.05, -.02)))

def basar():
    """7-2: Ameisenlöwe mit Trichter und Sandball, Wüstenfuchs Fips, Krüge, Datteln und der Basar"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + np.array(m, float) for p in P], N, C) for P, N, C in L]
    S1, S2, S3, S4 = (246, 212, 146), (232, 190, 122), (255, 232, 178), (206, 156, 96)
    GO, GD, WE, DU, RO, TU, LI = (255, 206, 92), (226, 160, 58), (255, 250, 238), (52, 40, 66), (232, 88, 84), (66, 178, 178), (148, 108, 196)
    H1, H2 = (166, 116, 78), (124, 84, 62)
    # Trichter: steil und dunkel, mit einem dicken Kragen. Der Treibsand dagegen ist flach und hat eine Spirale. Radius 1,7
    P, N, C = [], [], []
    ring = [(0.0, .02, (120, 78, 62)), (.55, .03, (150, 98, 72)), (1.0, .10, S4), (1.32, .34, S2), (1.52, .40, S3), (1.78, .26, S1), (2.15, .02, S1)]
    for a, b in zip(ring, ring[1:]):
        for q in range(28):
            w1, w2 = q * math.tau / 28, (q + 1) * math.tau / 28; h = lambda w, y, r: y * (1 + .16 * math.sin(w * 5 + r * 3)) if r > .9 else y
            e = [np.array((math.cos(w) * r[0], h(w, r[1], r[0]), math.sin(w) * r[0])) for r, w in ((a, w1), (b, w1), (b, w2), (a, w2))]; f = [r[2] + (255,) for r in (a, b, b, a)]
            for t in ((0, 1, 2), (0, 2, 3)):
                n = np.cross(e[t[1]] - e[t[0]], e[t[2]] - e[t[0]]); l = np.linalg.norm(n)
                if l < 1e-9: continue
                t = t if n[1] > 0 else t[::-1]; n = n / l * (1 if n[1] > 0 else -1); P += [e[i] for i in t]; N += [n] * 3; C += [f[i] for i in t]
    bau('oa_trichter', [(P, N, C)])
    # Ameisenlöwe: dicker, pelziger Hintern, flacher Kopf, riesige Zangen (eigenes Teil). Schaut nach z, Füße bei 0
    L1, L2, L3, L4 = (176, 112, 74), (212, 150, 98), (130, 80, 62), (244, 200, 140)
    L = [ei((0, .5, -.35), (.62, .48, .66), L1, 14), ei((0, .62, -.42), (.54, .4, .54), L2, 12), ei((0, .5, .3), (.4, .3, .34), L3, 12), ei((0, .58, .62), (.46, .28, .34), L2, 13), ei((0, .52, .74), (.34, .18, .26), L4, 10)]
    L += [ast((math.cos(w) * .5 * k, .62 + .32 * math.sin(w), -.35 - .22 * q), (math.cos(w) * .74 * k, .7 + .46 * math.sin(w), -.42 - .3 * q), .035, .01, L3, 4) for q in range(3) for k in (1 - .12 * q,) for w in (q * .3 + v * .52 for v in range(7))]
    L += augen(.22, .82, .74, .13, 'böse') + mund(.5, .98, .14, 'böse') + [ei((v * .36, .6, .84), (.07, .05, .04), (244, 160, 150), 7) for v in (-1, 1)] + [t for v in (-1, 1) for t in (ast((v * .16, .84, .66), (v * .3, 1.16, .74), .035, .025, L3, 5), kugel((v * .3, 1.18, .74), .06, GO, 1, 7))]
    for v in (-1, 1):
        for z, a in ((.34, .5), (.02, .1), (-.34, -.35)): L += [ast((v * .4, .42, z), (v * .82, .56, z + a * .5), .08, .06, L3, 6), ast((v * .82, .56, z + a * .5), (v * 1.04, .04, z + a), .055, .03, L3, 6)]
    bau('oa_loewe', L)
    # eine Zange, die Wurzel im Nullpunkt, zeigt nach z und biegt sich nach -x. Gespiegelt für die andere Seite
    for name, v in (('oa_zange1', 1), ('oa_zange2', -1)):
        B = [(0, 0, 0), (.16 * v, .02, .2), (.2 * v, .04, .44), (.06 * v, .05, .66), (-.1 * v, .05, .74)]
        bau(name, [ast(a, b, .1 - q * .019, .085 - q * .02, (L3, L3, (96, 58, 56), (96, 58, 56))[q], 7) for q, (a, b) in enumerate(zip(B, B[1:]))] + [ast((.18 * v, .03, .3), (.04 * v, .03, .36), .04, .012, WE, 5), ast((.17 * v, .04, .48), (.03 * v, .04, .5), .035, .012, WE, 5)])
    z = np.random.default_rng(3)
    bau('oa_ball', [kugel((0, .34, 0), .34, S2, 1, 12)] + [ei((math.cos(w) * math.cos(h) * .3, .34 + math.sin(h) * .3, math.sin(w) * math.cos(h) * .3), (z.uniform(.08, .13),) * 3, (S1, S3, S4)[q % 3], 6) for q in range(14) for w, h in ((q * 2.4, -1.1 + q * .17),)])
    # Fips: Fennek mit riesigen Ohren, Weste, Fez und buschigem Schwanz. Schaut nach z, 1,5 m hoch samt Ohren
    F1, F2, F3 = (240, 172, 96), (255, 238, 208), (196, 118, 66)
    L = [ei((0, .42, 0), (.27, .34, .23), F1, 12), ei((0, .4, .1), (.18, .26, .16), F2, 10), ei((0, .92, .03), (.31, .26, .27), F1, 13), ei((0, .84, .2), (.2, .14, .18), F2, 10), ast((0, .84, .3), (0, .83, .44), .09, .05, F2, 8), kugel((0, .86, .48), .05, DU, 1, 8)]
    L += [t for v in (-1, 1) for t in (ast((v * .2, 1.08, -.02), (v * .4, 1.5, -.06), .14, .05, F1, 9), ast((v * .21, 1.1, .045), (v * .375, 1.42, .0), .085, .03, (250, 178, 160), 7), ei((v * .23, .88, .22), (.07, .05, .04), (250, 170, 150), 7))]
    L += augen(.12, .97, .265, .07) + mund(.77, .37, .08) + [ast((v * .07, .83, .4), (v * .3, .86 + q * .05, .36), .01, .004, DU, 4) for v in (-1, 1) for q in (-1, 1)]
    L += [t for v in (-1, 1) for t in (ei((v * .19, .5, .05), (.12, .26, .2), LI, 9), ast((v * .24, .6, .06), (v * .38, .38, .22), .075, .06, F1, 7), kugel((v * .39, .36, .24), .075, F3, 1, 8), ast((v * .12, .16, 0), (v * .13, .05, .02), .09, .08, F3, 7), ei((v * .13, .05, .08), (.09, .06, .15), F3, 8))] + [ast((v * .08, .3, .2), (v * .1, .68, .19), .02, .02, GO, 5) for v in (-1, 1)]
    L += [scheibe(1.14, .2, .15, .12, RO, None, 12), kugel((0, 1.35, 0), .03, GO, 1, 6), ast((0, 1.36, 0), (.17, 1.27, .05), .012, .012, GO, 4), ei((.18, 1.2, .05), (.03, .07, .03), GO, 6)]
    L += [ei((0, .36, -.34), (.13, .15, .24), F1, 9), ei((0, .52, -.55), (.17, .24, .17), F1, 10), ei((0, .76, -.6), (.11, .15, .11), F2, 9)]
    bau('oa_fuchs', L)
    # Krug zum Verstecken: Öffnung unten, man hebt ihn hoch. Muster rundum gleich, sonst könnte man ihn wiedererkennen
    T1, T2, T3 = (206, 116, 78), (232, 150, 104), (168, 86, 62)
    L = [scheibe(0, .14, .52, .58, T3, None, 18), scheibe(.14, .5, .58, .62, T1, None, 18), scheibe(.64, .28, .62, .4, T1, None, 18), scheibe(.92, .12, .27, .24, T1, None, 14), scheibe(1.04, .1, .33, .33, T2, T3, 14), scheibe(.26, .05, .6, .605, GO, None, 18), scheibe(.56, .05, .625, .625, GO, None, 18)]
    L += [ei((math.cos(w) * .6, .435, math.sin(w) * .6), (.07, .075, .07), (WE, TU)[q % 2], 6) for q in range(12) for w in (q * math.tau / 12,)] + [t for v in (-1, 1) for t in (ast((v * .3, 1.08, 0), (v * .6, .98, 0), .05, .05, T2, 6), ast((v * .6, .98, 0), (v * .58, .72, 0), .05, .05, T2, 6))]
    bau('oa_krug', L)
    # Dattel: weiß, sie bekommt die Farbe des Mitspielers. Der Stiel bleibt grün
    bau('oa_dattel', [ei((0, .42, 0), (.27, .4, .27), WE, 12), ei((-.09, .55, .17), (.07, .12, .05), (255, 255, 255), 7)])
    bau('oa_stiel', [scheibe(.78, .05, .13, .1, (110, 160, 96), None, 8), ast((0, .8, 0), (.05, 1.02, 0), .035, .025, H2, 5), ei((.17, .98, 0), (.16, .025, .08), (120, 186, 110), 7)])
    # Teppich für die Krüge, 23 mal 3,4 m, mit Fransen an den Enden
    L = [kasten((0, .012, 0), (11.5, .012, 1.75), (168, 62, 84)), kasten((0, .018, 0), (11.2, .012, 1.5), (226, 170, 96)), kasten((0, .024, 0), (11.05, .012, 1.36), (150, 52, 78))]
    L += [([np.array(p) for p in e], [np.array((0, 1., 0))] * 3, [f + (255,)] * 3) for q in range(15) for f in ((TU, LI, (240, 140, 90))[q % 3],) for x in (-9.8 + q * 1.4,) for e in (((x - .5, .04, 0), (x, .04, .95), (x + .5, .04, 0)), ((x + .5, .04, 0), (x, .04, -.95), (x - .5, .04, 0)))]
    L += [ast((v * 11.5, .02, -1.65 + q * .3), (v * 11.95, .015, -1.65 + q * .3), .035, .02, GO, 4) for v in (-1, 1) for q in range(12)]
    bau('oa_teppich', L)
    # Zwei Marktstände: gestreiftes Dach, Früchte, Lampen
    def stand(D1, D2, waren):
        L = [ast((x, 0, z), (x, 2.2 if z < 0 else 1.9, z), .06, .05, H2, 6) for x in (-1.2, 1.2) for z in (-.6, .75)] + [kasten((0, .45, .45), (1.25, .42, .3), H1), kasten((0, .9, .45), (1.34, .05, .42), (206, 158, 104))]
        for q in range(8):
            f = (D1, D2)[q % 2]; x = -1.4 + q * .35; e = [np.array(p, float) for p in ((x, 2.3, -.75), (x + .35, 2.3, -.75), (x + .35, 1.92, 1.0), (x, 1.92, 1.0))]; n = np.array((0, .97, .21))
            L += [([e[i] for i in t], [n] * 3, [f + (255,)] * 3) for t in ((0, 2, 1), (0, 3, 2))] + [([e[i] - (0, .03, 0) for i in t[::-1]], [-n] * 3, [tuple(int(c * .7) for c in f) + (255,)] * 3) for t in ((0, 2, 1), (0, 3, 2))] + [ei((x + .175, 1.9, 1.0), (.175, .14, .03), f, 8)]
        return L + waren
    obst = [kugel((-.95 + q * .19 + .06 * (r % 2), 1.03 + .1 * (r == 1), .3 + r * .2), .1, ((250, 160, 70), (226, 88, 84), (150, 190, 90))[(q // 4 + r) % 3], 1, 7) for r in range(2) for q in range(11)]
    lampen = [t for q, f in enumerate((GO, TU, (240, 130, 160), LI)) for x in (-.9 + q * .6,) for t in (ei((x, 1.12, .45), (.15, .18, .15), f, 9), scheibe(.94, .06, .12, .1, GD, None, 8, 1, (x, 0, .45)), kugel((x, 1.33, .45), .05, GD, 1, 6))]
    bau('oa_stand1', stand(RO, WE, obst)); bau('oa_stand2', stand(TU, GO, lampen))
    # Kissen und Laternenmast
    bau('oa_kissen', [ei((0, .16, 0), (.46, .16, .46), LI, 12), ei((0, .22, 0), (.36, .13, .36), (186, 148, 226), 10)] + [kugel((v * .34, .15, u * .34), .06, GO, 1, 6) for v in (-1, 1) for u in (-1, 1)])
    bau('oa_mast', [ast((0, 0, 0), (0, 2.5, 0), .07, .05, H2, 7), ast((0, 2.45, 0), (.5, 2.6, 0), .045, .03, H2, 6), ast((.5, 2.6, 0), (.5, 2.35, 0), .015, .015, GD, 4), ei((.5, 2.14, 0), (.15, .2, .15), (255, 226, 130), 10), scheibe(2.3, .07, .13, .06, GD, None, 8, 1, (.5, 0, 0)), scheibe(1.9, .06, .08, .12, GD, None, 8, 1, (.5, 0, 0))])

def wueste():
    """Welt 7, die Flimmerwüste: Treibsand, Rollskorpion, Teppich mit Fransen, Geier, Kamel Trudi, Wüstenmaus und die Kulisse"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def an(L, m): return [([np.array(p) + np.array(m, float) for p in P], N, C) for P, N, C in L]
    def ry(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0] * c + p[2] * s_, p[1], -p[0] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def netz2(f, n, m, farbe):  # Fläche aus f(u, v), beide 0 bis 1. Glatte Normalen, farbe(u, v, Punkt)
        P, N, C = [], [], []; e = .5 / max(n, m)
        def nn(u, v):
            a = np.array(f(min(1, u + e), v)) - np.array(f(max(0, u - e), v)); b = np.array(f(u, min(1, v + e))) - np.array(f(u, max(0, v - e))); k = np.cross(b, a); l = np.linalg.norm(k); k = k / l if l > 1e-9 else np.array((0, 1., 0)); return k if k[1] >= 0 else -k
        for i in range(n):
            for k in range(m):
                q = [(i / n, k / m), ((i + 1) / n, k / m), ((i + 1) / n, (k + 1) / m), (i / n, (k + 1) / m)]; p = [np.array(f(*x), float) for x in q]; no = [nn(*x) for x in q]
                for t in ((0, 1, 2), (0, 2, 3)):
                    if np.dot(np.cross(p[t[1]] - p[t[0]], p[t[2]] - p[t[0]]), no[t[0]]) < 0: t = t[::-1]
                    for z in t: P.append(p[z]); N.append(no[z]); C.append(tuple(int(max(0, min(255, c))) for c in farbe(*q[z], p[z])) + (255,))
        return P, N, C
    S1, S2, S3, S4 = (246, 212, 146), (232, 190, 122), (255, 232, 178), (214, 166, 104)  # Sand
    F1, F2, F3, F4 = (226, 150, 92), (204, 122, 78), (244, 184, 122), (182, 102, 72)  # Sandstein
    V1, V2, V3, V4 = (128, 88, 176), (170, 128, 212), (96, 62, 142), (206, 176, 236)  # Skorpion
    GO, GD, WE, DU, RO, TU = (255, 206, 92), (226, 160, 58), (255, 250, 238), (52, 40, 66), (232, 88, 84), (66, 178, 178)
    H1, H2 = (166, 116, 78), (124, 84, 62)
    # Treibsand: flacher Trichter mit Spirale, Radius 2,1. Der Rand liegt etwas höher, die Mitte ist dunkel
    def trichter(u, v): r = 2.35 * v; w = u * 6.2832; return math.cos(w) * r, .02 + .17 * math.exp(-((r - 1.98) / .2) ** 2) + .012 * v, math.sin(w) * r
    def wirbel(u, v, p):
        r = 2.35 * v; s = .5 + .5 * math.sin(3 * u * 6.2832 + 5.2 * math.sqrt(max(r, 0))); t = min(1, r / 1.9); s = s * s * (3 - 2 * s); a = np.array(F4) * .7 * (1 - t) + np.array(F2) * t; b = np.array(F1) * (1 - t) + np.array(S3) * t
        return np.array(S1) if r > 2.2 else a * (1 - s) + b * s
    bau('wu_sand', [netz2(trichter, 48, 14, wirbel)])
    bau('wu_sandring', [ei((math.cos(w) * .62, .05, math.sin(w) * .62), (.27, .16, .24), (S1, S3, S2)[q % 3], 7) for q in range(9) for w in (q * .698,)])  # Sandkragen um alles, was steckt
    # Rollskorpion: flacher Leib, Scheren, acht Beine. Der Schwanz ist ein eigenes Teil und dreht sich um seine Wurzel
    L = [ei((0, .36, .05), (.5, .27, .52), V1, 14), ei((0, .43, .1), (.42, .25, .42), V2, 12)] + [ei((0, .4 - q * .025, -.3 - q * .2), (.4 - q * .07, .21 - q * .02, .17), (V1, V3, V1)[q], 11) for q in range(3)] + [ast((-.3 + q * .03, .6 - q * .05, -.05 - q * .2), (.3 - q * .03, .6 - q * .05, -.05 - q * .2), .03, .03, V4, 5) for q in range(2)]
    L += augen(.17, .63, .38, .15) + mund(.4, .57, .13, 'böse') + [ei((v * .33, .45, .47), (.08, .05, .04), (244, 150, 178), 7) for v in (-1, 1)] + [ast((v * .27, .82, .42), (v * .1, .76, .52), .035, .03, V3, 5) for v in (-1, 1)]
    for v in (-1, 1):
        L += [ast((v * .36, .3, .36), (v * .66, .34, .62), .09, .08, V1, 7), ei((v * .72, .36, .84), (.2, .17, .25), V2, 10), ast((v * .62, .37, .98), (v * .6, .37, 1.24), .1, .03, V1, 7), ast((v * .82, .37, .98), (v * .72, .37, 1.28), .09, .03, V1, 7)]
        for q, z in enumerate((.24, .04, -.16, -.36)): L += [ast((v * .4, .3, z), (v * .74, .42, z * 1.5), .05, .04, V3, 5), ast((v * .74, .42, z * 1.5), (v * .92, .03, z * 1.9), .04, .025, V3, 5)]
    bau('wu_skorpion', L)
    B = [(0, 0, 0), (0, .24, -.26), (0, .56, -.4), (0, .92, -.38), (0, 1.22, -.18), (0, 1.36, .12)]
    L = [ei(b, (.2 - q * .012, .19 - q * .01, .2 - q * .012), V2 if q % 2 else V1, 10) for q, b in enumerate(B)] + [ei((0, 1.35, .32), (.21, .2, .22), GD, 11), ast((0, 1.32, .44), (0, 1.12, .72), .11, .015, GO, 8), kugel((.07, 1.46, .36), .05, WE, 1, 6)]
    bau('wu_schwanz', L)
    # Eingerollt: ein Rad um die x-Achse, die Mitte liegt im Nullpunkt
    L = [ei((0, math.cos(w) * .5, math.sin(w) * .5), (.44, .27, .27), (V1, V2)[q % 2], 11) for q in range(8) for w in (q * .7854,)] + [t for q in range(8) for w in (q * .7854 + .39,) for t in (ast((-.3, math.cos(w) * .73, math.sin(w) * .73), (.3, math.cos(w) * .73, math.sin(w) * .73), .055, .055, GO if q % 2 else V4, 6),)]
    L += [ei((v * .32, 0, 0), (.2, .36, .36), V3, 12) for v in (-1, 1)] + [t for v in (-1, 1) for t in (ei((v * .5, .1, .1), (.07, .13, .13), WE, 9), ei((v * .56, .1, .12), (.04, .065, .065), DU, 7))] + [ast((0, .72, 0), (0, .98, .16), .12, .02, GO, 8)]
    bau('wu_rad', L)
    # Teppich: Bahnen von 0,5 m, quer zur Flugrichtung x. Damit wellt er sich
    TR, TB, TC = (196, 58, 78), (52, 96, 160), (255, 226, 160)
    for nr, (f, g, h) in enumerate(((TR, TB, GO), (TB, TR, TC))):
        L = [kasten((0, 0, 0), (.262, .045, .92), f), kasten((0, .012, 0), (.262, .045, .66), g), kasten((0, .022, 0), (.262, .045, .5), f)] + [kasten((0, .03, z), (.262, .045, .035), GO) for z in (-.79, .79)] + [kasten((0, .035, z), (.15, .045, .15), h, .785) for z in (-.24, .24)] + [kasten((0, .042, z), (.075, .045, .075), WE, .785) for z in (-.24, .24)]
        bau(f'wu_bahn{nr + 1}', L)
    bau('wu_saum', [kasten((.06, .01, 0), (.09, .055, .94), GD)] + [t for q in range(10) for z in (-.85 + q * .189,) for t in (ast((.14, 0, z), (.34, -.04, z), .045, .035, GO, 5), ast((.34, -.04, z), (.6, -.15, z * 1.03), .035, .06, TC if q % 2 else GO, 5))])
    # Felsnadel: Spitze im Nullpunkt, 13 m nach unten. Breite wie in der Regel: 0,5 + 0,09 je Meter. Der Zapfen ist sie auf den Kopf gestellt
    for name, vz in (('wu_nadel', -1), ('wu_zapfen', 1)):
        z = np.random.default_rng(5 + vz); L = []; y = 0.; q = 0
        while y < 13:
            h = .7 + .55 * z.random(); r = .47 + .09 * y; r2 = r + .09 * h; f = (F1, F3, F2, F1, F4)[q % 5]; a, b = (y * vz, (y + h) * vz)
            L += [scheibe(min(a, b), h * 1.02, r * z.uniform(.95, 1.06) if vz > 0 else r2 * z.uniform(.95, 1.04), r2 * z.uniform(.95, 1.04) if vz > 0 else r * z.uniform(.95, 1.06), f, F3, 9, 1, (z.uniform(-.05, .05), 0, z.uniform(-.05, .05)))]; y += h; q += 1
        L += [ei((0, 0, 0), (.44, .2, .44), F3 if vz < 0 else F1, 9)]
        bau(name, L)
    W1, W2, W3 = (128, 128, 164), (160, 160, 194), (100, 98, 138)
    L = [ei(m, g, f, 11) for m, g, f in (((0, 0, 0), (.95, .62, .7), W1), ((-.68, -.08, .05), (.55, .42, .52), W3), ((.7, -.06, .05), (.56, .44, .52), W1), ((-.3, .42, -.05), (.56, .46, .5), W2), ((.38, .4, 0), (.5, .42, .48), W2), ((0, -.3, .1), (.8, .3, .55), W3))]
    L += augen(.24, .08, .66, .15, 'böse') + mund(-.2, .7, .16, 'böse') + [ei((v * .46, -.1, .66), (.1, .06, .05), (190, 150, 190), 7) for v in (-1, 1)]
    bau('wu_wolke', L)
    bau('wu_blitz', [ast(a, b, r1, r2, GO, 6) for a, b, r1, r2 in (((0, 0, 0), (.22, -.42, 0), .09, .08), ((.22, -.42, 0), (-.08, -.5, 0), .08, .08), ((-.08, -.5, 0), (.16, -1.1, 0), .08, .015))])
    # Ring, quer zur Flugrichtung x, Radius 1,75. Mit Schleife, damit man ihn als Geschenk der Mäuse erkennt
    L = [tuple(x[:36] for x in ast((0, math.cos(w) * 1.75, math.sin(w) * 1.75), (0, math.cos(w + .2618) * 1.75, math.sin(w + .2618) * 1.75), .13, .13, (GO, (255, 236, 160), GD)[q // 2 % 3], 7)) for q in range(24) for w in (q * .2618,)]
    L += [ei((0, 1.9, v * .24), (.1, .16, .24), RO, 8) for v in (-1, 1)] + [ei((0, 1.88, 0), (.13, .12, .11), (255, 140, 130), 7)] + [ast((0, 1.86, v * .1), (0, 1.52, v * .34), .06, .04, RO, 5) for v in (-1, 1)]
    bau('wu_ring', L)
    # Geier: krummer Hals, Halskrause, viel zu großer Schnabel. Schaut nach z, Flügel einzeln
    G1, G2, G3, HA = (92, 78, 104), (124, 106, 136), (70, 58, 82), (246, 176, 160)
    L = [ei((0, .1, -.1), (.36, .33, .5), G1, 12), ei((0, .0, .02), (.3, .26, .4), G2, 10), ei((0, .28, .3), (.3, .17, .2), WE, 10), ast((0, .3, .34), (0, .42, .62), .11, .1, HA, 7), ast((0, .42, .62), (0, .66, .66), .1, .11, HA, 7), ei((0, .78, .7), (.2, .19, .21), HA, 10)]
    L += augen(.1, .84, .84, .09, 'böse') + [ast((0, .73, .88), (0, .68, 1.16), .09, .06, GO, 7), ast((0, .68, 1.16), (0, .52, 1.24), .06, .015, GD, 6)] + [ast((v * .05, .95, .66), (v * .1, 1.1, .56), .03, .015, G3, 5) for v in (-1, 0, 1)]
    L += [ast((v * .1, .08, -.5), (v * .24, .02, -.95), .1, .05, G3, 6) for v in (-1, 0, 1)] + [t for v in (-1, 1) for t in (ast((v * .15, -.18, 0), (v * .16, -.42, .08), .045, .035, GD, 5), ast((v * .16, -.42, .08), (v * .16, -.45, .26), .035, .02, GD, 5))]
    bau('wu_geier', L)
    bau('wu_fluegel', [ei((.45, .02, 0), (.52, .07, .28), G1, 10)] + [ast((.3 + q * .19, 0, -.08), (.5 + q * .27, -.02, -.52 + q * .06), .1, .05, (G3, G2)[q % 2], 6) for q in range(4)] + [ast((.8, 0, .02), (1.3, 0, -.12), .1, .04, G3, 6)])
    # Kamel Trudi: zwei Höcker, Wimpern, bunte Decke. Schaut nach z, Schulter bei 1,5
    K1, K2, K3 = (222, 168, 110), (244, 206, 156), (176, 120, 80)
    L = [ei((0, 1.15, -.1), (.5, .46, .86), K1, 14), ei((0, 1.0, -.05), (.44, .36, .72), K2, 11), ei((0, 1.62, .22), (.28, .4, .28), K1, 10), ei((0, 1.62, -.46), (.28, .4, .28), K1, 10), kugel((0, 1.98, .22), .13, K3, 1, 8), kugel((0, 1.98, -.46), .13, K3, 1, 8)]
    L += [ei((0, 1.24, -.12), (.545, .4, .3), RO, 12), ei((0, 1.24, -.12), (.55, .37, .2), TU, 12)] + [kugel((v * .5, .93, -.12 + q * .12), .05, GO, 1, 6) for v in (-1, 1) for q in (-1, 0, 1)]
    L += [ast((0, 1.2, .62), (0, 1.45, 1.0), .24, .18, K1, 9), ast((0, 1.45, 1.0), (0, 2.0, 1.12), .18, .16, K1, 9), ei((0, 2.16, 1.2), (.26, .25, .3), K1, 12), ei((0, 2.05, 1.47), (.22, .17, .22), K2, 11)] + [ei((v * .07, 2.09, 1.67), (.03, .02, .02), K3, 6) for v in (-1, 1)] + [ei((0, 2.4, 1.1), (.15, .1, .14), K3, 8)]
    L += augen(.15, 2.27, 1.39, .1) + [ast((v * .15 + (q - .5) * .08, 2.38, 1.45), (v * .19 + (q - .5) * .16, 2.45, 1.5), .015, .01, DU, 4) for v in (-1, 1) for q in (0, 1)] + mund(1.97, 1.66, .1) + [ei((v * .27, 2.31, 1.08), (.12, .07, .05), K1, 7) for v in (-1, 1)]
    L += [t for v in (-1, 1) for z in (.42, -.62) for t in (ast((v * .27, .9, z), (v * .29, .5, z + .02), .15, .1, K1, 7), kugel((v * .29, .48, z + .02), .11, K3, 1, 7), ast((v * .29, .48, z + .02), (v * .29, .1, z), .09, .08, K2, 7), ei((v * .29, .07, z + .06), (.14, .08, .18), K3, 8))] + [ast((0, 1.3, -.92), (0, .9, -1.1), .05, .04, K1, 5), kugel((0, .84, -1.12), .09, K3, 1, 6)]
    L += [ast((0, 1.68, .98), (0, 1.63, 1.26), .05, .05, GO, 6), kugel((0, 1.54, 1.27), .09, GD, 1, 8)]
    bau('wu_kamel', L)
    # Wüstenmaus: riesige Ohren, Turban mit Feder, Schal, langer Schwanz mit Quaste
    M1, M2, OH = (236, 196, 140), (255, 236, 204), (250, 176, 166)
    L = [ei((0, .3, 0), (.24, .28, .21), M1, 11), ei((0, .26, .07), (.17, .21, .16), M2, 9), ei((0, .72, .04), (.26, .23, .24), M1, 12), ei((0, .66, .23), (.13, .1, .12), M2, 9), kugel((0, .69, .36), .045, (240, 110, 120), 1, 7)]
    L += [t for v in (-1, 1) for t in (ei((v * .34, .94, -.04), (.17, .27, .05), M1, 10), ei((v * .34, .94, 0), (.115, .2, .035), OH, 9))] + augen(.105, .76, .235, .068) + mund(.6, .33, .06) + [ast((v * .06, .66, .33), (v * .25, .68 + .04 * q, .31), .008, .006, H2, 4) for v in (-1, 1) for q in (-1, 1)]
    L += [ei((0, .93, .0), (.25, .13, .25), TU, 12), ei((0, 1.02, -.01), (.18, .11, .18), (110, 206, 200), 10), ast((-.22, .9, .1), (.2, .98, .14), .055, .055, WE, 6), kugel((0, .96, .22), .055, RO, 1, 7), ast((0, 1.0, .19), (.06, 1.26, .1), .035, .012, GO, 5)]
    L += [ei((0, .5, .03), (.21, .09, .19), RO, 10), ast((.1, .48, .17), (.14, .27, .23), .06, .05, RO, 6)] + [ei((v * .1, .05, .08), (.08, .055, .15), M2, 7) for v in (-1, 1)] + [ast((v * .2, .42, .06), (v * .26, .27, .17), .05, .045, M1, 6) for v in (-1, 1)] + [ast(a, b, .025, .02, M1, 5) for a, b in (((0, .12, -.18), (.1, .07, -.42)), ((.1, .07, -.42), (.02, .16, -.62)), ((.02, .16, -.62), (-.08, .36, -.64)))] + [ei((-.09, .42, -.63), (.06, .1, .06), H2, 7)]
    bau('wu_maus', L)
    # Kulisse. Dünen haben eine runde Seite und eine Kante, an der der Wind den Sand hinunterwirft
    def duene(b, h, t, saat):
        z = np.random.default_rng(saat); a1, a2 = z.uniform(0, 6, 2)
        def f(u, v):
            x, q = (u * 2 - 1), (v * 2 - 1); rand = max(0, 1 - x * x) ** 1.1; kamm = .22 * math.sin(x * 2.2 + a1); s = q - kamm; prof = max(0, 1 + s / (1 + kamm)) if s < 0 else max(0, 1 - s / (1 - kamm)) ** 1.9
            prof = prof * prof * (3 - 2 * prof) if s < 0 else prof
            return x * b, h * rand * prof * (1 + .12 * math.sin(x * 5 + a2)) - .06, q * t
        def farbe(u, v, p): x, q = (u * 2 - 1), (v * 2 - 1); s = q - .22 * math.sin(x * 2.2 + a1); w = .5 + .5 * math.sin(s * 34 + 2 * math.sin(x * 4)); a = np.array(S3 if s < 0 else S1, float); return a * (1 - .07 * w) - np.array((0, 8, 18)) * (0 if s < 0 else 1)
        return netz2(f, 16, 14, farbe)
    bau('wu_duene1', [duene(4.6, 1.7, 2.6, 1)]); bau('wu_duene2', [duene(3.2, 1.0, 2.0, 2)]); bau('wu_duene3', [duene(9, 3.6, 4.4, 3)])
    def fels(orte, saat):
        z = np.random.default_rng(saat); L = []
        for x, zz, r, h in orte:
            y = -.1; q = int(z.integers(5)); k = 0
            while y < h: d = z.uniform(.28, .5) * (1 + h * .12); g = r * (1 - .32 * max(0, y) / h) * z.uniform(.9, 1.08); L += ry([scheibe(y, d, g, g * .95, (F1, F3, F2, F1, F4)[(q + k) % 5], F3 if y + d >= h else F1, 9)], z.uniform(0, 1)) and an(ry([scheibe(y, d, g, g * .95, (F1, F3, F2, F1, F4)[(q + k) % 5], F3 if y + d >= h else F1, 9)], z.uniform(0, 1)), (x, 0, zz)); y += d; k += 1
        return L
    bau('wu_fels1', fels(((0, 0, .95, 2.2), (1.05, .35, .6, 1.2), (-.8, .5, .5, .7)), 1)); bau('wu_fels2', fels(((0, 0, .7, .7), (.75, .2, .42, .4)), 2)); bau('wu_fels3', fels(((0, 0, 1.5, 4.6), (1.7, .5, 1.0, 2.6), (-1.5, .3, .9, 3.2)), 3))
    KA, KB, KC, BL = (94, 170, 112), (70, 142, 98), (150, 206, 130), (255, 128, 156)
    def saeule(a, b, r): return [ast(a, b, r, r * .94, KA, 10)] + [ast(np.array(a) + (math.cos(w) * r * .93, 0, math.sin(w) * r * .93), np.array(b) + (math.cos(w) * r * .86, 0, math.sin(w) * r * .86), .03, .03, KC, 4) for w in (q * 1.047 + .3 for q in range(6))]
    def bluete(m, g=.12): m = np.array(m, float); return [ei(m + (math.cos(w) * g, .02, math.sin(w) * g), (g * .7, g * .45, g * .7), BL, 6) for w in (q * 1.2566 for q in range(5))] + [kugel(m + (0, .05, 0), g * .5, GO, 1, 6)]
    bau('wu_kaktus1', saeule((0, 0, 0), (0, 2.1, 0), .3) + saeule((.3, .95, 0), (.72, 1.0, 0), .17) + saeule((.72, 1.0, 0), (.74, 1.7, 0), .17) + saeule((-.28, .65, .05), (-.62, .7, .08), .15) + saeule((-.62, .7, .08), (-.64, 1.2, .08), .15) + bluete((0, 2.42, 0)) + bluete((.74, 1.88, 0), .09) + [ei((0, .02, 0), (.5, .1, .46), S1, 9)])
    bau('wu_kaktus2', [ei((0, .36, 0), (.42, .4, .42), KA, 12)] + [ast((math.cos(w) * .38, .12, math.sin(w) * .38), (math.cos(w) * .22, .7, math.sin(w) * .22), .035, .03, KC, 4) for w in (q * .7854 for q in range(8))] + bluete((0, .76, 0), .13) + [ei((.42, .2, .22), (.22, .21, .22), KB, 9)] + bluete((.42, .4, .22), .07))
    bau('wu_kaktus3', [ei((x, y, z), (g, g * 1.25, g * .45), f, 10) for x, y, z, g, f in ((0, .36, 0, .32, KA), (.24, .86, .02, .24, KB), (-.27, .82, .04, .22, KC), (.02, 1.18, .03, .18, KA))] + bluete((.3, 1.17, .02), .08) + bluete((-.32, 1.1, .04), .07))
    # Palme mit Datteln
    st = [(0, 0, 0), (.1, .75, 0), (.26, 1.45, .02), (.5, 2.1, .04), (.8, 2.7, .06)]; o = np.array(st[-1], float)
    L = [ast(a, b, .2 - q * .025, .17 - q * .025, (H1, (186, 136, 92))[q % 2], 8) for q, (a, b) in enumerate(zip(st, st[1:]))]
    for q in range(9):
        w = q * .698; d = np.array((math.cos(w), 0, math.sin(w))); quer = np.array((-d[2], 0, d[0])); p = [o, o + d * .6 + (0, .3, 0), o + d * 1.2 + (0, .12, 0), o + d * 1.65 + (0, -.38, 0)]
        for k in range(3):
            br = (.1, .24, .2, .02); f = (KA, KB, KC)[(q + k) % 3]; a, b = p[k], p[k + 1]; e = [a - quer * br[k], a + quer * br[k], b + quer * br[k + 1], b - quer * br[k + 1]]; ho = np.array((0, .06, 0))
            for t in ((0, 1, 2), (0, 2, 3)): L += [([e[i] for i in t], [np.array((0, 1., 0))] * 3, [f + (255,)] * 3), ([e[i] - ho * .1 for i in t[::-1]], [np.array((0, 1., 0))] * 3, [KB + (255,)] * 3)]
            L += [ast(a, b, .025, .02, KC, 4)]
    L += [kugel(o + (math.cos(w) * .2, -.14 - .07 * (q % 2), math.sin(w) * .2), .1, (206, 116, 58), 1, 7) for q in range(6) for w in (q * 1.047,)]
    bau('wu_palme', L)
    bau('wu_gras', [ast((x, 0, z), (x * 2.6, h, z * 2.6), .035, .01, f, 4) for x, z, h, f in ((0, 0, .5, (206, 186, 104)), (.09, .03, .44, (228, 206, 128)), (-.09, .04, .42, (184, 162, 88)), (.02, .1, .36, (228, 206, 128)), (-.05, -.09, .4, (206, 186, 104)), (.11, -.07, .32, (184, 162, 88)), (-.12, -.03, .3, (228, 206, 128)))])
    # Versunkener Wagen der Karawane, Zelt, Wasser der Oase
    L = [([np.array((p[0] * .92 - p[1] * .39, p[0] * .39 + p[1] * .92, p[2])) for p in P], [np.array((n[0] * .92 - n[1] * .39, n[0] * .39 + n[1] * .92, n[2])) for n in N], C) for P, N, C in [kasten((0, .55, 0), (.95, .07, .55), H1), kasten((0, .82, .52), (.95, .2, .05), H2), kasten((0, .82, -.52), (.95, .2, .05), H2), kasten((-.92, .82, 0), (.05, .2, .55), H1)] + [ei((0, 1.15, 0), (.9, .52, .5), WE, 12), ei((0, 1.17, 0), (.3, .53, .51), RO, 12)]]
    L += [ast((.62 + math.cos(w) * .42, .85 + math.sin(w) * .42, .7), (.62 + math.cos(w + .524) * .42, .85 + math.sin(w + .524) * .42, .7), .055, .055, H2, 5) for w in (q * .524 for q in range(12))] + [ast((.62 - math.cos(w) * .4, .85 - math.sin(w) * .4, .7), (.62 + math.cos(w) * .4, .85 + math.sin(w) * .4, .7), .035, .035, H1, 5) for w in (0, 1.047, 2.094)] + [ei((-.6, .0, 0), (.95, .3, .9), S1, 11), ei((.6, -.02, .5), (.6, .2, .4), S3, 9)]
    bau('wu_wagen', L)
    L = []
    for q in range(8):
        a, b = q * .7854, (q + 1) * .7854; f = (WE, RO)[q % 2]; A, B, O = [np.array((math.cos(w) * 1.35, 1.0, math.sin(w) * 1.35)) for w in (a, b)] + [np.array((0, 2.1, 0))]; n = np.array((math.cos((a + b) / 2) * .6, .8, math.sin((a + b) / 2) * .6))
        L += [([A, O, B], [n] * 3, [f + (255,)] * 3)]
        if q not in (1, 2): n2 = np.array((math.cos((a + b) / 2), .1, math.sin((a + b) / 2))); u = np.array((0, -1.0, 0)); L += [([A, B, B + u], [n2] * 3, [f + (255,)] * 3), ([A, B + u, A + u], [n2] * 3, [f + (255,)] * 3)]
        else: L += [([A, B, B + (0, -.18, 0)], [n] * 3, [f + (255,)] * 3), ([A, B + (0, -.18, 0), A + (0, -.18, 0)], [n] * 3, [f + (255,)] * 3)]
        L += [kugel(A, .07, GO, 1, 6)]
    L += [scheibe(0, .02, 1.3, 1.3, (120, 84, 110), None, 16), ast((0, 2.05, 0), (0, 2.45, 0), .04, .03, H2, 5), ei((.18, 2.36, 0), (.2, .09, .03), TU, 7)] + [ei((x, .14, z), (.32, .15, .3), f, 9) for x, z, f in ((-.4, .1, TU), (.35, -.2, GO), (.05, .45, RO))] + [ast((math.cos(w) * 1.33, 0, math.sin(w) * 1.33), (math.cos(w) * 1.33, 1, math.sin(w) * 1.33), .05, .05, H1, 5) for w in (.785, 2.356)]
    bau('wu_zelt', L)
    for nr, h in ((1, .95), (2, 1.75), (3, 2.9)):  # Hinaufspringen: Sandsteinsockel. Auf den höchsten hilft nur der Treibsand
        y = 0; L = []; k = 0
        while y < h - .12: d = min(h - .1 - y, .34 + .1 * (k % 2)); L += [scheibe(y, d, 1.32 - .04 * (k % 3), 1.26 - .04 * (k % 3), (F1, F3, F2)[k % 3], None, 14)]; y += d; k += 1
        L += [scheibe(h - .1, .1, 1.3, 1.24, F3, S3, 20), scheibe(h, .006, .92, .92, F1, F1, 20), scheibe(h + .006, .006, .8, .8, S3, S3, 20), scheibe(h + .012, .006, .5, .5, F1, F1, 18), scheibe(h + .018, .006, .38, .38, S1, S1, 16)]
        L += [zacken((0, .5 + q * .62 + (0 if nr == 1 else -.02), 1.26), .32, .5, .12, WE if nr < 3 else GO, 3) for q in range(nr)] + [ei((math.sin(w) * 1.35, .03, math.cos(w) * 1.35), (.42, .13, .26), S1 if q % 2 else S3, 8) for q, w in enumerate((.8, 1.9, 2.8, 4.1, 5.4))]
        bau(f'wu_podest{nr}', L)
    bau('wu_teich', [scheibe(.0, .03, 2.5, 2.4, S4, S4, 26), scheibe(.02, .03, 2.15, 2.12, (86, 190, 206), (86, 190, 206), 26), scheibe(.04, .02, 1.5, 1.45, (60, 162, 194), (60, 162, 194), 22, 1, (.1, 0, -.05))] + [ei((math.cos(w) * 2.3, .05, math.sin(w) * 2.3), (.26, .16, .22), (F3, F1, F2)[q % 3], 7) for q in range(13) for w in (q * .4833,)] + [ei((x, .07, z), (.3, .015, .28), KA, 9) for x, z in ((.9, .7), (-1.1, .3), (-.4, -1.2))] + bluete((.9, .11, .7), .1))

def grosse():
    """Arena: Troll, großer Magier, großer Bogenschütze, Kesselhexe mit Kessel und Schatzkobold"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    DU, WE, GO, RO = (50, 38, 66), (255, 252, 242), (255, 206, 84), (238, 92, 84)
    def auge(x, y, z, g, pup=DU, weiss=WE): return [ei((x, y, z), (g, g * 1.15, g * .55), weiss, 10), ei((x * .92, y - g * .1, z + g * .4), (g * .5, g * .62, g * .3), pup, 8)]
    # Troll: dicker Bauch, kleiner Kopf, Knubbelnase, zwei Hauer. Schultern bei x 1,02 und y 1,9
    H, HD, HL, FE, FD = (112, 164, 150), (84, 132, 126), (164, 206, 178), (150, 104, 72), (118, 80, 58)
    L = [ei((0, 1.2, .02), (.98, .92, .82), H, 16), ei((0, 1.1, .42), (.68, .68, .5), HL, 14), ei((0, 1.92, -.04), (.98, .46, .62), H, 14)]
    L += [ei((0, .72, .02), (.9, .4, .78), FE, 14), kasten((0, .56, .68), (.3, .34, .08), FD), ei((0, 1.0, .82), (.12, .1, .06), GO, 9)]
    L += [ei((v * .42, .3, .05), (.32, .36, .34), HD, 11) for v in (-1, 1)] + [ei((v * .44, .09, .16), (.36, .13, .42), H, 11) for v in (-1, 1)] + [ei((v * .44 + u, .1, .54), (.08, .07, .07), WE, 7) for v in (-1, 1) for u in (-.18, 0, .18)]
    L += [ei((0, 2.36, .3), (.52, .46, .46), H, 14), ei((0, 2.14, .5), (.46, .24, .32), HL, 12)] + [ast((v * .46, 2.42, .2), (v * .86, 2.62, .08), .13, .03, H, 8) for v in (-1, 1)]
    L += auge(-.2, 2.5, .68, .13) + auge(.2, 2.5, .68, .13) + [ei((0, 2.33, .84), (.17, .15, .16), (214, 140, 128), 11), ast((-.36, 2.72, .62), (-.08, 2.64, .78), .07, .06, FD, 7), ast((.36, 2.72, .62), (.08, 2.64, .78), .07, .06, FD, 7)]
    L += [ast((-.3, 2.08, .76), (.3, 2.08, .76), .035, .035, DU, 6)] + [ast((v * .24, 2.06, .78), (v * .27, 2.27, .82), .06, .02, WE, 7) for v in (-1, 1)]
    L += [ast((x, 2.74 - abs(x) * .3, .16), (x * 1.6, 3.08 - abs(x) * .5, .02), .1, .03, (236, 132, 84), 7) for x in (-.24, -.08, .08, .24)] + [ei((x, y, z), (.1, .09, .06), HD, 7) for x, y, z in ((-.7, 1.75, .5), (.62, 1.6, .56), (-.8, 1.3, .42))]
    bau('gr_troll', L)
    arm = [ei((0, 0, 0), (.32, .32, .32), H, 10), ast((0, -.1, 0), (0, -.66, .1), .23, .25, H, 10), ei((0, -.98, .18), (.33, .32, .34), HL, 11)] + [ast((0, -.6, .08), (0, -.78, .12), .28, .28, FE, 10)]
    bau('gr_trollarm', arm)
    KN = [ast((0, -1.0, -.1), (0, -1.06, .9), .1, .13, FD, 9), ast((0, -1.06, .8), (0, -1.12, 1.9), .2, .4, FE, 12), ei((0, -1.13, 2.02), (.42, .42, .32), (172, 124, 88), 12)]
    KN += [ast((.36 * math.sin(a), -1.1 + .36 * math.cos(a), z), (.54 * math.sin(a), -1.1 + .54 * math.cos(a), z + .04), .08, .02, WE, 6) for z in (1.5, 1.85) for a in (.4, 1.66, 2.9, 4.2, 5.4)] + [ast((0, -1.09, 1.1), (0, -1.1, 1.22), .29, .31, (92, 88, 110), 10)]
    bau('gr_trollkeule', arm + KN)
    bau('gr_keks', [scheibe(0, .14, .42, .42, (222, 166, 98), (236, 186, 116), 16)] + [ei((.24 * math.cos(a) * r, .15, .24 * math.sin(a) * r), (.075, .05, .075), (104, 66, 52), 7) for a, r in ((.3, 1), (1.5, 1.1), (2.7, .9), (3.9, 1.1), (5.1, 1), (0, 0))])
    # Magier: Kegelmantel, langer Bart. Der Hut sitzt bei y 2,2 und rutscht ihm über die Augen
    M1, M2, M3, HA, BA = (92, 78, 176), (66, 56, 140), (138, 118, 216), (240, 196, 160), (238, 238, 250)
    L = [scheibe(.0, 1.3, .86, .42, M1, M1, 20), ei((0, 1.32, 0), (.52, .4, .44), M1, 13), scheibe(-.02, .14, .92, .88, GO, M2, 20), ei((0, .02, 0), (.8, .16, .8), M2, 14)]
    L += [ei((.72 * math.sin(a) * (1 - y * .42), y, .72 * math.cos(a) * (1 - y * .42) + .02), (.09, .09, .05), GO, 7) for a, y in ((-.9, .5), (.75, .72), (.1, .3), (-2.4, .6), (2.3, .42), (3.1, .8), (1.5, .36), (-1.6, .82))]
    L += [ei((0, 1.86, .04), (.4, .4, .38), HA, 13), ei((0, 1.8, .42), (.12, .1, .13), (232, 150, 130), 9)] + auge(-.16, 1.96, .36, .115, (70, 50, 150)) + auge(.16, 1.96, .36, .115, (70, 50, 150))
    L += [ast((0, 1.62, .34), (0, .86, .62), .27, .05, BA, 11), ast((-.18, 1.64, .3), (-.24, 1.1, .5), .17, .04, BA, 9), ast((.18, 1.64, .3), (.24, 1.1, .5), .17, .04, BA, 9), ast((-.04, 1.7, .44), (-.42, 1.62, .36), .07, .02, BA, 7), ast((.04, 1.7, .44), (.42, 1.62, .36), .07, .02, BA, 7)]
    bau('gr_magus', L)
    L = [scheibe(0, .08, .62, .6, M2, M1, 22, 1, (0, 0, -.08)), scheibe(.07, .15, .45, .42, GO, GO, 18, 1, (0, 0, -.05)), ast((0, .2, -.05), (.05, .78, -.1), .4, .23, M1, 13), ast((.05, .78, -.1), (.34, 1.14, -.18), .22, .07, M1, 11), ei((.4, 1.17, -.16), (.13, .13, .13), GO, 9)]
    L += [ei((x, y, z), (.08, .08, .04), M3, 7) for x, y, z in ((-.16, .46, .24), (.2, .6, .16), (.02, .82, .12))]
    bau('gr_hut', L)
    L = [ast((0, 0, 0), (0, -.5, .28), .15, .24, M1, 11), scheibe(-.0, .01, .0, .0, M2), ei((0, -.56, .34), (.14, .14, .14), HA, 9), ast((0, -1.5, .42), (0, .5, .3), .05, .055, (164, 112, 74), 8)]
    L += [ast((.0, .5, .3), (.2 * v, .72, .3), .05, .04, GO, 7) for v in (-1, 1)] + [ei((0, .84, .3), (.2, .2, .2), (150, 230, 255), 12)] + [ast((.2 * v, .72, .3), (.1 * v, 1.08, .3), .04, .03, GO, 7) for v in (-1, 1)]
    bau('gr_stab', L)
    # Bogenschütze: lange Beine, grüner Umhang mit Kapuze, zwei gelbe Augen im Schatten, rote Feder
    G1, G2, LE, LD = (86, 146, 92), (62, 112, 78), (168, 116, 74), (126, 84, 58)
    L = [ast((v * .2, .82, 0), (v * .26, .14, .02), .13, .12, LD, 9) for v in (-1, 1)] + [ei((v * .27, .1, .12), (.17, .12, .28), LE, 10) for v in (-1, 1)]
    L += [ei((0, 1.24, 0), (.42, .56, .34), LE, 13), scheibe(.62, .5, .56, .4, G2, G2, 16), ast((-.34, 1.62, .2), (.3, .86, .34), .055, .055, GO, 7), ei((0, 1.6, -.04), (.56, .32, .42), G1, 13)]
    L += [ast((0, 1.62, -.26), (0, .55, -.52), .42, .5, G1, 12), ei((0, 2.06, 0), (.46, .46, .46), G1, 14), ast((0, 2.24, -.16), (0, 2.52, -.52), .28, .04, G1, 10), ei((0, 2.0, .24), (.33, .33, .26), (44, 34, 54), 12)]
    L += [ei((v * .13, 2.04, .46), (.075, .095, .05), (255, 226, 110), 9) for v in (-1, 1)] + [ast((.34, 2.3, .06), (.62, 2.86, -.16), .06, .015, RO, 7), ei((.52, 2.62, -.08), (.07, .22, .05), RO, 8)]
    L += [ast((-.24, 1.0, -.62), (-.42, 1.8, -.6), .17, .19, LD, 10)] + [ast((-.42 + u, 1.7, -.6), (-.5 + u * 1.4, 2.2, -.6), .025, .025, LE, 5) for u in (-.09, 0, .09)] + [ei((-.5 + u * 1.4, 2.2, -.6), (.05, .12, .05), WE, 6) for u in (-.09, 0, .09)]
    bau('gr_schuetz', L)
    n = 9; B = []  # der Bogen liegt quer vor ihm, beide Arme gehören dazu. Mitte bei 0, y 1,45
    for k in range(n):
        a, b = -1 + 2 * k / n, -1 + 2 * (k + 1) / n
        q = lambda u: (u * 1.18, .0, .82 - .5 * u * u + (.12 * max(0, abs(u) - .8) / .2))
        B.append(ast(q(a), q(b), .05 + .04 * (1 - abs(a)), .05 + .04 * (1 - abs(b)), (190, 124, 70), 8))
    B += [ei((0, 0, .82), (.13, .1, .1), GO, 9), ast((-.44, .12, .02), (-.08, .0, .74), .12, .1, G1, 9), ei((-.06, 0, .76), (.12, .12, .12), LE, 9), ast((.44, .12, .02), (.5, .04, .22), .12, .11, G1, 9), ast((.5, .04, .22), (.1, 0, .16), .11, .1, G1, 9), ei((.08, 0, .16), (.12, .12, .12), LE, 9)]
    B += [ast((v * 1.18, 0, .44), (.08, 0, .2), .014, .014, WE, 4) for v in (-1, 1)]
    bau('gr_bogen', B)
    bau('gr_pfeil', [ast((0, 0, -.7), (0, 0, .7), .045, .045, (214, 170, 116), 7), ast((0, 0, .66), (0, 0, 1.06), .15, .01, (196, 206, 224), 8)] + [ei((x, y, -.62), (.03 + abs(x) * .9, .03 + abs(y) * .9, .2), RO, 7) for x, y in ((-.09, 0), (.09, 0), (0, .09))])
    # Kesselhexe: rund, grüne Nase, großer Schlapphut mit Flicken, Kochlöffel in der Hand
    V1, V2, HG, OR = (126, 74, 140), (92, 54, 112), (160, 200, 120), (240, 150, 66)
    L = [scheibe(0, 1.0, .72, .38, V1, V1, 18), ei((0, 1.0, 0), (.46, .36, .4), V1, 12), scheibe(-.02, .12, .76, .73, V2, V2, 18), ei((0, .5, .48), (.3, .4, .12), WE, 11), ei((.1, .4, .59), (.07, .07, .03), OR, 7), ei((-.12, .6, .56), (.06, .06, .03), HG, 7)]
    L += [ei((0, 1.46, .04), (.4, .36, .38), HG, 13), ast((0, 1.44, .36), (.02, 1.38, .68), .12, .05, (140, 184, 104), 8), ei((.09, 1.5, .52), (.045, .045, .04), (118, 84, 84), 6)] + auge(-.17, 1.56, .33, .11, (120, 50, 130)) + auge(.17, 1.56, .33, .11, (120, 50, 130))
    L += [ast((-.2, 1.24, .37), (0, 1.2, .41), .03, .03, DU, 5), ast((0, 1.2, .41), (.22, 1.27, .36), .03, .03, DU, 5), kasten((.08, 1.2, .41), (.035, .045, .02), WE)] + [ast((v * .3, 1.62, -.04), (v * .52, 1.02, -.04), .16, .1, OR, 8) for v in (-1, 1)] + [ei((v * .54, .96, -.04), (.13, .15, .12), OR, 8) for v in (-1, 1)]
    L += [scheibe(1.8, .07, .6, .57, V2, V2, 20, 1, (0, 0, -.16)), ast((0, 1.84, -.14), (-.06, 2.2, -.22), .37, .23, V2, 12), ast((-.06, 2.2, -.22), (-.38, 2.48, -.34), .22, .06, V2, 10), scheibe(1.86, .12, .42, .39, OR, OR, 16, 1, (0, 0, -.14)), kasten((.17, 2.08, .1), (.08, .08, .05), HG, .3)]
    bau('gr_hexe', L)
    bau('gr_loeffel', [ast((0, 0, 0), (0, -.36, .24), .13, .11, V1, 9), ei((0, -.4, .28), (.12, .12, .12), HG, 9), ast((0, -.62, .22), (0, .52, .5), .045, .045, (196, 140, 92), 7), ei((0, .66, .54), (.17, .2, .09), (214, 160, 108), 10)])
    K1, K2, SU = (66, 62, 86), (92, 88, 116), (140, 226, 104)
    L = [ei((0, .66, 0), (.82, .5, .82), K1, 18), scheibe(1.06, .14, .74, .78, K2, K1, 22), scheibe(1.17, .05, .64, .64, SU, (176, 246, 130), 20)] + [ast((.5 * math.sin(a), .3, .5 * math.cos(a)), (.68 * math.sin(a), .0, .68 * math.cos(a)), .12, .1, K2, 8) for a in (.5, 2.6, 4.7)]
    L += [ei((x, 1.23, z), (r, r * .8, r), (206, 255, 160), 9) for x, z, r in ((-.3, .2, .16), (.26, .3, .11), (.12, -.3, .19), (-.2, -.24, .1))] + auge(-.24, .8, .74, .14, (60, 120, 50), (196, 250, 150)) + auge(.24, .8, .74, .14, (60, 120, 50), (196, 250, 150)) + [ast((-.26, .5, .78), (.26, .5, .78), .05, .05, (30, 26, 42), 6)]
    L += [ei((v * .86, .92, 0), (.12, .16, .1), K2, 9) for v in (-1, 1)] + [ast((.44 * math.sin(a), .04, .44 * math.cos(a)), (.2 * math.sin(a + 2.6), .16, .2 * math.cos(a + 2.6)), .09, .08, (140, 92, 62), 7) for a in (0, 1.25, 2.5, 3.75, 5.0)]
    bau('gr_kessel', L)
    bau('gr_flasche', [ei((0, .22, 0), (.24, .24, .24), (196, 120, 226), 12), ast((0, .4, 0), (0, .62, 0), .09, .08, (216, 170, 236), 8), scheibe(.62, .1, .09, .1, (190, 136, 90), (190, 136, 90), 10), ei((.08, .26, .17), (.07, .07, .05), WE, 7)])
    # Schatzkobold: klein, goldene Zipfelmütze, Augenmaske, ein Sack doppelt so groß wie er
    GM, GD, KO, SA, SD = (246, 190, 70), (214, 148, 48), (150, 190, 104), (176, 132, 96), (140, 100, 74)
    L = [ei((0, .52, .06), (.36, .38, .32), (190, 84, 96), 12), ei((0, .36, .06), (.38, .1, .34), GD, 11)] + [ei((v * .18, .1, .12), (.14, .12, .22), (96, 66, 60), 9) for v in (-1, 1)]
    L += [ei((0, 1.0, .14), (.36, .33, .33), KO, 13)] + [ast((v * .3, 1.02, .1), (v * .72, 1.16, .0), .11, .02, KO, 7) for v in (-1, 1)] + [ei((0, 1.05, .32), (.33, .12, .18), (62, 50, 80), 11)] + auge(-.14, 1.06, .46, .09) + auge(.14, 1.06, .46, .09) + [ei((0, .95, .5), (.09, .08, .1), (128, 166, 88), 8), ast((-.14, .83, .43), (.14, .83, .43), .03, .03, DU, 5), kasten((.05, .82, .45), (.03, .035, .02), WE)]
    L += [ast((0, 1.2, .1), (.0, 1.5, -.02), .33, .16, GM, 11), ast((0, 1.5, -.02), (.26, 1.62, .1), .15, .05, GM, 9), ei((.32, 1.62, .13), (.09, .09, .09), WE, 8)]
    L += [ei((0, .98, -.58), (.66, .64, .56), SA, 15), ast((0, 1.5, -.5), (0, 1.74, -.42), .2, .3, SA, 10), scheibe(1.52, .1, .23, .23, RO, RO, 12, 1, (0, 0, -.48)), ei((.34, .92, -1.0), (.17, .17, .08), SD, 8)] + [ast((v * .34, .66, .1), (v * .3, .98, -.24), .1, .09, KO, 8) for v in (-1, 1)]
    L += [ei((x, 2.0, z), (.11, .07, .11), GO, 8) for x, z in ((-.12, -.4), (.1, -.34), (.02, -.52), (-.02, -.28))] + [ei((.16, 2.02, -.48), (.09, .12, .08), (120, 220, 240), 7)]
    bau('gr_schatz', L)

def sturm():
    """7-3: Pfosten am Seil, Steppenläufer, Melone, das schwere Tor, Sonnenplatte, Pyramide und Rüdiger mit der Schlafmütze"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def rx(L, w): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array((p[0], p[1] * c - p[2] * s_, p[1] * s_ + p[2] * c)); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    def an(L, m): return [([np.array(p) + np.array(m, float) for p in P], N, C) for P, N, C in L]
    S1, S2, S3, S4 = (246, 212, 146), (232, 190, 122), (255, 232, 178), (214, 166, 104)
    F1, F2, F3, F4 = (226, 150, 92), (204, 122, 78), (244, 184, 122), (182, 102, 72)
    GO, GD, WE, DU, RO, TU = (255, 206, 92), (226, 160, 58), (255, 250, 238), (52, 40, 66), (232, 88, 84), (66, 178, 178)
    H1, H2, H3 = (176, 122, 80), (124, 84, 62), (206, 158, 104)
    # Pfosten: dick, mit Seilwicklung und rotem Tuch oben
    L = [ast((0, -.2, 0), (0, 1.55, 0), .19, .16, H1, 9), kugel((0, 1.62, 0), .2, H3, .7, 9), scheibe(.02, .16, .42, .3, F2, None, 10)]
    L += [scheibe(.72 + q * .11, .1, .215, .215, (S3, S2)[q % 2], None, 12) for q in range(4)] + [ast((.18, 1.38, 0), (.3, 1.16, .1), .1, .05, RO, 6), scheibe(1.3, .12, .2, .2, RO, None, 10)]
    bau('st_pfosten', L)
    # Steppenläufer: Knäuel aus krummen Zweigen um den Nullpunkt
    z = np.random.default_rng(11); L = [kugel((0, 0, 0), .4, (150, 108, 66), 1, 8)]
    for q in range(34):
        a = z.normal(size=3); a /= np.linalg.norm(a); b = z.normal(size=3); b -= a * np.dot(a, b); b /= np.linalg.norm(b); f = ((206, 164, 96), (176, 130, 74), (228, 190, 120))[q % 3]; r = z.uniform(.62, .84)
        W = [a * math.cos(w) * r + b * math.sin(w) * r for w in (-.75, -.25, .25, .75)]; ohne = lambda T, n=2 * len(kugel((0, 0, 0), 1, f, 1, 6)[0]): tuple(x[:-n] for x in T); L += [ohne(ast(u, v, .042, .034, f, 4)) for u, v in zip(W, W[1:])]  # ohne die runden Enden, die sieht keiner
    bau('st_laeufer', L)
    # Melone: grün mit hellen Streifen, Stiel. Unten bei 0
    M1, M2, M3 = (84, 170, 92), (150, 214, 118), (56, 126, 76)
    P, N, C = ei((0, .4, 0), (.5, .4, .42), M1, 20); C = [((M2 if math.sin(6 * math.atan2(p[2] / .42, (p[1] - .4) / .4) + .5 * math.sin(9 * p[0])) > .25 else M1)) + (255,) for p in P]
    bau('st_melone', [(P, N, C), ast((.46, .42, 0), (.62, .52, .04), .04, .03, M3, 5), ei((.63, .6, .1), (.12, .03, .09), M2, 6), ei((-.12, .66, .18), (.12, .05, .06), (220, 250, 200), 6)])
    # Schweres Tor quer zum Weg (Weg nach x, Tor entlang z, 12 m). Rahmen fest, Platte hebt sich
    L = []
    for v in (-1, 1):
        for q in range(3): L.append(kasten((0, .55 + q * 1.1, v * 4.75 + (q % 2) * .06), (.62 - q * .03, .53, .74), (F1, F3, F2)[q]))
        L += [kasten((0, 3.42, v * 4.75), (.76, .15, .9), F4), kasten((0, .85, v * 6.3), (.5, .85, .9), F2), kasten((0, 1.76, v * 6.3), (.58, .1, .98), F3), ei((.0, 3.75, v * 4.75), (.3, .26, .3), GO, 10)]
    L += [kasten((0, 3.85, 0), (.55, .36, 5.6), F3), kasten((0, 4.27, 0), (.66, .09, 5.8), F4)] + [kasten((0, 3.85, -4 + q * 1.6), (.6, .22, .3), (TU, GO)[q % 2]) for q in range(6)]
    bau('st_rahmen', L)
    L = [kasten((0, 1.6, z), (.3, 1.6, .98), (F1, F2, F1, F2)[q]) for q, z in enumerate((-3, -1, 1, 3))] + [kasten((0, h, 0), (.36, .13, 4), GD) for h in (.3, 1.6, 2.95)]
    for v in (-1, 1):
        L += [t for y in (.72, 1.12) for t in (ast((-.36, y, v * 2.2 - .3), (-.62, y, v * 2.2 - .3), .07, .07, GD, 6),)] + [ast((-.62, .92, v * 2.2 - .5), (-.62, .92, v * 2.2 + .5), .1, .1, GO, 8), ast((-.3, .92, v * 2.2 - .5), (-.62, .92, v * 2.2 - .5), .08, .08, GD, 6), ast((-.3, .92, v * 2.2 + .5), (-.62, .92, v * 2.2 + .5), .08, .08, GD, 6), scheibe(0, .04, .62, .62, TU, None, 16, 0, (-.37, .92, v * 2.2))]
    bau('st_platte', L)
    # Sonnenplatte und das Sonnenzeichen über dem Tor
    strahl = lambda y, r, R, f, n=12: [([np.array((math.cos(w - .16) * r, y, math.sin(w - .16) * r)), np.array((math.cos(w) * R, y, math.sin(w) * R)), np.array((math.cos(w + .16) * r, y, math.sin(w + .16) * r))][::-1], [np.array((0, 1., 0))] * 3, [f + (255,)] * 3) for q in range(n) for w in (q * math.tau / n,)]
    bau('st_sonne', [scheibe(0, .1, 1.35, 1.28, F2, F3, 28), scheibe(.1, .05, 1.12, 1.08, GD, (246, 196, 110), 28), scheibe(.15, .05, .5, .46, GO, (255, 236, 150), 20)] + strahl(.158, .56, 1.0, (255, 240, 170)))
    bau('st_sonnenschild', rx([scheibe(-.1, .2, .95, .95, GD, GO, 24), scheibe(.1, .08, .55, .5, (255, 236, 150), None, 20)] + strahl(.105, .6, .9, WE), 0) + [ast((math.cos(w) * .95, 0, math.sin(w) * .95), (math.cos(w) * 1.35, 0, math.sin(w) * 1.35), .12, .03, GO, 6) for q in range(12) for w in (q * math.tau / 12,)])
    # Die alte Pyramide: schief, gestuft, ein dunkler Eingang. 16 m breit, steht weit hinten
    L = [kasten((q * .14, .75 + q * 1.5, -q * .1), (8 - q * 1.15, .75, 7 - q * 1.0), (F1, F3)[q % 2], .02 * q) for q in range(6)] + [kasten((.9, 9.6, -.6), (.95, .65, .85), GO, .12)]
    L += [kasten((0, 1.5, 7.02), (1.9, 1.5, .25), F4), kasten((0, 1.25, 7.16), (1.25, 1.25, .2), DU), kasten((0, 3.2, 7.1), (2.3, .22, .45), F2), ei((0, 3.75, 7.0), (.5, .4, .2), GO, 10)]
    L += [kasten((x, y, zz), (.55, .3, .12), F4) for x, y, zz in ((-4.6, .9, 7.02), (4.9, .7, 7.02), (-3.4, 2.4, 6.02), (3.6, 2.3, 6.02), (1.4, 3.9, 5.02), (-2, 5.4, 4.02))]
    bau('st_pyramide', L)
    # ---- Rüdiger ----
    R1, R2, R3, R4 = (232, 142, 124), (250, 190, 158), (202, 104, 104), (255, 222, 190)
    # Kopf: rund und gutmütig, unten offen für den Kiefer. Nullpunkt im Gelenk hinten, schaut nach z
    L = [ei((0, .52, .1), (1.02, .82, 1.0), R1, 18), ei((0, .84, .02), (.84, .56, .84), R2, 14), ei((0, .3, .9), (.8, .36, .42), R2, 14), ei((0, .16, .55), (.78, .14, .72), (120, 40, 62), 12)]
    L += [ei((v * .22, .46, 1.29), (.07, .05, .05), R3, 7) for v in (-1, 1)] + [ei((v * .3, .06, 1.02), (.16, .17, .11), WE, 8) for v in (-1, 1)] + [ei((v * .78, .44, .66), (.14, .1, .1), (250, 128, 128), 8) for v in (-1, 1)]
    bau('ru_kopf', L)
    bau('ru_wach', augen(.36, .98, .74, .25)); bau('ru_zu', augen(.36, .9, .8, .26, 'froh')); bau('ru_wirr', augen(.36, .98, .74, .25, 'schwindlig'))
    bau('ru_kiefer', [ei((0, -.12, .42), (.84, .3, .82), R1, 16), ei((0, -.08, .5), (.76, .2, .72), R2, 14), ei((0, .06, .46), (.66, .1, .62), (120, 40, 62), 12), ei((0, .12, .5), (.4, .1, .5), (240, 110, 120), 10)] + [ei((v * .2, .14, 1.08), (.13, .13, .09), WE, 8) for v in (-1, 1)])
    # Schlafmütze: blau mit Sternen, der Zipfel hängt zur Seite. Sitzt auf dem Kopf (Nullpunkt wie der Kopf)
    B1, B2 = (92, 124, 214), (132, 164, 240)
    M = [(0, 1.3, -.08), (.12, 1.72, -.16), (.42, 2.02, -.26), (.82, 2.04, -.32), (1.12, 1.8, -.34)]
    L = [scheibe(1.06, .24, .8, .74, WE, None, 18, 1, (0, 0, -.06))] + [ast(a, b, (.7, .5, .33, .2)[q], (.5, .33, .2, .1)[q], (B1, B2, B1, B2)[q], 12) for q, (a, b) in enumerate(zip(M, M[1:]))] + [kugel((1.16, 1.68, -.34), .19, WE, 1, 9)]
    bau('ru_muetze', L)
    # Glied: ein weiches Wulstrad um den Nullpunkt, die Achse zeigt nach y
    bau('ru_glied', [ei((0, 0, 0), (1, .46, 1), R1, 16), ei((0, .1, 0), (.9, .42, .9), R2, 14), ei((0, 0, .34), (.72, .4, .7), R4, 12)])
    # Schwanz: steht nach y, oben ein Büschel wie ein Pinsel
    L = [ei((0, .3 + q * .42, .02 * q), (.62 - q * .085, .34 - q * .02, .62 - q * .085), (R1, R2)[q % 2], 13) for q in range(6)] + [ei((0, 2.92, .1), (.34, .4, .34), (255, 232, 170), 10)] + [ast((math.cos(w) * .14, 2.95, .1 + math.sin(w) * .14), (math.cos(w) * .42, 3.4, .1 + math.sin(w) * .42), .1, .03, GO, 6) for q in range(6) for w in (q * math.tau / 6,)]
    bau('ru_schwanz', L)
    # Hügel, der wandert: aufgeworfener Sand mit Rissen
    L = [ei((0, 0, 0), (1.25, .62, 1.25), S2, 16), ei((0, .1, 0), (.95, .62, .95), S1, 14)] + [ei((math.cos(w) * r, .1, math.sin(w) * r), (.34, .24, .3), (S3, S4, S1)[q % 3], 8) for q in range(11) for w, r in ((q * math.tau / 11, 1.15 + .12 * (q % 2)),)]
    bau('ru_huegel', L)
    bau('ru_kern', [ei((0, 0, 0), (.13, .22, .1), DU, 8), ei((.03, .08, .06), (.04, .06, .03), (120, 104, 140), 5)])

def rassel():
    """7-5: Königin Rasselina mit Krone, Scheren und Rassel, ihre Kinder mit Schnuller, Nest, Mobile, Schlangenkorb und Flöte"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    Q1, Q2, Q3, Q4 = (176, 76, 148), (222, 122, 184), (128, 52, 122), (250, 196, 218)  # Königin: Beerenrot, damit sie sich von den lila Rollskorpionen abhebt
    GO, GD, WE, DU, RO, TU = (255, 206, 92), (226, 160, 58), (255, 250, 238), (52, 40, 66), (232, 88, 84), (66, 178, 178)
    H1, H2, H3 = (206, 158, 98), (160, 112, 70), (236, 196, 132)
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    # Leib: breit und rund, hinten vier Platten bis zur Schwanzwurzel. Oben eine Mulde, da sitzen die Kinder. Schaut nach z
    L = [ei((0, .86, .12), (1.18, .66, 1.2), Q1, 20), ei((0, 1.0, .3), (1.0, .6, .98), Q2, 18), ei((0, .56, .3), (.98, .4, 1.0), Q4, 14)]
    L += [ei((0, .92 - q * .05, -.62 - q * .34), (1.02 - q * .14, .5 - q * .05, .34), (Q1, Q3, Q1, Q3)[q], 14) for q in range(4)]
    L += [ei((v * .62, .98, 1.1), (.17, .11, .1), (255, 138, 150), 8) for v in (-1, 1)] + mund(.78, 1.27, .26, 'böse') + [ei((v * .14, .7, 1.27), (.05, .1, .05), WE, 7) for v in (-1, 1)]
    L += [ei((v * .36, 1.09, 1.12), (.25, .09, .1), Q3, 9) for v in (-1, 1)]  # Augenringe: Sie hat seit Wochen nicht geschlafen
    L += [glatt((v * .2, 1.62, .86), (v * .52, 1.72, .74), .05, .035, Q3, 6) for v in (-1, 1)]
    bau('rk_leib', L)
    bau('rk_wach', augen(.36, 1.3, 1.02, .25, 'böse')); bau('rk_muede', augen(.36, 1.27, 1.04, .25) + [ei((v * .36, 1.42, 1.1), (.28, .15, .2), Q1, 10) for v in (-1, 1)])
    bau('rk_zu', augen(.36, 1.22, 1.08, .26, 'froh')); bau('rk_wirr', augen(.36, 1.3, 1.02, .25, 'schwindlig'))
    # Krone, Nullpunkt unten in der Mitte
    L = [scheibe(0, .2, .36, .4, GO, GD, 16)] + [t for q in range(6) for w in (q * math.tau / 6,) for t in (ast((math.cos(w) * .36, .18, math.sin(w) * .36), (math.cos(w) * .42, .46, math.sin(w) * .42), .12, .03, GO, 6), kugel((math.cos(w) * .43, .5, math.sin(w) * .43), .065, (TU, RO)[q % 2], 1, 7))]
    bau('rk_krone', L)
    # Schere: Nullpunkt in der Schulter, zeigt nach z. Links und rechts gleich
    for name, a in (('rk_schere_auf', .34), ('rk_schere_zu', .1)):
        L = [ast((0, 0, 0), (0, .06, .62), .17, .15, Q3, 9), ei((0, .08, .98), (.38, .28, .44), Q2, 13), ei((0, .16, .92), (.3, .24, .34), Q1, 11)]
        for v in (-1, 1): L += [ast((v * .2, .08, 1.26), (v * (.2 + a), .08, 1.62), .17, .13, Q2, 9), ast((v * (.2 + a), .08, 1.62), (v * a * .55, .08, 2.02), .13, .03, Q1, 8)]
        bau(name, L)
    bau('rk_bein', [ast((0, 0, 0), (.62, .34, 0), .12, .1, Q3, 7), ast((.62, .34, 0), (1.02, -.66, 0), .1, .045, Q1, 7), kugel((.62, .34, 0), .12, Q2, 1, 7)])
    bau('rk_glied', [ei((0, 0, 0), (.42, .36, .42), Q1, 12), ei((0, .06, 0), (.36, .34, .36), Q2, 11)])
    # Die Babyrassel: goldene Kugel mit Band, Sternen und Schlitzen, unten der Griff zum Schwanz (-y), oben ein Ring
    L = [ei((0, 0, 0), (.62, .62, .62), GO, 18), scheibe(-.1, .2, .635, .635, TU, None, 22), scheibe(-.14, .04, .645, .645, WE, None, 22), scheibe(.1, .04, .645, .645, WE, None, 22), ast((0, -.5, 0), (0, -.86, 0), .17, .13, GD, 9)]
    L += [ei((math.cos(w) * .55, .3, math.sin(w) * .55), (.09, .11, .09), RO if q % 2 else WE, 7) for q in range(6) for w in (q * math.tau / 6,)] + [ei((math.cos(w) * .5, -.38, math.sin(w) * .5), (.05, .12, .05), DU, 6) for q in range(8) for w in (q * math.tau / 8,)]
    L += [glatt((math.cos(w) * .24, .8 + math.sin(w) * .24, 0), (math.cos(w + .5236) * .24, .8 + math.sin(w + .5236) * .24, 0), .06, .06, RO, 6) for w in (q * .5236 for q in range(12))]
    bau('rk_rassel', L)
    # Kind: rund, riesige Augen, Schnuller, winzige Scheren. Augen einzeln, damit es einschlafen kann
    K1, K2, K3 = (240, 146, 196), (255, 196, 224), (196, 92, 156)
    L = [ei((0, .26, 0), (.3, .24, .32), K1, 12), ei((0, .3, .06), (.25, .22, .25), K2, 10)] + [ast((v * .2, .2, .2), (v * .36, .2, .36), .05, .04, K1, 6) for v in (-1, 1)] + [ei((v * .39, .2, .42), (.09, .07, .11), K2, 7) for v in (-1, 1)]
    L += [ast((v * .22, .18, z), (v * .42, .02, z * 1.5), .035, .025, K3, 5) for v in (-1, 1) for z in (.08, -.08, -.22)] + [ast((0, .3, -.26), (0, .48, -.42), .08, .06, K1, 7), ast((0, .48, -.42), (0, .68, -.3), .06, .05, K1, 7), kugel((0, .74, -.22), .1, GO, 1, 8)]
    L += [ei((0, .22, .33), (.09, .07, .04), TU, 8), kugel((0, .22, .38), .045, WE, 1, 6)]
    bau('rk_kind', L); bau('rk_kwach', augen(.12, .38, .24, .1)); bau('rk_kzu', augen(.12, .36, .26, .1, 'froh'))
    # Eingerolltes Kind, Mitte im Nullpunkt, rollt um x
    L = [ei((0, math.cos(w) * .2, math.sin(w) * .2), (.24, .15, .15), (K1, K2)[q % 2], 9) for q in range(6) for w in (q * math.tau / 6,)] + [ei((v * .22, 0, 0), (.09, .2, .2), K3, 9) for v in (-1, 1)] + [t for v in (-1, 1) for t in (ei((v * .29, .03, .04), (.04, .085, .085), WE, 7), ei((v * .32, .03, .05), (.025, .045, .045), DU, 6))] + [kugel((0, .36, .06), .09, GO, 1, 7)]
    bau('rk_kugel', L)
    # Nest: ein großer Korb mit bunten Kissen. Mobile: Mond und Sterne an Fäden, Nullpunkt oben
    L = [glatt((math.cos(w) * r, y, math.sin(w) * r * .72), (math.cos(w + math.tau / 20) * r, y, math.sin(w + math.tau / 20) * r * .72), .15, .15, (H1, H3, H2)[(q + e) % 3], 6) for e, (r, y) in enumerate(((2.0, .12), (2.15, .34), (2.25, .56))) for q in range(20) for w in (q * math.tau / 20,)]
    L += [ei((0, .2, 0), (1.95, .16, 1.4), (120, 96, 168), 16)] + [ei((x, .36, z), (.5, .17, .36), f, 9) for x, z, f in ((-1.2, -.3, TU), (-.4, -.7, RO), (.5, -.65, GO), (1.25, -.25, (146, 124, 222)), (.9, .55, TU), (-.1, .72, (146, 124, 222)), (-1, .5, GO))]
    bau('rk_nest', L)
    L = [glatt((0, 0, 0), (0, -.5, 0), .03, .03, WE, 5), glatt((-1.5, -.5, 0), (1.5, -.5, 0), .05, .05, GO, 6), glatt((0, -.5, -1.5), (0, -.5, 1.5), .05, .05, GO, 6)]
    for (x, z), f, h in (((-1.5, 0), WE, 1.0), ((1.5, 0), TU, .8), ((0, -1.5), RO, .9), ((0, 1.5), (146, 124, 222), 1.1), ((0, 0), GO, 1.2)):
        L += [glatt((x, -.5, z), (x, -.5 - h, z), .02, .02, WE, 4)] + [ast((x, -.7 - h, z), (x + math.cos(w) * .3, -.7 - h + math.sin(w) * .3, z), .12, .03, f, 5) for q in range(5) for w in (q * math.tau / 5 + .314,)]
    bau('rk_mobile', L)
    # Schlangenkorb: bauchig, gestreift, Nullpunkt am Boden. Deckel einzeln
    L = [scheibe(.12 * q, .13, r1, r2, (H1, H3, RO, H1, H3, TU, H1, H3)[q], None, 20) for q, (r1, r2) in enumerate(((.62, .74), (.74, .84), (.84, .89), (.89, .9), (.9, .87), (.87, .8), (.8, .7), (.7, .64)))]
    L += [scheibe(.9, .02, .6, .6, DU, DU, 18)] + [glatt((math.cos(w) * .66, .97, math.sin(w) * .66), (math.cos(w + .3927) * .66, .97, math.sin(w + .3927) * .66), .07, .07, H2, 6) for w in (q * .3927 for q in range(16))]
    bau('kg_korb', L)
    bau('kg_deckel', [scheibe(0, .1, .74, .7, H1, H3, 18), scheibe(.1, .1, .5, .4, RO, H3, 16), kugel((0, .28, 0), .12, GO, 1, 8)])
    # Schlange Zischel: Glied und Kopf mit rotem Hütchen. Der Kopf schaut nach z, Nullpunkt im Hals
    Z1, Z2, Z3 = (98, 190, 110), (150, 226, 140), (250, 236, 150)
    bau('kg_glied', [ei((0, 0, 0), (.27, .2, .27), Z1, 11), ei((0, 0, .06), (.22, .19, .24), Z3, 10), ei((0, .03, -.06), (.23, .19, .22), Z2, 9)])
    L = [ei((0, .16, .06), (.36, .27, .4), Z1, 14), ei((0, .1, .2), (.32, .18, .34), Z2, 12), ei((0, .04, .18), (.27, .12, .3), Z3, 10)] + [ei((v * .3, .14, .34), (.08, .05, .05), (255, 160, 150), 6) for v in (-1, 1)]
    L += [ast((0, .06, .5), (0, .04, .74), .03, .025, RO, 5)] + [ast((0, .04, .74), (v * .07, .05, .88), .022, .01, RO, 4) for v in (-1, 1)] + [scheibe(.4, .26, .17, .13, RO, RO, 14, 1, (0, 0, -.02)), scheibe(.4, .05, .19, .19, GO, None, 14, 1, (0, 0, -.02)), ast((0, .66, -.02), (.2, .58, .02), .02, .02, GO, 4), kugel((.22, .52, .03), .045, GO, 1, 6)]
    bau('kg_kopf', L); bau('kg_wach', augen(.17, .3, .3, .12)); bau('kg_zu', augen(.17, .28, .33, .12, 'froh')); bau('kg_wirr', augen(.17, .3, .3, .12, 'schwindlig'))
    # Flöte der Schlangenbeschwörer: Kürbis in der Mitte. Liegt längs z, Mundstück bei -z. Dazu ein Kissen
    L = [glatt((0, 0, -.42), (0, 0, -.1), .045, .06, H2, 8), ei((0, 0, .02), (.15, .15, .19), RO, 11), ei((0, .02, .02), (.155, .09, .13), GO, 10)] + [glatt((v * .05, 0, .14), (v * .07, 0, .62), .045, .05, H3, 7) for v in (-1, 1)] + [kugel((v * .06, .05, .28 + q * .1), .016, DU, 1, 4) for v in (-1, 1) for q in range(3)]
    bau('kg_floete', L)
    bau('kg_kissen', [ei((0, .1, 0), (.52, .13, .52), (146, 124, 222), 12), ei((0, .16, 0), (.4, .11, .4), (178, 158, 244), 11)] + [ei((x * .42, .1, z * .42), (.09, .08, .09), GO, 6) for x in (-1, 1) for z in (-1, 1)])

def edelsteine():
    """0.51: Diamanten in drei Farben, Kraftsteine und das Sterntor auf der Karte"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def schliff(stufen, n, farben, mitte, dreh=0.):
        """Geschliffener Stein aus waagrechten Vielecken (Höhe, Radius), jede Fläche mit eigenem Ton, damit er beim Drehen funkelt"""
        L, m = [], np.array((0, mitte, 0.))
        def flaeche(e, f):
            for t in ((0, 1, 2), (0, 2, 3)) if len(e) == 4 else ((0, 1, 2),):
                q = [e[i] for i in t]; v = np.cross(q[1] - q[0], q[2] - q[0]); l = np.linalg.norm(v)
                if l < 1e-9: continue
                v = v / l
                if np.dot(v, sum(q) / 3 - m) < 0: q, v = q[::-1], -v
                L.append((q, [v] * 3, [f + (255,)] * 3))
        punkt = lambda y, r, k: np.array((math.cos(dreh + k * math.tau / n) * r, y, math.sin(dreh + k * math.tau / n) * r))
        for a, ((y1, r1), (y2, r2)) in enumerate(zip(stufen, stufen[1:])):
            for k in range(n): flaeche([punkt(y1, r1, k), punkt(y2, r2, k), punkt(y2, r2, k + 1), punkt(y1, r1, k + 1)], farben[(k * 2 + a * 3) % len(farben)])
        for y, r in (stufen[0], stufen[-1]):
            for k in range(n): flaeche([np.array((0, y, 0.)), punkt(y, r, k), punkt(y, r, k + 1)], farben[-1] if y > mitte else farben[0])
        return L
    # Jede Farbe hat ihre eigene Form und Größe, falls jemand Farben schlecht unterscheidet
    bau('ed_blau', schliff([(.0, .0), (.2, .19), (.46, .0)], 4, [(70, 150, 246), (120, 200, 255), (52, 116, 226), (170, 226, 255), (92, 176, 252)], .2))
    bau('ed_gruen', schliff([(.0, .2), (.12, .33), (.36, .33), (.48, .2)], 4, [(46, 186, 108), (96, 226, 140), (34, 150, 96), (160, 246, 180), (70, 206, 124)], .24, math.pi / 4))
    bau('ed_rot', schliff([(.0, .0), (.34, .42), (.46, .42), (.6, .26)], 10, [(232, 56, 88), (255, 116, 128), (196, 34, 78), (255, 176, 176), (244, 84, 104)], .36))
    # Kraftstein: weiß, bekommt seine Farbe im Spiel. Die goldene Fassung ist ein eigenes Teil
    GO, GD, ST, S2, S3, WE = (255, 206, 92), (222, 156, 56), (196, 176, 150), (228, 208, 176), (150, 128, 116), (255, 250, 238)
    bau('ed_stein', schliff([(.06, .2), (.2, .3), (.32, .3), (.46, .16)], 8, [(214, 214, 226), (246, 246, 252), (190, 190, 210), (255, 255, 255), (230, 230, 240)], .26, math.pi / 8))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))  # Stab ohne Kugeln an den Enden
    bau('ed_fassung', [glatt((math.cos(w) * .32, .25, math.sin(w) * .32), (math.cos(w + math.tau / 12) * .32, .25, math.sin(w + math.tau / 12) * .32), .05, .05, GO, 6) for w in (q * math.tau / 12 for q in range(12))] + [glatt((math.cos(w) * .33, .25, math.sin(w) * .33), (math.cos(w) * .24, .42, math.sin(w) * .24), .045, .03, GD, 5) for w in (q * math.tau / 4 + .4 for q in range(4))])
    # Das Sterntor: zwei Pfeiler, ein Bogen, schaut nach z. Durchgang 2,6 m breit
    def stern(m, r, d, f1, f2):  # dicker Stern, von vorn und hinten gleich
        L, m = [], np.array(m, float); e = [m + np.array((math.sin(k * math.pi / 5) * r * (1 if k % 2 == 0 else .48), math.cos(k * math.pi / 5) * r * (1 if k % 2 == 0 else .48), 0)) for k in range(10)]
        for v in (-1, 1):
            for k in range(10):
                q = [m + np.array((0, 0, v * d)), e[k], e[(k + 1) % 10]]; n = np.cross(q[1] - q[0], q[2] - q[0]); n = n / np.linalg.norm(n)
                if n[2] * v < 0: q, n = q[::-1], -n
                L.append((q, [n] * 3, [(f1 if k % 2 else f2) + (255,)] * 3))
        return L
    L = []
    for v in (-1, 1):
        L += [kasten((v * 1.75, .16, 0), (.56, .16, .56), S3), kasten((v * 1.75, .4, 0), (.46, .1, .46), ST), scheibe(.5, 2.3, .36, .32, S2, None, 12, 1, (v * 1.75, 0, 0)), kasten((v * 1.75, 2.9, 0), (.46, .12, .46), ST), ei((v * 1.75, 3.14, 0), (.2, .22, .2), GO, 10)]
        L += [scheibe(y, .1, .39, .39, GO, None, 12, 1, (v * 1.75, 0, 0)) for y in (.62, 2.6)] + stern((v * 1.75, 1.6, .33), .2, .06, GO, GD) + stern((v * 1.75, 1.6, -.33), .2, .06, GO, GD)
    n = 14
    for k in range(n):  # der Bogen aus Steinen, abwechselnd hell und dunkel
        w = math.pi * (k + .5) / n; x, y = math.cos(w) * 1.75, 2.95 + math.sin(w) * 1.15
        L.append(ei((x, y, 0), (.27, .27, .34), (S2, ST)[k % 2], 9))
    bau('ed_tor', L)
    # Das Gitter: goldene Stäbe mit Riegel, fährt beim Öffnen nach oben weg. Der Stern darüber bekommt seine Farbe im Spiel
    bau('ed_gitter', [ast((x, .05, 0), (x, 2.75 + .5 * (1 - (x / 1.3) ** 2), 0), .055, .055, GD, 6) for x in (-1.2, -.8, -.4, 0, .4, .8, 1.2)] + [ast((-1.34, y, 0), (1.34, y, 0), .06, .06, GO, 6) for y in (.6, 2.3)] + [ei((0, 1.45, 0), (.46, .46, .14), GO, 14)] + stern((0, 1.45, 0), .34, .2, WE, (255, 236, 170)))
    bau('ed_stern', stern((0, 0, 0), .8, .24, (255, 255, 255), (226, 226, 232)))

def pyramide():
    """7-4: Wickelmumie, Steinkugel, die Sphinx Mirabella mit Tafel und Drehsäulen, Handabdruck, Kurbel, Brücke, Steintor und Zierrat"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    def rot(L, w, a, b): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array([p[a] * c - p[b] * s_ if k == a else p[a] * s_ + p[b] * c if k == b else p[k] for k in range(3)]); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    rx = lambda L, w: rot(L, w, 1, 2); ry = lambda L, w: rot(L, w, 2, 0); rz = lambda L, w: rot(L, w, 0, 1)
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    def faerbt(t, f): P, N, C = t; return P, N, [tuple(int(x) for x in f(p)) + (255,) for p in P]
    def band2(A, B, d, f, seite=None):
        """Fläche zwischen zwei Linien in der x-y-Ebene, d dick, schaut nach z"""
        P, N, C = [], [], []; sf = seite or tuple(int(x * .78) for x in f)
        def rein(e, n, c):
            for q in (0, 1, 2, 0, 2, 3): P.append(np.array(e[q], float)); N.append(np.array(n, float)); C.append(tuple(c) + (255,))
        for k in range(len(A) - 1):
            a, b, c, e = [np.array((*q, d)) for q in (A[k], B[k], B[k + 1], A[k + 1])]; v = np.cross(b - a, c - a); g = [a, b, c, e] if v[2] > 0 or abs(v[2]) < 1e-9 and np.cross(c - a, e - a)[2] > 0 else [a, e, c, b]; rein(g, (0, 0, 1), f)
            for u, w, innen in ((a, e, b), (b, c, a)):
                n = np.cross(w - u, (0, 0, 1)); l = np.linalg.norm(n)
                if l < 1e-6: continue
                n = n / l; n = -n if np.dot(n, innen - u) > 0 else n; h = [u, w, w - (0, 0, 2 * d), u - (0, 0, 2 * d)]
                rein(h if np.dot(np.cross(h[1] - h[0], h[2] - h[0]), n) > 0 else h[::-1], n, sf)
        return P, N, C
    B1, B2, B3, B4 = (226, 208, 170), (204, 182, 140), (172, 148, 108), (240, 226, 194)
    S1, S2, S3, S4 = (240, 206, 146), (224, 184, 122), (252, 226, 174), (196, 150, 100)
    GO, GD, TU, TD, DU, RO, WE = (255, 206, 92), (226, 160, 58), (70, 186, 186), (44, 138, 148), (58, 44, 66), (244, 128, 128), (255, 250, 238)
    # ---- Wickelmumie: dicker Leib aus Binden, die Augen schauen durch einen Schlitz. Blick nach z
    def ringe(m, r, von, bis, n, saat, farben=(B1, B2, B4, B3)):  # schiefe Binden um ein Ei
        z = np.random.default_rng(saat); L = []
        for q in range(n):
            t = von + (bis - von) * (q + .5) / n; w = math.sqrt(max(.05, 1 - t * t)) * 1.035; h = (bis - von) / n * r[1] * 1.25; w2 = math.sqrt(max(.03, 1 - min(.98, t + (bis - von) / n) ** 2)) * 1.035
            P, N, C = scheibe(-h / 2, h, 1, w2 / w, farben[q % len(farben)], None, 14); g = z.uniform(-.13, .13), z.uniform(-.1, .1)
            T = [([np.array((p[0] * r[0] * w, p[1], p[2] * r[2] * w)) for p in P], N, C)]
            L += an(rx(rz(T, g[0]), g[1]), (m[0], m[1] + t * r[1], m[2]))
        return L
    def mumie(dick, hoch, saat):
        k = (0, .72 * hoch, 0); r = (.56 * dick, .66 * hoch, .5 * dick); m = (0, 1.5 * hoch, .02); s = (.47 * (1 + (dick - 1) * .4), .42, .44)
        L = [ei(k, r, B2, 12), ei(m, s, B1, 12)] + ringe(k, r, -.86, .78, 7, saat) + ringe(m, s, -.7, .02, 2, saat + 1) + ringe(m, s, .42, .95, 2, saat + 2)
        z = m[2] + s[2]
        L += [ei((0, m[1] + .06, z * .62), (s[0] * .86, .16, s[2] * .52), DU, 12)] + augen(.17, m[1] + .07, z * .92, .115, '', (52, 40, 66)) + [ei((v * .24 * dick, .1, .12), (.2, .13, .27), B3, 8) for v in (-1, 1)]
        o = m[1] + s[1]; L += [ast((.1, o - .04, -.05), (.3, o + .1, -.16), .055, .05, B4, 5), ast((.3, o + .1, -.16), (.5, o - .12, -.24), .05, .025, B4, 5), ast((-.2, o - .1, -.12), (-.42, o - .02, -.2), .05, .02, B2, 5)]
        return L
    bau('py_mumie', mumie(1, 1, 3)); bau('py_dicke', mumie(1.62, 1.12, 8))
    # Arm: Schulter im Nullpunkt, streckt sich nach z, ein Bandende baumelt
    bau('py_arm', [ast((0, 0, 0), (0, 0, .5), .13, .11, B1, 7), scheibe(-.045, .09, .145, .145, B3, None, 10, 1, (0, 0, 0))] + an(rx([scheibe(-.05, .1, .135, .135, B2, None, 9)], 1.57), (0, 0, .22)) + [ei((0, 0, .6), (.13, .11, .13), B4, 8), ast((0, -.1, .42), (.03, -.36, .4), .04, .02, B2, 5)])
    # Bandende: schleift nach -z, 1 m lang, wird im Spiel gestreckt. Am Ende eingerollt
    q = lambda t: (.09 * math.sin(t * 7), .05 + .05 * abs(math.sin(t * 9)), -t)
    L = []
    for k in range(8):
        a, b = np.array(q(k / 8)), np.array(q((k + 1) / 8)); m, l = (a + b) / 2, np.linalg.norm(b - a); L += an(ry([kasten((0, 0, 0), (.13, .018, l / 2 + .01), (B4, B1)[k % 2])], math.atan2(-(b - a)[0], -(b - a)[2])), m)
    bau('py_band', L + [scheibe(-.15, .3, .1, .1, B4, GO, 12, 0, (.0, .11, -1.04)), scheibe(-.16, .32, .05, .05, GD, GD, 8, 0, (0, .11, -1.04))])
    # Ausgewickelt: ein kleiner, verlegener Knochling im Ringelhemd, ein Bindenrest sitzt noch schief auf dem Kopf
    K1, K2 = (250, 246, 232), (222, 214, 200)
    L = [ei((0, .98, 0), (.43, .4, .4), K1, 14), ei((0, .74, .1), (.28, .15, .26), K1, 10), ei((0, .42, 0), (.33, .3, .27), (120, 170, 240), 12)] + [scheibe(.24 + k * .12, .06, .325 - abs(k - 1.4) * .03, .32 - abs(k - 1.6) * .03, WE, None, 14) for k in range(4)]
    L += augen(.165, .98, .34, .13) + mund(.77, .37, .08) + [ei((v * .3, .86, .27), (.08, .05, .05), RO, 6) for v in (-1, 1)] + [ast((v * .13, .2, 0), (v * .15, .06, .02), .07, .07, K2, 6) for v in (-1, 1)] + [ei((v * .16, .05, .08), (.1, .06, .15), K1, 7) for v in (-1, 1)]
    L += [ast((v * .32, .5, .02), (v * .12, .4, .32), .06, .055, K1, 6) for v in (-1, 1)] + an(rz(ringe((0, 0, 0), (.44, .4, .41), .5, .9, 2, 5), .2), (0, 1.0, 0)) + [ast((-.3, 1.2, -.1), (-.5, .82, -.2), .05, .03, B2, 5)]
    bau('py_klein', L)
    # Steinkugel, Halbmesser 1: Streifen und Punkte, damit man sie rollen sieht
    def km(p): y, w = p[1], math.atan2(p[2], p[0]); return GO if abs(y) < .13 else TU if abs(y) < .3 else S4 if .52 < abs(y) < .62 else S3 if math.sin(w * 4) > .3 else S1
    bau('py_kugel', [faerbt(kugel((0, 0, 0), 1, S1, 1, 22), km)])
    # ---- fünf Zeichen, schauen nach z, einen Meter groß. Jedes mit eigener Form und Farbe
    kreis = lambda r, n, v=0., b=math.tau, m=(0, 0): [(m[0] + math.sin(v + (b - v) * k / n) * r, m[1] + math.cos(v + (b - v) * k / n) * r) for k in range(n + 1)]
    null = lambda n, m=(0, 0): [m] * (n + 1)
    YE, MO, ST, GR, BL = (255, 210, 70), (206, 220, 255), (255, 128, 150), (120, 214, 120), (84, 158, 250)
    L = [band2(kreis(.27, 18), null(18), .09, YE)] + [band2([(math.sin(w - .2) * .33, math.cos(w - .2) * .33), (math.sin(w) * .52, math.cos(w) * .52)], [(math.sin(w + .2) * .33, math.cos(w + .2) * .33), (math.sin(w) * .52, math.cos(w) * .52)], .07, YE) for w in (k * math.tau / 8 for k in range(8))]
    bau('py_z_sonne', L)
    a = [(.02 + math.cos(w) * .5, math.sin(w) * .5) for w in (1.0 + (math.tau - 2.0) * k / 16 for k in range(17))]; b = [(.02 + .22 + math.cos(w) * .42 * .93, math.sin(w) * .42) for w in (1.52 + (math.tau - 3.04) * k / 16 for k in range(17))]
    bau('py_z_mond', [band2(a, b, .09, MO)])
    s = [(math.sin(k * math.pi / 5) * (.54 if k % 2 == 0 else .25), math.cos(k * math.pi / 5) * (.54 if k % 2 == 0 else .25)) for k in range(11)]
    bau('py_z_stern', [band2(s, null(10), .09, ST)])
    m = [(-.56 + 1.12 * k / 14, .33 * math.sin(math.pi * k / 14)) for k in range(15)]
    bau('py_z_auge', [band2(m, [(x, -y) for x, y in m], .06, WE, GR), band2(kreis(.2, 14), null(14), .1, GR), band2(kreis(.1, 10), null(10), .13, DU)] + [band2([(x * 1.06, y * 1.12 + .02) for x, y in m], [(x * 1.12, y * 1.12 + .13) for x, y in m], .1, GR)] + [band2([(-.05, -.32), (-.12, -.54)], [(.06, -.32), (0, -.56)], .08, GR)])
    w = lambda y, d: [(-.54 + 1.08 * k / 18, y + d + .1 * math.sin(k / 18 * math.tau * 2)) for k in range(19)]
    bau('py_z_welle', [band2(w(y, .07), w(y, -.07), .08, f) for y, f in ((.27, BL), (0, (130, 196, 255)), (-.27, BL))])
    # ---- Die Sphinx: liegt, Blick nach z, Pfoten nach vorn. Kopf, Augen und Mund sind eigene Teile
    F1, F2, F3 = (246, 204, 138), (232, 180, 112), (255, 226, 172)
    L = [ei((0, 1.55, -3.0), (1.95, 1.6, 2.9), F2, 16), ei((0, 1.75, -.55), (1.55, 1.75, 1.25), F1, 16), ei((0, 1.35, .35), (1.05, 1.15, .6), F3, 12)]
    for v in (-1, 1): L += [ast((v * 1.4, .62, -.3), (v * 1.4, .48, 2.2), .6, .5, F1, 12), ei((v * 1.4, .42, 2.6), (.6, .42, .62), F3, 12)] + [ast((v * 1.4 + d, .36, 2.95), (v * 1.4 + d, .32, 3.12), .1, .08, F2, 6) for d in (-.3, 0, .3)] + [ei((v * 1.95, .95, -4.3), (.75, .95, 1.3), F1, 10), ei((v * 1.4, .52, 1.55), (.57, .56, .16), GO, 12)]
    L += [scheibe(2.45 + k * .17, .19, 1.42 - k * .2, 1.3 - k * .2, (TU, GO, TU, GO)[k], None, 22, 1, (0, 0, -.25)) for k in range(4)]
    L += [ast((1.2, .35, -5.4), (2.3, .3, -5.2), .22, .2, F2, 7), ast((2.3, .3, -5.2), (2.75, .7, -4.7), .2, .18, F2, 7), ei((2.85, 1.0, -4.6), (.3, .36, .3), TU, 8)]
    L += [ast((-.9, 2.6, .55), (-.6, 2.1, .95), .035, .03, S4, 4), ast((-.6, 2.1, .95), (-.75, 1.75, .95), .03, .02, S4, 4)]
    bau('py_sphinx', L)
    # Kopf: Nullpunkt im Hals. Kopftuch mit Streifen, Katzennase, Schnurrhaare, ein Stern auf der Stirn
    st = lambda p: TU if math.sin(p[0] * 9) > 0 else GO
    L = [faerbt(ei((0, 1.2, -.3), (1.72, 1.32, 1.0), TU, 22), st), ei((0, 1.0, .1), (1.18, 1.08, 1.05), F1, 20), ei((0, .66, .92), (.52, .34, .34), F3, 12), ei((0, .86, 1.26), (.17, .12, .1), RO, 8)]
    L += [ei((v * .72, .68, .84), (.24, .16, .14), (255, 168, 140), 8) for v in (-1, 1)] + [scheibe(1.62, .2, 1.13, 1.06, GO, GO, 22, 1, (0, 0, .06))] + an([zacken((0, 0, 0), .34, .5, .16, GO)], (0, 1.9, 1.06))
    for v in (-1, 1):
        L += [faerbt(ei((v * 1.42, .25 - k * .42, .12 + k * .06), (.42 - k * .05, .34, .3), TU, 10), lambda p, k=k: (TU, GO)[k % 2]) for k in range(4)] + [ast((v * .5, .72 - k * .13, 1.12), (v * 1.18, .84 - k * .26, 1.0), .025, .012, WE, 4) for k in range(2)]
        L += [ast((v * .95, 2.05, -.1), (v * 1.2, 2.55, -.1), .34, .1, F1, 8), ei((v * 1.03, 2.2, .12), (.16, .22, .08), RO, 7)]
    bau('py_kopf', L)
    A = lambda art, f=(60, 84, 128): augen(.46, 1.14, .98, .29, art, f)
    L = A(''); L += [ei((v * .46, 1.33, 1.0), (.32, .15, .24), F2, 10) for v in (-1, 1)]
    bau('py_sx_auf', L); bau('py_sx_wach', A('')); bau('py_sx_zu', A('froh'))
    bau('py_sx_mund', mund(.56, 1.26, .2)); bau('py_sx_gaehnt', [ei((0, .42, 1.12), (.36, .4, .22), (120, 40, 62), 12), ei((0, .26, 1.24), (.24, .16, .14), RO, 8), ei((0, .06, 1.0), (.44, .16, .26), F3, 10)])
    # Tafel: steht aufrecht, unten bei 0, Platz für fünf Zeichen
    bau('py_tafel', [kasten((0, .85, 0), (2.75, .85, .12), DU), kasten((0, .85, -.04), (2.95, 1.02, .13), S4), kasten((0, 1.8, .02), (3.0, .12, .2), GO), kasten((0, -.02, .02), (3.0, .12, .2), GO)] + [kasten((v * 2.88, .88, .02), (.13, .95, .2), TU) for v in (-1, 1)] + an([zacken((0, 0, 0), .4, .5, .14, GO)], (0, 2.15, .05)))
    # Drehsäule: der Fuß steht, die Trommel mit fünf Seiten dreht sich
    bau('py_saeule', [scheibe(0, .2, 1.02, .98, S4, S2, 20), scheibe(.2, .16, .86, .8, S2, S1, 20), scheibe(.36, .5, .58, .54, S1, None, 16), scheibe(.52, .12, .64, .64, TU, None, 16), scheibe(.8, .14, .8, .92, GO, GD, 20)])
    f = ry([scheibe(.94, 1.3, 1.02, .88, S3, S1, 5)], math.radians(-54)); L = f + ry([scheibe(2.24, .14, .98, .86, GD, GO, 5)], math.radians(-54)) + [kugel((0, 2.5, 0), .2, GO, 1, 10)]
    bau('py_trommel', L)
    # Handabdruck
    L = [scheibe(0, .05, 1.35, 1.3, S4, S2, 26), scheibe(.05, .03, 1.12, 1.08, TD, TU, 26), ei((0, .07, .18), (.42, .05, .4), WE, 14)] + [ast((math.sin(w) * .34, .08, .16 - math.cos(w) * .34), (math.sin(w) * l, .08, .16 - math.cos(w) * l), .1, .09, WE, 7) for w, l in ((-.5, .8), (-.16, .92), (.16, .9), (.48, .78), (1.25, .68))]
    bau('py_hand', L)
    # Kurbel: zwei Pfosten, dazwischen das Rad. Achse quer (x)
    bau('py_kurbel', [scheibe(0, .14, .95, .9, S4, S2, 18)] + [kasten((v * .46, .62, 0), (.12, .6, .2), S1) for v in (-1, 1)] + [ei((v * .46, 1.24, 0), (.17, .16, .24), GO, 8) for v in (-1, 1)])
    L = [ast((-.5, 0, 0), (.5, 0, 0), .07, .07, GD, 7), scheibe(-.09, .18, .24, .24, TU, GO, 14, 0)]
    for k in range(6): c, s_ = math.cos(k * math.tau / 6), math.sin(k * math.tau / 6); c2, s2 = math.cos((k + 1) * math.tau / 6), math.sin((k + 1) * math.tau / 6); L += [ast((0, c * .2, s_ * .2), (0, c * .82, s_ * .82), .05, .045, (176, 122, 80), 5), ast((0, c * .62, s_ * .62), (0, c2 * .62, s2 * .62), .055, .055, GO, 5)]
    bau('py_rad', L)
    # Brücke: 4 m lang (x), 6 m breit (z), Oberkante bei 0. Wird im Spiel gestreckt
    L = [kasten((-1.5 + k, -.16, 0), (.47, .15, 2.85), (S3, S1, S2, S1)[k]) for k in range(4)] + [kasten((0, -.02, v * 2.92), (2.0, .14, .13), (GD)) for v in (-1, 1)] + [ei((x, .12, v * 2.92), (.1, .14, .14), TU, 7) for v in (-1, 1) for x in (-1.5, 0, 1.5)]
    bau('py_bruecke', L)
    # Steintor: 4 m breit, versinkt im Boden
    L = [kasten((x, .42 + y * .84, 0), (.65 if y % 2 == 0 else .98, .41, .26 + .02 * ((x > 0) ^ y % 2)), (S1, S2, S3)[(i + y) % 3]) for y in range(3) for i, x in enumerate((-1.33, 0, 1.33) if y % 2 == 0 else (-1, 1))] + [kasten((0, 2.62, 0), (2, .12, .34), GD)] + an(rx([scheibe(0, .1, .5, .46, GD, TU, 20)], math.pi / 2), (0, 1.3, .24))
    bau('py_tor', L)
    # Treppe hinab: liegt flach, jede Stufe dunkler
    L = [kasten((0, .02, 1.9 - k * .62), (2.3, .02 + .001 * k, .31), tuple(int(a + (b - a) * k / 6) for a, b in zip(S2, (34, 24, 44)))) for k in range(7)] + [kasten((0, .035 + .001 * k, 2.17 - k * .62), (2.3, .02, .05), tuple(int(a + (b - a) * k / 6) for a, b in zip(S3, (54, 40, 64)))) for k in range(7)]
    L += [kasten((v * 2.5, .22, 0), (.2, .24, 2.4), S1) for v in (-1, 1)] + [kasten((0, .22, -2.3), (2.7, .24, .2), S4)] + [ei((v * 2.5, .62, 2.2), (.24, .24, .24), GO, 9) for v in (-1, 1)]
    bau('py_treppe', L)
    # Zierrat: Sarkophag mit Schlafgesicht, Katzenfigur, Tonkrüge
    L = [ei((0, 1.0, 0), (.62, .98, .34), GD, 14), ei((0, .98, .08), (.54, .9, .32), GO, 14), ei((0, 1.5, .24), (.33, .32, .22), F3, 12), scheibe(0, .16, .6, .56, S4, S2, 14)] + augen(.12, 1.52, .44, .08, 'froh') + mund(1.4, .45, .06) + [ei((0, .98 - k * .24, .24 + .02 * k), (.42 - k * .05, .07, .16), (TU, RO, TU)[k], 10) for k in range(3)] + [ast((v * .4, 1.62, .1), (v * .42, 1.12, .2), .12, .1, TU, 7) for v in (-1, 1)] + [ei((0, 1.78, .1), (.42, .2, .28), TU, 10)]
    bau('py_sarg', L)
    G1, G2 = (86, 74, 104), (112, 98, 134)
    L = [kasten((0, .2, 0), (.5, .2, .5), S2), kasten((0, .43, 0), (.56, .05, .56), GO), ei((0, .85, -.08), (.3, .44, .34), G1, 12), ei((0, 1.42, .06), (.27, .25, .25), G2, 12), scheibe(1.12, .1, .2, .2, GO, TU, 12, 1, (0, 0, .02))] + [ast((v * .15, 1.58, .02), (v * .19, 1.84, 0), .1, .02, G2, 5) for v in (-1, 1)] + [ast((v * .13, .9, .16), (v * .13, .52, .26), .09, .09, G1, 6) for v in (-1, 1)] + [ei((v * .1, 1.45, .28), (.05, .055, .03), GO, 6) for v in (-1, 1)] + [ast((.26, .52, -.2), (.42, .56, .16), .07, .06, G1, 6)]
    bau('py_katze', L)

def sumpf():
    """8-1: Seerosen, Stammkrokodil, Reitfrösche mit Fliegen, Blattwippe und alles, was am Blubbermoor wächst"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def rot(L, w, a, b): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array([p[a] * c - p[b] * s_ if k == a else p[a] * s_ + p[b] * c if k == b else p[k] for k in range(3)]); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    rx = lambda L, w: rot(L, w, 1, 2); ry = lambda L, w: rot(L, w, 2, 0); rz = lambda L, w: rot(L, w, 0, 1)
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    G1, G2, G3, G4 = (96, 190, 92), (134, 218, 112), (62, 146, 82), (190, 238, 142)
    B1, B2, B3, B4 = (146, 104, 72), (114, 78, 60), (182, 138, 96), (212, 176, 128)
    MO, MD, RO, PI1, PI2, WE, DU, GO, GD = (120, 176, 78), (84, 138, 70), (236, 96, 92), (255, 150, 190), (255, 198, 222), (255, 250, 238), (52, 40, 66), (255, 206, 92), (226, 160, 58)
    # ---- Seerosenblatt, Halbmesser 1: Kerbe, heller Rand, der sich hochbiegt, helle Adern
    def blatt(f1, f2, rand, ader):
        P, N, C = [], [], []; n = 26; von, bis = .2, math.tau - .2
        w = lambda k: von + (bis - von) * k / n + .5
        def rein(e, f, nn=(0, 1., 0)):
            for q in ((0, 1, 2), (0, 2, 3)) if len(e) == 4 else ((0, 1, 2),):
                v = np.cross(np.array(e[q[1]]) - e[q[0]], np.array(e[q[2]]) - e[q[0]])
                if np.dot(v, nn) < 0: q = q[::-1]
                for i in q: P.append(np.array(e[i], float)); N.append(np.array(nn, float)); C.append(tuple(f[i]) + (255,))
        o = lambda k, r, y: (math.sin(w(k)) * r, y, math.cos(w(k)) * r)
        for k in range(n):
            h = f2 if k % 4 < 2 else f1
            rein([(0, .1, 0), o(k, .55, .08), o(k + 1, .55, .08)], [ader, h, h])
            rein([o(k, .55, .08), o(k + 1, .55, .08), o(k + 1, .92, .1), o(k, .92, .1)], [h, h, f1, f1])
            rein([o(k, .92, .1), o(k + 1, .92, .1), o(k + 1, 1.0, .2), o(k, 1.0, .2)], [f1, f1, rand, rand], (-math.sin(w(k)) * .5, .86, -math.cos(w(k)) * .5))
            rein([o(k, 1.0, .2), o(k + 1, 1.0, .2), o(k + 1, .94, -.06), o(k, .94, -.06)], [rand, rand, G3, G3], (math.sin(w(k)), .1, math.cos(w(k))))
        return [(P, N, C)] + [glatt((0, .1, 0), (math.sin(w(k)) * .86, .115, math.cos(w(k)) * .86), .028, .012, ader, 4) for k in range(2, n, 4)]
    bau('mo_blatt', blatt(G1, G2, G4, (206, 244, 160)))
    bau('mo_bblatt', blatt((74, 170, 112), (104, 200, 134), (255, 190, 214), (190, 240, 190)))
    L = [ei((0, .16, 0), (.17, .13, .17), GO, 10)]
    for r, h, n, f, g in ((.42, .12, 8, PI1, .17), (.32, .3, 7, PI2, .15), (.2, .42, 5, WE, .12)):
        for k in range(n): v = k * math.tau / n + h * 3; L += an(ry(rx([ei((0, 0, .5 * r + .06), (g, .05, .5 * r + .1), f, 8)], -h * 1.9), v), (0, .1, 0))
    bau('mo_bluete', L)
    # ---- Stammkrokodil. Leib von z = -1.2 bis .8, liegt wie ein Baumstamm im Gras. Kiefer drehen sich im Nullpunkt, Nase bei z = 1.6
    z = np.random.default_rng(81)
    L = rx([scheibe(-1.15, 1.95, .5, .56, B1, B4, 18)], math.pi / 2) + [ei((0, 0, -1.15), (.5, .5, .34), B1, 14), ei((0, -.14, -.1), (.5, .42, 1.1), G2, 14)]
    for k in range(13): v = -1.5 + k * .26 + z.uniform(-.05, .05); a, b = sorted(z.uniform(-1.15, .7, 2)); L.append(glatt((math.sin(v) * .53, math.cos(v) * .53, a), (math.sin(v) * .55, math.cos(v) * .55, max(b, a + .5)), .035, .03, (B2, B3)[k % 2], 5))
    L += [ei((x, y, q), g, f, 9) for x, y, q, g, f in ((-.2, .47, -.5, (.3, .12, .42), MO), (.16, .5, .1, (.34, .11, .3), MD), (.3, .4, -.8, (.2, .12, .24), MO), (-.36, .34, .35, (.16, .12, .24), MD))]
    for x, q, g in ((.3, -.32, 1.), (.16, -.5, .72), (.38, -.12, .6)): L += [ast((x, .42, q), (x * 1.1, .42 + .3 * g, q), .06 * g, .05 * g, WE, 6), ei((x * 1.1, .42 + .32 * g, q), (.17 * g, .12 * g, .17 * g), RO, 10)] + [kugel((x * 1.1 + .09 * g * v, .42 + .4 * g, q + .06 * g * v), .035 * g, WE, 1, 5) for v in (-1, 1)]
    L += [ast((-.34, .34, -.75), (-.62, .78, -.9), .08, .05, B2, 6), ei((-.68, .86, -.9), (.16, .05, .1), G2, 7), ei((-.56, .92, -.96), (.1, .05, .15), G1, 7)]
    bau('mo_k_leib', L)
    L = [ei((0, .1, .22), (.54, .34, .42), B1, 14), ei((0, .05, .9), (.4, .22, .76), B1, 14), ei((0, .1, .8), (.33, .22, .72), B3, 12), ei((0, .1, 1.5), (.3, .17, .2), B1, 10)]
    L += [ei((v * .3, .36, .2), (.22, .22, .24), B1, 10) for v in (-1, 1)] + [ei((v * .13, .27, 1.52), (.09, .08, .1), B2, 7) for v in (-1, 1)] + [ei((v * .13, .3, 1.6), (.04, .035, .03), DU, 5) for v in (-1, 1)] + [ei((.06, .3, .75), (.2, .07, .26), MO, 8)]
    L += [ast((v * (.36 - .1 * k / 4), -.06, .5 + k * .25), (v * (.35 - .1 * k / 4), -.2, .5 + k * .25), .06, .015, WE, 5) for v in (-1, 1) for k in range(5)]
    bau('mo_k_ober', L)
    L = [ei((0, -.12, .2), (.5, .24, .4), G1, 12), ei((0, -.14, .88), (.37, .15, .74), G2, 13), ei((0, -.05, .8), (.29, .1, .62), (255, 140, 150), 11), ei((0, -.02, .72), (.17, .09, .42), (240, 110, 130), 9)]
    L += [ast((v * (.31 - .09 * k / 4), -.06, .6 + k * .24), (v * (.31 - .09 * k / 4), .08, .6 + k * .24), .055, .015, WE, 5) for v in (-1, 1) for k in range(4)]
    bau('mo_k_unter', L)
    bau('mo_k_wach', augen(.3, .46, .36, .17, 'böse')); bau('mo_k_zu', augen(.3, .42, .4, .17, 'froh')); bau('mo_k_wirr', augen(.3, .46, .36, .17, 'schwindlig')); bau('mo_k_gross', augen(.3, .5, .36, .21))
    q = lambda t: (0, .02 - .1 * t, -1.75 * t)
    L = [t for k in range(7) for a, r in ((q(k / 7), .46 * (1 - k / 7.6)),) for t in (ei(a, (r, r * .94, .3), (B1, B3)[k % 2], 11), ast((0, a[1] + r * .8, a[2]), (0, a[1] + r * 1.3 + .05, a[2] - .1), .1 * (1 - k / 10), .03, (MD, MO)[k % 2], 5))]
    L += [ast(q(1), (.12, .16, -1.95), .06, .04, B2, 6), ei((.2, .24, -2.0), (.2, .05, .11), G2, 7)]
    bau('mo_k_schwanz', L)
    bau('mo_k_bein', [ast((0, 0, 0), (.3, -.16, 0), .17, .14, G1, 8), ei((.4, -.3, .08), (.2, .1, .26), G2, 9)] + [ei((.32 + k * .09, -.32, .32), (.05, .05, .07), WE, 5) for k in range(3)])
    # ---- Frösche: Reitfrosch mit Decke, ohne Decke, uralt mit Moosbart. Blick nach z. Das offene Maul ist ein eigenes Teil
    def frosch(f1, f2, f3, saat):
        z = np.random.default_rng(saat)
        L = [ei((0, .56, -.1), (.86, .54, .92), f1, 18), ei((0, .42, .12), (.78, .42, .82), f2, 14), ei((0, .72, .42), (.74, .36, .52), f1, 14)]
        for v in (-1, 1): L += [ei((v * .74, .44, -.42), (.36, .4, .54), f1, 12), ei((v * .92, .1, -.12), (.24, .1, .46), f3, 9), ast((v * .55, .42, .5), (v * .68, .08, .78), .14, .11, f1, 7), ei((v * .7, .07, .92), (.2, .07, .2), f2, 8), ei((v * .42, 1.03, .5), (.26, .26, .26), f1, 11), ei((v * .62, .64, .74), (.1, .07, .06), (255, 170, 160), 7)]
        L += [ei((x, y, q), (.13 * g, .06, .13 * g), f3, 7) for x, y, q, g in ((.3, 1.04, -.2, 1.2), (-.34, 1.02, -.34, 1.), (.12, .98, -.66, .9), (-.2, .86, -.86, .8), (.56, .88, -.44, .8))]
        return L
    R = frosch(G1, G4, G3, 3); A = augen(.42, 1.08, .64, .19)
    M = [ast((a * .56, .62 + .06 * abs(a) , .92 - .2 * abs(a)), (b * .56, .62 + .06 * abs(b), .92 - .2 * abs(b)), .03, .03, G3, 5) for a, b in ((-1, -.5), (-.5, 0), (0, .5), (.5, 1))]
    bau('mo_frosch', R + A + M)
    bau('mo_reit', R + A + M + [ei((0, .86, -.24), (.62, .3, .5), RO, 13), ei((0, .9, -.24), (.5, .29, .4), (255, 150, 120), 12)] + [kugel((math.cos(w) * .62, .8, -.24 + math.sin(w) * .5), .06, GO, 1, 6) for w in (k * math.tau / 12 for k in range(12))])
    bau('mo_maul', [ei((0, .62, .72), (.5, .27, .3), (150, 52, 74), 13), ei((0, .52, .84), (.36, .11, .2), (255, 130, 150), 10), ei((0, .84, .74), (.56, .12, .32), G1, 12), ei((0, .4, .78), (.54, .11, .3), G4, 12)])
    L = frosch((108, 152, 96), (196, 210, 142), (82, 118, 84), 5) + M + augen(.42, 1.06, .64, .18, 'müde')
    L += [ei((x, y, q), g, f, 9) for x, y, q, g, f in ((0, .42, .92, (.42, .22, .14), MO), (-.2, .22, .98, (.2, .26, .1), MD), (.2, .2, .98, (.2, .3, .1), MO), (0, .1, 1.02, (.16, .3, .09), MD), (0, 1.08, -.1, (.4, .12, .4), MO))]  # Moosbart und Moos auf dem Kopf
    L += [ast((.98, 0, .7), (.9, 1.7, .6), .05, .06, B1, 6), ei((.89, 1.76, .6), (.13, .13, .13), B3, 7)] + [ast((v * .42 - .16, 1.4, .56), (v * .42 + .16, 1.36, .66), .05, .03, MO, 5) for v in (-1, 1)]
    bau('mo_alt', L)
    bau('mo_zunge', [glatt((0, 0, 0), (0, 0, 1), .11, .11, (255, 120, 146), 8)]); bau('mo_zspitze', [ei((0, 0, 0), (.24, .2, .26), (255, 146, 166), 11), ei((0, .1, .02), (.14, .1, .15), (255, 190, 200), 8)])
    # ---- Fliegen: Leib und Flügel getrennt, damit sie schwirren. Blick nach z
    def fliege(f1, f2, streif): return [ei((0, 0, 0), (.26, .25, .3), f1, 11), ei((0, .02, -.14), (.24, .23, .24), f2, 10)] + ([ei((0, .02, -.2), (.255, .24, .07), streif, 10)] if streif else []) + augen(.15, .1, .22, .13) + mund(-.07, .29, .07) + [ast((v * .06, .22, .14), (v * .16, .42, .26), .018, .018, DU, 4) for v in (-1, 1)] + [kugel((v * .16, .43, .27), .035, f2, 1, 5) for v in (-1, 1)]
    bau('mo_fliege', fliege((124, 116, 196), (92, 84, 164), None)); bau('mo_gold', fliege((255, 206, 84), (240, 168, 52), WE))
    bau('mo_fluegel', [ei((.3, .06, -.06), (.3, .025, .17), (226, 242, 255), 9)])
    L = [ei((0, 0, 0), (.78, .72, .84), (146, 98, 178), 16), ei((0, -.1, .1), (.68, .6, .74), (178, 130, 204), 14)] + [ei((0, .02, -.3 - .22 * k), (.79 - .13 * k, .73 - .12 * k, .09), GO, 14) for k in range(2)]
    L += augen(.3, .2, .62, .23, 'müde') + mund(-.18, .8, .2, 'böse') + [ei((v * .5, -.06, .6), (.13, .09, .08), (255, 150, 160), 7) for v in (-1, 1)] + [ast((v * .2, .64, .3), (v * .42, 1.0, .5), .035, .03, DU, 5) for v in (-1, 1)] + [kugel((v * .42, 1.02, .51), .08, GO, 1, 7) for v in (-1, 1)] + [ast((v * .4, -.56, k * .3), (v * .56, -.8, k * .36), .05, .04, DU, 5) for v in (-1, 1) for k in (-1, 0, 1)]
    bau('mo_brummer', L)
    bau('mo_libelle', [ei((0, 0, .1), (.09, .1, .14), (70, 180, 200), 8), ast((0, 0, 0), (0, .03, -.6), .05, .025, (96, 216, 220), 6)] + augen(.06, .05, .2, .06))
    # ---- Blattwippe: Bock und Brett. Das Brett zeigt mit z zum hohen Ende, Drehpunkt in der Mitte, 3,4 m zwischen den Sitzen
    bau('mo_w_bock', rz([scheibe(-.95, 1.9, .42, .42, B1, B4, 16)], math.pi / 2) + [ei((-.3, .38, 0), (.3, .1, .26), MO, 8)])
    L = [glatt((0, 0, -1.8), (0, 0, 1.8), .17, .17, B3, 8), glatt((-.2, .02, -1.5), (-.2, .02, 1.5), .1, .1, B1, 6), glatt((.2, .02, -1.5), (.2, .02, 1.5), .1, .1, B1, 6)]
    for v in (-1, 1): L += an(ry(blatt(G1, G2, (GO if v > 0 else G4), (206, 244, 160)), 0 if v > 0 else math.pi), (0, .1, v * 1.7), .92)
    bau('mo_w_brett', L)
    # Seil: Pfahl mit aufgewickeltem Tau und rotem Griff
    L = [scheibe(0, 1.5, .17, .13, B1, B4, 10), ei((0, .06, 0), (.36, .14, .36), MO, 9), ast((0, 1.3, 0), (0, 1.3, .5), .08, .07, B2, 6)] + [scheibe(.55 + k * .1, .1, .24, .24, (B4, (236, 206, 150))[k % 2], None, 12) for k in range(5)] + [glatt((0, 1.28, .46), (0, .95, .5), .035, .035, B4, 5), ei((0, .84, .5), (.13, .15, .13), RO, 9)]
    bau('mo_seil', L)
    # Knüppelbrücke: 2 m lang (x), 8 m breit (z), Oberkante bei 0
    L = [glatt((-.75 + k * .5, -.22, -3.7 - .15 * (k % 2)), (-.75 + k * .5, -.22, 3.7 + .15 * ((k + 1) % 2)), .25, .25, (B3, B1, B3, B4)[k], 9) for k in range(4)] + [ei((-.75 + k * .5, -.22, v * 3.78), (.24, .24, .06), B4, 9) for k in range(4) for v in (-1, 1)] + [glatt((-1, .02, v * 2.6), (1, .02, v * 2.6), .06, .06, (236, 206, 150), 5) for v in (-1, 1)]
    bau('mo_bruecke', L)
    # ---- Was hier wächst
    z = np.random.default_rng(12); L = []
    for k in range(13):
        w, r = z.uniform(0, 6.28), z.uniform(.05, .5); x, y = math.cos(w) * r, math.sin(w) * r; h = z.uniform(1.1, 2.1); nx, ny = x * 1.5 + z.uniform(-.1, .1), y * 1.5
        L.append(glatt((x, 0, y), (nx, h, ny), .045, .015, (G1, G3, MO)[k % 3], 4))
        if k % 3 == 0: L += [ast((nx * .97, h * .86, ny * .97), (nx, h * 1.04, ny), .075, .075, B2, 6), glatt((nx, h * 1.04, ny), (nx, h * 1.16, ny), .018, .01, B4, 4)]
    bau('mo_schilf', L)
    L = [glatt((math.cos(w) * .08, 0, math.sin(w) * .08), (math.cos(w) * r, h, math.sin(w) * r), .05, .008, f, 4) for w, r, h, f in ((k * 2.4, .22 + .05 * (k % 3), .42 + .1 * (k % 4), (G1, MO, G3)[k % 3]) for k in range(9))]
    bau('mo_gras', L)
    L = [ast((0, 0, 0), (.2, 1.5, 0), .5, .34, B1, 10), ast((.2, 1.5, 0), (-.1, 3.0, .1), .34, .24, B1, 9)] + [ast((0, .15, 0), (math.cos(w) * .95, -.05, math.sin(w) * .95), .24, .1, B2, 6) for w in (.3, 1.7, 3.1, 4.6)]
    L += [ei((x, y, q), (g, g * .72, g), f, 9) for x, y, q, g, f in ((-.1, 3.7, 0, 1.35, MD), (.9, 3.4, .3, .95, MO), (-1.0, 3.4, -.1, 1.0, MO), (0, 3.4, .9, .9, G3), (.1, 3.5, -.9, .95, MD))]
    for k in range(26): w = k * 2.399; r = 1.2 + .5 * ((k * 7) % 5) / 5; l = 1.1 + 1.1 * ((k * 3) % 7) / 7; x, y = math.cos(w) * r, math.sin(w) * r; L += [glatt((x * .86, 3.45, y * .86), (x * 1.12, 2.95, y * 1.12), .15, .12, (MO, MD, G1)[k % 3], 4), glatt((x * 1.12, 2.95, y * 1.12), (x * 1.16, 2.95 - l, y * 1.16), .12, .03, (MO, G1, MD)[k % 3], 4)]
    bau('mo_weide', L)
    L = [scheibe(0, .55, .55, .44, B1, B4, 14), scheibe(.55, .015, .26, .26, B3, B3, 12)] + [ast((0, .12, 0), (math.cos(w) * .85, -.03, math.sin(w) * .85), .2, .08, B2, 6) for w in (.2, 1.6, 2.9, 4.4)] + [ei((-.3, .5, .2), (.26, .12, .22), MO, 8)]
    for x, y, q, g in ((.5, .3, .3, 1.), (.62, .16, .12, .75), (.34, .12, .56, .8)): L += [ei((x, y, q), (.2 * g, .07 * g, .2 * g), (255, 170, 96), 9), ei((x, y + .04, q), (.14 * g, .06 * g, .14 * g), (255, 206, 140), 8)]
    bau('mo_stumpf', L)
    L = []
    for k in range(6):
        w = k * math.tau / 6 + .2; c, s_ = math.cos(w), math.sin(w); q = lambda t: np.array((c * t * .75, .75 * math.sin(t * 2.2), s_ * t * .75))
        for j in range(4): a, b = q(j / 4), q((j + 1) / 4); L.append(glatt(a, b, .03, .02, G3, 3)); L += [ei((a + b) / 2 + np.array((-s_ * v, 0, c * v)) * (.14 - .025 * j), (.06 + .11 * abs(s_) * (1 - j / 5), .02, .06 + .11 * abs(c) * (1 - j / 5)), (G1, G2)[j % 2], 4) for v in (-1, 1)]
    bau('mo_farn', L)
    bau('mo_stein', [ei((0, .22, 0), (.62, .42, .5), (138, 146, 140), 9), ei((.45, .12, .2), (.32, .24, .3), (118, 126, 126), 8), ei((-.06, .5, 0), (.44, .17, .36), MO, 9), ei((.42, .3, .2), (.2, .1, .2), MD, 7)])
    L = [ast((-1.1, -.05, 0), (.3, .5, .1), .2, .2, B2, 7), ast((.3, .5, .1), (1.1, .2, -.1), .2, .1, B2, 7), ast((.1, .45, .1), (.3, 1.25, -.2), .12, .06, B1, 6), ast((.25, 1.0, -.12), (.62, 1.4, -.1), .06, .03, B1, 5), ast((-.5, .2, 0), (-.7, .75, .3), .1, .05, B1, 5), ei((0, .6, .1), (.4, .1, .2), MO, 8)]
    bau('mo_ast', L)
    bau('mo_linse', [scheibe(0, .02, .16 + .05 * (k % 3), .16 + .05 * (k % 3), ((168, 210, 90), (140, 190, 80), G2)[k % 3], None, 7, 1, (math.cos(k * 2.4) * (.12 + .09 * k), .004 * (k % 3), math.sin(k * 2.4) * (.12 + .09 * k))) for k in range(9)])


def nebel():
    """8-2: Irrlichter, Knotenschlange, Nebelgeister, Laterne und das Haus mit den Froschfüßen"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def rot(L, w, a, b):
        c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array([p[a] * c - p[b] * s_ if k == a else p[a] * s_ + p[b] * c if k == b else p[k] for k in range(3)])
        return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    rx = lambda L, w: rot(L, w, 1, 2); ry = lambda L, w: rot(L, w, 2, 0); rz = lambda L, w: rot(L, w, 0, 1)
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    WE, DU, GO, GD, RO = (255, 250, 238), (52, 40, 66), (255, 206, 92), (226, 160, 58), (236, 96, 92)
    B1, B2, B3, B4 = (146, 104, 72), (114, 78, 60), (182, 138, 96), (212, 176, 128)
    MO, MD = (120, 176, 78), (84, 138, 70)
    # ---- Irrlicht: runder Tropfen mit geringelter Flammenspitze, Ärmchen und Backen. Mitte im Nullpunkt, Blick nach z
    def irr(f, h, d, locke):
        L = [ei((0, 0, 0), (.5, .46, .46), f, 16), ei((0, -.06, .08), (.42, .36, .4), h, 14)]
        q = [(0, .3, .5 * .8), (.03 * locke, .52, .27), (.14 * locke, .74, .18), (.32 * locke, .88, .11), (.44 * locke, .8, .05)]
        for (x, y, r), (x2, y2, r2) in zip(q, q[1:]): L.append(ast((x, y, -.04), (x2, y2, -.04), r, r2, f, 10))
        L += augen(.17, .06, .4, .125) + [ei((v * .32, -.08, .36), (.09, .06, .05), d, 7) for v in (-1, 1)] + mund(-.13, .47, .11)
        return L + [t for v in (-1, 1) for t in (ast((v * .44, -.1, .05), (v * .66, .06, .12), .08, .06, f, 6), kugel((v * .69, .1, .13), .09, h, 1, 7))]
    bau('nb_blau', irr((92, 170, 255), (176, 222, 255), (255, 170, 200), 1)); bau('nb_gruen', irr((104, 214, 120), (196, 250, 176), (255, 190, 150), -1)); bau('nb_rosa', irr((255, 130, 190), (255, 206, 228), (255, 110, 120), 1))
    # ---- Knotenschlange. Kopf: Mitte im Nullpunkt, Blick nach z. Glieder werden zu einem dicken Leib aneinandergelegt
    S1, S2, S3, SB = (70, 178, 170), (44, 138, 144), (255, 214, 104), (232, 246, 206)
    L = [ei((0, .06, 0), (.62, .5, .6), S1, 18), ei((0, -.06, .44), (.5, .33, .46), S1, 15), ei((0, -.2, .3), (.5, .28, .56), SB, 14), ei((0, .32, -.2), (.42, .28, .42), S2, 12)]
    L += [ei((v * .3, .4, .16), (.24, .22, .24), S1, 10) for v in (-1, 1)] + [ei((v * .42, -.04, .44), (.12, .09, .1), (255, 150, 150), 8) for v in (-1, 1)] + [ei((v * .11, .1, .86), (.045, .035, .03), DU, 5) for v in (-1, 1)]
    L += [ei((x, .55 - abs(x) * .3, z), (.11, .05, .11), S3, 7) for x, z in ((0, -.28), (.24, -.36), (-.24, -.36), (0, -.52))] + mund(-.14, .88, .2)
    bau('kn_kopf', L)
    bau('kn_zunge', [glatt((0, 0, 0), (0, -.02, .34), .05, .04, (255, 96, 120), 6)] + [glatt((0, -.02, .32), (v * .12, .02, .5), .035, .015, (255, 96, 120), 5) for v in (-1, 1)])
    bau('kn_maul', [ei((0, -.1, .62), (.36, .3, .28), (150, 52, 74), 13), ei((0, -.24, .66), (.27, .12, .22), (255, 130, 150), 10)] + [ast((v * .2, .12, .84), (v * .2, -.06, .88), .055, .012, WE, 6) for v in (-1, 1)])
    bau('kn_wach', augen(.29, .46, .34, .19)); bau('kn_wirr', augen(.29, .46, .34, .2, 'schwindlig')); bau('kn_zu', augen(.29, .42, .4, .18, 'froh')); bau('kn_boese', augen(.29, .46, .34, .19, 'böse'))
    bau('kn_glied', [ei((0, 0, 0), (.46, .42, .36), S1, 13), ei((0, -.16, 0), (.4, .28, .33), SB, 10)])
    bau('kn_ring', [ei((0, .015, 0), (.47, .43, .3), S3, 13), ei((0, .03, 0), (.485, .42, .13), S2, 12), ei((0, -.16, 0), (.4, .29, .3), SB, 10)])
    # Schwanzspitze mit Schleife, z zeigt nach vorn zum Leib
    L = [ast((0, 0, .1), (0, .02, -.7), .2, .06, S1, 9)] + [ei((v * .22, .2, -.3), (.2, .13, .09), RO, 9) for v in (-1, 1)] + [kugel((0, .2, -.28), .1, (255, 150, 120), 1, 7)] + [ast((v * .05, .14, -.32), (v * .2, -.04, -.44), .05, .06, RO, 5) for v in (-1, 1)]
    bau('kn_schwanz', L)
    # Der Knoten: eine Brezel aus Schlange, liegt flach, Halbmesser etwa 1
    n = 44; q = [np.array(((math.sin(t) + 2 * math.sin(2 * t)) * .34, .42 - .26 * math.sin(3 * t), (math.cos(t) - 2 * math.cos(2 * t)) * .34)) for t in (k * math.tau / n for k in range(n))]
    bau('kn_knoten', [glatt(q[k], q[(k + 1) % n] + (q[(k + 1) % n] - q[k]) * .5, .3, .3, S3 if k % 6 == 0 else S1 if k % 6 > 2 else (84, 194, 180), 10) for k in range(n)])
    # ---- Nebelgeist: weiches Laken mit Wellensaum, Ärmchen. Unten bei 0, Blick nach z. Gesichter getrennt
    G1, G2, G3 = (206, 222, 246), (232, 242, 255), (168, 190, 230)
    def laken(f1, f2, f3, b=.52, h=1.25):
        L = [ei((0, h * .62, 0), (b, h * .42, b * .92), f1, 17), ei((0, h * .64, .13), (b * .8, h * .34, b * .84), f2, 14), scheibe(.2, h * .42, b * .98, b * .96, f1, None, 18)]
        L += [ei((math.cos(w) * b * .74, .2, math.sin(w) * b * .74), (b * .33, .2, b * .33), (f1, f3)[k % 2], 8) for k, w in ((k, k * math.tau / 8) for k in range(8))]
        return L + [t for v in (-1, 1) for t in (ast((v * b * .8, h * .56, .1), (v * b * 1.3, h * .68, .3), .11, .085, f1, 7), kugel((v * b * 1.34, h * .71, .33), .12, f2, 1, 8))]
    bau('nb_geist', laken(G1, G2, G3))
    bau('nb_g_wach', augen(.18, .86, .43, .13) + mund(.64, .49, .1) + [ei((v * .33, .7, .37), (.08, .055, .05), (255, 176, 200), 7) for v in (-1, 1)])
    bau('nb_g_buh', augen(.18, .92, .42, .14, 'böse') + [ei((0, .62, .44), (.17, .2, .12), (108, 60, 110), 11), ei((0, .52, .5), (.1, .08, .08), (255, 130, 160), 8)])
    bau('nb_g_schreck', augen(.19, .9, .42, .17) + [ei((0, .62, .47), (.07, .09, .05), (108, 60, 110), 8)])
    bau('nb_g_augen', [ei((v * .18, .88, .44), (.1, .14, .07), (255, 244, 190), 10) for v in (-1, 1)] + [ei((v * .18, .88, .5), (.04, .1, .04), (120, 80, 150), 7) for v in (-1, 1)])
    # Nebelmuhme: dieselbe Gestalt mit Rüschenhaube und Häkeltuch
    L = laken((186, 176, 226), (218, 210, 246), (150, 138, 202), .56, 1.25) + [ei((0, 1.12, -.08), (.5, .3, .46), WE, 15)] + [kugel((math.cos(w) * .5, 1.02 + .1 * math.sin(w), -.02 + math.sin(w) * .46), .095, (255, 236, 244), 1, 7) for w in (k * math.tau / 14 for k in range(14))]
    L += [ei((0, 1.36, -.22), (.14, .1, .14), RO, 8)] + [ei((math.sin(w) * .5, .56 - .06 * math.cos(w * 2), math.cos(w) * .48), (.17, .15, .13), ((236, 120, 140), (255, 176, 150))[k % 2], 8) for k, w in ((k, -1.5 + k * .33) for k in range(10))] + [kugel((0, .5, .58), .09, GO, 1, 7)]
    bau('nb_muhme', L)
    # ---- Laterne: Henkel oben im Nullpunkt, hängt nach unten. Dach wie ein Seerosenblatt
    L = [scheibe(-.62, .08, .24, .26, B2, B1, 12), scheibe(-.2, .05, .27, .2, MD, MO, 12), ei((0, -.14, 0), (.17, .08, .17), MO, 9), ei((0, -.06, 0), (.06, .05, .06), RO, 6)]
    L += [glatt((math.cos(w) * .21, -.55, math.sin(w) * .21), (math.cos(w) * .21, -.18, math.sin(w) * .21), .025, .025, B2, 5) for w in (k * math.tau / 5 for k in range(5))]
    L += [ast((math.cos(a) * .16, math.sin(a) * .14 - .06, 0), (math.cos(b) * .16, math.sin(b) * .14 - .06, 0), .022, .022, GD, 5) for a, b in ((k * math.pi / 6, (k + 1) * math.pi / 6) for k in range(6))]
    bau('nb_laterne', L); bau('nb_glut', [ei((0, -.37, 0), (.16, .18, .16), (255, 232, 140), 12), ei((0, -.42, 0), (.1, .1, .1), (255, 190, 90), 8)])
    # ---- Das Haus: Leib unten bei 0 (steht auf dem Bauch), Fenster sind Augen, die Tür ist der Mund. Blick nach z
    W1, W2, D1, D2 = (240, 222, 184), (222, 196, 154), (150, 96, 150), (178, 122, 176)
    L = [kasten((0, 1.25, 0), (1.7, 1.25, 1.35), W1), kasten((0, .16, 0), (1.82, .18, 1.47), (150, 146, 156)), ei((0, .5, 0), (1.86, .62, 1.5), W2, 14)]
    L += [kasten((v * 1.66, 1.3, z), (.13, 1.25, .13), B2) for v in (-1, 1) for z in (-1.3, 1.3)] + [kasten((0, 2.46, z), (1.8, .12, .12), B2) for z in (-1.34, 1.34)] + [ast((v * 1.5, .75, 1.38), (v * .95, 2.3, 1.38), .09, .09, B1, 6) for v in (-1, 1)]
    for k in range(7):  # Dach: runde Schindelreihen, oben schief wie eine Zipfelmütze
        t = k / 6; y = 2.5 + 1.75 * t; g = 1 - .82 * t; L.append(ei((.22 * t * t * 1.6, y, -.05 * t), (2.25 * g + .1, .3, 1.85 * g + .1), (D1, D2)[k % 2], 16))
    L += [ast((.36, 4.3, -.05), (.75, 4.85, -.05), .24, .1, D1, 9), kugel((.82, 4.95, -.05), .16, GO, 1, 8)]
    L += [kasten((-1.05, 3.5, -.4), (.24, .75, .24), (176, 120, 110)), kasten((-1.05, 4.28, -.4), (.32, .1, .32), (150, 98, 96))]
    L += [ei((x, y, z), g, MO, 8) for x, y, z, g in ((1.4, 2.72, 1.2, (.5, .16, .4)), (-1.6, 2.7, .6, (.4, .14, .5)), (.4, 3.45, 1.1, (.4, .13, .25)))] + [ei((0, .82, 1.42), (.44, .62, .1), B2, 14), ei((0, .8, 1.47), (.35, .54, .09), B1, 13), kugel((.2, .8, 1.58), .06, GO, 1, 6)]
    for v in (-1, 1): L += [ei((v * .92, 1.62, 1.33), (.42, .42, .1), B2, 14)]
    bau('hb_leib', L)
    bau('hb_zu', [t for v in (-1, 1) for t in (ei((v * .92, 1.62, 1.38), (.34, .34, .1), (232, 206, 160), 13), *[ast((v * .92 + q * .24, 1.56 - .08 * (1 - q * q), 1.5), (v * .92 + (q + .5) * .24, 1.56 - .08 * (1 - (q + .5) ** 2), 1.5), .035, .035, DU, 5) for q in (-1, -.5, 0, .5)])])
    bau('hb_wach', [ei((v * .92, 1.62, 1.38), (.34, .34, .1), (255, 240, 170), 13) for v in (-1, 1)] + augen(.92, 1.62, 1.42, .2))
    # Froschfuß: Knöchel im Nullpunkt, Zehen nach z, liegt flach
    L = [ei((0, .22, 0), (.42, .3, .5), (108, 196, 104), 12), ei((0, .1, .5), (.5, .13, .5), (134, 218, 112), 12)]
    for v in (-1, 0, 1): L += [ast((v * .22, .12, .5), (v * .56, .1, 1.12 - .1 * abs(v)), .14, .12, (108, 196, 104), 7), ei((v * .58, .12, 1.18 - .1 * abs(v)), (.18, .13, .18), (190, 238, 142), 8)]
    bau('hb_fuss', L)

def haus():
    """8-3: Knarz' Beine, Kordeln, seine Stube, der Wecker Rappel, Sessel und Fußspuren"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    WE, DU, GO, GD, RO = (255, 250, 238), (52, 40, 66), (255, 206, 92), (226, 160, 58), (232, 88, 92)
    B1, B2, B3, B4 = (146, 104, 72), (114, 78, 60), (182, 138, 96), (212, 176, 128)
    # ---- Ringelsocke: ein Stück Bein, 1 lang nach oben, wird auf Länge gezogen
    L = []
    for k in range(6): L.append(scheibe(k / 6, 1 / 6, .235 if k % 2 else .215, .235 if k % 2 else .215, RO if k % 2 else WE, None, 11))
    bau('hb_socke', L); bau('hb_knie', [ei((0, 0, 0), (.29, .27, .29), WE, 10), ei((0, .02, .02), (.3, .1, .3), RO, 10)])
    # ---- Kordel: Seil 1 lang nach unten, Griff mit Quaste im Nullpunkt, dazu der Ausleger unter dem Dach
    bau('hb_schnur', [scheibe(-1, 1, .055, .055, GD, None, 7)])
    L = [glatt((math.cos(a) * .3, math.sin(a) * .3 - .3, 0), (math.cos(a + math.tau / 12) * .3, math.sin(a + math.tau / 12) * .3 - .3, 0), .085, .085, RO if k % 2 else WE, 7) for k, a in ((k, k * math.tau / 12) for k in range(12))]
    L += [ei((0, .06, 0), (.13, .12, .13), GO, 9)]  # ein großer Ring zum Anfassen
    bau('hb_quaste', L); bau('hb_ausleger', [glatt((0, 0, 0), (1, 0, 0), .1, .09, B1, 7), ei((1, 0, 0), (.06, .2, .2), B2, 9)])
    # ---- Tür weit auf: Knarz gähnt. Liegt über der gemalten Tür, die Zunge ist der Teppich
    bau('hb_gaehn', [ei((0, .86, 1.4), (.62, .84, .2), B2, 16), ei((0, .86, 1.46), (.53, .75, .2), (44, 26, 44), 16), ei((0, .3, 1.6), (.36, .14, .22), (236, 122, 128), 12), ei((0, .42, 1.66), (.26, .05, .1), (255, 160, 160), 9)])
    # ---- Fußspur: flache Pfütze, Zehen nach z
    H, D = (128, 172, 186), (88, 126, 128)
    L = [ei((0, -.02, 0), (.62, .045, .72), D, 14), ei((0, 0, 0), (.5, .045, .6), H, 14)]
    for v in (-1, 0, 1): L += [ei((v * .52, -.02, .92 - .1 * abs(v)), (.27, .045, .36), D, 10), ei((v * .52, 0, .92 - .1 * abs(v)), (.18, .045, .27), H, 10)]
    bau('hb_spur', L)
    # ---- Stube: Dielen, Tapete, Bett, Ofen, Regal. Betreten wird x -9 bis 9 und z -5,6 bis 5,6. Ringsum nur Dunkel
    DK = (30, 24, 42)
    L = [kasten((0, -.4, 10), (60, .42, 60), DK), kasten((0, 14, -8.6), (60, 15, .2), DK), kasten((-15, 14, 10), (.2, 15, 60), DK), kasten((15, 14, 10), (.2, 15, 60), DK)]
    for k in range(10):  # Dielen mit versetzten Stößen
        z = -6.6 + k * 1.33; f = (B1, (158, 114, 80), (136, 96, 68))[k % 3]; x = (-3.2, 2.4, 5.1, -5.6)[k % 4]
        L += [kasten(((x - 9.7) / 2, -.09, z), ((x + 9.7) / 2 - .03, .12, .635), f), kasten(((x + 9.7) / 2, -.09, z), ((9.7 - x) / 2 - .03, .12, .635), tuple(int(q * .95) for q in f))]
    for r, f in ((3.5, (196, 84, 96)), (3.15, (246, 214, 160)), (2.5, (196, 84, 96)), (1.9, (120, 96, 160)), (.8, (246, 214, 160))): L.append(scheibe(.03 + .003 * (3.6 - r), .003, r, r, f, None, 30))
    for k in range(20): L.append(kasten((-9.26 + k * .975, 2.35, -7.35), (.4875, 2.4, .1), ((112, 132, 158), (128, 148, 172))[k % 2]))  # gestreifte Tapete
    L += [kasten((0, .55, -7.2), (9.8, .55, .08), B2), kasten((0, 1.12, -7.16), (9.8, .07, .13), B3), kasten((0, 4.75, -7.2), (9.8, .16, .2), B2)]
    for v in (-1, 1): L += [kasten((v * 9.8, 1.5, -.4), (.1, 1.55, 6.9), (112, 132, 158)), kasten((v * 9.72, .4, -.4), (.1, .42, 6.9), B2), kasten((v * 9.8, 3.05, -.4), (.16, .1, 7), B2), kasten((v * 9.8, 1.5, 6.5), (.2, 1.65, .2), B2)]
    L += [kasten((0, .1, 6.6), (9.8, .16, .12), B2)]
    for v in (-1, 1): L += [ei((v * 3.1, 3.1, -7.2), (.98, .98, .12), B3, 18), ei((v * 3.1, 3.1, -7.15), (.82, .82, .12), (52, 62, 110), 18), kasten((v * 3.1, 3.1, -7.02), (.05, .82, .04), B3), kasten((v * 3.1, 3.1, -7.02), (.82, .05, .04), B3)]  # Fenster: außen sind es die Augen
    L += [ei((3.42, 3.42, -7.05), (.2, .2, .03), (255, 244, 190), 10), *[ei((x, y, -7.05), (.04, .04, .03), WE, 5) for x, y in ((-3.5, 3.5), (-2.75, 3.35), (-3.3, 2.75), (2.75, 3.5), (3.5, 2.7))]]
    L += [kasten((-6.6, .32, -6.35), (1.75, .3, .7), B2), kasten((-6.6, .7, -6.3), (1.7, .2, .66), WE), kasten((-6.1, .84, -6.25), (1.25, .15, .74), (112, 156, 122)), ei((-7.8, 1.02, -6.35), (.5, .22, .5), WE, 12), kasten((-8.42, .9, -6.35), (.1, .9, .74), B1), kasten((-4.82, .6, -6.35), (.1, .6, .74), B1)]
    L += [kasten((-6.7 + k * .55, 1.0, -6.25), (.1, .02, .745), (246, 214, 160)) for k in range(4)]
    L += [scheibe(.12, 1.7, .62, .56, (92, 86, 104), None, 14, 1, (6.6, 0, -6.45)), scheibe(1.8, .16, .72, .72, (70, 64, 82), None, 14, 1, (6.6, 0, -6.45)), scheibe(1.9, 2.9, .2, .2, (78, 72, 90), None, 9, 1, (6.6, 0, -6.6)), ei((6.6, .85, -5.9), (.34, .3, .08), (60, 40, 50), 10), ei((6.6, .82, -5.86), (.26, .22, .08), (255, 168, 80), 10)]
    L += [kasten((8.3, 1.25, -6.7), (.75, 1.25, .35), B2), *[kasten((8.3, .5 + .72 * k, -6.5), (.66, .05, .32), B3) for k in range(3)]]
    for k in range(3):
        for q in range(5): L.append(kasten((7.8 + q * .24, .74 + .72 * k, -6.45), (.09, .19 - .03 * ((q + k) % 3), .16), ((206, 96, 92), (96, 140, 176), (232, 186, 96), (120, 164, 110), (170, 120, 176))[(q * 2 + k) % 5]))
    L += [kasten((.0, 3.0, -7.2), (.75, .6, .06), GD), kasten((0, 3.0, -7.13), (.62, .47, .05), (250, 236, 206)), ei((0, 2.92, -7.07), (.26, .24, .03), (150, 96, 150), 10), ei((0, 2.76, -7.05), (.2, .14, .03), (240, 222, 184), 9)]  # Bild: Knarz als kleine Hütte
    bau('hb_stube', L)
    # ---- Sessel, Blick nach z
    S1, S2 = (106, 150, 146), (134, 180, 172)
    L = [kasten((0, .42, .05), (.62, .26, .58), S1), ei((0, .72, .1), (.6, .16, .56), S2, 12), ei((0, 1.0, -.5), (.74, .85, .24), S1, 14), ei((0, 1.0, -.36), (.52, .6, .18), S2, 12)]
    for v in (-1, 1): L += [glatt((v * .74, .72, -.4), (v * .74, .72, .55), .22, .22, S1, 9), ei((v * .74, .72, .6), (.21, .21, .08), S2, 10), kasten((v * .72, .38, .08), (.16, .3, .5), S1)]
    L += [ei((x, .09, z), (.1, .1, .1), B2, 7) for x in (-.6, .6) for z in (-.4, .5)] + [ei((0, 1.86, -.5), (.12, .08, .08), GO, 7)]
    bau('hb_sessel', L)
    # ---- Rappel, der Wecker: steht auf zwei Füßen, Blick nach z. Hammer im Drehpunkt, Augen einzeln
    T1, T2 = (92, 168, 180), (64, 126, 144)
    L = [scheibe(-.42, .84, 1.0, 1.0, T1, T2, 26, 0)]
    L = [([np.array((-p[2], p[1] + 1.22, p[0])) for p in P], [np.array((-n[2], n[1], n[0])) for n in N], C) for P, N, C in L]
    L += [ei((0, 1.22, .36), (.98, .98, .12), GO, 24), ei((0, 1.22, .42), (.85, .85, .12), WE, 24)]
    L += [ei((math.sin(k * math.tau / 12) * .7, 1.22 + math.cos(k * math.tau / 12) * .7, .53), (.075, .075, .03) if k % 3 == 0 else (.045, .045, .03), RO if k % 3 == 0 else DU, 6) for k in range(12)]
    for v in (-1, 1): L += [ei((v * .62, 2.28, 0), (.44, .32, .44), GO, 14), scheibe(2.08, .07, .47, .47, GD, None, 14, 1, (v * .62, 0, 0)), ei((v * .66, 2.62, 0), (.09, .09, .09), GD, 7), glatt((v * .5, 1.95, 0), (v * .6, 2.12, 0), .07, .07, T2, 6), glatt((v * .5, .42, 0), (v * .68, .1, .08), .13, .13, T2, 7), ei((v * .7, .11, .2), (.2, .12, .3), RO, 9)]
    bau('rp_leib', L)
    bau('rp_hammer', [glatt((0, 0, 0), (0, .5, 0), .045, .045, T2, 6), ei((0, .54, 0), (.17, .13, .13), RO, 9)])
    auge = lambda art: an(augen(.3, 0, 0, .2, art), (0, 1.34, .55))
    mund = [glatt((-.26 + k * .13, .88 + (.07 if k % 2 else 0), .54), (-.13 + k * .13, .95 - (.07 if k % 2 else 0), .54), .032, .032, DU, 5) for k in range(4)]
    bau('rp_wach', auge('böse') + mund); bau('rp_wirr', auge('schwindlig') + [ei((0, .9, .54), (.14, .1, .03), DU, 9)])
    bau('rp_froh', auge('froh') + [ast((-.14, .92, .55), (0, .86, .56), .03, .03, DU, 5), ast((0, .86, .56), (.14, .92, .55), .03, .03, DU, 5)])
    # ---- Sein großer Zeiger: Stab 1 lang nach z, die Spitze einzeln
    bau('rp_zeiger', [([np.array(p) for p in P], N, C) for P, N, C in [kasten((0, .3, .5), (.13, .07, .5), DU)]] + [kasten((0, .38, .5), (.06, .02, .5), GO)])
    bau('rp_spitze', [ei((0, .3, .25), (.34, .09, .4), DU, 12), ei((0, .32, .75), (.13, .07, .42), DU, 9), ei((0, .38, .25), (.18, .05, .22), GO, 9)])


def quaken():
    """8-4: Zungenkröte, Oma Unk, Frau Unke, Quaksteine, Schilftor und das Riesenblatt"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    G1, G2, G3, G4 = (96, 190, 92), (134, 218, 112), (62, 146, 82), (190, 238, 142)
    B1, B2, B3, B4 = (146, 104, 72), (114, 78, 60), (182, 138, 96), (212, 176, 128)
    V1, V2, V3, OR, OH = (226, 132, 84), (255, 226, 178), (176, 92, 66), (150, 62, 92), (255, 214, 120)
    RO, PI1, WE, DU, GO, GD, MO = (236, 96, 92), (255, 150, 190), (255, 250, 238), (52, 40, 66), (255, 206, 92), (226, 160, 58), (120, 176, 78)
    # ---- Zungenkröte: breit, lila, voller Warzen. Blick nach z, etwa 1,1 m breit
    warz = [(.24, .74, -.1, 1.2), (-.26, .72, -.2, 1.), (.02, .78, -.32, .9), (.42, .56, -.3, .9), (-.46, .52, -.08, 1.), (.16, .62, -.56, .8), (-.2, .56, -.6, .9), (.5, .5, .08, .7), (-.06, .8, .02, .7)]
    def kroete(rund):
        if rund:  # kugelrund: die Beinchen stehen ab
            L = [ei((0, .86, 0), (.95, .86, .95), V1, 20), ei((0, .74, .16), (.84, .72, .85), V2, 16)]
            for k, (x, y, q, g) in enumerate(warz): v = np.array((x * 1.5, y - .2, q * 1.5)); v = v / np.linalg.norm(v); L.append(ei(v * .93 * np.array((1, .9, 1)) + (0, .86, 0), (.12 * g, .1 * g, .12 * g), OR if k % 2 else OH, 7))
            for v in (-1, 1): L += [ei((v * .92, .5, .3), (.2, .1, .13), V3, 8), ei((v * .55, .06, .3), (.24, .09, .28), V3, 9), ei((v * .3, 1.62, .3), (.2, .19, .2), V1, 10)]
            return L
        L = [ei((0, .42, -.08), (.66, .4, .62), V1, 17), ei((0, .3, .1), (.58, .3, .55), V2, 13), ei((0, .52, .28), (.6, .27, .38), V1, 14)]
        for k, (x, y, q, g) in enumerate(warz): L.append(ei((x, y, q), (.09 * g, .07 * g, .09 * g), OR if k % 2 else OH, 7))
        for v in (-1, 1): L += [ei((v * .54, .3, -.3), (.26, .3, .36), V1, 11), ei((v * .66, .07, -.08), (.19, .08, .34), V3, 9), ast((v * .42, .32, .34), (v * .56, .08, .56), .12, .09, V1, 7), ei((v * .58, .06, .64), (.17, .06, .16), V3, 8), ei((v * .32, .78, .32), (.21, .2, .2), V1, 10)]
        return L
    M = [ast((a * .5, .44 - .05 * abs(a), .64 - .17 * abs(a)), (b * .5, .44 - .05 * abs(b), .64 - .17 * abs(b)), .028, .028, V3, 5) for a, b in ((-1, -.5), (-.5, 0), (0, .5), (.5, 1))]
    bau('qk_leib', kroete(False) + M); bau('qk_rund', kroete(True) + [ei((0, .98, .92), (.3, .1, .1), PI1, 10)] + [ast((a, 1.06, .92), (b, 1.06, .92), .03, .03, V3, 5) for a, b in ((-.3, 0), (0, .3))])
    bau('qk_wach', augen(.32, .82, .43, .15)); bau('qk_boese', augen(.32, .82, .43, .15, 'böse')); bau('qk_zu', augen(.32, .8, .46, .15, 'froh')); bau('qk_wirr', augen(.32, .82, .43, .15, 'schwindlig')); bau('qk_gross', augen(.3, 1.66, .42, .19))
    bau('qk_maul', [ei((0, .42, .52), (.42, .22, .2), (150, 52, 74), 12), ei((0, .34, .6), (.3, .09, .14), (255, 130, 150), 9), ei((0, .6, .52), (.48, .1, .24), V1, 11), ei((0, .24, .54), (.44, .1, .22), V2, 11)])
    bau('qk_backe', [ei((0, 0, 0), (.24, .22, .22), (255, 190, 150), 11), ei((.02, .06, .12), (.1, .07, .06), WE, 6)])
    # ---- Oma Unk: Lockenwickler, Brille und Schultertuch, sitzt auf derselben Kröte
    L = [ei((0, .56, -.2), (.68, .3, .56), (112, 104, 196), 15), ei((0, .6, -.2), (.6, .3, .48), (140, 134, 222), 13)] + [kugel((math.cos(w) * .5, .72 + .1 * math.sin(w * 3), -.24 + math.sin(w) * .4), .05, WE, 1, 6) for w in (k * math.tau / 9 for k in range(9))]
    L += [glatt((v * .2 - .11, 1.02 + .04 * h, -.02 - .22 * h), (v * .2 + .11, 1.02 + .04 * h, -.02 - .22 * h), .1, .1, (PI1, (255, 190, 214))[(v + h) % 2], 9) for v in (-1, 0, 1) for h in (0, 1)] + [ei((0, .94, -.12), (.42, .14, .34), (226, 222, 236), 12)]
    for v in (-1, 1):
        for k in range(12): a, b = k * math.tau / 12, (k + 1) * math.tau / 12; L.append(glatt((v * .32 + math.sin(a) * .2, .82 + math.cos(a) * .2, .58), (v * .32 + math.sin(b) * .2, .82 + math.cos(b) * .2, .58), .022, .022, GO, 4))
    L += [glatt((-.12, .84, .58), (.12, .84, .58), .022, .022, GO, 4), ei((0, .36, .66), (.12, .1, .07), RO, 8)]
    bau('qk_oma', L)
    # ---- Frau Unke, die Dirigentin: steht auf zwei Beinen, gelber Bauch, Frack und Fliege. Der Arm dreht sich in der Schulter
    U1, U2, FR = (108, 128, 96), (255, 206, 92), (66, 56, 92)
    L = [ei((0, .72, 0), (.42, .5, .36), FR, 14), ei((0, .7, .12), (.33, .44, .28), U2, 12), ei((0, 1.3, .04), (.48, .34, .42), U1, 15), ei((0, 1.2, .14), (.42, .22, .36), U2, 12)]
    L += [ei((x, y, q), (.07, .05, .04), RO, 6) for x, y, q in ((.12, .82, .38), (-.14, .66, .39), (.08, .52, .38), (-.1, .92, .36))]
    for v in (-1, 1): L += [ei((v * .22, .1, .12), (.2, .08, .3), U1, 8), ast((v * .2, .3, 0), (v * .22, .12, 0), .1, .08, U1, 6), ei((v * .24, .4, -.3), (.13, .34, .08), FR, 8), ei((v * .26, 1.58, .16), (.17, .17, .16), U1, 9), ei((v * .13, 1.0, .36), (.13, .09, .05), RO, 7)]
    L += [ei((0, 1.0, .4), (.05, .06, .05), GO, 6), ast((-.38, .92, .04), (-.58, .66, .26), .1, .08, FR, 7), ei((-.6, .64, .3), (.1, .09, .1), U1, 7)] + augen(.26, 1.62, .27, .12, 'müde') + mund(1.2, .52, .16, 'froh')
    L += [ei((0, 1.72, -.12), (.2, .12, .18), (226, 222, 236), 9), ei((0, 1.86, -.16), (.13, .12, .13), (226, 222, 236), 8)]
    bau('qk_unke', L)
    bau('qk_arm', [ast((0, 0, 0), (.24, .2, .2), .1, .08, FR, 7), ei((.27, .24, .23), (.1, .09, .1), U1, 7), glatt((.27, .24, .23), (.42, .82, .42), .028, .014, WE, 5), kugel((.26, .2, .22), .045, B3, 1, 6)])
    bau('qk_pult', [scheibe(0, .06, .3, .26, B2, B1, 10), glatt((0, 0, 0), (0, .95, 0), .045, .04, B2, 6)] + [([np.array((p[0], .98 + p[1] * .8 + p[2] * .5, p[2] * .8 - p[1] * .4)) for p in P], N, C) for P, N, C in (kasten((0, 0, 0), (.42, .02, .28), B1), kasten((0, .03, 0), (.36, .012, .24), WE))] + [ei((-.2 + .13 * k, 1.03 + .05 * (k % 2), .04 * (k % 2)), (.04, .02, .03), DU, 5) for k in range(4)])
    # ---- Quakstein: runder Trittstein mit Moosrand, darauf eine helle Scheibe mit Froschfuß (die färbt das Spiel ein)
    L = [scheibe(0, .16, 1.12, 1.02, (138, 146, 140), (166, 172, 166), 24)] + [ei((math.cos(w) * 1.06, .05, math.sin(w) * 1.06), (.2, .1 + .03 * (k % 3), .2), (MO, G1, (104, 156, 74))[k % 3], 7) for k, w in ((k, k * math.tau / 13 + .1 * (k % 2)) for k in range(13))]
    bau('qk_stein', L)
    fuss = [ei((0, .2, -.3), (.2, .035, .2), (150, 150, 150), 9)] + [q for v in (-.55, 0, .55) for q in (glatt((0, .2, -.26), (math.sin(v) * .62, .2, math.cos(v) * .62 - .26), .05, .045, (150, 150, 150), 5), ei((math.sin(v) * .64, .2, math.cos(v) * .64 - .26), (.11, .04, .11), (150, 150, 150), 8))]
    bau('qk_ton', [scheibe(.14, .05, .84, .8, (226, 226, 226), (255, 255, 255), 24)] + fuss)
    # ---- Schilftor: ein Büschel, 1,1 m breit; oben zusammengebunden. Dazu das Schild mit dem Froschkopf
    z = np.random.default_rng(84); L = []
    for k in range(24):
        x, q = z.uniform(-.55, .55), z.uniform(-.28, .28); h = z.uniform(2.1, 3.1)
        L.append(glatt((x, 0, q), (x * .82 + z.uniform(-.08, .08), h, q), .075, .03, (G1, G3, MO, B3)[k % 4], 4))
        if k % 3 == 0: L += [ast((x * .84, h * .84, q), (x * .8, h * 1.02, q), .1, .1, B2, 7), glatt((x * .8, h * 1.02, q), (x * .8, h * 1.12, q), .022, .01, B4, 4)]
    L += [ei((0, y, 0), (.6, .1, .36), f, 12) for y, f in ((1.55, B4), (1.66, (236, 206, 150)), (.5, B4))]
    bau('qk_halm', L)
    L = [scheibe(-.09, .18, .74, .74, B2, B2, 20), scheibe(-.12, .24, .62, .62, B4, B4, 20)]
    L = [([np.array((p[0], p[2], p[1])) for p in P], [np.array((n[0], n[2], n[1])) for n in N], C) for P, N, C in L]; L = [([q for k in range(0, len(P), 3) for q in (P[k], P[k + 2], P[k + 1])], [q for k in range(0, len(N), 3) for q in (N[k], N[k + 2], N[k + 1])], C) for P, N, C in L]
    L += [ei((0, -.04, .16), (.42, .3, .12), G1, 13), ei((0, -.14, .2), (.34, .16, .11), G4, 11)] + augen(.24, .22, .18, .13) + mund(-.1, .3, .2) + [ei((v * .24, .2, .1), (.17, .17, .1), G1, 9) for v in (-1, 1)]
    bau('qk_schild', L)
    # ---- Das Riesenblatt in echter Größe (Halbmesser 7,6): hochgebogener Rand, dicke Adern wie Radspeichen
    P, N, C = [], [], []; n = 60; R = 7.6
    o = lambda k, r, y: (math.sin(k * math.tau / n) * r, y, math.cos(k * math.tau / n) * r)
    def rein(e, f, nn):
        for q in (0, 1, 2), (0, 2, 3):
            v = np.cross(np.array(e[q[1]]) - e[q[0]], np.array(e[q[2]]) - e[q[0]])
            if np.dot(v, nn) < 0: q = q[::-1]
            for i in q: P.append(np.array(e[i], float)); N.append(np.array(nn, float) / np.linalg.norm(nn)); C.append(tuple(f[i]) + (255,))
    ringe = [(.02, G4), (1.5, (150, 226, 124)), (3.6, G2), (5.6, (112, 204, 100)), (6.9, G1), (7.35, G2)]
    for k in range(n):
        h = lambda f: tuple(int(c * (1.05 if k % 6 < 3 else .95)) if c * 1.05 < 255 else 255 for c in f)
        for (r1, f1), (r2, f2) in zip(ringe, ringe[1:]): rein([o(k, r1, 0), o(k + 1, r1, 0), o(k + 1, r2, 0), o(k, r2, 0)], [h(f1), h(f1), h(f2), h(f2)], (0, 1, 0))
        a = (k + .5) * math.tau / n; s_, c_ = math.sin(a), math.cos(a)
        rein([o(k, 7.35, 0), o(k + 1, 7.35, 0), o(k + 1, 7.62, .3), o(k, 7.62, .3)], [h(G2), h(G2), G4, G4], (-s_, .8, -c_))
        rein([o(k, 7.62, .3), o(k + 1, 7.62, .3), o(k + 1, 7.4, -.5), o(k, 7.4, -.5)], [(255, 178, 190), (255, 178, 190), (196, 92, 120), (196, 92, 120)], (s_, .1, c_))
    L = [(P, N, C)] + [glatt((math.sin(w) * .3, -.05, math.cos(w) * .3), (math.sin(w) * 7.2, -.01, math.cos(w) * 7.2), .08, .045, (196, 240, 150), 6) for w in (k * math.tau / 12 for k in range(12))]
    L += [glatt((math.sin(w) * 3.6, -.02, math.cos(w) * 3.6), (math.sin(w + v) * 7.1, .0, math.cos(w + v) * 7.1), .06, .03, (186, 234, 142), 5) for w in (k * math.tau / 12 for k in range(12)) for v in (-.17, .17)] + [ei((0, -.02, 0), (.5, .06, .5), (206, 244, 160), 12)]
    bau('qk_riese', L)


def grossmaul():
    """8-5: König Großmaul mit klappbarem Maul, Balken, Schwanz und Baumstamm-Rolle, was er verschluckt hat, dazu das Maul von innen fürs Zähneputzen"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def rot(L, w, a, b): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array([p[a] * c - p[b] * s_ if k == a else p[a] * s_ + p[b] * c if k == b else p[k] for k in range(3)]); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    rx = lambda L, w: rot(L, w, 1, 2); ry = lambda L, w: rot(L, w, 2, 0); rz = lambda L, w: rot(L, w, 0, 1)
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    K1, K2, K3, K4 = (66, 158, 112), (98, 192, 132), (44, 118, 92), (232, 224, 150)   # Haut, hell, dunkel, Bauch
    MO, MD, G4 = (120, 176, 78), (84, 138, 70), (190, 238, 142)
    B1, B2, B3, B4 = (146, 104, 72), (114, 78, 60), (182, 138, 96), (212, 176, 128)
    R1, R2, R3, ZA, ZB, STB = (255, 132, 148), (236, 100, 126), (176, 58, 92), (255, 250, 232), (232, 218, 184), (150, 128, 104)
    WE, DU, GO, GD, RO, BL = (255, 250, 238), (52, 40, 66), (255, 206, 92), (226, 160, 58), (236, 96, 92), (120, 196, 240)
    z = np.random.default_rng(85)
    zahn = lambda x, y, q, h, r, f=ZA: glatt((x, y, q), (x, y + h, q), r, r * .3, f, 7)
    # ---- Kopf, Blick nach z. Das Gelenk liegt im Nullpunkt der Kiefer (im Spiel auf Höhe .95 und .9 m hinter der Mitte). Schnauze bei z = 3.7
    U = [ei((0, -.42, .3), (1.62, .56, 1.1), K1, 20), ei((0, -.45, 1.9), (1.34, .42, 1.75), K1, 20), ei((0, -.62, 1.6), (1.2, .4, 1.9), K4, 16), ei((0, -.2, 1.75), (1.1, .2, 1.6), R3, 16), ei((0, -.13, 1.7), (.74, .2, 1.35), R1, 16), ei((0, -.02, 1.6), (.1, .1, 1.1), R2, 8)]
    for v in (-1, 1):
        U += [zahn(v * (1.16 - .3 * (k / 5) ** 2), -.2, .75 + k * .46, .42 - .04 * (k % 2), .17) for k in range(6)]
        U += [ei((v * 1.16, -.16, 1.5), (.2, .14, 1.4), K2, 10)]
    U += [zahn(x, -.18, 3.36 - .5 * abs(x), .34, .14) for x in (-.36, 0, .36)]
    U += [ei((1.5, -.1, .55), (.42, .44, .5), (255, 150, 140), 13), ei((1.62, 0, .62), (.24, .24, .3), (255, 178, 164), 9)]  # die dicke Backe mit Pflaster
    U += an(ry([kasten((0, 0, 0), (.24, .085, .03), WE), kasten((0, 0, .004), (.085, .24, .03), WE)], 1.2), (1.9, .06, .72))
    bau('gm_unter', U)
    O = [ei((0, .22, .25), (1.6, .68, 1.0), K1, 20), ei((0, .16, 1.7), (1.26, .5, 1.7), K1, 20), ei((0, .2, 3.05), (.86, .42, .62), K1, 16), ei((0, .42, 1.3), (.8, .4, 1.7), K2, 15), ei((0, -.02, 1.75), (1.1, .16, 1.62), R2, 16)]
    O += [glatt((v * .1 - .9 * (v == 0), -.16, .7 + k * .42), (v * .85, -.12, .8 + k * .42), .05, .04, R1, 5) for v in (-1, 1) for k in range(5)]  # Rillen am Gaumen
    for v in (-1, 1):
        O += [zahn(v * (1.12 - .32 * (k / 5) ** 2), -.02, .98 + k * .44, -.42 + .05 * (k % 2), .17) for k in range(5)]
        O += [ei((v * 1.1, .06, 1.5), (.2, .15, 1.45), K2, 10), ei((v * .66, .84, .1), (.5, .46, .5), K1, 14), ei((v * .7, .96, -.12), (.4, .4, .4), K3, 11)]
        O += [ei((v * .36, .58, 3.16), (.25, .18, .25), K3, 9), ei((v * .36, .63, 3.34), (.12, .1, .08), DU, 7)]
    O += [zahn(x, -.04, 3.4 - .4 * abs(x), -.34, .14) for x in (-.4, .4)]
    for x, q, g in ((-.62, 1.55, 1.), (.5, 1.95, .8), (.12, 1.25, .7), (-.2, 2.3, .6)): O.append(ei((x, .62 + .02 * g, q), (.24 * g, .1, .26 * g), (K3, MO)[g < .9], 9))
    # Krone, ein wenig schief
    kr = [scheibe(0, .26, .52, .56, GO, GD, 20)] + [glatt((math.sin(w) * .54, .22, math.cos(w) * .54), (math.sin(w) * .62, .62, math.cos(w) * .62), .13, .04, GO, 6) for w in (k * math.tau / 7 for k in range(7))]
    kr += [kugel((math.sin(w) * .63, .68, math.cos(w) * .63), .08, (RO, BL)[k % 2], 1, 7) for k, w in ((k, k * math.tau / 7) for k in range(7))] + [ei((math.sin(w) * .56, .12, math.cos(w) * .56), (.09, .07, .09), (BL, WE)[k % 2], 7) for k, w in ((k, (k + .5) * math.tau / 7) for k in range(7))]
    O += an(rz(rx(kr, .1), -.13), (.06, .9, -.32))
    bau('gm_ober', O)
    for n, art, g in (('wach', '', .3), ('boese', 'böse', .3), ('zu', 'froh', .38), ('weh', 'schwindlig', .33), ('muede', 'müde', .31)): bau('gm_' + n, augen(.66, .98, .46 + .14 * (n == 'zu'), g, art) + [ei((v * .66, 1.0, .4), (.36, .37, .27), K2, 11) for v in (-1, 1) if n == 'zu'])
    # ---- Leib: ein Hügel mit Gras, Pilzen und einem Bäumchen, dahinter im Wasser. Und zwei Pranken
    L = [ei((0, .1, -1.6), (2.0, 1.25, 1.9), K1, 22), ei((0, .55, -1.9), (1.55, 1.05, 1.5), MD, 18), ei((0, .72, -1.8), (1.25, .98, 1.2), MO, 16), ei((0, -.1, -.4), (1.75, .8, 1.1), K1, 18)]
    L += [glatt((x, .9 + .55 * (1 - abs(x) / 1.4), q), (x * 1.02, 1.5 + .62 * (1 - abs(x) / 1.4), q - .16), .24, .04, (K3, K2)[k % 2], 6) for k, (x, q) in enumerate(((-.95, -1.1), (.95, -1.1), (-1.05, -1.9), (1.05, -1.9), (-.8, -2.6), (.8, -2.6)))]
    L += [glatt((-.15, 1.5, -1.75), (-.02, 2.35, -1.85), .1, .06, B1, 6), ei((0, 2.55, -1.85), (.46, .42, .46), (96, 190, 92), 11), ei((.24, 2.78, -1.7), (.3, .27, .3), G4, 9), kugel((-.26, 2.5, -1.5), .08, RO, 1, 6), kugel((.3, 2.5, -1.42), .08, RO, 1, 6)]
    for x, q, g in ((.55, -1.4, 1.), (.72, -1.62, .7)): L += [glatt((x, 1.45, q), (x, 1.75, q), .07 * g, .06 * g, WE, 6), ei((x, 1.75 + .02 * g, q), (.2 * g, .14 * g, .2 * g), RO, 9)]
    for _ in range(26): w, r = z.uniform(0, 6.28), z.uniform(.2, 1.15); x, q = math.sin(w) * r, -1.8 + math.cos(w) * r; y = .72 + .95 * math.sqrt(max(0, 1 - (r / 1.27) ** 2)); L.append(glatt((x, y, q), (x + z.uniform(-.1, .1), y + .24, q), .04, .01, G4, 4))
    bau('gm_leib', L)
    L = [ast((0, .05, -.5), (0, .02, .1), .34, .3, K1, 9), ei((0, 0, .25), (.46, .22, .42), K2, 12)] + [glatt((x, .04, .5), (x * 1.15, .0, .84), .11, .03, ZA, 6) for x in (-.26, 0, .26)]
    bau('gm_pranke', L)
    # ---- der wehe Zahn: braunstaubig, mit Loch, pocht
    bau('gm_zahn', [ei((0, .24, 0), (.36, .34, .34), ZB, 12)] + [ei((x, .52, q), (.17, .15, .17), ZB, 8) for x in (-.15, .15) for q in (-.14, .14)] + [ei((.12, .5, .16), (.15, .15, .14), STB, 8), ei((.13, .54, .24), (.09, .1, .06), DU, 7), ei((-.2, .28, .24), (.12, .1, .07), STB, 7)] + [ei((0, .02, 0), (.46, .12, .44), RO, 12)])
    # ---- Balken (liegt entlang x, Mitte im Nullpunkt)
    L = rz([scheibe(-1.0, 2.0, .17, .15, B1, B4, 9)], math.pi / 2) + [glatt((a, .15 * math.cos(w), .15 * math.sin(w)), (b, .155 * math.cos(w), .155 * math.sin(w)), .024, .02, (B2, B3)[k % 2], 4) for k, (a, b, w) in enumerate(((-.8, .3, .3), (-.2, .85, 1.5), (-.9, .1, 2.7), (-.4, .7, 4.), (-.7, .2, 5.2)))]
    L += [ast((.3, .1, .05), (.44, .34, .08), .05, .035, B2, 5), ei((.48, .4, .08), (.13, .05, .08), MO, 7)]
    bau('gm_balken', L)
    # ---- Schwanz, 6 lang nach z, Ansatz im Nullpunkt. Zacken obenauf
    L = []
    for k in range(13):
        t = k / 13; r = .62 * (1 - .82 * t); L += [ei((0, 0, 6.1 * t), (r * 1.05, r, .42), (K1, K2)[k % 2], 12), ei((0, -r * .3, 6.1 * t), (r * .8, r * .78, .36), K4, 9)]
        L.append(glatt((0, r * .8, 6.1 * t), (0, r * 1.25 + .16, 6.1 * t - .14), .15 * (1 - .5 * t), .03, (K3, MO)[k % 2], 5))
    bau('gm_schwanz', L)
    # ---- Die Rolle: der ganze König als Baumstamm, 2 lang entlang z, das Spiel zieht ihn in die Länge
    L = rx([scheibe(-.86, 1.6, .86, .9, K1, K2, 20)], math.pi / 2)
    L += [([np.array((p[0] * .97, p[1] * .97 - .1, p[2] * .92)) for p in P], N, C) for P, N, C in rx([scheibe(-.86, 1.6, .84, .86, K4, K4, 18)], math.pi / 2)]
    for k in range(9): v = -1.4 + k * .35; L += [glatt((math.sin(v) * .86, math.cos(v) * .86, q), (math.sin(v) * 1.02, math.cos(v) * 1.02, q), .1, .04, (K3, MO)[(k + j) % 2], 5) for j, q in enumerate((-.7, -.42, -.14, .14, .42))]
    L += [ei((0, 0, -.9), (.62, .62, .14), K3, 14), ei((.3, .72, -.3), (.34, .22, .16), MO, 9), ei((-.4, .66, .2), (.36, .22, .14), MD, 9)]
    bau('gm_stamm', L)
    L = [ei((0, 0, .2), (.92, .84, .5), K1, 16), ei((0, -.1, .85), (.72, .5, .9), K1, 15), ei((0, -.3, .8), (.62, .36, .8), K4, 13), ei((0, .2, 1.5), (.46, .3, .3), K2, 11)] + [ei((v * .22, .42, 1.62), (.1, .09, .06), DU, 6) for v in (-1, 1)] + augen(.4, .62, .5, .24, 'schwindlig')
    L += [zahn(v * (.62 - .06 * k), -.04, .7 + k * .28, -.2, .08) for v in (-1, 1) for k in range(4)]
    bau('gm_rollkopf', L)
    # ---- Was er verschluckt hat: Stiefel, Badewanne, Wecker (jeder etwa 1 m)
    bau('gm_stiefel', [ast((0, .3, -.18), (0, .95, -.2), .24, .27, (206, 132, 78), 10), ei((0, .2, .1), (.27, .22, .46), (206, 132, 78), 12), ei((0, .05, .08), (.3, .08, .52), B2, 11), ei((0, 1.02, -.2), (.31, .1, .31), WE, 11), ei((0, .06, -.32), (.2, .1, .14), B2, 8)] + [glatt((-.16, .5 + .16 * k, .06 - .03 * k), (.16, .56 + .16 * k, .06 - .03 * k), .03, .03, GO, 4) for k in range(3)])
    bau('gm_wanne', [scheibe(.16, .5, .42, .56, WE, WE, 20), scheibe(.62, .07, .6, .62, (226, 222, 236), (226, 222, 236), 20), scheibe(.68, .02, .5, .5, BL, (166, 224, 250), 18), glatt((0, .6, -.5), (0, 1.0, -.44), .05, .05, GO, 6), glatt((0, 1.0, -.44), (0, .96, -.2), .05, .04, GO, 6)] + [ei((x * .34, .08, q * .34), (.12, .12, .12), GO, 7) for x in (-1, 1) for q in (-1, 1)] + [kugel((x, .76, q), r, (240, 250, 255), 1, 7) for x, q, r in ((.2, .1, .17), (-.14, .22, .13), (-.2, -.14, .16), (.06, -.06, .12))] + [ei((.22, .86, -.2), (.13, .11, .16), GO, 8), kugel((.22, 1.0, -.09), .09, GO, 1, 7), ei((.22, .99, .02), (.05, .03, .06), (240, 130, 60), 5)])
    L = rx([scheibe(-.18, .36, .5, .5, (240, 120, 110), WE, 20)], math.pi / 2); L = an(L, (0, .62, 0)) + [ei((v * .3, 1.16, 0), (.2, .14, .18), GO, 9) for v in (-1, 1)] + [glatt((v * .28, .2, 0), (v * .42, 0, 0), .07, .05, GD, 6) for v in (-1, 1)] + [glatt((0, .62, .2), (0, .94, .2), .035, .02, DU, 4), glatt((0, .62, .2), (.22, .54, .2), .035, .02, DU, 4), kugel((0, 1.22, 0), .08, GD, 1, 6)]
    bau('gm_wecker', L)
    # ---- Wasserstrahl, 1 lang nach z; das Spiel zieht ihn
    bau('gm_strahl', rx([([np.array(p) for p in P], N, C) for P, N, C in [scheibe(0, 1, .34, .46, (150, 214, 250), (214, 242, 255), 14)]], math.pi / 2) + [glatt((math.cos(w) * .3, math.sin(w) * .3, 0), (math.cos(w + .8) * .46, math.sin(w + .8) * .46, 1), .07, .1, WE, 5) for w in (.3, 2.4, 4.5)])
    # ---- Das Maul von innen (Platz 22 mal 13, Mitte im Nullpunkt). Rechts der Schlund, links die Lippe mit den Schneidezähnen
    HX, HZ = 11., 6.5
    P, N, C = [], [], []
    def eck(e, f, n):
        for q in (0, 1, 2), (0, 2, 3):
            v = np.cross(np.array(e[q[1]], float) - e[q[0]], np.array(e[q[2]], float) - e[q[0]])
            if np.dot(v, n) < 0: q = q[::-1]
            for i in q: P.append(np.array(e[i], float)); N.append(np.array(n, float) / np.linalg.norm(n)); C.append(tuple(int(c) for c in f[i]) + (255,))
    mix = lambda a, b, t: tuple(x + (y - x) * t for x, y in zip(a, b))
    NX, NZ = 34, 20
    def far(x, q): return mix(R3, (92, 30, 66), max(0, (x - 6) / 6) * .7)  # der Boden, dunkler nach hinten
    for i in range(NX):
        for k in range(NZ):
            x0, x1, q0, q1 = (-HX - 1 + (2 * HX + 2) * (i + d) / NX for d in (0, 1)), None, None, None
            x0, x1 = x0; q0, q1 = -HZ - .6 + (2 * HZ + 1.2) * k / NZ, -HZ - .6 + (2 * HZ + 1.2) * (k + 1) / NZ
            eck([(x0, .03, q0), (x1, .03, q0), (x1, .03, q1), (x0, .03, q1)], [far(x0, q0), far(x1, q0), far(x1, q1), far(x0, q1)], (0, 1, 0))
    def oval(mx, rx_, rq, y, ringe, n=72):  # glatte Zunge: Ringe eines runden Rechtecks, (Anteil, Farbe) von innen nach außen
        rund = lambda t, w: (mx + rx_ * t * math.copysign(abs(math.cos(w)) ** .5, math.cos(w)), y, rq * t * math.copysign(abs(math.sin(w)) ** .5, math.sin(w)))
        tief = lambda c, x: mix(c, (120, 40, 76), max(0, (x - 6) / 6) * .7)
        for (t0, c0), (t1, c1) in zip(ringe, ringe[1:]):
            for i in range(n):
                w0, w1 = math.tau * i / n, math.tau * (i + 1) / n
                e = [rund(t0, w0), rund(t1, w0), rund(t1, w1), rund(t0, w1)]
                eck(e, [tief(c, p[0]) for c, p in zip((c0, c1, c1, c0), e)], (0, 1, 0))
    oval(.6, 9.4, 3.9, .05, [(0, R1), (.5, R1), (.86, R1), (.95, mix(R1, R3, .35)), (1, R3)])
    oval(.2, 7.4, .34, .07, [(0, mix(R1, R2, .8)), (.4, mix(R1, R2, .7)), (1, R1)], 40)
    L = [(P, N, C)]
    for _ in range(46): x, q = z.uniform(-7.6, 6.5), z.uniform(-3, 3); L.append(ei((x, .02, q), (.16, .05, .13), (255, 164, 176), 6))  # Geschmacksknospen
    for v in (-1, 1):
        L += [ei((-9.6 + k * 1.62, .1, v * (HZ + .45)), (1.05, .5 + .06 * (k % 2), .62), (R1, (255, 150, 164))[k % 2], 11) for k in range(13)]  # Zahnfleisch
        L += [ei((-10.6 + k * 1.9, .05, v * (HZ + 1.75)), (1.4, .95, .95), (K1, K2)[k % 2], 12) for k in range(13)]                            # Lippe
        L += [glatt((-9.8 + k * 1.9, .8, v * (HZ + 1.9)), (-9.8 + k * 1.9, 1.35, v * (HZ + 2.1)), .22, .05, K3, 5) for k in range(12)]
    L += [ei((-HX - 1.0 - .7 * math.cos(w), .05, math.sin(w) * 7.2), (.95, .85, 1.3), (K1, K2)[k % 2], 12) for k, w in ((k, -1.35 + k * .3) for k in range(10))]
    L += [zahn(-HX - .45 - .5 * math.cos(q * .22), 0, q, .72, .34) for q in (-3.6, -1.2, 1.2, 3.6)]
    # der Schlund: ein hoher Bogen, innen dunkel, darüber der Oberkiefer
    for r, f, x, h, vor in ((7.6, K1, 1.7, 5.4, 0), (6.6, R1, 1.2, 4.7, .75), (5.6, R2, .9, 4.1, 1.15), (4.2, R3, .6, 3.3, 1.55), (3.0, (92, 30, 66), .4, 2.5, 1.85)): L.append(([p if p[1] > 0 else np.array((p[0], 0, p[2])) for p in ei((HX + 2.3 - vor, 0, 0), (x, h, r), f, 22)[0]], *ei((0, 0, 0), (x, h, r), f, 22)[1:]))
    bau('gm_maul', L)
    bau('gm_zapf', [ei((0, -.5, 0), (.2, .6, .2), R1, 9), kugel((0, -1.05, 0), .3, R1, 1, 9), ei((-.1, -.98, .1), (.1, .1, .1), (255, 190, 200), 6)])
    # Backenzahn zum Putzen, 1,5 breit; und was darauf klebt
    bau('gm_backzahn', [ei((0, .45, 0), (.78, .62, .5), ZA, 16)] + [ei((x, .92, q), (.36, .24, .25), ZA, 10) for x in (-.36, .36) for q in (-.2, .2)] + [ei((-.34, .72, .36), (.13, .2, .08), WE, 7)])
    bau('gm_dreck', [ei((x, y, q), (a, b, c), f, 9) for x, y, q, a, b, c, f in ((-.32, .98, .1, .42, .22, .34, STB), (.36, .9, -.05, .4, .26, .38, (170, 146, 116)), (0, .5, .38, .56, .34, .18, (170, 146, 116)), (0, .5, -.38, .56, .34, .18, STB), (.6, .46, .08, .24, .34, .32, STB), (-.6, .4, -.06, .24, .32, .34, (170, 146, 116)))] + [kugel(q, .11, f, 1, 6) for q, f in (((.1, 1.14, .1), (255, 150, 190)), ((-.4, 1.16, -.1), BL), ((.46, 1.12, .12), GO), ((.2, .6, .56), (190, 238, 142)), ((-.3, .52, .56), RO))])
    bau('gm_buerste', [glatt((0, 0, -.9), (0, .1, .1), .06, .07, BL, 7), kasten((0, .1, .34), (.12, .06, .3), BL)] + [kasten((x, .24, .12 + k * .11), (.045, .1, .04), WE if k % 2 else (190, 238, 142)) for x in (-.06, .06) for k in range(5)])
    # Tuba, 2 m hoch: Trichter nach oben, Windungen, Staub in den Rohren
    L = [scheibe(1.35, .7, .34, .95, GO, GD, 20), scheibe(2.03, .05, .97, .97, (255, 226, 140), (255, 226, 140), 28)] + [scheibe(2.08 + k * .004, .003, r, r, f, f, 24) for k, (r, f) in enumerate(((.84, (226, 164, 54)), (.66, (188, 122, 44)), (.46, (140, 84, 38)), (.27, (84, 50, 34))))] + [glatt((0, .3, 0), (0, 1.4, 0), .3, .33, GO, 12)]
    for r, y, q, d in ((.62, .75, .1, .15), (.44, .7, .28, .11)):
        for k in range(16): a, b = k * math.tau / 16, (k + 1) * math.tau / 16; L.append(glatt((math.sin(a) * r, y + math.cos(a) * r, q), (math.sin(b) * r, y + math.cos(b) * r, q), d, d, (GO, (255, 218, 120))[k % 2], 7))
    L += [glatt((x, .7, .5), (x, 1.15, .5), .08, .08, GD, 7) for x in (-.18, 0, .18)] + [kugel((x, 1.2, .5), .09, WE, 1, 6) for x in (-.18, 0, .18)] + [glatt((-.6, 1.0, .1), (-.95, 1.25, .35), .06, .05, GO, 6), ei((-1.0, 1.28, .38), (.12, .1, .12), GD, 7)]
    bau('gm_tuba', L)
    # Der Putzvogel vom Nil, wippt am Rand und zeigt auf den nächsten Zahn (Blick und Schnabel nach z)
    bau('gm_vogel', [ei((0, .42, 0), (.24, .24, .34), WE, 11), ei((0, .5, -.1), (.26, .18, .32), (90, 110, 150), 10), kugel((0, .74, .24), .19, WE, 1, 9), ei((0, .84, .2), (.18, .09, .2), DU, 8), glatt((0, .72, .4), (0, .7, .78), .05, .015, (240, 130, 60), 5), ei((0, .5, -.45), (.12, .04, .2), DU, 7)] + [glatt((v * .09, .2, 0), (v * .1, 0, .04), .025, .025, (240, 130, 60), 4) for v in (-1, 1)] + [kugel((v * .15, .77, .33), .045, DU, 1, 6) for v in (-1, 1)])
    # Spülwelle, 13 lang entlang z, läuft nach -x
    P, N, C = [], [], []
    W = [(1.6, 0, (70, 150, 220)), (.9, .55, (96, 180, 236)), (.25, 1.0, (150, 214, 250)), (-.2, 1.12, (250, 254, 255)), (-.5, .92, (250, 254, 255)), (-.32, .6, (120, 200, 244)), (-.45, 0, (84, 164, 226))]
    for k in range(26):
        q0, q1 = -6.6 + k * 13.2 / 26, -6.6 + (k + 1) * 13.2 / 26; h0, h1 = (1 + .12 * math.sin(q * 2.1) for q in (q0, q1))
        for (xa, ya, fa), (xb, yb, fb) in zip(W, W[1:]): eck([(xa, ya * h0, q0), (xa, ya * h1, q1), (xb, yb * h1, q1), (xb, yb * h0, q0)], [fa, fa, fb, fb], (yb - ya, -(xb - xa), 0))
    bau('gm_welle', [(P, N, C)] + [ei((-.42 + z.uniform(-.1, .1), 1.02 + .1 * math.sin(q * 2.1), q), (.2, .16, .26), WE, 7) for q in np.arange(-6.4, 6.5, .52)])


def hoehle():
    """9-1: Klingkristalle, Lichtsteine, Fledermäuse, Olli der Grottenolm, Höhlenkulisse und der Buddelschacht"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def rot(L, w, a, b): c, s_ = math.cos(w), math.sin(w); q = lambda p: np.array([p[a] * c - p[b] * s_ if k == a else p[a] * s_ + p[b] * c if k == b else p[k] for k in range(3)]); return [([q(p) for p in P], [q(n) for n in N], C) for P, N, C in L]
    rx = lambda L, w: rot(L, w, 1, 2); ry = lambda L, w: rot(L, w, 2, 0); rz = lambda L, w: rot(L, w, 0, 1)
    def an(L, m, g=1.): return [([np.array(p) * g + np.array(m, float) for p in P], N, C) for P, N, C in L]
    F1, F2, F3, F4 = (112, 100, 152), (142, 128, 180), (84, 74, 122), (172, 158, 206)   # Fels
    WE, DU, GO, GD = (255, 250, 238), (52, 40, 66), (255, 206, 92), (226, 160, 58)
    z = np.random.default_rng(91)
    def prisma(o, h, r, neig, F, ecken=6):  # geschliffener Kristall: sechs Seiten, schräge Spitze, jede Fläche etwas anders hell
        o = np.array(o, float); s_ = o + np.array((neig[0], 1, neig[1]), float) * h; m = o + (s_ - o) * .72; ax = (s_ - o) / np.linalg.norm(s_ - o); q0 = np.cross(ax, (0, 0, 1)); q0 = q0 / np.linalg.norm(q0); q1 = np.cross(q0, ax); L = []
        E = lambda k, r: q0 * math.cos(k * math.tau / ecken) * r + q1 * math.sin(k * math.tau / ecken) * r
        for k in range(ecken):
            f = F[k % len(F)]; hell = tuple(min(255, int(c + (255 - c) * .45)) for c in f)
            for D, Fa in (((o + E(k, r * .82), o + E(k + 1, r * .82), m + E(k + 1, r)), (f, f, hell)), ((o + E(k, r * .82), m + E(k + 1, r), m + E(k, r)), (f, hell, hell)), ((m + E(k, r), m + E(k + 1, r), s_), (hell, hell, (255, 255, 255)))):
                n = np.cross(D[1] - D[0], D[2] - D[0]); mitte = (E(k, 1) + E(k + 1, 1)); n = n / np.linalg.norm(n)
                if np.dot(n, mitte + ax * .2) < 0: D = D[::-1]; Fa = Fa[::-1]; n = -n
                L.append(([np.array(q) for q in D], [n] * 3, [tuple(c) + (255,) for c in Fa]))
        return L
    def fels(m, r, f, k, n=8): P, N, C = kugel((0, 0, 0), 1, f, 1, n); q = {}; g = np.random.default_rng(k); r = np.array(r, float); return [np.array(p) * r * q.setdefault(tuple(np.round(p, 3)), g.uniform(.84, 1.12)) + np.array(m) for p in P], N, C
    # ---- Klingkristall: Sockel und die Spitzen dazu fast weiß, die Farbe kommt im Spiel
    W1 = ((236, 240, 255), (206, 216, 246), (250, 250, 255), (190, 202, 240))
    bau('hl_sockel', [fels((0, .02, 0), (.78, .26, .7), F1, 1), fels((.42, .06, .3), (.34, .2, .3), F2, 2), fels((-.44, .05, .24), (.32, .18, .28), F3, 3), fels((.05, .08, -.4), (.42, .24, .28), F2, 4)])
    bau('hl_kristall', prisma((0, .08, -.02), 1.95, .34, (.03, .0), W1) + prisma((-.36, .06, .06), 1.2, .23, (-.3, .06), W1) + prisma((.38, .06, .02), 1.36, .25, (.26, -.02), W1) + prisma((.14, .06, .34), .84, .18, (.1, .34), W1) + prisma((-.18, .04, .36), .62, .15, (-.2, .4), W1))
    # ---- Lichtstein der Brücke: sechseckige Glasplatte, oben flach und heller Rand. Erloschen ragt nur ein Stumpf aus dem See
    n6 = lambda r, y, f, d=None, h=.16: scheibe(y, h, r * .96, r, f, d or f, 6)
    bau('hl_stein', [n6(1.2, -.2, (196, 212, 250), (232, 240, 255)), n6(.96, -.04, (240, 246, 255), (255, 255, 255), .03), n6(.52, -.01, (214, 226, 255), (222, 234, 255), .02)] + [kugel((math.cos(w) * 1.06, -.03, math.sin(w) * 1.06), .07, WE, 1, 6) for w in (k * math.tau / 6 for k in range(6))])
    bau('hl_stumpf', [fels((0, -.4, 0), (.4, .34, .4), F3, 6), n6(.34, -.16, (150, 156, 196), (170, 178, 214), .1)])
    # ---- Fledermaus: rund, große Ohren, winzige Zähne. Flügel nur rechts, links wird gespiegelt
    M1, M2, M3 = (222, 122, 62), (255, 190, 122), (122, 62, 74)   # fuchsrot wie ein Flughund, sonst geht er auf dem lila Fels unter
    bau('hl_maus', [ei((0, 0, 0), (.25, .25, .24), M1, 11), ei((0, -.05, .12), (.17, .15, .14), M2, 9)] + [q for v in (-1, 1) for q in (glatt((v * .13, .16, 0), (v * .23, .42, -.02), .1, .02, M1, 7), glatt((v * .135, .18, .04), (v * .215, .36, .02), .055, .012, (255, 178, 196), 6), glatt((v * .045, -.07, .25), (v * .045, -.125, .26), .022, .006, WE, 5))] + augen(.1, .05, .2, .068) + mund(-.045, .255, .06))
    bau('hl_mausweg', [ei((0, 0, 0), (.25, .24, .24), M1, 11), ei((0, -.05, .12), (.17, .15, .14), M2, 9)] + [q for v in (-1, 1) for q in (glatt((v * .15, .13, 0), (v * .33, .2, .05), .1, .02, M1, 7), glatt((v * .16, .15, .04), (v * .3, .2, .08), .05, .012, (255, 178, 196), 6))] + augen(.1, .05, .2, .075, 'schwindlig') + mund(-.05, .25, .06, 'offen'))
    P, N, C = [], [], []
    def drei(A, f):
        for D in (A, A[::-1]):
            n = np.cross(np.array(D[1], float) - D[0], np.array(D[2], float) - D[0]); n = n / np.linalg.norm(n)
            for q in D: P.append(np.array(q, float)); N.append(n); C.append(tuple(f) + (255,))
    R = [(.14, .04, .08), (.42, .2, .1), (.74, .08, .06)]; U = [(.16, -.02, -.12), (.34, -.03, -.2), (.5, .03, -.12), (.66, .01, -.16)]
    for A, f in (((R[0], R[1], U[1]), M3), ((R[0], U[1], U[0]), M3), ((R[1], U[2], U[1]), M2), ((R[1], R[2], U[3]), M3), ((R[1], U[3], U[2]), M2)): drei(A, f)
    bau('hl_fluegel', [(P, N, C), glatt(R[0], R[1], .035, .03, M1, 5), glatt(R[1], R[2], .03, .015, M1, 5)])
    # ---- Olli, der Grottenolm: blass rosa, Kiemenbüschel wie eine Federboa, Augen zu, breites Grinsen. Blick nach z, er liegt im Wasser
    O1, O2, O3 = (255, 214, 210), (255, 232, 226), (244, 104, 128)
    L = [ei((0, .3, .35), (.42, .32, .42), O1, 14), ei((0, .22, .56), (.36, .2, .3), O2, 12), ei((0, .16, -.35), (.3, .26, .62), O1, 13), ei((0, .12, -1.0), (.18, .22, .42), O1, 10), ei((0, .2, -1.35), (.05, .2, .42), (255, 190, 190), 9)]
    L += [glatt((v * .34, .4, .2), (v * (.34 + .42 * math.sin(w)), .4 + .5 * math.cos(w), .02), .075, .035, O3, 6) for v in (-1, 1) for w in (.35, .95, 1.5)] + [ei((v * (.34 + .44 * math.sin(w)), .4 + .52 * math.cos(w), .0), (.09, .09, .06), (255, 150, 164), 6) for v in (-1, 1) for w in (.35, .95, 1.5)]
    L += [q for v in (-1, 1) for q in (glatt((v * .26, .1, .1), (v * .5, .0, .3), .075, .05, O1, 7), kugel((v * .53, .0, .34), .07, O2, 1, 7), glatt((v * .22, .08, -.6), (v * .44, .0, -.5), .07, .05, O1, 7))]
    bau('hl_olli', L + augen(.2, .36, .72, .085, 'froh') + mund(.22, .85, .17) + [ei((v * .3, .25, .7), (.07, .045, .04), (255, 160, 170), 7) for v in (-1, 1)])
    # ---- Kulisse
    def zapfen(m, h, r, k): x, y, q = m; return [ast((x, y, q), (x + .05 * h * math.sin(k), y + h * .55, q), r, r * .56, F1, 8), ast((x + .05 * h * math.sin(k), y + h * .5, q), (x + .08 * h * math.sin(k), y + h, q), r * .58, r * .1, F2, 7), fels((x, y, q), (r * 1.35, r * .5, r * 1.3), F3, k)]
    bau('hl_zapfen', zapfen((0, 0, 0), 2.6, .5, 1) + zapfen((.75, 0, .2), 1.5, .34, 2) + zapfen((-.6, 0, .3), 1.05, .28, 3))
    bau('hl_zapfen2', zapfen((0, 0, 0), 1.15, .34, 4) + zapfen((.45, 0, .15), .6, .22, 5))
    bau('hl_fels', [fels((0, .3, 0), (1.05, .72, .9), F1, 7, 10), fels((.8, .12, .3), (.55, .4, .5), F2, 8), fels((-.7, .1, .35), (.5, .34, .46), F3, 9), fels((-.1, .86, -.05), (.62, .3, .5), F2, 10)])
    L = [fels((x, y, q), (a, b, c), f, 20 + k, 10) for k, (x, y, q, a, b, c, f) in enumerate(((0, 1.3, 0, 1.9, 2.3, 1.3, F1), (1.5, .8, .3, 1.2, 1.5, 1.1, F3), (-1.5, .9, .2, 1.3, 1.7, 1.0, F3), (.2, 3.2, -.3, 1.3, 1.3, 1.0, F2), (-.7, .4, .9, .9, .7, .6, F2)))]
    bau('hl_wand', L)
    for nr, f in enumerate((((120, 214, 255), (84, 178, 246), (170, 232, 255)), ((255, 160, 226), (236, 116, 204), (255, 200, 240)), ((196, 160, 255), (160, 120, 246), (222, 200, 255)))):
        bau('hl_druse%d' % (nr + 1), [fels((0, .02, 0), (.6, .2, .5), F3, 30 + nr)] + prisma((0, .05, 0), 1.1 - .1 * nr, .2, (.06, .02), f) + prisma((.26, .04, .05), .7, .14, (.34, .05), f) + prisma((-.25, .04, .06), .78 + .1 * nr, .15, (-.3, .08), f) + prisma((.05, .04, .26), .46, .11, (.08, .4), f))
    PI, PH, PD = (150, 240, 226), (206, 255, 244), (92, 190, 196)
    pilz = lambda x, q, h, r: [glatt((x, 0, q), (x + .04, h, q), r * .28, r * .22, (226, 232, 250), 7), ei((x + .04, h, q), (r, r * .62, r), PI, 11), ei((x + .04, h - r * .1, q), (r * .86, r * .14, r * .86), PH, 9)] + [ei((x + .04 + math.cos(w) * r * .55, h + r * .45, q + math.sin(w) * r * .55), (r * .16, r * .1, r * .16), PH, 6) for w in (.4, 2.2, 4.2)]
    bau('hl_pilz', pilz(0, 0, .72, .36) + pilz(.42, .16, .42, .24) + pilz(-.36, .2, .34, .2))
    bau('hl_geroell', [fels((x, .04, q), (r, r * .66, r * .9), f, 50 + k, 7) for k, (x, q, r, f) in enumerate(((0, 0, .3, F2), (.42, .12, .2, F1), (-.36, .18, .17, F4), (.1, .4, .14, F3), (-.1, -.34, .18, F1)))])
    # ---- Buddelschacht. Jedes Feld ist 1,5 m groß, der Nullpunkt liegt in seiner Mitte, vorn ist z
    def block(r, f, e=.34, n=12):  # Würfel mit runden Kanten
        P, N, C = kugel((0, 0, 0), 1, f, 1, n); h = lambda v, a: math.copysign(abs(v) ** a, v); return [np.array([h(v, e) for v in q / np.linalg.norm(q)]) * r for q in P], [np.array([h(v, 2 - e) for v in q / np.linalg.norm(q)]) / np.linalg.norm([h(v, 2 - e) for v in q / np.linalg.norm(q)]) for q in P], C
    hell = lambda f, k=.4: tuple(int(c + (255 - c) * k) for c in f)
    FA = ((236, 92, 104), (78, 158, 240), (98, 200, 112), (250, 196, 74))
    ZEI = ([ei((0, 0, .7), (.34, .34, .1), hell(FA[0]), 12)], [glatt((-.02, .34, .7), (.34, -.02, .7), .09, .09, hell(FA[1]), 6), glatt((.34, .02, .7), (0, -.34, .7), .09, .09, hell(FA[1]), 6), glatt((0, -.34, .7), (-.34, 0, .7), .09, .09, hell(FA[1]), 6), glatt((-.34, 0, .7), (0, .34, .7), .09, .09, hell(FA[1]), 6)],
           [glatt((0, .32, .7), (.34, -.26, .7), .1, .1, hell(FA[2]), 6), glatt((.34, -.26, .7), (-.34, -.26, .7), .1, .1, hell(FA[2]), 6), glatt((-.34, -.26, .7), (0, .32, .7), .1, .1, hell(FA[2]), 6)],
           [glatt((0, 0, .7), (math.sin(w) * .36, math.cos(w) * .36, .7), .13, .06, hell(FA[3], .55), 6) for w in (k * math.tau / 5 for k in range(5))])
    for k, f in enumerate(FA): bau('bu_%d' % (k + 1), [block((.735, .735, .7), f)] + ZEI[k])
    ST = (150, 146, 166)
    bau('bu_stein', [block((.735, .735, .7), ST, .42)] + [ei((x, y, .66), (r, r * .8, .1), (182, 178, 196), 8) for x, y, r in ((-.3, .3, .2), (.3, .12, .24), (-.12, -.32, .26))])
    bau('bu_riss', [glatt(a, b, .035, .02, (70, 62, 86), 5) for a, b in (((-.5, .5, .74), (-.12, .1, .78)), ((-.12, .1, .78), (.2, .22, .78)), ((.2, .22, .78), (.56, .5, .74)), ((-.12, .1, .78), (-.02, -.3, .78)), ((-.02, -.3, .78), (-.4, -.56, .74)), ((-.02, -.3, .78), (.4, -.5, .74)))])
    bau('bu_platte', [block((.75, .5, .74), (196, 146, 92), .2), kasten((0, .38, .06), (.76, .1, .74), (232, 186, 122))] + [kugel((x, -.12, .72), .1, (250, 218, 150), 1, 7) for x in (-.5, .5)] + [kasten((0, -.12, .73), (.3, .07, .04), (160, 112, 76))])
    ge = ((255, 246, 196), (255, 214, 110), (255, 255, 236), (250, 190, 84), (255, 232, 160), (246, 176, 70))
    L = []
    for k in range(8):
        a, b = k * math.tau / 8, (k + 1) * math.tau / 8; A, B = (math.cos(a), math.sin(a)), (math.cos(b), math.sin(b))
        for D, f in ((((A[0] * .4, A[1] * .4, 0), (B[0] * .4, B[1] * .4, 0), (B[0] * .22, B[1] * .22, .2)), ge[k % 6]), (((A[0] * .4, A[1] * .4, 0), (B[0] * .22, B[1] * .22, .2), (A[0] * .22, A[1] * .22, .2)), ge[(k + 2) % 6]), (((A[0] * .22, A[1] * .22, .2), (B[0] * .22, B[1] * .22, .2), (0, 0, .23)), (255, 252, 226))):
            D = [np.array(q) for q in D]; n = np.cross(D[1] - D[0], D[2] - D[0]); n = n / np.linalg.norm(n)
            if n[2] < 0: D = D[::-1]; n = -n
            L.append((D, [n] * 3, [tuple(f) + (255,)] * 3))
    bau('bu_gem', an(L, (0, 0, .74)) + [ei((0, 0, .7), (.5, .5, .08), (120, 74, 52), 14)])
    bau('bu_rand', [fels((0, 0, -.1), (.98, .98, .9), F1, 61, 9), fels((.35, .3, .4), (.5, .5, .5), F2, 62), fels((-.3, -.35, .42), (.5, .46, .46), F3, 63)])
    bau('bu_hinten', [kasten((0, 0, -1.0), (10.6, .76, .12), (66, 56, 98))] + [fels((x, y, -.86), (r, r * .7, .1), (80, 70, 114), 70 + k, 7) for k, (x, y, r) in enumerate((float(z.uniform(-10, 10)), float(z.uniform(-.5, .5)), float(z.uniform(.2, .42))) for _ in range(14))])


def pilzgarten():
    """9-2: Leuchtpilze, Riesenpilz, Tropfsteinschnecke, Frau Morchel, Glühkinder, Onkel Schirm und Pilzkulisse"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    def an(L, m, g=1., w=0.): c, s = math.cos(w), math.sin(w); return [([np.array((p[0] * c + p[2] * s, p[1], -p[0] * s + p[2] * c)) * g + np.array(m, float) for p in P], [np.array((n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c)) for n in N], C) for P, N, C in L]
    def dreh(prof, n=20, wer=None):  # Drehkörper aus (Radius, Höhe, Farbe) von unten nach oben; wer(k, i) -> Radiusfaktor
        P, N, C = [], [], []; q = lambda k, i: np.array((math.cos(k * math.tau / n) * prof[i][0] * (wer(k % n, i) if wer else 1), prof[i][1], math.sin(k * math.tau / n) * prof[i][0] * (wer(k % n, i) if wer else 1)))
        nn = []
        for i in range(len(prof)):
            a, b = prof[max(0, i - 1)], prof[min(len(prof) - 1, i + 1)]; d = (b[1] - a[1], -(b[0] - a[0])); l = math.hypot(*d) or 1; nn.append((d[0] / l, d[1] / l))
        for k in range(n):
            for i in range(len(prof) - 1):
                e = [(k, i), (k, i + 1), (k + 1, i + 1), (k + 1, i)]
                for t in ((0, 1, 2), (0, 2, 3)):
                    for j in t: kk, ii = e[j]; w = kk * math.tau / n; P.append(q(kk, ii)); N.append(np.array((math.cos(w) * nn[ii][0], nn[ii][1], math.sin(w) * nn[ii][0]))); C.append(tuple(prof[ii][2]) + (255,))
        return P, N, C
    WE, CR, CR2, DU = (255, 250, 238), (250, 238, 214), (226, 204, 176), (52, 40, 66)
    hell = lambda f, k=.4: tuple(int(c + (255 - c) * k) for c in f)
    tief = lambda f, k=.78: tuple(int(c * k) for c in f)
    def hut(r, h, f, rand=None, n=22): g = hell(f, .35); return dreh([(r * .30, 0, CR2), (r * .8, -.02 * r, CR), (r * .97, .02 * r, rand or hell(f, .6)), (r, .1 * r, f), (r * .93, h * .5, f), (r * .74, h * .78, f), (r * .42, h * .96, g), (.001, h, g)], n)
    def punkte(r, h, orte, f=WE):  # helle Tupfen, flach auf dem Hut
        L = []
        for w, u, g in orte:
            y = h * math.sqrt(max(0, 1 - u * u)) * .97 + .04 * r; L.append(ei((math.cos(w) * r * u, y, math.sin(w) * r * u), (g * r, g * r * .42, g * r), f, 8))
        return L
    TUP = [(.3, .55, .15), (1.6, .62, .12), (2.7, .5, .16), (3.9, .66, .12), (5.1, .52, .15), (0, 0, .15), (2.1, .84, .08), (4.5, .85, .08), (.95, .82, .09), (5.8, .84, .08)]
    # ---- Leuchtpilz zum Hüpfen: Radius 1, der Hut federt im Spiel eigens. Stiel reicht bis unter das Wasser
    bau('pg_stiel', [dreh([(.5, -.9, CR2), (.36, -.4, CR2), (.32, .1, CR), (.42, .34, WE)], 12), ei((0, .1, 0), (.46, .09, .46), hell(CR2, .3), 12)])
    for k, f in enumerate(((66, 206, 214), (244, 112, 176), (250, 176, 70), (150, 122, 246))): bau('pg_hut%d' % (k + 1), [hut(1, .5, f)] + punkte(1, .5, TUP))
    # ---- Der Riesenpilz: flach und breit wie ein Trampolin, mit Zielscheibe und zwei Fußstapfen-Kreisen
    R1, R2 = (232, 82, 92), (255, 236, 214)
    bau('pg_riesenhut', [hut(3, .72, R1, R2, 34), ei((0, .66, 0), (1.0, .14, 1.0), R2, 20), ei((0, .76, 0), (.62, .1, .62), hell(R1, .25), 16)] + punkte(3, .7, [(w, .68, .11) for w in (k * math.tau / 8 for k in range(8))] + [(w + .39, .88, .06) for w in (k * math.tau / 8 for k in range(8))], R2))
    bau('pg_riesenstiel', [dreh([(1.5, -.1, CR2), (1.05, .3, CR), (.95, .9, WE), (1.3, 1.3, WE)], 18), dreh([(1.2, .62, CR2), (1.62, .5, CR), (1.7, .58, WE), (1.0, .8, CR)], 18)])
    bau('pg_steg', [hut(1, .3, (142, 124, 236), None, 16)] + punkte(1, .3, TUP[:6]))   # Stufen über die Schlucht
    # ---- Tropfsteinschnecke: das Haus ist ein gedrehter Tropfstein, Spitze nach unten. Nullpunkt: Öffnung des Hauses
    H1, H2, H3 = (126, 112, 168), (166, 150, 206), (98, 86, 136); S1, S2 = (255, 196, 128), (255, 222, 172)
    L = []
    for i in range(6):  # Windungen werden nach unten kleiner
        r = .62 * (1 - i / 6.6); L.append(ei((.05 * math.sin(i * 2.1), -.06 - i * .25, .05 * math.cos(i * 2.1)), (r, .2, r), (H1, H2)[i % 2], 14)); L.append(ei((.05 * math.sin(i * 2.1), .02 - i * .25, .05 * math.cos(i * 2.1)), (r * .95, .06, r * .95), H3, 12))
    bau('pg_sn_haus', L + [ast((0, -1.4, 0), (0, -1.78, 0), .16, .02, H2, 8)] + [ei((math.cos(w) * .5, -.12, math.sin(w) * .5), (.1, .08, .1), (190, 236, 226), 6) for w in (.6, 2.4, 4.6)])
    bau('pg_sn_leib', [ei((0, .16, 0), (.48, .26, .5), S1, 14), ei((0, .42, .12), (.34, .34, .34), S1, 13), ei((0, .36, .3), (.24, .22, .2), S2, 10)] + [q for v in (-1, 1) for q in (glatt((v * .13, .66, .14), (v * .24, .98, .2), .07, .05, S1, 7), ei((v * .3, .42, .38), (.07, .05, .04), (255, 150, 140), 7))])
    aug = lambda art: [q for q in an(augen(.25, 0, .0, .13, art), (0, 1.04, .2))]
    bau('pg_sn_wach', aug('') + mund(.36, .5, .09)); bau('pg_sn_wirr', aug('schwindlig') + mund(.34, .48, .12, 'offen'))
    # ---- Frau Morchel: Wabenhut wie eine Morchel, Schürze, Gießkanne, rote Backen
    W1, W2 = (196, 148, 92), (132, 90, 58)
    kopf = dreh([(.27, 1.1, W1), (.42, 1.2, W1), (.47, 1.42, W1), (.4, 1.7, W1), (.23, 1.96, W1), (.001, 2.06, W1)], 16)
    waben = [ei((math.cos(w) * r, y, math.sin(w) * r), (.1, .115, .1), W2, 7) for y, r, n, v in ((1.28, .42, 9, 0), (1.48, .425, 9, .35), (1.68, .375, 7, .1), (1.87, .26, 5, .5)) for w in (v + k * math.tau / n for k in range(n))]
    L = [dreh([(.42, 0, (120, 158, 98)), (.44, .1, (120, 158, 98)), (.3, .62, (148, 186, 118)), (.2, .78, (148, 186, 118))], 14), ei((0, .92, .02), (.31, .28, .3), CR, 14), kopf] + waben
    L += [ei((0, .36, .2), (.27, .3, .2), WE, 12), ei((0, .24, .37), (.12, .07, .04), (240, 214, 190), 8)] + [ei((v * .19, .82, .25), (.06, .04, .03), (255, 150, 140), 7) for v in (-1, 1)] + [ei((v * .16, .03, .16), (.13, .08, .18), (126, 84, 66), 8) for v in (-1, 1)]
    L += [q for v in (-1, 1) for q in (glatt((v * .24, .62, .04), (v * .42, .42, .2), .08, .06, (148, 186, 118), 7), kugel((v * .44, .4, .23), .075, CR, 1, 8))]
    K = (108, 170, 214); L += [scheibe(.2, .2, .13, .12, K, tief(K), 12, 1, (.52, 0, .34)), glatt((.62, .26, .4), (.8, .44, .5), .03, .025, K, 6), ei((.82, .46, .51), (.055, .05, .055), hell(K), 7), glatt((.43, .42, .3), (.6, .42, .37), .02, .02, tief(K), 5)]
    bau('pg_morchel', L + augen(.11, .96, .29, .062) + mund(.84, .315, .07) + [ei((0, .89, .34), (.045, .04, .04), (244, 196, 160), 7)])
    # ---- Glühkind: kleiner runder Leuchtpilz mit Gesicht. Dickerchen ist dasselbe in breit, schlafend mit Bogenaugen
    G1, G2, GB = (255, 226, 120), (255, 246, 200), (255, 158, 84)
    def kind(auge, mu, f, b=1.): r = .37 * b; return [ei((0, .34, 0), (.3 * b, .35, .29 * b), G2, 13), dreh([(.18, .56, G2), (r * .95, .54, hell(f, .6)), (r, .6, f), (r * .8, .8, f), (r * .42, .92, hell(f)), (.001, .95, hell(f))], 16)] + [ei((math.cos(w) * r * .72, .8, math.sin(w) * r * .72), (.08, .05, .08), WE, 6) for w in (.9, 2.5, 4.1, 5.6)] + [ei((0, .93, 0), (.08, .04, .08), WE, 6)] + [q for v in (-1, 1) for q in (ei((v * .27 * b, .22, .08), (.09, .08, .08), G1, 7), ei((v * .13 * b, .02, .05), (.1, .07, .13), GB, 7), ei((v * .2 * b, .26, .24 * (1 + (b - 1) * .4)), (.05, .035, .03), (255, 160, 130), 6))] + augen(.12 * b, .4, .25 * (1 + (b - 1) * .95), .07 * b, auge) + mu
    bau('pg_kind', kind('', mund(.23, .29, .08), GB)); bau('pg_kindfliegt', kind('froh', mund(.22, .28, .15, 'offen'), GB))
    bau('pg_dick', kind('', mund(.22, .39, .1), (240, 104, 130), 1.45)); bau('pg_kindschlaf', kind('froh', mund(.22, .28, .05, 'offen'), GB))
    # ---- Fanghut: ein umgedrehter Pilzhut, oben offen wie eine Schüssel. Nullpunkt: Boden der Schüssel
    F1 = (90, 196, 232)
    bau('pg_traghut', [dreh([(.001, 0, F1), (.5, .04, F1), (.92, .22, F1), (1.12, .5, hell(F1, .3))], 20), dreh([(1.12, .5, hell(F1, .5)), (1.02, .5, CR), (.8, .3, CR), (.4, .17, CR2), (.001, .14, CR2)], 20)] + [ei((math.cos(w) * .86, .2, math.sin(w) * .86), (.13, .1, .13), WE, 7) for w in (k * math.tau / 7 for k in range(7))])
    bau('pg_hutplatt', [dreh([(.001, 0, F1), (.8, .02, F1), (1.24, .08, hell(F1, .3)), (1.2, .12, CR), (.6, .13, CR2), (.001, .12, CR2)], 20)])
    M1, M2 = (92, 168, 108), (132, 204, 128)
    z = np.random.default_rng(92)
    bau('pg_moos', [ei((x, .05, q), (r, r * .62, r * .9), (M1, M2)[k % 2], 9) for k, (x, q, r) in enumerate((float(z.uniform(-.8, .8)), float(z.uniform(-.5, .5)), float(z.uniform(.3, .5))) for _ in range(9))])
    # ---- Onkel Schirm: der große Lampenpilz mit Schlafmütze und Bettchen im Hut. Gesicht am Stiel, Blick nach z
    O1 = (246, 150, 74)
    bau('pg_schirm', [dreh([(1.5, -.1, CR2), (1.24, .5, CR), (1.05, 1.6, WE), (1.1, 2.5, WE), (1.3, 3.1, CR)], 20), an([hut(3.3, 1.9, O1, None, 30)] + punkte(3.3, 1.9, TUP), (0, 3.1, 0))[0]] + an(punkte(3.3, 1.9, TUP), (0, 3.1, 0)) + [ei((0, 1.62, 1.08), (.28, .24, .24), (244, 206, 172), 10), ei((0, 1.24, 1.02), (.62, .2, .2), WE, 10)] + [ei((v * .42, 1.27, 1.0), (.34, .15, .16), WE, 9) for v in (-1, 1)] + [ei((v * .72, 1.58, .84), (.17, .12, .08), (255, 176, 150), 8) for v in (-1, 1)])
    bau('pg_sch_zu', augen(.4, 1.98, 1.0, .2, 'froh') + mund(1.02, 1.12, .12, 'offen')); bau('pg_sch_auf', augen(.4, 1.98, .98, .2) + mund(1.02, 1.12, .24))
    HO, HO2 = (176, 122, 78), (142, 94, 62)
    bau('pg_bett', [kasten((0, .16, 0), (1.05, .16, .6), HO), kasten((-1.05, .42, 0), (.09, .42, .64), HO2), kasten((1.05, .3, 0), (.09, .3, .64), HO2), ei((0, .36, 0), (.98, .18, .56), (250, 246, 255), 14), ei((.3, .46, 0), (.72, .18, .6), (138, 170, 246), 14), ei((-.72, .52, 0), (.24, .13, .4), WE, 10)])
    # ---- Kinderhaus der Glühkinder: Pilzhaus, hinter dem rechten Rand geht oben das Fenster auf
    bau('pg_kinderhaus', [dreh([(1.9, -.2, CR2), (1.6, .8, CR), (1.45, 5, WE), (1.6, 6.6, WE), (1.9, 7.2, CR)], 22)] + an([hut(3.1, 2.4, (222, 92, 138), None, 30)] + punkte(3.1, 2.4, TUP), (0, 9.2, 0)) + [dreh([(1.6, 7.0, WE), (1.55, 9.3, WE)], 22), kasten((1.62, 8.6, .1), (.1, .95, .95), HO), kasten((1.7, 8.6, .1), (.07, .76, .76), (255, 222, 130)), kasten((2.0, 7.66, .1), (.42, .1, 1.0), HO2), ei((.2, 1.0, 1.52), (.62, 1.0, .14), HO, 12), kugel((.52, 1.0, 1.66), .07, (255, 214, 110), 1, 7)] + [kasten((-.2, y, 1.5), (.42, .5, .08), (255, 222, 130)) for y in (3.6, 5.4)] + [kasten((-.2, y, 1.52), (.5, .06, .08), HO2) for y in (3.1, 4.1, 4.9, 5.9)])
    # ---- Kulisse
    def baum(f, r, h, hh): fein = r > .7; return [dreh([(r * .36, 0, CR2), (r * .24, h * .4, CR), (r * .22, h, WE)], 12 if fein else 7)] + ([ei((0, h * .72, 0), (r * .36, r * .07, r * .36), CR, 10)] if fein else []) + an([hut(r, hh, f, None, 20 if fein else 11)] + punkte(r, hh, TUP[:7 if fein else 4]), (0, h, 0))
    bau('pg_gross1', baum((236, 96, 110), 1.55, 2.5, 1.0) + an(baum((250, 176, 90), .6, .8, .45), (1.1, 0, .5)))
    bau('pg_gross2', baum((92, 188, 206), 1.3, 1.7, 1.1) + an(baum((176, 140, 244), .55, .6, .4), (-1.0, 0, .45)))
    bau('pg_klein1', baum((250, 176, 90), .42, .42, .3) + an(baum((236, 96, 110), .28, .26, .2), (.5, 0, .16)) + an(baum((250, 176, 90), .2, .18, .16), (-.36, 0, .22)))
    bau('pg_klein2', baum((92, 196, 210), .36, .55, .34) + an(baum((244, 130, 186), .26, .3, .2), (-.42, 0, .1)))
    bau('pg_beet', [ei((0, .02, 0), (1.35, .16, .55), (110, 76, 70), 14)] + [q for x in (-.95, -.48, 0, .48, .95) for q in an(baum(((236, 96, 110), (92, 188, 206), (250, 176, 90))[int(abs(x) * 2.1) % 3], .19, .2, .14), (x, .1, .04 * math.sin(x * 9)))] + [kasten((v * 1.5, .22, 0), (.05, .24, .05), HO) for v in (-1, 1)])
    bau('pg_topf', [dreh([(.001, .22, (84, 82, 104)), (.42, .26, (84, 82, 104)), (.62, .55, (100, 98, 122)), (.56, .92, (100, 98, 122)), (.66, 1.0, (128, 126, 150)), (.56, 1.0, (128, 126, 150)), (.54, .9, (236, 176, 96)), (.001, .9, (246, 196, 116))], 18)] + [ei((x, .92, q), (.1, .06, .1), f, 7) for x, q, f in ((.2, .1, (236, 96, 110)), (-.22, .16, WE), (0, -.24, (92, 188, 206)))] + [glatt((math.cos(w) * .42, 0, math.sin(w) * .42), (math.cos(w) * .36, .34, math.sin(w) * .36), .06, .06, HO2, 6) for w in (.5, 2.6, 4.7)] + [glatt((.1, .9, 0), (.52, 1.5, -.1), .035, .035, HO, 6)] + [ei((math.cos(w) * .2, .1, math.sin(w) * .2), (.13, .13, .13), (255, 160, 70), 7) for w in (0, 2.1, 4.2)])
    bau('pg_laterne', [glatt((0, 0, 0), (.05, 1.7, 0), .07, .05, HO2, 7), glatt((.05, 1.7, 0), (.42, 1.86, 0), .045, .035, HO2, 6), glatt((.42, 1.86, 0), (.42, 1.62, 0), .015, .015, DU, 5), ei((.42, 1.42, 0), (.16, .18, .16), (255, 232, 140), 10), ei((.42, 1.6, 0), (.21, .08, .21), (236, 96, 110), 10)])


# Bausteine für die Höhle: verschieben, Drehkörper, kantiger Brocken, Kristall
def an(L, m, g=1., w=0.): c, s = math.cos(w), math.sin(w); return [([np.array((p[0] * c + p[2] * s, p[1], -p[0] * s + p[2] * c)) * g + np.array(m, float) for p in P], [np.array((n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c)) for n in N], C) for P, N, C in L]
def dreh(prof, n=20, wer=None):  # Drehkörper aus (Radius, Höhe, Farbe) von unten nach oben; wer(k, i) -> Radiusfaktor
    P, N, C = [], [], []; q = lambda k, i: np.array((math.cos(k * math.tau / n) * prof[i][0] * (wer(k % n, i) if wer else 1), prof[i][1], math.sin(k * math.tau / n) * prof[i][0] * (wer(k % n, i) if wer else 1)))
    nn = []
    for i in range(len(prof)):
        a, b = prof[max(0, i - 1)], prof[min(len(prof) - 1, i + 1)]; d = (b[1] - a[1], -(b[0] - a[0])); l = math.hypot(*d) or 1; nn.append((d[0] / l, d[1] / l))
    for k in range(n):
        for i in range(len(prof) - 1):
            e = [(k, i), (k, i + 1), (k + 1, i + 1), (k + 1, i)]
            for t in ((0, 1, 2), (0, 2, 3)):
                for j in t: kk, ii = e[j]; w = kk * math.tau / n; P.append(q(kk, ii)); N.append(np.array((math.cos(w) * nn[ii][0], nn[ii][1], math.sin(w) * nn[ii][0]))); C.append(tuple(prof[ii][2]) + (255,))
    return P, N, C
hell = lambda f, k=.4: tuple(int(c + (255 - c) * k) for c in f)
tief = lambda f, k=.78: tuple(int(c * k) for c in f)
def kante(m, g, f, k, n=7):  # kantiger Brocken: Flächen statt Rundung
    z = np.random.default_rng(k); P, _, _ = kugel((0, 0, 0), 1, f, 1, n); q = {}; P = [np.array(p) * q.setdefault(tuple(np.round(p, 3)), z.uniform(.82, 1.12)) * g + m for p in P]; N, C = [], []
    for i in range(0, len(P), 3):
        nn = np.cross(P[i + 1] - P[i], P[i + 2] - P[i]); l = np.linalg.norm(nn); nn = nn / l if l > 1e-9 else np.array((0, 1., 0)); mitte = (P[i] + P[i + 1] + P[i + 2]) / 3 - m; nn = nn if nn @ mitte > 0 else -nn
        h = .84 + .22 * max(0, nn[1]) + .06 * (z.random() - .5); N += [nn] * 3; C += [tuple(int(min(255, c * h)) for c in f) + (255,)] * 3
    return P, N, C
def kristall(m, d, h, g, f): m, d = np.array(m, float), np.array(d, float); return [ast(m, m + d * h, g, g * .7, f, 6), kugel(m + d * h, g * .72, hell(f, .5), 1.4, 6)]


def grube():
    """9-3: Loren, Weichen, Glocken, Karrenmaulwurf, Bohrmeister Brummel, Bohrmaschine Berta und die Stollenkulisse"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    glatt = lambda *q: tuple(x[:36] for x in ast(*q))
    WE, DU, GO, GO2 = (255, 250, 238), (52, 40, 66), (252, 198, 84), (214, 150, 58)
    H1, H2, H3 = (186, 128, 82), (150, 98, 64), (112, 74, 58)
    E1, E2, E3 = (176, 182, 206), (126, 132, 162), (82, 84, 114)
    F1, F2, F3, F4 = (132, 118, 172), (108, 96, 148), (164, 150, 202), (86, 76, 122)
    K1, K2, K3 = (96, 226, 236), (255, 142, 200), (255, 214, 110)
    def kipp(L, w): c, s = math.cos(w), math.sin(w); r = lambda p: np.array((p[0], p[1] * c - p[2] * s, p[1] * s + p[2] * c)); return [([r(p) for p in P], [r(n) for n in N], C) for P, N, C in L]  # um x
    vorn = lambda L: kipp(L, math.pi / 2)  # was nach oben zeigt, zeigt nach z
    def rad(m, r, b, f, nabe, n=16):  # Rad quer zu z, die Achse liegt in x
        return [scheibe(-b, 2 * b, r, r, f, tief(f), n, 0, m), scheibe(-b - .015, 2 * b + .03, r * .62, r * .62, nabe, hell(nabe, .25), n, 0, m), scheibe(-b - .04, 2 * b + .08, r * .2, r * .2, GO, GO, 8, 0, m)]
    # ---- Fuhre für die Lore: Steine und Funkelkristalle, liegt oben auf lr_lore
    L = [kante(np.array((x, y, z)), np.array((g, g * .85, g)), f, 60 + k, 7) for k, (x, y, z, g, f) in enumerate(((-.36, 1.02, .1, .3, F1), (.3, 1.0, -.12, .32, F2), (0, 1.14, .05, .33, F3), (.42, 1.0, .22, .2, F1), (-.1, 1.02, -.26, .24, F2), (-.5, .98, -.2, .18, F3)))]
    bau('gb_fuhre', L + kristall((.1, 1.2, .16), (.2, .95, .2), .42, .1, K1) + kristall((-.2, 1.14, -.05), (-.4, .9, .1), .36, .085, K2) + kristall((.34, 1.1, -.05), (.5, .85, -.1), .28, .075, K3))
    # ---- Stolleneingang: Balkentor mit dunklem Loch, die Gleise kommen heraus. Öffnung nach z
    L = [kasten((v * 1.35, 1.25, 0), (.19, 1.25, .2), H2, .04 * v) for v in (-1, 1)] + [kasten((0, 2.62, 0), (1.75, .2, .24), H1), kasten((0, 1.2, -.32), (1.2, 1.3, .04), (34, 26, 52))]
    L += [ast((v * 1.28, 1.7, .05), (v * .72, 2.45, .05), .1, .09, H3, 6) for v in (-1, 1)] + [kante(np.array((x, y, z)), np.array((g, g * .9, g * .8)), f, 80 + k, 8) for k, (x, y, z, g, f) in enumerate(((-1.95, .55, -.25, .7, F2), (1.95, .5, -.2, .72, F1), (-1.85, 1.6, -.4, .6, F1), (1.9, 1.55, -.4, .62, F2), (-1.05, 2.95, -.45, .7, F3), (.1, 3.15, -.5, .75, F1), (1.1, 2.95, -.45, .7, F2)))]
    L += [scheibe(2.1, .28, .13, .11, (255, 232, 150), GO, 10, 1, (0, 0, .28)), scheibe(2.38, .07, .17, .1, E3, E3, 10, 1, (0, 0, .28))]
    bau('gb_tor', L)
    # ---- Hebel: Sockel und Griff einzeln, der Griff kippt um seinen Nullpunkt
    bau('gb_hebelfuss', [scheibe(0, .12, .5, .46, E3, E2, 16), kasten((0, .24, 0), (.32, .16, .2), E2), kasten((0, .36, 0), (.36, .05, .24), E3)] + [kugel((v * .36, .13, w * .26), .05, GO, .6, 6) for v in (-1, 1) for w in (-1, 1)])
    bau('gb_hebelgriff', [ast((0, 0, 0), (0, 1.02, 0), .065, .05, E1, 8), kugel((0, 1.12, 0), .17, (242, 84, 84), 1, 12), ei((-.05, 1.19, .1), (.05, .04, .03), WE, 6)])
    bau('gb_pfeil', [kasten((-.22, 0, 0), (.42, .04, .13), GO), kasten((.3, 0, 0), (.21, .04, .21), GO, math.pi / 4)])  # liegt auf der Weiche und zeigt entlang x
    # ---- Heuhaufen am Ende der Nebengleise und der Felsen im Weg
    z = np.random.default_rng(93)
    HE = ((248, 214, 118), (232, 190, 92), (255, 230, 150))
    L = [ei((0, .3, 0), (.95, .55, .95), HE[1], 14), ei((.1, .72, 0), (.6, .4, .62), HE[0], 12)]
    for k in range(34): w, r = float(z.uniform(0, math.tau)), float(z.uniform(.35, .95)); y = .82 * math.sqrt(max(.02, 1 - r * r)) + .08; a = np.array((math.cos(w) * r, y, math.sin(w) * r)); L.append(ast(a, a + (float(z.uniform(-.3, .3)), float(z.uniform(.02, .22)), float(z.uniform(-.3, .3))), .025, .018, HE[k % 3], 4))
    bau('gb_heu', L)
    L = [kante(np.array((x, y, q)), np.array(g), f, 110 + k, 9) for k, (x, y, q, g, f) in enumerate(((0, 1.2, 0, (1.35, 1.5, 1.5), F1), (.1, .7, 1.7, (1.0, .95, .9), F2), (-.05, .7, -1.7, (1.0, 1.0, .9), F2), (.1, 2.3, .3, (.85, .7, .85), F3), (-.6, .45, .9, (.6, .55, .6), F4), (-.6, .4, -.9, (.6, .5, .55), F4)))]
    L += kristall((-.9, 1.5, .5), (-.6, .7, .3), .5, .13, K1) + kristall((-1.0, .9, -.6), (-.8, .5, -.2), .4, .1, K2) + [ast(a, b, .05, .035, (58, 46, 88), 5) for a, b in (((-1.22, 1.9, .1), (-1.32, 1.4, -.12)), ((-1.32, 1.4, -.12), (-1.36, 1.05, .12)), ((-1.36, 1.05, .12), (-1.3, .6, 0)))]
    bau('gb_fels', L)
    bau('gb_truemmer', [kante(np.array((0, 0, 0)), np.array((.5, .42, .46)), F1, 131, 7), kante(np.array((.25, .2, .1)), np.array((.3, .26, .3)), F3, 132, 6)])
    L = [kante(np.array((0, 0, 0)), np.array((.72, .66, .7)), F2, 141, 9), kante(np.array((.25, .3, .2)), np.array((.42, .36, .4)), F3, 142, 7), kante(np.array((-.3, -.2, .25)), np.array((.4, .36, .36)), F1, 143, 7)]
    bau('gb_brocken', L + kristall((.1, .5, .3), (.2, .8, .5), .26, .08, K1))
    # ---- Glocke im Balkenrahmen an der Felswand. Die Glocke hängt am Nullpunkt und schwingt
    L = [kasten((v * .82, 1.1, 0), (.11, 1.1, .13), H2) for v in (-1, 1)] + [kasten((0, 2.26, 0), (1.08, .13, .17), H1), kasten((0, .08, 0), (1.05, .08, .36), H3)] + [ast((v * .8, 1.7, 0), (v * .42, 2.18, 0), .06, .05, H3, 6) for v in (-1, 1)] + [kugel((v * .82, 2.26, .17), .06, GO, 1, 7) for v in (-1, 1)]
    bau('gb_rahmen', L)
    def glocke(f): return [dreh([(.001, -.12, f), (.2, -.16, f), (.31, -.34, hell(f, .25)), (.36, -.68, f), (.44, -.94, hell(f, .25)), (.56, -1.08, f), (.5, -1.09, tief(f, .6)), (.3, -.7, tief(f, .5)), (.001, -.5, tief(f, .5))][::-1], 20), ast((0, 0, 0), (0, -.14, 0), .07, .07, E3, 6), kugel((0, -1.08, 0), .13, E3, 1, 8)]
    bau('gb_glocke', glocke(GO) + [ei((-.24, -.5, .2), (.05, .13, .04), WE, 7)])
    bau('gb_glockeplatt', [([np.array((p[0] * (1.12 if p[0] > 0 else .72), p[1] * .8, p[2] * .75 + .12 * math.sin(p[1] * 7))) for p in t[0]], t[1], t[2]) for t in glocke((168, 142, 120))] + [ast((-.2, -.3, .28), (-.05, -.5, .33), .025, .02, DU, 4), ast((-.05, -.5, .33), (-.2, -.7, .34), .02, .02, DU, 4)])
    # ---- Maulwurf: rund, samtig, rosa Nase und Schaufelhände, Helm mit Lampe. Augen einzeln
    M1, M2, RO, HA = (112, 92, 138), (138, 116, 164), (255, 158, 176), (255, 194, 196)
    def wurf(helm, gross=1., bart=False):
        L = [ei((0, .52, 0), (.46, .5, .42), M1, 14), ei((0, .42, .16), (.3, .32, .3), hell(M2, .25), 12), ei((0, .86, .06), (.38, .33, .36), M1, 13), ei((0, .8, .36), (.18, .13, .2), hell(M2, .3), 10), ei((0, .84, .55), (.085, .075, .07), RO, 9)]
        L += [ei((v * .18, .05, .14), (.15, .08, .22), RO, 9) for v in (-1, 1)] + [kasten((0, .7, .5), (.05, .055, .02), WE)]
        L += [dreh([(.39, .98, helm), (.4, 1.04, hell(helm)), (.34, 1.2, helm), (.2, 1.3, helm), (.001, 1.33, hell(helm))], 16), ei((0, 1.0, .3), (.26, .03, .2), hell(helm, .2), 12)]
        L += [ei((0, 1.17, .33), (.115, .115, .08), E3, 10), ei((0, 1.17, .385), (.085, .085, .05), (255, 246, 190), 10)]
        if bart: L += [ei((v * .13, .71, .43), (.17, .07, .08), WE, 9) for v in (-1, 1)] + [ei((v * .27, .68, .37), (.09, .06, .06), WE, 7) for v in (-1, 1)]
        return L
    def hand(m, v, d=(0, 0, 1)): m, d = np.array(m, float), np.array(d, float); return [ei(m, (.12, .08, .13), HA, 9)] + [ast(m + d * .08 + (q * .06, 0, 0), m + d * .19 + (q * .075, 0, 0), .03, .018, WE, 5) for q in (-1, 0, 1)]
    arme = lambda f=M1: [q for v in (-1, 1) for q in [ast((v * .38, .66, .08), (v * .4, .56, .48), .11, .09, f, 7)] + hand((v * .4, .55, .56), v)]
    bau('gb_mw_leib', wurf(GO) + arme())
    bau('gb_mw_zu', [ast((v * .16 - .05, .96, .385), (v * .16 + .05, .96, .385), .022, .022, DU, 5) for v in (-1, 1)])  # sieht nichts: zwei Striche
    bau('gb_mw_wirr', augen(.15, .97, .33, .1, 'schwindlig'))
    # ---- Schubkarre voll Steine: steht vor ihm, Nullpunkt unter dem Maulwurf, damit sie um ihn kippt
    KA = (92, 176, 206)
    def karre(voll):
        L = [kasten((0, .56, 1.12), (.46, .05, .42), tief(KA)), kasten((-.5, .74, 1.12), (.045, .22, .46), KA), kasten((.5, .74, 1.12), (.045, .22, .46), KA), kasten((0, .76, 1.58), (.52, .25, .045), KA), kasten((0, .7, .68), (.5, .16, .045), KA)]
        L += [ast((v * .4, .56, .5), (v * .34, .4, 1.6), .045, .045, H2, 6) for v in (-1, 1)] + [ast((v * .4, .5, .8), (v * .42, .06, .74), .04, .04, H3, 5) for v in (-1, 1)] + rad((0, .24, 1.66), .25, .08, E3, E1, 14)
        if voll: L += [kante(np.array((x, y, q)), np.array((g, g * .85, g)), f, 150 + k, 7) for k, (x, y, q, g, f) in enumerate(((-.2, .92, 1.0, .29, F1), (.22, .94, 1.12, .3, F3), (0, .98, 1.36, .3, F2), (.02, 1.2, 1.15, .25, F1), (-.3, .9, 1.36, .2, F3)))] + kristall((.1, 1.3, 1.2), (.3, .9, .2), .24, .07, K3)
        return L
    bau('gb_karre', karre(True)); bau('gb_karreleer', karre(False))
    # ---- Bohrmeister Brummel: ein großer Maulwurf mit weißem Bart und Latzhose, die Brille sitzt auf der Stirn
    LA = (92, 132, 206)
    def brummel(brille):
        L = wurf((242, 122, 74), 1, True) + arme() + [ei((0, .4, .06), (.475, .38, .44), LA, 14), kasten((0, .62, .43), (.2, .15, .03), LA)] + [ast((v * .17, .74, .42), (v * .24, .94, .05), .035, .035, LA, 5) for v in (-1, 1)] + [kugel((v * .15, .72, .47), .035, GO, 1, 6) for v in (-1, 1)]
        y, q = (1.06, .42) if brille == 'stirn' else (.95, .4)
        return L + [t for v in (-1, 1) for t in (ei((v * .15, y, q), (.13, .13, .04), GO2, 12), ei((v * .15, y, q + .025), (.1, .1, .03), (206, 244, 255), 10))] + [ast((-.04, y, q + .02), (.04, y, q + .02), .022, .022, GO2, 5)]
    bau('gb_brummel', brummel('stirn') + [ast((v * .16 - .05, .9, .4), (v * .16 + .05, .9, .4), .022, .022, DU, 5) for v in (-1, 1)])
    bau('gb_brummelbrille', brummel('nase') + [ei((v * .15, .95, .435), (.045, .055, .03), DU, 8) for v in (-1, 1)])
    # ---- Bohrmaschine Berta. Blick nach z, Raupen links und rechts, Nullpunkt am Boden. Der Kessel sitzt hinten
    B1, B2, BM = (236, 96, 84), (196, 70, 74), (255, 206, 104)
    L = [kasten((0, .82, .1), (.92, .3, 1.35), B2), kasten((0, 1.12, .75), (.8, .2, .72), B1)] + vorn([dreh([(.001, -1.7, B2), (.98, -1.62, B2), (1.08, -1.4, B1), (1.08, .1, B1), (1.0, .32, B1), (.001, .36, B1)], 24)])
    L = L[:2] + an(L[2:], (0, 1.42, 0))
    L += [q for y in (-1.45, -.75, -.05) for q in an(vorn([dreh([(1.1, y - .06, BM), (1.13, y, hell(BM)), (1.1, y + .06, BM)], 24)]), (0, 1.42, 0))]
    for v in (-1, 1):  # Raupen
        L += [ei((v * 1.12, .46, q), (.27, .46, .46), E3, 12) for q in (-1.05, 1.05)] + [kasten((v * 1.12, .46, 0), (.27, .45, 1.05), E3)] + [kasten((v * 1.12, y, q), (.31, .05, .1), E2) for y in (.93, -.0) for q in (-1.0, -.6, -.2, .2, .6, 1.0)] + [t for q in (-1.0, -.33, .33, 1.0) for t in (scheibe(-.05, .1, .27, .27, BM, hell(BM), 12, 0, (v * 1.38, .46, q)), scheibe(-.07, .14, .1, .1, E2, E1, 8, 0, (v * 1.38, .46, q)))]
    L += [scheibe(2.4, .75, .2, .17, E3, E3, 12, 1, (.62, 0, -1.25)), scheibe(3.08, .16, .3, .3, BM, DU, 14, 1, (.62, 0, -1.25))]  # Schornstein
    L += [scheibe(2.38, .5, .56, .6, BM, tief(BM, .5), 18, 1, (-.1, 0, -.55)), scheibe(2.84, .08, .66, .66, hell(BM), tief(BM, .45), 18, 1, (-.1, 0, -.55))]  # Fahrerkorb
    L += [ei((v * .82, 1.5, .5), (.1, .14, .3), BM, 9) for v in (-1, 1)]
    bau('gb_bt_leib', L)
    KE = [vorn([dreh([(.001, 0, tief(BM, .7)), (.78, 0, BM), (.82, .1, BM), (.7, .16, hell(BM, .3)), (.001, .2, hell(BM, .3))], 20)])[0]]
    KE = [([np.array((p[0], p[1], -p[2])) for p in P], [np.array((n[0], n[1], -n[2])) for n in N], C) for P, N, C in KE]
    KE = [([p for t in range(0, len(P), 3) for p in (P[t], P[t + 2], P[t + 1])], [n for t in range(0, len(N), 3) for n in (N[t], N[t + 2], N[t + 1])], C) for P, N, C in KE]
    bau('gb_bt_klappe', an(KE + [ei((0, 0, -.2), (.46, .46, .05), (255, 138, 84), 14), ei((0, 0, -.23), (.24, .24, .05), (255, 226, 130), 12)] + [kugel((math.cos(w) * .68, math.sin(w) * .68, -.14), .06, E3, 1, 6) for w in (k * math.tau / 8 for k in range(8))], (0, 1.42, -1.62)))  # die weiche Stelle hinten
    # Bohrer: Kegel mit Gewinde, dreht sich um z. Nullpunkt in der Mitte der Halterung
    L = vorn([dreh([(.001, -.05, E3), (.92, 0, E3), (.95, .2, E2), (.86, .32, E1), (.62, .8, E1), (.34, 1.3, E1), (.1, 1.72, hell(E1)), (.001, 1.8, WE)], 20)])
    for k in range(40):
        a, b = k / 40, (k + 1) / 40; q = lambda u: np.array((math.cos(u * 6.5 * math.pi) * (.9 * (1 - u) + .06), math.sin(u * 6.5 * math.pi) * (.9 * (1 - u) + .06), .3 + u * 1.42))
        L.append(tuple(x[:30] for x in ast(q(a), q(b), .085 * (1 - .5 * a), .085 * (1 - .5 * b), BM, 5)))
    bau('gb_bohrer', L)
    # Augen sind zwei Scheinwerfer auf der Nase
    lampe = lambda lid: [t for v in (-1, 1) for t in ([ei((v * .5, 2.4, .5), (.4, .4, .3), BM, 13)] + ([ei((v * .5, 2.4, .66), (.33, .33, .19), WE, 12)] if lid != 'zu' else [ei((v * .5, 2.4, .66), (.33, .33, .18), B1, 12), ast((v * .5 - .24, 2.3, .81), (v * .5 + .24, 2.3, .81), .03, .03, DU, 5)]))]
    pup = lambda dx, dy, g=.15: [t for v in (-1, 1) for t in (ei((v * (.5 + dx), 2.4 + dy, .8), (g, g * 1.1, .06), DU, 9), kugel((v * (.5 + dx) - .04, 2.46 + dy, .86), .035, WE, 1, 6))]
    bau('gb_bt_wach', lampe('') + pup(-.05, -.02)); bau('gb_bt_zu', lampe('zu')); bau('gb_bt_wirr', lampe('') + pup(.1, .1, .07))
    bau('gb_bt_boese', lampe('') + pup(-.07, -.04) + [ast((v * .86, 2.86, .7), (v * .24, 2.68, .86), .06, .06, DU, 6) for v in (-1, 1)])
    # ---- Erdhügel: So wandert sie unter der Erde
    L = [kante(np.array((math.cos(w) * r, .12 + .3 * (1 - r), math.sin(w) * r)), np.array((g, g * .8, g)), f, 170 + k, 7) for k, (w, r, g, f) in enumerate([(k * math.tau / 8, .95, .36, (F2, F1)[k % 2]) for k in range(8)] + [(k * math.tau / 5 + .3, .5, .44, (F1, F3)[k % 2]) for k in range(5)] + [(0, 0, .55, F3)])]
    bau('gb_huegel', L)
    # ---- Kulisse
    bau('gb_stuetze', [kasten((v * 1.0, 1.5, 0), (.15, 1.5, .16), H2, .06 * v) for v in (-1, 1)] + [kasten((0, 3.1, 0), (1.4, .16, .2), H1), ast((-.95, 2.2, 0), (-.4, 2.95, 0), .08, .08, H3, 6), ast((.95, 2.2, 0), (.4, 2.95, 0), .08, .08, H3, 6), ast((0, 2.94, 0), (0, 2.6, 0), .02, .02, DU, 4), ei((0, 2.42, 0), (.15, .19, .15), (255, 236, 150), 10), scheibe(2.58, .06, .18, .12, E3, E3, 10)])
    bau('gb_erz1', [kante(np.array((x, y, q)), np.array((g, g * .85, g)), f, 190 + k, 7) for k, (x, y, q, g, f) in enumerate(((0, .4, 0, .6, F1), (.7, .28, .2, .42, F2), (-.65, .3, .15, .45, F3), (.1, .9, 0, .4, F3), (-.3, .25, .6, .32, F2)))] + kristall((.2, 1.1, .1), (.2, .9, .2), .5, .13, K1) + kristall((-.5, .5, .4), (-.4, .7, .4), .4, .1, K2) + kristall((.7, .5, .3), (.5, .8, .2), .32, .09, K3))
    bau('gb_kiste', [kasten((0, .36, 0), (.55, .36, .4), H1)] + [kasten((v * .5, .36, 0), (.07, .38, .42), H3) for v in (-1, 1)] + [kasten((0, y, .4), (.56, .05, .025), H2) for y in (.2, .5)] + kristall((-.2, .66, 0), (-.2, .9, .1), .34, .1, K1) + kristall((.12, .66, .08), (.2, .9, 0), .28, .09, K3) + kristall((.3, .66, -.12), (.4, .8, 0), .24, .08, K2))
    bau('gb_werkzeug', [ast((-.5, 0, .1), (.2, 1.35, 0), .05, .045, H1, 6), ast((-.14, 1.36, 0), (.2, 1.42, 0), .06, .06, E2, 6), ast((.2, 1.42, 0), (.56, 1.26, 0), .06, .02, E1, 6), ast((-.14, 1.36, 0), (-.4, 1.1, 0), .06, .02, E1, 6), ast((.55, 0, -.05), (.0, 1.1, -.1), .045, .04, H2, 6), ei((.6, .06, -.05), (.2, .3, .06), E1, 9), kante(np.array((-.1, .15, .1)), np.array((.45, .3, .4)), F2, 210, 7)])
    bau('gb_schild', [ast((0, 0, 0), (0, 1.2, 0), .06, .05, H2, 6), kasten((0, 1.35, 0), (.5, .34, .05), BM), kasten((0, 1.35, .045), (.42, .26, .02), DU), ei((-.02, 1.33, .07), (.17, .17, .03), BM, 12), ei((-.02, 1.33, .1), (.06, .06, .02), DU, 8)])


def pst():
    """9-4: Traumschäfchen, Kristalligel, Opa Granit mit Hand und Schlafmütze, Flickendecke und die Kuschelsachen"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, DU, GO, RO = (255, 250, 240), (52, 40, 66), (252, 198, 84), (255, 150, 176)
    F1, F2, F3, F4 = (132, 118, 172), (108, 96, 148), (164, 150, 202), (86, 76, 122)
    K1, K2, K3 = (96, 226, 236), (255, 142, 200), (190, 150, 255)
    strich = lambda a, b, r=.03, f=DU: ast(a, b, r, r, f, 6)
    def bogen_(m, r, von, bis, dick, f, n=8, tz=0.):  # Strich entlang eines Kreisbogens, Winkel in Grad, 0 rechts, 90 oben
        q = [np.array((m[0] + math.cos(math.radians(von + (bis - von) * k / n)) * r[0], m[1] + math.sin(math.radians(von + (bis - von) * k / n)) * r[1], m[2] - tz * abs(k / n - .5) * 2)) for k in range(n + 1)]
        return [ast(q[k], q[k + 1], dick, dick, f, 6) for k in range(n)] + [kugel(x, dick, f, 1, 5) for x in q]
    # ---- Traumschäfchen: eine Wolke mit Gesicht, Blick nach z. Rückenhöhe 1, Halbmesser etwa 1
    W1, W2, W3, GS = (255, 252, 255), (226, 222, 255), (246, 224, 255), (92, 82, 132)
    z = np.random.default_rng(941)
    L = [ei((0, .62, -.08), (.78, .5, .82), W2, 14)]
    for k in range(13): w = k * math.tau / 13; L.append(kugel((math.cos(w) * .74, .52 + .05 * math.sin(k * 2.1), math.sin(w) * .8 - .08), .27 + .03 * float(z.random()), (W1, W2, W3)[k % 3], .95, 9))
    for k in range(9): w = k * math.tau / 9 + .3; L.append(kugel((math.cos(w) * .48, .88, math.sin(w) * .52 - .1), .27, (W1, W3)[k % 2], .8, 9))
    L += [kugel((0, .98, -.1), .36, W1, .7, 10), kugel((0, .8, -.98), .2, W1, 1, 8)]
    kopf = [ei((0, .88, .98), (.27, .28, .26), GS, 13), ei((0, .8, 1.16), (.17, .13, .11), (124, 110, 164), 10), kugel((0, 1.14, .92), .2, W1, .85, 9), kugel((-.15, 1.1, .9), .14, W3, .9, 8), kugel((.15, 1.1, .9), .14, W2, .9, 8)]
    kopf += [ei((v * .33, .92, .93), (.15, .07, .08), GS, 8) for v in (-1, 1)] + [ei((v * .34, .92, .98), (.1, .04, .05), RO, 7) for v in (-1, 1)] + [ei((v * .17, .82, 1.17), (.05, .035, .03), RO, 7) for v in (-1, 1)]
    kopf += [q for v in (-1, 1) for q in bogen_((v * .12, .95, 1.215), (.07, .05), 200, 340, .016, WE, 5)] + [ei((0, .83, 1.265), (.045, .03, .02), DU, 7)]
    beine = [q for v in (-1, 1) for t in (-.42, .42) for q in (ast((v * .36, .42, t), (v * .38, .06, t + .02), .1, .085, GS, 7), ei((v * .38, .05, t + .05), (.1, .06, .13), DU, 7))]
    bau('ps_schaf', L + kopf + beine)
    bau('ps_schafsee', [([np.array((p[0] * 1.12, p[1] * .82 - .22, p[2] * 1.12)) for p in P], N, C) for P, N, C in L] + an(kopf, (0, -.24, .1)))  # breit und flach: Darauf reitet man
    # ---- Kristalligel. Blick nach z, die Stacheln einzeln: Sie zittern, fliegen weg und wachsen nach
    I1, I2, I3 = (242, 190, 160), (255, 218, 190), (214, 156, 134)
    def igel(nackt):
        L = [ei((0, .42, -.05), (.5, .42, .56), I2 if nackt else I3, 15), ei((0, .36, .2), (.4, .34, .42), I2, 13), ei((0, .5, .52), (.3, .28, .28), I2, 13), ei((0, .42, .78), (.12, .1, .14), I2, 9), kugel((0, .45, .92), .07, DU, 1, 9)]
        L += [ei((v * .25, .74, .4), (.12, .12, .06), I1, 9) for v in (-1, 1)] + [ei((v * .25, .74, .435), (.07, .07, .04), RO, 8) for v in (-1, 1)] + [ei((v * .22, .05, w), (.11, .06, .15), I1, 8) for v in (-1, 1) for w in (-.25, .32)]
        if nackt:  # schämt sich: rote Bäckchen, Pfötchen vor den Augen, ein Herzchenpflaster auf dem Rücken
            L += [ei((v * .25, .44, .66), (.1, .065, .05), RO, 9) for v in (-1, 1)] + [q for v in (-1, 1) for q in (ast((v * .36, .34, .4), (v * .16, .6, .76), .075, .07, I1, 7), ei((v * .13, .62, .8), (.115, .1, .06), I1, 9))]
            L += [ei((v * .06, .84, -.22), (.09, .03, .08), RO, 8) for v in (-1, 1)] + [ei((0, .83, -.12), (.06, .03, .08), RO, 7)]
        else: L += [q for v in (-1, 1) for q in (ei((v * .14, .58, .745), (.075, .095, .04), WE, 9), ei((v * .13, .57, .78), (.045, .06, .02), DU, 8), kugel((v * .13 - .02, .6, .8), .016, WE, 1, 5))] + [strich((v * .22, .7, .74), (v * .07, .66, .79), .02) for v in (-1, 1)]
        return L
    bau('ps_igel', igel(False)); bau('ps_igelnackt', igel(True))
    z = np.random.default_rng(942)
    def stachel(m, d, l, g, f): m, d = np.array(m, float), np.array(d, float); d = d / np.linalg.norm(d); return [ast(m, m + d * l * .72, g, g * .8, f, 6), ast(m + d * l * .72, m + d * l, g * .8, .012, hell(f, .6), 6)]
    L = []
    for r, n, y in ((0, 1, 1.), (.45, 6, .88), (.82, 10, .56), (1.02, 12, .2)):
        for k in range(n):
            w = k * math.tau / n + r * 3; d = np.array((math.sin(w) * r, y, math.cos(w) * r)); d = d / np.linalg.norm(d)
            if d[2] > .42 and y < .9: continue
            L += stachel((d[0] * .42, .42 + d[1] * .34, -.05 + d[2] * .46), d + (0, .1, -.12), .42 + .1 * float(z.random()), .085, (K1, K3, K1, K2)[k % 4])
    bau('ps_igelkleid', L)
    L = [kugel((0, .5, 0), .42, I3, 1, 14)]  # zusammengerollt: rundum Stacheln, Nullpunkt am Boden
    for k in range(38): y = 1 - 2 * (k + .5) / 38; r = math.sqrt(1 - y * y); w = k * 2.39996; d = np.array((math.cos(w) * r, y, math.sin(w) * r)); L += stachel(np.array((0, .5, 0)) + d * .36, d, .44, .085, (K1, K3, K1, K2)[k % 4])
    bau('ps_igelkugel', L)
    bau('ps_stachel', stachel((0, 0, -.3), (0, 0, 1), .62, .085, K1))
    # ---- Opa Granit: nur der Kopf, er liegt an der Rückwand. 9 breit, 6 hoch, Blick nach z. Augen und Mund einzeln
    MO, MO2, MO3 = (112, 186, 132), (86, 156, 118), (156, 214, 140)
    brocken = lambda Q, s: [kante(np.array(m, float), np.array(g, float), f, s + k, 11) for k, (m, g, f) in enumerate(Q)]
    L = brocken([((0, 2.5, -1.1), (3.5, 2.75, 1.9), F1), ((0, 4.0, -1.0), (3.1, 1.5, 1.7), F1), ((-2.5, 1.7, -.2), (1.5, 1.4, 1.2), F3), ((2.5, 1.7, -.2), (1.5, 1.4, 1.2), F3), ((0, 1.0, -.1), (2.2, 1.2, 1.2), F1), ((-3.6, 2.6, -1.1), (.75, 1.15, .7), F2), ((3.6, 2.6, -1.1), (.75, 1.15, .7), F2)], 300)
    L += [ei((0, 2.35, 1.1), (.95, .85, .95), F3, 18), ei((0, 2.95, .8), (.55, .9, .7), F3, 14)] + [ei((v * .42, 1.95, 1.5), (.28, .2, .28), F4, 10) for v in (-1, 1)]  # Knollennase
    L += [ei((v * 2.35, 1.95, .85), (.62, .4, .3), RO, 12) for v in (-1, 1)]  # rosige Backen
    z = np.random.default_rng(943)
    moos = lambda m, g, n, f=(MO, MO2, MO3): [kugel(np.array(m) + np.array(g) * (z.uniform(-1, 1, 3)), float(z.uniform(.24, .42)), f[k % 3], .8, 8) for k in range(n)]
    L += [q for v in (-1, 1) for q in moos((v * 1.5, 3.9, .75), (.85, .12, .12), 9)]  # Augenbrauen
    for v in (-1, 1): L += [ei((v * (.35 + .52 * k), 1.55 - .1 * k * k, 1.32 - .16 * k), (.5, .3, .34), (MO3, MO, MO2)[k % 3], 11) for k in range(4)]  # Schnurrbart
    for k in range(26): w = math.pi * (k % 13) / 12; r = 2.5 - .55 * (k // 13); L.append(kugel((math.cos(w) * r, .62 - .35 * (k // 13) * math.sin(w) + .3 * abs(math.cos(w)), .55 + .75 * math.sin(w)), .46 - .06 * (k // 13), (MO, MO2, MO3)[k % 3], .9, 9))  # Bart
    ohne = list(L)  # ohne Mütze: So sitzt er in 9-5 da, siehe granit()
    M1, M2 = (104, 122, 214), (82, 96, 184)  # Schlafmütze mit Sternen, der Zipfel hängt nach rechts
    L += [ei((0, 5.0, -.9), (2.95, .52, 1.75), WE, 18), ei((0, 5.55, -.95), (2.6, .9, 1.5), M1, 18)] + [ast(a, b, r, t, M1 if k % 2 else M2, 14) for k, (a, b, r, t) in enumerate((((0, 5.9, -.95), (1.3, 6.65, -.9), 1.9, 1.35), ((1.3, 6.65, -.9), (2.7, 6.6, -.7), 1.35, .9), ((2.7, 6.6, -.7), (3.8, 5.7, -.4), .9, .5), ((3.8, 5.7, -.4), (4.2, 4.7, -.2), .5, .26)))]
    L += [kugel(m, r, f, 1, 12) for m, r, f in (((1.3, 6.65, -.9), 1.36, M2), ((2.7, 6.6, -.7), .92, M1), ((3.8, 5.7, -.4), .52, M2), ((4.25, 4.4, -.1), .5, WE))]
    L += [q for m in ((-1.6, 5.75, .42), (-.2, 5.95, .75), (1.0, 6.1, .62), (-.9, 6.6, .2)) for q in (kasten(m, (.17, .17, .05), GO), ei(np.array(m) + (0, 0, .03), (.24, .1, .05), GO, 6), ei(np.array(m) + (0, 0, .03), (.1, .24, .05), GO, 6))]
    L += brocken([((-4.3, .5, -.6), (.9, .7, .8), F2), ((4.4, .45, -.5), (.95, .65, .8), F1), ((-3.7, .3, .6), (.6, .45, .55), F4), ((3.9, .3, .7), (.55, .4, .5), F2)], 330)
    bau('ps_gesicht', L)
    merkt = z.bit_generator.state
    kopf = brocken([((0, 5.0, -1.1), (3.3, .62, 1.95), F1), ((-1.6, 5.15, -.4), (1.5, .5, 1.1), F3), ((1.7, 5.15, -.6), (1.5, .5, 1.2), F2)], 960) + [ei((0, 5.42, -1.0), (3.05, .3, 1.75), MO, 18), ei((0, 5.52, -1.0), (2.7, .28, 1.5), MO3, 18)]
    kopf += [ei((v * 3.75, 2.9, -.5), (.72, 1.2, .62), F3, 13) for v in (-1, 1)] + [ei((v * 3.98, 2.9, -.22), (.42, .8, .4), F4, 11) for v in (-1, 1)] + [q for v in (-1, 1) for q in moos((v * 3.3, 4.6, -.2), (.5, .3, .8), 6)]  # oben flach, zwei große Ohren
    bau('gt_kopf', ohne + kopf)
    z.bit_generator.state = merkt  # damit alles danach gleich bleibt
    lid = lambda v, h: [ei((v * 1.45, 2.95, .6), (.95, .68, .42), F3, 14)]
    bau('ps_augezu', [q for v in (-1, 1) for q in lid(v, 0) + bogen_((v * 1.45, 2.98, 1.04), (.74, .34), 200, 340, .085, DU, 9, .18)])
    offen = lambda v, g: [ei((v * 1.45, 2.95, .6), (.96, .74, .4), WE, 16), ei((v * 1.36, 2.9, .95), (.45, .53, .12), (255, 176, 72), 13), ei((v * 1.36, 2.9, 1.04), (.25 * g, .36 * g, .07), DU, 11), kugel((v * 1.36 - .13, 3.09, 1.1), .09, WE, 1, 7)]
    halb = lambda v: offen(v, .9) + [ei((v * 1.45, 3.34, .66), (1.02, .48, .5), F3, 14), strich((v * 1.45 - .8, 3.05, .98), (v * 1.45 + .8, 3.05, .98), .07)]
    bau('ps_augeauf', offen(-1, 1) + halb(1))  # eins ganz, eins halb: Er schaut verschlafen
    bau('ps_augeblinzelt', halb(-1) + lid(1, 0) + bogen_((1.45, 2.98, 1.04), (.74, .34), 200, 340, .085, DU, 9, .18))
    bau('ps_mundauf', [ei((0, 1.02, 1.3), (.52, .4, .2), (84, 52, 84), 14), ei((0, .86, 1.42), (.3, .16, .12), (232, 120, 140), 10)])
    bau('ps_mundzu', bogen_((0, 1.3, 1.52), (.72, .4), 205, 335, .07, (84, 52, 84), 9, .14) + [ei((v * .72, 1.16, 1.36), (.1, .1, .08), RO, 7) for v in (-1, 1)])
    # ---- Seine Hand liegt offen auf dem Boden, der Arm kommt von rechts. Mulde am Nullpunkt, etwa 2,4 Halbmesser
    L = brocken([((0, -.05, 0), (2.2, .42, 2.3), F3), ((2.6, .35, 0), (1.5, .85, 1.35), F1), ((4.4, .8, -.1), (1.6, 1.25, 1.5), F1), ((6.2, 1.2, -.2), (1.7, 1.5, 1.6), F2)], 340)
    for k, (y, w, l) in enumerate(((-1.75, .24, 1.25), (-.62, .07, 1.5), (.55, -.07, 1.45), (1.65, -.26, 1.15))):  # Finger, die Kuppen biegen sich hoch
        a = np.array((-1.5, .1, y)); d = np.array((-math.cos(w), 0, -math.sin(w)))
        L += [kante(a + d * l * u + (0, h, 0), np.array((.52, .4, .42)) * g, f, 350 + 5 * k + j, 8) for j, (u, h, g, f) in enumerate(((.15, .06, 1.08, F1), (.6, .16, 1, F3), (1.0, .42, .9, F1)))]
    L += [kante(np.array((.5 + .5 * k, .25 + .18 * k, -2.35 + .1 * k)), np.array((.62, .48, .5)), (F3, F1, F3)[k], 372 + k, 8) for k in range(3)] + moos((3.6, 1.5, .4), (1.0, .3, .6), 7)
    bau('ps_hand', L)
    # ---- Flickendecke: ein Feld 1 x 1, liegt flach, Oberkante bei .1. Zwei Farben, dazu Saum und Zipfel
    for name, f, g in (('ps_flicken1', (244, 132, 148), WE), ('ps_flicken2', (122, 170, 240), GO), ('ps_flicken3', (250, 208, 118), (236, 120, 130)), ('ps_flicken4', (150, 210, 160), WE)):
        bau(name, [kasten((0, .04, 0), (.5, .045, .5), tief(f, .86)), ei((0, .07, 0), (.49, .06, .49), f, 10)] + [kasten((v * .47, .092, w), (.014, .008, .07), WE) for v in (-1, 1) for w in (-.3, 0, .3)] + [kasten((w, .092, v * .47), (.07, .008, .014), WE) for v in (-1, 1) for w in (-.3, 0, .3)] + [ei((.13 * v, .125, -.03), (.13, .02, .11), g, 8) for v in (-1, 1)] + [ei((0, .125, .1), (.11, .02, .12), g, 7)])
    bau('ps_saum', [ei((0, .13, 0), (.24, .17, .56), WE, 12)])  # der dicke weiße Umschlag am oberen Rand
    bau('ps_zipfel', [kugel((0, .2, 0), .26, (244, 132, 148), .85, 12), kugel((0, .44, 0), .11, GO, .8, 8)] + [ast((0, .46, 0), (math.cos(w) * .2, .72, math.sin(w) * .2), .05, .03, GO if k % 2 else WE, 5) for k, w in enumerate(j * math.tau / 6 for j in range(6))])
    # ---- Eis, das er pustet: Kristallzaun quer über den Weg, schmilzt weg
    E1, E2 = (186, 236, 255), (142, 208, 250)
    bau('ps_eis', stachel((0, -.1, 0), (.08, 1, 0), 1.7, .3, E1) + stachel((.3, -.1, .25), (.35, 1, .2), 1.15, .24, E2) + stachel((-.28, -.1, -.22), (-.3, 1, -.25), 1.25, .25, E2) + stachel((-.12, -.1, .42), (-.2, 1, .4), .8, .18, WE) + stachel((.2, -.1, -.45), (.2, 1, -.4), .85, .18, E1))
    # ---- Kuschelsachen, liegen am Boden, etwa .6 groß
    bau('ps_kopfkissen', [([np.array((p[0] * (1 + .16 * (abs(p[2]) / .34) ** 2), p[1], p[2] * (1 + .16 * (abs(p[0]) / .5) ** 2))) for p in P], N, C) for P, N, C in [ei((0, .2, 0), (.5, .2, .36), (206, 190, 255), 14)]] + [kugel((v * .43, .2, w * .29), .075, WE, 1, 7) for v in (-1, 1) for w in (-1, 1)] + [ei((v * .07, .385, -.02), (.085, .03, .07), RO, 7) for v in (-1, 1)] + [ei((0, .385, .06), (.07, .03, .08), RO, 7)])
    bau('ps_waermflasche', [ei((0, .17, .04), (.36, .15, .42), (238, 98, 98), 13), ei((0, .24, .06), (.25, .1, .3), (255, 140, 130), 11), ast((0, .17, -.34), (0, .17, -.55), .12, .1, (238, 98, 98), 9), ast((0, .17, -.54), (0, .17, -.66), .13, .13, WE, 9)] + [ei((v * .06, .335, .06), (.07, .02, .06), WE, 7) for v in (-1, 1)] + [ei((0, .335, .12), (.06, .02, .07), WE, 7)])
    H1 = (255, 196, 214)
    bau('ps_hase', [ei((0, .22, 0), (.22, .23, .2), H1, 11), ei((0, .2, .1), (.15, .16, .13), WE, 9), kugel((0, .54, .03), .2, H1, .95, 11), ei((0, .49, .19), (.09, .065, .05), WE, 8), kugel((0, .52, .24), .025, RO, 1, 6)] + [q for v in (-1, 1) for q in (ast((v * .08, .68, 0), (v * .14, 1.0, -.04), .06, .075, H1, 7), kugel((v * .14, 1.01, -.04), .076, H1, 1, 7), ei((v * .13, .88, .03), (.03, .12, .02), RO, 6), kugel((v * .08, .58, .19), .028, DU, 1, 6), ei((v * .13, .05, .16), (.09, .06, .13), H1, 7), ei((v * .24, .26, .06), (.07, .12, .08), H1, 7))])
    # ---- Riesenteddy, sitzt, Blick nach z, 2,6 hoch
    T1, T2, T3 = (206, 146, 96), (240, 198, 146), (170, 114, 78)
    L = [ei((0, .82, 0), (.82, .8, .7), T1, 16), ei((0, .76, .3), (.56, .56, .46), T2, 13), ei((0, 1.92, .05), (.68, .6, .58), T1, 16), ei((0, 1.74, .55), (.3, .23, .18), T2, 11), ei((0, 1.84, .7), (.11, .08, .06), DU, 9)] + bogen_((0, 1.7, .72), (.1, .07), 200, 340, .02, DU, 6)
    L += [q for v in (-1, 1) for q in (kugel((v * .55, 2.42, 0), .24, T1, .95, 11), ei((v * .55, 2.42, .16), (.14, .14, .08), T2, 9), kugel((v * .24, 2.02, .56), .065, DU, 1, 8), kugel((v * .24 - .02, 2.04, .61), .02, WE, 1, 5), ei((v * .42, 1.8, .5), (.1, .06, .05), RO, 7), ast((v * .72, 1.18, .1), (v * .98, .72, .32), .24, .22, T1, 9), kugel((v * .98, .7, .32), .23, T1, 1, 9), ast((v * .42, .3, .3), (v * .58, .26, .88), .27, .26, T1, 9), ei((v * .59, .28, 1.0), (.27, .29, .14), T1, 11), ei((v * .59, .28, 1.12), (.17, .18, .05), T2, 9))]
    L += [ei((v * .22, 1.32, .6), (.22, .14, .1), (240, 96, 110), 9) for v in (-1, 1)] + [kugel((0, 1.32, .66), .1, (255, 140, 130), 1, 8), kasten((.3, .98, .66), (.12, .12, .02), (122, 170, 240), .4)]
    bau('ps_teddy', L)
    # ---- Mooskissen: Bis hierhin wird man höchstens zurückgepustet. Und der Buchstabe für sein Schnarchen
    bau('ps_moos', [ei((0, .03, 0), (.62, .1, .62), MO2, 14), ei((0, .07, 0), (.5, .1, .5), MO, 13)] + [kugel((math.cos(w) * .5, .05, math.sin(w) * .5), .16, (MO3, MO)[k % 2], .55, 7) for k, w in enumerate(j * math.tau / 9 for j in range(9))] + [q for x, y in ((-.2, .1), (.22, -.12), (.05, .28)) for q in (kugel((x, .17, y), .05, WE, .6, 6), kugel((x, .2, y), .025, GO, .8, 5))])
    bau('ps_z', [kasten((0, .42, 0), (.36, .085, .07), WE), kasten((0, -.42, 0), (.36, .085, .07), WE), ast((.3, .4, 0), (-.3, -.4, 0), .085, .085, WE, 7)])


def granit():
    """9-5: Opa Granit im Sitzen (der Kopf kommt aus pst()), Hände, Arm, Moos, Kiesel, Staubpfropf, Triangel und die Platte für das Dorf in Not"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, DU, GO = (255, 250, 240), (52, 40, 66), (252, 198, 84)
    F1, F2, F3, F4 = (132, 118, 172), (108, 96, 148), (164, 150, 202), (86, 76, 122)
    MO, MO2, MO3 = (112, 186, 132), (86, 156, 118), (156, 214, 140)
    brocken = lambda Q, s: [kante(np.array(m, float), np.array(g, float), f, s + k, 11) for k, (m, g, f) in enumerate(Q)]
    z = np.random.default_rng(951)
    moos = lambda m, g, n: [kugel(np.array(m) + np.array(g) * (z.uniform(-1, 1, 3)), float(z.uniform(.24, .42)), (MO, MO2, MO3)[k % 3], .8, 8) for k in range(n)]
    # ---- Rumpf: Schultern und Bauch, er sitzt hinter dem Platz. 12 breit, 6 hoch, Nullpunkt am Boden, Schultern bei y 5
    L = brocken([((0, 2.0, -.4), (4.6, 2.9, 2.4), F2), ((0, 1.1, .7), (3.6, 1.7, 1.6), F1), ((-3.7, 4.0, -.4), (2.2, 1.7, 1.8), F1), ((3.7, 4.0, -.4), (2.2, 1.7, 1.8), F1), ((0, 4.3, -.8), (3.4, 1.5, 1.7), F2),
                 ((-5.2, 1.4, -.8), (1.7, 1.9, 1.5), F2), ((5.2, 1.4, -.8), (1.7, 1.9, 1.5), F2), ((-1.9, 2.6, 1.3), (1.4, 1.1, .7), F3), ((1.8, 2.5, 1.3), (1.4, 1.1, .7), F3)], 400)
    L += moos((-3.8, 5.45, -.3), (1.5, .16, 1.1), 16) + moos((3.8, 5.45, -.3), (1.5, .16, 1.1), 16) + moos((0, .35, 2.0), (3.4, .2, .4), 12)
    L += [ei((v * 3.8, 5.42, -.3), (1.75, .24, 1.35), MO, 16) for v in (-1, 1)]
    bau('gt_rumpf', L)
    # ---- Arm: ein Stück von z 0 bis z 1, wird in die Länge gezogen. Oben flach und bemoost, darauf läuft man
    L = [([np.array((q[0], q[1], q[2])) for q in P], N, C) for P, N, C in brocken([((0, -.62, .12), (1.02, .72, .2), F1), ((0, -.66, .38), (.94, .68, .2), F2), ((0, -.62, .63), (1.0, .72, .2), F1), ((0, -.6, .88), (1.06, .76, .2), F3)], 430)]
    L += [ei((0, -.04, .5), (.72, .13, .54), MO, 16), ei((0, .0, .5), (.52, .12, .5), MO3, 14)]
    bau('gt_arm', L)
    # ---- Faust: Halbmesser 1,75, Daumen nach z, Fingerknöchel zur Seite. Handgelenk hinten oben
    L = brocken([((0, 1.05, -.1), (1.55, 1.15, 1.4), F1), ((0, 1.7, -.7), (1.15, .85, 1.0), F2)], 440)
    for k in range(4): L += brocken([((-1.15 + .77 * k, .62, .95), (.46, .62, .5), F3 if k % 2 else F1), ((-1.15 + .77 * k, 1.35, .8), (.44, .44, .52), F1 if k % 2 else F3)], 450 + 2 * k)
    L += brocken([((-.55, .75, 1.45), (.75, .42, .42), F3), ((.25, .72, 1.6), (.52, .38, .38), F3)], 462) + [ei((.52, .78, 1.86), (.26, .2, .1), (222, 212, 240), 10)] + moos((0, 2.2, -.8), (.8, .15, .6), 7)
    bau('gt_faust', L)
    # ---- Flache Hand, hochkant: Handfläche nach x, Finger nach oben, 2,6 breit und 3 hoch
    L = brocken([((0, 1.0, 0), (.5, 1.05, 1.25), F1)], 470)
    for k in range(4): L += brocken([((.02, 2.0 + .12 * (k in (1, 2)), -.95 + .63 * k), (.36, .6, .34), F3 if k % 2 else F1), ((.06, 2.75 + .2 * (k in (1, 2)), -.95 + .63 * k), (.33, .5, .31), F1 if k % 2 else F3)], 474 + 2 * k)
    L += brocken([((.15, 1.0, 1.35), (.36, .42, .5), F3), ((.2, 1.45, 1.75), (.32, .5, .34), F1)], 484) + moos((-.35, 1.0, 0), (.15, .7, .8), 8)
    bau('gt_flach', L)
    # ---- Moos: weiches Kissen, Halbmesser 1,9. Platt: mit dem Abdruck der Faust
    rund = lambda r, n, y, g: [kugel((math.cos(w) * r, y, math.sin(w) * r), g * (1 + .22 * math.sin(k * 2.7)), (MO, MO3, MO2)[k % 3], .7, 9) for k in range(n) for w in [k * math.tau / n + r]]
    BL = [q for k in range(7) for w in [k * 2.4] for r in [.5 + .17 * k] for q in (kugel((math.cos(w) * r, .52 - .1 * r, math.sin(w) * r), .1, ((255, 170, 200), (255, 226, 140), (190, 200, 255))[k % 3], .8, 7), kugel((math.cos(w) * r, .59 - .1 * r, math.sin(w) * r), .045, WE, 1, 5))]
    bau('gt_moos', [ei((0, .1, 0), (1.85, .3, 1.85), MO2, 20)] + rund(1.6, 15, .14, .36) + rund(1.0, 9, .24, .42) + [ei((0, .26, 0), (.85, .3, .85), MO3, 14)] + BL)
    bau('gt_moosplatt', [ei((0, .02, 0), (1.85, .1, 1.85), MO2, 20)] + rund(1.68, 15, .1, .26) + [ei((0, .06, 0), (1.35, .07, 1.25), (70, 130, 100), 18)] + [ei((-.9 + .6 * k, .1, .7), (.26, .05, .4), (62, 116, 92), 9) for k in range(4)])
    # ---- Kiesel mit frechem Gesicht, Halbmesser .55, rollt
    bau('gt_kiesel', brocken([((0, 0, 0), (.55, .52, .55), F3)], 490) + [q for v in (-1, 1) for q in (ei((v * .19, .12, .47), (.12, .15, .07), WE, 9), ei((v * .17, .1, .53), (.06, .08, .03), DU, 7), ast((v * .3, .34, .44), (v * .08, .27, .5), .03, .03, DU, 5))] + [ei((0, -.17, .5), (.16, .06, .05), DU, 8)])
    # ---- Staubpfropf im Ohr und die Triangel
    L1, L2 = (182, 138, 232), (150, 108, 206)
    bau('gt_pfropf', [kugel((math.cos(w) * .5 * r, math.sin(w) * .5 * r, .12 * (1 - r)), .36, (L1, L2)[k % 2], .95, 9) for k in range(12) for w in [k * 2.4] for r in [.25 + .07 * k]] + [q for v in (-1, 1) for q in (ei((v * .2, .1, .52), (.09, .12, .06), WE, 7), ei((v * .2, .08, .57), (.045, .06, .03), DU, 6))])
    E = [np.array((math.cos(w), math.sin(w), 0)) * .95 for w in (math.pi / 2, math.pi / 2 + math.tau / 3, math.pi / 2 - math.tau / 3)]
    bau('gt_triangel', [ast(E[0], E[1], .1, .1, GO, 9), ast(E[0], E[2], .1, .1, GO, 9), ast(E[1], E[1] + (E[2] - E[1]) * .8, .1, .1, GO, 9), ast(E[0] + (0, .08, 0), E[0] + (0, .5, 0), .035, .035, (244, 132, 148), 6), kugel(E[0] + (0, .52, 0), .08, (244, 132, 148), 1, 7)])
    # ---- Seine Glatze als Platz: Ellipse 10,4 mal 6,2, Oberkante bei 0, Moosfransen rundum
    X, Z = 10.4, 6.2
    L = [([np.array((q[0] * X, q[1], q[2] * Z)) for q in P], N, C) for P, N, C in [dreh([(.0, -.01, MO3), (.55, -.01, MO3)][::-1], 40), dreh([(.86, -.02, MO), (.55, -.012, MO3)], 40), dreh([(1.0, -.12, MO2), (.86, -.02, MO)], 40), dreh([(.96, -1.5, F2), (1.0, -.12, F1)], 40), dreh([(.7, -3.2, F4), (.96, -1.5, F2)], 40)]]
    for k in range(54): w = k * math.tau / 54; L.append(kugel((math.cos(w) * X * .985, -.2 + .05 * math.sin(k * 2.3), math.sin(w) * Z * .985), .4 + .1 * math.sin(k * 1.7), (MO, MO2, MO3)[k % 3], .85, 8))
    for k in range(24): w = k * 2.4; r = .2 + .75 * math.sqrt(k / 24); L += [ei((math.cos(w) * X * r, .0, math.sin(w) * Z * r), (.42, .035, .3), (MO, MO2)[k % 2], 9)]
    bau('gt_platte', L)


def wolken():
    """W-1 bis W-6: Kapitän Flitz der Mauersegler, Federn, Ballonspinne, Rand aus Watte."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, GO, GD, RO, SW = (255, 252, 246), (250, 204, 84), (216, 158, 56), (226, 88, 86), (52, 40, 66)
    # Watte am Wolkenrand: drei Formen, oben weiß, unten fliederfarben
    W1, W2, W3 = (252, 252, 255), (226, 232, 250), (196, 204, 238)
    def watte(t): return [ei((x, y, z), r, W3 if y < .05 else W2 if y < .3 else W1, 11) for x, y, z, r in t]
    bau('wo_watte1', watte([(0, .32, 0, (.85, .5, .66)), (-.8, .16, .1, (.6, .4, .5)), (.82, .18, .05, (.62, .42, .52)), (.3, .5, -.2, (.5, .42, .44)), (0, -.12, .1, (1.15, .36, .7))]))
    bau('wo_watte2', watte([(0, .22, 0, (.62, .42, .55)), (.52, .12, .12, (.44, .32, .4)), (-.46, .1, -.05, (.42, .3, .38)), (0, -.1, .05, (.8, .26, .52))]))
    bau('wo_watte3', watte([(0, .5, 0, (.8, .62, .66)), (-.75, .24, .12, (.72, .46, .56)), (.8, .3, 0, (.7, .52, .56)), (1.45, .12, .1, (.5, .34, .44)), (-1.35, .1, 0, (.5, .32, .42)), (.1, -.14, .1, (1.6, .4, .74))]))
    # Feder: liegt in x und y, der Kiel unten
    L = [ast((0, -.5, 0), (.05, .42, 0), .035, .02, (236, 214, 160), 6)]
    for q in range(9):
        y = -.26 + q * .085; b = .27 * math.sin(math.pi * (q + 1.6) / 11) ** .7
        for v in (-1, 1): L.append(ei((.02 + v * b * .5, y + .05, 0), (b * .62, .085, .03), WE if q % 3 else (232, 240, 255), 7))
    bau('wo_feder', L + [ei((.05, .5, 0), (.07, .12, .03), WE, 7)])
    # Kapitän Flitz: Mauersegler, schaut nach z. Rußbraun mit heller Kehle, Fliegerkappe, Brille, roter Schal, Gabelschwanz
    F1, F2, F3 = (92, 82, 112), (120, 108, 142), (70, 62, 90)
    L = [ei((0, 0, -.12), (.42, .38, .66), F1, 13), ei((0, -.08, .02), (.36, .32, .5), F2, 11), ei((0, .24, .5), (.38, .36, .36), F1, 13), ei((0, .1, .66), (.24, .18, .2), WE, 10)]
    L += [ei((0, .36, .46), (.4, .3, .38), (150, 96, 62), 12), ei((0, .33, .72), (.37, .07, .16), (110, 70, 48), 10)] + [ei((v * .38, .2, .46), (.07, .17, .13), (150, 96, 62), 8) for v in (-1, 1)]
    L += [ei((v * .17, .5, .74), (.15, .13, .07), GO, 10) for v in (-1, 1)] + [ei((v * .17, .5, .79), (.11, .095, .05), (170, 226, 246), 9) for v in (-1, 1)]
    L += augen(.14, .26, .83, .095) + [ast((0, .14, .84), (0, .11, 1.02), .085, .02, GO, 7)]
    L += [ei((0, .02, .42), (.36, .11, .3), RO, 11), ast((.2, .04, .2), (.5, .16, -.35), .1, .07, RO, 6), ast((.5, .16, -.35), (.62, .08, -.75), .08, .05, (200, 70, 76), 6)]
    L += [ast((v * .1, .02, -.65), (v * .3, .04, -1.25), .11, .025, F3, 7) for v in (-1, 1)]
    bau('wo_flitz', L)
    bau('wo_fluegel', [ast((.0, 0, .05), (.55, .06, .16), .16, .13, F1, 8), ast((.55, .06, .16), (1.35, .0, -.3), .13, .03, F3, 8)] + [ei((.3 + q * .22, 0, -.1 - q * .07), (.2, .04, .24 - q * .02), (F2, F3)[q % 2], 8) for q in range(5)])
    # Ballonspinne: flauschige Kugel mit Kulleraugen, acht Stummelbeine, Fadenballon einzeln
    S1, S2, S3 = (236, 158, 120), (250, 196, 156), (196, 116, 92)
    L = [ei((0, .5, -.18), (.52, .47, .55), S1, 13), ei((0, .44, .3), (.4, .36, .36), S2, 12)] + [ei((x, .84, z), (.13, .07, .13), WE, 7) for x, z in ((0, -.2), (.24, -.4), (-.24, -.4))]
    L += augen(.14, .52, .6, .13) + augen(.33, .64, .46, .07) + mund(.32, .64, .1, 'froh')
    for v in (-1, 1):
        for q in range(4):
            w = -.75 + q * .5; a = np.array((v * .36 * math.cos(w), .42, .12 + .36 * math.sin(w))); k = np.array((v * .82 * math.cos(w), .62, .12 + .8 * math.sin(w))); f = np.array((v * 1.02 * math.cos(w), .06, .12 + 1.0 * math.sin(w)))
            L += [ast(a, k, .085, .075, S3, 6), ast(k, f, .075, .06, S1, 6), ei(f, (.1, .07, .1), S3, 6)]
    bau('wo_spinne', L)
    L = [ei((0, 0, 0), (.95, 1.0, .95), (246, 244, 255), 16), ei((0, .1, 0), (.8, 1.02, .8), WE, 14)] + [ast((math.cos(w) * .5, -.8, math.sin(w) * .5), (0, -1.75, 0), .025, .025, (220, 214, 240), 4) for k in range(6) for w in [k * math.tau / 6]]
    bau('wo_ballon', L)
    bau('wo_faden', [ast((0, 0, 0), (0, 1, 0), .03, .03, (232, 228, 248), 5)])


def donner():
    """W-2: Gewitterwolken mit Paukenschlägeln, Frau Rumms, Kugelblitz, Stimmgabel als Ableiter, Blitz, Noten und Tasten."""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    G1, G2, G3 = (118, 108, 168), (150, 140, 200), (84, 76, 132)
    GO, GD, GH, WE = (250, 200, 80), (206, 146, 50), (255, 236, 160), (255, 252, 244)
    HO, RO, DU = (160, 104, 66), (226, 92, 90), (52, 40, 66)
    def wolke(t, a=G1, b=G2, c=G3): return [ei((x, y, z), r, c if y < .1 else b if y > .5 else a, 12) for x, y, z, r in t]
    # Gewitterwolke: schaut nach z, runde Backen, konzentrierter Blick
    L = wolke([(0, .42, 0, (.95, .62, .7)), (-.85, .3, .02, (.6, .46, .54)), (.85, .32, 0, (.62, .48, .54)), (-.38, .82, -.1, (.56, .46, .5)), (.36, .9, -.12, (.6, .5, .5)), (0, .08, .05, (1.25, .36, .62))])
    L += augen(.26, .5, .66, .13) + mund(.24, .74, .13, 'offen') + [ei((v * .56, .3, .58), (.13, .09, .06), (196, 130, 176), 8) for v in (-1, 1)]
    L += [ast((v * .12, .72, .68), (v * .42, .76, .6), .045, .045, G3, 6) for v in (-1, 1)]
    bau('do_wolke', L)
    bau('do_schlaegel', [ast((0, 0, 0), (0, .95, 0), .055, .05, HO, 7), ei((0, 1.05, 0), (.2, .19, .2), WE, 11), ei((0, 1.05, 0), (.21, .06, .21), RO, 11), ei((0, 0, 0), (.13, .13, .13), G2, 9)])
    # Frau Rumms: große Wolke mit Dutt, Brille, Perlen und Frack
    HA = (244, 242, 255); R1, R2, R3 = (146, 122, 190), (186, 164, 224), (108, 88, 156)
    L = wolke([(0, .55, 0, (1.0, .72, .72)), (-.72, .3, .05, (.62, .46, .56)), (.72, .3, .05, (.62, .46, .56)), (0, .02, .02, (1.05, .34, .66))], R1, R1, R3)
    L += [ei((0, 1.42, 0), (.74, .66, .64), R1, 14), ei((-.52, 1.5, -.05), (.4, .42, .42), HA, 11), ei((.52, 1.5, -.05), (.4, .42, .42), HA, 11), ei((0, 1.86, -.12), (.6, .36, .48), HA, 12), ei((.02, 2.3, -.16), (.3, .28, .3), HA, 11), ast((-.42, 2.2, -.1), (.46, 2.42, -.12), .035, .035, GO, 6)]
    L += augen(.25, 1.46, .6, .12) + mund(1.2, .68, .15, 'froh') + [ei((v * .46, 1.26, .52), (.12, .09, .06), (240, 140, 170), 8) for v in (-1, 1)]
    for v in (-1, 1): L += [ast((v * .25 + math.cos(q) * .19, 1.46 + math.sin(q) * .19, .69), (v * .25 + math.cos(q + 1.047) * .19, 1.46 + math.sin(q + 1.047) * .19, .69), .022, .022, GO, 5) for q in np.arange(0, 6.2, 1.047)]
    L += [ast((-.07, 1.48, .72), (.07, 1.48, .72), .02, .02, GO, 5)] + [ei((math.sin(q) * .56, .98 - .1 * math.cos(q), math.cos(q) * .52), (.075, .075, .075), WE, 8) for q in np.arange(-1.2, 1.21, .4)]
    L += [ei((v * .2, .74, .66), (.2, .11, .08), RO, 9) for v in (-1, 1)] + [ei((0, .74, .7), (.075, .075, .06), (180, 60, 66), 8)]
    bau('do_rumms', L)
    bau('do_arm', [ast((0, 0, 0), (0, .62, .06), .17, .13, R1, 9), ei((0, .72, .08), (.17, .16, .16), R2, 10), ast((0, .74, .1), (.05, 1.5, .34), .035, .018, WE, 6), ei((0, .74, .1), (.07, .07, .07), HO, 7)])
    # Kugelblitz: leuchtender Ball mit frechem Gesicht und fünf Zacken als Schopf
    B1, B2 = (255, 226, 92), (255, 250, 210)
    L = [ei((0, 0, 0), (.5, .5, .5), B1, 16), ei((0, .1, .1), (.42, .4, .42), B2, 14)] + augen(.17, .1, .46, .1) + mund(-.12, .47, .14, 'froh')
    for q in range(5):
        w = -.9 + q * .45; r = np.array((math.sin(w), math.cos(w), -.15)); k = np.array((math.cos(w), -math.sin(w), 0)); L += [ast(r * .42, r * .62 + k * .07, .1, .07, (255, 186, 60), 6), ast(r * .62 + k * .07, r * .86 - k * .05, .07, .015, (255, 186, 60), 6)]
    bau('do_kugel', L)
    # Ableiter: eine mannshohe Stimmgabel auf einem Wolkensockel
    L = [ei((0, .04, 0), (.62, .2, .6), (232, 236, 252), 12), ei((0, .2, 0), (.34, .16, .34), GD, 12), ast((0, .2, 0), (0, .95, 0), .1, .09, GO, 9), ei((0, 1.0, 0), (.15, .15, .15), GH, 9)]
    Q = [(0, 1.0), (-.2, 1.06), (-.33, 1.22), (-.36, 1.45), (-.36, 2.35)]
    for v in (1, -1): L += [ast((a[0] * v, a[1], 0), (b[0] * v, b[1], 0), .09, .09, GO, 8) for a, b in zip(Q, Q[1:])] + [ei((v * .36, 2.4, 0), (.13, .13, .13), GH, 9)]
    bau('do_gabel', L)
    # Ein Stück Blitz: Zacken von oben nach unten, eine Einheit hoch
    Z = [(0, 0), (.16, .22), (-.1, .36), (.14, .62), (-.12, .76), (0, 1)]
    bau('do_blitz', [ast((a[0], a[1], 0), (b[0], b[1], 0), .055, .055, B2, 5) for a, b in zip(Z, Z[1:])] + [ast((a[0], a[1], -.02), (b[0], b[1], -.02), .1, .1, B1, 5) for a, b in zip(Z, Z[1:])])
    # Note als Lampe am Tor, weiß, damit das Bild sie färben kann
    bau('do_note', [ei((-.12, 0, 0), (.3, .22, .16), WE, 13), ast((.13, .05, 0), (.13, 1.0, 0), .05, .05, WE, 7), ast((.13, 1.0, 0), (.42, .78, 0), .08, .06, WE, 7), ast((.42, .78, 0), (.44, .52, 0), .06, .02, WE, 7)])
    # Klaviertasten für die Notenbrücke: liegen quer, eine Einheit breit
    bau('do_taste', [kasten((0, -.14, 0), (.47, .14, .5), (250, 250, 255)), kasten((0, -.3, 0), (.43, .06, .47), (190, 186, 220))])
    bau('do_taste2', [kasten((0, 0, 0), (.28, .12, .5), (66, 54, 92)), kasten((0, .125, .02), (.22, .012, .44), (104, 90, 138))])


def hagel():
    """W-3: Hagelturm mit Gesicht, Luken mit Zielscheibe, Kanone, Hagelritter mit und ohne Panzer, Zugbrücke, Mauer, Hagelkorn und Graf Graupel. Vorderseite nach +z"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    I1, I2, I3, I4 = (206, 232, 252), (166, 204, 242), (124, 166, 220), (92, 122, 186)
    WE, DU, NA = (252, 252, 255), (52, 40, 66), (44, 38, 78)
    H1, H2, H3 = (178, 122, 78), (132, 88, 62), (214, 162, 104)
    BR, BD, BH, RO, GO, GD, GH = (232, 152, 84), (184, 108, 62), (255, 206, 140), (228, 84, 88), (255, 206, 92), (216, 150, 52), (255, 238, 170)
    def ring(m, R, d, f, n=16, achse='y', hoch=1.0):
        o = (lambda w: np.array((math.cos(w) * R, 0, math.sin(w) * R))) if achse == 'y' else (lambda w: np.array((math.cos(w) * R, math.sin(w) * R * hoch, 0)))
        return [tuple(x[:30] for x in ast(o(q * math.tau / n) + m, o((q + 1.06) * math.tau / n) + m, d, d, f, 5)) for q in range(n)]
    def rund(y0, y1, r0, r1, f, n=16):  # Mantel eines Turms, oben und unten offen
        P, N, C = [], [], []; k = [np.array((math.sin(w), 0, math.cos(w))) for w in (q * math.tau / n for q in range(n + 1))]; hoch = np.array((0, 1, 0))
        for a, b in zip(k, k[1:]):
            for e, m in ((a * r0 + hoch * y0, a), (b * r0 + hoch * y0, b), (b * r1 + hoch * y1, b), (a * r0 + hoch * y0, a), (b * r1 + hoch * y1, b), (a * r1 + hoch * y1, a)): P.append(e); N.append(m); C.append(tuple(f) + (255,))
        return P, N, C
    def platte(y, r, f, n=16):
        P, N, C = [], [], []; k = [np.array((math.sin(w) * r, y, math.cos(w) * r)) for w in (q * math.tau / n for q in range(n + 1))]
        for a, b in zip(k, k[1:]): P += [np.array((0, y, 0)), a, b]; N += [np.array((0, 1., 0))] * 3; C += [tuple(f) + (255,)] * 3
        return P, N, C
    # Hagelturm: dick, mit Zinnen und Schneehaube, der Mund steht offen. Hier kommt das Korn heraus
    def steine(r, y0, y1, reihen, saat, f, vorn=.75):
        z = np.random.default_rng(saat); L = []
        for q in range(reihen):
            y = y0 + (y1 - y0) * (q + .5) / reihen
            for k in range(9):
                w = k * math.tau / 9 + .35 * (q % 2)
                if math.cos(w) > vorn or z.random() < .45: continue
                L.append(kasten((math.sin(w) * r, y, math.cos(w) * r), (.24, .13, .05), f, w))
        return L
    def zinnen(r, y, n, f, weg=()): return [t for k in range(n) if k not in weg for w in [k * math.tau / n] for t in (kasten((math.sin(w) * r, y + .17, math.cos(w) * r), (.2, .2, .13), f, w), ei((math.sin(w) * r, y + .4, math.cos(w) * r), (.24, .1, .18), WE, 8))]
    def turmleib(weg=()):
        L = [rund(-1.6, .1, 1.0, 1.08, I4), rund(.1, 2.0, 1.02, .9, I2), rund(2.0, 2.3, .92, 1.12, I3), rund(2.3, 2.62, 1.14, 1.14, I1), platte(2.5, 1.1, I4)] + ring((0, 2.3, 0), 1.12, .06, WE) + ring((0, .1, 0), 1.06, .08, I1)
        return L + steine(.98, .2, 1.95, 4, 3, I3) + zinnen(1.06, 2.6, 8, I1, weg) + [ast((math.sin(w) * 1.1, 2.24, math.cos(w) * 1.1), (math.sin(w) * 1.1, 2.24 - l, math.cos(w) * 1.1), .06, .01, WE, 5) for w, l in ((-.9, .4), (-.5, .26), (.45, .3), (.8, .45), (1.3, .3), (-1.4, .34), (2.2, .4), (3.4, .4))]
    L = turmleib() + augen(.34, 1.62, .84, .19, 'böse') + [ei((0, .95, .82), (.5, .42, .26), I4, 14), ei((0, .95, .92), (.42, .34, .22), NA, 14)]
    L += [ast((0, 2.5, 0), (0, 3.9, 0), .05, .04, H2, 6), ei((0, 3.95, 0), (.09, .09, .09), GO, 8)]
    bau('hg_turm', L)
    bau('hg_fahne', [([np.array(q, float) for q in (e[0], e[1], e[2])] + [np.array(q, float) for q in (e[2], e[1], e[0])], [np.array((0, 0, 1.))] * 3 + [np.array((0, 0, -1.))] * 3, [f + (255,)] * 6) for e, f in ((((0, .3, 0), (0, -.3, 0), (.95, 0, .02)), RO), (((0, .14, .01), (0, -.14, .01), (.45, 0, .03)), WE))])
    Z = [[(-.5, 2.2), (-.34, 1.95), (-.5, 1.75), (-.3, 1.3)], [(.6, 2.1), (.44, 1.86), (.6, 1.4)], [(.1, 2.25), (.02, 2.02), (.16, 1.86)], [(-.62, .8), (-.5, .55), (-.66, .3)], [(.55, .7), (.42, .45), (.52, .2)]]
    def aussen(x, y): r = 1.0 - .055 * y + .05; return (x, y, math.sqrt(max(0, r * r - x * x)))
    bau('hg_riss', [ast(aussen(*a), aussen(*b), .045, .03, NA, 5) for z in Z for a, b in zip(z, z[1:])])
    # Luke: breiter Stumpf mit Tor. Offen sieht man die Zielscheibe
    L = [rund(-1.6, .1, 1.24, 1.3, I4), rund(.1, 1.9, 1.26, 1.2, I2), rund(1.9, 2.15, 1.22, 1.4, I3), rund(2.15, 2.4, 1.42, 1.42, I1), platte(2.3, 1.38, I4)] + ring((0, 2.15, 0), 1.4, .06, WE) + steine(1.24, .2, 1.8, 3, 7, I3, .55) + zinnen(1.32, 2.38, 9, I1)
    L += [ei((0, 1.0, .98), (.92, .92, .34), I4, 18), ei((0, 1.0, 1.1), (.8, .8, .3), NA, 18)] + ring((0, 1.0, 1.24), .86, .09, WE, 18, 'z')
    bau('hg_luke', L)
    bau('hg_ziel', [ei((0, 0, -.05 * k), (r, r, .08), f, 18) for k, (r, f) in enumerate(((.24, RO), (.42, WE), (.6, RO), (.77, GO)))])
    L = [kasten(((k - 1.5) * .4, 0, 0), (.185, .82 if k in (1, 2) else .62, .08), H1 if k % 2 else H3) for k in range(4)] + [kasten((0, v * .42, .08), (.78, .09, .05), I4) for v in (-1, 1)] + [ei((x * .6, v * .42, .14), (.06, .06, .05), WE, 7) for x in (-1, 0, 1) for v in (-1, 1)]
    bau('hg_klappe', L)
    # Kanone: Rohr mit Drehpunkt im Nullpunkt, Lafette mit zwei Rädern
    L = [ast((0, 0, -.7), (0, 0, .5), .46, .4, BR, 16), ast((0, 0, .5), (0, 0, 1.45), .4, .36, BR, 16), ei((0, 0, -.95), (.4, .4, .3), BD, 14), ei((0, 0, -1.28), (.15, .15, .15), GO, 10)]
    for z, r in ((-.55, .5), (.1, .47), (.75, .43)): L += ring((0, 0, z), r - .03, .06, BD, 16, 'z')
    L += ring((0, 0, 1.62), .4, .12, BH, 16, 'z') + [ei((0, 0, 1.68), (.34, .34, .1), NA, 14), ast((-.56, 0, 0), (.56, 0, 0), .12, .12, BD, 8)] + augen(.17, .42, .72, .13, 'froh')
    bau('hg_rohr', L)
    L = [kasten((v * .56, .42, -.25), (.09, .2, .85), H1) for v in (-1, 1)] + [kasten((v * .56, .72, -.02), (.1, .2, .24), H3) for v in (-1, 1)] + [kasten((0, .3, -.8), (.5, .1, .14), H2), kasten((0, .3, .35), (.5, .1, .14), H2), ast((-.8, .46, .1), (.8, .46, .1), .07, .07, H2, 7)]
    for v in (-1, 1): L += [t for t in [([np.array((v * .74 + p[2], p[1] + .46, p[0] + .1)) for p in P], [np.array((n[2], n[1], n[0])) for n in N], C) for P, N, C in ring((0, 0, 0), .44, .07, H2, 14, 'z')]] + [ast((v * .74, .46, .1), (v * .74, .46 + .42 * math.sin(w), .1 + .42 * math.cos(w)), .045, .045, H3, 5) for w in np.arange(0, 6.2, math.tau / 6)] + [ei((v * .8, .46, .1), (.1, .13, .13), GO, 9)]
    bau('hg_lafette', L)
    # Hagelkorn: ein dicker Klumpen mit Beulen und einem Ringel
    z = np.random.default_rng(4); L = [ei((0, 0, 0), (.46, .44, .46), I1, 14)]
    for k in range(13):
        d = z.normal(size=3); d /= np.linalg.norm(d); L.append(ei(d * .34, (.19, .18, .19), WE if k % 3 else I2, 8))
    bau('hg_korn', L)
    # Hagelritter: kugelrunder Panzer aus Eis, Topfhelm mit Sehschlitz und rotem Busch
    L = [ei((v * .26, .13, .06), (.2, .15, .28), I4, 10) for v in (-1, 1)] + [ast((v * .24, .2, 0), (v * .26, .5, 0), .15, .17, I3, 8) for v in (-1, 1)]
    L += [ei((0, .88, 0), (.62, .55, .54), I2, 16), ei((0, .98, .1), (.5, .42, .48), I1, 14)] + ring((0, .62, 0), .52, .08, I4, 16) + [ei((0, .95, .58), (.13, .13, .06), GO, 9)] + [ei((v * .62, 1.2, 0), (.27, .22, .27), I1, 10) for v in (-1, 1)] + [ast((v * .7, 1.32, 0), (v * .84, 1.58, 0), .08, .01, WE, 5) for v in (-1, 1)]
    L += [rund(1.3, 1.85, .42, .4, I1), ei((0, 1.84, 0), (.41, .24, .41), I1, 14), kasten((0, 1.62, .36), (.3, .075, .08), NA), kasten((0, 1.42, .4), (.05, .16, .05), I3)] + ring((0, 1.32, 0), .42, .06, I4, 14) + [ei((v * .13, 1.62, .44), (.065, .055, .03), (140, 255, 250), 8) for v in (-1, 1)]
    L += [ei((0, 2.12 + .07 * math.sin(k), -.12 - .11 * k), (.1, .19 - .02 * k, .12), RO, 8) for k in range(5)] + [ast((0, 1.98, 0), (0, 2.16, -.1), .08, .07, GO, 7)]
    bau('hg_ritter', L)
    bau('hg_arm', [ast((0, 0, 0), (0, .42, .06), .13, .12, I3, 8), ei((0, .52, .08), (.17, .17, .17), I1, 9)] + ring((0, .4, .05), .13, .04, WE, 8))
    # Ohne Panzer: ein dünner blauer Kerl in gestreifter Unterwäsche mit Zipfel am Kopf
    B1, B2 = (150, 176, 232), (190, 210, 248); S1, S2 = (255, 246, 236), (232, 104, 108)
    L = [ei((v * .17, .08, .07), (.13, .09, .2), B1, 8) for v in (-1, 1)] + [ast((v * .16, .1, 0), (v * .15, .48, 0), .08, .11, S1, 7) for v in (-1, 1)] + [t for v in (-1, 1) for t in ring((v * .155, .3, 0), .08, .035, S2, 8)]
    L += [ei((0, .56 + .13 * k, 0), (.31 - .012 * abs(k - 1), .1, .27), S2 if k % 2 else S1, 12) for k in range(5)] + [ast((v * .3, 1.02, 0), (v * .34, .66, .24), .065, .06, B1, 6) for v in (-1, 1)]
    L += [ei((0, 1.42, .02), (.36, .35, .34), B1, 14), ei((0, 1.36, .14), (.27, .25, .24), B2, 12)] + augen(.13, 1.46, .32, .1, wohin=(0, .15)) + mund(1.24, .37, .1, 'offen') + [ast((0, 1.74, 0), (.12, 1.98, -.06), .06, .02, B1, 6)] + [ei((v * .35, 1.42, 0), (.07, .1, .06), B1, 7) for v in (-1, 1)]
    bau('hg_nackt', L)
    # Zugbrücke: eine Einheit lang nach +z, Drehpunkt hinten. Mauerstück mit Zinnen
    L = [kasten((0, -.05, (k + .5) / 8), (.5, .05, .056), (H1, H3, H1, H2)[k % 4]) for k in range(8)] + [kasten((v * .47, .012, .5), (.03, .03, .5), I4) for v in (-1, 1)] + [kasten((v * .47, .03, (k + .5) / 4), (.036, .03, .03), I1) for v in (-1, 1) for k in range(4)]
    bau('hg_bruecke', L)
    L = [kasten((0, .1, 0), (1.1, 1.3, .42), I2), kasten((0, 1.46, 0), (1.16, .1, .5), I1)] + [kasten((x, 1.72, .28), (.24, .2, .14), I1) for x in (-.74, 0, .74)] + [ei((x, 1.94, .28), (.28, .1, .2), WE, 8) for x in (-.74, 0, .74)] + [kasten((x, y, .43), (.26, .13, .03), I3) for x, y in ((-.6, 1.1), (.2, .75), (.75, 1.15), (-.35, .35), (.6, .2), (-.8, -.1))]
    bau('hg_mauer', L)
    # Graf Graupel: vornehmes Hagelkorn mit Zylinder, Einglas, Schnurrbart und Schärpe
    L = [ei((0, .95, 0), (.78, .76, .7), I1, 18)] + [ei(np.array((0, .95, 0)) + np.array((x, y, zz)) * .62, (.22, .21, .2), WE if k % 2 else I2, 9) for k, (x, y, zz) in enumerate(((-1, .5, -.2), (1, .4, -.2), (-.9, -.6, .1), (.95, -.5, .1), (0, -1, .2), (-.5, .9, -.5), (.6, .8, -.5), (0, .2, -1.1), (-.8, 0, -.8), (.8, -.1, -.8)))]
    L += [ast((-.62, 1.28, .3), (.6, .5, .42), .1, .1, RO, 8), ei((.62, .48, .4), (.17, .17, .1), GO, 10)] + [ei((v * .26, .1, .08), (.2, .12, .28), NA, 9) for v in (-1, 1)] + augen(.24, 1.14, .6, .14) + ring((.24, 1.14, .74), .2, .03, GO, 12, 'z') + [ast((.44, 1.1, .7), (.62, .74, .56), .015, .015, GO, 4)]
    L += [ast((s * .04, .9, .74), (s * .34, .86, .7), .09, .07, DU, 7) for s in (-1, 1)] + [ast((s * .34, .86, .7), (s * .52, 1.0, .58), .07, .02, DU, 6) for s in (-1, 1)] + mund(.74, .72, .11, 'froh') + [ei((v2 * .48, .98, .56), (.12, .09, .06), (240, 150, 176), 8) for v2 in (-1, 1)]
    L += [ei((0, 1.66, -.02), (.62, .07, .56), NA, 16), rund(1.66, 2.3, .4, .44, NA), platte(2.3, .44, (70, 62, 112)), rund(1.7, 1.84, .415, .42, RO)]
    bau('hg_graf', L)
    bau('hg_grafarm', [ast((0, 0, 0), (0, .5, .06), .1, .09, I2, 8), ei((0, .6, .08), (.14, .14, .13), WE, 9)])
    # Die goldene Rüstung auf ihrem Ständer
    L = [ast((0, 0, 0), (0, .6, 0), .07, .07, H2, 7), ei((0, .03, 0), (.42, .07, .36), H1, 12), rund(.58, .78, .46, .33, GD), rund(.78, 1.3, .33, .5, GO), ei((0, 1.28, 0), (.5, .2, .36), GO, 14), ei((-.2, 1.14, .24), (.24, .19, .2), GH, 11), ei((.2, 1.14, .24), (.24, .19, .2), GH, 11)]
    L += ring((0, .78, 0), .34, .05, RO, 14) + ring((0, 1.47, 0), .2, .06, GD, 12) + [ast((0, .84, .36), (0, 1.3, .42), .03, .03, GD, 6), kasten((0, .78, .37), (.09, .07, .04), GH)] + [kasten((math.sin(w) * .4, .56, math.cos(w) * .4), (.09, .13, .03), GO, w) for w in np.arange(0, 6.2, math.tau / 8)]
    for v in (-1, 1): L += [ei((v * .56, 1.28, 0), (.22, .13, .22), GH, 10), ei((v * .6, 1.18, 0), (.2, .1, .2), GD, 10), ast((v * .6, 1.14, 0), (v * .66, .78, .06), .1, .08, GO, 8), ei((v * .67, .7, .08), (.11, .1, .11), GH, 8)]
    bau('hg_ruestung', L)


def vogelzug():
    """W-4: Gans mit Flügeln, Schal und Sattel, Ganter Gustav, Papierdrache mit Schleifen, Papierflieger und der goldene Helm. Vorderseite nach +z"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, G1, G2, G3, OR, DU = (255, 252, 246), (222, 214, 214), (176, 164, 172), (120, 108, 124), (250, 158, 62), (52, 40, 66)
    GO, GD, GH, RO = (255, 206, 92), (216, 150, 52), (255, 238, 170), (228, 84, 88)
    def dreieck(a, b, c, f, dick=.03):  # dünnes Blatt mit zwei Seiten
        a, b, c = (np.array(q, float) for q in (a, b, c)); n = np.cross(b - a, c - a); n = n / np.linalg.norm(n) * dick
        return [np.array(q) for q in (a + n, b + n, c + n, a - n, c - n, b - n)], [n / dick] * 3 + [-n / dick] * 3, [tuple(f) + (255,)] * 6
    # Fliegende Gans: von oben gesehen, langer Hals nach vorn, runder Po
    L = [ei((0, 0, -.12), (.46, .36, .74), G1, 16), ei((0, .12, -.2), (.4, .3, .62), G2, 14), ei((0, -.08, .2), (.38, .3, .48), WE, 13)]
    L += [ast((0, .06, .46), (0, .2, .98), .2, .13, WE, 10), ei((0, .24, 1.12), (.2, .19, .25), WE, 13), ei((0, .2, 1.36), (.1, .06, .16), OR, 9)] + [q for v in (-1, 1) for q in (ei((v * .15, .32, 1.18), (.055, .06, .06), DU, 7), ei((v * .14, .355, 1.2), (.02, .02, .02), WE, 5))]
    L += [ei((v * .13 * abs(v), .1, -.84 - .05 * (2 - abs(v))), (.11, .05, .26), G3 if v % 2 else WE, 8) for v in (-2, -1, 0, 1, 2)] + [ei((v * .14, -.24, -.62), (.07, .05, .2), OR, 7) for v in (-1, 1)]
    bau('vz_gans', L)
    # Ein Flügel, nach +x ausgebreitet, Gelenk im Nullpunkt
    L = [ei((.3, .02, .0), (.42, .09, .34), WE, 13), ei((.74, .02, -.04), (.42, .07, .29), WE, 13)]  # weich und hell, nur die Spitzen sind grau
    for q in range(6): x = .16 + q * .2; L.append(ei((x, -.02 - .006 * q, -.26 - .02 * q + .012 * q * q), (.135, .045, .3), G1 if q < 4 else G3, 9))
    bau('vz_fluegel', L)
    # Decke und Schal, weiß: Das Bild färbt sie in der Farbe des Reiters
    L = [ei((0, .2, -.14), (.41, .26, .36), WE, 13), ei((0, .13, .66), (.21, .19, .12), WE, 12), ast((.12, .16, .56), (.3, .2, .1), .075, .06, WE, 7), ast((.3, .2, .1), (.42, .16, -.42), .06, .04, WE, 7)]
    bau('vz_schal', L)
    # Gans im Stehen. Gustav ist runder, hat buschige Brauen, einen Bart und Tränensäcke
    def steht(alt):
        a, b = (WE, G1) if not alt else (G1, G2); d = 1.18 if alt else 1
        L = [ei((0, .62, -.1), (.46 * d, .42 * d, .62 * d), a, 16), ei((0, .55, .16), (.4 * d, .4 * d, .42 * d), WE, 13)] + [ei((v * .44 * d, .68, -.16), (.1, .26, .46), b, 11) for v in (-1, 1)] + [ast((v * .44 * d, .7, -.4), (v * .3, .78, -.88), .09, .03, G3, 7) for v in (-1, 1)]
        L += [ast((0, .8, .26), (0, 1.42, .38), .2, .14, WE, 10), ei((0, 1.58, .42), (.25, .24, .25), WE, 14), ei((0, 1.53, .7), (.14, .08, .16), OR, 10), ei((0, 1.47, .67), (.11, .04, .12), (222, 124, 48), 8)]
        L += [ast((v * .18, .3, 0), (v * .19, .06, .04), .06, .05, OR, 7) for v in (-1, 1)] + [ei((v * .2, .05, .16), (.16, .04, .2), OR, 9) for v in (-1, 1)] + [ei((0, .82, -.78), (.16, .12, .2), WE, 9)]
        L += augen(.115, 1.66, .6, .085, 'müde' if alt else '')
        if alt: L += [ast((v * .04, 1.8, .64), (v * .27, 1.78, .5), .055, .045, G3, 7) for v in (-1, 1)] + [ei((x, 1.36 - abs(x) * .5, .6), (.08, .13, .07), G2, 8) for x in (-.13, 0, .13)] + [ei((0, 1.8, .3), (.1, .1, .16), G2, 8)]
        return L
    bau('vz_steht', steht(False)); bau('vz_gustav', steht(True))
    # Papierdrache: steht aufrecht, Gesicht nach +z, vier Felder, Leisten, Fransen an den Seiten
    E = [(0, 1.15, 0), (.95, .2, 0), (0, -1.25, 0), (-.95, .2, 0)]; M = (0, .2, .1); F = [(250, 108, 96), (255, 212, 96), (250, 108, 96), (255, 212, 96)]
    L = [dreieck(M, E[q], E[(q + 1) % 4], F[q]) for q in range(4)] + [ast(E[q], E[(q + 1) % 4], .035, .035, (255, 246, 230), 5) for q in range(4)] + [ast(E[0], E[2], .03, .03, (170, 116, 74), 5), ast(E[1], E[3], .03, .03, (170, 116, 74), 5)]
    L += augen(.27, .32, .1, .19) + mund(-.12, .12, .24, 'froh') + [ei((v * .52, .06, .06), (.1, .07, .04), (255, 150, 150), 8) for v in (-1, 1)]
    L += [dreieck((v * .95, .2, 0), (v * 1.3, .2 + q * .16 + .06, .02), (v * 1.3, .2 + q * .16 - .06, .02), ((96, 190, 240), (120, 214, 140), (190, 140, 240))[q + 1]) for v in (-1, 1) for q in (-1, 0, 1)]
    bau('vz_drache', L)
    bau('vz_schleife', [t for v in (-1, 1) for t in (dreieck((0, 0, 0), (v * .42, .24, .02), (v * .42, -.24, .02), WE, .05),)] + [ei((0, 0, 0), (.11, .11, .09), GO, 8)])
    # Papierflieger: Knick in der Mitte, Spitze nach +z
    bau('vz_papier', [dreieck((0, .02, .75), (.5, .12, -.5), (.06, .02, -.5), WE), dreieck((0, .02, .75), (-.06, .02, -.5), (-.5, .12, -.5), (232, 238, 255)), dreieck((0, .02, .75), (.05, .02, -.5), (0, -.24, -.5), (200, 208, 240)), dreieck((0, .02, .75), (0, -.24, -.5), (-.05, .02, -.5), (200, 208, 240))])
    # Der goldene Helm mit zwei Gänseflügeln. Nullpunkt: Mitte des Kopfes
    L = [ei((0, .13, -.02), (.5, .46, .5), GO, 18), ei((0, .36, .04), (.3, .24, .32), GH, 13)] + [ast((math.sin(w) * .5, .02, math.cos(w) * .5), (math.sin(w + .42) * .5, .02, math.cos(w + .42) * .5), .06, .06, GD, 7) for w in np.arange(0, 6.2, math.tau / 16)]
    L += [ast((0, .1, .5), (0, .58, .1), .045, .045, GD, 7), ast((0, .58, .1), (0, .3, -.46), .045, .045, GD, 7), ei((0, .62, .02), (.09, .09, .09), RO, 9)] + [ei((v * .5, .12, 0), (.09, .13, .13), GD, 9) for v in (-1, 1)]
    for v in (-1, 1): L += [ast((v * .54, .12 + .05 * q, -.02), (v * (.72 + .05 * q), .24 + .17 * q, -.12 - .05 * q), .075, .035, (WE, GH, WE, GH)[q], 7) for q in range(4)]
    bau('vz_helm', L)


def winde():
    """W-5: die drei Winde, wach und schlafend, Windsack, Mast, Federkissen und Windhose. Vorderseite nach +z, unten ist y = 0"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, DU, RO, GO = (255, 252, 246), (52, 40, 66), (240, 96, 100), (255, 206, 92)
    def zu(x, y, z, r):  # schlafende Augen: zwei Bögen nach unten
        return [ast((s * x + q * r, y - .5 * r * math.cos(q * 1.35), z - abs(q) * r * .3), (s * x + u * r, y - .5 * r * math.cos(u * 1.35), z - abs(u) * r * .3), r * .2, r * .2, DU, 5) for s in (-1, 1) for q, u in ((-1, -.35), (-.35, .35), (.35, 1))]
    # Husch: klein, minzgrün, vom Rennen ganz nach hinten geweht
    M1, M2, M3 = (138, 226, 206), (196, 246, 232), (92, 190, 178)
    for name, wach in (('wi_husch', True), ('wi_husch_m', False)):
        L = [ei((0, .72, 0), (.56, .54, .56), M1, 16), ei((0, .6, .16), (.42, .36, .44), M2, 13), ei((0, .66, -.52), (.42, .4, .5), M1, 13), ei((.08, .58, -.98), (.28, .26, .42), M3, 11), ei((-.05, .54, -1.38), (.15, .14, .3), M2, 9)]
        L += [ast((v * .2, 1.14, .12), (v * .34, 1.38 + .1 * (v == 0), -.5), .13, .04, M2 if v else WE, 8) for v in (-1, 0, 1)] + [ast((v * .48, .62, .1), (v * .72, .56, -.42), .12, .05, M3, 8) for v in (-1, 1)]
        L += [ei((v * .36, .58, .42), (.12, .08, .08), (255, 176, 170), 8) for v in (-1, 1)] + (augen(.2, .86, .42, .16, '') + mund(.6, .55, .17, 'froh') if wach else zu(.2, .82, .53, .13) + [ei((0, .56, .56), (.06, .07, .05), DU, 7)])
        bau(name, L)
    # Pusta: rund, rosa, dicke Backen, Schlafmütze. Der Mund ist ein eigenes Teil
    P1, P2, P3 = (240, 168, 208), (255, 206, 226), (204, 122, 176)
    for name, wach in (('wi_pusta', True), ('wi_pusta_m', False)):
        L = [ei((0, .95, 0), (.98, .88, .88), P1, 18), ei((0, .74, .2), (.74, .6, .72), P2, 15)] + [ei((v * .58, .84, .56), (.36, .33, .32), (255, 186, 206), 13) for v in (-1, 1)] + [ei((v * .98, .8, .06), (.17, .24, .17), P3, 9) for v in (-1, 1)]
        L += [ei((v * .42, .1, .22), (.24, .12, .3), P3, 9) for v in (-1, 1)] + [ast((0, 1.68, -.08), (.4, 2.08, -.2), .46, .24, (112, 140, 226), 12), ast((.4, 2.08, -.2), (.82, 1.78, -.2), .22, .1, (112, 140, 226), 9), ei((.9, 1.64, -.2), (.15, .15, .15), WE, 9)]
        L += [ast((math.sin(q * .5236) * .56, 1.62, -.06 + math.cos(q * .5236) * .54), (math.sin(q * .5236 + .53) * .56, 1.62, -.06 + math.cos(q * .5236 + .53) * .54), .11, .11, WE, 7) for q in range(12)]
        L += augen(.27, 1.28, .68, .15, '') if wach else zu(.27, 1.24, .78, .14)
        bau(name, L)
    bau('wi_mund_zu', [ei((0, .84, .93), (.13, .1, .08), DU, 9), ei((0, .9, .95), (.16, .06, .08), P3, 9)])
    bau('wi_mund_auf', [ei((0, .82, .8), (.42, .4, .22), P3, 14), ei((0, .82, .9), (.35, .33, .16), (120, 40, 74), 13), ei((0, .66, .98), (.2, .1, .08), (240, 110, 130), 9)])
    # Wirbel: ein gelber Kreisel mit weißer Spirale
    G1, G2, G3 = (255, 208, 96), (255, 234, 164), (226, 156, 60)
    for name, wach in (('wi_wirbel', True), ('wi_wirbel_m', False)):
        L = [ei((0, y, 0), (r, .2, r), f, 15) for y, r, f in ((.12, .16, G3), (.32, .3, G1), (.54, .44, G3), (.78, .57, G1), (1.02, .66, G3))] + [ei((0, 1.34, 0), (.66, .5, .62), G1, 17), ei((0, 1.24, .16), (.5, .36, .48), G2, 13)]
        L += [ast((math.sin(q * .55) * r, y, math.cos(q * .55) * r), (math.sin(q * .55 + .55) * r2, y2, math.cos(q * .55 + .55) * r2), .055, .055, WE, 6) for q in range(22) for y, r, y2, r2 in ((.14 + q * .042, .2 + q * .0235, .14 + (q + 1) * .042, .2 + (q + 1) * .0235),)]
        L += [ast((0, 1.8, 0), (.16, 2.06, .02), .1, .05, G3, 7), ast((.16, 2.06, .02), (.02, 2.2, .04), .05, .03, G2, 6)] + [ast((v * .62, 1.2, 0), (v * .96, 1.32, .08), .11, .07, G3, 8) for v in (-1, 1)]
        L += augen(.22, 1.46, .5, .16, 'schwindlig') + mund(1.14, .62, .17, 'froh') if wach else zu(.22, 1.42, .6, .14) + [ei((0, 1.12, .64), (.06, .07, .05), DU, 7)]
        bau(name, L)
    # Windsack: Öffnung vorn bei z = 0 mit Reifen, hinten schmal, rot und weiß gestreift. Der Mast steht daneben
    N = 14; k = lambda q: 2 * math.pi * q / N; L = []
    S = [(0, .8), (-.42, .72), (-.84, .62), (-1.24, .5), (-1.6, .38), (-1.9, .3)]
    for s in range(5):
        (z0, r0), (z1, r1) = S[s], S[s + 1]; f = RO if s % 2 == 0 else WE
        for q in range(N):
            a, b = k(q), k(q + 1); V = [np.array((math.cos(u) * r, math.sin(u) * r, z)) for u, r, z in ((a, r0, z0), (b, r0, z0), (b, r1, z1), (a, r1, z1))]; n = [np.array((math.cos(u), math.sin(u), .2)) for u in (a, b, b, a)]
            for m, g in ((1, f), (-1, tuple(int(c * .72) for c in f))): L.append(([V[i] for i in ((0, 1, 2, 0, 2, 3) if m > 0 else (0, 2, 1, 0, 3, 2))], [n[i] * m for i in ((0, 1, 2, 0, 2, 3) if m > 0 else (0, 2, 1, 0, 3, 2))], [tuple(g) + (255,)] * 6))
    L += [ast((math.cos(k(q)) * .82, math.sin(k(q)) * .82, .02), (math.cos(k(q + 1)) * .82, math.sin(k(q + 1)) * .82, .02), .065, .065, GO, 6) for q in range(N)]
    bau('wi_sack', L)
    bau('wi_mast', [ast((0, 0, 0), (0, 2.5, 0), .1, .075, (176, 120, 78), 9), ei((0, 2.6, 0), (.15, .15, .15), GO, 9), ei((0, .06, 0), (.42, .13, .42), WE, 11), ei((.26, .05, .16), (.26, .1, .24), (226, 240, 255), 9)])
    # Federkissen
    B1 = (150, 196, 255); L = [ei((0, .2, 0), (.56, .2, .42), WE, 15)] + [ei((x * .44, .2, z * .32), (.16, .1, .14), WE, 8) for x in (-1, 1) for z in (-1, 1)] + [ei((x, .2, 0), (.045, .212, .43), B1, 11) for x in (-.24, 0, .24)]
    bau('wi_kissen', L)
    L = []
    for q in range(9): y, r = .1 + q * .24, .16 + q * .085; L += [ei((.1 * math.sin(q * 1.1), y, .1 * math.cos(q * 1.1)), (r, .13, r), ((172, 156, 220), (216, 206, 248), (146, 128, 200))[q % 3], 12)]
    waffen = []  # die goldenen Waffen im Buch: Schwert, Bogen und Stab als Strauß
    G4, GH, GD = (255, 206, 84), (255, 238, 160), (214, 142, 46)
    def lege(w, z, L2): return [ast((x0 * math.cos(w) + y0 * math.sin(w), y0 * math.cos(w) - x0 * math.sin(w), z), (x1 * math.cos(w) + y1 * math.sin(w), y1 * math.cos(w) - x1 * math.sin(w), z), r0, r1, f, 8) for x0, y0, x1, y1, r0, r1, f in L2]
    waffen += lege(0, .12, [(0, .1, 0, .5, .06, .06, GD), (-.34, .54, .34, .54, .075, .075, G4), (0, .56, 0, 1.7, .15, .11, GH), (0, 1.7, 0, 1.98, .11, .01, GH)]) + [ei((0, .08, .12), (.1, .1, .1), (240, 96, 100), 9)]
    waffen += lege(-.62, 0, [(.42 * math.cos(q * .3), 1.05 + .85 * math.sin(q * .3), .42 * math.cos(q * .3 + .3), 1.05 + .85 * math.sin(q * .3 + .3), .06, .06, G4) for q in range(-5, 5)] + [(.03, .2, .03, 1.9, .015, .015, (255, 252, 246))])
    waffen += lege(.62, 0, [(0, .1, 0, 1.6, .06, .05, GD)] + [(0, 1.8, .3 * math.sin(q * 1.2566), 1.8 + .3 * math.cos(q * 1.2566), .12, .015, G4) for q in range(5)])
    bau('wi_waffen', waffen)
    bau('wi_hose', L + [ei((.75, .5, .1), (.1, .06, .16), (126, 190, 110), 6), ei((-.5, 1.1, .5), (.14, .05, .09), (126, 190, 110), 6)])


def lohn():
    """Der Lohn für Level 51: Wolkenflügel (links und rechts am Rücken, Ansatz im Nullpunkt) und der Sockel für das Denkmal im Dorf"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, HB, GO, S1, S2, S3 = (255, 253, 248), (206, 226, 255), (255, 206, 92), (176, 182, 206), (206, 211, 230), (140, 146, 174)
    bau('lo_fluegel', [ei((.34 + .24 * k, .3 - .05 * k * k, -.05), (.27 - .02 * k, .2 - .015 * k, .1), WE, 10) for k in range(4)] + [ei((.3 + .23 * k, .08 - .06 * k, -.03), (.22, .2 - .02 * k, .09), HB if k % 2 else WE, 9) for k in range(4)] + [ei((.24 + .2 * k, -.12 - .02 * k, -.01), (.18, .17, .08), WE if k % 2 else HB, 9) for k in range(3)] + [kugel((.08, .06, 0), .1, GO, 1, 8)])
    def stufe(y, h, r, f, n=36):
        P, N, C = [], [], []
        for k in range(n):
            a, b = math.tau * k / n, math.tau * (k + 1) / n; p = [np.array((math.sin(w) * r * 1.35, z, math.cos(w) * r)) for w in (a, b) for z in (y, y + h)]; m = np.array((0, y + h, 0)); u = np.array((math.sin((a + b) / 2), 0, math.cos((a + b) / 2)))
            for t in ((p[0], p[2], p[3]), (p[0], p[3], p[1])): P += list(t); N += [u] * 3
            P += [m, p[1], p[3]]; N += [np.array((0, 1., 0))] * 3; C += [tuple(int(q * .86) for q in f) + (255,)] * 6 + [f + (255,)] * 3
        return (P, N, C)
    bau('lo_sockel', [stufe(0, .3, 1.5, S3), stufe(.3, .3, 1.28, S1), stufe(.6, .34, 1.06, S2)] + [ei((0, .78, 1.05), (.5, .15, .05), GO, 14)] + [kugel((math.sin(w) * 1.94, .36, math.cos(w) * 1.44), .1, GO, 1, 8) for w in (.8, 2.35, 3.93, 5.5)])

def nimbus():
    """W-6: Nimbus, der Himmelswal. Haut und Bauch als Boden, Blasloch, Pfropf, Kopf, Augen, Maul, Regenwolke, Urstaub, Boot, Tau. Vorderseite nach +z, unten ist y = 0"""
    def bau(name, L): P, N, C = (sum((list(x[i]) for x in L), []) for i in range(3)); teil_schreiben(name, np.array(P), np.array(N), np.zeros((len(P), 2)), np.array(C))
    WE, DU, GO = (255, 252, 246), (52, 40, 66), (255, 206, 92)
    B1, B2, B3, BA = (104, 146, 214), (142, 184, 238), (74, 110, 180), (232, 240, 255)
    def platte(name, hx, hz, farbe, unten):  # der Boden: ein flaches Oval mit runden Ecken, am Rand geht es hinab
        R = [.0, .12, .24, .36, .48, .6, .7, .8, .88, .94, 1., 1.05, 1.09, 1.12]; Y = [.02] * 10 + [-.02, -.35, -1.1, -2.6]; M = 72; q = []; f = []
        for r, y in zip(R, Y):
            for k in range(M):
                w = math.tau * k / M; c, si = math.cos(w), math.sin(w); g = (abs(c) ** 5 + abs(si) ** 5) ** -.2
                q.append(np.array((c * g * hx * r, y, si * g * hz * r))); f.append(farbe(q[-1][0], q[-1][2], r))
        P, N, C = [], [], []
        for a in range(len(R) - 1):
            for k in range(M):
                i = [a * M + k, a * M + (k + 1) % M, (a + 1) * M + (k + 1) % M, (a + 1) * M + k]
                for t in ((0, 1, 2), (0, 2, 3)):
                    v = [q[i[u]] for u in t]; n = np.cross(v[1] - v[0], v[2] - v[0]); l = np.linalg.norm(n)
                    if l < 1e-9: continue
                    n = n / l
                    if n[1] < 0: v = [v[0], v[2], v[1]]; t = (t[0], t[2], t[1]); n = -n
                    P += v; N += [np.array((0, 1., 0)) if a < 9 else n] * 3; C += [tuple(int(z) for z in f[i[u]]) + (255,) for u in t]
        return [(P, N, C)]
    def misch(a, b, u): u = max(0., min(1., u)); return tuple(a[k] + (b[k] - a[k]) * u for k in range(3))
    z = np.random.default_rng(6); FL = [(z.uniform(-13, 13), z.uniform(-10, 10), z.uniform(.7, 1.9)) for _ in range(26)]
    def haut(x, y, r):
        f = misch((112, 154, 220), (94, 136, 206), .5 + .5 * math.sin(y * 1.9 + .6 * math.sin(x * .5)))
        for a, b, g in FL: f = misch(f, (164, 200, 246), .75 * (1 - ((x - a) ** 2 + (y - b) ** 2) / g ** 2))
        return misch(f, B3, (r - .9) * 5)
    def innen(x, y, r):
        f = misch((196, 104, 142), (172, 82, 128), .5 + .5 * math.sin(x * 1.5 + .8 * math.sin(y * .7)))
        for a, b, g in FL: f = misch(f, (222, 134, 164), .55 * (1 - ((x - a) ** 2 + (y - b) ** 2) / g ** 2))
        return misch(f, (112, 48, 92), (r - .85) * 5)
    bau('ni_haut', platte('ni_haut', 14.6, 11.6, haut, 0)); bau('ni_bauch', platte('ni_bauch', 14.6, 11.6, innen, 0))
    ring = lambda r, y, d, f, n=18: [ast((math.sin(math.tau * q / n) * r, y, math.cos(math.tau * q / n) * r), (math.sin(math.tau * (q + 1) / n) * r, y, math.cos(math.tau * (q + 1) / n) * r), d, d, f, 7) for q in range(n)]
    bau('ni_blas', ring(1.75, .12, .3, B2) + ring(1.42, .3, .17, B3) + [ei((0, .02, 0), (1.5, .1, 1.5), (44, 34, 74), 16)])
    # Der Pfropf: ein grummeliger Staubklumpen, steckt im Blasloch
    S1, S2, S3 = (150, 132, 172), (182, 166, 204), (118, 100, 146)
    bau('ni_pfropf', [ei((0, .95, 0), (1.2, 1.15, 1.2), S1, 18)] + [ei((math.sin(w) * r, y, math.cos(w) * r), (g, g * .92, g), f, 11) for w, r, y, g, f in ((.9, .8, 1.5, .55, S2), (2.4, .85, 1.2, .6, S3), (3.9, .8, 1.6, .5, S2), (5.3, .85, 1.35, .58, S3), (0, .1, 2.05, .5, S2), (1.6, .95, .55, .5, S3), (4.7, .95, .6, .52, S2), (3.1, .9, .6, .55, S1))]
        + augen(.42, 1.3, 1., .27, 'böse') + mund(.72, 1.16, .36, 'böse'))
    # Der Kopf, das Maul liegt offen (dunkler Schlund) hinter einem Lippenpaar
    K = [ei((0, 2.7, -2.4), (3.7, 2.9, 3.6), B1, 26), ei((0, 1.05, -1.9), (3.4, 1.35, 3.3), BA, 22), ei((0, 4.4, -2.9), (2.6, 1.5, 2.7), B2, 18)]
    K += [ei((v * 3.35, 1.5, -2.6), (.9, .35, 1.5), B3, 12) for v in (-1, 1)] + [ei((v * 2.05, 2.55, .5), (.42, .28, .18), (255, 176, 186), 10) for v in (-1, 1)]
    K += [ast((x, .5 + .28 * abs(x) / 3, 1.2 - .1 * x * x), (x * 1.02, -.1, .2 - .1 * x * x), .07, .05, (190, 206, 240), 6) for x in (-2, -1.2, -.4, .4, 1.2, 2)]
    K += [ei((x, 4.7 + .2 * (x == 0), -1.2 - .5 * abs(x)), (g, g * .5, g), (176, 208, 250), 9) for x, g in ((-1.1, .4), (0, .28), (1.3, .33))]
    bau('ni_kopf', K)
    bau('ni_auge', augen(1.72, 3.5, .52, .52, '')); bau('ni_auge_wirr', augen(1.72, 3.5, .52, .56, 'schwindlig')); bau('ni_auge_froh', augen(1.72, 3.4, .92, .6, 'froh')); bau('ni_auge_eng', augen(1.72, 3.5, .52, .5, 'müde'))
    bau('ni_maul_zu', [ast((x, 1.72 + .13 * abs(x) ** 1.4, 1.26 - .11 * x * x), (x + .5, 1.72 + .13 * abs(x + .5) ** 1.4, 1.26 - .11 * (x + .5) ** 2), .1, .1, (58, 64, 120), 7) for x in np.arange(-2.25, 2.2, .5)])
    bau('ni_maul_auf', [ei((0, 1.5, .8), (2.35, 1.4, .62), B2, 20), ei((0, 1.5, 1.02), (2.08, 1.18, .55), (92, 30, 66), 18), ei((0, .82, 1.3), (1.25, .38, .4), (240, 112, 138), 13), ei((0, 1.6, 1.4), (1.2, .62, .24), (58, 18, 48), 14)])
    bau('ni_schwanz', [ast((0, 0, 0), (0, 1.9, -.5), 1.0, .55, B1, 12)] + [ei((v * 1.35, 2.75, -.7), (1.55, .75, .32), B1, 14) for v in (-1, 1)] + [ei((v * 2.35, 3.15, -.75), (.75, .5, .22), B2, 11) for v in (-1, 1)] + [ei((0, 2.3, -.5), (.8, .7, .42), B2, 11)])
    bau('ni_flosse', [ei((0, 0, 1.9), (1.15, .26, 2.5), B1, 16), ei((0, .1, 2.1), (.8, .22, 1.9), B2, 13), ei((.1, 0, 4.1), (.6, .18, .9), B3, 11)])
    # Regenwolke: guckt freundlich, tropft
    G1, G2, G3 = (150, 176, 224), (192, 212, 246), (112, 138, 196)
    bau('ni_regen', [ei((0, .42, 0), (.6, .36, .4), G1, 14)] + [ei((x, y, q), (r, r * .9, r), f, 11) for x, y, q, r, f in ((-.42, .38, .02, .27, G1), (.44, .4, 0, .28, G3), (-.16, .66, 0, .3, G2), (.22, .62, -.02, .27, G2), (0, .3, .2, .3, G1))]
        + augen(.15, .46, .43, .075, '') + mund(.3, .5, .1, 'froh') + [ei((x, .02, q), (.05, .1, .05), (96, 176, 250), 7) for x, q in ((-.3, .1), (0, .18), (.3, .06))])
    # Der Urstaub: ein Klumpen mit vielen Augen
    U1, U2, U3 = (104, 78, 150), (138, 108, 188), (74, 52, 114)
    L = [ei((0, 1.4, 0), (1.75, 1.6, 1.55), U1, 22)] + [ei((math.sin(w) * r, y, math.cos(w) * r), (g, g * .9, g), f, 12) for w, r, y, g, f in ((1.4, 1.35, .7, .8, U3), (4.9, 1.35, .75, .85, U3), (3.1, 1.2, .8, .9, U3), (1.1, .9, 2.4, .7, U2), (5.1, .95, 2.3, .75, U2), (2.9, .8, 2.3, .8, U1), (0, .1, 2.9, .55, U2), (.2, 1.25, .5, .7, U1))]
    for x, y, q, r in ((-.72, 1.75, 1.3, .36), (.62, 1.95, 1.25, .44), (-.12, 2.45, 1.05, .28), (.05, 1.45, 1.5, .25), (-1.3, 1.1, 1.0, .24), (1.25, 1.2, 1.0, .27), (-.95, 2.55, .75, .2)):
        L += [ei((x, y, q), (r, r * 1.05, r * .7), (255, 255, 246), 11), ei((x, y, q + r * .52), (r * .5, r * .56, r * .32), DU, 8), kugel((x - r * .2, y + r * .26, q + r * .78), r * .17, WE, 1, 5)]
    bau('ni_urstaub', L + mund(.82, 1.62, .62, 'böse') + [ei((v * .3, .86, 1.6), (.09, .15, .06), WE, 6) for v in (-1, 1)])
    bau('ni_rippe', [ast((0, 0, 0), (0, 2.3, -.5), .34, .32, (255, 224, 226), 9), ast((0, 2.3, -.5), (0, 4.6, -.1), .32, .28, (250, 210, 216), 9), ast((0, 4.6, -.1), (0, 6.4, 1.2), .28, .2, (244, 196, 206), 9), ei((0, .1, 0), (.62, .3, .6), (206, 116, 150), 10)])
    # Ein verschlucktes Ruderboot, fährt nach +z
    H1, H2, H3 = (196, 128, 78), (228, 168, 108), (140, 88, 58)
    bau('ni_boot', [ei((0, .36, 0), (.86, .42, 1.5), H1, 16), ei((0, .62, 0), (.68, .22, 1.24), H3, 14)] + [ast((v * .84, .62, -.7), (v * .84, .62, .7), .08, .08, H2, 7) for v in (-1, 1)] + [ast((v * .84, .62, .7), (0, .74, 1.62), .08, .08, H2, 7) for v in (-1, 1)] + [ast((v * .84, .62, -.7), (0, .7, -1.55), .08, .08, H2, 7) for v in (-1, 1)]
        + [ast((-.7, .66, q), (.7, .66, q), .1, .1, H2, 7) for q in (-.45, .4)] + [ast((0, .7, .1), (.06, 2.1, .1), .06, .05, H3, 7), ast((.06, 2.05, .1), (.06, 1.5, -.75), .035, .035, WE, 5)] + [ei((.06, 1.72, -.32), (.05, .3, .36), (240, 96, 100), 9)])
    bau('ni_schwall', [ei((x, .42 + .1 * math.sin(x * 3), 0), (.55, .7, .62), ((120, 196, 250), (168, 222, 255))[int(abs(x * 2)) % 2], 11) for x in (-1.6, -.8, 0, .8, 1.6)] + [ei((x, 1.0 + .08 * math.cos(x * 4), .22), (.36, .24, .3), WE, 9) for x in (-1.7, -1, -.3, .4, 1.1, 1.7)])
    # Tau zum Festhalten: Pflock mit goldenem Knauf und aufgerolltem Seil
    T1, T2 = (232, 190, 120), (206, 156, 90)
    bau('ni_tau', [ast((0, 0, 0), (0, .95, 0), .2, .15, (170, 112, 74), 9), ei((0, 1.05, 0), (.24, .22, .24), GO, 11)] + ring(.52, .09, .1, T1, 14) + ring(.44, .25, .1, T2, 14) + ring(.24, .62, .075, T1, 10) + [ast((.2, .62, .1), (.5, .3, .25), .06, .06, T2, 6)])
    # Ganz Nimbus fürs Buch, schwimmt nach +z
    G = [ei((0, 1.5, 0), (1.5, 1.3, 2.5), B1, 22), ei((0, 1.02, .15), (1.32, 1.0, 2.3), BA, 18), ei((0, 1.7, -2.3), (.6, .55, 1.0), B1, 13), ei((0, 2.72, .3), (.34, .12, .34), B3, 9)] + [ei((v * .85, 2.0, -3.3), (.85, .16, .5), B2, 11) for v in (-1, 1)] + [ei((v * 1.6, .75, .4), (.75, .14, .5), B3, 11) for v in (-1, 1)]
    G += [ei((x, 2.55 - .1 * abs(x) * 2, q), (g, g * .4, g), (176, 208, 250), 8) for x, q, g in ((-.5, -.6, .24), (.4, -1, .2), (.1, 1.1, .18))] + mund(1.15, 2.42, .5, 'froh', (58, 64, 120)) + [ei((v * .95, 1.35, 2.0), (.24, .15, .12), (255, 176, 186), 8) for v in (-1, 1)]
    bau('ni_ganz', G + augen(.62, 1.75, 2.14, .24, '')); bau('ni_ganz_m', G + augen(.62, 1.75, 2.22, .26, 'froh'))


if __name__ == '__main__':
    os.makedirs(ZIEL, exist_ok=True)
    helden()
    knochlinge(); meister()
    for t in ('barrel_large', 'crates_stacked', 'pillar_decorated', 'banner_patternA_blue', 'wall_gated', 'bottle_A_brown'): g = bauteil(t)
    for t in ('chest', 'chest_gold'): truhe(t)
    g.bild().save(f'{ZIEL}/burg.png'); natur(); burg(); levelteile(); wesen(); schleime(); baelle(); bruch(); geraete(); fahrt(); schnee(); licht(); rollen(); schlacht(); fussball(); wuermchen(); drehscheibe(); klassiker(); kueche(); strand(); tiefe(); turm(); kanonen(); einsiedler(); glut(); drache(); koenig(); portal(); wilde(); jux(); wueste(); basar(); grosse(); turnier(); klapper(); garten(); orgel(); wachen(); hof(); schanze(); yeti(); ritt(); wald(); riesen(); bande(); pfahl(); zauberkugel(); dorf(); bodenbilder(); weltzeichen(); buchseite(); staub(); zeichen(); symbole(); edelsteine(); pyramide(); rassel(); sumpf(); nebel(); haus(); quaken(); grossmaul(); hoehle(); pilzgarten(); grube(); pst(); granit(); wolken(); donner(); hagel(); vogelzug(); winde(); nimbus(); lohn(); ruestkammer(); sturm()
