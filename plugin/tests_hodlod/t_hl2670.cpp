// t_hl2670.cpp -- lsHodLod 2.67.0 / HodLodLast5 1.5.0 (Rassul 2026-12-16 16:26 CT "under favorite add a line for today , which will indicate the lod
// and hod swepp till now , which is subject to change", hodlod-today-row-mockup.html, "Go"): the Today row in the 7-day panel.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2670.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodLast5.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
int main() {
    C(std::string(l5::VERSION) == "1.6.0" && std::string(hl::HL_VERSION) == "2.70.3" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "HodLodLast5 1.5.0, lsHodLod 2.67.0");
    auto M = [](const std::string& s, bool b) { return (int)s.size() * (b ? 8 : 7); };
    // his CL panel (16:26 screenshot): 7 days + today (LOD 10:12 first, HOD 11:51 through PFH)
    std::vector<l5::Day> d(7); const char* dates[7] = { "2026-12-15", "2026-12-14", "2026-12-11", "2026-12-10", "2026-12-09", "2026-12-08", "2026-12-07" };
    for (int i = 0; i < 7; i++) { d[(size_t)i].date = dates[i]; d[(size_t)i].first = "HOD"; d[(size_t)i].lodT = 600 + i; d[(size_t)i].hodT = 520 + i; d[(size_t)i].lodLv = i == 1 ? "LonLO" : "-"; d[(size_t)i].hodLv = "AsiaHI"; }
    for (auto& x : d) if (x.lodLv == "-") x.lodLv.clear();
    l5::Day t; t.date = "2026-12-16"; t.first = "LOD"; t.lodT = 612; t.hodT = 711; t.hodLv = l5::namesOf("PFH 78.05"); t.lodLv = l5::namesOf("");
    const l5::Draw P = l5::layout(d, M, 0, 60, 760, 900, &t);
    C(P.ok && P.shown == 7, "drawn, 7 days");
    int yFav = -1, yToday = -1, yFirstDay = -1, ySep = -1; bool boxed = false, pfh = false, t1012 = false, t1151 = false;
    for (const l5::Item& it : P.items) {
        if (it.k == 1 && it.s == "Favorite") yFav = it.t;
        if (it.k == 1 && it.s == "Today") yToday = it.t;
        if (it.k == 1 && it.s == "Tue 15" && yFirstDay < 0) yFirstDay = it.t;
        if (it.k == 2 && ySep < 0) ySep = it.t;
        if (yToday >= 0 && it.k == 0 && it.t == yToday + 1) boxed = true;
        if (yToday >= 0 && it.t == yToday) { if (it.s == "PFH") pfh = true; if (it.s == "10:12") t1012 = true; if (it.s == "11:51") t1151 = true; } }
    C(yFav >= 0 && yToday == yFav + l5::ROW && ySep > yToday && yFirstDay > ySep, "Today: right under Favorite, above the separator and the days");
    C(t1012 && t1151 && pfh && boxed, "Today: LOD 10:12 (the 1st, boxed), HOD 11:51 through PFH");
    C(P.text.find(" ; Today LOD 10:12 - [1st] HOD 11:51 PFH") != std::string::npos, "the status text (" + P.text.substr(0, 120) + ")");
    C(P.b - P.t == l5::height(7, true) && l5::height(7, true) == l5::height(7) + l5::ROW, "one row taller");
    {   const l5::Draw Q = l5::layout(d, M, 0, 60, 760, 900); bool any = false; for (const l5::Item& it : Q.items) if (it.s == "Today") any = true;
        C(Q.ok && !any && Q.b - Q.t == l5::height(7), "no today: as before"); }
    {   std::vector<l5::Day> d2 = d; d2.insert(d2.begin(), t); d2.pop_back(); const l5::Draw Q = l5::layout(d2, M, 0, 60, 760, 900, &t); bool any = false; for (const l5::Item& it : Q.items) if (it.s == "Today") any = true;
        C(Q.ok && !any, "the nightly's row for today is in: no Today row (no day twice)"); }
    {   l5::Day pre; pre.date = "2026-12-17"; const l5::Draw Q = l5::layout(d, M, 0, 60, 760, 900, &pre); int dashes = 0; bool box = false; int yT = -1;
        for (const l5::Item& it : Q.items) if (it.s == "Today") yT = it.t;
        for (const l5::Item& it : Q.items) if (it.t == yT) { if (it.s == "-") dashes++; if (it.k == 0) box = true; }
        C(Q.ok && yT >= 0 && dashes == 4 && !box, "before the RTH open: '-' times and levels, nothing boxed"); }
    {   int n = 7; while (n > 0 && l5::height(n, true) > 200) n--; const l5::Draw Q = l5::layout(d, M, 0, 60, 260, 900, &t); C(Q.ok && Q.shown == n && Q.b <= 260 && Q.t >= 60, "a short band: the oldest days drop, Today stays"); }
    {   std::vector<std::pair<std::string, double> > k = { { "PFH", 78.05 }, { "ONH", 78.10 }, { "PHH", 77.95 }, { "AsiaHI", 78.90 }, { "LonLO", 77.70 }, { "DPoc", 77.99 }, { "VAL", 77.80 } };
        C(l5::sweptNames(k, 77.92, 78.68, true) == "ONH PhrH PFH DPoc", "HOD 78.68 from the open 77.92: ONH, PhrH (PHH), PFH, DPoc - in the stats order; AsiaHI not reached (" + l5::sweptNames(k, 77.92, 78.68, true) + ")");
        C(l5::sweptNames(k, 77.92, 77.63, false) == "LonLO VAL" && l5::oneLevel(l5::sweptNames(k, 77.92, 78.68, true)) == "ONH", "LOD 77.63: LonLO, VAL; the cell shows ONH (as the nightly's row will)");
        C(l5::sweptNames(k, 0, 78.68, true).empty() && l5::sweptNames(k, 77.92, 77.92, true).empty(), "no open / no move: none"); }
    C(l5::sessDate(1797430200LL) == "2026-12-16" && l5::sessDate(1797440400LL) == "2026-12-17" && l5::sessDate(1797436800LL) == "2026-12-16", "the session date: Wed 2:10 PM / 4 PM = 12-16, 5 PM = 12-17");
    {   l5::Day old; old.date = "2026-12-14"; old.lodT = 600; old.hodT = 700; const l5::Draw Q = l5::layout(d, M, 0, 60, 760, 900, &old); bool any = false; for (const l5::Item& it : Q.items) if (it.s == "Today") any = true;
        C(Q.ok && !any, "(review M2) a Today older than the newest dated row: no row (never a day twice)"); }
    {   const l5::Draw A = l5::layout(d, M, 0, 60, 760, 900), B = l5::layout(d, M, 0, 60, 760, 900, &t); C(A.b == B.b && B.t == A.t - l5::ROW, "(review L1) the bottom stays; Today grows the panel upward"); }
    C(l5::namesOf("PFH 78.05;ONH 78.10;CR 7850") == "PFH ONH CR" && l5::namesOf("") == "" && l5::oneLevel(l5::namesOf("CR 7850;LonLO 7,838.25")) == "LLO", "the swept list -> names -> one stats level");
    {   const std::string h = rd("../HodLod.cpp");
        C(h.find("td.hodLv = l5::sweptNames(kp, op, (double)S->view.hod * tick, true);") != std::string::npos && h.find("if (S->view.has && !S->view.prior && !S->view.session.empty())") != std::string::npos && h.find("td.date = l5::sessDate(nc);") != std::string::npos && h.find("r5, tdp) : l5::Draw();") != std::string::npos
          && h.find("p->setVersion(\"2.70.1\")") != std::string::npos, "the host: today from lsHodLod's own HOD / LOD"); }
    std::printf("t_hl2670 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f);
    return f ? 1 : 0;
}
