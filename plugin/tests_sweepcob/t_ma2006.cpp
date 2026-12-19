// t_ma2006.cpp - Price Wave 2.0.6 (Rassul 2026-12-16 13:26 CT CL 3-hour "why is this gray ? it should be red", 13:27 "and this should be green",
// 13:40 "do you realize that the clolor is supposed to be red", 13:41 "yes"; 13:43-13:44 ES daily "why did you make the ma gray", "the current
// rotation is down and the close hasn't occurred yet"; cl-3h-ma-colour-mockup.html): the 3-MA line keeps each candle's colour AS OF ITS CLOSE,
// a close within half a tick of the MA counts with the wave, the forming candle keeps the last close's colour.
// Fixture: cl3h_1216.txt = his CLF7 3-hour chart (lsFlexLevels ChartView export 2026-12-16 13:29, bar END times; the last bar = forming).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
int main() {
    std::vector<swc::Bar> B; { std::ifstream in("cl3h_1216.txt"); long long t; double o, h, l, c, v;
        while (in >> t >> o >> h >> l >> c >> v) { swc::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; B.push_back(b); } }
    chk(B.size() == 237, "237 candles (" + std::to_string(B.size()) + ")");
    const swc::Bar form = B.back(); B.pop_back();
    swc::Engine E; E.htfMode = true; E.setMarket("CL", 0.01, 10800); for (const auto& b : B) E.addBar(b);
    const swc::Engine V = swc::liveView(E, &form); const int n = (int)V.B.size();
    swc::View v; v.l = 0; v.t = 0; v.r = 4000; v.b = 800; v.first = 0; v.last = n - 1; v.bw = 12; v.htf = true;
    v.X = [](int j) { return 10.0 + j * 15; }; v.Y = [](double p) { return 10 + (90 - p) * 30; };
    const std::vector<swc::Prim> L = swc::ma3Layout(V, v, (int)E.B.size());
    auto col = [&](long long t) { for (int i = 0; i < n; ++i) if (V.B[(size_t)i].t == t) for (const auto& p : L) if (p.x1 == (int)std::lround(v.X(i))) return (int)p.col; return -1; };
    const int G = (int)swc::C_UP, R = (int)swc::C_DN, Y = (int)swc::C_MA_GREY;
    // his first circle: Fri 12/11 2 PM and 4 PM - the rotation down at their close (the 3-bar reversal up came Sun 8 PM), closed under the MA
    chk(col(1796997600LL) == R, "Fri 12/11 2 PM: down at its close, 77.06 under the MA 77.39 - red (2.0.5: grey, recoloured by the later up wave)");
    chk(col(1797004800LL) == R, "Fri 12/11 4 PM: down at its close, 76.95 under the MA 77.12 - red");
    chk(col(1797192000LL) == G, "Sun 12/13 8 PM: the 3-bar reversal up, closed over the MA - green");
    // his second circle: Mon 12/14 2 AM closed 77.73, the MA 77.733 (a third of a tick over it)
    chk(col(1797213600LL) == G, "Mon 12/14 2 AM: up, closed AT the MA (within half a tick) - green (2.0.5: grey)");
    // the candles after the 78.47 high: the rotation still up at their close (the reversal down came at 4 PM), closed under the MA
    chk(col(1797235200LL) == G && col(1797246000LL) == G && col(1797256800LL) == G, "(2.0.9) Mon 12/14 8 AM / 11 AM / 2 PM: still up at their close, inside closes keep the up state (the 5 AM close 78.17 over the 2 AM high 78.14) - green");
    // every candle = its colour at its close, rebuilt candle by candle (= what the Trend row showed then)
    {   bool ok = true; int bad = -1;
        for (int i = 200; i < (int)E.B.size(); ++i) { swc::Engine P; P.htfMode = true; P.setMarket("CL", 0.01, 10800); for (int j = 0; j <= i; ++j) P.addBar(B[(size_t)j]);
            const int st = swc::ma3State(P, i, swc::rotAt(P, i)); const int want = st > 0 ? G : st < 0 ? R : Y;
            int got = -1; for (const auto& p : L) if (p.x1 == (int)std::lround(v.X(i))) got = (int)p.col;
            if (got != want) { ok = false; if (bad < 0) bad = i; } }
        chk(ok, "candles 200 - 235 = their colour at their close (first mismatch " + std::to_string(bad) + ")"); }
    // the forming candle keeps the last close's colour; ma3PinLast covers it too
    {   double m0 = 0, m1 = 0; const int last = (int)E.B.size() - 1; swc::ma3State(V, last, 0, &m0); swc::ma3State(V, n - 1, 0, &m1);
        const int lc = swc::ma3State(V, last, V.rotC[(size_t)last]); const int want = lc > 0 ? G : lc < 0 ? R : Y;
        chk((int)L.back().col == want && L.back().y1 == (int)std::lround(v.Y(m1)), "the forming candle: the last close's colour, the MA point at the live price");
        std::vector<swc::Prim> P = swc::ma3Layout(V, v); swc::ma3PinLast(P, v, last, -1); chk((int)P.back().col == R, "ma3PinLast: the forming segment pinned too"); }
    // the half-tick rule
    chk(swc::maSide(77.73, (77.50 + 77.97 + 77.73) / 3, 0.01) == 0 && swc::maSide(77.72, 77.7333, 0.01) == -1 && swc::maSide(77.74, 77.7333, 0.01) == 1, "maSide: a third of a tick = at the MA, two thirds = past it");
    chk(swc::maSide(7220.0, 7219.917, 0.25) == 0 && swc::maSide(7220.0, 7219.833, 0.25) == 1 && swc::maSide(7219.75, 7219.917, 0.25) == -1, "maSide on ES (tick 0.25): a third of a tick at, two thirds past");
    chk(swc::maSide(1.0, 1.0, 0) == 0 && swc::maSide(1.2, 1.0, -1) == 1, "maSide: a bad tick falls back to 0.25");
    // the record: one per closed candle but the newest, rebuilt on reset, kept by a copy / live view
    chk(E.rotC.size() + 1 == E.B.size() && V.rotC.size() + 1 == V.B.size(), "rotC: one per candle but the newest");
    {   swc::Engine Z = E; Z.reset(); chk(Z.rotC.empty(), "reset clears rotC"); for (const auto& b : B) Z.addBar(b); chk(Z.rotC == E.rotC, "a replay records the same"); }
    chk(std::string(swc::VERSION) == "2.12.3", "version 2.0.6");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
