// t_rev.cpp - SweepCobLogic 1.13.0 (Rassul 2026-12-02 13:45-14:03 CT "the rev should fit the conditions of the blue bar", "here should be a rev"):
// the Rev = the first blue-dot candle after a Pb / Lvp. Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_rev.cpp -o t_rev && ./t_rev [ES bars file]
#include "../SweepCobLogic.h"
#include <cstdio>
#include <ctime>
#include <fstream>
static int fails = 0; static void C(bool c, const char* w) { std::printf("%s: %s\n", c ? "PASS" : "FAIL", w); if (!c) ++fails; }
int main(int argc, char** argv) {
    {   // synthetic: 20 calm candles, a down pullback pivot at 18, then candles 19 / 20
        swc::Engine T; T.setMarket("ES", 0.25, 180);
        for (int i = 0; i < 22; ++i) { swc::Bar b; b.t = 1000 + i * 180; b.o = 100; b.c = i % 2 ? 100.5 : 100.0; b.h = 101; b.l = 99.5; T.B.push_back(b); }
        T.B[18].l = 98.5; T.B[18].o = 100; T.B[18].c = 99;                                    // the pivot candle (red)
        T.B[19].o = 99.2; T.B[19].c = 101.5; T.B[19].h = 101.8; T.B[19].l = 99.0;              // green, closes above 18's high (101), low under it, range 2.8
        swc::Wave p; p.s = 10; p.e = 18; p.dir = -1; p.pb = true; T.W.push_back(p);
        swc::markRev(T); C(T.W[0].rev == 19, "the blue-dot candle after the Pb is the Rev");
        T.B[19].c = 100.8; T.B[19].h = 101.0; swc::markRev(T); C(T.W[0].rev == 19, "(1.34.0 \"the 1.2 threshold just like the blue dot\") a green blue-dot candle that does not close above the prior high IS the Rev now");
        T.B[19].c = 99.1; T.B[19].o = 99.3; swc::markRev(T); C(T.W[0].rev != 19, "(1.34.0) a red candle is not (bullish Rev)");
        T.B[19].o = 99.2; T.B[19].c = 101.5; T.B[19].h = 101.8; T.W[0].pb = false; T.W[0].bkt = true; swc::markRev(T); C(T.W[0].rev == 19, "(1.34.0) a bkt pullback (back below the breakout candle's high) sets up a Rev too"); T.W[0].bkt = false; T.W[0].pb = true;
        T.B[18].c = 100.9; T.B[19].c = 101.2; T.B[19].h = 101.3; T.B[19].l = 100.6; T.B[19].o = 100.7; swc::markRev(T); C(T.W[0].rev != 19, "a small candle (Thrust < 1.2, PIC < 1.2) is not");
        T.W[0].pb = false; swc::markRev(T); C(T.W[0].rev == -1, "no Pb / Lvp: no Rev");
    }
    if (argc > 1) {   // ES 2026-12-02: the 1:03 PM Pb (his screenshot) - its pivot candle is the Rev
        std::ifstream in(argv[1]); std::vector<swc::Bar> B; swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b);
        const long long end = (20789LL) * 86400 + 13 * 3600 + 24 * 60; while (!B.empty() && B.back().t > end) B.pop_back();
        swc::Engine E; E.setMarket("ES", 0.25, 180); for (size_t i = 0; i + 1 < B.size(); ++i) E.addBar(B[i]); swc::Bar f = B.back(); const swc::Engine V = swc::liveView(E, &f);
        bool found = false; int revs = 0;
        for (const swc::Wave& w : V.W) { if (w.rev >= 0 && V.B[(size_t)w.rev].t > end - 8 * 3600) ++revs;
            if ((w.pb || w.lvp) && V.B[(size_t)w.e].t == 20789LL * 86400 + 13 * 3600 + 3 * 60) found = w.rev == w.e; }
        C(found, "ES 1:03 PM Pb: its pivot candle (green, Thrust 1.38, PIC 1.96, closed above the prior high) is the Rev");
        std::printf("ES Revs since 5:24 AM: %d\n", revs);
    }
    std::printf("t_rev: %s\n", fails ? "FAILED" : "all passed"); return fails ? 1 : 0;
}
