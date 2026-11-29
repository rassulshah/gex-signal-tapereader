// t_segfill.cpp -- zzd::Engine::segFill (lsZzoCombo 3.3.2, Rassul 2026-11-29 17:48 CT: the pane drew nothing for the first waves of the
// evening): with segFill a session part with under 3 same-way waves takes its normal from earlier parts of the same kind. Real ES bars
// (../tests_sweepcob/es_bars.txt). Off = byte-for-byte the old engine (lsCobSignal, ZZO Delta / Volume, BookFlow keep it off).
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_segfill.cpp -o t_segfill && ./t_segfill
#include "../ZzoDeltaLogic.h"
#include <cstdio>
#include <fstream>
static int fails = 0, passes = 0;
static void C(bool ok, const char* what) { if (ok) ++passes; else { ++fails; std::printf("FAIL %s\n", what); } }
int main() {
    std::vector<zzd::Bar> B; { std::ifstream in("../tests_sweepcob/es_bars.txt"); long long t; double o, h, l, c, v;
        while (in >> t >> o >> h >> l >> c >> v) { zzd::Bar b; b.t = t; b.h = (long long)std::llround(h / 0.25); b.l = (long long)std::llround(l / 0.25); b.vol = (long long)v; b.dlt = 0; b.vap = true; B.push_back(b); } }
    if (B.size() > 5500) B.erase(B.begin(), B.end() - 5500);   // under MAX_BARS: no trim, so the two engines hold the same waves
    C(B.size() == 5500, "bars loaded");
    zzd::Engine A, F; A.revBars = F.revBars = zzd::COMBO_REV_BARS; F.segFill = true; A.setMarket("ES", 180); F.setMarket("ES", 180);
    for (const zzd::Bar& b : B) { A.addBar(b); F.addBar(b); }
    C(A.W.size() == F.W.size() && A.W.size() > 300, "the same waves either way");
    long onNoOld = 0, onNoNew = 0, filled = 0, rthDiff = 0, shapeDiff = 0, changedHad = 0, on = 0;
    for (size_t k = 0; k < A.W.size() && k < F.W.size(); ++k) { const zzd::Wave& a = A.W[k]; const zzd::Wave& f = F.W[k];
        if (a.s != f.s || a.e != f.e || a.dir != f.dir || a.vol != f.vol || a.seg != f.seg) ++shapeDiff;
        const int kd = zzd::Engine::kindOf(a.seg);
        if (kd == svl::RTH) { if (a.hasV != f.hasV || a.medV != f.medV) ++rthDiff; continue; }
        ++on; if (!a.hasV) ++onNoOld; if (!f.hasV) ++onNoNew;
        if (!a.hasV && f.hasV) ++filled;
        if (a.hasV && (!f.hasV || a.medV != f.medV)) ++changedHad; }
    std::printf("waves %zu, outside RTH %ld: without a normal %ld before, %ld now (%ld filled)\n", A.W.size(), on, onNoOld, onNoNew, filled);
    C(shapeDiff == 0, "wave shapes, volumes and session parts identical");
    C(rthDiff == 0, "RTH waves: the normal is unchanged");
    C(changedHad == 0, "a wave that had a normal keeps exactly that normal");
    C(filled > 20 && onNoNew < onNoOld / 4, "most first-waves-of-the-evening now have a normal");
    // the live wave follows the same rule: stop right after a 5:00 PM open and ask for the view
    { size_t cut = 0; for (size_t i = B.size() - 200; i > 500; --i) { const long long sec = ((B[i].t % 86400) + 86400) % 86400; if (sec == 17 * 3600 + 180 * 6) { cut = i; break; } }
      zzd::Engine G, H; G.revBars = H.revBars = zzd::COMBO_REV_BARS; H.segFill = true; G.setMarket("ES", 180); H.setMarket("ES", 180);
      for (size_t i = 0; i < cut; ++i) { G.addBar(B[i]); H.addBar(B[i]); }
      zzd::Bar fb = B[cut]; const std::vector<zzd::Wave> vg = G.view(&fb), vh = H.view(&fb);
      C(cut > 0 && !vg.empty() && vg.size() == vh.size() && vh.back().live, "a live wave 18 minutes after the 5:00 PM open");
      C(!vg.back().hasV && vh.back().hasV && vh.back().medV > 0, "old rule: the live wave has no normal (nothing drawn); new: it has one"); }
    std::printf(fails ? "t_segfill: %d FAILED\n" : "t_segfill: all %d passed\n", fails ? fails : passes);
    return fails ? 1 : 0;
}
