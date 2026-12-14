// t_tlpoc195.cpp - Price Wave 1.95.0 (Rassul 2026-12-14 05:55-06:12 CT, tlpoc-rule.html v0.1): a TLpoc also when the pivot candle is WHOLLY past the
// LPoc, as long as its extreme stops within 1 ATR(14) past it (case E); more than 1 ATR past = no (F); a pivot candle still touching the LPoc stays a
// TLpoc however far it goes (D); the allowance short of the LPoc stays (C). Both directions (the bearish case is the bullish one mirrored).
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_tlpoc195.cpp
#include <cmath>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
// as t_tlpoc's eng(): flat 0-29, the Rly 30-39 from 99 to 120, the pullback 40-45, pivot candle 45 (low pl, high ph); sg = -1 mirrors every price
// around M (a down Rly from 121 to 100, the pullback up, the pivot's high = M - pl)
static const double M = 220;
static double P(int sg, double p) { return sg > 0 ? p : M - p; }
static swc::Bar bar(int sg, long long t, double o, double h, double l, double c, double v) {
    swc::Bar b; b.t = t; b.o = P(sg, o); b.c = P(sg, c); b.h = sg > 0 ? h : M - l; b.l = sg > 0 ? l : M - h; b.v = v; return b; }
static swc::Engine eng(int sg, double pl, double ph, double lpBefore, double tol = 0.15) {
    swc::Engine T; T.rrGate = false; long long t = 1796000000;
    for (int i = 0; i < 30; ++i) { T.B.push_back(bar(sg, t, 100, 101, 99, 100, 100)); t += 180; }
    for (int i = 0; i < 10; ++i) { T.B.push_back(bar(sg, t, 100 + i * 2, 102 + i * 2, 99.5 + i * 2, 101.5 + i * 2, 300)); t += 180; }
    for (int i = 0; i < 6; ++i) { T.B.push_back(bar(sg, t, 119 - i * 1.6, 119.5 - i * 1.6, 117.5 - i * 1.6, 118 - i * 1.6, 100)); t += 180; }
    T.B[45] = bar(sg, T.B[45].t, ph - 0.2, ph, pl, pl + 0.2, 100);
    T.B.push_back(bar(sg, t, 110.2, 112.5, 110.0, 112.2, 100)); t += 180;
    T.B.push_back(bar(sg, t, 112.2, 113, 111.8, 112.8, 100)); t += 180;
    const int d = sg;
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -d; swc::Wave b; b.s = 0; b.e = 1; b.dir = d;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = d; r.rly = true; r.size = 21; r.origin = P(sg, 99);
    swc::Wave p; p.s = 39; p.e = 45; p.dir = -d; p.size = 120 - pl; p.tst = true; p.ret = 0.4;
    swc::Wave u; u.s = 45; u.e = 47; u.dir = d;
    T.W = { b, a, r, p, u };
    T.lpf.dir = d; T.lpf.org = P(sg, 99); T.lpf.ext = P(sg, 120); T.lpf.tolAtr = tol;
    T.lpf.h = { { T.B[40].t, 0.0 }, { T.B[42].t, P(sg, lpBefore) }, { T.B[45].t, P(sg, 150) } };   // the LPoc of the candle before the pivot = lpBefore
    return T;
}
static void all(swc::Engine& T) { swc::markTpoc(T); swc::markTLpoc(T); swc::markToi(T); swc::markDeeper(T); swc::markRev(T); }
int main() {
    chk(std::string(swc::VERSION) >= "1.95.0", "VERSION 1.95.0+");
    for (int sg : { 1, -1 }) {
        const char* side = sg > 0 ? "(bullish) " : "(bearish) ";
        swc::Engine T0 = eng(sg, 109.0, 110.0, 110.4); const double atr = swc::atrAt(T0, 45);
        chk(atr > 1.2 && atr < 3, (std::string(side) + "the ATR(14) at the pivot candle is about 2").c_str());
        { swc::Engine T = eng(sg, 109.0, 110.0, 109.0 + 0.9 * atr); all(T); const swc::Wave& p = T.W[3];
          chk(p.tlpoc && !p.tst && std::fabs(p.lp - P(sg, 109.0 + 0.9 * atr)) < 1e-9 && swc::testType(p) == "TLpoc", (std::string(side) + "E: the pivot candle wholly past the LPoc, its extreme 0.9 ATR past: TLpoc (was none in 1.94.2)").c_str());
          chk(p.lpc && p.lpd < 0, (std::string(side) + "E: a candidate for the nightly, through (d < 0)").c_str()); }
        { swc::Engine T = eng(sg, 109.0, 110.0, 109.0 + 1.1 * atr); all(T); const swc::Wave& p = T.W[3];
          chk(!p.tlpoc && p.tst && !p.lpc, (std::string(side) + "F: wholly past, 1.1 ATR past: no TLpoc, the Tst stays, not a candidate").c_str()); }
        { swc::Engine T = eng(sg, 109.0, 110.0, 109.0 + atr); all(T); chk(T.W[3].tlpoc, (std::string(side) + "E: exactly 1 ATR past: TLpoc").c_str()); }
        { swc::Engine T = eng(sg, 106.0, 111.5, 111.0); all(T); const swc::Wave& p = T.W[3];
          chk(p.tlpoc, (std::string(side) + "D: the pivot candle still touches the LPoc (high 111.5 over 111), its extreme 5 past (> 1 ATR): still a TLpoc").c_str()); }
        { swc::Engine T = eng(sg, 109.5, 111.5, 109.3); all(T); chk(T.W[3].tlpoc, (std::string(side) + "C: 0.2 short of the LPoc (allowance 0.15 ATR ~ 0.3): still a TLpoc").c_str()); }
        { swc::Engine T = eng(sg, 109.5, 111.5, 108.0); all(T); chk(!T.W[3].tlpoc, (std::string(side) + "1.5 short of the LPoc: no TLpoc").c_str()); }
        { swc::Engine T = eng(sg, 109.0, 110.0, 109.0 + 0.9 * atr); T.B[46] = bar(sg, T.B[46].t, 109.8, 112.5, 109.6, 112.2, 100); all(T); const swc::Wave& p = T.W[3];
          chk(p.tlpoc && p.rev == 46 && (sg > 0 ? T.B[46].c > p.lp : T.B[46].c < p.lp), (std::string(side) + "E: the R = the next candle back over the pivot candle's extreme that closes back past the LPoc").c_str()); }
        { swc::Engine T = eng(sg, 109.0, 110.0, 109.0 + 0.9 * atr); T.B[46] = bar(sg, T.B[46].t, 109.8, 110.6, 109.6, 110.5, 100);
          T.B[47] = bar(sg, T.B[47].t, 110.5, 110.7, 110.3, 110.6, 100); all(T); const swc::Wave& p = T.W[3];
          chk(p.tlpoc && p.rev != 46 && p.rev != 47, (std::string(side) + "E: no R while the close stays short of the LPoc").c_str()); }
    }
    std::printf("t_tlpoc195: %d passed, %d failed\n", np, nf);
    return nf ? 1 : 0;
}
