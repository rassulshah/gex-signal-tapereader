// t_lim191.cpp - Price Wave 1.91.0 THE PULLBACK LIMIT (Rassul 2026-12-12 11:05 CT "only look upto 4 pullback waves. also if there is a wave that
// is bigger or has more volume than the rly or is a rly dn , stop looking for pullback/tst", 11:11 "go" with the pane numbers): tests only on the
// first 4 pullback waves; the look stops at a pullback wave whose printed distance ratio or volume ratio is above the Rly / Cob's (that wave gets
// none); equal printed ratios do not stop it; an opposite Rly / Cob keeps its own tests; a newer same-side Rly starts its own count; 3-hour: the
// distance ratio only; (11:25-11:26 CT "the low fo the rly was taken out so stop looking for pullbacks tests", "even if it was touched , it would
// invalidated looking for pullbacks") a pullback whose pivot touches or takes out the origin ends the look; and his ES Dec 11 chart: the 10:54 Tor stays, the 13:27 Tor (the 6th down-wave after the 10:36 Rly) and its R go.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -I.. t_lim191.cpp
#include <cmath>
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
// 12 plain waves (3 candles each, 100 lots a candle, dr 1.0), the Rly (up, dr 2.3, 500 lots a candle = volume ratio 5.0), then `npb` pullbacks
// (down, Tor set) with up waves between them
static swc::Engine eng(int npb, double rlyDr = 2.3) {
    swc::Engine T; T.rrGate = false; long long t = 1796000000;
    for (int i = 0; i < 400; ++i) { swc::Bar b; b.t = t; b.o = 100; b.h = 101; b.l = 99; b.c = 100; b.v = 100; T.B.push_back(b); t += 180; }
    int s = 0; int dir = 1;
    for (int k = 0; k < 12; ++k) { swc::Wave w; w.s = s; w.e = s + 3; w.dir = dir; w.dr = 1.0; w.size = 2; T.W.push_back(w); s += 3; dir = -dir; }
    // dir is now +1: the Rly
    T.B[(size_t)s].l = 95;   // the Rly origin candle: its low (95) under every plain candle (99)
    { swc::Wave r; r.s = s; r.e = s + 3; r.dir = 1; r.dr = rlyDr; r.size = 10; r.rly = true; r.origin = 99; for (int i = s + 1; i <= s + 3; ++i) T.B[(size_t)i].v = 500; T.W.push_back(r); s += 3; }
    for (int q = 0; q < npb; ++q) {
        swc::Wave p; p.s = s; p.e = s + 3; p.dir = -1; p.dr = 1.0; p.size = 2; p.toi = true; p.ret = 0.5; T.W.push_back(p); s += 3;
        swc::Wave u; u.s = s; u.e = s + 3; u.dir = 1; u.dr = 1.0; u.size = 2; T.W.push_back(u); s += 3; }
    return T;
}
static int pbIdx(int q) { return 13 + 2 * q; }   // the q-th pullback (0-based)
int main() {
    { swc::Engine T = eng(6); swc::markLimit(T);
      for (int q = 0; q < 4; ++q) chk(T.W[(size_t)pbIdx(q)].toi, "first 4 pullbacks keep their test");
      chk(!T.W[(size_t)pbIdx(4)].toi && !T.W[(size_t)pbIdx(5)].toi, "5th and 6th pullbacks lose their test");
      chk(T.W[(size_t)pbIdx(4)].ret < 0, "the cleared pullback has no retracement label"); }
    { swc::Engine T = eng(6); T.W[(size_t)pbIdx(1)].dr = 2.4; swc::markLimit(T);   // more distance than the Rly (2.4 > 2.3)
      chk(T.W[(size_t)pbIdx(0)].toi, "pullback before the bigger wave keeps its test");
      chk(!T.W[(size_t)pbIdx(1)].toi, "the bigger wave gets no test");
      chk(!T.W[(size_t)pbIdx(2)].toi && !T.W[(size_t)pbIdx(3)].toi, "nothing after the bigger wave"); }
    { swc::Engine T = eng(6, 2.31); T.W[(size_t)pbIdx(1)].dr = 2.34; swc::markLimit(T);   // both print 2.3: not bigger
      chk(T.W[(size_t)pbIdx(1)].toi && T.W[(size_t)pbIdx(3)].toi, "equal printed distance ratio does not stop the look"); }
    { swc::Engine T = eng(6); const swc::Wave& p = T.W[(size_t)pbIdx(1)]; for (int i = p.s + 1; i <= p.e; ++i) T.B[(size_t)i].v = 2500;   // volume ratio ~ 8 > 5
      swc::markLimit(T);
      chk(T.W[(size_t)pbIdx(0)].toi, "volume: pullback before keeps");
      chk(!T.W[(size_t)pbIdx(1)].toi && !T.W[(size_t)pbIdx(2)].toi, "volume: more volume than the Rly stops the look");
      const std::vector<double> vr = swc::volRatios(T);
      chk(std::fabs(vr[12] - 5.0) < 1e-9, "the Rly's volume ratio = 1500 / the 300 mean of the 6 up-waves before it"); }
    { swc::Engine T = eng(6); T.htfMode = true; T.perSec = 10800; const swc::Wave& p = T.W[(size_t)pbIdx(1)]; for (int i = p.s + 1; i <= p.e; ++i) T.B[(size_t)i].v = 2500;
      swc::markLimit(T);
      chk(T.W[(size_t)pbIdx(1)].toi && T.W[(size_t)pbIdx(3)].toi && !T.W[(size_t)pbIdx(4)].toi, "3-hour: no volume rule, still 4 pullbacks"); }
    { swc::Engine T = eng(6); swc::Wave& o = T.W[(size_t)pbIdx(1)]; o.rly = true; o.toi = false; T.B[(size_t)o.s].h = 105;   // a Rly the other way (its origin high 105 above its pullbacks)
      T.W[(size_t)pbIdx(1) + 1].tst = true;   // its own pullback (up) with a test
      swc::markLimit(T);
      chk(T.W[(size_t)pbIdx(0)].toi, "opposite Rly: the pullback before it keeps");
      chk(T.W[(size_t)pbIdx(1) + 1].tst, "opposite Rly: its own pullback test is not cleared by the first Rly"); }
    { swc::Engine T = eng(8); T.W[(size_t)pbIdx(2) + 1].rly = true; T.W[(size_t)pbIdx(2) + 1].dr = 2.3;   // a newer up Rly after the 3rd pullback, with Rly volume
      { const swc::Wave& n2 = T.W[(size_t)pbIdx(2) + 1]; for (int i = n2.s + 1; i <= n2.e; ++i) T.B[(size_t)i].v = 500; T.B[(size_t)n2.s].l = 95; }
      swc::markLimit(T);
      for (int q = 3; q < 7; ++q) chk(T.W[(size_t)pbIdx(q)].toi, "newer same-side Rly: its first 4 pullbacks keep their test");
      chk(!T.W[(size_t)pbIdx(7)].toi, "newer same-side Rly: its 5th pullback loses its test"); }
    { swc::Engine T = eng(6); T.B[(size_t)T.W[(size_t)pbIdx(1)].e].l = 95.0; swc::markLimit(T);   // the 2nd pullback touches the origin low
      chk(T.W[(size_t)pbIdx(0)].toi, "origin touched: the pullback before keeps");
      chk(T.W[(size_t)pbIdx(1)].toi && !T.W[(size_t)pbIdx(2)].toi && !T.W[(size_t)pbIdx(3)].toi, "(2.3.0) origin touched, no close past it: that pullback keeps its test, every later one loses it"); }
    { swc::Engine T = eng(6); T.B[(size_t)T.W[(size_t)pbIdx(1)].e].l = 94.0; swc::markLimit(T);
      chk(T.W[(size_t)pbIdx(1)].toi && !T.W[(size_t)pbIdx(2)].toi, "(2.3.0) origin taken out by a wick: that pullback keeps its test (a Tor), the look ends after it"); }
    { swc::Engine T = eng(6); swc::Bar& b = T.B[(size_t)T.W[(size_t)pbIdx(1)].e]; b.l = 94.0; b.c = 94.5; b.o = std::max(b.o, 94.5); swc::markLimit(T);
      chk(!T.W[(size_t)pbIdx(1)].toi && !T.W[(size_t)pbIdx(2)].toi, "(2.3.0) a CLOSE past the origin: the look ends there, no test"); }
    { swc::Engine T = eng(6); T.B[(size_t)T.W[(size_t)pbIdx(1)].e].l = 95.5; swc::markLimit(T);
      chk(T.W[(size_t)pbIdx(1)].toi && T.W[(size_t)pbIdx(3)].toi, "2 ticks above the origin low: not touched, the look goes on"); }
    { swc::Engine T = eng(2); T.W[(size_t)pbIdx(0)].tpoc = true; T.W[(size_t)pbIdx(0)].tlpoc = true; T.W[(size_t)pbIdx(0)].lpc = true; T.W[(size_t)pbIdx(0)].dr = 9;
      swc::markLimit(T);
      const swc::Wave& p = T.W[(size_t)pbIdx(0)];
      chk(!p.tpoc && !p.tlpoc && !p.lpc && !p.toi, "a bigger 1st pullback: no Tpoc, TLpoc, TLpoc candidate or Tor"); }
    {   // (review) the R after the 4th test may not come from past the limit: the 5th pullback's own blue-dot candle is not the 4th's R
        swc::Engine T; T.rrGate = false; long long t = 1796000000;
        for (int i = 0; i < 120; ++i) { swc::Bar b; b.t = t; b.o = 100.25; b.h = 101; b.l = 99; b.c = (i % 2) ? 100.5 : 100.0; b.v = 100; T.B.push_back(b); t += 180; }
        int s = 0, dir = 1;
        for (int k = 0; k < 12; ++k) { swc::Wave w; w.s = s; w.e = s + 3; w.dir = dir; w.dr = 1.0; w.size = 2; T.W.push_back(w); s += 3; dir = -dir; }
        { swc::Wave r; r.s = s; r.e = s + 3; r.dir = 1; r.dr = 2.3; r.size = 10; r.rly = true; r.origin = 90; for (int i = s + 1; i <= s + 3; ++i) T.B[(size_t)i].v = 500; T.W.push_back(r); T.B[(size_t)s].l = 90; s += 3; }
        for (int q = 0; q < 6; ++q) { swc::Wave p; p.s = s; p.e = s + 3; p.dir = -1; p.dr = 1.0; p.size = 2; p.toi = true; p.ret = 0.5; T.W.push_back(p); s += 3;
            swc::Wave u; u.s = s; u.e = s + 3; u.dir = 1; u.dr = 1.0; u.size = 2; T.W.push_back(u); s += 3; }
        const int p4 = pbIdx(3), p5 = pbIdx(4);
        chk(T.W[(size_t)p4].e == 60 && T.W[(size_t)p5].e == 66, "R case: the 4th / 5th pivots at candles 60 / 66");
        T.B[60].l = 98; T.B[60].c = 100.0; T.B[66].l = 98.5; T.B[66].c = 100.0;   // the 5th pullback makes a higher low
        T.B[67].o = 100; T.B[67].c = 101; T.B[67].h = 102;                         // a blue-dot candle right after the 5th pivot
        { swc::Engine U = T; swc::markRev(U); chk(U.W[(size_t)p4].rev < 0 && U.W[(size_t)p5].rev == 67, "R case without the limit (1.90.0): candle 67 is the 5th's R"); }
        swc::markLimit(T); swc::markRev(T);
        chk(T.W[12].cut == T.W[(size_t)p5].s, "R case: the Rly's look is cut where the 5th pullback starts");
        chk(!T.W[(size_t)p5].toi && T.W[(size_t)p5].rev < 0, "R case: the 5th has no test and no R");
        chk(T.W[(size_t)p4].rev < 0, "R case: candle 67 (past the limit) is not the 4th test's R"); }
    {   // (review) the forming (live) last wave's volume counts every candle to the newest, as the Wave Volume pane
        swc::Engine T = eng(2); T.W.back().live = true; const int e = T.W.back().e; for (int i = e + 1; i < e + 4; ++i) T.B[(size_t)i].v = 1000;
        T.B.resize((size_t)e + 4); const std::vector<double> vr = swc::volRatios(T); const std::vector<double> vr0 = swc::volRatios(eng(2));
        chk(vr.back() > vr0.back() + 1.0, "live last wave: the candles after its extreme count in its volume ratio"); }
    { swc::Engine E; E.rrGate = false; E.setMarket("ES", 0.25, 180); std::ifstream in("es_1211_chart_bars.txt"); std::string line; int nb = 0;
      while (std::getline(in, line)) { if (line.empty() || line[0] == '#') continue; swc::Bar b; if (std::sscanf(line.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) { E.addBar(b); ++nb; } }
      chk(nb == 299, "ES Dec 11 chart bars read");
      const swc::Engine T = swc::liveView(E, nullptr);
      auto at = [&](const char* hm) { for (size_t k = 0; k < T.W.size(); ++k) { const swc::Wave& w = T.W[k]; if (w.e < 0) continue; const long long x = T.B[(size_t)w.e].t % 86400;
          int h = 0, m = 0; std::sscanf(hm, "%d:%d", &h, &m); if (x == h * 3600 + m * 60) return (int)k; } return -1; };
      const int a = at("10:54"), b = at("13:27"), r = at("10:36");
      chk(r >= 0 && T.W[(size_t)r].rly && T.W[(size_t)r].dir > 0, "ES: the 10:36 Rly");
      chk(a >= 0 && T.W[(size_t)a].toi && T.W[(size_t)a].rev >= 0, "ES: the 10:54 Tor (1st pullback) and its R stay");
      chk(b >= 0 && !T.W[(size_t)b].toi && !T.W[(size_t)b].tst && !T.W[(size_t)b].bkt && !T.W[(size_t)b].tpoc && T.W[(size_t)b].rev < 0, "ES: the 13:27 Tor (6th pullback) and its R are gone");
      std::printf("ES: 10:54 wave %d toi %d rev %d | 13:27 wave %d toi %d rev %d\n", a, a >= 0 ? (int)T.W[(size_t)a].toi : -1, a >= 0 ? T.W[(size_t)a].rev : -9, b, b >= 0 ? (int)T.W[(size_t)b].toi : -1, b >= 0 ? T.W[(size_t)b].rev : -9); }
    { swc::Engine E; E.rrGate = false; E.setMarket("NQ", 0.25, 180); std::ifstream in("nq_1211_chart_bars.txt"); std::string line;
      while (std::getline(in, line)) { if (line.empty() || line[0] == '#') continue; swc::Bar b; if (std::sscanf(line.c_str(), "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) E.addBar(b); }
      const swc::Engine T = swc::liveView(E, nullptr); const std::vector<double> vr = swc::volRatios(T); int k5 = -1;
      for (size_t k = 0; k < T.W.size(); ++k) { const swc::Wave& w = T.W[k]; if (w.e >= 0 && (w.rly || w.cob) && w.dir > 0 && T.B[(size_t)w.e].t % 86400 == 5 * 3600 + 57 * 60) k5 = (int)k; }
      chk(k5 >= 0, "NQ Dec 11: the 5:57 AM Rly (PhrH)");
      // (2.3.0, Rassul 2026-12-17 "a low is allowed but not a close") its first pullback (6:48 AM, 26029.75) wicks 2 points under the origin
      // 26031.75 with no close under it: a Tor now; the look ends at the next pullback wave, nothing after it
      if (k5 >= 0) { const size_t pe = swc::pullEnd(T, (size_t)k5, vr); chk(pe > (size_t)k5 + 1 && T.W[(size_t)k5 + 1].toi, "NQ Dec 11: the 6:48 AM pullback under the origin (no close under it) is a Tor");
        bool any = false; for (size_t j = (size_t)k5 + 2; j < T.W.size(); ++j) { const swc::Wave& p = T.W[j]; if ((p.rly || p.cob)) break; if (p.dir < 0 && (p.toi || p.tst || p.bkt || p.tpoc || p.tlpoc)) any = true; }
        chk(!any, "NQ Dec 11: no test badge after it"); } }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
