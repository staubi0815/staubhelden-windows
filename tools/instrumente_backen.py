#!/usr/bin/env python3
"""Baut assets/fertig/instrumente.bin aus freien Aufnahmen (alle CC0, siehe assets/HERKUNFT.md).

Aufruf: python3 tools/instrumente_backen.py <Ordner für geladene Dateien> [Name ...]
Lädt fehlende Aufnahmen, schneidet Stille ab, stimmt sie nach, formt den Klang für kleine Lautsprecher und packt alles
in eine Datei: "HVLI", Anzahl, dann je Aufnahme Name (8 Zeichen), Tonhöhe (MIDI, bei Trommeln 1 laut / 0 leise),
Länge und 16-Bit-Werte mit 32 kHz. Braucht numpy und ffmpeg."""
import hashlib, os, struct, subprocess, sys, urllib.parse, urllib.request
import numpy as np

HZ = 32000
ROH = "https://raw.githubusercontent.com/"
VSCO, VCSL = "sgossner/VSCO-2-CE/master/", "sgossner/VCSL/master/"
SWIRL = "sfzinstruments/karoryfer.swirly-drums/main/Samples/"
BASS = "freepats/electric-bass-YR/main/samples/finger/"
BLAU = "sfzinstruments/karoryfer.black-and-blue-basses/main/Samples/darkblack/stac/"
LATELY = "freepats/lately-bass/main/samples/"
DIST = "freepats/electric-guitar-FSBS-dist2/main/samples/bridge/"
GRUEN = "sfzinstruments/karoryfer.black-and-green-guitars/main/Samples/green/stac/"
AKK = "freepats/button-accordion-HN/main/"
BANJO = "sfzinstruments/ganjo/main/Common/"
WELT = "freepats/world-percussion/main/samples/"
KOERPER = "sfzinstruments/body_percussion/main/Samples/body/"
KLASSE = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}


def laden(ordner, pfad):
    ziel = os.path.join(ordner, hashlib.sha1(pfad.encode()).hexdigest()[:16] + os.path.splitext(pfad)[1])
    if not os.path.exists(ziel):
        with urllib.request.urlopen(ROH + urllib.parse.quote(pfad), timeout=60) as q:
            d = q.read()
        with open(ziel + ".neu", "wb") as f:
            f.write(d)
        os.rename(ziel + ".neu", ziel)
    r = subprocess.run(["ffmpeg", "-v", "error", "-i", ziel, "-ac", "1", "-ar", str(HZ), "-f", "f32le", "-"],
                       capture_output=True, check=True).stdout
    return np.frombuffer(r, np.float32).astype(np.float64)


def filt(x, punkte):
    """Klangregler. punkte: ("tief"|"hoch"|"glocke"|"hp"|"tp", Frequenz, dB oder Steilheit). Ohne Vorklingen."""
    n = 1 << int(np.ceil(np.log2(len(x) + 4096)))
    f = np.fft.rfftfreq(n, 1 / HZ)
    o = np.log2(np.maximum(f, 5))
    db = np.zeros_like(f)
    for art, fr, w in punkte:
        d = o - np.log2(fr)
        if art == "tief": db += w / (1 + np.exp(4 * d))
        if art == "hoch": db += w / (1 + np.exp(-4 * d))
        if art == "glocke": db += w * np.exp(-(d / .6) ** 2)
        if art == "hp": db -= 10 * w * np.log10(1 + 2. ** (-2 * d))
        if art == "tp": db -= 10 * w * np.log10(1 + 2. ** (2 * d))
    # kleinste Phase über das Cepstrum
    ce = np.fft.irfft(np.maximum(db, -120) * np.log(10) / 20, n)
    ce[1:n // 2] *= 2
    ce[n // 2 + 1:] = 0
    return np.fft.irfft(np.fft.rfft(x, n) * np.exp(np.fft.rfft(ce)), n)[:len(x)]


def druck(x, verh=4., schwelle=.25, anteil=.4, an=.012, aus=.1):
    """Leise Teile anheben, den Anschlag stehen lassen (paralleles Verdichten)."""
    b = 32
    h = np.abs(np.pad(x, (0, -len(x) % b))).reshape(-1, b).max(1)
    e, r = 0., np.empty(len(h))
    ka, kr = 1 - np.exp(-b / HZ / an), 1 - np.exp(-b / HZ / aus)
    for i, v in enumerate(h):
        e += (v - e) * (ka if v > e else kr)
        r[i] = (max(e, schwelle) / schwelle) ** (1 / verh - 1)
    g = np.interp(np.arange(len(x)), np.arange(len(h)) * b, r)
    y = x * g
    return x * (1 - anteil) + y * anteil * (np.abs(x).max() / max(1e-9, np.abs(y).max())) * 1.6


def anschlag(x, db, ms=10):
    t = np.arange(len(x)) / HZ * 1000
    return x * (1 + (10 ** (db / 20) - 1) * np.exp(-(t / ms) ** 2))


def zerre(x, k):
    return np.tanh(x / np.abs(x).max() * k)


def schneide(x, db):
    m = np.abs(x).max()
    i = int(np.argmax(np.abs(x) > m * 10 ** (db / 20)))
    return x[max(0, i - int(.0015 * HZ)):]


def tonhoehe(x, klasse):
    """Misst die Grundfrequenz und liefert die Tonhöhe in MIDI. klasse: erwartete Tonklasse aus dem Dateinamen."""
    s = x[int(.04 * HZ):int(.04 * HZ) + 8192]
    if len(s) < 8192: s = np.pad(x[:8192], (0, max(0, 8192 - len(x))))
    s = s * np.hanning(8192)
    sp = np.fft.rfft(s, 32768)
    a = np.fft.irfft(np.abs(sp) ** 1.2)[:2048]
    a = a / a[0]
    best = (-9, 0)
    for m in range(24, 109):
        if klasse is not None and (m - klasse) % 12: continue
        for c in np.arange(-.6, .61, .05):
            p = HZ / (440 * 2 ** ((m + c - 69) / 12))
            if p >= 2000: continue
            w = np.mean([np.interp(p * k, np.arange(2048), a) for k in range(1, 4) if p * k < 2046])
            # Halbe Perioden dürfen nicht passen, sonst ist es die Oktave darüber
            h = np.interp(p / 2, np.arange(2048), a)
            w -= .6 * max(0, h)
            if w > best[0]: best = (w, m + c)
    return best[1]


def klassevon(name):
    n = name.lower()
    k = KLASSE[n[0]] + (1 if n[1:2] == "#" else -1 if n[1:2] == "b" and len(n) > 2 else 0)
    return k % 12


def toene(muster, namen):
    return [(muster.replace("*", n), n) for n in namen.split()]


# Name: (Aufnahmen, Länge in s, Schnittschwelle in dB, Klang)
def ton(quellen, lang, ab=-34, form=None): return ("ton", quellen, lang, ab, form)
def trom(laut, leise, lang, form=None, ab=-34): return ("trommel", laut, leise, lang, ab, form)


def f_bass(x):
    x = filt(x, [("hp", 38, 2), ("tief", 90, 2)])
    o = filt(zerre(filt(x, [("hp", 150, 1)]), 3.5), [("hp", 220, 1), ("tp", 2600, 1.5)])
    return anschlag(x / np.abs(x).max() + .38 * o, 3, 12)


def f_kick(x):
    t = np.arange(len(x)) / HZ
    ph = 2 * np.pi * np.cumsum(52 + 95 * np.exp(-t * 38)) / HZ
    x = filt(x, [("glocke", 75, 5), ("glocke", 350, -7), ("glocke", 3200, 8), ("tp", 9000, 1)])
    x = x / np.abs(x).max() + .75 * np.sin(ph) * np.exp(-t * 13)
    return np.tanh(anschlag(x, 3, 6) * 1.5) * np.exp(-np.maximum(0, t - .12) * 16)


def f_snare(x): return np.tanh(druck(anschlag(filt(x, [("hp", 110, 1), ("glocke", 210, 3), ("glocke", 4200, 5)]), 4, 9)) * 1.3)
def f_leise(x): return filt(x, [("hp", 160, 1), ("glocke", 3500, 3)])
def f_hut(x): return filt(x, [("hp", 420, 1.5), ("hoch", 7000, 3)])
def f_tom(x): return np.tanh(druck(anschlag(filt(x, [("hp", 60, 1), ("glocke", 120, 3), ("glocke", 420, -4), ("glocke", 3500, 5)]), 4)) * 1.3)
def f_hand(x): return druck(anschlag(filt(x, [("hp", 80, 1), ("glocke", 3000, 4)]), 3))
def f_blech(x): return filt(x, [("hp", 110, 1), ("glocke", 2600, 4), ("hoch", 6000, 2)])
def f_streich(x): return filt(x, [("hp", 160, 1), ("glocke", 3000, 3), ("hoch", 6000, 2)])
def f_kurz(x): return anschlag(f_streich(x), 4, 14)
def f_solo(x): return filt(x, [("hp", 170, 1), ("glocke", 2400, 2), ("tp", 10000, 1)])
def f_hell(x): return anschlag(filt(x, [("hp", 150, 1), ("glocke", 3000, 3)]), 2)
def f_glock(x): return filt(x, [("hp", 300, 1), ("hoch", 7000, -4)])
def f_kraft(x): return filt(zerre(x, 2.5), [("hp", 100, 1.5), ("glocke", 700, 2), ("glocke", 2400, 3), ("tp", 5200, 2)])
def f_chug(x): return filt(zerre(filt(x, [("hp", 90, 1)]), 9), [("hp", 110, 1.5), ("glocke", 160, 3), ("glocke", 1800, 3), ("tp", 4800, 2)])


def r(m, *n): return [m.replace("*", str(i)) for i in n]


INSTRUMENTE = {
    # --- Schlagzeug
    "kick": trom([(SWIRL + f"marching_kick/marching_kick_vl17_rr{i}_beater.wav") for i in (1, 2)],
                 [SWIRL + "marching_kick/marching_kick_vl9_rr1_beater.wav"], .3, f_kick),
    "snare": trom([[SWIRL + f"snare_main/snare_hit_vl11_rr{i}_{s}.wav" for s in ("top", "btm")] for i in (1, 2, 3)],
                  [[SWIRL + f"snare_main/snare_hit_vl3_rr{i}_{s}.wav" for s in ("top", "btm")] for i in (1, 2, 3)], .32,
                  f_snare),
    "hut": trom(r(SWIRL + "hat_tight/hh_tight_vl8_rr*.wav", 1, 2, 3), r(SWIRL + "hat_tight/hh_tight_vl4_rr*.wav", 1, 2),
                .16, f_hut),
    "hutauf": trom(r(SWIRL + "hat_open/hh_open_vl9_rr*.wav", 1, 2), [], .5, f_hut),
    "ride": trom(r(SWIRL + "ride/ride_vl10_rr*.wav", 1, 2), r(SWIRL + "ride/ride_vl4_rr*.wav", 1), .9, f_hut),
    "crash": trom(r(SWIRL + "crash/crash_vl10_rr*.wav", 1, 2), [], 2.0, f_hut),
    "tomh": trom(r(SWIRL + "tom_vhi/tom_vhi_vl8_rr*.wav", 1, 2), [], .4, f_tom),
    "tomm": trom(r(SWIRL + "tom_xmed/tom_xmed_vl8_rr*.wav", 1, 2), [], .45, f_tom),
    "tomt": trom(r(SWIRL + "tom_floor/tom_floor_vl8_rr*.wav", 1, 2), [], .55, f_tom),
    "klatsch": trom(r(KOERPER + "handclap_vl2_rr*.wav", 1, 2, 3), [], .22, f_hand),
    "stampf": trom(r(KOERPER + "halfstomp_l_vl2_rr*.wav", 1, 2), [], .3, f_tom),
    "rand": trom(r(VSCO + "VSCO 1 Percussion/drums/snare/drum3_marching/snare3_click_*.wav", 1, 2), [], .16, f_hand),
    "marsch": trom(r(VSCO + "VSCO 1 Percussion/drums/snare/drum3_marching/snare3_f_*.wav", 1, 2),
                   r(VSCO + "VSCO 1 Percussion/drums/snare/drum3_marching/snare3_p_*.wav", 1, 2, 3), .24, f_snare),
    # --- Schlagwerk
    "conga": trom([VSCO + "Percussion/Quinto-HitN_v3_rr1_Sum.wav", VSCO + "Percussion/Quinto-HitN_v3_rr2_Sum.wav"],
                  [VSCO + "Percussion/Conga-HitN_v3_rr1_Sum.wav", VSCO + "Percussion/Conga-HitN_v3_rr2_Sum.wav"], .4,
                  f_hand),
    "djembe": trom(r(SWIRL + "djembe/djembe_vl10_rr*.wav", 1, 2), r(SWIRL + "djembe/djembe_vl4_rr*.wav", 1, 2), .4, f_hand),
    "bongo": trom(r(SWIRL + "hbongo/hbongo_vl8_rr*.wav", 1, 2), r(SWIRL + "lbongo/lbongo_vl8_rr*.wav", 1, 2), .3, f_hand),
    "glocke": trom(r(SWIRL + "cowbell/cowbell_vl6_rr*.wav", 1, 2), [], .3, f_hut),
    "rassel": trom(r(WELT + "EggShaker/fast_0*.flac", 1, 2, 3), [], .1, f_hut),
    "klave": trom(r(VSCO + "Percussion/Claves1_Hit_v3_rr*_Sum.wav", 1, 2), [], .18, f_hut),
    "guiro": trom([VSCO + "Percussion/Guiro-Hit_v1_rr1_Sum.wav"], [], .25, f_hut),
    "schlitz": trom(r(VSCO + "Percussion/LogDrumHi_MedM_v3_rr*_Sum.wav", 1), r(VSCO + "Percussion/LogDrumLo_MedM_v3_rr*_Sum.wav", 1),
                    .4, f_hand),
    "rahmen": trom(r(VCSL + "Membranophones/Struck Membranophones/Frame Drum/HDrumL_Hit_v2_rr*_Sum.wav", 1),
                   r(VCSL + "Membranophones/Struck Membranophones/Frame Drum/HDrumL_HitMuted_v2_rr*_Sum.wav", 1, 2), .5, f_tom),
    "amboss": trom([VSCO + "Percussion/Anvil_Hit1_v3_Sum.wav"], [], .8, f_hut),
    "pauke": ton([(VSCO + f"Percussion/Timpani/Timpani{i}_Hit_v3_rr1_Sum.wav", h) for i, h in ((1, 41.6), (3, 49.3), (5, 54.6))], 1.0, -34, f_tom),
    # --- Bass
    "bass": ton(toene(BASS + "*.flac", "E G A# C#") + toene(BLAU + "darkblack_*_stac_rr1.wav", "eb3 gb3 a3 c4"), .75, -34, f_bass),
    "zupf": ton(toene(VSCO + "Strings/Solo Contrabass/Pizz/BKCtbss_Pizz_*_v1_rr1.wav", "A#0 C1 D1 A1 C#2 B2"), .8, -34, f_bass),
    "funk": ton(toene(LATELY + "*.wav", "C1 F#1 C2 F#2 C3"), .6, -34, f_bass),
    # --- Saiten
    "kraft": ton([], 1.7, -30, f_kraft),
    "chug": ton([], .28, -34, f_chug),
    "gitarre": ton(toene(GRUEN + "staccato_*_rr1.wav", "e4 g4 bb4 db5 e5 g5 bb5"), .4, -34, f_hell),
    "banjo": ton([(BANJO + f"Banjo_Common - {n}.wav", n) for n in "G3 A#3 C#4 E4 G4 A#4 C#5 A#5".split()], .7, -34, f_hell),
    "geigen": ton(toene(VSCO + "Strings/Violin Section/Spic/VlnEns_Spic_*_v2_rr1.wav", "G2 B2 D3 F#3 A3 C4 E4 G4 B4"), .42, -24, f_kurz),
    "geigenl": ton(toene(VSCO + "Strings/Violin Section/susVib/VlnEns_susVib_*_v2.wav", "B2 D3 F#3 A3 C4 E4 G4 B4 D5"), 2.0, -14, f_streich),
    "celli": ton(toene(VSCO + "Strings/Cello Section/spic/spic_*_v2_RR1.wav", "C1 E1 G1 B1 D2 F2 A2 C3 E3"), .42, -24, f_kurz),
    "fiedel": ton(toene(VSCO + "Strings/Solo Violin/Arco Vib/LLVln_ArcoVib_*_f.wav", "G3 C4 E4 G4 C5 E5 G5 C6 E6"), 1.5, -14, f_solo),
    # --- Bläser
    "tromp": ton(toene(VSCO + "Brass/Trumpet/stac/Sum_SHTrumpet_stac_*_v3_rr1.wav", "A2 C3 D#3 F3 A#3 D4 F4 A4 C5"), .4, -22, f_blech),
    "trompl": ton(toene(VSCO + "Brass/Trumpet/susvib/Sum_SHTrumpet_susvib_*_v2_rr1.wav", "A2 C3 D#3 F3 A#3 D4 F4 A4 C5"), 1.9, -16, f_blech),
    "posaun": ton(toene(VSCO + "Brass/Tenor Trombone/stac/tenortbn_stac_*_v4_rr1.wav", "F1 A#1 F2 A#2 D3 F3"), .45, -22, f_blech),
    "horn": ton(toene(VSCO + "Brass/F Horn/sus/MOHorn_sus_*_v3_1.wav", "D#1 A#1 D2 A2 C3"), 2.0, -16, f_blech),
    "tuba": ton(toene(VSCO + "Brass/Tuba/stac/Tuba3_stac_*_v2_rr1_Sum.wav", "A#0 D#1 F1 A#1 D2 F2"), .5, -22, f_bass),
    "sax": ton([(VCSL + "Aerophones/Reed Aerophones/Tenor Saxophone/Staccato/BrettTenor_Staccato_Main_" + n, n.split("_")[0]) for n in
                ("E2_vl2_rr1.wav", "G#2_vl2_rr1.wav", "C3_vl2_rr4.wav", "E3_vl2_rr3.wav", "G#3_vl2_rr1.wav", "C4_vl2_rr3.wav", "E4_vl2_rr4.wav", "A4_vl2_rr3.wav")], .42, -22, f_blech),
    "floete": ton(toene(VSCO + "Woodwinds/Flute/susvib/LDFlute_susvib_*_v1_1.wav", "A3 C4 E4 A4 C5 E5 A5"), 1.8, -14, f_solo),
    "pikkolo": ton(toene(VSCO + "Woodwinds/Piccolo/Sus/piccolo_*_sustain1.wav", "G4 C5 G5 C6"), 1.5, -14, f_solo),
    "akkord": ton(toene(AKK + "Button Accordion HN *.flac", "B3 D4 F#4 A4 C5 E5 G5 B5 D6"), 1.8, -18, f_hell),
    # --- Stäbe
    "xylo": ton(toene(VSCO + "Percussion/Xylo/Xylo_Medium_*_ff_01_far.wav", "G3 C4 G4 C5 G5 C6"), .5, -30, f_hell),
    "marimba": ton(toene(VSCO + "Percussion/Marimba/Marimba_hit_Outrigger_*_loud_01.wav", "C2 G2 B2 F3 C4 G4 B4"), .6, -30, f_hell),
    "glockspl": ton(toene(VCSL + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_*_01.wav", "G4 C5 G5 C6 G6 C7"), .8, -30, f_glock),
    "schellen": trom([VSCO + "Miscellania Raw/Misc 2/sleighbell1_hit_loud_1.wav", VSCO + "Miscellania Raw/Misc 2/sleighbell1_hit_loud_2.wav",
                      VSCO + "Miscellania Raw/Misc 2/sleighbell2_hit_loud.wav"],
                     [VSCO + f"Miscellania Raw/Misc 2/sleighbell1_hit_{i}.wav" for i in (1, 2, 3)], .3, f_hut),
}
# Quinten für die verzerrte Gitarre: Grundton und Quinte getrennt geladen, dann gemeinsam verzerrt
KRAFT = {"kraft": (DIST + "*_01.flac", [("E2_s1", "A2_s2", 2), ("A2_s2", "E3_s3", 0), ("C3_s2", "G3_s4", 0), ("E3_s3", "B3_s5", 0)]),
         "chug": (GRUEN + "staccato_*_rr1.wav", [("e3", "b3", 0), ("g3", "d4", 0), ("bb3", "f4", 0), ("db4", "ab4", 0)])}


def einlesen(ordner, p):
    if isinstance(p, tuple):  # Grundton und Quinte, die zweite Aufnahme um halbe Töne höher
        a, b = laden(ordner, p[0]), laden(ordner, p[1])
        b = np.interp(np.arange(int(len(b) / 2 ** (p[2] / 12))) * 2 ** (p[2] / 12), np.arange(len(b)), b)
        a, b = schneide(a, -30), schneide(b, -30)
        n = min(len(a), len(b))
        return a[:n] / np.abs(a).max() + b[:n] / np.abs(b).max() * .85
    if isinstance(p, list):
        xs = [laden(ordner, q) for q in p]
        n = min(map(len, xs))
        return sum(x[:n] * (1 if i == 0 else .6) for i, x in enumerate(xs))
    return laden(ordner, p)


def puenktlich(x):
    """Der Ton soll spätestens nach 18 ms da sein, sonst schleppt der Rhythmus."""
    h = np.sqrt(np.convolve(x * x, np.ones(160) / 160, "same"))[:int(.35 * HZ)]
    da = int(np.argmax(h > .5 * h.max())) - int(.018 * HZ)
    return x[min(max(0, da), int(.12 * HZ)):]


def fertig(x, lang, gleich):
    x = x[:int(lang * HZ)]
    x = x - x.mean()
    n = len(x)
    aus = min(n // 3, int(.06 * HZ) if lang < 1 else int(.25 * HZ))
    x[-aus:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, aus))
    x[:48] *= np.linspace(0, 1, 48)
    if gleich:  # gleiche Lautheit im lautesten Zehntel
        w = HZ // 10
        e = np.sqrt(np.convolve(x * x, np.ones(w) / w, "valid").max()) if n > w else np.sqrt((x * x).mean())
        x = x / e * .24
        m = np.abs(x).max()
        if m > .9: x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .25 * np.tanh((np.abs(x) - .7) / .25)), x)
    else:
        x = x / np.abs(x).max() * .92
    return np.clip(x, -.98, .98)


def packe(a):
    d = (a[2] * 32767).astype("<i2")
    return a[0].encode().ljust(8, b"\0") + struct.pack("<fi", a[1], len(d)) + d.tobytes()


def main():
    ordner = sys.argv[1]
    nur = sys.argv[2:]
    os.makedirs(ordner, exist_ok=True)
    fach = os.path.join(os.path.dirname(__file__), "..", "assets", "fertig", "instrumente.bin")
    aus = []
    for name, ang in INSTRUMENTE.items():
        if nur and name not in nur: continue
        vorher = len(aus)
        if ang[0] == "trommel":
            _, laut, leise, lang, ab, form = ang
            for st, qs in ((1., laut), (0., leise)):
                for q in qs:
                    x = schneide(einlesen(ordner, q), ab)[:int((lang + .3) * HZ)]
                    f = f_leise if name in ("snare", "marsch") and st == 0 else form
                    aus.append((name, st, fertig(f(x), lang, False)))
        else:
            _, qs, lang, ab, form = ang
            if name in KRAFT:
                m, paare = KRAFT[name]
                qs = [((m.replace("*", a), m.replace("*", b), hoch), a.split("_")[0]) for a, b, hoch in paare]
            hoehen, neu = [], []
            for q, n in qs:
                roh = einlesen(ordner, q)
                x = schneide(roh, ab)[:int((lang + .3) * HZ)]
                erst = schneide(laden(ordner, q[0]), ab) if isinstance(q, tuple) else x
                h = n if isinstance(n, float) else tonhoehe(erst, klassevon(n))
                neu.append((h, fertig(puenktlich(form(x)), lang, True)))
                hoehen.append(None if not isinstance(n, str) or not n[-1].isdigit() else (h - 12 * (int(n[-1]) + 1) - klassevon(n) + 6) // 12)
            # Alle Namen eines Satzes liegen um gleich viele Oktaven daneben: einzelne Messfehler ausgleichen
            mitte = sorted(h for h in hoehen if h is not None)
            for (h, x), o in zip(neu, hoehen):
                aus.append((name, h if o is None else h + 12 * (mitte[len(mitte) // 2] - o), x))
        print(name, " ".join(f"{h:.2f}" for _, h, _ in aus[vorher:]), f"{sum(len(x) for _, _, x in aus[vorher:]) * 2 // 1024} KB", flush=True)
    if nur and "--dazu" in sys.argv:  # nur Neues hinten anhängen, alles Bisherige bleibt bytegleich
        d = open(fach, "rb").read()
        with open(fach, "wb") as f:
            f.write(b"HVLI" + struct.pack("<i", struct.unpack("<i", d[4:8])[0] + len(aus)) + d[8:] + b"".join(map(packe, aus)))
        return
    if nur: return
    with open(fach, "wb") as f:
        f.write(b"HVLI" + struct.pack("<i", len(aus)))
        f.write(b"".join(map(packe, aus)))
    print(len(aus), "Aufnahmen,", os.path.getsize(fach) // 1024, "KB")


if __name__ == "__main__": main()
