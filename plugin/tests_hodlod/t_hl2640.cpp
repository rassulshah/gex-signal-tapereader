// t_hl2640.cpp -- lsHodLod 2.64.0 (Rassul 2026-12-13 12:51-14:06 CT, sr-row-hodlod-mockup.html, "update and build"):
//   * the HOD / LOD box and the last 7 days back ON by default; the box centred at the bottom with the Stops column FIRST (at its left)
//   * left block: "Exp. \xB7 <expected gap>" (1st, 2nd) over "Act. \xB7 <gap so far>" (1st, 2nd); "Hod / Lod Times"; no Avg Time Gap
//   * Stops run with arrows (no Highs / Lows words); levels in our order; prior-day / weekly levels the session opened beyond are not "run";
//     the standing R1 / R2 / S1 / S2 take part in Stops resting (one name per price)
//   * the Level line without its NEXT part, aligned with the box's left edge
//   * the 7-day panel: one level a cell, only the levels the HOD / LOD stats track
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2640.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodSweeps.h"
#include "../HodLodStops.h"
#include "../NowLevels.h"
#include "../HodLodLast5.h"
#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static bool has(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
static int M(const std::string& s, bool b) { return (int)s.size() * 6 + (b ? (int)s.size() : 0); }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
static std::string segText(const std::vector<nowl::Seg>& v) { std::string s; for (const nowl::Seg& g : v) { if (g.sep) { s += " | "; continue; } s += g.s; if (!g.s2.empty()) s += (g.s.empty() ? "" : " ") + g.s2; s += " "; } return s; }
// a bar END at h:m CT on 2026-12-11 (local seconds since 1970)
static bool verGE(const std::string& a, const std::string& b) { int x[3] = {0,0,0}, y[3] = {0,0,0}; std::sscanf(a.c_str(), "%d.%d.%d", &x[0], &x[1], &x[2]); std::sscanf(b.c_str(), "%d.%d.%d", &y[0], &y[1], &y[2]); for (int i = 0; i < 3; i++) { if (x[i] != y[i]) return x[i] > y[i]; } return true; }   // (2.64.0) numeric: "1.10.0" >= "1.7.0"   // (2.65.0) BUILD-LESSONS #173: numeric version compare
static long long T(int dayOff, int h, int m) { return 1796947200LL + (long long)dayOff * 86400 + h * 3600 + m * 60; }

int main() {
    // [1] versions
    C(verGE(hl::HL_VERSION, "2.64.2") && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "lsHodLod 2.64.2+ = the settings version");   // (2.65.0) t_hl2650 pins the version
    C(verGE(nowl::VERSION, "1.10.0") && verGE(stp::VERSION, "1.3.2") && std::string(l5::VERSION) == "1.4.1", "NowLevels 1.10.0, HodLodStops 1.3.2+, HodLodLast5 1.4.1");

    // [2] settings: the box and the last 7 days ON by default (every market); a saved file without the keys reads them ON
    {   using namespace hlset; const ss::Spec& S = spec();
        for (int m = 0; m < ss::M_N; ++m) { const ss::Values D = ss::defaults(S, m); C(D.b(K_SHOW_BOX) && D.b(K_SHOW_LAST7), std::string("defaults on ") + ss::MARKETS[m]); }
        ss::Values V; C(ss::parse(S, ss::M_NQ, "SPEC1|HodLod|2.63.0|NQ\nposition=7\nshow_box=0\nshow_last7=0\n", V) && !V.b(K_SHOW_BOX) && !V.b(K_SHOW_LAST7), "a saved OFF stays off (his choice)"); }

    // [3] the box: Exp. / Act. block, Hod / Lod Times, no Avg Time Gap, the host column at the LEFT
    {   hl::View v; v.side = 1; v.lodMod = 9 * 60 + 3; v.hodMod = 10 * 60 + 27; v.secondFinal = false; v.gapMed = 228; v.gapAvg = 221;
        const hsb::Draw R = hsb::layout(v, M, 700, 900, 0, 1600, 150, 0);              // the column at the right (as before)
        const hsb::Draw L = hsb::layout(v, M, 700, 900, 0, 1600, 150, 0, false, true); // (2.64.0) at the left
        C(R.ok && L.ok, "drawn both ways");
        C(R.r - R.l == L.r - L.l && R.b == L.b && R.t == L.t, "same size whichever side the column is on");
        C(has(L.text, "Exp. \xB7 3h 48m ; Act. \xB7 1h 24m so far") && !has(L.text, "Avg Time Gap"), "Exp. with the expected gap, Act. with the gap so far: " + L.text.substr(0, 70));
        bool hlt = false, oldLab = false, oldExp = false; int divX = -1, minTextL = 1 << 30;
        for (const hsb::Item& it : L.items) {
            if (it.k == 1) { if (it.s == "Hod / Lod Times") hlt = true; if (it.s == "extreme in by \xB7 % of days") oldLab = true; if (it.s == "Exp" || it.s == "Act") oldExp = true; minTextL = (std::min)(minTextL, it.l); }
            if (it.k == 2 && it.l == it.r && it.t == L.t + 4) divX = it.l; }
        C(hlt && !oldLab && !oldExp, "'Hod / Lod Times'; the old label and the old Exp / Act row heads gone");
        C(divX == L.l + 150, "the divider sits after the left column");
        C(minTextL > L.l + 150, "every box text is right of the column");
        int y1 = -1, y2 = -1, yE = -1, yA = -1; for (const hsb::Item& it : L.items) { if (it.k != 1) continue; if (it.s == "Exp.") yE = it.t; if (it.s == "Act.") yA = it.t; if (it.s == "1st" && y1 < 0) y1 = it.t; if (it.s == "2nd" && y2 < 0) y2 = it.t; }
        C(yE >= 0 && yA > yE && y1 > yE && y2 > y1 && y2 < yA, "Exp. (1st, 2nd) over Act. (1st, 2nd)");
        v.gapMed = NAN; C(has(hsb::layout(v, M, 700, 900, 0, 1600, 150, 0, false, true).text, "Exp. ; Act."), "no expected gap: 'Exp.' alone");
        // a narrow chart: the compact retry keeps the column at the left
        const hsb::Draw N = hsb::layout(v, M, 400, 900, 0, 800, 150, 0, false, true);
        if (N.ok) { int dx = -1; for (const hsb::Item& it : N.items) if (it.k == 2 && it.l == it.r && it.t == N.t + 4) dx = it.l; C(dx == N.l + 150, "compact: the column still at the left"); } else C(true, "compact: not drawn (no room)");
    }

    // [4] Stops: arrows, our order, 'before the session' levels, R / S in resting
    {   std::vector<stp::Lv> K = { stp::Lv{ "PDH", 105.0 }, stp::Lv{ "ONH", 103.0 }, stp::Lv{ "PhrH", 102.5 }, stp::Lv{ "PDL", 97.0 }, stp::Lv{ "PWL", 96.0 }, stp::Lv{ "ONL", 98.0 }, stp::Lv{ "PWH", 110.0 } };
        std::vector<stp::Bar> B;
        auto bar = [&](long long t, double o, double h, double l, double c) { stp::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; B.push_back(b); };
        bar(T(-1, 17, 3), 95.5, 96.5, 95.25, 96.0);      // the session opened BELOW PDL and PWL (they broke before the session)
        bar(T(0, 3, 0), 96.0, 99.5, 96.0, 99.0);
        bar(T(0, 9, 3), 99.0, 103.5, 98.75, 103.25);    // RTH: through ONH 103 and PhrH 102.5 (after the open)
        bar(T(0, 9, 6), 103.25, 104.0, 102.0, 103.0);
        const std::vector<stp::Lv> RS = { stp::Lv{ "R1", 107.0 }, stp::Lv{ "R2", 110.0 }, stp::Lv{ "S1", 99.5 }, stp::Lv{ "S2", 94.0 }, stp::Lv{ "X1", 108.0 } };
        const stp::Out O = stp::compute(K, B, 510, 0.25, 103.0, &RS);
        C(O.ok, "computed");
        C(stp::names(O.runHi) == "ONH PhrH", "highs run in our order (overnight before prior hour): " + stp::names(O.runHi));
        C(stp::names(O.runLo) == "-", "(1.3.2, 16:42 Stops run (RTH)) PDL / PWL broke before the session: run, but not listed: " + stp::names(O.runLo));
        bool pdlBefore = false; for (const stp::Lvl& x : O.all) if (x.name == "PDL") pdlBefore = x.before && x.run && x.runT == 0;
        C(pdlBefore, "PDL marked 'before', no run time (run in an earlier session)");
        C(stp::status(O, "PDL") == 1 && stp::status(O, "PWL") == 1, "the Level line tags PDL / PWL 'swept'");
        {   std::string ct; const std::vector<stp::Item> ch = stp::chips(O, [](double px) { return (int)(1000 - px * 5); }, M, 0, 2000, 0, 2000, {}, &ct, B.back().t);
            const size_t q = ct.find("PDL=Swept"); C(q != std::string::npos && (q + 9 >= ct.size() || !std::isdigit((unsigned char)ct[q + 10])), "the PDL chip says Swept with no time: " + ct); }
        C(stp::names(O.restUp) == "PDH R1", "resting highs: PDH then R1 (R2 = PWH's price keeps PWH): " + stp::names(O.restUp));
        C(stp::names(O.restDn) == "S1 ONL", "resting lows: S1, ONL (PDL / PWL already gone, S2 3rd): " + stp::names(O.restDn));
        const stp::Out O0 = stp::compute(K, B, 510, 0.25, 103.0);
        C(stp::names(O0.restUp) == "PDH PWH" && stp::names(O0.restDn) == "ONL", "without the standing pivots: key levels only");
        std::vector<stp::Bar> B2 = B; for (stp::Bar& b : B2) b.o = NAN;   // an unknown open: nothing is 'before'
        { const stp::Out OU = stp::compute(K, B2, 510, 0.25, 103.0); bool pr = false; for (const stp::Lvl& x : OU.all) if (x.name == "PDL") pr = x.run && !x.before && x.runT == B2.front().t;
          C(pr && stp::names(OU.runLo) == "-", "unknown open: PDL run by the 5:03 PM bar (overnight: run, not listed)"); }
        {   // (review) "opened beyond" only from the session's first bar with a real open
            std::vector<stp::Bar> L = B; L.erase(L.begin());                 // the chart's history starts at 3:00 AM
            L.front().o = 97.5; const stp::Out OL = stp::compute(K, L, 510, 0.25, 103.0);
            bool pdlBefore = false; for (const stp::Lvl& x : OL.all) if (x.name == "PDL" && x.before) pdlBefore = true;
            C(!pdlBefore, "a late-starting history never marks 'before'");
            std::vector<stp::Bar> Z = B; Z.front().o = 0; const stp::Out OZ = stp::compute(K, Z, 510, 0.25, 103.0);
            bool zb = false; for (const stp::Lvl& x : OZ.all) if (x.before) zb = true;
            C(!zb && stp::names(OZ.runLo) == "-" && stp::status(OZ, "PDL") == 1, "an open of 0 is not a price: nothing 'before' (run overnight, not listed)");
            std::vector<stp::Bar> H = B; H.front().o = 106.0; H.front().h = 106.5;   // opened above PDH 105: PDH broke before the session
            const stp::Out OH = stp::compute(K, H, 510, 0.25, 103.0);
            C(stp::names(OH.runHi) == "ONH PhrH" && stp::names(OH.restUp).find("PDH") == std::string::npos && stp::status(OH, "PDH") == 1, "(16:22 / 16:42) PDH opened above: run (not resting), not listed under Stops run (RTH)"); }
        {   // (1.3.1, 16:22 / 16:23) short names, 9 pt text
            std::vector<stp::Lv> K2 = { stp::Lv{ "LonHI", 103.0 }, stp::Lv{ "AsiaLO", 98.0 }, stp::Lv{ "AHI", 104.0 } };
            const stp::Out O2 = stp::compute(K2, B, 510, 0.25, 103.0);
            C(stp::names(O2.runHi) == "LHI" && stp::names(O2.runLo) == "-" && stp::names(O2.restDn) == "-" && stp::names(O2.restUp) == "AHI", "LHI listed (run 9:03), ALO run at 3:00 AM: neither listed nor resting, AHI resting: " + stp::names(O2.runHi) + " / " + stp::names(O2.runLo) + " / " + stp::names(O2.restUp));
            C(stp::status(O2, "LonHI") == 1 && stp::status(O2, "LHI") == 1 && stp::status(O2, "AsiaLO") == 1 && stp::status(O2, "ALO") == 1 && stp::status(O2, "AsiaHI") == 0, "status reads long and short names");
            {   // (1.3.2, 16:42 "limit it only to which levels were run in the RTH session") the bar ENDING at 8:30 is pre-open; 8:33 is the first RTH bar
                const std::vector<stp::Lv> K3 = { stp::Lv{ "PDH", 105.0 }, stp::Lv{ "PFH", 106.0 } };
                std::vector<stp::Bar> B3; auto b3 = [&](long long t, double o, double h, double l, double c) { stp::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; B3.push_back(b); };
                b3(T(-1, 17, 3), 100, 101, 99, 100); b3(T(0, 8, 30), 104, 105.5, 103, 105); b3(T(0, 8, 33), 105, 106.5, 104.5, 106);
                const stp::Out O3 = stp::compute(K3, B3, 510, 0.25, 106.0);
                C(stp::names(O3.runHi) == "PFH" && stp::status(O3, "PDH") == 1, "8:30 bar (pre-open) runs PDH: run, not listed; the 8:33 bar runs PFH: listed: " + stp::names(O3.runHi));
                const stp::Draw D3 = stp::layout(O3, M, 0, 1000, 0, 0, 100000, true); bool hd = false; for (const stp::Item& it : D3.items) if (it.k == 1 && it.s == "Stops run (RTH)") hd = true;
                C(hd, "the header reads 'Stops run (RTH)'"); }
            bool all9 = true; for (const stp::Item& it : stp::layout(O2, M, 0, 100000, 0, 0, 1000000, true).items) if (it.k == 1 && it.fs != 9) all9 = false;
            C(all9 && stp::FS == 9, "the column's text is 9 pt"); }
        const stp::Draw D = stp::layout(O, M, 0, 100000, 0, 0, 1000000, true);
        bool words = false; int upR = 0, dnG = 0;
        for (const stp::Item& it : D.items) { if (it.k == 1 && (it.s == "Highs" || it.s == "Lows")) words = true; if (it.k == 2 && it.col == stp::C_RED) upR++; if (it.k == 2 && it.col == stp::C_GREEN) dnG++; }
        C(D.ok && !words && upR > 0 && dnG > 0, "Stops run: arrows, no Highs / Lows words");
        int yRun = -1, yLine = -1; for (const stp::Item& it : D.items) { if (it.k == 1 && it.s == "Stops run (RTH)") yRun = it.t; if (it.k == 1 && it.s == "ONH PhrH") yLine = it.t; }
        C(yRun >= 0 && yLine > yRun, "the run line under 'Stops run'"); }

    // [5] the Level line: no NEXT part when asked
    {   nowl::Out o; o.ok = true; o.up.ok = true; o.up.name = "PDH"; o.dn.ok = true; o.dn.name = "ONL";
        C(has(segText(nowl::segments(o)), "Next") && !has(segText(nowl::segments(o, nowl::Liq(), false)), "Next") && has(segText(nowl::segments(o, nowl::Liq(), false)), "ONL"), "plain: 'Next' with next; without: the chips, no word (1.11.0, 19:16 'drop the word')");
        o.bs.state = 3; o.bs.name = "ONH";
        const std::string a = segText(nowl::segments(o)), b = segText(nowl::segments(o, nowl::Liq(), false));
        C(has(a, "TESTING") && has(a, "NEXT") && has(b, "TESTING") && !has(b, "NEXT") && !has(b, "PDH") && !has(b, "ONL"), "TESTING: the NEXT part dropped: " + b);
        o.bs.state = 0; o.tst.ok = true; o.tst.state = 1; o.tst.lv = "PDL"; o.tst.dir = -1;
        const std::string c = segText(nowl::segments(o, nowl::Liq(), false)); C(has(c, "WATCH BkTst Rev") && !has(c, "NEXT"), "BkTst: no NEXT: " + c); }

    // [6] the 7-day panel: one level a cell, stats levels only
    {   C(l5::oneLevel("CWL PS") == "" && l5::oneLevel("AsiaHI PS0") == "AHI" && l5::oneLevel("PS PDL ONL") == "PDL" && l5::oneLevel("") == "" && l5::oneLevel("WVAH VAH") == "VAH", "oneLevel: the first stats level, short name (1.4.1)");
        C(l5::statsLevel("DPoc") && l5::statsLevel("PhrL") && !l5::statsLevel("PWH") && !l5::statsLevel("CR") && !l5::statsLevel("WPoc"), "stats levels: session, prior hour, daily, DPoc / VAH / VAL; not weekly / gamma");
        std::vector<l5::Day> d(2); d[0].date = "2026-12-11"; d[0].first = "LOD"; d[0].lodT = 540; d[0].hodT = 800; d[0].lodLv = "ONL PDL"; d[0].hodLv = "CR";
        d[1].date = "2026-12-10"; d[1].first = "HOD"; d[1].lodT = 900; d[1].hodT = 560; d[1].hodLv = "LonHI";
        const l5::Draw P = l5::layout(d, M, 0, 70, 470, 900);
        bool two = false, cr = false, onl = false; for (const l5::Item& it : P.items) { if (it.k != 1) continue; if (it.s == "ONL PDL") two = true; if (it.s == "CR") cr = true; if (it.s == "ONL") onl = true; }
        C(P.ok && onl && !two && !cr, "a cell shows one stats level (ONL), never two, never a gamma name"); }

    // [7] the host
    {   const std::string s = rd("../HodLod.cpp");
        C(has(s, std::string("p->setVersion(\"") + hl::HL_VERSION + "\")"), "setVersion literal");
        C(has(s, "nowl::segments(S->nlOut, lq, false)"), "the Level line without NEXT");
        {   // (BUILD-LESSONS #171) no comment in the middle of a code line: every statement on the segments line is still code
            const size_t a = s.find("nowl::segments(S->nlOut, lq, false)"), e = s.find('\n', a), b0 = s.rfind('\n', a);
            const std::string ln = s.substr(b0 + 1, e - b0 - 1); const size_t cm = ln.find("//"), ph = ln.find("S->nlLiqPhrase = true;");
            C(ph != std::string::npos && (cm == std::string::npos || ph < cm), "the liquidity-phrase flag is still set on that line (not commented out)"); }
        C(has(s, "hsb::layout(S->view, meas, cxC, botY, (int)pb.l, r, extraW, stH, false, true)"), "the box centred, the Stops column at its left");
        C(has(s, "&RS") && has(s, "stp::compute("), "the standing R / S passed to Stops");
        C(has(s, "stp::layout(SO, measSt, 0, 100000") && has(s, "stp::layout(SO, measSt, HB.l") && has(s, "textW(s2, stp::FS, bold)"), "(2.64.1) the column measured at its 9 pt");
        C(has(s, "const bool withStops = colLaid && HB.r - HB.l > extraW;") && has(s, "colLaid = HB.ok && extraW > 0;"), "(review) no Stops column over the fallback box");
        C(has(s, "bb::key(\"LRA_RSB_\", rsy, getSecondsPerBar(), rcl)") && has(s, "top5 = rc.b + 4;"), "(review) the 7 days start under Price Wave's RS box");
        const std::string g = rd("../HodLodSettings.h"); C(has(g, "\"2.65.0\""), "settings version literal (2.65.0)"); }

    std::printf("t_hl2640 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f);
    return f ? 1 : 0;
}
