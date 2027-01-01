// t_tor2750.cpp - Price Wave 2.75.0 (Rassul 2027-01-01 15:33 CT "Tor needs to be less than 100%"): on real candles no Tor reaches the start of its Rly / Cob / BO / BD; the other tests are as they were.
// Build: g++ -std=c++17 -O2 -I.. t_tor2750.cpp -o t && ./t   (needs ez2700_<MKT>.txt; -DSWC_TOR_UNDER_100=0 prints the old rule)
#include <cstdio>
#include <cstring>
#include "SweepCobLogic.h"
static int P = 0, F = 0; static void ok(bool c, const std::string& s) { c ? ++P : ++F; std::printf("%s %s\n", c ? "ok  " : "FAIL", s.c_str()); }
static std::vector<swc::Bar> load(const std::string& p) { std::vector<swc::Bar> v; swc::Bar b; if (FILE* f = std::fopen(p.c_str(), "r")) { while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) v.push_back(b); std::fclose(f); } return v; }
int main(int n, char** a) { const std::string dir = n > 1 ? a[1] : ""; int all = 0, past = 0, oth = 0;
    struct M { const char* m; double tk; } ms[] = { { "ES", .25 }, { "NQ", .25 }, { "CL", .01 }, { "GC", .1 }, { "HG", .0005 }, { "EU", .00005 } };
    for (const M& q : ms) { const std::vector<swc::Bar> B = load(dir + (n > 1 ? "" : "ez2700_") + q.m + ".txt"); if (B.size() < 500) { std::printf("skip %s\n", q.m); continue; }
        swc::Engine E; E.setMarket(q.m, q.tk, 180); for (const swc::Bar& b : B) E.addBar(b); const swc::Engine V = swc::liveView(E, nullptr); int t = 0, h = 0, o = 0;
        for (const swc::Wave& w : V.W) { if (w.toi) { ++t; h += swc::retText(w.ret).size() > 3 || std::lround(w.ret * 100) >= 100; } o += w.pb || w.tst || w.bkt || w.tpoc || w.tlpoc; }
        all += t; past += h; oth += o; std::printf("     %s: %d Tor, %d of them at 100%% or more; other tests %d\n", q.m, t, h, o); }
    std::printf("     all: %d Tor, %d at 100%% or more; other tests %d\n", all, past, oth);
    if (swc::TOR_UNDER_100) ok(past == 0, "no Tor at 100% or more"); ok(all > 20, "there are Tors to look at");
    {   // by hand: the same up wave, its pullback ending 1 tick over the origin, on it, and 2 ticks under it with the close back over it
        for (int q = 0; q < 3; ++q) { swc::Engine E; E.setMarket("ES", .25, 180); E.perSec = 180; swc::Wave r, p; r.dir = 1; r.s = 0; r.e = 1; r.size = 20; p.dir = -1; p.s = 1; p.e = 2; swc::Bar b0, b1, b2; b0.l = 100; b0.h = 101; b1.h = 120; b1.l = 118; b2.h = 104; b2.l = q == 0 ? 100.25 : q == 1 ? 100 : 99.5; b2.c = 102; E.B = { b0, b1, b2 };
            const double x = swc::pullRet(E, p, r); const bool tor = std::lround(x * 100.0) < 100; ok(tor == (q == 0), "a pullback to " + swc::retText(x) + (q == 0 ? " can be a Tor" : " is none")); } }
    std::printf("%d pass, %d fail\n", P, F); return F ? 1 : 0; }
