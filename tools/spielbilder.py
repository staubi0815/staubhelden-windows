#!/usr/bin/env python3
"""Baut assets/fertig/spiele.png für die Auswahl der Minispiele.
Vorher: tools/bauen.sh pc && tools/bauen.sh zeige spielbilder (macht ausgabe/spiel-NN.png, NN ist die Nummer in SA)."""
import glob, re
from PIL import Image

B, H, SPALTEN = 384, 216, 4
bilder = {int(re.search(r'spiel-(\d+)\.png', p)[1]): p for p in glob.glob('ausgabe/spiel-[0-9][0-9].png')}
# Ausschnitt je Spiel: Mitte und Breite im Bild mit 1280 x 720. Ohne Eintrag die Mitte
WO = {56: (640, 300, 1000), 55: (600, 270, 920), 1: (600, 300, 1000), 2: (640, 330, 900), 3: (560, 330, 1100), 4: (560, 260, 860), 5: (640, 370, 1000), 6: (620, 300, 800),
      7: (500, 280, 860), 8: (800, 300, 960), 9: (400, 230, 760), 10: (560, 300, 860), 11: (600, 330, 760), 12: (640, 360, 900),
      13: (640, 300, 860), 14: (860, 330, 760), 15: (640, 330, 900), 16: (640, 370, 860), 17: (620, 330, 900),
      50: (610, 300, 760), 45: (420, 300, 840), 18: (640, 330, 900), 19: (640, 400, 1000), 20: (600, 320, 1000), 21: (640, 330, 1000), 22: (640, 330, 1000), 23: (640, 370, 860), 24: (640, 330, 900), 25: (640, 340, 1000), 26: (640, 300, 1060), 27: (640, 340, 1000), 28: (640, 360, 1000), 29: (640, 360, 1000), 30: (640, 360, 1000), **{n: (640, 360, 1040) for n in range(31, 44)}}
blatt = Image.new('RGB', (B * SPALTEN, H * ((max(bilder) + SPALTEN - 1) // SPALTEN)), (40, 30, 62))
for nr, p in sorted(bilder.items()):
    x, y, b = WO.get(nr, (640, 380, 900))
    h = b * 9 / 16
    x, y = min(max(x, b / 2), 1280 - b / 2), min(max(y, h / 2), 720 - h / 2)
    im = Image.open(p).convert('RGB').resize((B, H), Image.LANCZOS, (x - b / 2, y - h / 2, x + b / 2, y + h / 2))
    blatt.paste(im, ((nr - 1) % SPALTEN * B, (nr - 1) // SPALTEN * H))
blatt.save('assets/fertig/spiele.png', optimize=True)  # volle Farben: 256 reichen bei so vielen bunten Bildern nicht
print(len(bilder), 'Bilder', blatt.size)

# Die sechs Runden der Arena. Vorher: tools/bauen.sh zeige arena 1 (macht ausgabe/runde-1..6.png)
R = {1: (600, 330, 900), 2: (640, 380, 1000), 3: (540, 330, 960), 4: (760, 330, 1000), 5: (560, 380, 960), 6: (660, 380, 1040)}
blatt = Image.new('RGB', (B * 3, H * 2))
for nr, (x, y, b) in R.items():
    h = b * 9 / 16
    x, y = min(max(x, b / 2), 1280 - b / 2), min(max(y, h / 2), 720 - h / 2)
    im = Image.open(f'ausgabe/runde-{nr}.png').convert('RGB').resize((B, H), Image.LANCZOS, (x - b / 2, y - h / 2, x + b / 2, y + h / 2))
    blatt.paste(im, ((nr - 1) % 3 * B, (nr - 1) // 3 * H))
blatt.save('assets/fertig/runden.png', optimize=True)
