// t_vr1260.cpp - VolRangeLogic 1.26.0 (Rassul 2026-12-11 10:20 CT): every Range pane bar in its candle's colour; the Volume pane unchanged.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_vr1260.cpp -o t && ./t
#include "../VolRangeLogic.h"
#include <cstdio>
static int fails = 0; static void C(bool c, const char* w) { std::printf("%s: %s\n", c ? "PASS" : "FAIL", w); if (!c) ++fails; }
static vrr::Bar bar(long long t, double o, double h, double l, double c, double v) { vrr::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; b.v = v; return b; }
int main() {
    for (int mode : { vrr::RANGE, vrr::VOL }) {
        vrr::Engine E; E.mode = mode; E.tick = 0.25; E.spb = 180; E.hlOn = true; long long t = 20000LL * 86400 + 9 * 3600;
        for (int i = 0; i < 12; ++i) { const bool up = i % 3 != 0; E.addBar(up ? bar(t, 100, 102, 99, 101.5, 100 + i) : bar(t, 101.5, 102, 99, 99.5, 100 + i), t); t += 180; }
        vrr::View v; v.l = 0; v.t = 0; v.r = 900; v.b = 120; v.first = 0; v.last = (int)E.V.size() - 1; v.bw = 10; v.X = [](int j) { return 150.0 + j * 40; };
        const std::vector<vrr::Prim> P = vrr::layout(E, v, nullptr);
        int up = 0, dn = 0, grey = 0; for (const vrr::Prim& q : P) if (q.fill && q.y1 == v.b) { if (q.col == vrr::C_UP) ++up; else if (q.col == vrr::C_DN) ++dn; else if (q.col == vrr::C_GREY) ++grey; }
        if (mode == vrr::RANGE) C(grey == 12 && up == 0 && dn == 0, "Range pane (1.27.0, superseding 1.26.0): grey again - no R / B bar in this data");   // was 1.26.0: 8 green up candles, 4 red down candles, no grey bar
        else C(grey >= 10, "Volume pane: unmarked bars stay grey");
    }
    std::printf("t_vr1260: %s\n", fails ? "FAILED" : "all passed"); return fails ? 1 : 0;
}
