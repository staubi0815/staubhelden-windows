// „So geht's": eine Tafel vor jedem Minispiel und bei neuen Aufgaben, dieselbe steht in der Pause. Teil von view.cpp
struct Anleitung {
    const char *name, *ziel;
    struct {
        const char *taste, *text;  // „S“ ist der Stick, leer ein Punkt
    } zeile[4];
};
// ab 1: Minispiele (SA), ab 60: Aufgaben auf dem Kampfplatz, ab 80: Bosse (BA), ab 120: Aufgaben mitten im Bosskampf. 0: nichts zu erklären
int tafelNr(const Welt& w) {
    if (!w.level || w.kampf < 0 || w.gewonnen || w.verloren || w.imDorf()) return 0;
    if (w.tauLaeuft()) return 120;
    if (w.bossKampf() && w.boss.art == BA::Schleimkoenig && w.krone.z != KZ::Sitzt) return 121;
    if (w.bossKampf() && w.boss.art == BA::DreiWinde && w.winde.zahl == 1) return 122 + w.winde.wer[0];
    if (w.bossKampf() && w.boss.art == BA::Nimbus && w.nimbus.teil) return 124 + w.nimbus.teil;
    if (w.bossKampf()) return 80 + int(w.boss.art);
    if (w.spiel.art != SA::Keins) return int(w.spiel.art);
    return w.dunkel() ? 60 : w.fahnenZahl() ? 61 : w.amTor() ? 62 : 0;
}
static const Anleitung* tafelVon(const Welt& w, int nr) {
    static const Anleitung SPIEL[] = {
        {"Apfel-Tennis!",
         "Schlagt alle Äpfel zurück!",
         {{"S", "In den Kreis laufen, wo der Apfel landet"}, {"A", "Zurückschlagen, kurz bevor er landet"}}},
        {"Schleimbillard!",
         "Schubst die runden Schleime in die Teiche!",
         {{"S", "Hinter den Schleim stellen und zum Teich zielen"},
          {"A", "Anstupsen, dann kullert er los"},
          {"", "Den dicken oft hauen, bis er zerspringt"}}},
        {"Die Rammwagen kommen!",
         "Trefft sie mit dem Katapult, bevor sie am Tor sind!",
         {{"Y", "Am Steinhaufen halten: Stein holen"},
          {"Y", "Im Farbkreis am Katapult halten: laden"},
          {"S", "Y halten und frei zielen, dann loslassen. Zu zweit: Riesenstein!"}}},
        {"Hilfe! Ohne Bremse!",
         "Lenkt den Karren zusammen ins Tal!",
         {{"S", "Hoch und runter: Alle lehnen sich, so lenkt ihr"}, {"B", "Über Baumstämme hüpfen, auch doppelt"}, {"R", "Halten: schneller. Je mehr mitmachen, desto mehr"}}},
        {"Schleimritt!",
         "Holt euch die Fahnen von den Kobolden zurück!",
         {{"S", "Hüpfen"}, {"A", "Halten und loslassen: großer Satz"}, {"R", "Halten: schneller hüpfen"}, {"", "Hüpft auf Kobolde, wenn sie müde sind"}}},
        {"Ein Moorkrake!",
         "Gebt ihm Pfeffer, bis er niest!",
         {{"Y", "Am Arm halten: ziehen, dann geht das Maul auf"},
          {"Y", "Am Pfeffer halten: Sack holen"},
          {"A", "Den Sack ins offene Maul werfen"}}},
        {"Das wandernde Gebüsch!",
         "Holt euch die geklauten Leckereien zurück!",
         {{"S", "Zusammen schieben: Der Busch futtert alles auf"},
          {"", "Schaut eine Eule her: loslassen! Glocken machen sie neugierig"},
          {"R", "Halten: schneller. Aber das raschelt"}, {"A", "Tierlaut! Dann schaut sie schneller weg"}}},
        {"Die Brückenbauer!",
         "Baut die Brücken, bevor das Wasser kommt!",
         {{"Y", "Am Steinhaufen halten: Stein holen"},
          {"Y", "Am Bach: Stein hinlegen"},
          {"A", "Stein zu einem Freund oder in den Bach werfen"}}},
        {"Schlittenfahrt!",
         "Fahrt der großen Schneekugel davon!",
         {{"S", "Lenken: durch die Tore, um die Felsen herum"}, {"B", "Über Baumstämme und Robben hüpfen"}, {"R", "Halten: schneller, bis der Schwung alle ist"}}},
        {"Trag das Licht!",
         "Bringt Funkel von Feuer zu Feuer!",
         {{"A", "Funkel einem Freund zuwerfen"},
          {"ZL", "Halten: Hände vor Funkel, wenn es weht"},
          {"", "Alle anderen stellen sich in den Wind"}}},
        {"Die große Kugel!",
         "Rollt sie groß und brecht durch die Mauern!",
         {{"S", "Dagegenlaufen und schieben"},
          {"", "Im frischen Schnee wächst sie, die Sonne macht sie klein"},
          {"A", "Steckt ihr in der Kugel? Strampeln!"}}},
        {"Zwei Wege!",
         "Macht euch gegenseitig die Tore auf!",
         {{"A", "Schneeball werfen, halten: große Kugel"},
          {"", "Erst die Wichte auf der anderen Seite treffen"},
          {"", "Dann die leuchtende Scheibe, alle zusammen"}}},
        {"Das Glockenspiel!",
         "Spielt das Lied, dann schmilzt das Eis!",
         {{"S", "Auf die Platte laufen, um die ein Ring kommt"}, {"A", "Drücken, wenn der Ring sich schließt"}}},
        {"Fußball!",
         "Schießt drei Tore ins lila Tor!",
         {{"S", "In den Ball laufen: Er rollt mit euch"},
          {"A", "Schießen, halten: Feuerschuss"},
          {"A", "Knochlinge umhauen, bevor sie schießen"}}},
        {"Glühwürmchen!",
         "Füllt alle Laternen mit Licht!",
         {{"A", "Glühwürmchen einfangen, sie folgen euch"},
          {"S", "Den Schweif zu einer Laterne bringen"},
          {"A", "Nachtfalter verjagen, die klauen!"}}},
        {"Die Drehscheibe!",
         "Bleibt alle zugleich in den Lichtern!",
         {{"S", "Der Boden dreht euch weg: dagegen laufen"},
          {"B", "Über Fässer springen, halten: höher"},
          {"A", "Oder das Fass zerschlagen"}}},
        {"Die Steinkugel!",
         "Sie rollt mal links, mal rechts. Bleibt oben!",
         {{"S", "In den Kurven zieht es euch nach außen: dagegen laufen"},
          {"R", "Zu weit unten? Rennen bringt euch wieder hinauf"},
          {"B", "Überrollte Wachen bleiben stecken: drüberspringen!"}}},
        {"Vier Lichter!",
         "Spielt nach, was die Kristalle vormachen!",
         {{"", "Erst zuschauen: Welcher leuchtet nach welchem?"},
          {"A", "Dann in derselben Reihenfolge anhauen"},
          {"", "Leuchten zwei zugleich? Zusammen draufhauen!"}}},
        {"Die Riesenorgel!",
         "Pustet die Knochlinge mit den Tasten weg!",
         {{"S", "Auf die Taste laufen, wenn einer am Gitter ankommt"},
          {"", "Ein Dicker braucht zwei Tasten zugleich"},
          {"", "Wer durchkommt, klaut ein Notenblatt"}}},
        {"Unser Hof!",
         "Beschützt die Torte!",
         {{"Y", "Kiste aufheben und auf einen runden Platz stellen"},
          {"A", "Alles steht? An die Glocke hauen, dann kommen sie"},
          {"", "Wer Torte klaut, muss gefangen werden"}}},
        {"Die Riesenarmbrust!",
         "Beschützt die Mauer!",
         {{"S", "Schiebt euer Fadenkreuz, wohin ihr wollt"},
          {"A", "Halten: spannen. Loslassen: Schuss!"},
          {"", "Voll gespannt fliegt die ganze Reihe um"}}},
        {"Das Staubgeschwader!",
         "Schießt alle Flatterlinge vom Himmel!",
         {{"S", "Auf der Mauer hin und her laufen"},
          {"A", "Halten: nach oben schießen"},
          {"B", "Über den Staub springen, sonst müsst ihr niesen"}}},
        {"Kobolde im Loch!",
         "Klopft den Kobolden den Staub ab!",
         {{"S", "Zu einem Loch laufen, in dem es raschelt"},
          {"A", "Draufhauen, sobald der Kobold herausschaut"},
          {"", "Das Huhn in Ruhe lassen, sonst ducken sich alle"}}},
        {"Mauerball!",
         "Räumt die Staubmauer weg!",
         {{"S", "In den Weg der Kugel laufen, dann prallt sie ab"},
          {"A", "Schlagen: Sie bricht durch zwei Steine"},
          {"", "In den goldenen Steinen steckt noch eine Kugel"}}},
        {"Suppe kochen!",
         "Was steht auf der Tafel? Das muss in den Kessel!",
         {{"Y", "Zutat vom Regal nehmen"},
          {"A", "In den Kessel werfen oder einem Freund zu"},
          {"A", "Am Kessel: rühren, wenn sie überkocht"}}},
        {"Teller fangen!",
         "Fangt, was der Küchenmeister wirft!",
         {{"S", "In den weißen Ring stellen und fangen"},
          {"", "Höchstens drei tragen, dann zum Stapel in der Mitte"},
          {"", "Goldener Ring: zu zweit. Roter Ring: schnell weg!"}}},
        {"Ponyjagd!",
         "Holt den Knochenritter ein und haut ihm die Rüstung ab!",
         {{"S", "Möhren fressen. Eine ganze Reihe gibt Vollgalopp, der kracht überall durch"},
          {"B", "Über die Hürden springen"},
          {"A", "Fässer zurückhauen. Seid ihr dran, vorreiten und draufhauen"}}},
        {"Nachts im Heckengarten!",
         "Sammelt alle Noten, dann ist das Lied wieder ganz!",
         {{"S", "Über die Noten laufen. Geistern aus dem Weg gehen"},
          {"A", "Schlagen macht Geister schwindlig. Mit B drüberspringen"},
          {"", "Goldene Glocke: Jetzt haben die Geister Angst!"}}},
        {"Plankenhüpfen!",
         "Kommt alle über das Wasser!",
         {{"B", "Von Planke zu Planke springen"},
          {"", "Wer über die Kante läuft oder zu kurz springt, fällt hinein"},
          {"", "Wer ins Wasser fällt, taucht gleich blinkend wieder auf"}}},
        {"Floßfahrt!",
         "Das Floß fährt dahin, wohin ihr den Stick drückt!",
         {{"S", "Hoch oder runter: Alle zusammen lenken. Der Pfeil zeigt den Weg"},
          {"", "Weg von Felsen, sonst sinkt das Floß! Glocken einsammeln"},
          {"A", "Krabben hinunterhauen, sie klauen Glocken"}}},
        {"Strandgut bergen!",
         "Bringt Fietes Sachen zum Karren!",
         {{"Y", "Aufheben, dann damit zum Karren laufen"},
          {"A", "Werfen: in den Karren oder einem Freund zu"},
          {"", "Kommt die Welle, weg vom nassen Sand oder springen"}}},
        {"Schatztauchen!",
         "Holt die Schätze herauf!",
         {{"B", "Kräftig schwimmen. Schätze zum Korb in der Mitte"},
          {"", "Dicke Blasen geben Luft. Nah beieinander teilt ihr sie"},
          {"A", "Eine Blase zu einem Freund stupsen"}}},
        {"Spiegel drehen!",
         "Schickt das Licht zum Kristall!",
         {{"Y", "Spiegel drehen. Das Licht folgt seinem Pfeil"},
          {"A", "Staubmotten verscheuchen, sie machen Spiegel blind"},
          {"", "Der Spiegel auf Schienen: einfach dagegenlaufen"}}},
        {"Leuchtfeuer!",
         "Leuchtet den Booten heim!",
         {{"Y", "Am Kranz an die Lampe. Pfeile zeigen, wohin jeder drückt"},
          {"", "Licht schwach? Eine Glühmuschel zur Lampe tragen"},
          {"A", "Staub von der Linse wischen"}}},
        {"Schiffsfahrt!",
         "Jeder packt an, die Plätze sind frei!",
         {{"Y", "Ans Steuer oder an eine Kanone. Mit B wieder aufstehen"},
          {"S", "Lenken oder zielen. A schießt, am Leck flickt A"},
          {"", "Kugel aus der Kiste zur Kanone tragen"}}},
        {"Sandburg!",
         "Baut einen Wall, bevor die Flut kommt!",
         {{"A", "Am Sandhaufen schaufeln, am Wall ausleeren"},
          {"A", "Ohne Eimer am Wall: festklopfen"},
          {"A", "Kommt die Welle: dahinter A halten und stemmen"}}},
        {"Lauf!",
         "Rennt nach rechts, die Lava kommt!",
         {{"B", "Über Spalten springen. Breite? Erst auf den Dampf!"},
          {"A", "Geröll weghauen"},
          {"", "Mäuse antippen, dann laufen sie mit"}}},
        {"Lorenfahrt!",
         "Sammelt Edelsteine, sonst bleibt das Tor zu!",
         {{"S", "Hoch und runter: Gleis wechseln"},
          {"B", "Über Lücken hüpfen"},
          {"A", "Felsen und Fledermäuse weghauen. Balken ausweichen!"}, {"R", "Halten: schneller"}}},
        {"Eimerkette!",
         "Wasser macht aus Lava Stein: Baut eine Brücke!",
         {{"Y", "Eimer nehmen und an der Quelle füllen"},
          {"A", "Volle Eimer über den Graben werfen: Freunde fangen"},
          {"A", "Am Glutstrom ausgießen, bis die Brücke steht"}}},
        {"Kalte Füße!",
         "Lauft mit Eisschuhen über die Lava!",
         {{"S", "Einen Bogen laufen und zurück auf den Stein"},
          {"", "Alles innen kühlt ab. Mit Geist darin nur, wenn es eng ist"},
          {"A", "Pusten: Geister fliegen weg und erstarren"}}},
        {"Feuerwerk!",
         "Fangt die Funken, bevor sie die Häuser treffen!",
         {{"S", "Den Zielkreis ein Stück vor die Funken bewegen"},
          {"A", "Rakete los! Drei hat jeder, sie laden nach"},
          {"X", "Ist der Topf voll: Goldregen!"}}},
        {"Alles auf einmal!",
         "Helft den Freunden, bis alle zugleich bereit sind!",
         {{"B", "Auf dem Schleimkönig im Takt hüpfen. Herunter: weglaufen"},
          {"Y", "Eis, Glut oder den Kopf holen und hinbringen"},
          {"A", "Werfen! Glut ist heiß, die trägt man nicht lange"}}},
        {"Der Drachenflug!",
         "Klopft ihm die Staubflusen vom Rücken, sonst muss er niesen!",
         {{"A", "Flusen herunterklopfen, X wirbelt rundum"},
          {"B", "Hickst er, kommt eine Welle: drüberspringen"},
          {"Y", "Im Sturzflug an einer Rückenzacke festhalten"}, {"S", "In der Kurve dagegenlaufen"}}}};
    static const Anleitung ALLEIN[] = {{"Trag das Licht!",
                                        "Bring Funkel von Feuer zu Feuer!",
                                        {{"ZL", "Halten: Hände vor Funkel, wenn es weht"},
                                         {"", "Hinter Eisfelsen weht es nicht"},
                                         {"X", "Funkel faucht: Wichte wegpusten"}}},
                                       {"Zwei Wege!",
                                        "Der Oberwicht macht dir drüben alles nach!",
                                        {{"A", "Schneeball werfen, halten: große Kugel"},
                                         {"", "Erst die Wichte auf der anderen Seite treffen"},
                                         {"", "Dann die leuchtende Scheibe"}}},
                                       {"Teller fangen!",
                                        "Fang, was der Küchenmeister wirft!",
                                        {{"S", "In den weißen Ring stellen und fangen"},
                                         {"", "Höchstens drei tragen, dann zum Stapel in der Mitte"},
                                         {"", "Goldener Ring: Riesenteller! Roter Ring: schnell weg!"}}},
                                       {"Plankenhüpfen!",
                                        "Komm über das Wasser!",
                                        {{"B", "Von Planke zu Planke springen"},
                                         {"", "Läufst du über die Kante oder springst zu kurz, fällst du hinein"},
                                         {"", "Fällst du ins Wasser, tauchst du gleich wieder auf"}}},
                                       {"Floßfahrt!",
                                        "Das Floß fährt dahin, wohin du den Stick drückst!",
                                        {{"S", "Hoch oder runter: So lenkst du. Der Pfeil zeigt den Weg"},
                                         {"", "Weg von Felsen, sonst sinkt das Floß! Glocken einsammeln"},
                                         {"A", "Krabben hinunterhauen, sie klauen Glocken"}}},
                                       {"Strandgut bergen!",
                                        "Bring Fietes Sachen zum Karren!",
                                        {{"Y", "Aufheben, dann damit zum Karren laufen"},
                                         {"A", "Nah am Karren: hineinwerfen"},
                                         {"", "Kommt die Welle, weg vom nassen Sand oder springen"}}},
                                       {"Schatztauchen!",
                                        "Hol die Schätze herauf!",
                                        {{"B", "Kräftig schwimmen. Schätze zum Korb in der Mitte"},
                                         {"", "Dicke Blasen geben dir neue Luft"},
                                         {"", "Offene Muscheln: schnell hinein, gleich gehen sie zu"}}},
                                       {"Spiegel drehen!",
                                        "Schick das Licht zum Kristall!",
                                        {{"Y", "Spiegel drehen. Das Licht folgt seinem Pfeil"},
                                         {"A", "Staubmotten verscheuchen, sie machen Spiegel blind"},
                                         {"", "Der Spiegel auf Schienen: einfach dagegenlaufen"}}},
                                       {"Leuchtfeuer!",
                                        "Leuchte den Booten heim!",
                                        {{"Y", "Am Kranz an die Lampe. Der Stick zeigt, wohin sie leuchtet"},
                                         {"", "Licht schwach? Eine Glühmuschel zur Lampe tragen"},
                                         {"A", "Staub von der Linse wischen"}}},
                                       {"Schiffsfahrt!",
                                        "Heute bist du die ganze Mannschaft!",
                                        {{"Y", "Ans Steuer oder an eine Kanone. Mit B wieder aufstehen"},
                                         {"S", "Lenken oder zielen, A schießt. Die Kanone lädt langsam selbst"},
                                         {"A", "Am Leck: dreimal klopfen, dann ist es dicht"}}},
                                       {"Sandburg!",
                                        "Bau einen Wall, bevor die Flut kommt!",
                                        {{"A", "Am Sandhaufen schaufeln, am Wall ausleeren"},
                                         {"A", "Ohne Eimer am Wall: festklopfen"},
                                         {"A", "Kommt die Welle: dahinter A halten und stemmen"}}},
                                       {"Lauf!",
                                        "Renn nach rechts, die Lava kommt!",
                                        {{"B", "Über Spalten springen. Breite? Erst auf den Dampf!"},
                                         {"A", "Geröll weghauen"},
                                         {"", "Mäuse antippen, dann laufen sie mit"}}},
                                       {"Lorenfahrt!",
                                        "Sammle Edelsteine, sonst bleibt das Tor zu!",
                                        {{"S", "Hoch und runter: Gleis wechseln"},
                                         {"B", "Über Lücken hüpfen"},
                                         {"A", "Felsen und Fledermäuse weghauen. Balken ausweichen!"}, {"R", "Halten: schneller"}}},
                                       {"Eimerkette!",
                                        "Wasser macht aus Lava Stein: Bau eine Brücke!",
                                        {{"Y", "Eimer nehmen und an der Quelle füllen"},
                                         {"A", "Über den Graben in die Asche werfen, hinterherspringen"},
                                         {"A", "Am Glutstrom ausgießen, bis die Brücke steht"}}},
                                       {"Kalte Füße!",
                                        "Lauf mit Eisschuhen über die Lava!",
                                        {{"S", "Einen Bogen laufen und zurück auf den Stein"},
                                         {"", "Alles innen kühlt ab. Mit Geist darin nur, wenn es eng ist"},
                                         {"A", "Pusten: Geister fliegen weg und erstarren"}}},
                                       {"Feuerwerk!",
                                        "Fang die Funken, bevor sie die Häuser treffen!",
                                        {{"S", "Den Zielkreis ein Stück vor die Funken bewegen"},
                                         {"A", "Rakete los! Drei hast du, sie laden nach"},
                                         {"X", "Ist der Topf voll: Goldregen!"}}},
                                       {"Alles auf einmal!",
                                        "Hilf den Freunden, bis alle zugleich bereit sind!",
                                        {{"B", "Auf dem Schleimkönig im Takt hüpfen. Herunter: weglaufen"},
                                         {"Y", "Eis, Glut oder den Kopf holen und hinbringen"},
                                         {"A", "Werfen! Glut ist heiß, die trägt man nicht lange"}}},
                                       {"Der Drachenflug!",
                                        "Klopf ihm die Staubflusen vom Rücken, sonst muss er niesen!",
                                        {{"A", "Flusen herunterklopfen, X wirbelt rundum"},
                                         {"B", "Hickst er, kommt eine Welle: drüberspringen"},
                                         {"Y", "Im Sturzflug an einer Rückenzacke festhalten"}, {"S", "In der Kurve dagegenlaufen"}}}};
    static const Anleitung AUFGABE[] = {
        {"Zündet die Laternen an!",
         "Jede Laterne macht ein Loch zu, aus dem sie kommen!",
         {{"Y", "An der Laterne halten, bis sie brennt"}, {"A", "Die anderen halten die Gegner weg"}}},
        {"Holt die Fahnen!",
         "Bringt alle Fahnen in euer Lager!",
         {{"S", "Zur Fahne laufen, dann habt ihr sie"},
          {"S", "Zurück ins Lager tragen"},
          {"A", "Klaut ein Kobold eine Fahne: hinterher!"}}},
        {"Haltet das Tor!",
         "Lasst keinen ans Tor heran!",
         {{"A", "Haut alle weg, die ans Tor klopfen"}, {"Y", "Am Tor halten: Risse flicken"}}}};
    // Bosse: immer erst ausweichen (rot), dann der Trick (gold), dann draufhauen (grün), dieselben Farben wie der Hinweis im Kampf
    static const Anleitung BOSS[] = {
        {"Der Schüttelbaum!",
         "Erst muss er umfallen, dann haut drauf!",
         {{"S", "Leuchtet er grau, prallt alles ab"}, {"A", "Was gelb leuchtet, hilft: Goldäpfel zurückschlagen"}, {"A", "Leuchtet er grün: alle drauf!"}}},
        {"Der Schleimkönig!",
         "Erst muss er umfallen, dann haut drauf!",
         {{"A", "Leuchten Pustepilze gelb: auf ihn schießen"}, {"S", "Später: Krone holen und die beiden zusammenlocken"}, {"A", "Liegt er platt da und leuchtet grün: alle drauf!"}}},
        {"Der große Anklopfer!",
         "Er rennt aufs Tor! Risse flickt ihr dort mit Y",
         {{"Y", "Rennt er los: am gelben Seil neben dem Tor ziehen"}, {"Y", "Später: das gelbe Stolperseil spannen"}, {"A", "Liegt er da und leuchtet grün: alle drauf!"}}},
        {"Der alte Baumriese!",
         "Erst muss er umfallen, dann haut drauf!",
         {{"A", "Steckt sein Ast fest und leuchtet gelb: abhauen!"}, {"S", "Später: zwei gelbe Hügel zusammenlocken"}, {"A", "Liegt er da und leuchtet grün: alle drauf!"}}},
        {"Der Wichtelturm!",
         "Bringt den Turm zum Purzeln!",
         {{"S", "Die gelbe Schneekugel gegen den Turm rollen"}, {"S", "Prallt sie ab: erst durch frischen Schnee rollen, bis sie groß ist"}, {"A", "Liegen alle da und leuchten grün: draufhauen!"}}},
        {"Der Brummelyeti!",
         "Der Schnee macht ihn dick. Feuer taut ihn auf!",
         {{"S", "Rollt er: hinter ein gelbes Feuer stellen. Y zündet es neu an"}, {"S", "Später: die Wolke mit dem Zapfen über ihn führen"}, {"A", "Liegt er da und leuchtet grün: alle drauf!"}}},
        {"Der Knochenritter!",
         "Harte Rüstung! Da muss etwas Schweres drauf!",
         {{"A", "Steht er unter einem Leuchter: das gelbe Seil durchhauen!"}, {"A", "Später hüpft sein Kopf davon: draufhauen!"}, {"A", "Liegt er da und leuchtet grün: alle drauf!"}}},
        {"Die Kanonengolems!",
         "Zu hart für jedes Schwert! Nehmt ihre eigenen Kugeln!",
         {{"A", "Gelbe Kugel zurückschlagen. Blinkt sie rot: weg da!"}, {"B", "Stehen sie im Turm: über die Ringe springen"}, {"A", "Liegen alle drei und leuchten grün: draufhauen!"}}},
        {"Der Einsiedler!",
         "Sein Haus ist zu hart! Jedes knackt anders!",
         {{"S", "Auf den gelben Krakenarm stellen: Er wirft euch aufs Dach"}, {"A", "Schlösser an der Truhe abhauen, am Anker packen und wegrennen"}, {"A", "Liegt er da und leuchtet grün: draufhauen!"}}},
        {"Der Drache!",
         "Harte Schuppen! Erst müssen Fässer an seine Nase!",
         {{"Y", "Gelbes Fass aufheben, A wirft. Blinkt es rot, schnell weg damit!"}, {"S", "Holt er Luft: hinter einen Felsen stellen"}, {"A", "Liegt er da und leuchtet grün: alle drauf!"}}},
        {"Der Staubkönig!",
         "Zerschlagt seine Kristalle, dann fällt er um!",
         {{"A", "Lila Kristalle kaputt schlagen. Sitzt er am Boden: draufhauen!"}, {"Y", "Steckt die Faust fest: Klangstein anspielen"}, {"S", "Goldenes Licht: schnell hineinstellen"}}},
        {"Kettenkarl!",
         "Seine Kugel ist schwer, aber langsam!",
         {{"S", "Kreist die Kugel: Abstand halten"}, {"B", "Fegt die Kette über den Boden: drüberspringen"}, {"A", "Steckt die Kugel fest: draufhauen!"}}},
        {"Hammerhans!",
         "Sein Helm hält alles aus. Fast alles!",
         {{"Y", "Ein Knallfass rollt herein: schnell hochheben"}, {"A", "Auf seinen Helm werfen, bevor es knallt"}, {"B", "Die Bodenwelle kommt: drüberspringen"}}},
        {"Bumerang-Bert!",
         "Was er wirft, kommt auch zurück!",
         {{"S", "Aus der roten Bahn gehen"}, {"A", "Auf dem Rückweg den Bumerang schlagen"}, {"A", "Knallt er ihm an den Hut: draufhauen!"}}},
        {"Der Goldritter!",
         "Er kämpft mit allen vier Waffen!",
         {{"S", "Aus den roten Flächen laufen"}, {"B", "Kette und Bodenwelle: drüberspringen"}, {"A", "Bumerang zurückschlagen, in den Pausen draufhauen"}}},
        {"Der Klunkerkönig!",
         "Er ist riesig und hat alle Waffen!",
         {{"A", "Fliegt eine Torte herein: holen, A halten, auf sein Gesicht zielen"}, {"A", "Leuchten die Edelsteine an seinem Mantel: draufhauen"}, {"B", "Riesensprung: weglaufen, dann über die Welle springen"}}},
        {"Rüdiger, der Riesenwurm!",
         "Er liebt Tapp-tapp und Melonen!",
         {{"B", "Einer hüpft: Rüdiger kommt heraus und staunt"}, {"Y", "Ein anderer holt eine Melone. A halten: aufs Maul zielen"}, {"A", "Ist er pappsatt: alle draufhauen!"}}},
        {"Königin Rasselina!",
         "Schüttelt den Staub aus ihrer Rassel!",
         {{"S", "Sie sticht nach einem: ausweichen, dann steckt die Rassel fest"}, {"Y", "Ein anderer hält Y und rüttelt den Staub heraus"}, {"A", "Ohne Staub schläft sie gleich ein: alle draufhauen!"}}},
        {"Knarz, das Haus auf Beinen!",
         "Bringt Knarz endlich ins Bett!",
         {{"A", "Ein Fuß steckt fest: draufhauen, bis er einschläft"}, {"Y", "Knarz wackelt: Zwei halten an beiden Kordeln gleichzeitig Y"}, {"B", "In der Stube: über Zeiger und Sessel springen"}}},
        {"König Großmaul!",
         "Er hat Zahnweh und lässt keinen ran!",
         {{"Y", "Einen Balken nehmen und vor dem Maul warten"}, {"Y", "Haaaa! Balken hinein und Y festhalten"}, {"A", "Die anderen hauen auf den wehen Zahn"}}},
        {"Bohrmaschine Berta!",
         "Brummel sieht nichts. Er fährt dahin, wo es klingelt!",
         {{"A", "Einer haut an eine Glocke am Rand"}, {"S", "Dann schnell weg da: Berta kommt!"}, {"A", "Steckt der Bohrer im Fels: alle hinten draufhauen!"}}},
        {"Opa Granit!",
         "Es klingelt in seinem Ohr! Holt den Staub heraus!",
         {{"S", "Dich meint er? Lauf auf ein Moos und dann schnell weg"}, {"Y", "Die Faust steckt: Einer hält Y und kitzelt den Daumen"}, {"A", "Die anderen laufen den Arm hinauf und hauen oben auf den Staub"}}},
        {"Die drei Winde!",
         "Bringt alle drei zugleich zum Schlafen!",
         {{"Y", "Husch in den Windsack locken, Wirbel zu zweit am Band festhalten"}, {"A", "Pusta ein Kissen in den Mund werfen"}, {"A", "Einer schläft: kitzelt ihn, sonst wacht er wieder auf"}}},
        {"Luft anhalten!",
         "Nimbus hat Schluckauf. Haltet ihn an!",
         {{"Y", "Die Seile leuchten: Jeder hält sich an einem fest"}, {"B", "Kleine Hickse: über die Welle springen"}, {"A", "Der Pfropf ist locker: alle draufhauen!"}}}};
    static const Anleitung MITTEN[] = {  // neue Aufgaben mitten im Bosskampf
        {"Tauziehen!",
         "Zieht den Baumriesen um!",
         {{"Y", "Einmal drücken: Seil festhalten"}, {"", "Er zieht? Nur festhalten, nichts drücken"}, {"A", "Großer Knopf grün: ziehen, ziehen, ziehen!"}}},
        {"Die Krone!",
         "Lockt die beiden Könige ineinander!",
         {{"S", "Die Krone holen: Jetzt jagen sie dich"}, {"S", "Zwischen die beiden stellen und warten"}, {"S", "Hüpfen sie los: schnell weg, dann knallt es!"}}},
        {"Husch!",
         "Er rennt und rennt. Fangt ihn ein!",
         {{"Y", "Einer hält einen Windsack auf"}, {"S", "Den er jagt, der stellt sich dahinter"}, {"A", "Steckt er im Sack: alle draufhauen!"}}},
        {"Pusta!",
         "Sie holt ganz tief Luft!",
         {{"Y", "Ein Federkissen holen"}, {"A", "Saugt sie alles an: Kissen in den Mund werfen"}, {"A", "Hatschi! Jetzt alle draufhauen!"}}},
        {"Wirbel!",
         "Er dreht sich, bis allen schwindlig ist!",
         {{"S", "Aus der roten Bahn laufen"}, {"Y", "Zu zweit sein Band festhalten"}, {"A", "Ist er aufgedreht: alle draufhauen!"}}},
        {"Trinken!",
         "Ein großer Schluck hilft gegen Schluckauf!",
         {{"Y", "Eine Regenwolke holen"}, {"A", "Er holt tief Luft: Wolke ins offene Maul werfen"}, {"S", "Dann schnell zur Seite: Gleich prustet er!"}}},
        {"Erschrecken!",
         "Der Urstaub macht euch nach!",
         {{"S", "Den eigenen Schatten triffst du nicht: Tauscht!"}, {"A", "Haut auf die Schatten der anderen"}, {"A", "Alle weg? Jetzt auf den Urstaub!"}}}};
    const bool allein = w.spielerzahl() < 2;
    if (allein && nr == int(SA::Licht)) return &ALLEIN[0];
    if (allein && nr == int(SA::Schlacht)) return &ALLEIN[1];
    if (allein && nr == int(SA::Teller)) return &ALLEIN[2];
    if (allein && nr == int(SA::Planken)) return &ALLEIN[3];
    if (allein && nr == int(SA::Floss)) return &ALLEIN[4];
    if (allein && nr == int(SA::Strandgut)) return &ALLEIN[5];
    if (allein && nr == int(SA::Tauchen)) return &ALLEIN[6];
    if (allein && nr == int(SA::Spiegel)) return &ALLEIN[7];
    if (allein && nr == int(SA::Feuer)) return &ALLEIN[8];
    if (allein && nr == int(SA::Schiff)) return &ALLEIN[9];
    if (allein && nr == int(SA::Sandburg)) return &ALLEIN[10];
    if (allein && nr == int(SA::Flucht)) return &ALLEIN[11];
    if (allein && nr == int(SA::Loren)) return &ALLEIN[12];
    if (allein && nr == int(SA::Eimer)) return &ALLEIN[13];
    if (allein && nr == int(SA::Frost)) return &ALLEIN[14];
    if (allein && nr == int(SA::Feuerwerk)) return &ALLEIN[15];
    if (allein && nr == int(SA::Zugleich)) return &ALLEIN[16];
    if (allein && nr == int(SA::Drachenflug)) return &ALLEIN[17];
    static const Anleitung TEPPICH[] = {{"Fliegender Teppich!",
                                         "Fliegt bis zur Oase, bevor er zerfranst!",
                                         {{"B", "Schwung nach oben, dort wo ihr sitzt: Vorn hebt sich die Nase"},
                                          {"", "Ringe schenken einen neuen Faden, Felsen reißen einen heraus"},
                                          {"A", "Geier verscheuchen, sie klauen Kristalle"}, {"R", "Halten: schneller fliegen"}}},
                                        {"Fliegender Teppich!",
                                         "Flieg bis zur Oase, bevor er zerfranst!",
                                         {{"B", "Kurz drücken: Schwung nach oben. Loslassen: sinken"},
                                          {"", "Ringe schenken einen neuen Faden, Felsen reißen einen heraus"},
                                          {"A", "Geier verscheuchen, sie klauen Kristalle"}, {"R", "Halten: schneller fliegen"}}}};
    if (nr == int(SA::Teppich)) return &TEPPICH[allein];
    static const Anleitung HUETCHEN[] = {{"Das Hütchenspiel!",
                                          "Findet eure Datteln wieder!",
                                          {{"", "Jede Dattel hat eine Farbe und eine Nummer: Merkt euch nur eure eigene"},
                                           {"", "Fips schiebt die Krüge durcheinander. Augen auf!"},
                                           {"Y", "Lauft zu eurem Krug und wählt ihn. Stehen alle, gehen sie hoch"}}},
                                         {"Das Hütchenspiel!",
                                          "Finde deine Dattel wieder!",
                                          {{"", "Schau genau, unter welchem Krug sie steckt"},
                                           {"", "Fips schiebt die Krüge durcheinander. Augen auf!"},
                                           {"Y", "Lauf zu deinem Krug und wähl ihn"}}}};
    if (nr == int(SA::Huetchen)) return &HUETCHEN[allein];
    static const Anleitung KEGELN[] = {{"Mumienkegeln!",
                                        "Kegelt alle Mumien um, bevor sie bei euch sind!",
                                        {{"A", "Halten: ausholen. Loslassen: Die Kugel rollt"},
                                         {"", "Beim Ausholen zielt ihr mit dem Stick"},
                                         {"", "Dicke Mumien fallen erst beim zweiten Treffer: Rollt gleich hinterher"}}},
                                       {"Mumienkegeln!",
                                        "Kegle alle Mumien um, bevor sie bei dir sind!",
                                        {{"A", "Halten: ausholen. Loslassen: Die Kugel rollt"},
                                         {"", "Beim Ausholen zielst du mit dem Stick"},
                                         {"", "Dicke Mumien fallen erst beim zweiten Treffer: Roll gleich hinterher"}}}};
    if (nr == int(SA::Kegeln)) return &KEGELN[allein];
    static const Anleitung SPHINX[] = {{"Das Rätsel der Sphinx!",
                                        "Einer schaut, die anderen drehen!",
                                        {{"", "Steht einer auf der Platte, zeigt die Sphinx ihre Tafel. Sagt laut, was ihr seht!"},
                                         {"Y", "An einer Säule: das nächste Zeichen"},
                                         {"Y", "Auf der Platte: fertig! Dann schaut die Sphinx, was stimmt"}}},
                                       {"Das Rätsel der Sphinx!",
                                        "Merk dir die Zeichen und stell sie ein!",
                                        {{"", "Stehst du auf der Platte, zeigt die Sphinx ihre Tafel. Merk dir alles!"},
                                         {"Y", "An einer Säule: das nächste Zeichen"},
                                         {"Y", "Auf der Platte: fertig! Dann schaut die Sphinx, was stimmt"}}}};
    if (nr == int(SA::Sphinx)) return &SPHINX[allein];
    static const Anleitung LAMPE[] = {{"Laterne im Nebel!",
                                       "Nur im Licht könnt ihr die Nebelgeister treffen!",
                                       {{"Y", "Einer nimmt die Laterne und leuchtet. Y stellt sie wieder ab"},
                                        {"A", "Blitz! Alle Geister im Licht bleiben kurz starr stehen"},
                                        {"", "Die anderen hauen drauf, solange es hell ist"}}},
                                      {"Laterne im Nebel!",
                                       "Nur im Licht kannst du die Nebelgeister treffen!",
                                       {{"Y", "Nimm die Laterne oder stell sie ab. Am Boden leuchtet sie ringsum"},
                                        {"A", "Blitz! Alle Geister im Licht bleiben kurz starr stehen"},
                                        {"", "Dann hau drauf, solange es hell ist!"}}}};
    if (nr == int(SA::Laterne)) return &LAMPE[allein];
    static const Anleitung SUMO[] = {{"Blattsumo!",
                                      "Schubst die Kröten ins Wasser!",
                                      {{"A", "Hauen schubst. Am Rand platschen sie hinein"},
                                       {"", "Duckt sich eine, springt sie gleich: zur Seite!"},
                                       {"S", "Das Blatt kippt dorthin, wo ihr steht. Bergab rutscht jeder!"}}},
                                     {"Blattsumo!",
                                      "Schubs die Kröten ins Wasser!",
                                      {{"A", "Hauen schubst. Am Rand platschen sie hinein"},
                                       {"", "Duckt sich eine, springt sie gleich: zur Seite!"},
                                       {"S", "Das Blatt kippt dorthin, wo du stehst. Bergab rutscht jeder!"}}}};
    if (nr == int(SA::Sumo)) return &SUMO[allein];
    static const Anleitung SCHACHT[] = {{"Buddelschacht!",
                                         "Sammelt Edelsteine, dann bricht die Platte!",
                                         {{"A", "Graben: dorthin, wo der Stick hinzeigt"},
                                          {"", "Gleiche Farben verschwinden auf einen Schlag. Vorsicht, was darüber wackelt!"},
                                          {"A", "Genug Edelsteine? Zu zweit auf die Platte stampfen!"}}},
                                        {"Buddelschacht!",
                                         "Sammle Edelsteine, dann bricht die Platte!",
                                         {{"A", "Graben: dorthin, wo der Stick hinzeigt"},
                                          {"", "Gleiche Farben verschwinden auf einen Schlag. Vorsicht, was darüber wackelt!"},
                                          {"A", "Genug Edelsteine? Auf die Platte stampfen!"}}}};
    if (nr == int(SA::Buddeln)) return &SCHACHT[allein];
    static const Anleitung KINDER[] = {{"Glühkinder!",
                                        "Fangt sie auf, damit sie ins Bett hüpfen!",
                                        {{"S", "Lauft unter das Kind: Der Hut federt es weiter"},
                                         {"", "Der helle Fleck am Boden zeigt, wo es landet"},
                                         {"", "Dickerchen ist schwer: zwei Hüte nebeneinander!"}}},
                                       {"Glühkinder!",
                                        "Fang sie auf, damit sie ins Bett hüpfen!",
                                        {{"S", "Lauf unter das Kind: Der Hut federt es weiter"},
                                         {"", "Der helle Fleck am Boden zeigt, wo es landet"},
                                         {"", "Fällt eins ins Moos, klettert es zurück und kommt noch mal"}}}};
    if (nr == int(SA::Gluehkinder)) return &KINDER[allein];
    static const Anleitung DORFNOT[] = {{"Dorf in Not!",
                                         "Haltet Opa Granits Kopf gerade!",
                                         {{"S", "Sein Kopf kippt: Lauft dorthin, wo es hochgeht"},
                                          {"", "Die Pfeile am Boden zeigen den Weg"},
                                          {"", "Fällt dabei kein Haus herunter, habt ihr es geschafft"}}},
                                        {"Dorf in Not!",
                                         "Halte Opa Granits Kopf gerade!",
                                         {{"S", "Sein Kopf kippt: Lauf dorthin, wo es hochgeht"},
                                          {"", "Die Pfeile am Boden zeigen den Weg"},
                                          {"", "Fällt dabei kein Haus herunter, hast du es geschafft"}}}};
    if (nr == int(SA::Dorfnot)) return &DORFNOT[allein];
    static const Anleitung ZUGABE[] = {{"Die Zugabe!",
                                        "Spielt zusammen das Lied der Spieluhr!",
                                        {{"A", "Schließt sich dein Ring, drück A: Deine Stimme klingt"},
                                         {"", "Erst spielt jeder allein, dann immer zwei, dann alle"},
                                         {"", "Verlieren kann man hier nicht. Hört gut zu!"}}},
                                       {"Die Zugabe!",
                                        "Spiel das Lied der Spieluhr!",
                                        {{"A", "Schließt sich dein Ring, drück A: Deine Stimme klingt"},
                                         {"", "Das Lied hat drei Teile"},
                                         {"", "Verlieren kann man hier nicht. Hör gut zu!"}}}};
    if (nr == int(SA::Zugabe)) return &ZUGABE[allein];
    static const Anleitung PST[] = {{"Pst!",
                                     "Bringt Opa Granit seine Kuschelsachen!",
                                     {{"S", "Schnarcht er laut: lauft! Lasst los, sobald oben „Gleich …“ steht"},
                                      {"", "Macht er die Augen auf, muss jeder stillstehen"},
                                      {"R", "Rennen ist schneller, aber ihr rutscht dann ein Stück weiter"}}},
                                    {"Pst!",
                                     "Bring Opa Granit seine Kuschelsachen!",
                                     {{"S", "Schnarcht er laut: lauf! Lass los, sobald oben „Gleich …“ steht"},
                                      {"", "Macht er die Augen auf, musst du stillstehen"},
                                      {"R", "Rennen ist schneller, aber du rutschst dann ein Stück weiter"}}}};
    if (nr == int(SA::Pst)) return &PST[allein];
    static const Anleitung ZAEHNE[] = {{"Zähneputzen!",
                                        "Putzt König Großmaul die Zähne!",
                                        {{"Y", "Am staubigen Zahn halten und schrubben, bis er blitzt"},
                                         {"B", "Er spült: über die Welle springen"},
                                         {"Y", "Zuletzt die Tuba: Zieht nur, solange er Aaaa macht!"}}},
                                       {"Zähneputzen!",
                                        "Putz König Großmaul die Zähne!",
                                        {{"Y", "Am staubigen Zahn halten und schrubben, bis er blitzt"},
                                         {"B", "Er spült: über die Welle springen"},
                                         {"Y", "Zuletzt die Tuba: Zieh nur, solange er Aaaa macht!"}}}};
    if (nr == int(SA::Zaehne)) return &ZAEHNE[allein];
    static const Anleitung MAUL[] = {{"Froschmaul!",
                                      "Macht die Frösche satt!",
                                      {{"A", "Die Zunge schnellt heraus, dorthin, wo der Frosch schaut"},
                                       {"S", "Mit dem Stick dreht ihr euch. Zielt ein Stück voraus!"},
                                       {"A", "Klebt eine Zunge am dicken Brummer? Trefft ihn auch, dann plumpst er"}}},
                                     {"Froschmaul!",
                                      "Mach den Frosch satt!",
                                      {{"A", "Die Zunge schnellt heraus, dorthin, wo der Frosch schaut"},
                                       {"S", "Mit dem Stick drehst du dich. Ziel ein Stück voraus!"},
                                       {"", "Goldene Fliegen zählen dreifach. Zum Schluss kommt der dicke Brummer!"}}}};
    if (nr == int(SA::Froschmaul)) return &MAUL[allein];
    if (nr >= 120 && nr < 120 + int(std::size(MITTEN))) return &MITTEN[nr - 120];
    if (nr > 80 && nr <= 80 + int(std::size(BOSS))) return &BOSS[nr - 81];
    if (nr >= 60 && nr < 60 + int(std::size(AUFGABE))) return &AUFGABE[nr - 60];
    static const Anleitung TORE = {"Fußball!",
                                   "Schießt so viele Tore, wie ihr könnt!",
                                   {{"S", "In den Ball laufen: Er rollt mit euch"},
                                    {"A", "Schießen, halten: Feuerschuss"},
                                    {"A", "Knochlinge umhauen, bevor sie schießen"}}};
    if (nr == int(SA::Fussball) && w.frist()) return &TORE;
    if (nr > 0 && nr <= int(std::size(SPIEL))) return &SPIEL[nr - 1];
    return nullptr;
}
static void stickBild(float x, float y, float r, float zeit) {
    DrawCircleV({x, y}, r + 2, {235, 228, 250, 255});
    DrawCircleV({x, y}, r, {72, 56, 110, 255});
    const Vector2 m{x + cosf(zeit * 3) * r * .3f, y + sinf(zeit * 3) * r * .3f};
    DrawCircleV({m.x, m.y + 2}, r * .58f, {46, 36, 74, 255});
    DrawCircleV(m, r * .58f, {200, 188, 230, 255});
    DrawCircleV(m, r * .36f, {158, 144, 194, 255});
}
// g: Größe, 1 für die große Tafel, kleiner in der Pause
static bool tafelBild(const Welt& w, int nr, float y, float g, float zeit) {
    const Anleitung* t = tafelVon(w, nr);
    if (!t) return false;
    int n = 0;
    float breit = std::max(MeasureTextEx(schrift, t->name, 56 * g, 0).x, MeasureTextEx(schrift, t->ziel, 37 * g, 0).x);
    float zb = 0;
    for (auto& q : t->zeile)
        if (q.taste) n++, zb = std::max(zb, MeasureTextEx(schrift, q.text, 33 * g, 0).x);
    breit = std::max(breit, zb + 100 * g) + 90 * g;
    const float hoch = (140 + n * 56 + 8) * g, links = 640 - (zb + 100 * g) / 2;
    DrawRectangleRounded({640 - breit / 2, y, breit, hoch}, .14f, 8, {40, 30, 62, 238});
    viewText(t->name, 640, y + 16 * g, 56 * g, {255, 238, 170, 255}, 1);
    viewText(t->ziel, 640, y + 82 * g, 37 * g, WHITE, 1);
    for (int i = 0; i < n; i++) {
        const auto& q = t->zeile[i];
        const float zy = y + (146 + i * 56) * g;
        static const Color F[4] = {{206, 62, 66, 255}, {214, 150, 40, 255}, {52, 160, 84, 255}, {52, 160, 84, 255}};
        if (nr > 80) DrawRectangleRounded({links - 16 * g, zy - 5 * g, 104 * g, 46 * g}, .5f, 8, F[nr == 120 && i < 2 ? 1 - i : nr == 121 ? i < 2 : i]);
        if (q.taste[0] == 'S')
            stickBild(links + 36 * g, zy + 17 * g, 21 * g, zeit);
        else if (q.taste[0])
            viewTasten(q.taste, links + 36 * g, zy - 3 * g, 40 * g, WHITE, 1);
        else
            DrawTexturePro(tZeichen, zei(3), {links + 17 * g, zy - 2 * g, 38 * g, 38 * g}, {}, 0, WHITE);
        viewText(q.text, links + 100 * g, zy, 33 * g, {232, 226, 246, 255});
    }
    return true;
}
bool viewTafel(const Welt& w, int nr, float zeit) {
    const Anleitung* t = tafelVon(w, nr);
    if (!t) return false;
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, uint8_t(120 * std::min(1.f, zeit * 5))});
    tafelBild(w, nr, 150 + 40 * std::max(0.f, 1 - zeit * 6), 1, zeit);
    if (zeit > .7f) viewTasten("Los geht's mit A", 640, 560 + 4 * sinf(zeit * 4), 42, {190, 255, 200, 255}, 1);
    return true;
}
void viewPause(const Welt& w, int wohin, bool fehlt, bool musik, float bHalten, float zeit, bool tauschen, bool abgeben) {
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 150});
    const bool rat = !fehlt && tafelNr(w);  // was hier zu tun ist
    if (rat) {
        DrawRectangleRounded({60, 8, 1160, 138}, .2f, 8, {40, 30, 62, 238});
        const Anleitung* t = tafelVon(w, tafelNr(w));
        tafelBild(w, tafelNr(w), 156, t && t->zeile[3].taste ? .61f : .72f, zeit);  // vier Zeilen: etwas kleiner, sonst verdeckt sie die Tasten
    }
    viewText("Pause", 640, rat ? 12 : 132, rat ? 48 : 88, WHITE, 1);
    if (fehlt) viewText("Ein Controller fehlt. Bitte verbinden!", 640, 92, 34, {255, 220, 120, 255}, 1);
    viewTasten(TextFormat("Plus: weiter%s   X Musik %s   Y Optionen   B halten: %s", tauschen ? "   A Waffe tauschen" : "", musik ? "aus" : "an",
                          wohin == 2 ? "zur Auswahl" : wohin ? "zum Menü" : "zur Karte"),
               640, rat ? 62 : 240, 34, WHITE);
    if (abgeben) {  // jeder für sich: wer aufhört und wer wieder mitspielt
        bool weg = false;
        for (bool q : viewAbgegeben) weg |= q;
        viewTasten(weg ? "ZL  Computer übernimmt oder ich spiele wieder" : "ZL  Ich höre auf, der Computer übernimmt", 640, rat ? 102 : 292, 30, {255, 220, 140, 255});
    }
    if (bHalten > 0) {
        const float y = rat ? 132 : 332;
        DrawRectangleRounded({480, y, 320, 18}, 1, 8, {92, 76, 122, 255});
        DrawRectangleRounded({482, y + 2, std::max(14.f, 316 * std::min(1.f, bHalten)), 14}, 1, 8,
                             {255, 150, 110, 255});
    }
    viewHilfe(w);
}
