// „So geht's": eine Tafel vor jedem Minispiel und bei neuen Aufgaben, dieselbe steht in der Pause. Teil von view.cpp
struct Anleitung {
    const char *name, *ziel;
    struct {
        const char *taste, *text;  // „S“ ist der Stick, leer ein Punkt
    } zeile[3];
};
// ab 1: Minispiele (SA), ab 60: Aufgaben auf dem Kampfplatz, ab 80: Bosse (BA). 0: nichts zu erklären
int tafelNr(const Welt& w) {
    if (!w.level || w.kampf < 0 || w.gewonnen || w.verloren || w.imDorf()) return 0;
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
          {"Y", "Am Katapult halten: laden, dann mit dem Stick zielen"},
          {"", "Loslassen: Schuss!"}}},
        {"Hilfe! Ohne Bremse!",
         "Lenkt den Karren zusammen ins Tal!",
         {{"S", "Hoch und runter: Alle lehnen sich, so lenkt ihr"}, {"B", "Vor Baumstämmen hüpfen, am besten alle"}}},
        {"Schleimritt!",
         "Holt euch die Fahnen von den Kobolden zurück!",
         {{"S", "Hüpfen"}, {"A", "Halten und loslassen: großer Satz"}, {"", "Hüpft auf Kobolde, wenn sie müde sind"}}},
        {"Ein Moorkrake!",
         "Gebt ihm Pfeffer, bis er niest!",
         {{"Y", "Am Arm halten: ziehen, dann geht das Maul auf"},
          {"Y", "Am Pfeffer halten: Sack holen"},
          {"A", "Den Sack ins offene Maul werfen"}}},
        {"Das wandernde Gebüsch!",
         "Schleicht im Busch an den Eulen vorbei!",
         {{"S", "Alle zusammen in eine Richtung schieben"},
          {"", "Schaut eine Eule her: loslassen und stillhalten!"},
          {"A", "Kitzelt die Nase? Schnell zuhalten!"}}},
        {"Die Brückenbauer!",
         "Baut die Brücken, bevor das Wasser kommt!",
         {{"Y", "Am Steinhaufen halten: Stein holen"},
          {"Y", "Am Bach: Stein hinlegen"},
          {"A", "Stein zu einem Freund oder in den Bach werfen"}}},
        {"Schlittenfahrt!",
         "Fahrt der großen Schneekugel davon!",
         {{"S", "Lenken"}, {"B", "Über Baumstämme und Robben hüpfen"}, {"", "Um Felsen herumfahren"}}},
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
         "Rollt zusammen durch die Halle!",
         {{"S", "Dorthin laufen, wohin sie rollen soll: hoch ist vorwärts"},
          {"B", "Über die Balken springen"},
          {"", "Nicht zu weit an den Rand, sonst rutscht ihr ab"}}},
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
          {"A", "Auf einen Turm hauen: Er hilft sofort"},
          {"", "Wer Torte klaut, muss gefangen werden"}}},
        {"Die Riesenarmbrust!",
         "Beschützt die Mauer!",
         {{"S", "Links und rechts: zielen"},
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
        {"Lanzenstechen!",
         "Stoßt dem Knochenritter die Rüstung ab!",
         {{"S", "Durch die goldenen Ringe reiten: Schwung für alle"},
          {"B", "Über die Hürden springen"},
          {"A", "Zustoßen, wenn sich der weiße Ring schließt"}}},
        {"Nachts im Heckengarten!",
         "Sammelt alle Noten, dann ist das Lied wieder ganz!",
         {{"S", "Über die Noten laufen. Geistern aus dem Weg gehen"},
          {"A", "Schlagen macht Geister schwindlig. Mit B drüberspringen"},
          {"", "Goldene Glocke: Jetzt haben die Geister Angst!"}}},
        {"Plankenhüpfen!",
         "Kommt alle über das Wasser!",
         {{"B", "Von Planke zu Planke springen"},
          {"", "Nicht stehen bleiben: Mit euch sinkt die Planke"},
          {"", "Wer ins Wasser fällt, kommt in einer Blase zurück"}}},
        {"Floßfahrt!",
         "Das Floß treibt dorthin, wo die meisten stehen!",
         {{"S", "Alle auf eine Seite laufen: So lenkt ihr"},
          {"", "Felsen ausweichen, Glocken einsammeln"},
          {"A", "Krabben hinunterhauen, sie machen das Floß schief"}}},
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
         {{"", "Am Kranz entlanglaufen dreht das Licht, zu zweit schneller"},
          {"", "Staubschiffe anleuchten, bis sie zerfallen"},
          {"A", "Staub von der Linse wischen"}}},
        {"Schiffsfahrt!",
         "Jeder packt an, die Plätze sind frei!",
         {{"S", "Am Steuerrad hoch und runter: an Felsen vorbei"},
          {"", "Kugel aus der Kiste zur Kanone tragen"},
          {"A", "An der Kanone: schießen. Am Leck: flicken"}}},
        {"Sandburg!",
         "Baut einen Wall, bevor die Flut kommt!",
         {{"A", "Am Sandhaufen schaufeln, am Wall ausleeren"},
          {"A", "Ohne Eimer am Wall: festklopfen"},
          {"", "Kommt die Welle: dahinterstellen und stemmen"}}},
        {"Lauf!",
         "Rennt nach rechts, die Lava kommt!",
         {{"B", "Über Spalten springen. Breite? Erst auf den Dampf!"},
          {"A", "Geröll weghauen"},
          {"", "Mäuse antippen, dann laufen sie mit"}}},
        {"Lorenfahrt!",
         "Sammelt Edelsteine, sonst bleibt das Tor zu!",
         {{"S", "Hoch und runter: Gleis wechseln"},
          {"B", "Über Lücken hüpfen"},
          {"A", "Felsen und Fledermäuse weghauen. Balken ausweichen!"}}},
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
         {{"B", "Auf dem Schleimkönig im Takt hüpfen"},
          {"Y", "Eis, Glut oder den Kopf holen und hinbringen"},
          {"A", "Werfen! Glut ist heiß, die trägt man nicht lange"}}},
        {"Der Drachenflug!",
         "Klopft ihm die Staubflusen vom Rücken, sonst muss er niesen!",
         {{"A", "Flusen herunterklopfen, X wirbelt rundum"},
          {"B", "Hickst er, kommt eine Welle: drüberspringen"},
          {"Y", "Im Sturzflug an einer Rückenzacke festhalten"}}}};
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
                                         {"", "Nicht stehen bleiben: Mit dir sinkt die Planke"},
                                         {"", "Fällst du ins Wasser, bringt dich eine Blase zurück"}}},
                                       {"Floßfahrt!",
                                        "Das Floß treibt dorthin, wo du stehst!",
                                        {{"S", "Auf eine Seite laufen: So lenkst du"},
                                         {"", "Felsen ausweichen, Glocken einsammeln"},
                                         {"A", "Krabben hinunterhauen, sie machen das Floß schief"}}},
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
                                        {{"", "Am Kranz entlanglaufen dreht das Licht"},
                                         {"", "Staubschiffe anleuchten, bis sie zerfallen"},
                                         {"A", "Staub von der Linse wischen"}}},
                                       {"Schiffsfahrt!",
                                        "Heute bist du die ganze Mannschaft!",
                                        {{"S", "Am Steuerrad hoch und runter: an Felsen vorbei"},
                                         {"A", "An der Kanone: schießen. Sie lädt langsam selbst nach"},
                                         {"A", "Am Leck: dreimal klopfen, dann ist es dicht"}}},
                                       {"Sandburg!",
                                        "Bau einen Wall, bevor die Flut kommt!",
                                        {{"A", "Am Sandhaufen schaufeln, am Wall ausleeren"},
                                         {"A", "Ohne Eimer am Wall: festklopfen"},
                                         {"", "Kommt die Welle: dahinterstellen und stemmen"}}},
                                       {"Lauf!",
                                        "Renn nach rechts, die Lava kommt!",
                                        {{"B", "Über Spalten springen. Breite? Erst auf den Dampf!"},
                                         {"A", "Geröll weghauen"},
                                         {"", "Mäuse antippen, dann laufen sie mit"}}},
                                       {"Lorenfahrt!",
                                        "Sammle Edelsteine, sonst bleibt das Tor zu!",
                                        {{"S", "Hoch und runter: Gleis wechseln"},
                                         {"B", "Über Lücken hüpfen"},
                                         {"A", "Felsen und Fledermäuse weghauen. Balken ausweichen!"}}},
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
                                        {{"B", "Auf dem Schleimkönig im Takt hüpfen"},
                                         {"Y", "Eis, Glut oder den Kopf holen und hinbringen"},
                                         {"A", "Werfen! Glut ist heiß, die trägt man nicht lange"}}},
                                       {"Der Drachenflug!",
                                        "Klopf ihm die Staubflusen vom Rücken, sonst muss er niesen!",
                                        {{"A", "Flusen herunterklopfen, X wirbelt rundum"},
                                         {"B", "Hickst er, kommt eine Welle: drüberspringen"},
                                         {"Y", "Im Sturzflug an einer Rückenzacke festhalten"}}}};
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
    static const Anleitung BOSS[] = {{"Der Schüttelbaum!",
                                      "Klopft ihm den Staub aus der Krone!",
                                      {{"", "Aus den Kreisen gehen, da landen Äpfel"},
                                       {"A", "Den goldenen Apfel zurückschlagen"},
                                       {"", "Dreht er sich? Lockt ihn gegen einen Baum am Rand"}}},
                                     {"Der Schleimkönig!",
                                      "Achtet auf seinen Schatten!",
                                      {{"", "Weg vom Schatten, dort landet er"},
                                       {"", "Ist er platt, klebt er fest: draufhauen!"},
                                       {"A", "Dann auch Pustepilze auf ihn schießen"}}},
                                     {"Der große Anklopfer!",
                                      "Er rennt aufs Tor!",
                                      {{"Y", "Rennt er los: am Seil neben dem Tor ziehen"},
                                       {"", "Liegt er im Heu: draufhauen!"},
                                       {"Y", "Am Tor halten: Risse flicken"}}},
                                     {"Der alte Baumriese!",
                                      "Achtet auf den Boden!",
                                      {{"", "Wandert ein Hügel auf euch zu: zur Seite!"},
                                       {"A", "Liegt sein Arm am Boden: draufhauen!"},
                                       {"", "Lockt zwei Wurzeln übereinander, sie verknoten sich"}}},
                                     {"Der Wichtelturm!",
                                      "Bringt den Turm zum Purzeln!",
                                      {{"S", "Schneekugel anschieben, bis sie groß ist"},
                                       {"S", "Dem Turm unter die Füße rollen"},
                                       {"", "Laufen sie in einer Reihe: gegen Eisfelsen locken"}}},
                                     {"Der Brummelyeti!",
                                      "Der Schnee macht ihn dick. Feuer taut ihn auf!",
                                      {{"", "Rollt er: lockt ihn durch ein Feuer"},
                                       {"A", "Ist er nass und klein: draufhauen!"},
                                       {"Y", "An einer Schale halten: Feuer wieder anzünden"}}},
                                     {"Der Knochenritter!",
                                      "Vorn ist die Rüstung dick, hinten offen!",
                                      {{"", "Versteckt er sich hinterm Schild: lauft hinter ihn"},
                                       {"A", "Steckt sein Schwert im Boden: draufhauen!"},
                                       {"A", "Kopf ab? Haut den Kopf, dann stolpert er"}}},
                                     {"Die Kanonengolems!",
                                      "Vorn ist das Rohr dick, von der Seite sind sie weich!",
                                      {{"A", "Liegt eine Kugel da und zischt: zurückschlagen!"},
                                       {"B", "Kommt ein Ring über den Boden: drüberspringen"},
                                       {"A", "Steht der Turm: draufhauen, bis er umpurzelt"}}},
                                     {"Der Einsiedler!",
                                      "Hinten klingt nur das Haus, vorn ist er weich!",
                                      {{"", "Liegt der Krakenarm da: draufstellen, er wirft euch"},
                                       {"B", "Ringe und Anker kommen: drüberspringen"},
                                       {"A", "Kippt er um: alle draufhauen!"}}},
                                     {"Der Drache!",
                                      "Seine Schuppen sind hart, die Nase am Boden ist weich!",
                                      {{"", "Holt er Luft: hinter einen Felsen, da ist es golden"},
                                       {"A", "Liegt der Kopf am Boden: alle draufhauen!"},
                                       {"B", "Hickst er: über die Ringe springen"}}},
                                     {"Der Staubkönig!",
                                      "Weicht aus! Hustet er, haut drauf!",
                                      {{"", "Zieht er euch an: weglaufen, danach hustet er"},
                                       {"A", "Bleibt seine Riesenhand liegen: draufhauen!"},
                                       {"Y", "Im Sturm am Klangstein halten: spielen"}}},
                                     {"Kettenkarl!",
                                      "Seine Kugel ist schwer, aber langsam!",
                                      {{"", "Kreist die Kugel: Abstand halten"},
                                       {"B", "Fegt die Kette über den Boden: drüberspringen"},
                                       {"A", "Steckt die Kugel fest: draufhauen!"}}},
                                     {"Hammerhans!",
                                      "Weg von den roten Kreisen!",
                                      {{"B", "Die Bodenwelle kommt: drüberspringen"},
                                       {"", "Beim Erdriss zwischen die Streifen stellen"},
                                       {"A", "Steckt der Hammer fest: draufhauen!"}}},
                                     {"Bumerang-Bert!",
                                      "Was er wirft, kommt auch zurück!",
                                      {{"", "Aus der roten Bahn gehen"},
                                       {"A", "Auf dem Rückweg den Bumerang schlagen"},
                                       {"", "Dann knallt er Bert an den Hut: draufhauen!"}}},
                                     {"Der Goldritter!",
                                      "Er kämpft mit allen vier Waffen!",
                                      {{"", "Schaut, welche Waffe er gerade nimmt"},
                                       {"B", "Kette und Bodenwelle: drüberspringen"},
                                       {"A", "Bumerang zurückschlagen, Pausen nutzen"}}}};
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
    if (nr > 80 && nr <= 80 + int(std::size(BOSS))) return &BOSS[nr - 81];
    if (nr >= 60 && nr < 60 + int(std::size(AUFGABE))) return &AUFGABE[nr - 60];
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
void viewPause(const Welt& w, int wohin, bool fehlt, bool musik, float bHalten, float zeit) {
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 150});
    const bool rat = !fehlt && tafelNr(w);  // was hier zu tun ist
    if (rat) {
        DrawRectangleRounded({60, 8, 1160, 138}, .2f, 8, {40, 30, 62, 238});
        tafelBild(w, tafelNr(w), 156, .72f, zeit);
    }
    viewText("Pause", 640, rat ? 14 : 180, rat ? 68 : 96, WHITE, 1);
    if (fehlt) viewText("Ein Controller fehlt. Bitte verbinden!", 640, 146, 34, {255, 220, 120, 255}, 1);
    viewTasten(TextFormat("Plus: weiter      X Musik %s      Y Optionen      B halten: %s", musik ? "aus" : "an",
                          wohin == 2 ? "zur Auswahl" : wohin ? "zum Menü" : "zur Karte"),
               640, rat ? 90 : 300, 36, WHITE);
    if (bHalten > 0) {
        const float y = rat ? 132 : 356;
        DrawRectangleRounded({480, y, 320, 18}, 1, 8, {92, 76, 122, 255});
        DrawRectangleRounded({482, y + 2, std::max(14.f, 316 * std::min(1.f, bHalten)), 14}, 1, 8,
                             {255, 150, 110, 255});
    }
    viewHilfe(w);
}
