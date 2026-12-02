// t_base20.cpp - (2026-12-02, Rassul 09:27 CT "use 20 instead like the price wave and remove outliers (typically caused by open and close
// times)") zzd::Engine::base20: the last 20 same-way waves, any session, outliers (above 2.5x / below 0.2x their median) out, the mean
#include "../ZzoDeltaLogic.h"
#include <cstdio>
#include <cmath>
static int fails = 0; static void C(bool c, const char* w) { std::printf("%s: %s\n", c ? "PASS" : "FAIL", w); if (!c) ++fails; }
int main() {
    zzd::Engine E; E.base20 = true;
    for (int k = 0; k < 30; ++k) { zzd::Wave w; w.dir = k % 2 ? -1 : 1; w.seg = k < 15 ? 5 : 9; w.vol = 100 + (k % 7); if (k == 26) w.vol = 1000; if (k == 24) w.vol = 10; E.W.push_back(w); }
    double m = 0; const bool ok = E.baseVol(1, 9, E.W.size(), m);
    double s = 0; int n = 0; for (int k = 29; k >= 0 && n < 20; --k) { if (k % 2) continue; const long long v = E.W[(size_t)k].vol; ++n; if (v <= 250 && v >= 20) s += (double)v; }
    int kept = 0; for (int k = 29, c = 0; k >= 0 && c < 20; --k) { if (k % 2) continue; ++c; const long long v = E.W[(size_t)k].vol; if (v <= 250 && v >= 20) ++kept; }
    C(ok && std::fabs(m - s / kept) < 1e-9, "base20: mean of the up waves across both sessions without the 1000 and the 10");
    zzd::Engine F; for (const zzd::Wave& w : E.W) F.W.push_back(w); double m5 = 0; F.baseVol(1, 9, F.W.size(), m5);
    C(m5 > 0 && std::fabs(m5 - m) > 1e-6, "default engine (lsCobSignal's locked ZZO count) keeps the 5-wave same-session median");
    zzd::Engine G; G.base20 = true; for (int k = 0; k < 6; ++k) { zzd::Wave w; w.dir = 1; w.vol = 100; G.W.push_back(w); } double mg = 0;
    C(G.baseVol(1, 0, 4, mg) == false, "fewer than 5 waves: no ratio yet");
    std::printf("t_base20: %s\n", fails ? "FAILED" : "all passed"); return fails ? 1 : 0;
}
