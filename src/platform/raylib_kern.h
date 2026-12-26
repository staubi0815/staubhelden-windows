#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void kernFenster(int b, int h);                            // jedes Bild vor BeginDrawing: so fein ist das Fenster, gerechnet wird weiter in 1280 x 720
void kernVollbild(int an);
int kernVoll(void);
unsigned kernProben(int b, int h, int* n, unsigned r[2], int tiefe);  // Zielbild mit n Proben je Punkt, 0: geht nicht
void kernAnzeige(int n);       // Schrift und Zeichen glätten: n Proben je Punkt, gilt ab dem nächsten BeginDrawing
void kernAnzeigeFertig(void);  // vor einem Bildschirmfoto
void kernProbenWeg(unsigned f, unsigned r[2]);
void kernAufloesen(unsigned von, unsigned nach, int b, int h);  // die Proben zu einem Bild mitteln
void kernDeckung(float d);                                      // nur dieser Anteil der Proben wird gemalt: durchscheinend ohne Punktmuster
void kernSchatten(unsigned t);  // die Karte vergleicht selbst und mischt vier Punkte: weiche Schattenränder
void kernWarte(void);  // bis die Grafik wirklich fertig ist, nur zum Messen
#ifdef __cplusplus
}
#endif
