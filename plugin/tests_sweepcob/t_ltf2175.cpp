// 2.17.5 (Rassul 2026-12-24 08:45 CT): the Trend row's 3-minute arrow = his VWAP trend. ltfTrend against VwapTrendLogic.h (the rule as built 2026-10-10)
// on every candle of random days, the mirror, the first 10 candles, after the close. With a file of real candles (argv 1: t o h l c v): the same + the turns.
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
#include "../SweepCobLogic.h"
#include "../VwapTrendLogic.h"
#include <cstdio>
#include <random>
static long n20 = 0, bad20 = 0, early = 0, badEarly = 0, post = 0, badPost = 0, badMir = 0, seen[3] = { 0, 0, 0 };
struct Ref { std::vector<vtl::SBar> sb; svl::Acc a; long ss = -1; int sk = -1, lastR = 0;
    void add(const swc::Engine& E) { const swc::Bar& b = E.B.back(); const auto c = E.cls.back(); if (c.kind == svl::POST || c.kind == svl::NONE) return;
        if (c.sess != ss || (int)c.kind != sk) { ss = c.sess; sk = c.kind; sb.clear(); a.reset(); }
        a.add((b.h + b.l + b.c) / 3.0, b.v); if (!a.ok()) return; vtl::SBar y; y.h = b.h; y.l = b.l; y.c = b.c; y.vw = a.vw; y.sd = a.sd(); sb.push_back(y); } };
static void check(const swc::Engine& E, Ref& R) {
    R.add(E); const int g = swc::ltfTrend(E), k = (int)E.cls.back().kind, n = (int)R.sb.size(); ++seen[g + 1];
    if (k == svl::NONE) { if (g) ++badPost; return; }
    if (k == svl::POST) { ++post; if (R.sk == svl::RTH && R.ss == E.cls.back().sess && g != R.lastR) ++badPost; return; }
    if (n < swc::LTF_MIN) { ++early; if (g) ++badEarly; }
    if (n >= 20) { ++n20; if (g != vtl::evalWindow(R.sb.data(), n).state) ++bad20; }
    R.lastR = g; }
int main(int ac, char** av) {
    if (ac > 1) { swc::Engine E; E.setMarket(ac > 2 ? av[2] : "ES", ac > 3 ? atof(av[3]) : 0.25, 180); Ref R; FILE* f = std::fopen(av[1], "r"); long long t; double o, h, l, c, v; long turns = 0, days = 0; int pv = 0; long ds = -1;
        while (f && std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &t, &o, &h, &l, &c, &v) == 6) { swc::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; E.addBar(b); check(E, R);
            if (E.cls.back().kind == svl::RTH) { if (E.cls.back().sess != ds) { ds = E.cls.back().sess; ++days; pv = 0; } const int g = swc::ltfTrend(E); if (g) { if (pv && g != pv) ++turns; pv = g; } } }
        if (f) std::fclose(f); std::printf("%s: %ld days, %.1f turns a day; %ld candles checked, %ld different; early %ld bad %ld; after the close %ld bad %ld\n", ac > 2 ? av[2] : "", days, days ? (double)turns / days : 0.0, n20, bad20, early, badEarly, post, badPost);
        return bad20 || badEarly || badPost; }
    std::mt19937 g(7); auto U = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(g); };
    for (int z = 0; z < 6; ++z) { swc::Engine E, M; E.setMarket("ES", 0.25, 180); M.setMarket("ES", 0.25, 180); Ref R; double px = 7000, drift = 0; long long t0 = 20800LL * 86400;
        for (int i = 0; i < 480 * 5; ++i) { const long long t = t0 + 180LL * (i + 1); const long long sod = t % 86400; if (sod > 57600 && sod <= 61200) continue;   // 16:00 - 17:00
            if (i % 60 == 0) drift = U(-0.8, 0.8); swc::Bar b; b.t = t; b.o = px; px = std::round((px + drift + U(-4, 4)) * 4) / 4; b.c = px; b.h = std::max(b.o, b.c) + 0.25 * std::floor(U(0, 8)); b.l = std::min(b.o, b.c) - 0.25 * std::floor(U(0, 8)); b.v = std::floor(U(1, 5000));
            swc::Bar m = b; m.o = 14000 - b.o; m.c = 14000 - b.c; m.h = 14000 - b.l; m.l = 14000 - b.h; E.addBar(b); M.addBar(m); check(E, R); if (swc::ltfTrend(M) != -swc::ltfTrend(E)) ++badMir; } }
    { swc::Engine E; if (swc::ltfTrend(E) != 0) ++badEarly; }
    const bool ok = !bad20 && !badEarly && !badPost && !badMir && n20 > 5000 && early > 100 && post > 50 && seen[0] > 500 && seen[1] > 500 && seen[2] > 500;
    std::printf("t_ltf2175: %ld candles as VwapTrendLogic.h (%ld different), first 10: %ld (%ld bad), after the close %ld (%ld bad), mirror %ld bad; red %ld dash %ld green %ld -> %s\n", n20, bad20, early, badEarly, post, badPost, badMir, seen[0], seen[1], seen[2], ok ? "ALL PASS" : "FAIL");
    return !ok; }
