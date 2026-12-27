// Jeder Hinweis bleibt so lange stehen, dass man ihn lesen kann. Nur für view.cpp
static int woerterIn(const std::string& t) { return t.empty() ? 0 : 1 + int(std::count(t.begin(), t.end(), ' ')); }
static int lesezeit(const std::string& t) { return std::min(170, std::max(40, 16 * woerterIn(t))); }  // Takte
static bool eiliger(const std::string& t) {  // Wer jetzt etwas tun muss, darf nicht warten
    if (woerterIn(t) <= 3) return true;
    for (const char* q : {"pring", "chtung", "chnell", "Weg ", "weg!", "urück", "Duckt"})
        if (t.find(q) != t.npos) return true;
    return false;
}
// Die Zeile ganz oben wechselt mit der Lage. Ein langer Satz, den noch keiner lesen konnte, bleibt noch einen Augenblick
static bool zeileOben = false;  // gerade wird sie gezeichnet
static std::string zeileJetzt;
static int zeileSeit = 0, zeileTakt = 0;
static std::map<std::string, int> zeileGelesen;
static void zeileLeer() { zeileJetzt.clear(), zeileGelesen.clear(), zeileSeit = 0; }
static const char* zeileHalten(const char* neu, int takt) {
    const int seit = takt - zeileTakt;
    if (seit < 0 || seit > 90) zeileLeer();
    zeileTakt = takt;
    if (!zeileJetzt.empty() && seit > 0 && seit <= 90) zeileSeit += seit, zeileGelesen[zeileJetzt] += seit;
    if (zeileJetzt == neu) return neu;
    const std::string n = neu;
    // Zwillinge („nach links", „nach rechts") widersprechen sich: sofort wechseln
    const size_t wort = zeileJetzt.find(' ');
    const bool zwilling = wort != std::string::npos && n.compare(0, wort + 1, zeileJetzt, 0, wort + 1) == 0;
    if (woerterIn(zeileJetzt) > 3 && !zwilling && !eiliger(n) && zeileGelesen[zeileJetzt] < lesezeit(zeileJetzt)) return zeileJetzt.c_str();
    zeileJetzt = n, zeileSeit = 0;
    return neu;
}
