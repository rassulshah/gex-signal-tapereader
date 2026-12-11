// t_rev.cpp - SweepCobLogic 1.13.0 (Rassul 2026-12-02 13:45-14:03 CT "the rev should fit the conditions of the blue bar", "here should be a rev"):
// the blue-dot candle (revCandle). (1.85.0, Rassul 2026-12-10 20:2x-20:51 CT) the R is now the POC Rev after a Tpoc (markRev; tests in t_rev185.cpp):
// a Pb / Tbo pullback with a blue-dot candle but no Tpoc no longer gets an R. revCandle stays as the blue-dot test.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_rev.cpp -o t_rev && ./t_rev
#include "../SweepCobLogic.h"
#include <cstdio>
static int fails = 0; static void C(bool c, const char* w) { std::printf("%s: %s\n", c ? "PASS" : "FAIL", w); if (!c) ++fails; }
int main() {
    {   // synthetic: 20 calm candles, a down pullback pivot at 18, then candles 19 / 20
        swc::Engine T; T.setMarket("ES", 0.25, 180);
        for (int i = 0; i < 22; ++i) { swc::Bar b; b.t = 1000 + i * 180; b.o = 100; b.c = i % 2 ? 100.5 : 100.0; b.h = 101; b.l = 99.5; T.B.push_back(b); }
        T.B[18].l = 98.5; T.B[18].o = 100; T.B[18].c = 99;                                    // the pivot candle (red)
        T.B[19].o = 99.2; T.B[19].c = 101.5; T.B[19].h = 101.8; T.B[19].l = 99.0;              // green, closes above 18's high (101), low under it, range 2.8
        swc::Wave p; p.s = 10; p.e = 18; p.dir = -1; p.pb = true; T.W.push_back(p);
        C(swc::revCandle(T, 19, 18, 1), "the blue-dot candle after the Pb");
        T.B[19].c = 100.8; T.B[19].h = 101.0; C(swc::revCandle(T, 19, 18, 1), "(1.34.0 \"the 1.2 threshold just like the blue dot\") a green blue-dot candle that does not close above the prior high");
        T.B[19].c = 99.1; T.B[19].o = 99.3; C(!swc::revCandle(T, 19, 18, 1), "(1.34.0) a red candle is not (bullish)");
        T.B[19].o = 99.2; T.B[19].c = 101.5; T.B[19].h = 101.8;
        swc::markRev(T); C(T.W[0].rev == -1, "(1.85.0) a Pb with a blue-dot candle but no Tpoc / P: no R (the R is the POC Rev now)");
        T.W[0].pb = false; T.W[0].bkt = true; swc::markRev(T); C(T.W[0].rev == -1, "(1.85.0) a Tbo pullback: no R either");
        T.B[18].c = 100.9; T.B[19].c = 101.2; T.B[19].h = 101.3; T.B[19].l = 100.6; T.B[19].o = 100.7; C(!swc::revCandle(T, 19, 18, 1), "a small candle (Thrust < 1.2, PIC < 1.2) is not a blue dot");
    }
    std::printf("t_rev: %s\n", fails ? "FAILED" : "all passed"); return fails ? 1 : 0;
}
