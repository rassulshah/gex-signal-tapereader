// t_tlpoc.cpp - Price Wave 1.90.0 THE TLPOC (Rassul 2026-12-11 21:32 CT "lets add a test just like tpoc , call it TLpoc and make it purple",
// "i'll go with your recommendation" = both badges, Tpoc first): the Tpoc rules on the Liquidity column's LPoc (the LPoc of the candle before the
// pivot), only for the column's wave, its allowance from the feed, Tpoc + TLpoc together, the R after a TLpoc (green, low under the pivot
// candle's high, close back over the LPoc), the deeper rule, the badge (purple), the record parse and the test record type.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_tlpoc.cpp
#include <cmath>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
// flat 0-29 (ATR ~2), the Rly 30-39 from 99 to 120, the pullback 40-45 down to 109.5 (pivot candle 45: low 109.5, high 111.5), then candles 46+
static swc::Engine eng(double lpBefore, double lpAtPivot, double tol = 0.15, double org = 99, double pocPx = 0) {
    swc::Engine T; T.rrGate = false; long long t = 1796000000;
    for (int i = 0; i < 30; ++i) { swc::Bar b; b.t = t; b.o = 100; b.h = 101; b.l = 99; b.c = 100; b.v = 100; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 10; ++i) { swc::Bar b; b.t = t; b.o = 100 + i * 2; b.h = 102 + i * 2; b.l = 99.5 + i * 2; b.c = 101.5 + i * 2; b.v = 300; T.B.push_back(b); t += 180; }
    for (int i = 0; i < 6; ++i) { swc::Bar b; b.t = t; b.o = 119 - i * 1.6; b.h = 119.5 - i * 1.6; b.l = 117.5 - i * 1.6; b.c = 118 - i * 1.6; b.v = 100; T.B.push_back(b); t += 180; }
    T.B[45].l = 109.5; T.B[45].h = 111.5;
    { swc::Bar b; b.t = t; b.o = 110.2; b.h = 112.5; b.l = 110.0; b.c = 112.2; b.v = 100; T.B.push_back(b); t += 180; }   // 46: green, low 110 < 111.5, close 112.2
    { swc::Bar b; b.t = t; b.o = 112.2; b.h = 113; b.l = 111.8; b.c = 112.8; b.v = 100; T.B.push_back(b); t += 180; }     // 47
    swc::Wave a; a.s = 0; a.e = 29; a.dir = -1; swc::Wave b; b.s = 0; b.e = 1; b.dir = 1;
    swc::Wave r; r.s = 29; r.e = 39; r.dir = 1; r.rly = true; r.size = 120 - 99; r.origin = 99;
    swc::Wave p; p.s = 39; p.e = 45; p.dir = -1; p.size = 120 - 109.5; p.tst = true; p.ret = 0.4;
    swc::Wave u; u.s = 45; u.e = 47; u.dir = 1;
    T.W = { b, a, r, p, u };
    if (pocPx > 0) T.poc[T.B[29].t] = pocPx;
    T.lpf.dir = 1; T.lpf.org = org; T.lpf.ext = 120; T.lpf.tolAtr = tol;
    T.lpf.h = { { T.B[40].t, 0.0 }, { T.B[42].t, lpBefore }, { T.B[45].t, lpAtPivot } };   // the LPoc changes AT the pivot candle's close: not used
    return T;
}
static void all(swc::Engine& T) { swc::markTpoc(T); swc::markTLpoc(T); swc::markToi(T); swc::markDeeper(T); swc::markRev(T); }
int main() {
    { swc::Engine T = eng(109.8, 115); all(T); const swc::Wave& p = T.W[3];
      chk(p.tlpoc && p.lp == 109.8 && !p.tst && !p.tpoc && !p.toi && !p.pb && p.ret >= 0.5, "the pivot reaches the LPoc of the candle before it (109.8; not the pivot's own 115): TLpoc, the Tst cleared");
      chk(p.rev == 46, "R = the first green candle with its low under the pivot candle's high and its close back over the LPoc");
      chk(swc::testType(p) == "TLpoc", "record type TLpoc"); }
    { swc::Engine T = eng(109.8, 115, 0.15, 98); all(T); chk(!T.W[3].tlpoc && T.W[3].tst, "another wave (the feed's origin a point off): no TLpoc, the Tst stays"); }
    { swc::Engine T = eng(108.0, 108.0); all(T); chk(!T.W[3].tlpoc, "the pivot 1.5 short of the LPoc (allowance 0.15 ATR): no TLpoc"); }
    { swc::Engine T = eng(108.0, 108.0, 0.50); all(T); chk(!T.W[3].tlpoc, "0.5 ATR (~1) still short of 1.5: no TLpoc"); }
    { swc::Engine T = eng(109.3, 109.3); all(T); chk(T.W[3].tlpoc, "0.2 short with ATR ~2 (0.15 ATR = 0.3): TLpoc"); }
    { swc::Engine T = eng(113.0, 113.0); all(T); chk(!T.W[3].tlpoc, "the pivot candle wholly under the LPoc (high 111.5 < 113) and its low 109.5 more than 1 ATR under it (1.95.0): no TLpoc"); }
    { swc::Engine T = eng(109.3, 109.3); all(T); const swc::Wave& p = T.W[3];
      chk(p.lpc && p.lpL == 109.3 && p.lpa > 0 && std::fabs(p.lpd * p.lpa - 0.2) < 1e-6, "(nightly) a TLpoc is also a candidate: 0.2 short of the LPoc, its ATR kept"); }
    { swc::Engine T = eng(109.0, 109.0, 0.05); all(T); const swc::Wave& p = T.W[3];
      chk(!p.tlpoc && p.lpc && p.lpd > 0.05, "(nightly) 0.5 short with allowance 0.05: no TLpoc but a candidate (a wider allowance would make it one)"); }
    { swc::Engine T = eng(108.0, 108.0); all(T); chk(!T.W[3].lpc, "(nightly) 1.5 short (> 0.50 ATR): not even a candidate"); }
    { swc::Engine T = eng(109.8, 109.8); all(T); const long long t = T.B[(size_t)T.W[3].e].t; chk(T.W[3].tlpoc, "(review) a TLpoc first");
      T.tlKeep[t] = std::make_pair(-1, 109.8); T.lpf = swc::LpFeed(); all(T);
      chk(T.W[3].tlpoc && T.W[3].lp == 109.8 && !T.W[3].tst && swc::testType(T.W[3]) == "TLpoc", "(review) kept: still a TLpoc when the column has no record (no repaint)"); }
    { swc::Engine T = eng(108.0, 108.0, 0.15, 98); const long long t = T.B[(size_t)T.W[3].e].t; T.tlKeep[t] = std::make_pair(-1, 109.8); all(T);
      chk(T.W[3].tlpoc && T.W[3].lp == 109.8, "(review) kept: the column moved on to another wave, the decided TLpoc stays"); }
    { swc::Engine T = eng(108.0, 108.0); const long long t = T.B[(size_t)T.W[3].e].t; T.tlKeep[t] = std::make_pair(1, 109.8); T.lpf = swc::LpFeed(); all(T);
      chk(!T.W[3].tlpoc, "(review) a keep of the other direction is not applied"); }
    { swc::Engine T = eng(109.0, 109.0, 0.05); const long long t = T.B[(size_t)T.W[3].e].t; T.tlKeep[t] = std::make_pair(-1, 109.0); all(T);
      chk(T.W[3].tlpoc && T.W[3].lpc && T.W[3].lpd > 0.05, "(review) a kept TLpoc of the column's wave is still a candidate for the nightly"); }
    { swc::Engine T = eng(109.8, 109.8); T.tlKeep[1] = std::make_pair(-1, 50.0); T.lpf = swc::LpFeed(); all(T); chk(!T.W[3].tlpoc && T.W[3].tst, "(review) a keep of another candle changes nothing"); }
    { swc::Engine T = eng(109.8, 109.8); T.tlKeep[5] = std::make_pair(1, 1.0); T.reset(); chk(T.tlKeep.empty(), "(review) reset clears the engine's keep (the host restores it)"); }
    { swc::Engine T = eng(113.0, 113.0); all(T); chk(!T.W[3].lpc, "(nightly) the pivot candle wholly under the LPoc, more than 1 ATR past (1.95.0): not a candidate"); }
    { swc::Engine T = eng(109.8, 109.8, 0.15, 99, 109.6); all(T); const swc::Wave& p = T.W[3];
      chk(p.tpoc && p.tlpoc && swc::testType(p) == "Tpoc+TLpoc", "P and the LPoc both reached: both badges");
      chk(p.rev == 46, "both: the Tpoc's R"); }
    { swc::Engine T = eng(109.8, 109.8); T.B[46].c = 109.7; T.B[46].h = 110.3; T.B[47].o = 109.7; T.B[47].l = 109.6; T.B[47].c = 109.75; all(T);
      chk(T.W[3].tlpoc && T.W[3].rev < 0, "no close back over the LPoc: no R"); }
    { swc::Engine T = eng(109.8, 109.8); T.lpf = swc::LpFeed(); all(T); chk(!T.W[3].tlpoc && T.W[3].tst, "no Liquidity column: no TLpoc"); }
    { swc::Engine T = eng(109.8, 109.8); T.htfMode = true; T.perSec = 10800; swc::markTLpoc(T); chk(T.W[3].tlpoc, "3-hour chart: a TLpoc too (1.99.2, Rassul 2026-12-15 'add it to today's build'; was: none)"); }
    // the badge: purple TLpoc under the pivot
    { swc::Engine T = eng(109.8, 109.8); all(T);
      swc::View v; v.l = 0; v.r = 2000; v.t = 0; v.b = 800; v.first = 0; v.last = (int)T.B.size() - 1; v.bw = 7; v.lastX = 2000;
      v.X = [](int i) { return 10.0 + i * 18.0; }; v.Y = [](double p) { return 40 + (125 - p) * 20; }; v.textW = [](const std::string& s) { return (int)s.size() * 7 + 2; }; v.textH = 13;
      for (swc::Wave& w : T.W) w.dr = 1;   // drawn waves have their size ratio
      int nT = 0, nBox = 0; for (const swc::Prim& q : swc::zigLayout(T, v, nullptr, &T)) { if (q.k == 1 && q.s == "TLpoc") ++nT; if (q.k == 0 && q.col == swc::C_TLPOC) ++nBox; }
      chk(nT == 1 && nBox == 1, "one TLpoc badge, purple"); }
    // the record
    { swc::LpFeed F; std::string why;
      chk(swc::decLp("5000|1|99|120|0.15|100:0;280:109.8", 6000, 30000, F, why) && F.dir == 1 && F.org == 99 && F.h.size() == 2 && F.h[1].second == 109.8 && swc::lpAt(F, 279) == 0 && swc::lpAt(F, 280) == 109.8, "decLp + lpAt");
      chk(!swc::decLp("5000|1|99|120|0.15|100:0;280:109.8", 40000, 30000, F, why) && F.dir == 0, "stale (the column gone): empty");
      chk(!swc::decLp("5000|1|120|99|0.15|100:0", 6000, 30000, F, why), "an up wave with the extreme under the origin: refused");
      chk(!swc::decLp("5000|1|99|120|0.9|100:0", 6000, 30000, F, why) && !swc::decLp("5000|1|99|120|0.15|280:1;100:2", 6000, 30000, F, why) && !swc::decLp("5000|1|99|120|0.15|", 6000, 30000, F, why), "allowance / time order / empty history: refused");
      swc::LpFeed G = F; chk(swc::sameFeed(F, G), "sameFeed"); }
    chk(std::string(swc::VERSION) >= "1.90.0", "version 1.90.0+");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
