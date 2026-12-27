#!/usr/bin/env python3
"""Baut assets/fertig/kleider.png für „Erfolge", Seite „Kostüme".
Vorher: tools/bauen.sh pc && tools/bauen.sh zeige wesen (macht ausgabe/w-kleid-1..10.png)."""
from PIL import Image

B, H = 238, 180
blatt = Image.new('RGB', (B * 5, H * 2))
for k in range(10):
    im = Image.open(f'ausgabe/w-kleid-{k + 1}.png').convert('RGB'); f = im.width / 1280  # Mitte des Bildes, Figur ganz
    im = im.resize((B, H), Image.LANCZOS, tuple(q * f for q in (640 - 400, 40, 640 + 400, 40 + 605)))
    blatt.paste(im, (k % 5 * B, k // 5 * H))
blatt.save('assets/fertig/kleider.png', optimize=True)
