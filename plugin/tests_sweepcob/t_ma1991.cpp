// t_ma1991.cpp - Price Wave 1.99.1 (Rassul 2026-12-14 21:52 CT "also add a 3period ma , the idea is that if the close is above the 3 period ma in an
// uprotation , the immedicate trend is up and vice versa"; 21:58 the 3-hour chart, a coloured line, a simple MA of 3 closes): swc::ma3Layout on his
// ES 3-hour candles (es3h_1214_bars.txt, bar END times) - the colours the mockup showed, the MA values, the 3-minute chart untouched, bad input.
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main() {
    swc::Engine E; E.htfMode = true; E.setMarket("ES", 0.25, 10800); { std::ifstream in("es3h_1214_bars.txt"); long long t; double o, h, l, c, v;
        while (in >> t >> o >> h >> l >> c >> v) { swc::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); } }
    const swc::Engine T = swc::liveView(E, nullptr); const int n = (int)T.B.size(); chk(n == 80, "80 candles");
    swc::View v; v.l = 0; v.t = 0; v.r = 1240; v.b = 760; v.first = 0; v.last = n - 1; v.bw = 12; v.htf = true;
    v.X = [](int j) { return 16.0 + j * 12; }; v.Y = [](double p) { return 10 + (7460 - p) * 1.45; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
    const std::vector<swc::Prim> L = swc::ma3Layout(T, v);
    chk((int)L.size() == n - 3, "one segment per candle from the 4th on (" + std::to_string(L.size()) + ")");
    auto seg = [&](long long t) { for (int i = 0; i < n; ++i) if (T.B[(size_t)i].t == t) for (const auto& p : L) if (p.x1 == (int)std::lround(v.X(i))) return p; return swc::Prim(); };
    auto yOf = [&](double p) { return (int)std::lround(v.Y(p)); };
    {   const swc::Prim p = seg(1797224400LL);   // Dec 14 5 AM: the up wave closed 7148.50 under the MA 7170.17 - grey (stalling)
        chk(p.k == 2 && p.col == swc::C_MA_GREY && p.y1 == yOf((7190.0 + 7172.0 + 7148.5) / 3), "Dec 14 5 AM: up wave closed under the MA (7148.50 < 7170.17) - grey"); }
    chk(seg(1797235200LL).col == swc::C_MA_GREY, "(2.0.6) Dec 14 8 AM: at its close the rotation was still UP (the 3-bar reversal down came later), closed under the MA - grey");
    chk(seg(1796976000LL).col == swc::C_UP, "Dec 11 8 AM: up wave closed over the MA (7111.25 > 7057.92) - green");
    chk(seg(1796965200LL).col == swc::C_MA_GREY, "Dec 11 5 AM: the low candle of the down wave closed over the MA - grey");
    chk(seg(1796878800LL).col == swc::C_DN, "(2.0.6) Dec 10 5 AM: down, closed 7220.00 vs the MA 7219.92 - within half a tick, counts with the wave - red");
    chk(seg(1796857200LL).col == swc::C_MA_GREY, "(2.0.6) Dec 9 11 PM: at its close the rotation was still UP, closed under the MA - grey");
    // (2.0.4, Rassul 2026-12-16 08:39 "no 3 bar based reversal") the bounce after the Dec 14 low is the dynamic ZigZag's provisional leg, not a 3-bar
    // reversal: the confirmed rotation is still DOWN - the 8 PM candle (closed under the MA) red (was grey), the forming 11 PM one (over the MA) grey (was green)
    chk(seg(1797289200LL).col == swc::C_MA_GREY, "Dec 14 11 PM (forming): no 3-bar reversal - still down, closed 7095.75 over the MA 7077.50 - grey");
    chk(seg(1797278400LL).col == swc::C_DN, "Dec 14 8 PM: no 3-bar reversal - down, closed under the MA - red");
    chk(seg(1796745600LL).col == swc::C_UP, "(2.0.6) Dec 8 4 PM: the close (7251.25) EQUALS the MA, the rotation UP at its close - green");
    // every colour = the approved mockup's (htf-ma3-mockup.html, panel A: Dec 1 - 14, 77 segments), candle 3 on
    {   static const std::string M = "GGGgRRgGgGgRgRRRgGGGRRggRRRRRggRRRggGGgggGGgRRgGGgGgggRRRRRgRRgGGGgGGGggRRRRg";   // (2.0.6) as of each close (was GGGRRRGGRgRRgRRRGGggRRggRRRRRggRRRGGGGgggggRRRGGGgGgRRgRRRRgRRgGGGgGGGgRRRRRg: the confirmed wave each candle ended up in)   // G green, R red, g grey; (2.0.4) the last two by the confirmed rotation (were gG: the provisional leg)
        std::string got; for (const auto& p : L) got += p.col == swc::C_UP ? 'G' : p.col == swc::C_DN ? 'R' : 'g';
        chk(got == M, "all 77 colours (" + got + ")");
        // (2.0.6) independent: each candle's colour from an engine rebuilt from scratch on the candles up to it (= what the Trend row showed at that close)
        std::vector<swc::Bar> BB(T.B.begin(), T.B.end()); std::string pre;
        for (int i = 3; i < n; ++i) { swc::Engine P; P.htfMode = true; P.setMarket("ES", 0.25, 10800); for (int j = 0; j <= i; ++j) P.addBar(BB[(size_t)j]);
            const int st = swc::ma3State(P, i, swc::rotAt(P, i)); pre += st > 0 ? 'G' : st < 0 ? 'R' : 'g'; }
        chk(got == pre, "(2.0.6) every candle = its colour at its close (rebuilt candle by candle: " + pre + ")"); }
    // (2.0.6, Rassul 13:44 "the current rotation is down and the close hasn't occurred yet") the forming candle keeps the last close's colour
    {   std::vector<swc::Bar> BB(T.B.begin(), T.B.end() - 1); swc::Engine E2; E2.htfMode = true; E2.setMarket("ES", 0.25, 10800); for (const auto& b : BB) E2.addBar(b);
        const swc::Engine V2 = swc::liveView(E2, &T.B.back()); const auto L2 = swc::ma3Layout(V2, v, (int)E2.B.size()), L3 = swc::ma3Layout(V2, v);
        chk(!L2.empty() && L2.back().col == swc::C_DN && L2[L2.size() - 2].col == swc::C_DN && L3.back().col == swc::C_MA_GREY,
            "(2.0.6) the forming 11 PM candle (over the MA) keeps the 8 PM close's red; without formIdx it would be grey");
        std::vector<swc::Prim> P2 = swc::ma3Layout(V2, v); swc::ma3PinLast(P2, v, (int)E2.B.size() - 1, -1);
        chk(P2.back().col == swc::C_DN && P2[P2.size() - 2].col == swc::C_DN, "(2.0.6) ma3PinLast pins the forming segment with the last closed one"); }
    {   chk(T.rotC.size() + 1 == T.B.size(), "(2.0.6) one rotation recorded per closed candle but the newest");
        swc::Engine R = E; R.reset(); chk(R.rotC.empty() && R.B.empty(), "(2.0.6) reset clears it"); }
    { bool ok = true; for (const auto& p : L) if (!(p.col == swc::C_UP || p.col == swc::C_DN || p.col == swc::C_MA_GREY) || p.k != 2 || p.thin || p.dash) ok = false; chk(ok, "only green / red / grey, solid 2 px"); }
    { bool ok = true; for (size_t i = 1; i < L.size(); ++i) if (L[i].x0 != L[i - 1].x1 || L[i].y0 != L[i - 1].y1) ok = false; chk(ok, "one joined line"); }
    // the state rule on its own
    { double m = 0; chk(swc::ma3State(T, 1, 1, &m) == -2, "no MA before the 3rd candle"); chk(swc::ma3State(T, 79, 1, &m) == 1 && std::fabs(m - 7077.5) < 1e-9, "the MA = (7076.50 + 7060.25 + 7095.75) / 3");
      chk(swc::ma3State(T, 79, -1) == 0 && swc::ma3State(T, 79, 0) == 0, "a close over the MA in a down wave or with no wave: grey"); }
    // visible range only
    { swc::View w = v; w.first = 60; w.last = 70; const auto Q = swc::ma3Layout(T, w); chk(Q.size() == 12 && Q.front().x0 == (int)std::lround(v.X(59)), "drawn for the visible candles (+1 into the next)"); }
    // the 3-minute chart and other panes: nothing
    { swc::View w = v; w.htf = false; chk(swc::ma3Layout(T, w).empty(), "not a 3-hour chart: no MA"); }
    // bad input
    { swc::Engine Z = E; Z.B[(size_t)5].c = 0; const auto Q = swc::ma3Layout(swc::liveView(Z, nullptr), v); bool ok = true;
      for (const auto& p : Q) if (p.y0 < -100 || p.y1 < -100 || p.y0 > 2000 || p.y1 > 2000) ok = false; chk(ok && (int)Q.size() == n - 3 - 4, "a dead (0) close: the 4 segments that use it left out, the line never jumps off the pane (" + std::to_string(Q.size()) + ")"); }
    { swc::Engine Z = E; Z.B[(size_t)70].c = std::nan(""); const swc::Engine Tz = swc::liveView(Z, nullptr); const auto Q = swc::ma3Layout(Tz, v);
      bool ok = true; for (const auto& p : Q) if (p.x1 >= (int)std::lround(v.X(70)) && p.x1 <= (int)std::lround(v.X(73))) ok = false; chk(ok && (int)Q.size() == n - 3 - 4, "a NaN close: the 4 segments that use it are left out"); }
    { swc::Engine Z; Z.htfMode = true; Z.setMarket("ES", 0.25, 10800); chk(swc::ma3Layout(Z, v).empty(), "no candles: nothing"); }
    { swc::View w = v; w.X = nullptr; chk(swc::ma3Layout(T, w).empty(), "no X: nothing"); }
    chk(std::string(swc::VERSION) == "2.0.6", "version 1.99.3");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
