# Staubhelden

Ein Koop-Actionspiel für Windows, für 1 bis 4 Spieler an einem Bildschirm. Fünf Helden ziehen durch Lichtental und klopfen der Knochenbande
den Staub aus den Kleidern. Niemand stirbt: Besiegte Gegner zerfallen zu Staub, gefallene Freunde sitzen in einer Blase und warten auf Hilfe.

![Staubhelden](bilder/titel.jpg)

- **Abenteuer:** 44 Level mit Geschichte, Bossen und einem Dorf. Hinter dem Sterntor warten Diamanten und Kraftsteine
- **Minispiele:** über 40, alle gemeinsam statt gegeneinander, jedes auf vier Stufen mit eigenen Zielen und Sternen
- **Arena:** 31 Wellen am Stück mit einem großen Endboss, dazwischen Spaß-Level mit Torten und Hüpfburg. Wie weit kommt ihr?
- **Vier Stufen** von Leicht bis Hardcore, Schutzengel für die Jüngsten

![Arena](bilder/arena.jpg)
![Portal](bilder/portal.jpg)

## Spielen
Unter [Releases](../../releases) `Staubhelden-Windows.zip` herunterladen, entpacken, `Staubhelden.exe` starten. Es braucht Windows 10 oder 11
und eine Grafikkarte mit OpenGL 3.3. Windows warnt beim ersten Start, weil das Programm nicht signiert ist:
„Weitere Informationen", dann „Trotzdem ausführen". **F11** schaltet das Vollbild um.

| | Controller | Tastatur (Spieler 1) |
|---|---|---|
| Laufen | linker Stick | Pfeiltasten |
| Angriff, halten lädt auf. Im Menü: bestätigen | A | X |
| Springen, in der Luft noch einmal | B oder einen Stick eindrücken | Leertaste |
| Spezialattacke | X | V |
| Helfen, öffnen, aufheben | Y | S |
| Rennen, rollen, teleportieren, graben | R (rechte Schultertaste) | F |
| Gegner anvisieren | L (linke Schultertaste) | Umschalt links |
| Schild oder Heldenfähigkeit | ZL (linker Abzug) | C |
| Item benutzen | ZR (rechter Abzug) | R |
| Item und Waffe wählen | Steuerkreuz | 1 bis 4 |
| Pause mit Tastenhilfe | Start | Enter |

Computer-Mitspieler holt man im Menü mit Y (Tastatur: B) dazu.

## Selbst bauen
Mit [MSYS2](https://www.msys2.org) (UCRT64) und den Paketen `gcc cmake ninja SDL2`:

    cmake -G Ninja -B bau-pc && cmake --build bau-pc --target staubhelden && ./bau-pc/staubhelden

Unter Linux geht es genauso. Die Spielregeln in `src/sim` kennen weder Bild noch Ton und werden mit eigenen Tests geprüft:
`cmake -G Ninja -B bau-regeln -DNUR_REGELN=ON && cmake --build bau-regeln && tools/reihe.sh`. Level, Gegner und Musik stehen als Text in `data/`.

## Rechtliches
Eigenes Spiel mit eigener Geschichte, eigenen Figuren und eigener Musik. Freies Fremdmaterial ist in [assets/HERKUNFT.md](assets/HERKUNFT.md)
aufgeführt, alles andere regelt [LIZENZ.txt](LIZENZ.txt).
