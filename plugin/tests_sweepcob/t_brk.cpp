// t_brk.cpp -- SweepCobLogic 1.33.0 (Rassul 2026-12-04 10:06 CT, GC "the break bar should be increasing in range over the prior bar and
// breaking the pivot which is what the second bar does"): isBreakBar = closes through the pivot, from at / before it, with a bigger range.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_brk.cpp -o t_brk && ./t_brk
#include "../SweepCobLogic.h"
#include <cstdio>
static int ok = 0, bad = 0;
static void C(bool c, const char* m) { if (c) ++ok; else { ++bad; std::printf("FAIL %s\n", m); } }
int main() {
    swc::Engine E; auto B = [](double o, double h, double l, double c) { swc::Bar b; b.o = o; b.h = h; b.l = l; b.c = c; return b; };
    const double piv = 3760.6;   // GC 12-04: the 8:52 pivot high
    E.B = { B(3752, 3754, 3751, 3753.5),    // 0
            B(3753.5, 3755, 3752.5, 3754),  // 1 range 2.5
            B(3754, 3760.7, 3753.0, 3759.0),// 2 the old B: a bigger range, pokes above 3760.6, CLOSES below it
            B(3759, 3768.0, 3757.5, 3763.0),// 3 the real break: closes above, range 10.5 > 7.7
            B(3763, 3765, 3761, 3764) };    // 4 already above: not a break
    C(!swc::isBreakBar(E, 2, piv, true), "the bar that only pokes above the pivot (closes below) is not the break bar");
    C(swc::isBreakBar(E, 3, piv, true), "the next bar - closes above with a bigger range - is the break bar");
    C(!swc::isBreakBar(E, 4, piv, true), "a bar already above the pivot is not a break");
    E.B[3].l = 3761.0; E.B[3].h = 3770.0; C(swc::isBreakBar(E, 3, piv, true), "opens above after the prior bar closed below: still the break (the prior close is at / below)");
    E.B[3].h = 3762.0; E.B[3].l = 3758.0; C(!swc::isBreakBar(E, 3, piv, true), "range not bigger than the bar before (4.0 < 7.7): no break");
    // bear mirror
    E.B = { B(100, 101, 99, 100), B(100, 100.5, 99.5, 100), B(100, 100.6, 98.4, 99.2) };
    C(swc::isBreakBar(E, 2, 99.3, false) && !swc::isBreakBar(E, 2, 99.1, false), "bear: closes below the pivot with a bigger range (not when it closes above it)");
    C(!swc::isBreakBar(E, 0, 98.5, false) && !swc::isBreakBar(E, 9, 98.5, false), "no bar before / out of range");
    std::printf("t_brk: %d passed, %d failed\n", ok, bad); return bad ? 1 : 0;
}
