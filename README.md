# Staubhelden

Ein Koop-Actionspiel für Windows, für 1 bis 4 Spieler an einem Bildschirm. Fünf Helden ziehen durch Lichtental und klopfen der Knochenbande
den Staub aus den Kleidern. Niemand stirbt: Besiegte Gegner zerfallen zu Staub, gefallene Freunde sitzen in einer Blase und warten auf Hilfe.

![Staubhelden](bilder/titel.jpg)

- **Abenteuer:** 51 Level mit Geschichte, Bossen und einem Dorf. Hinter dem Sterntor warten Diamanten und Kraftsteine, über den Wolken eine goldene Rüstung und das große Finale zu viert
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
| Angriff, halten lädt auf. Im Menü: bestätigen | A oder einen Stick eindrücken | X |
| Kraft-Sprint: Angriff voll aufladen, weiter halten, dann rennen | A halten, dann R | X halten, dann F |
| Springen, in der Luft noch einmal | B | Leertaste |
| Spezialattacke | X | V |
| Helfen, öffnen, aufheben | Y | S |
| Rennen, rollen, teleportieren, graben | R (rechte Schultertaste) | F |
| Gegner anvisieren | L (linke Schultertaste) | Umschalt links |
| Schild oder Heldenfähigkeit | ZL (linker Abzug) | C |
| Item benutzen | ZR (rechter Abzug) | R |
| Item wählen, Tamos Totem wechseln | Steuerkreuz | 1 bis 4 |
| Rüstkammer: Waffe, Steine, Items, Kostüm | im Dorf Y, auf der Karte R | im Dorf S, auf der Karte F |
| Pause mit Tastenhilfe | Start | Enter |

Computer-Mitspieler holt man im Menü mit Y (Tastatur: B) dazu.

## Selbst bauen
Mit [MSYS2](https://www.msys2.org) (UCRT64) und den Paketen `gcc cmake ninja SDL2`:

    cmake -G Ninja -B bau-pc && cmake --build bau-pc --target staubhelden && ./bau-pc/staubhelden

Unter Linux geht es genauso. Die Spielregeln in `src/sim` kennen weder Bild noch Ton und werden mit eigenen Tests geprüft:
`cmake -G Ninja -B bau-regeln -DNUR_REGELN=ON && cmake --build bau-regeln && tools/reihe.sh`. Level, Gegner und Musik stehen als Text in `data/`.

## Mitmachen
Fehler gefunden oder eine Idee? [Hier eintragen](../../issues/new/choose). Wer selbst mitbauen möchte, findet in
[CONTRIBUTING.md](CONTRIBUTING.md), wie es geht. Kurz: Issue anlegen, wir sehen es uns an und weisen es zu, dann Pull Request.
Was ins Spiel kommt, prüfen und entscheiden die Maintainer. Was geplant ist, steht im [Fahrplan](ROADMAP.md).

## Und auf der Switch?
Zu Hause läuft Staubhelden auch auf einer Nintendo Switch, als privater Eigenbau. Hier gibt es nur die Windows-Fassung: Eine Datei
oder Anleitung für die Konsole bieten wir nicht an, und Fragen dazu können wir nicht beantworten. Spielregeln, Level und Minispiele sind
dieselben, eure Fehlermeldungen und Beiträge helfen also beiden. Staubhelden ist ein Hobbyprojekt ohne Verbindung zu Nintendo.
Nintendo Switch ist eine Marke von Nintendo.

## Rechtliches
Eigenes Spiel mit eigener Geschichte, eigenen Figuren und eigener Musik. Freies Fremdmaterial ist in [assets/HERKUNFT.md](assets/HERKUNFT.md)
aufgeführt, alles andere regelt [LIZENZ.txt](LIZENZ.txt).
