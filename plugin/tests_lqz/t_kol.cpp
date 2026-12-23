// t_kol.cpp - KeyOptLogic 1.1.0 (Limit Profile 2.98.0: the typical strike near price; 1.0.0 = 2.97.0): PS / CR on the Key Levels badges.
// The fixtures are the real 12-21 MenthorQ dealer files (ES grid 2:12 PM, GC 2:08 PM) behind the approved mockup
// (key-levels-psl-crl-mockup.html): ES AsiaHI PS 9.6x (7400), LonLO PS 1.9x, PHL PS 1.5x, PFH... PS 2.0x (7380), ONH/LonHI CR 1.6x;
// GC ONL/PHL/LonLO CR 4.8x (3650).
#include "KeyOptLogic.h"
#include "OptVolLogic.h"
#include "ColumnBoard.h"   // the Key Levels stacking the plugin uses (planKeys): two-line badges never overlap
#include <cstdio>
#include <initializer_list>
#include <fstream>
#include <sstream>
#include <algorithm>
#ifndef FXDIR
#define FXDIR "."   // run from tests_lqz: g++ -std=c++17 -I.. t_kol.cpp -o t_kol && ./t_kol
#endif
static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) ++pass; else { ++fail; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, m); } } while (0)
static kol::Grid load(const char* p) { std::ifstream f(p); std::string ln; kol::Parser P; while (std::getline(f, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); P.line(ln); } return P.finish(); }
static bool approx(double a, double b, double e = 0.051) { return std::fabs(a - b) <= e; }
int main() {
    const std::string fx = std::string(FXDIR);
    {   const kol::Grid G = load((fx + "/kol_es_1412.csv").c_str());
        CHECK(G.ok(), "ES grid parsed"); CHECK(G.key % 86400 == 51120, "ES newest grid 14:12 (sod 51120)");
        const std::vector<double> L = { 7383.75, 7391.0, 7402.5, 7404.5, 7412.75, 7417.25, 7418.0 };   // PFH/PDH/VAH/PWH LonLO AsiaHI PHL Open PHH ONH/LonHI
        const std::vector<kol::Chip> C = kol::assign(G, L, 7410.25);
        CHECK(C.size() == L.size(), "one chip per level");
        CHECK(C[0].on && C[0].ps && C[0].k == 7380 && approx(C[0].ratio, 1.3) && !C[0].show(), "(1.1.0) PFH... 7380 (around the level, not the nearest 7385) only 1.3x the strikes near price: no line");
        CHECK(C[1].on && C[1].ps && C[1].k == 7390 && approx(C[1].ratio, 1.3) && !C[1].show(), "(1.1.0) LonLO 7390 1.3x: no line");
        CHECK(C[2].on && C[2].ps && C[2].k == 7400 && approx(C[2].ratio, 6.4) && C[2].show() && approx(C[2].typical, 4926, 1.0), "(1.1.0) AsiaHI PS 6.4x at 7400 (typical put near price 4,926: 7375-7450)");
        CHECK(C[2].interest == 31492 && C[2].oi == 23069 && C[2].vol == 8423, "7400 puts = OI 23,069 + today 8,423");
        CHECK(C[3].on && C[3].k == 7405 && kol::ratioText(C[3]) == "1.0x" && !C[3].show(), "PHL 7405 (7400 belongs to AsiaHI, the nearer level) 1.0x: no line");
        CHECK(C[4].on && !C[4].ps && C[4].k == 7415 && approx(C[4].ratio, 0.9) && !C[4].show(), "Open CR 0.9x at 7415: no line (7410 is at / under price, not resistance)");
        CHECK(!C[5].on, "PHH: 7415 went to Open (tie, the first level), 7420 to ONH/LonHI (nearer) - nothing left");
        CHECK(C[6].on && !C[6].ps && C[6].k == 7420 && approx(C[6].ratio, 1.1) && !C[6].show() && approx(C[6].typical, 6662, 1.0), "(1.1.0) ONH/LonHI 7420 1.1x the calls near price (6,662): no line");
        CHECK(kol::label(C[2]) == "PS" && kol::label(C[6]) == "CR" && kol::ratioText(C[2]) == "6.4x", "texts: PS / CR and the ratio");
        CHECK(kol::amountText(C[2].interest) == "31k" && kol::amountText(C[1].interest) == "6.2k" && kol::amountText(C[6].interest) == "7.3k", "amounts 31k / 6.2k / 7.3k");
        CHECK(!kol::vOverOi(C[2]) && kol::vOverOi(C[1]) && kol::vOverOi(C[3]) && kol::vOverOi(C[6]) && kol::vOverOi(C[0]), "V>OI: 7400 no (8.4k vs 23k OI), LonLO / PHL / ONH / PFH yes");
        std::vector<double> L2 = L; L2[1] = std::nan(""); const std::vector<kol::Chip> C2 = kol::assign(G, L2, 7410.25);
        CHECK(!C2[1].on && C2[2].k == 7400, "a NaN level (not a key level) is skipped");
    }
    {   const kol::Grid G = load((fx + "/kol_gc_1408.csv").c_str());
        CHECK(G.ok(), "GC grid parsed");
        const std::vector<double> L = { 3632.7, 3644.2, 3651.1, 3658.3, 3661.6 };   // PWL PFL/PDL/VAL ONL/PHL/LonLO Open AsiaLO
        const std::vector<kol::Chip> C = kol::assign(G, L, 3636.1);
        CHECK(C[0].on && C[0].ps && C[0].k == 3630 && approx(C[0].ratio, 1.0) && !C[0].show(), "PWL PS 1.0x: no line");
        CHECK(C[1].on && !C[1].ps && C[1].k == 3640 && !C[1].show(), "PFL/PDL/VAL CR 0.7x: no line");
        CHECK(C[2].on && !C[2].ps && C[2].k == 3650 && approx(C[2].ratio, 5.2) && C[2].show() && C[2].interest == 1135, "(1.1.0) ONL/PHL/LonLO CR 5.2x (1,135 calls at 3650 vs 218 near price)");
        CHECK(C[3].on && C[3].k == 3655 && !C[3].show(), "Open CR 0.4x (3660 went to AsiaLO, nearer)");
        CHECK(kol::amountText(C[2].interest) == "1.1k" && !kol::vOverOi(C[2]), "GC 3650: 1.1k, no V>OI (337 vs 798 OI)");
        CHECK(C[4].on && C[4].k == 3665 && approx(C[4].ratio, 1.5) && C[4].show(), "(1.1.0) AsiaLO CR 1.5x: shown (the calls near price are thin)");
        const std::vector<kol::Chip> D = kol::assign(G, L, 3655.0);   // price moved up: PWL / PFL / ONL are now support
        CHECK(D[2].on && D[2].ps && D[2].k == 3650, "price above the level -> PS from the puts (3650 puts)");
    }
    // (1.2.0, Rassul 2026-12-22 09:29 CT "there should be 1 put support and 1 cr") one PS and one CR
    {   const double N = std::nan("");
        const kol::Grid G = load((fx + "/kol_es_1222.csv").c_str()); CHECK(G.ok(), "ES 12-22 9:28 AM grid parsed");
        const std::vector<double> L = { 7354.5, 7366.25, 7371.5, 7374.5, 7383.0, 7394.75, 7404.75, 7425.75 };   // PFL ONL PHL PhrL PDL AsiaLO LonHI AsiaHI
        const kol::Walls w = kol::walls(G, L, 7384.75);
        CHECK(w.ps.c.on && w.ps.c.ps && w.ps.c.k == 7350 && kol::ratioText(w.ps.c) == "3.8x" && w.ps.level == 0 && w.ps.c.interest == 17264, "one PS: 7350 (17,264 puts, 3.8x the average strike), named by PFL - not 7375");
        CHECK(w.cr.c.on && !w.cr.c.ps && w.cr.c.k == 7400 && kol::ratioText(w.cr.c) == "5.2x" && w.cr.level == 6, "one CR: 7400 (5.2x), named by LonHI (AsiaLO is 5.25 away, over a step)");
        CHECK(!kol::vOverOi(w.ps.c) && !kol::vOverOi(w.cr.c), "both mostly older positions");
        const kol::Walls n0 = kol::walls(G, {}, 7384.75); CHECK(n0.ps.c.k == 7350 && n0.cr.c.k == 7400 && n0.ps.level == -1 && n0.cr.level == -1, "no key levels: the walls stay, unnamed");
        const std::vector<double> bad = { N, 7354.5 }; CHECK(kol::walls(G, bad, 7384.75).ps.level == 1, "a NaN level is skipped");
        CHECK(!kol::walls(G, L, N).ps.c.on && !kol::walls(G, L, -1).cr.c.on && !kol::walls(kol::Grid(), L, 7384.75).ps.c.on, "no price / no grid: none");
        const kol::Walls u = kol::walls(G, L, 7401.0); CHECK(u.ps.c.k == 7400 && u.ps.c.ps && u.cr.c.k > 7401.0 && u.cr.c.on, "price above 7400: 7400 is the PS now, another strike the CR");
        const kol::Walls d1 = kol::walls(G, L, 7400.5, 7350, 7400); CHECK(d1.cr.c.k == 7400 && !d1.cr.c.ps && d1.ps.c.k < 7400, "price 0.5 over the CR (inside 0.2 step): it stays the CR, never both");
        const kol::Walls d2 = kol::walls(G, L, 7399.5, 7400, 7425); CHECK(d2.ps.c.k == 7400 && d2.cr.c.on && d2.cr.c.k != 7400, "price 0.5 under the PS: it stays the PS, never both");
        CHECK(kol::walls(G, L, 7400.0).ps.c.k != 7400 && kol::walls(G, L, 7400.0).cr.c.k != 7400, "price exactly on a new strike: neither");
        CHECK(kol::walls(G, L, 7392.0, 7350, N).ps.c.k == 7350 && kol::walls(G, L, 7392.0).ps.c.k == 7375, "the last pick may sit one step past the 8-step window (no flicker at its edge); a new one may not"); }
    {   // synthetic: switching needs 10% more; one level never names both; ties; always one of each
        kol::Grid g; for (int i = 0; i < 21; ++i) { g.k.push_back(100 + 5 * i); g.vol.push_back(0); g.put.push_back(0); g.oiP.push_back(100); g.oiC.push_back(100); }
        g.key = 1; const double N = std::nan("");
        CHECK(kol::walls(g, {}, 152).ps.c.k == 150 && kol::walls(g, {}, 152).cr.c.k == 155 && kol::ratioText(kol::walls(g, {}, 152).ps.c) == "1.0x", "all equal: the strikes next to price, 1.0x - always one of each");
        g.oiP[8] = 1000; g.oiP[6] = 1050; CHECK(kol::walls(g, {}, 152, 140, N).ps.c.k == 140 && kol::walls(g, {}, 152).ps.c.k == 130, "5% more: the last pick stays; without memory the biggest");
        g.oiP[6] = 1101; CHECK(kol::walls(g, {}, 152, 140, N).ps.c.k == 130, "over 10% more: it switches");
        g.oiP[10] = 5000; g.oiC[11] = 5000; const kol::Walls b = kol::walls(g, { 154.0 }, 152); CHECK(b.ps.c.k == 150 && b.cr.c.k == 155 && b.cr.level == 0 && b.ps.level == -1, "one level between both walls names only the nearer one");
        const kol::Walls b2 = kol::walls(g, { 154.0, 146.0 }, 152); CHECK(b2.cr.level == 0 && b2.ps.level == 1, "the other wall takes the next level");
        g.oiP.assign(21, 0);
        {   // (1.3.0) the reach: half a normal day's range (win), at least 2 usual steps; the typical strike stays the 8 steps round price
            kol::Grid q; for (int j = 0; j < 41; ++j) { q.k.push_back(100 + j); q.vol.push_back(0); q.put.push_back(0); q.oiP.push_back(10); q.oiC.push_back(10); } q.key = 1; q.oiP[5] = 900; q.oiP[17] = 40; q.oiC[23] = 30; q.oiC[38] = 700;
            const kol::Walls a = kol::walls(q, {}, 120.5), b = kol::walls(q, {}, 120.5, N, N, 5.0), c = kol::walls(q, {}, 120.5, N, N, 18.0), d = kol::walls(q, {}, 120.5, N, N, 0.3);
            CHECK(a.ps.c.k == 117 && a.cr.c.k == 123, "no reach given: the 8 steps"); CHECK(b.ps.c.k == 117 && b.cr.c.k == 123 && std::fabs(b.ps.c.ratio - a.ps.c.ratio) < 1e-9 && std::fabs(a.ps.c.ratio - 40.0 / (190.0 / 16)) < 1e-9, "5 points: the same strikes and the same ratio");
            CHECK(c.ps.c.k == 105 && c.cr.c.k == 138 && std::fabs(c.ps.c.ratio - 27.744361) < 1e-5, "18 points reach the far walls; the average strike is over the whole day (24 points each way)"); CHECK(d.ps.c.k >= 118.5 && d.cr.c.k <= 122.5 && d.ps.c.on && d.cr.c.on, "never under 2 steps");
            CHECK(kol::walls(q, {}, 120.5, 115, N, 5.0).ps.c.k == 117 && kol::walls(q, {}, 120.5, N, N, N).ps.c.k == 117, "a small last pick gives way; no number = the 8 steps"); q.oiP[15] = 39; CHECK(kol::walls(q, {}, 120.5, 115, N, 5.0).ps.c.k == 115, "the last pick may sit one step past the reach"); }
            const kol::Walls z = kol::walls(g, {}, 152); CHECK(!z.ps.c.on && z.cr.c.on, "no puts at all: no PS, the CR stays");
        g.oiP.assign(21, 0); g.oiP[8] = -5; CHECK(!kol::walls(g, {}, 152).ps.c.on, "a negative interest is not a wall");
        CHECK(kol::strikeText(7350) == "7350" && kol::strikeText(5.45) == "5.45" && kol::strikeText(1.075) == "1.075" && kol::strikeText(84.5) == "84.5" && kol::strikeText(100) == "100" && kol::strikeText(N).empty(), "strike texts"); }
    // (1.4.0, Rassul 2026-12-23 08:38 CT "why is ps that , when there is more below , near onl"): this morning's NQ: 478 puts at 27692 (77 under price), 517 at 27591 (178 under
    // price, at the overnight low 27578). Half a day (173) never saw it, and 8% more was not enough to switch
    {   const double N = std::nan(""); kol::Grid g; g.key = 1; for (int k = 27391; k <= 28150; k += 10) { g.k.push_back(k); g.put.push_back(0); g.vol.push_back(0); g.oiP.push_back(k == 27691 ? 478 : k == 27591 ? 517 : k % 50 == 41 ? 20 : 0); g.oiC.push_back(k == 27891 ? 400 : k % 50 == 41 ? 10 : 0); }
        const double win = kol::REACH_DAY * 345.65; const std::vector<double> L = { 27578.0, 27850.0 };
        const kol::Walls w = kol::walls(g, L, 27769, 27691, N, win); CHECK(w.ps.c.k == 27591 && w.ps.level == 0, "NQ: the bigger put strike at the overnight low is the PS, named by it");
        CHECK(kol::walls(g, L, 27769, 27591, N, win).ps.c.k == 27591 && kol::walls(g, L, 27769, N, N, win).ps.c.k == 27591, "... and stays it");
        CHECK(kol::walls(g, L, 27769, 27691, N, 0.5 * 345.65).ps.c.k == 27691, "... half a day did not reach it (2.99.2)");
        CHECK(kol::walls(g, { 27850.0 }, 27769, 27691, N, win).ps.c.k == 27691, "... no key level there: 8% more does not switch");
        CHECK(kol::walls(g, { 27700.0 }, 27769, 27591, N, win).ps.c.k == 27691 && kol::walls(g, { 27700.0, 27578.0 }, 27769, N, N, win).ps.c.k == 27591, "a level at the other strike: that one; at both: the bigger one");
        CHECK(w.ps.c.ratio > 5 && w.ps.c.ratio < 12 && std::fabs(w.ps.c.typical - (478 + 517 + 20.0 * 13) / 15) < 8, "the ratio is against the average strike with interest, not against an empty one");
        CHECK(kol::average({ 0, 0, 10, 30, N, -5 }) == 20 && kol::average({}) == 0, "average: empty, negative and missing strikes left out"); }
    {   // parser rules
        kol::Parser P; P.line("OVK|100,105,110"); P.line("OVH|36000|2026-12-21|10,20,30"); P.line("OVP|36000|2026-12-21|4,5,6");
        P.line("OVH|36300|2026-12-21|11,21,31"); P.line("OVP|36000|2026-12-21|9,9,9");
        P.line("OVOP|36300|2026-12-21|1,2,3"); P.line("OVOC|36300|2026-12-21|7,8,9");
        CHECK(!P.finish().ok(), "the newest OVH row has no OVP of its own: no grid (an older row's puts are never used)");
        P.line("OVP|36300|2026-12-21|5,6,7"); const kol::Grid g = P.finish();
        CHECK(g.ok() && g.vol[2] == 31 && g.put[2] == 7 && g.oiC[0] == 7, "the newest OVH + its OVP + OI rows");
        kol::Parser Q; Q.line("OVK|100,105,110"); Q.line("OVH|36000|2026-12-21|10,20"); CHECK(!Q.finish().ok(), "an OVH row of the wrong length: no grid");
        kol::Parser R; R.line("OVK|100,100,110"); CHECK(!R.finish().ok(), "strikes not increasing: no grid");
        kol::Parser S; S.line("OVK|100,105,110"); S.line("OVH|36000|2026-12-21|10,20,30"); S.line("OVP|36000|2026-12-21|4,5,6"); S.line("OVOP|36000|2026-12-21|1,2,3");
        CHECK(!S.finish().ok(), "no OVOC (an older dealer file): no grid");
        kol::Parser T; T.line("OVK|100,105,110"); T.line("OVH|36000|2026-12-21|10,x,30"); CHECK(!T.finish().ok(), "a garbled number: no grid");
        kol::Parser U; U.line("OVK|100,105,110"); U.line("OVH|99999|2026-12-21|10,20,30"); CHECK(!U.finish().ok(), "a bad time: no grid");
        CHECK(kol::assign(kol::Grid(), { 1.0 }, 1.0).size() == 1 && !kol::assign(kol::Grid(), { 1.0 }, 1.0)[0].on, "no grid -> no chips");
        // all interest zero on a side -> no chip (typical 0)
        kol::Parser Z; Z.line("OVK|100,105,110"); Z.line("OVH|36000|2026-12-21|0,0,0"); Z.line("OVP|36000|2026-12-21|0,0,0"); Z.line("OVOP|36000|2026-12-21|0,0,0"); Z.line("OVOC|36000|2026-12-21|0,0,0");
        CHECK(!kol::assign(Z.finish(), { 101.0 }, 103.0)[0].on, "no interest anywhere -> no chip");
    }
    CHECK(kol::amountText(0) == "0" && kol::amountText(999.4) == "999" && kol::amountText(999.6) == "1.0k" && kol::amountText(9949) == "9.9k"
          && kol::amountText(9950) == "10k" && kol::amountText(999499) == "999k" && kol::amountText(999500) == "1.0M" && kol::amountText(-5) == "0"
          && kol::amountText(std::nan("")) == "0", "amount rounding edges");
    {   kol::Chip off; CHECK(!kol::vOverOi(off), "an empty chip has no V>OI"); }
    CHECK(kol::amountText(1050) == "1.1k" && kol::amountText(1250) == "1.3k" && kol::amountText(10500) == "11k" && kol::amountText(1250000) == "1.3M", "(review) amounts round half up");
    {   // (review 1.3) no flicker: hysteresis on show and on side
        kol::Chip c; c.on = true; c.ratio = 1.4;
        CHECK(!c.keep(false) && c.keep(true), "1.4x: not shown new, kept once shown");
        c.ratio = 1.24; CHECK(!c.keep(true), "under 1.3x: hidden");
        const kol::Grid G = load((fx + "/kol_gc_1408.csv").c_str());
        const std::vector<double> L = { 3651.1 };
        CHECK(kol::assign(G, L, 3651.5)[0].ps, "price 0.4 over the level, no memory: level <= price is PS");
        const std::vector<int> wasCr = { -1 }, wasPs = { 1 };
        CHECK(!kol::assign(G, L, 3651.5, &wasCr)[0].ps, "was CR, price 0.4 over the level (inside 0.2 step = 1.0): stays CR");
        CHECK(kol::assign(G, L, 3652.5, &wasCr)[0].ps, "price 1.4 over: PS now");
        CHECK(kol::assign(G, L, 3650.6, &wasPs)[0].ps, "was PS, price 0.5 under: stays PS");
    }
    {   // fresh (the Options columns' rule); day keys: 2026-12-21 is a Monday
        const long long mon = kol::daysFromCivil(2026, 12, 21) * 86400LL, fri = kol::daysFromCivil(2026, 12, 18) * 86400LL;
        CHECK(kol::fresh(mon + 51120, mon + 51600, false), "8 min old in market hours: fresh");
        CHECK(!kol::fresh(mon + 51120, mon + 51600, true), "signed out: never");
        CHECK(!kol::fresh(mon + 48000, mon + 51600, false), "60 min old in market hours: stale");
        CHECK(kol::fresh(mon + 51120, mon + 57600, false), "16:00, the 14:12 grid is the close: shown");
        CHECK(kol::fresh(fri + 54600, mon + 28800, false), "Monday 08:00 before the open, Friday's 15:10 grid: shown");
        CHECK(!kol::fresh(fri + 36000, mon + 28800, false), "Monday 08:00 with Friday's 10:00 grid (not the close): stale");
        CHECK(!kol::fresh(mon + 60000, mon + 51600, false), "a grid from the future: not used");
        CHECK(!kol::fresh(0, mon + 51600, false), "no grid");
        const long long thu = kol::daysFromCivil(2026, 12, 24) * 86400LL, m2 = thu + 4 * 86400LL;   // (1.4.1) a noon close, then a holiday
        CHECK(kol::fresh(thu + 43080, thu + 45100, false) && kol::fresh(thu + 43080, thu + 86400 + 36000, false) && kol::fresh(thu + 43080, m2 + 28800, false), "12-24's 11:58 grid: that afternoon, Christmas Day, Monday 8:00");
        CHECK(!kol::fresh(thu + 43080, m2 + 32401, false) && !kol::fresh(thu + 32400, thu + 60000, false) && !kol::fresh(thu + 43080, thu + 60000, true), "Monday in the session / a 9:00 grid / signed out: not used");
    }
    {   // (review 1.1) line 2 never costs a level: chooseTwo with the plugin's real planner (cb::planKeys, the real push cap)
        const int bh = 16, top = 20, bot = 700, cap = cb::KEY_MAX_PUSH * (bh + 1);
        auto plan = [&](const std::vector<int>& w, const std::vector<int>& h, std::vector<char>& on) -> int {
            std::vector<cb::Item> kit; for (size_t i = 0; i < w.size(); ++i) { cb::Item it; it.want = w[i]; it.h = h[i]; kit.push_back(it); }
            const cb::KeyPlan kp = cb::planKeys(kit, top, bot, bh + 2, false, false, 0, 200, cap);
            on.assign(w.size(), 0); for (size_t i = 0; i < w.size(); ++i) on[i] = kp.st[i] == cb::K_SHOWN && kit[i].shown;
            return (kp.up ? 2 : 0) + (kp.dn ? 1 : 0); };
        const std::vector<int> ys = { 100, 110, 118, 140, 141, 300, 690 };
        const std::vector<char> cand = { 1, 0, 1, 1, 0, 1, 1 };
        const std::vector<double> prio = { 2.0, 0, 9.6, 1.6, 0, 1.9, 3.0 };
        const std::vector<char> two = kol::chooseTwo(ys, cand, prio, bh, plan);
        std::vector<int> w, h; std::vector<char> on0, on; kol::layout(ys, std::vector<char>(ys.size(), 0), bh, w, h); plan(w, h, on0);
        kol::layout(ys, two, bh, w, h); plan(w, h, on);
        CHECK(on == on0 && std::count(on.begin(), on.end(), 1) == 7, "the same seven levels shown with the chosen line-2s (2.96.0's set)");
        CHECK(two[5] && two[6], "300 gets line 2 (room); 690 too - its block moves up inside the band, within the push cap");
        CHECK(!two[0] && !two[2] && !two[3], "the 100-141 cluster: any line 2 would push 141 past the cap (dropped) - none, every level kept");
        // no overlap in the final layout, line 1 on its level when unpushed
        std::vector<cb::Item> kit; for (size_t i = 0; i < w.size(); ++i) { cb::Item it; it.want = w[i]; it.h = h[i]; kit.push_back(it); }
        cb::planKeys(kit, top, bot, bh + 2, false, false, 0, 200, cap);
        int prevB = -100000; bool clear = true;
        for (size_t i = 0; i < kit.size(); ++i) { const int yb = kit[i].y - (two[i] ? (bh + 1) / 2 : 0), t0 = yb - bh / 2, b0 = t0 + bh + (two[i] ? bh + 1 : 0);
            if (t0 <= prevB) clear = false;
            prevB = b0; }
        CHECK(clear, "final layout: no badge (with its line 2) overlaps the next, price order kept");
        CHECK(kit[5].y - (bh + 1) / 2 == 300, "an unpushed two-line badge: line 1 on its level");
        const std::vector<char> none = kol::chooseTwo(ys, std::vector<char>(7, 0), prio, bh, plan);
        CHECK(std::count(none.begin(), none.end(), 1) == 0, "no candidates, no line 2");
    }
    // (2026-12-22, Rassul 14:43 "we will use spx conversion") the ES file with the SPX chain at ES prices (OVSRC): the same reading, the source named
    {   kol::Parser P; P.line("OVSRC|SPX|1.009273|36000|2026-12-22|67.80"); P.line("OVK|100,105,110"); P.line("OVH|36000|2026-12-21|10,20,30"); P.line("OVP|36000|2026-12-21|4,5,6");
        P.line("OVOP|36000|2026-12-21|1,2,3"); P.line("OVOC|36000|2026-12-21|4,5,6"); const kol::Grid g = P.finish(); CHECK(g.ok() && g.src == "SPX" && g.k.size() == 3, "OVSRC names the chain");
        for (const char* bad : { "OVSRC|", "OVSRC|spx|1", "OVSRC|S", "OVSRC|SEVENLT|1" }) { kol::Parser Q; Q.line(bad); Q.line("OVK|100,105"); CHECK(Q.src.empty() && !Q.bad, "a garbled OVSRC row is ignored"); }
        { kol::Parser Q; Q.line("OVSRC|GC+GLD|10.970788|36000|2026-12-22|0"); Q.line("OVK|100,105"); CHECK(Q.src == "GC+GLD" && !Q.bad, "(17:00) gold: both chains added"); }
        const kol::Grid s = load((std::string(FXDIR) + "/spx_es_1222.csv").c_str()); CHECK(s.ok() && s.src == "SPX" && s.k.size() == 39, "the real SPX file of 2:52 PM");
        const kol::Walls w = kol::walls(s, { 7366.25, 7378.0 }, 7377.75); char t[96]; std::snprintf(t, sizeof t, "PS %.0f %.1fx CR %.0f %.1fx", w.ps.c.k, w.ps.c.ratio, w.cr.c.k, w.cr.c.ratio);
        CHECK(std::string(t) == "PS 7368 3.9x CR 7378 2.0x" && w.ps.level == 0, t); }
    {   // (2026-12-22) NQ / NDX strikes (every 10 + the 25s and 75s): near price = 8 x 10 points, not 8 x 5
        kol::Grid g; g.key = 1; for (int k = 27000; k <= 27400; ++k) if (k % 10 == 0 || k % 25 == 0) { g.k.push_back(k); g.put.push_back(k == 27130 ? 900 : 100); g.vol.push_back(k == 27270 ? 1000 : 200); g.oiP.push_back(0); g.oiC.push_back(0); }
        CHECK(kol::usualStep(g.k) == 10 && kol::usualStep(std::vector<double>()) == 0 && kol::usualStep({ 100, 105, 110, 116 }) == 5, "usual strike distance");
        const kol::Walls w = kol::walls(g, {}, 27202.0); CHECK(w.ps.c.k == 27130 && std::fabs(w.ps.c.ratio - 900.0 / 140) < 1e-9 && w.cr.c.k == 27270, "NQ: PS 72 points under price, CR 68 over it"); }
    {   // (2026-12-22, review) the zero row at the session's start (17:00 the evening before) is a baseline, never a pace
        auto rd = [](std::initializer_list<const char*> L) { ovl::Hist H; for (const char* l : L) if (!ovl::parseLine(H, l)) H.clear(); return H; };
        const ovl::Hist A = rd({ "OVK|7363.00,7368.00", "OVH|61200|2026-12-21|0,0", "OVP|61200|2026-12-21|0,0", "OVH|30660|2026-12-22|900,1500", "OVP|30660|2026-12-22|400,1000",
            "OVH|30960|2026-12-22|1200,3500", "OVP|30960|2026-12-22|600,2310" });
        const long long tE = ovl::ctKey(2026, 12, 22, 7 * 3600); const ovl::SideRead r = ovl::sideRead(A, 1, tE, true);
        CHECK(r.ok && r.split && r.side == 2310 && r.word == 0 && r.why.find("10+ min") != std::string::npos, "8:36: all of today's puts, no pace yet");
        const ovl::Hist B = rd({ "OVK|7363.00,7368.00", "OVH|61200|2026-12-21|0,0", "OVP|61200|2026-12-21|0,0", "OVH|30660|2026-12-22|900,1500", "OVP|30660|2026-12-22|400,1000",
            "OVH|30960|2026-12-22|1200,3500", "OVP|30960|2026-12-22|600,2310", "OVH|31260|2026-12-22|1300,5500", "OVP|31260|2026-12-22|700,3620" });
        CHECK(ovl::sideRead(B, 1, tE, true).pace == 1.0, "8:41: the pace of the last two 5 minutes"); }
    std::printf("%d pass, %d fail\n", pass, fail);
    return fail ? 1 : 0;
}
