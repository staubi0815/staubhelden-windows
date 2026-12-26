// raylibs Kern, dazu das, was er selbst nicht kann: gezeichnet wird immer in 1280 x 720 Punkten, das Fenster darf feiner sein.
// Und ein Zielbild mit mehreren Proben je Bildpunkt für glatte Kanten.
// raylib malt sonst alles Flache (Schrift, Zeichen, Karten) ungeglättet ins Fenster. Darum bekommen drei seiner Befehle eine Hülle.
#define BeginDrawing rohBeginn
#define EndDrawing rohEnde
#define EndTextureMode rohBildEnde
#include "rcore.c"
#undef BeginDrawing
#undef EndDrawing
#undef EndTextureMode
#include "raylib_kern.h"
void BeginDrawing(void);
void EndDrawing(void);
void EndTextureMode(void);
static unsigned aF, aR[2];                         // die Anzeige: so groß wie das Fenster, mehrere Proben je Punkt
static int aSoll, aIst, aB, aH, aMalt;
void kernAnzeige(int n) { aSoll = n; }
void kernAnzeigeFertig(void) {  // ab jetzt steht das Bild im Fenster
    if (!aMalt) return;
    aMalt = 0;
    rlDrawRenderBatchActive();
    kernAufloesen(aF, 0, aB, aH);
}
void BeginDrawing(void) {
    rohBeginn();
    const int b = CORE.Window.currentFbo.width, h = CORE.Window.currentFbo.height;
    if (aIst != aSoll || aB != b || aH != h) {
        if (aF) kernProbenWeg(aF, aR);
        int n = aSoll;
        aF = kernProben(b, h, &n, aR, 0), aIst = aSoll, aB = b, aH = h;
    }
    aMalt = aF != 0;
    if (aMalt) glBindFramebuffer(GL_FRAMEBUFFER, aF);
}
void EndTextureMode(void) {
    rohBildEnde();
    if (aMalt) glBindFramebuffer(GL_FRAMEBUFFER, aF);
}
void EndDrawing(void) {
    kernAnzeigeFertig();
    rohEnde();
}
void kernFenster(int b, int h) {
    int w = 0, g = 0;
    SDL_GetWindowSize(platform.window, &w, &g);
    if (w != b || g != h) SDL_SetWindowSize(platform.window, b, h);
    if (w == b && g == h && CORE.Window.screen.width == 1280 && CORE.Window.render.width == b) return;
    SetupViewport(b, h);
    CORE.Window.screen.width = 1280, CORE.Window.screen.height = 720;
    CORE.Window.currentFbo.width = b, CORE.Window.currentFbo.height = h;
    CORE.Window.screenScale = MatrixScale(b / 1280.f, h / 720.f, 1);
    rlSetFramebufferWidth(b), rlSetFramebufferHeight(h);
}
static int voll;
int kernVoll(void) { return voll; }
void kernVollbild(int an) {  // immer Full HD, den Rest macht der Bildschirm
    SDL_DisplayMode m = {0};
    m.w = 1920, m.h = 1080;
    if (an) SDL_SetWindowDisplayMode(platform.window, &m);
    voll = !SDL_SetWindowFullscreen(platform.window, an ? SDL_WINDOW_FULLSCREEN : 0) && an;
}
unsigned kernProben(int b, int h, int *n, unsigned r[2], int tiefe) {
    int hoechstens = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &hoechstens);
    if (*n > hoechstens) *n = hoechstens;
    if (*n < 2) return 0;
    unsigned f = 0;
    glGenFramebuffers(1, &f), glGenRenderbuffers(tiefe ? 2 : 1, r);
    glBindRenderbuffer(GL_RENDERBUFFER, r[0]);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, *n, GL_RGBA8, b, h);
    if (tiefe) {
        glBindRenderbuffer(GL_RENDERBUFFER, r[1]);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, *n, GL_DEPTH_COMPONENT24, b, h);
    }
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, f);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, r[0]);
    if (tiefe) glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, r[1]);
    const int gut = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!gut) kernProbenWeg(f, r), f = 0;
    return f;
}
void kernProbenWeg(unsigned f, unsigned r[2]) {
    if (f) glDeleteFramebuffers(1, &f);
    glDeleteRenderbuffers(2, r);
    r[0] = r[1] = 0;
}
void kernAufloesen(unsigned von, unsigned nach, int b, int h) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, von);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, nach);
    glBlitFramebuffer(0, 0, b, h, 0, 0, b, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
void kernDeckung(float d) {
    if (d >= 1) {
        glDisable(GL_SAMPLE_COVERAGE);
        return;
    }
    glEnable(GL_SAMPLE_COVERAGE);
    glSampleCoverage(d, GL_FALSE);
}
void kernSchatten(unsigned t) {
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
}
void kernWarte(void) {
    rlDrawRenderBatchActive();
    glFinish();
}
