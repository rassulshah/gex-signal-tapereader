// t_press3.cpp - PressRead.h 1.0.15: a swing nicked by one tick stays live for LOCAL_LIVE candles. CL (CLF7) 2026-11-29, candles ending
// 7:57 PM .. 8:45 PM CT (IRT chart): the 8:18 PM low 83.30 is nicked to 83.29 at 8:33 PM, run to 83.24 at 8:36 PM and to 83.22 on a 4.0x sell
// burst at 8:39 PM (close 83.35, back above) - Rassul 22:02 CT "did you find a local stop run ?"
#include "../PressRead.h"
#include <cassert>
#include <cstdio>
int main() {
    const double H[] = { 83.49, 83.49, 83.56, 83.53, 83.48, 83.41, 83.38, 83.36, 83.39, 83.48, 83.45, 83.45, 83.52, 83.32, 83.36, 83.44, 83.42 };
    const double L[] = { 83.39, 83.42, 83.45, 83.43, 83.35, 83.33, 83.31, 83.30, 83.33, 83.40, 83.39, 83.40, 83.29, 83.24, 83.22, 83.35, 83.35 };
    const double Cl[] = { 83.48, 83.49, 83.54, 83.45, 83.36, 83.37, 83.33, 83.32, 83.39, 83.41, 83.44, 83.42, 83.32, 83.26, 83.35, 83.39, 83.40 };
    std::vector<prd::Cdl> C(17); for (int i = 0; i < 17; ++i) { C[(size_t)i].ok = true; C[(size_t)i].h = H[i]; C[(size_t)i].l = L[i]; C[(size_t)i].c = Cl[i]; C[(size_t)i].o = Cl[i]; }
    assert(prd::swingLow(C, 7));
    const prd::Local a = prd::localRun(C, 12, -1), b = prd::localRun(C, 13, -1), c = prd::localRun(C, 14, -1);
    assert(a.k == 12 && a.p == 7 && a.px == 83.30);                          // 8:33 PM: the first break (one tick)
    assert(b.k == 13 && b.p == 7);                                           // 8:36 PM: a new low inside the live span
    assert(c.k == 14 && c.p == 7 && c.side == -1 && c.px == 83.30);          // 8:39 PM: the run he circled - found
    assert(prd::localRun(C, 15, -1).k < 0);                                  // 8:42 PM: not below the swing
    { std::vector<prd::Cdl> D = C; D[14].l = 83.25; assert(prd::localRun(D, 14, -1).k < 0); }     // no new extreme beyond the break = not a run
    { std::vector<prd::Cdl> D = C; D[8].l = 83.29; D[8].h = 83.39; assert(prd::localRun(D, 14, -1).k < 0 || prd::localRun(D, 14, -1).p != 7); }   // first broken 6 candles before: too long ago
    assert(prd::reclaimed(C, 14, 14, -1, 83.30));                            // and reclaimed on the same candle
    std::printf("t_press3 OK\n"); return 0;
}
