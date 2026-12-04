// tests_swd/t_wdot.cpp - SweepDiv 1.6.0 / lsMFI 1.7.0 wave dots (Rassul 2026-12-04 12:01-12:04 CT "place a dot on the highest point of the mfi in the
// rly or cob wave", "for bearish, find the highest, for bullsh, the lowest"): parseRlw (the LRA_RLW_ text lsSweepCobZig 1.36.0 publishes) and waveDots;
// with a bars file (t o h l c v, bar END): the real ES 12-04 bearish Rly 11:00 -> 11:42 gets its dot on 11:03 (MFI 80).
// Build: g++ -std=c++17 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation -I.. t_wdot.cpp -o t && ./t [es_1204_bars.txt]
#include "../SweepCobLogic.h"
#include "../SweepDiv.h"
#include <cstdio>
#include <fstream>
static int ok = 0, bad = 0;
static void C(bool c, const char* m) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", m); } }
int main(int argc, char** argv) {
    using namespace swd;
    std::vector<RlWave> W;
    C(parseRlw("5000|100,400,-1;700,900,1;", 5500, W) && W.size() == 2 && W[0].ts == 100 && W[0].te == 400 && W[0].dir == -1 && W[1].dir == 1, "parse two waves");
    C(!parseRlw("5000|100,400,-1;", 70000, W) && !parseRlw("x|1,2,1;", -1, W) && !parseRlw("5000|100,50,1;", -1, W) && !parseRlw("5000|1,2,3;", -1, W), "stale / garbled / backwards / bad side refused");
    C(parseRlw("5000|", -1, W) && W.empty(), "no waves = empty, not an error");
    std::vector<Bar> B(10); std::vector<double> I = { 50, 60, 85, 70, 40, 20, 35, 10, 30, 55 }; for (int i = 0; i < 10; ++i) B[(size_t)i].t = 1000 + i * 180;
    std::vector<RlWave> X = { { 1000 + 1 * 180, 1000 + 5 * 180, -1 }, { 1000 + 5 * 180, 1000 + 9 * 180, 1 } };
    std::vector<WDot> D = waveDots(B, I, X);
    C(D.size() == 2 && D[0].i == 2 && D[0].dir == -1, "bearish wave: the HIGHEST MFI (85 at 2)");
    C(D[1].i == 7 && D[1].dir == 1, "bullish wave: the LOWEST MFI (10 at 7)");
    I[2] = NAN; D = waveDots(B, I, X); C(D[0].i == 3, "a missing value is skipped");
    X.push_back({ 99999, 100000, 1 }); C(waveDots(B, I, X).size() == 2, "a wave off the chart's candles: no dot");
    if (argc > 1) {   // the real ES 12-04: the waves as lsSweepCobZig's live view sees them
        std::ifstream in(argv[1]); std::vector<swc::Bar> R; swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) R.push_back(b);
        swc::Engine E; E.setMarket("ES", 0.25, 180); for (size_t i = 0; i + 1 < R.size(); ++i) E.addBar(R[i]); swc::Bar f = R.back(); const swc::Engine V = swc::liveView(E, &f);
        std::vector<Bar> S; for (const swc::Bar& x : V.B) { Bar y; y.t = x.t; y.o = x.o; y.h = x.h; y.l = x.l; y.c = x.c; y.v = x.v; S.push_back(y); }
        const std::vector<double> M = osc(S, MFI); std::vector<RlWave> RW;
        for (const swc::Wave& w : V.W) if ((w.rly || w.cob) && w.s >= 0 && w.e >= 0) RW.push_back({ V.B[(size_t)w.s].t, V.B[(size_t)w.e].t, w.dir > 0 ? 1 : -1 });
        bool found = false; for (const WDot& d : waveDots(S, M, RW)) if (d.dir < 0 && S[(size_t)d.i].t % 86400 == 11 * 3600 + 3 * 60) { found = true; std::printf("  ES 11:03 MFI %.0f\n", M[(size_t)d.i]); }
        C(found, "real ES 12-04: the bearish Rly 11:00 -> 11:42 dot on 11:03 (its highest MFI)"); }
    std::printf("t_wdot: %d passed, %d failed\n", ok, bad); return bad ? 1 : 0;
}
