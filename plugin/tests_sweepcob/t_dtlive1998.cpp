// t_dtlive1998.cpp - Price Wave 1.99.8 (Rassul 2026-12-15 18:38 CT "did you implement the signal ? why is there no signal" - his GC 3-minute chart,
// a TLpoc on the 6:12 -> 6:36 PM pullback up into the LPoc 3719.5, the pivot not confirmed by the ZigZag yet; 18:42 "yes" to printing the delta arrow
// on the unconfirmed pivot too): his GC candles of the evening (ChartView export, bar END times). The 6:36 pivot is live; with a negative delta on
// the 6:36 candle the Sell prints at its close; a new high on the next candle moves the pivot and the arrow goes with it.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main() {
    std::vector<swc::Bar> B; { std::ifstream in("gc_1215_chart_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); }
    chk(B.size() == 300 && B.back().t % 86400 == 18 * 3600 + 39 * 60, "GC 3-minute candles to 6:39 PM (forming)");
    swc::Engine E; E.setMarket("GC", 0.1, 180); for (size_t i = 0; i + 1 < B.size(); ++i) E.addBar(B[i]);
    const long long t636 = B[B.size() - 2].t; const int i636 = (int)E.B.size() - 1;
    swc::Engine T = swc::liveView(E, &B.back()); int k = -1;
    for (size_t q = 0; q < T.W.size(); ++q) if (T.W[q].e == i636 && T.W[q].dir > 0) k = (int)q;
    chk(k >= 0 && T.W[(size_t)k].live && E.d > 0, "the 6:12 -> 6:36 PM up wave is the live leg (not confirmed by the 3-bar ZigZag)");
    if (k < 0) { std::printf("FAILED %d pass, %d fail\n", np, nf + 1); return 1; }
    T.W[(size_t)k].tlpoc = true;   // the TLpoc his chart drew there (the column's LPoc 3719.5)
    std::map<long long, double> dl; for (int i = 0; i < i636; ++i) dl[E.B[(size_t)i].t] = (i % 2 ? 20.0 : -20.0); dl[t636] = -50;
    {   const std::vector<swc::DtMark> M = swc::deltaMarks(T, dl, nullptr, (int)E.B.size());
        chk(M.size() == 1 && M[0].dir == -1 && M[0].tt == t636 && std::fabs(M[0].x - 2.5) < 1e-9, "1.99.8: the Sell at the 6:36 close (delta -50 = 2.5x), the pivot still unconfirmed"); }
    {   std::map<long long, double> d2 = dl; d2[t636] = 30; chk(swc::deltaMarks(T, d2, nullptr, (int)E.B.size()).empty(), "a positive 6:36 delta: no Sell yet (the next 3 candles can still give it)"); }
    {   // the 6:39 candle closes with a new high 3721.0: the pivot moves to it, the 6:36 arrow goes; its own delta decides
        std::vector<swc::Bar> C = B; C.back().h = 3721.0; swc::Engine E2; E2.setMarket("GC", 0.1, 180); for (const swc::Bar& b : C) E2.addBar(b);
        swc::Bar f = C.back(); f.t += 180; f.o = f.h = f.l = f.c = 3719.0; swc::Engine T2 = swc::liveView(E2, &f);
        for (swc::Wave& w : T2.W) if (w.e == (int)E2.B.size() - 1 && w.dir > 0) w.tlpoc = true;
        std::map<long long, double> d3 = dl; d3[C.back().t] = 15;
        chk(swc::deltaMarks(T2, d3, nullptr, (int)E2.B.size()).empty(), "a new high at 6:39 (+15 delta): the pivot moved there, no Sell (the 6:36 one gone)");
        d3[C.back().t] = -25; const auto M = swc::deltaMarks(T2, d3, nullptr, (int)E2.B.size());
        chk(M.size() == 1 && M[0].tt == C.back().t, "... -25 on the 6:39 candle: the Sell moves to 6:39"); }
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
