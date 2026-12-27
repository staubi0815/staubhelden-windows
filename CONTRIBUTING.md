# Mitmachen bei Staubhelden

Schön, dass ihr helfen wollt! Mitspielen und Fehler melden, Wünsche äußern, Texte verbessern, Level bauen, programmieren: Alles ist willkommen.
Was geplant ist und was bewusst nicht kommt, steht im [Fahrplan](ROADMAP.md). Für alle gilt unser [Umgang miteinander](CODE_OF_CONDUCT.md).
English is fine, too. The game itself and its code are in German.

## So läuft es
1. **Issue anlegen.** Für [Fehler, Wünsche und Fragen](../../issues/new/choose) gibt es je ein Formular. Neue Einträge tragen das Zeichen `neu`.
2. **Wir sehen es uns an.** Was wir haben möchten, bekommt das Zeichen `angenommen`. Was nicht passt, schließen wir mit einer kurzen Begründung.
3. **Ihr meldet euch.** Schreibt ins Issue, dass ihr es bauen wollt. Wir weisen es euch zu. Bitte erst danach anfangen, sonst bauen zwei dasselbe
   oder etwas, das wir nicht übernehmen können. Kleine Tippfehler gehen auch ohne Issue.
4. **Pull Request.** Fork anlegen, eigenen Zweig nehmen, bauen, testen, Pull Request gegen `main` stellen. Halbfertiges gern als Entwurf.
   Titel: `Bereich: was sich ändert (#Issue)`, zum Beispiel `Minispiel Katapult: Zielkreis größer (#12)`.
5. **Prüfung.** Die Tests laufen von selbst, bei neuen Gesichtern erst nach unserer Freigabe. Danach lesen und spielen wir es.
6. **Entscheidung.** Ob und wann etwas ins Spiel kommt, entscheiden die Maintainer. Manches ändern wir dabei noch ab. Wer mitgeholfen hat, wird genannt.
   Bitte `Gehört zu #12` schreiben statt `Fixes #12`: Das Issue schließen wir, wenn die Version mit der Änderung erschienen ist.

Meldet ihr euch zu einem zugewiesenen Issue vier Wochen lang nicht, geben wir es wieder frei. Das ist nicht böse gemeint.

## Was zum Spiel passt
- **Gemeinsam statt gegeneinander.** Auch Minispiele gewinnt oder verliert die Gruppe zusammen.
- **Kindgerecht.** Kein Blut, niemand stirbt. Gegner zerfallen zu Staub, Freunde sitzen in einer Blase und warten auf Hilfe.
- **Eine Regel auf einmal.** Man soll ohne lange Erklärung sehen, was zu tun ist, und merken, ob es geklappt hat.
- **Lieber weniger, dafür gut.** Eine runde Kleinigkeit hilft mehr als drei halbe Ideen.
- **Eigenes.** Keine Figuren, Namen, Melodien oder Bilder aus anderen Spielen, Filmen oder Büchern.

## Wo was steht
| Ordner | Inhalt |
|---|---|
| `data/` | Level, Gegner, Werte und Musik als Text. Der leichteste Einstieg, ganz ohne C++ |
| `src/sim` | Spielregeln, 60 Schritte je Sekunde. Gleiche Eingaben ergeben immer das gleiche Spiel, deshalb Zufall nur über `zufall` |
| `src/view` | Darstellung. Liest den Spielzustand und ändert ihn nie |
| `src/ton`, `src/stand`, `src/platform` | Klang, Spielstand, Fenster und Controller |
| `tests/` | Tests der Spielregeln. `tests/reihe.txt` nennt alle Läufe |
| `tools/` | Hilfsprogramme, zum Beispiel für Noten und Podeste |

## Bauen und testen
Wie man das Spiel baut, steht in der [README](README.md#selbst-bauen). Die Regeltests brauchen weder Bild noch Ton:

    cmake -G Ninja -B bau-regeln -DNUR_REGELN=ON && cmake --build bau-regeln
    ./bau-regeln/test_sim            # ein einzelner Test
    ./bau-regeln/balance 20 3-4      # Computerhelden spielen Level 3-4 zwanzigmal
    ./bau-regeln/zufall 25 3-4       # wilde Eingaben: hängt oder bricht etwas?

Die ganze Reihe dauert lange, die übernimmt GitHub. Zu einer neuen Spielregel gehört ein Test. Bei allem, was man sieht,
hilft ein Bild oder kurzes Video. Namen im Code, Texte und Commits sind auf Deutsch, die Einrückung regelt `.clang-format`.

Mit KI-Werkzeugen zu arbeiten ist in Ordnung, wir tun es auch. Bitte im Pull Request dazuschreiben, und nur abgeben, was ihr selbst verstanden
und ausprobiert habt.

## Rechte
Ihr behaltet die Rechte an eurem Beitrag. Mit dem Pull Request erlaubt ihr staubi0815 kostenlos, unwiderruflich und ohne zeitliche oder
räumliche Grenze, ihn als Teil von Staubhelden zu nutzen, zu ändern, weiterzugeben und unter eine andere Lizenz zu stellen. Ihr bestätigt,
dass er von euch selbst stammt oder frei ist (CC0 oder OFL, mit Eintrag in `assets/HERKUNFT.md`). Wer minderjährig ist, fragt bitte vorher die Eltern.
