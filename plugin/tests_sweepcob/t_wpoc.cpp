// t_wpoc.cpp - lsSweepCobZig 1.38.0 Wave POC (Rassul 2026-12-04 16:30-16:55 CT): ES Dec 2, the latest Rly 11:00 -> 11:54 CT (7408 -> 7437.25),
// its volume at price (MBO trades, 0.5-pt rows) -> P 7413.50 at or below the 38.2% (7426.08)
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int fails = 0;
static void ok(bool c, const char* w) { if (!c) { ++fails; std::printf("FAIL %s\n", w); } }
int main() {
    std::vector<swc::Bar> B; { std::ifstream in("es_1202_bars.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); }
    ok(B.size() > 180, "fixture");
    swc::Engine X; X.setMarket("ES", 0.25, 180); for (size_t i = 0; i + 1 < B.size(); ++i) X.addBar(B[i]); const swc::Engine D = swc::liveView(X, &B.back());
    const int k = swc::latestRlyCob(D); ok(k >= 0, "a Rly / Cob found");
    if (k < 0) { std::printf("FAILED %d\n", fails); return 1; }
    const swc::Wave& w = D.W[(size_t)k]; ok(w.rly && D.B[(size_t)w.s].l == 7408.0 && D.B[(size_t)w.e].h == 7437.25, "the latest is the 11:00 -> 11:54 Rly");
    swc::WavePoc P; P.s = w.s; P.e = w.e; P.dir = w.dir; P.org = 7408.0; P.ext = 7437.25;
    { std::ifstream in("es_1202_rly_vap.txt"); double p, v; while (in >> p >> v) P.rows.push_back(std::make_pair(p, v)); }
    ok(swc::wavePocPick(P, 0.25) && P.pocPx == 7414.0 && P.pocVol == 3206 && std::fabs(P.r38 - 7422.625) < 1e-3, "(2.12.4) P 7414.00 (3.2k), the busiest price 50-80% (7413.50, 5.1k, is 80.3% back)");
    { swc::WavePoc Q = P; Q.dir = -1; Q.org = 7437.25; Q.ext = 7408.0; ok(swc::wavePocPick(Q, 0.25) && Q.pocPx >= Q.r38, "bearish mirror: at or above the 50%"); }
    {   // (1.40.0) ES Dec 4, the 1:42 -> 2:27 PM Rly down 7322.25 -> 7278.25 (Rithmic recording): P 7317 between the origin and the 50% (the old 38.2% rule gave 7295.50)
        swc::WavePoc D; D.dir = -1; D.org = 7322.25; D.ext = 7278.25;
        for (const auto& r : { std::make_pair(7295.5, 2862.0), std::make_pair(7294.5, 3015.0), std::make_pair(7317.0, 2438.0), std::make_pair(7307.0, 1500.0), std::make_pair(7300.0, 2300.0) }) D.rows.push_back(r);
        ok(swc::wavePocPick(D, 0.25) && D.pocPx == 7307.0 && D.r38 == 7300.25, "(2.12.4) Dec 4: P 7307 (7317 is 88.6% back; 7294.50 / 7295.50 are under the 50%)"); }
    { swc::WavePoc Z = P; Z.rows.clear(); Z.rows.push_back(std::make_pair(7436.0, 100.0)); ok(!swc::wavePocPick(Z, 0.25), "no row in the zone: none"); }
    P.endBar = swc::wavePocEnd(D, P); ok(P.endBar == -1, "not closed through yet (the 12:33 Tst held 7419.25)");
    swc::View v; v.l = 0; v.r = 2000; v.t = 0; v.b = 800; v.first = 0; v.last = (int)D.B.size() - 1; v.bw = 6; v.lastX = 1500;
    v.X = [](int j) { return 10.0 + j * 7.0; }; v.Y = [](double p) { return 400 + (7420 - p) * 10; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; }; v.textH = 13;
    const std::vector<swc::Prim> L = swc::wavePocLayout(P, v, 0.25); int nP = 0, nLine = 0; for (const auto& p : L) { if (p.k == 1 && p.s.find("7414.00") != std::string::npos) ++nP; if (p.k == 2 && p.col == 0x0022D3EE && p.x1 == 1500) ++nLine; }
    ok(nP == 1 && nLine == 1 && L.size() > 10, "layout: spine, rows, the P label and its line to the last bar");
    {   // (1.39.0) the P line's end: a touch of P +- 0.2 ATR(13), a close through, 1 hour
        swc::Engine T; for (int j = 0; j < 40; ++j) { swc::Bar b; b.t = 1000 + j * 180; b.o = 100; b.h = 102; b.l = 98; b.c = 100; T.B.push_back(b); }   // ATR = 4
        swc::WavePoc Q; Q.ok = true; Q.e = 14; Q.dir = 1; Q.pocPx = 90; int why = -1;
        ok(swc::wavePocEnd(T, Q, &why) == 34 && why == 3, "1 hour after the wave end (bar 34 = 20 bars x 3 min)");
        T.B[20].l = 90.79; ok(swc::wavePocEnd(T, Q, &why) == 20 && why == 1, "a low within 0.2 ATR (0.8) of P ends it");
        T.B[20].l = 90.81; ok(swc::wavePocEnd(T, Q, &why) == 34, "0.81 above P is not a touch");
        T.B[22].l = 89; T.B[22].c = 89.5; ok(swc::wavePocEnd(T, Q, &why) == 22 && why == 1, "a candle through P touches first");
        swc::WavePoc R = Q; R.dir = -1; R.pocPx = 110; T.B[22].l = 98; T.B[22].c = 100; T.B[25].h = 109.3; ok(swc::wavePocEnd(T, R, &why) == 25 && why == 1, "bearish mirror: a high within 0.2 ATR");
        const std::vector<double> a = swc::wilderAtr(T, 13); ok(a[11] == 0 && std::fabs(a[12] - 4.0) < 1e-9, "Wilder ATR(13) starts at candle 13");
        ok(swc::wpcText(swc::WavePoc()).empty(), "no P: nothing shared");
        swc::WavePoc W = Q; W.r38 = 95; W.ts = 5; W.te = 7; W.endBar = 3; ok(swc::wpcText(W) == "1,90,95,1,5,7", "LRA_WPC_ text"); }
    std::printf("%s %d\n", fails ? "FAILED" : "t_wpoc: all passed", fails); return fails ? 1 : 0; }
