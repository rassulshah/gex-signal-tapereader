// t_hl2690.cpp -- lsHodLod 2.69.0-2.69.1 / HodLodLast5 1.6.0 (2.69.1, 17:18 CT "you can put it over the entire chart length over the profiles": the box's room = the pane width)
// (Rassul 2026-12-19 17:05 CT "i want the last 7 days to be in the same lod hod box but only the
// last 5 so it doesn't increase the height of the box", hodlod-last5-in-box-mockup.html): the last 5 days as a column at the HOD / LOD box's right.
// (2.70.6, 2026-12-24 18:32 CT "switch positions": the column stands between Exp. / Act. and the Hod / Lod Times; the order itself: t_hl2706)
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2690.cpp -o t && ./t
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
static bool has(const std::string& h, const std::string& n) { return h.find(n) != std::string::npos; }
static bool over(int al, int at, int ar, int ab, int bl, int bt, int br, int bb) { return al < br && bl < ar && at < bb && bt < ab; }
int main() {
    C(std::string(l5::VERSION) == "1.6.0" && std::string(hl::HL_VERSION) == "2.71.0" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "HodLodLast5 1.6.0, lsHodLod 2.69.1 = settings");
    auto M = [](const std::string& s, bool b) { return (int)s.size() * (b ? 7 : 6); };   // ~9 pt
    auto M10 = [](const std::string& s, bool b) { return (int)s.size() * (b ? 8 : 7); };
    // his GC panel (17:05 screenshot): 7 dated rows, newest first
    std::vector<l5::Day> d; { const char* R[7] = { "L5,2026-12-18,LOD,726,PhrH,546,-", "L5,2026-12-17,LOD,747,-,549,LonLO", "L5,2026-12-16,HOD,513,-,639,-", "L5,2026-12-15,LOD,723,VAH,483,-",
        "L5,2026-12-14,HOD,477,-,681,-", "L5,2026-12-11,HOD,453,PhrH,558,-", "L5,2026-12-10,HOD,453,AsiaHI,690,PFL" };
        for (const char* r : R) { std::vector<std::string> fs; std::stringstream ss(r); std::string x; while (std::getline(ss, x, ',')) fs.push_back(x); l5::Day q; if (l5::parseRow(fs, q)) d.push_back(q); } }
    C(d.size() == 7, "7 rows parsed");
    // 1. the column in a 117 px box (the HOD / LOD box's height)
    const l5::Draw P = l5::layoutBox(d, M, 800, 483, 600, 1100);
    C(P.ok && P.shown == 5 && P.t == 483 && P.b == 600 && P.l == 800, "5 days in the box's height (" + P.why + ")");
    bool inside = true, fri = false, mon = false, fri11 = false, today = false, sep = false; int boxes = 0; int yDay = -1, yFav = -1, yFri = -1;
    for (const l5::Item& it : P.items) {
        if (it.l < P.l || it.r > P.r || it.t < P.t || it.b > P.b) inside = false;
        if (it.s == "Fri 18") { fri = true; yFri = it.t; }
        if (it.s == "Mon 14") mon = true;
        if (it.s == "Fri 11" || it.s == "Thu 10") fri11 = true;
        if (it.s == "Today") today = true;
        if (it.s == "Day") yDay = it.t;
        if (it.s == "Favorite") yFav = it.t;
        if (it.k == 2) sep = true;
        if (it.k == 0) boxes++; }
    C(inside, "every item inside the column");
    C(fri && mon && !fri11 && !today, "Fri 18 .. Mon 14 (the last 5), no Fri 11 / Thu 10, no Today row");
    C(yDay >= 0 && yFav > yDay && yFri > yFav && sep, "Day / LOD / HOD, then Favorite, a line, then the days");
    C(boxes == 5, "the 1st extreme's time boxed on each of the 5 days (" + std::to_string(boxes) + ")");
    C(has(P.text, "Favorite LOD LLO 1 of 5 HOD PhrH / VAH 1 of 5"), "Favorite over the 5 days shown: " + P.text);
    for (size_t a = 0; a < P.items.size(); a++) for (size_t b = a + 1; b < P.items.size(); b++) { const l5::Item& x = P.items[a]; const l5::Item& y = P.items[b];
        if (x.k == 1 && y.k == 1 && over(x.l, x.t, x.r, x.b, y.l, y.t, y.r, y.b)) { C(false, "texts overlap: " + x.s + " / " + y.s); a = P.items.size(); break; } }
    // 2. a shorter box: the rows shrink, then days drop; too short = not drawn
    { const l5::Draw Q = l5::layoutBox(d, M, 0, 0, 100, 400); C(Q.ok && Q.shown == 5, "100 px: still 5 days (smaller rows)"); }
    { const l5::Draw Q = l5::layoutBox(d, M, 0, 0, 80, 400); C(Q.ok && Q.shown < 5 && Q.shown >= 1, "80 px: fewer days (" + std::to_string(Q.shown) + ")"); }
    { const l5::Draw Q = l5::layoutBox(d, M, 0, 0, 30, 400); C(!Q.ok, "30 px: not drawn"); }
    { const l5::Draw Q = l5::layoutBox(std::vector<l5::Day>(), M, 0, 0, 117, 400); C(!Q.ok, "no rows: not drawn"); }
    { std::vector<l5::Day> d3(d.begin(), d.begin() + 3); const l5::Draw Q = l5::layoutBox(d3, M, 0, 0, 117, 400); C(Q.ok && Q.shown == 3 && has(Q.text, "1 of 3"), "3 rows: 3 days, Favorite of 3"); }
    { const l5::Draw W0 = l5::layoutBox(d, M, 0, 0, 1000, 0), W1 = l5::layoutBox(d, M, 0, 0, 117, 0); C(W0.ok && W1.ok && W0.r - W0.l == W1.r - W1.l, "dry run width = the real width"); }
    { const l5::Draw N = l5::layoutBox(d, M, 0, 0, 117, 50); C(!N.ok && has(N.why, "no room"), "too narrow: not drawn"); }
    // 3. the box with a right column: the same height, wider by the column, nothing of the box crosses into it
    hl::View v; v.has = true; v.side = 1; v.firstFinal = true; v.secondFinal = true; v.lodMod = 546; v.hodMod = 726; v.gapMed = 135;
    v.E[hl::K_1ST].s = "7:24 - 8:12"; v.A[hl::K_1ST].s = "9:06"; v.A[hl::K_1ST].s2 = "LOD"; v.A[hl::K_2ND].s = "12:06"; v.A[hl::K_2ND].s2 = "HOD";
    v.tm2Ok = true; v.tm2Open = 440; for (int i = 0; i < 6; i++) v.tm2Cum[i] = 10 * i; v.secOk = true; v.secOpen = 440; v.secK = 2; v.secMin[0] = 210; v.secMin[1] = 280; v.secPct[0] = 57; v.secPct[1] = 82; v.secLast = 18;
    auto sw = [](const char* n, int p, int r) { hl::SwCell c; c.name = n; c.pct = p; c.rnd = r; return c; };
    v.sxHi = { sw("PHH", 35, 32), sw("ON3", 29, 30), sw("PDH", 6, 9), sw("PFH", 8, 6), sw("DPoc", 10, 10), sw("VAH", 9, 11) };
    v.sxLo = { sw("PHL", 28, 32), sw("ON3", 27, 30), sw("PDL", 6, 11), sw("PFL", 5, 7), sw("DPoc", 14, 12), sw("VAL", 8, 12) };
    const int EW = 150, EH = 100, XR = 230;
    const hsb::Draw A = hsb::layout(v, M10, 1000, 600, 0, 3000, EW, EH, false, true), B = hsb::layout(v, M10, 1000, 600, 0, 3000, EW, EH, false, true, XR);
    C(A.ok && B.ok && B.r - B.l == A.r - A.l + XR && B.b - B.t == A.b - A.t, "the box: wider by the column, the same height (" + std::to_string(A.b - A.t) + " px)");
    { const int xa = B.l + B.daysX - 1, xb = xa + XR; bool da = false, db = false, cross = false;   // (2.70.6) the column = daysX .. + XR - 1, a divider on each side
      for (const hsb::Item& it : B.items) { if (it.k == 2 && it.l == it.r && (it.l == xa || it.l == xb)) { (it.l == xa ? da : db) = true; continue; } if (it.k == 0) continue; if (it.r > xa && it.l < xb) cross = true; }
      C(B.daysX > 0 && da && db && !cross, "a divider on each side of the column; no box text / line crosses into it"); }
    C(A.items.size() + 1 == B.items.size(), "the same items + 1 divider");
    { const int need = B.r - B.l; const hsb::Draw Cc = hsb::layout(v, M10, 400, 600, 0, need - 20, EW, EH, false, true, XR);
      C(Cc.ok && Cc.r - Cc.l <= need - 20 && Cc.r - Cc.l < need, "a narrower chart: the compact box keeps the column (" + Cc.why + ")");
      const hsb::Draw N = hsb::layout(v, M10, 400, 600, 0, 500, EW, EH, false, true, XR); C(!N.ok, "no room at all: no box with the column (the host lays it out without)"); }
    // 4. the host
    {   const std::string h = rd("../HodLod.cpp"), g = rd("../HodLodSettings.h");
        C(has(h, "if (!adLaid) HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true, l5W);") && has(h, "l5Laid = HB.ok && l5W > 0;")
          && has(h, "if (!HB.ok && l5W > 0) { HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true); l5NoRoom = \"no room in the box\"; }"), "the host: the box with the column, else without it");
        C(has(h, "const l5::Draw P5 = l5::layoutBox(S->sw.l5, meas9, xD, HB.t, HB.b, xD + l5W - 1);") && has(h, "textIn(it.l, it.r, (it.t + it.b) / 2, it.s, (COLOR)it.col, l5::FS_BOX, it.bold);")
          && has(h, "auto meas9 = [&](const std::string& s2, bool bold) { return textW(s2, l5::FS_BOX, bold); };"), "the host: the column drawn inside the frame at FS_BOX, measured at FS_BOX");
        C(has(h, "const int rBox = (int)pb.r - 4;") && has(h, "else if (rBox - (int)pb.l >= 40) {") && has(h, "HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox); S->stWhy")
          && !has(h, "(int)pb.l, r, extraW") && !has(h, "(int)pb.l, r);"), "(2.69.1) the box's room = the whole pane width, every layout call");
        C(has(h, "const l5::Draw P = l5Panel ? l5::layout(S->sw.ok ? S->sw.l5 : std::vector<l5::Day>(), meas5, (int)pane.left, top5, bot5 - 2, r5, tdp)"), "the fallback panel still ends at the last bar (r5)");
        C(has(h, "const bool l5Panel = PL.showLast7 && !S->l5In;") && has(h, "const l5::Draw P = l5Panel ? l5::layout("), "the host: the separate panel only when not in the box");
        C(has(h, "if (PL.showLast7 && PL.showBox && S->sw.ok && !S->sw.l5.empty())"), "the host: the column only with Show last 5 days and the box on");
        C(has(h, "p->setVersion(\"2.70.6\")") && has(g, "ss::boolRow(\"show_last7\", \"Show last 5 days\", true)") && has(g, "{ \"HodLod\", PLUGIN_VERSION, 9, R, K_N, 0 }"), "setVersion 2.69.1; the label; same key and parameter version 9"); }
    std::printf("t_hl2690 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f);
    return f ? 1 : 0;
}
