// t_brk.cpp -- SweepCobLogic 1.33.0 (Rassul 2026-12-04 10:06-10:47 CT, GC: "it doesnt need to close through the pivot, its low is below the pivot and
// its high is above the pivot and its range is higher than the bar before it", mockup break-bar.html B "the highest swing high the Rly broke",
// "lets add one more rule, it should be the highest bar in the rally upto that point"). With a bars file: the real GC 12-04 Rly -> 9:51 at 3760.0.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_brk.cpp -o t_brk && ./t_brk [gc_1204_bars.txt [eu_1204_bars.txt]]
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0;
static void C(bool c, const char* m) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", m); } }
int main(int argc, char** argv) {
    swc::Engine E; auto B = [](double o, double h, double l, double c) { swc::Bar b; b.o = o; b.h = h; b.l = l; b.c = c; return b; };
    // GC 12-04 9:27 - 9:51 (real bars): the Rly starts at 9:27 (index 0)
    E.B = { B(3738.8, 3741.3, 3736.2, 3740.1), B(3740.4, 3742.2, 3737.6, 3742.1), B(3741.6, 3749.5, 3741.2, 3749.2), B(3749.4, 3755.9, 3748.3, 3753.2),
            B(3752.9, 3757.7, 3751.8, 3755.8), B(3755.5, 3755.8, 3751.0, 3752.4), B(3752.4, 3756.4, 3751.2, 3754.7), B(3754.6, 3757.8, 3753.9, 3756.9),
            B(3756.7, 3766.4, 3756.7, 3763.3) };
    C(!swc::isBreakBar(E, 6, 3753.0, true, 0), "9:45 straddles 3753.0 with a bigger range but is not the rally's highest bar (9:39 high 3757.7)");
    C(swc::isBreakBar(E, 8, 3760.0, true, 0), "9:51: low 3756.7 at / below 3760.0, high 3766.4 above, range 9.7 > 3.9, the rally's highest");
    C(!swc::isBreakBar(E, 8, 3756.0, true, 0), "9:51 does not straddle 3756.0 (its low 3756.7 is above it)");
    C(swc::isBreakBar(E, 3, 3753.0, true, 0) == false && swc::isBreakBar(E, 2, 3745.0, true, 0), "9:36 range 7.6 < 8.3 (no); 9:33 straddles 3745 with a bigger range and a new high (yes) - no close needed");
    E.B[8].c = 3758.0; C(swc::isBreakBar(E, 8, 3760.0, true, 0), "a close back below the pivot still counts (no close rule)");
    E.B[8].c = 3756.0; C(!swc::isBreakBar(E, 8, 3760.0, true, 0), "(1.34.0 \"the bullish break needs to be a green bar\") a red candle is not a bullish break");
    // bear mirror
    E.B = { B(100, 101, 99.5, 100), B(100, 100.2, 99.6, 99.9), B(99.9, 100.1, 98.0, 98.4) };
    C(swc::isBreakBar(E, 2, 98.5, false, 0) && !swc::isBreakBar(E, 2, 97.5, false, 0), "bear: high above, low below, bigger range, the lowest low so far");
    C(!swc::isBreakBar(E, 0, 98.5, false, 0) && !swc::isBreakBar(E, 9, 98.5, false, 0), "no bar before / out of range");
    if (argc > 1) {   // the real GC chart export (t o h l c v, bar END local seconds): the 10:03 Rly breaks 3760.0 on the 9:51 candle
        std::ifstream in(argv[1]); std::vector<swc::Bar> X; swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) X.push_back(b);
        swc::Engine G; G.setMarket("GC", 0.1, 180); for (size_t i = 0; i + 1 < X.size(); ++i) G.addBar(X[i]); swc::Bar f = X.back(); const swc::Engine V = swc::liveView(G, &f);
        bool found = false; for (size_t k = 0; k < V.W.size(); ++k) if (V.W[k].rly && V.W[k].e >= 0 && (V.B[(size_t)V.W[k].e].t % 86400) == 10 * 3600 + 3 * 60) {
            const swc::BreakPick p = swc::breakPick(V, k); found = p.bar >= 0 && (V.B[(size_t)p.bar].t % 86400) == 9 * 3600 + 51 * 60 && std::fabs(p.lvl - 3760.0) < 1e-6; }
        C(found, "real GC 12-04: the 10:03 Rly's B = the 9:51 candle at 3760.0 (was 9:45 at 3753.0)"); }
    if (argc > 2) {   // (1.34.0) 6E 12-04 (his 11:03 screenshot): the 10:30 Tst pullback; its R = the 10:33 candle (green, PIC 1.75, closed AT the prior high)
        std::ifstream in(argv[2]); std::vector<swc::Bar> X; swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) X.push_back(b);
        swc::Engine G; G.setMarket("EU", 0.00005, 180); for (size_t i = 0; i + 1 < X.size(); ++i) G.addBar(X[i]); swc::Bar f = X.back(); const swc::Engine V = swc::liveView(G, &f);
        bool ok2 = false; for (const swc::Wave& w : V.W) if (w.tst && w.e >= 0 && (V.B[(size_t)w.e].t % 86400) == 10 * 3600 + 30 * 60) ok2 = w.rev >= 0 && (V.B[(size_t)w.rev].t % 86400) == 10 * 3600 + 33 * 60;
        C(ok2, "real 6E 12-04: the 10:30 Tst's R = 10:33 (was 10:45 - it closed AT the prior high, not above)"); }
    std::printf("t_brk: %d passed, %d failed\n", ok, bad); return bad ? 1 : 0;
}
