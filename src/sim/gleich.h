// Winkelfunktionen, die auf jedem Gerät bis aufs letzte Bit dasselbe ergeben. Nur Grundrechenarten und Wurzel: Die sind überall gleich,
// sinf & Co. sind es nicht, jede Bibliothek rundet anders. In src/sim deshalb nie std::sin, std::cos, std::atan2 … nehmen, sonst läuft
// eine Aufnahme von der Konsole am PC anders ab. fmod und remainder sind immer genau und dürfen bleiben. Prüft tests/test_gleich.cpp
#pragma once
#include <cmath>
namespace sim {
namespace gleich {
constexpr double PI_2 = 1.5707963267948966, PI_4 = .7853981633974483;
struct Rest {
    double r;  // -pi/4 bis pi/4
    int viertel;
};
inline Rest rest(float x) {
    double d = double(x);
    if (!(d < 1e8 && d > -1e8)) d = d - d == 0 ? std::fmod(d, 4 * PI_2) : 0;  // riesig, unendlich oder keine Zahl
    const double n = d * (1 / PI_2);
    const int k = int(n < 0 ? n - .5 : n + .5);
    return {d - double(k) * PI_2, k & 3};
}
inline double s(double r) {  // angepasste Reihen, Fehler unter 2e-8, weniger als float unterscheidet
    const double q = r * r;
    return r + r * q * ((-.16666664663936132 + q * .008332748402381868) + q * q * -.00019587899623034382);
}
inline double c(double r) {
    const double q = r * r;
    return (1 - .5 * q) + q * q * ((.04166669407102233 + q * -.001389020983169865) + q * q * 2.4795175360532145e-05);
}
inline double bogen(double y, double x) {
    const double ay = y < 0 ? -y : y, ax = x < 0 ? -x : x;
    const bool steil = ay > ax;
    const double kurz = steil ? ax : ay, lang = steil ? ay : ax;
    if (!(lang > 0)) return std::signbit(x) ? std::copysign(2 * PI_2, y) : y;
    const bool halb = kurz > lang * .41421356237309503;  // tan(22,5 Grad): darüber von 45 Grad aus rechnen
    const double t = halb ? (kurz - lang) / (kurz + lang) : kurz / lang, q = t * t;
    double a = t * (.9999999993921089 + q * (-.33333307493412734 + q * (.1999821079664511 + q * (-.14239982901563336 + q * (.10572814346974474 + q * (-.06033241368292328))))));
    if (halb) a += PI_4;
    if (steil) a = PI_2 - a;
    if (std::signbit(x)) a = 2 * PI_2 - a;
    return std::copysign(a, y);
}
}  // namespace gleich
inline float sinus(float x) {
    const auto [r, k] = gleich::rest(x);
    const double w = k & 1 ? gleich::c(r) : gleich::s(r);
    return float(k & 2 ? -w : w);
}
inline float kosinus(float x) {
    const auto [r, k] = gleich::rest(x);
    const double w = k & 1 ? gleich::s(r) : gleich::c(r);
    return float(k == 1 || k == 2 ? -w : w);
}
inline float arctan2(float y, float x) { return float(gleich::bogen(double(y), double(x))); }
inline float arccos(float x) {  // außerhalb von -1 bis 1 der Rand, nie „keine Zahl“
    const double d = x < -1 ? -1. : x > 1 ? 1. : double(x);
    return float(gleich::bogen(std::sqrt((1 - d) * (1 + d)), d));
}
inline float arcsin(float x) {
    const double d = x < -1 ? -1. : x > 1 ? 1. : double(x);
    return float(gleich::bogen(d, std::sqrt((1 - d) * (1 + d))));
}
inline float laengeXY(float x, float y) { return float(std::sqrt(double(x) * double(x) + double(y) * double(y))); }
}  // namespace sim
