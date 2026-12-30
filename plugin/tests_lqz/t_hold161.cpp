// t_hold161.cpp - KeyOptLogic 1.6.2 (Rassul 2026-12-29 19:02 and 19:44 CT, gold, strike 3560: "1 says cr the other says PS , should that also be CR?"): a strike changes sides when a candle
// closes through it. His gold grid (lvr_gc_1229.csv) and the candles of 6:51 - 7:03 PM.   g++ -std=c++17 -I.. t_hold161.cpp && ./a.out   (from tests_lqz)
#include "KeyOptLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
int main() {
    std::ifstream f("lvr_gc_1229.csv"); std::string l; kol::Parser P; while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); P.line(l); } const kol::Grid G = P.finish(); chk(G.ok(), "his gold grid");
    const double atr = 2.1, win = 41; const std::vector<double> lv = { 3560.4, 3549.6 }; double ps = std::nan(""), cr = std::nan("");
    auto at = [&](double px, double c1) { const kol::Walls w = kol::walls(G, lv, px, ps, cr, win, c1, atr); ps = w.ps.c.on ? w.ps.c.k : std::nan(""); cr = w.cr.c.on ? w.cr.c.k : std::nan(""); return w; };
    at(3559.2, 3556.6); chk(ps == 3550, "6:51, price 3559.2 under 3560: the PS is 3550");
    at(3561.5, 3559.2); chk(ps == 3550, "6:54, price over it, no candle closed over it yet: not the PS yet");
    at(3560.9, 3561.5); chk(ps == 3560, "6:54 closed at 3561.5: 3560 is the PS");
    at(3559.8, 3561.5); chk(ps == 3560, "6:57, the candle dips to 3559.8, none closed under it: still the PS (a sweep)");
    at(3560.8, 3561.5); at(3558.6, 3560.8); chk(ps == 3560, "7:00, the candle dips to 3558.6: still the PS");
    const kol::Walls w = at(3559.7, 3559.7); chk(ps == 3550 && w.cr.c.k > 3560, "the 7:00 candle closed at 3559.7, under it: the PS is 3550 at once");
    at(3555.8, 3559.7); chk(ps == 3550, "7:02, price 3555.8 (his first picture): the PS is 3550, not 3560");
    at(3560.0, 3562.0); at(3559.6, 3562.0); chk(ps == 3560, "7:44, price 3559.6, the 7:42 candle closed at 3562.0 (his second picture): the PS");
    at(3559.8, 3559.8); chk(ps == 3550, "7:45 closed at 3559.8: no longer");
    at(3571.0, 3559.8); chk(ps == 3560, "price more than 2 ATR over it inside one candle: the PS without waiting for the close");
    {   // no flicker while price ticks round the strike: between two closes the answer never changes, whichever side the ticks are; and it is always the close's side
        int flips = 0, wrong = 0; for (double c1 : { 3559.0, 3559.9, 3560.0, 3560.6, 3561.2 }) { ps = cr = std::nan(""); at(3560.0, c1); const double p0 = ps; for (int i = 0; i < 200; ++i) { at(3560.0 + 1.2 * std::sin(i * 1.7), c1); flips += ps != p0; } wrong += (p0 == 3560) != (c1 >= 3560); }
        chk(flips == 0 && wrong == 0, "price ticking round 3560: the last close decides, no flicker (" + std::to_string(flips) + ")"); }
    chk(kol::sideWin(5, 2) == 4 && kol::sideWin(5, 0) == 1.25 && kol::sideWin(5, std::nan("")) == 1.25 && kol::sideWin(20, 2) == 5, "the reach of the last close: 2 ATR, at least a quarter of a strike step");
    std::printf("t_hold161: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
