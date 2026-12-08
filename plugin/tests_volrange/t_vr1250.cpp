// t_vr1250.cpp -- VolRangeLogic 1.25.0 (Rassul 2026-12-08 "dont color the bars in the range indicator.."): Range pane bars all grey
#include "../VolRangeLogic.h"
#include <cstdio>
#include <string>
static int np = 0, nf = 0; static void chk(bool c, const char* m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m); } }
static vrr::Bar bar(long long t, double o, double h, double l, double c, double v) { vrr::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; return b; }
static std::vector<vrr::Prim> run(int mode, int& up, int& dn, int& grey) {
    vrr::Engine E; E.mode = mode; E.tick = 0.25; E.spb = 180; E.hlOn = true; long long t = 1796000000;
    for (int i = 0; i < 60; ++i) { const double o = 100 + (i % 7), c = o + ((i % 3) ? 1.5 : -1.5); E.addBar(bar(t, o, std::max(o, c) + 0.5, std::min(o, c) - 0.5, c, 100 + i), t); t += 180; }
    E.addBar(bar(t, 100, 112, 99, 111, 900), t); t += 180;   // a breakout bar: BO / BIG in the Range pane
    E.addBar(bar(t, 111, 111.5, 110, 111, 100), t); t += 180;
    vrr::View v; v.l = 0; v.t = 0; v.r = 3000; v.b = 120; v.first = 0; v.last = (int)E.V.size() - 1; v.bw = 10; v.X = [](int j) { return 20.0 + j * 40; };
    std::vector<vrr::Prim> P = vrr::layout(E, v, nullptr); up = dn = grey = 0;
    for (const vrr::Prim& q : P) if (q.fill && q.x1 - q.x0 >= 4) { if (q.col == vrr::C_UP) ++up; else if (q.col == vrr::C_DN) ++dn; else if (q.col == vrr::C_GREY) ++grey; }
    return P;
}
int main() {
    int up, dn, grey; run(vrr::RANGE, up, dn, grey);
    chk(up == 0 && dn == 0 && grey >= 50, "Range pane: no green / red bars, all grey");
    std::printf("range up %d dn %d grey %d\n", up, dn, grey);
    chk(std::string(vrr::VERSION) == "1.25.0", "version 1.25.0");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
