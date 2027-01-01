// t_nb2760.cpp - Price Wave 2.76.0 (Rassul 2027-01-01 15:41 CT "for the automated block profile , lets remove the blocks for now"): no box, ratio or left border is drawn; the POC, LPoc and target lines are, from the wave's first candle.
// Build: g++ -std=c++17 -O2 -I.. t_nb2760.cpp -o t && ./t          -DSWC_WB_DRAW=1: the same lines with the boxes, as until 2.75.0
#include <cstdio>
#include <cstring>
#include "SweepCobLogic.h"
static int P = 0, F = 0; static void ok(bool c, const std::string& s) { c ? ++P : ++F; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
int main() {
    std::vector<swc::Bar> B; swc::Bar b; if (FILE* f = std::fopen("ez2700_GC.txt", "r")) { while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); std::fclose(f); }
    swc::Engine E; E.setMarket("GC", .1, 180); for (const swc::Bar& x : B) E.addBar(x); const swc::Engine V = swc::liveView(E, nullptr); const int n = (int)V.B.size(); ok(n > 500, "gold candles");
    for (int htf = 0; htf < 2; ++htf) {
        swc::View v; v.htf = htf == 1; v.first = n - 60; v.last = n - 1; v.r = 1200; v.b = 900; v.bw = 14; v.lastX = 60 + 59 * 18; double lo = 1e9, hi = -1e9; for (int i = v.first; i < n; ++i) { lo = std::min(lo, V.B[(size_t)i].l); hi = std::max(hi, V.B[(size_t)i].h); }
        const int f0 = v.first; v.X = [f0](int i) { return 60.0 + (i - f0) * 18; }; v.Y = [lo, hi](double p) { return 850 - (p - lo) / (hi - lo) * 800; }; v.textW = [](const std::string& s) { return (int)s.size() * 7; };
        std::map<long long, swc::WavePoc> all; swc::WpList L; int waves = 0;
        for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if (w.s < v.first || w.e - w.s < 3 || w.live) continue;   // a profile of each wave: its candles' volume spread over their range
            swc::WavePoc q; q.ok = true; q.s = w.s; q.e = w.e; q.dir = w.dir; q.ts = V.B[(size_t)w.s].t; q.org = w.dir > 0 ? V.B[(size_t)w.s].l : V.B[(size_t)w.s].h; q.ext = w.dir > 0 ? V.B[(size_t)w.e].h : V.B[(size_t)w.e].l;
            std::map<long long, double> r; for (int i = w.s; i <= w.e; ++i) { const long long a = std::llround(V.B[(size_t)i].l / .1), z = std::llround(V.B[(size_t)i].h / .1); for (long long t = a; t <= z; ++t) r[t] += V.B[(size_t)i].v / (double)(z - a + 1); }
            for (const auto& x : r) { q.rows.push_back(std::make_pair(x.first * .1, x.second)); if (x.second > q.pocVol) { q.pocVol = x.second; q.pocPx = x.first * .1; } } q.maxVol = q.pocVol; q.lpPx = q.pocPx + (w.dir > 0 ? -1.5 : 1.5); q.lpLots = 40; q.tg[0].px = q.ext + (q.ext - q.org) * .3; q.tg[0].lots = 12; all[q.ts] = q; ++waves; }
        for (const auto& x : all) L.push_back(&x.second);
        const std::vector<swc::Prim> Q = swc::wavePocLayoutAll(all, v, .1, std::vector<swc::Prim>()), Z = swc::lpocLayoutAll(L, v, .1, Q), T = swc::tgtLayoutAll(L, v, .1, Q);
        int box = 0, edge = 0, ratio = 0, side = 0, poc = 0, lab = 0, late = 0, lp = 0, tg = 0, real = 0; for (const auto& x : all) real += !swc::waveBoxes(x.second).empty();
        for (const swc::Prim& p : Q) { const bool cy = p.col == 0x0022D3EE; if (p.k == 0) ++box; if (p.k == 2 && p.thin) ++edge; if (p.k == 2 && !p.thin && p.x0 == p.x1) ++side; if (p.k == 1 && !cy) ++ratio; if (p.k == 1 && cy) ++lab;
            if (p.k == 2 && cy && !p.thin) { ++poc; bool at = false; for (const auto& x : all) at |= p.x0 == (int)std::lround(v.X(x.second.s) - v.bw * .45) + 1; late += !at; } }
        for (const swc::Prim& p : Z) lp += p.k == 2; for (const swc::Prim& p : T) tg += p.k == 2;
        std::printf("     %s: %d waves, %d with boxes worked out | drawn: %d fills, %d box lines, %d borders, %d ratios | POC lines %d, labels %d, LPoc lines %d, target lines %d\n", htf ? "4-hour rules" : "3-minute", waves, real, box, edge, side, ratio, poc, lab, lp, tg);
        const std::string m = htf ? "4-hour: " : "3-minute: "; ok(waves >= 4 && real == waves, m + "the profiles are worked out as before");
        if (!swc::WB_DRAW) { ok(!box && !edge && !side && !ratio, m + "no block, ratio or border"); ok(poc > 0 && lab == waves && !late, m + "every POC label, each line from its wave's first candle"); }
        else ok(box && edge && side == waves, m + "SWC_WB_DRAW 1: the blocks are back");
        if (!htf) ok(lp > 0 && tg > 0, m + "the LPoc and target lines are there"); }
    std::printf("%d pass, %d fail\n", P, F); return F ? 1 : 0; }
