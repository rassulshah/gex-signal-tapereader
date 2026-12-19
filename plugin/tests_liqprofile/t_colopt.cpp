// t_colopt.cpp -- ColOptLogic 1.0.0 (lsLiquidityColumn 1.12.0): put support / call resistance for the column's wave.
// Rassul 2026-12-18 18:36-19:05 CT "have the put support and call resistance also in the liqudiity column", "just keep PS and CR with the level on
// top and the ratio and number below", "build".
//  [1] made-up grids: PS = the busiest added strike at / below price inside the wave, CR = above; lots on its side; pace ratio; Building
//  [2] under 10 min of grids: no ratio, the number alone ("+40")
//  [3] the extreme older than the volume history: nothing (why given); no wave / no price: nothing
//  [4] the contract offset moves the strikes; a down wave works the same way
//  [5] his file: ES Dec 18 (LRA-Dealer-ES.csv at 4:03 PM) cut at 10:19 AM, the 9:36 - 10:15 AM Rly (7300.25 -> 7360.00), price 7353.50:
//      PS 7350 and CR 7360 (the mockup's values come from MenthorQ's raw grids; the file's rows are the same strikes)
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_colopt.cpp ; run from tests_liqprofile
#include "../ColOptLogic.h"
#include <cstdio>
#include <fstream>
#include <string>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static long long K(int h, int m) { return ovl::ctKey(2026, 12, 18, (long long)h * 3600 + m * 60); }
static std::string row(const char* tag, int h, int m, const char* v) { char b[160]; std::snprintf(b, sizeof b, "%s|%d|2026-12-18|%s", tag, h * 3600 + m * 60, v); return b; }
int main() {
    {   ovl::Hist H; chk(ovl::parseLine(H, "OVK|100,105,110"), "OVK");
        // cumulative calls + puts (OVH) and puts (OVP): 10:00 = the extreme's grid; puts build at 100, calls at 110
        const char* v[][2] = { { "10,10,10", "5,5,5" }, { "20,12,14", "15,6,5" }, { "40,14,20", "35,7,6" }, { "80,16,40", "75,8,8" } };
        const int mm[] = { 0, 5, 10, 15 };
        for (int i = 0; i < 4; ++i) { chk(ovl::parseLine(H, row("OVH", 10, mm[i], v[i][0])), "OVH"); chk(ovl::parseLine(H, row("OVP", 10, mm[i], v[i][1])), "OVP"); }
        const lqo::Out o = lqo::build(H, K(10, 0), 0, 1, 95, 112, 0.5, 107);
        chk(o.ok && o.ps.ok && o.ps.px == 100 && o.ps.lots == 70 && o.ps.split, "[1] PS 100: +70 puts since the extreme (" + lqo::statusText("PS", o.ps, 2) + ")");
        chk(o.cr.ok && o.cr.px == 110 && o.cr.lots == 27 && o.cr.split, "[1] CR 110: +27 calls since the extreme (" + lqo::statusText("CR", o.cr, 2) + ")");
        // pace at 100: puts 10:15-10:05 window: (75-35)/5 = 8/min vs (35-15)/5 = 4/min -> 2.0x, puts 70 of 70 = 100% -> Building
        chk(o.ps.paceOk && std::fabs(o.ps.pace - 2.0) < 1e-9 && o.ps.building && lqo::line2(o.ps) == "2.0x +70", "[1] PS pace 2.0x, Building, \"2.0x +70\" (" + lqo::line2(o.ps) + ")");
        // CR 110 calls: (40-8)-(20-6)=18 last 5 min vs (20-6)-(14-5)=5 -> 3.6x; calls 27 of 30 new = 90% -> Building
        chk(o.cr.paceOk && std::fabs(o.cr.pace - 3.6) < 1e-9 && o.cr.building && lqo::line2(o.cr) == "3.6x +27", "[1] CR pace 3.6x, Building (" + lqo::line2(o.cr) + ")");
        // [2] at 10:05 (one grid after the extreme): no pace yet
        ovl::Hist H2; ovl::parseLine(H2, "OVK|100,105,110");
        for (int i = 0; i < 2; ++i) { ovl::parseLine(H2, row("OVH", 10, mm[i], v[i][0])); ovl::parseLine(H2, row("OVP", 10, mm[i], v[i][1])); }
        const lqo::Out o2 = lqo::build(H2, K(10, 0), 0, 1, 95, 112, 0.5, 107);
        chk(o2.ok && o2.ps.ok && !o2.ps.paceOk && lqo::line2(o2.ps) == "+10" && !o2.ps.building, "[2] under 10 min of grids: the number alone (" + lqo::line2(o2.ps) + ")");
        // [3]
        chk(!lqo::build(H, K(9, 30), 0, 1, 95, 112, 0.5, 107).ok, "[3] the extreme older than the volume history: nothing");
        chk(!lqo::build(H, K(10, 0), 0, 0, 95, 112, 0.5, 107).ok && !lqo::build(H, K(10, 0), 0, 1, 95, 112, 0.5, 0).ok && !lqo::build(ovl::Hist(), K(10, 0), 0, 1, 95, 112, 0.5, 107).ok, "[3] no wave / no price / no file: nothing");
        // [4] offset +2: PS 102, CR 112 (the wave and price on the chart's month)
        const lqo::Out o3 = lqo::build(H, K(10, 0), 2, 1, 97, 114, 0.5, 109);
        chk(o3.ps.ok && o3.ps.px == 102 && o3.cr.ok && o3.cr.px == 112, "[4] the contract offset moves the strikes");
        // a down wave (origin 112 -> extreme 95), price 103: PS = the busiest at / below 103 (100), CR = above (110)
        const lqo::Out o4 = lqo::build(H, K(10, 0), 0, -1, 112, 95, 0.5, 103);
        chk(o4.ps.ok && o4.ps.px == 100 && o4.cr.ok && o4.cr.px == 110, "[4] a down wave: PS 100, CR 110");
        // a strike just past the extreme (within the pad) counts; past the pad it does not
        const lqo::Out o5 = lqo::build(H, K(10, 0), 0, 1, 101, 109.6, 0.5, 104);
        chk(o5.cr.ok && o5.cr.px == 110, "[4] 110 counts: 0.4 past the extreme 109.6, pad 0.5");
        const lqo::Out o6 = lqo::build(H, K(10, 0), 0, 1, 101, 109.0, 0.5, 104);
        chk(!o6.cr.ok || o6.cr.px != 110, "[4] 110 does not count: 1.0 past the extreme 109.0, pad 0.5");
    }
    {   // [5] his ES file
        std::ifstream in("es_dealer_1218.csv"); std::string ln; ovl::Hist H; int rows = 0; bool bad = false;
        while (std::getline(in, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            if (ln.compare(0, 4, "OVK|") && ln.compare(0, 4, "OVH|") && ln.compare(0, 4, "OVP|")) continue;
            if (ln.compare(0, 4, "OVK|")) { const long long sod = std::atoll(ln.c_str() + 4); if (sod > 10 * 3600 + 19 * 60 + 59) continue; }
            if (!ovl::parseLine(H, ln)) bad = true; else ++rows; }
        chk(!bad && H.ok() && H.v.size() >= 4, "[5] the file parses, cut at 10:19 AM (" + std::to_string(H.v.size()) + " grids)");
        const lqo::Out o = lqo::build(H, K(10, 15), 0, 1, 7300.25, 7360.0, 2.1, 7353.5);
        std::printf("  ES 10:19 AM: %s | %s | why '%s'\n", lqo::statusText("PS", o.ps, 2).c_str(), lqo::statusText("CR", o.cr, 2).c_str(), o.why.c_str());
        chk(o.ok && o.ps.ok && o.ps.px == 7350.0 && o.ps.px <= 7353.5, "[5] ES PS 7350");
        chk(o.cr.ok && o.cr.px > 7353.5 && o.cr.px <= 7362.1, "[5] ES CR above price inside the wave + pad");
    }
    chk(std::string(lqo::VERSION) == "1.0.0", "version 1.0.0");
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
