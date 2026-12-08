// t_bpt.cpp (2026-12-08) lsBlockProfile 1.0.0 logic: the file, candles by time, the profile on the GC 2026-12-08 4:48 -> 5:15 AM wave (the
// mockup block-profile-tool.html: each 3-min candle's volume spread over its range -> 2.0x cyan box at 3810, P 3805.4),
// the handles and the drags.
// Build: g++ -std=c++17 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation -I.. t_bpt.cpp -o t && ./t
#include "../BlockProfileLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
static int pass = 0, fail = 0;
static void C(bool ok, const char* what) { if (ok) ++pass; else { ++fail; std::printf("FAIL %s\n", what); } }
int main() {
    C(std::string(bpt::VERSION) == "1.1.3", "version");
    // ---- the file
    { std::vector<bpt::Tool> T(2); T[0].t1 = 100; T[0].p1 = 3800.2; T[0].t2 = 200; T[0].p2 = 3812.3; T[1].t1 = 300; T[1].p1 = 1.08655; T[1].t2 = 250; T[1].p2 = 1.0859;
      const std::vector<bpt::Tool> R = bpt::parse(bpt::fmt(T));
      C(R.size() == 2 && bpt::sameTool(R[0], T[0]) && bpt::sameTool(R[1], T[1]), "file round trip (incl. 6E prices, point 1 right of point 2)");
      const std::vector<bpt::Tool> B = bpt::parse("BlockProfile 1.0.0\r\n1 2 3 4\r\nx y z w\n5 6 7\n9 NaN 10 11\n12 13 14 15 extra\n-1 2 3 4\n16 17 18 19\n");
      C(B.size() == 2 && B[0].t1 == 1 && B[1].t1 == 16, "garbled / short / NaN / extra-field / negative lines skipped, CRLF ok");
      std::string big; for (int i = 0; i < 50; ++i) big += std::to_string(i + 1) + " 1 " + std::to_string(i + 2) + " 2\n";
      C((int)bpt::parse(big).size() == bpt::MAX_TOOLS, "at most MAX_TOOLS"); }
    // ---- candles by time
    { const std::vector<long long> T = { 100, 280, 460, 640 };
      C(bpt::barAtOrBefore(T, 280) == 1 && bpt::barAtOrBefore(T, 300) == 1 && bpt::barAtOrBefore(T, 99) == -1 && bpt::barAtOrBefore(T, 9999) == 3, "barAtOrBefore"); }
    // ---- the profile on GC 12-08
    swc::Engine D; { std::ifstream in("gc_1208_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) D.B.push_back(b); }
    C(D.B.size() > 250, "GC bars loaded");
    std::vector<long long> T; for (const swc::Bar& b : D.B) T.push_back(b.t);
    const long long day = 20795LL * 86400; bpt::Tool t; t.t1 = day + 4 * 3600 + 48 * 60; t.p1 = 3800.2; t.t2 = day + 5 * 3600 + 15 * 60; t.p2 = 3812.3;
    const int i1 = bpt::barAtOrBefore(T, t.t1), i2 = bpt::barAtOrBefore(T, t.t2);
    C(i1 >= 0 && i2 > i1 && T[(size_t)i1] == t.t1 && T[(size_t)i2] == t.t2, "the two points' candles");
    auto rowsOf = [&](int a, int b) { std::map<long long, double> acc; const double tk = 0.1;
        for (int j = std::min(a, b); j <= std::max(a, b); ++j) { const swc::Bar& x = D.B[(size_t)j]; const long long lo = std::llround(x.l / tk), hi = std::llround(x.h / tk);
            for (long long q = lo; q <= hi; ++q) acc[q] += x.v / (double)(hi - lo + 1); }
        std::vector<std::pair<double, double> > R; for (const auto& q : acc) R.push_back(std::make_pair(q.first * tk, q.second)); return R; };
    { const swc::WavePoc P = bpt::build(D, t, i1, i2, rowsOf(i1, i2), 0.1);
      const std::vector<swc::WaveBox> B = swc::waveBoxes(P); int cy = -1, gr = 0; for (size_t k = 0; k < B.size(); ++k) { if (B[k].kind == 2) cy = (int)k; if (B[k].kind == 1) ++gr; }
      C(P.ok && P.dir == 1 && B.size() == 12, "bullish, 12 boxes");
      C(gr == 0 && cy >= 0 && B[(size_t)cy].lo <= 3810.0 && B[(size_t)cy].hi >= 3809.4 && std::fabs(B[(size_t)cy].jx - 2.0) < 0.05, "as the mockup: no green box, one cyan 2.0x box at ~3810");
      C(std::fabs(P.pocPx - 3805.4) < 1e-6, "P 3805.4 (the biggest row between the start and 50%)");
      C(P.endBar >= 0 && D.B[(size_t)P.endBar].t == day + 5 * 3600 + 39 * 60 && P.endWhy == 1, "P touched at 5:39 AM (0.2 x Wilder ATR(13), the Price Wave rule; the mockup's simpler ATR said 5:36)");
      C(P.s == i1 && P.e == i2, "the column on point 1, P's end looked for after point 2"); }
    // bearish: point 2 below point 1
    { bpt::Tool b = t; std::swap(b.p1, b.p2); const swc::WavePoc P = bpt::build(D, b, i1, i2, rowsOf(i1, i2), 0.1);
      C(P.ok && P.dir == -1 && P.pocPx >= 3806.25 - 0.05 - 1e-9 && P.pocPx <= 3812.3 + 1e-9, "point 2 below point 1 = bearish, P between the start (top) and 50%"); }
    // points too close / same candle
    { bpt::Tool b = t; b.p2 = b.p1 + 0.1; C(!bpt::build(D, b, i1, i2, rowsOf(i1, i2), 0.1).ok, "two prices 1 tick apart: no profile");
      C(!bpt::build(D, t, i1, i1, rowsOf(i1, i1), 0.1).ok, "one candle: no profile"); }
    // ---- handles and drags
    { std::vector<bpt::Hand> H(2); H[0].ok = H[1].ok = true; H[0].a = { 100, 200 }; H[0].b = { 300, 100 }; H[0].m = { 200, 150 }; H[1].a = { 105, 205 }; H[1].b = { 500, 500 }; H[1].m = { 302, 352 };
      bpt::Grab g = bpt::hit(H, 104, 204); C(g.k == 1 && g.w == 1, "the nearest handle wins (tool 2's point 1)");
      g = bpt::hit(H, 200, 152); C(g.k == 0 && g.w == 3, "the middle handle");
      g = bpt::hit(H, 400, 400); C(g.k < 0, "far from every handle: nothing grabbed (the click goes to IRT)");
      H[0].ok = false; g = bpt::hit(H, 300, 100); C(g.k < 0, "a tool not drawn is not grabbed"); }
    { bpt::Tool d = bpt::dragged(t, 2, T, i1, i2, i2, 3812.3, i2 + 3, 3814.04, 0.1);
      C(d.t2 == T[(size_t)i2 + 3] && std::fabs(d.p2 - 3814.0) < 1e-9 && d.t1 == t.t1 && d.p1 == t.p1, "point 2 dragged right 3 candles and up, snapped to the tick; point 1 stays");
      d = bpt::dragged(t, 1, T, i1, i2, i1, 3800.2, i1 - 2, 3799.0, 0.1);
      C(d.t1 == T[(size_t)i1 - 2] && std::fabs(d.p1 - 3799.0) < 1e-9 && d.t2 == t.t2, "point 1 dragged left and down");
      d = bpt::dragged(t, 3, T, i1, i2, i1 + 4, 3806.0, i1 + 9, 3807.0, 0.1);
      C(d.t1 == T[(size_t)i1 + 5] && d.t2 == T[(size_t)i2 + 5] && std::fabs(d.p1 - 3801.2) < 1e-9 && std::fabs(d.p2 - 3813.3) < 1e-9, "the middle moves both by 5 candles and +1.0");
      d = bpt::dragged(t, 3, T, i1, i2, i1, 3806.0, i1 + 10000, 3806.0, 0.1);
      C(d.t2 == T.back() && d.t1 == T[(size_t)(i1 + ((int)T.size() - 1 - i2))], "moving both past the last candle stops at it, the width kept"); }
    { std::vector<bpt::Tool> T; bpt::Tool a; a.t1 = 18000; a.t2 = 50400; a.p1 = 7319.75; a.p2 = 7207.5; bpt::addTool(T, a, 10800);
      bpt::Tool b = a; b.p1 = 7322.75; b.p2 = 7201.25; bpt::addTool(T, b, 10800); bpt::Tool c = a; c.t1 = 50400; c.t2 = 18000; bpt::addTool(T, c, 10800);
      bpt::Tool d = a; d.t1 = 100000; d.t2 = 130000; bpt::addTool(T, d, 10800);
      C(T.size() == 2 && T[0].t1 == 50400 && T[1].t1 == 100000, "(1.0.3) a new drawing on the same two candles replaces the old one");
      std::vector<bpt::Tool> R = { a, b, d, c }; const std::vector<bpt::Tool> D = bpt::dedupe(R, 10800); C(D.size() == 2 && D[1].t1 == 50400, "(1.0.3) saved repeats merged, latest kept"); }
    { const std::vector<bpt::Tool> L = bpt::parse("BlockProfile 1.0.3\n1796619600 7319.75 1796652000 7207.5\n1796619600 7320 1796652000 7205 7310.5 7212.25 ESZ6\n1 2 3 4 5 6 X Y\n");
      C(L.size() == 2 && L[0].sym.empty() && L[0].c1 == 0 && L[1].sym == "ESZ6" && L[1].c1 == 7310.5 && L[1].c2 == 7212.25, "(1.1.0) a 1.0.x line and a line with the roll anchor; a bad one skipped");
      const std::vector<bpt::Tool> R = bpt::parse(bpt::fmt(L)); C(R.size() == 2 && R[0].sym.empty() && R[1].sym == "ESZ6" && R[1].c2 == 7212.25, "(1.1.0) round trip with the anchor");
      bpt::Tool t = L[1]; C(bpt::rollTo(t, "ESZ6", 1, 1, 0.25) == 0, "(1.1.0) same contract: nothing");
      C(bpt::rollTo(t, "ESH7", 7365.25, 7266.0, 0.25) == 1 && t.p1 == 7374.75 && t.p2 == 7258.75 && t.sym == "ESH7" && t.c1 == 7365.25, "(1.1.0) roll: each point moves by its candle's close difference");
      bpt::Tool u2 = L[1]; C(bpt::rollTo(u2, "ESH7", 0, 7266.0, 0.25) == -1 && u2.sym == "ESZ6" && u2.p1 == 7320, "(1.1.0) the candle not in the new history: unchanged (hidden)");
      bpt::Tool w = L[0]; C(bpt::rollTo(w, "ESZ6", 7310.5, 7212.25, 0.25) == 1 && w.sym == "ESZ6" && w.p1 == 7319.75 && w.c1 == 7310.5, "(1.1.0) a 1.0.x tool adopts the chart's contract, prices unchanged"); }
    std::printf("t_bpt: %d passed, %d failed\n", pass, fail); return fail ? 1 : 0;
}
