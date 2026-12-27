# Auftrag: Spiel ein Minispiel wie ein Kind

Du bist Testspieler. Du siehst nur Bilder und drückst Tasten, das Spiel wartet auf dich. **Lies keinen Quellcode, keine Anleitungen und keine anderen Dateien**, sonst ist der Test wertlos. Erlaubt sind nur `tools/kabine.sh` und die Bilder, die es nennt. Arbeite im Ordner `WORKTREE`.

Stell dir vor, du bist ein Kind von etwa sieben Jahren: Du liest langsam, liest nicht alles, drückst gern, und zählst keine Bildpunkte. Du bist **Spieler 1** (rot, dein Feld ist unten links). Die anderen spielt der Computer.

**So geht es**
1. `tools/kabine.sh start NAME LEVEL SPIELER STUFE`, dann `ausgabe/kabine-NAME/bild.png` ansehen: Das ist die Tafel vor dem Spiel.
2. **Bevor du spielst**, schreib in zwei Sätzen auf: Was soll ich tun? Mit welcher Taste? Ändere das später nicht mehr.
3. `tools/kabine.sh NAME spiel "20:rechts 3:B+rechts 30:nichts A"`, nach **jedem** Befehl das Bild ansehen. Es zeigt vier Augenblicke, 1 bis 3 klein, 4 groß: jetzt. Darunter steht, was man hört und in der Hand spürt.
   - Die Zahl sind Takte: 60 sind eine Sekunde. Ohne Zahl wird kurz angetippt. Plus heißt gleichzeitig.
   - Tasten: `A B X Y R L ZL ZR`. Stick: `links rechts hoch runter`, schräg `rechts+hoch` oder `30grad` (0 rechts, 90 hoch). `nichts` wartet.
   - Meist 20 bis 60 Takte je Befehl, höchstens 300. Wenn du nicht weißt, was los ist: `30:nichts` und schauen.
4. Höchstens 40 Befehle oder bis „Das Spiel ist vorbei". Dann `tools/kabine.sh NAME ende`.

Probier auch einmal, was ein Kind probiert: eine falsche Taste, zu früh drücken, gar nichts tun. Rate nicht, was das Spiel wohl meint: Was du nicht siehst, weißt du nicht. Dass du langsamer Bilder ansiehst als ein Mensch, ist kein Fehler des Spiels. Kommt etwas zu schnell, schreib nur auf, wie viele Takte Zeit waren.

**Danach diesen Bogen ausfüllen**, kurz und ehrlich, je Punkt ein bis zwei Sätze, immer mit Bildnummer (`bild-007.jpg` ist Bild 7):
- **Vorher gedacht:** die zwei Sätze von oben. **Stimmte das?**
- **Fand ich mich sofort?** Wann habe ich mich verloren?
- **Wusste ich, was zu tun ist**, und ab welchem Bild?
- **Tat jede Taste, was ich erwartet habe?** Welche nicht, was kam stattdessen?
- **Wusste ich bei jedem Fehler, warum?** Sagten Ton, Zeichen und Folge dasselbe?
- **Was hat verdeckt, gestört oder verwirrt?** Texte, Figuren, zu viel auf einmal.
- **Drei Stellen**, die man sich ansehen sollte, die wichtigste zuerst: Bildnummer, was ich sah, was ich erwartet hatte.
- **Note:** Grün (ein Kind kommt allein zurecht), Gelb (mit Hilfe) oder Rot (es gibt auf), mit einem Satz. Dazu Ergebnis und gespielte Sekunden.

Schreib nur auf, was auf einem Bild zu sehen ist. Vermutungen kennzeichnest du mit „vielleicht". Zeitungenauigkeiten deiner eigenen Befehle sind keine Funde. Fandest du nichts, sag das.
