// t_hl2573.cpp -- lsHodLod 2.57.3 / HodLodStops 1.2.1 (Rassul 2026-11-29 15:14 CT screenshot: "make the stops part of the box a little wider
// beause it is taking up addtional line below", 15:17 "go"): the run lines hold 3 names, so his case - highs run AsiaHI PDH PFH, lows run
// PhrL LonLO PDL - is 2 run rows (was 4) and the Stops column is no taller than the box's own 7 rows.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2573.cpp -o t && ./t
#include "../HodLodStops.h"
#include <cstdio>
#include <string>
static int fails = 0;
static void C(bool ok, const std::string& what) { if (!ok) { ++fails; std::printf("FAIL %s\n", what.c_str()); } }
static stp::Lvl L(const char* n, bool hi, bool run, double px) { stp::Lvl x; x.name = n; x.hi = hi; x.run = run; x.px = px; return x; }
int main() {
    const auto M = [](const std::string& s, bool bold) { return (int)s.size() * (bold ? 8 : 7); };
    stp::Out O; O.ok = true;
    O.restUp = { L("PhrH", true, false, 110), L("ONH", true, false, 111) }; O.restDn = { L("ONL", false, false, 90), L("AsiaLO", false, false, 89) };
    O.runHi = { L("AsiaHI", true, true, 105), L("PDH", true, true, 106), L("PFH", true, true, 107) };
    O.runLo = { L("PhrL", false, true, 95), L("LonLO", false, true, 94), L("PDL", false, true, 93) };
    C(stp::pairs(O.runHi).size() == 1 && stp::pairs(O.runHi)[0] == "AsiaHI PDH PFH", "3 highs = one line");
    C(stp::pairs(O.runLo).size() == 1 && stp::pairs(O.runLo)[0] == "PhrL LonLO PDL", "3 lows = one line");
    const stp::Draw D = stp::layout(O, M, 0, 100000, 0, 0, 1000000, true);
    C(D.ok, "drawn");
    int hy = -1, ly = -1, nText = 0, maxR = 0; bool hi = false, lo = false;
    for (const stp::Item& it : D.items) { if (it.k != 1) continue; ++nText; maxR = (std::max)(maxR, it.r);
        if (it.s == "AsiaHI PDH PFH") { hi = true; hy = it.t; } if (it.s == "PhrL LonLO PDL") { lo = true; ly = it.t; } }
    C(hi && lo && ly == hy + stp::ROW, "Highs and Lows: one line each, one under the other");
    C(nText == 6, "6 texts: 2 titles, 2 resting lines, 2 run lines (1.3.0: arrows, no labels; no wrapped extra)");
    C(D.b - D.t == 3 + stp::ROW + 3 + 2 * stp::ROW + 4 + stp::ROW + 2 + 2 * stp::ROW + 3, "height = 2 run rows");
    C(D.b - D.t <= 7 * stp::ROW, "no taller than the box's 7 rows");
    C(maxR <= D.r - stp::PX, "every text ends inside the column (its padding kept)");
    // 4 - 6 names: a 2nd line, never cut; 0: 'none yet'
    stp::Out O4 = O; O4.runHi.push_back(L("PWH", true, true, 108));
    C(stp::pairs(O4.runHi).size() == 2 && stp::pairs(O4.runHi)[1] == "PWH", "a 4th name starts a 2nd line (every run level shown)");
    stp::Out O0 = O; O0.runHi.clear(); O0.runLo.clear(); const stp::Draw D0 = stp::layout(O0, M, 0, 100000, 0, 0, 1000000, true);
    bool none = false; for (const stp::Item& it : D0.items) if (it.k == 1 && it.s == "none yet") none = true;
    C(D0.ok && none && stp::pairs(O0.runHi).empty(), "nothing run: 'none yet'");
    // the old pairing made this case 4 run rows
    C((O.runHi.size() + 1) / 2 + (O.runLo.size() + 1) / 2 == 4, "(the old 2-a-line rule = 4 rows)");
    std::printf(fails ? "t_hl2573: %d FAILED\n" : "t_hl2573: all passed\n", fails);
    return fails ? 1 : 0;
}
