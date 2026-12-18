// t_tlpoc_htf1992.cpp - Price Wave 1.99.2 (Rassul 2026-12-15 06:47 CT "you can also implement the Tlpoc badge", 06:59 "Yes, add it to today's
// build"): the TLpoc on the 3-hour chart, from the 3-hour Liquidity column's LPoc, on a Rly / Cob, with the 3-hour Tpoc's rules - 0.20 ATR short of
// the LPoc (3-minute: the column's allowance, here 0.15) and no "less volume" rule. Both directions. Was (1.90.0-1.99.1): never on a 3-hour chart.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_tlpoc_htf1992.cpp
#include <cmath>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
// as t_tlpoc195's eng(): flat 0-29, the Rly 30-39 from 99 to 120, the pullback 40-45, pivot candle 45 (low pl, high ph); sg = -1 mirrors around M
static const double M = 220;
static double P(int sg, double p) { return sg > 0 ? p : M - p; }
static swc::Bar bar(int sg, long long t, double o, double h, double l, double c, double v) {
    swc::Bar b; b.t = t; b.o = P(sg, o); b.c = P(sg, c); b.h = sg > 0 ? h : M - l; b.l = sg > 0 ? l : M - h; b.v = v; return b; }
static swc::Engine eng(int sg, bool htf, double pl, double ph, double lpBefore, double pbVol = 100) {
    swc::Engine T; T.rrGate = false; T.htfMode = htf; T.perSec = htf ? 10800 : 180; const long long st = htf ? 10800 : 180; long long t = 1796000400;
    for (int i = 0; i < 30; ++i) { T.B.push_back(bar(sg, t, 100, 101, 99, 100, 100)); t += st; }
    for (int i = 0; i < 10; ++i) { T.B.push_back(bar(sg, t, 100 + i * 2, 102 + i * 2, 99.5 + i * 2, 101.5 + i * 2, 300)); t += st; }
    for (int i = 0; i < 6; ++i) { T.B.push_back(bar(sg, t, 119 - i * 1.6, 119.5 - i * 1.6, 117.5 - i * 1.6, 118 - i * 1.6, pbVol)); t += st; }
    T.B[45] = bar(sg, T.B[45].t, ph - 0.2, ph, pl, pl + 0.2, pbVol);
    T.B.push_back(bar(sg, t, 110.2, 112.5, 110.0, 112.2, 100)); t += st;
    T.B.push_back(bar(sg, t, 112.2, 113, 111.8, 112.8, 100)); t += st;
    const int d = sg;
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -d; swc::Wave b; b.s = 0; b.e = 1; b.dir = d;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = d; r.rly = true; r.size = 21; r.origin = P(sg, 99);
    swc::Wave p; p.s = 39; p.e = 45; p.dir = -d; p.size = 120 - pl; p.tst = true; p.ret = 0.4;
    swc::Wave u; u.s = 45; u.e = 47; u.dir = d;
    T.W = { b, a, r, p, u };
    T.lpf.dir = d; T.lpf.org = P(sg, 99); T.lpf.ext = P(sg, 120); T.lpf.tolAtr = 0.15;
    T.lpf.h = { { T.B[40].t, 0.0 }, { T.B[42].t, P(sg, lpBefore) }, { T.B[45].t, P(sg, 150) } };   // the LPoc of the candle before the pivot = lpBefore
    return T;
}
static void all(swc::Engine& T) { swc::markTpoc(T); swc::markTLpoc(T); swc::markToi(T); swc::markDeeper(T); swc::markRev(T); }
int main() {
    chk(std::string(swc::VERSION) == "2.10.0", "VERSION 1.99.3");
    chk(swc::TLPOC_HTF_ATR == 0.20, "the 3-hour allowance 0.20 ATR");
    for (int sg : { 1, -1 }) {
        const std::string side = sg > 0 ? "(bullish) " : "(bearish) ";
        { swc::Engine H = eng(sg, true, 109.0, 110.5, 110.4); chk(H.htf(), side + "a 3-hour engine");
          all(H); chk(H.W[3].tlpoc && std::fabs(H.W[3].lp - P(sg, 110.4)) < 1e-9, side + "3-hour: the pullback through the LPoc is a TLpoc (was never on a 3-hour chart)");
          chk(!H.W[3].tst, side + "3-hour: the TLpoc clears the Tst");
          chk(H.W[3].rev == 46, side + "3-hour: its R = the first candle closing back past the LPoc (46), no Range Read gate on the 3-hour chart"); }
        // short of the LPoc by 0.19 ATR: 3-hour (0.20 ATR) yes, 3-minute (0.15) no
        { swc::Engine A = eng(sg, true, 109.0, 110.0, 110.4); const double atr = swc::atrAt(A, 45);
          chk(atr > 2.0 && atr < 2.6, side + "the ATR(14) at the pivot candle is about 2.35: " + std::to_string(atr));
          const double lpb = 109.0 - 0.19 * atr;
          swc::Engine H = eng(sg, true, 109.0, 110.0, lpb); all(H); chk(H.W[3].tlpoc, side + "3-hour: 0.19 ATR short of the LPoc is a TLpoc");
          swc::Engine Q = eng(sg, false, 109.0, 110.0, lpb); all(Q); chk(!Q.W[3].tlpoc, side + "3-minute: 0.19 ATR short (allowance 0.15) is not");
          swc::Engine H2 = eng(sg, true, 109.0, 110.0, 109.0 - 0.26 * atr); all(H2); chk(!H2.W[3].tlpoc, side + "3-hour: 0.26 ATR short is not"); }
        // more volume in the pullback than in the Rly (6 x 600 > 10 x 300): 3-hour yes (no volume rule), 3-minute no
        { swc::Engine H = eng(sg, true, 109.0, 110.0, 110.4, 600); all(H); chk(H.W[3].tlpoc, side + "3-hour: a pullback with more volume than the Rly is still a TLpoc");
          swc::Engine Q = eng(sg, false, 109.0, 110.0, 110.4, 600); all(Q); chk(!Q.W[3].tlpoc, side + "3-minute: not (less-volume rule)"); }
        // the 3-minute rule unchanged: the same pullback, normal volume
        { swc::Engine Q = eng(sg, false, 109.0, 110.5, 110.4); all(Q); chk(Q.W[3].tlpoc && Q.W[3].rev == 46, side + "3-minute: unchanged (TLpoc, R at 46)"); }
        // no column feed on the 3-hour chart: nothing
        { swc::Engine H = eng(sg, true, 109.0, 110.0, 110.4); H.lpf = swc::LpFeed(); all(H); chk(!H.W[3].tlpoc && H.W[3].tst, side + "3-hour, no column: no TLpoc (the Tst stays)"); }
        // the column profiling another wave (origin differs): nothing
        { swc::Engine H = eng(sg, true, 109.0, 110.0, 110.4); H.lpf.org = P(sg, 98); all(H); chk(!H.W[3].tlpoc, side + "3-hour, the column on another wave: no TLpoc"); }
        // past 1 ATR beyond the LPoc with the pivot candle wholly past it: no (1.95.0 rule, 3-hour too)
        { swc::Engine H = eng(sg, true, 107.0, 107.8, 110.4); all(H); chk(!H.W[3].tlpoc, side + "3-hour: wholly past the LPoc by more than 1 ATR: no"); }
    }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
