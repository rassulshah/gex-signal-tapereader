// t_hl2706.cpp -- lsHodLod 2.70.6 (Rassul 2026-12-24 18:32 CT "switch positions", ES screenshot, the "Hod / Lod Times" and the "Day / Favorite"
// sections circled): the two sections of the HOD / LOD box change places. Was Stops | Exp. / Act. | Hod / Lod Times | Day / Favorite; now
// Stops | Exp. / Act. | Day / Favorite | Hod / Lod Times. golden_2706.txt = the box of 2.70.5 (this file built with -DBEFORE against the 2.70.5
// headers, "golden"): the same sections must be drawn at every chart width, each with the same texts, colours, bold, boxes, lines and gaps.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2706.cpp -o t && ./t          (./t dump <scene> <width> = the draw list)
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodLast5.h"
#include "../HodLodStops.h"
#include "lib_widths.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; if (f < 40) std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
static bool has(const std::string& h, const std::string& n) { return h.find(n) != std::string::npos; }

struct It { int k, l, t, r, b; std::string s; unsigned col, fill; bool bold; int fs; int src; };   // src 0 = the box (hsb), 1 = Stops, 2 = the last days
struct Box { bool ok = false; int l = 0, t = 0, r = 0, b = 0; bool stops = false, days = false; int nDays = 0; std::vector<It> v; std::string why, text; };
struct Scene { hl::View v; std::vector<l5::Day> d; stp::Out so; };

// the host's steps (HodLod.cpp, the HOD / LOD box): measure the two columns, lay the box out, drop what does not fit, dock it left, draw the columns
static Box host(const Scene& S, int paneL, int paneR, int botY) {
    Box B; const int rBox = paneR - 4, cxC = (paneL + paneR) / 2;
    auto meas = [](const std::string& s, bool b) { return measureLib(s, 10, b); }; auto meas9 = [](const std::string& s, bool b) { return measureLib(s, l5::FS_BOX, b); };
    auto measSt = [](const std::string& s, bool b) { return measureLib(s, stp::FS, b); };
    const stp::Draw SD0 = stp::layout(S.so, measSt, 0, 100000, 0, 0, 1000000, true);
    const int stW = SD0.ok ? SD0.r - (SD0.l + stp::PX) : 0, stH = SD0.ok ? SD0.b - SD0.t + 2 : 0, extraW = SD0.ok ? stW + 2 : 0;
    int l5W = 0; if (!S.d.empty()) { const l5::Draw L0 = l5::layoutBox(S.d, meas9, 0, 0, 1000, 0); if (L0.ok) l5W = L0.r - L0.l + 1; }
    hsb::Draw HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox, extraW, stH, false, true, l5W); bool l5Laid = HB.ok && l5W > 0;
    if (!HB.ok && l5W > 0) HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox, extraW, stH, false, true);
    const bool colLaid = HB.ok && extraW > 0;
    if (!HB.ok && extraW > 0) HB = hsb::layout(S.v, meas, cxC, botY, paneL, rBox);
    if (HB.ok) { const int gap = HB.l - paneL; if (gap > 0) { for (hsb::Item& it : HB.items) { it.l -= gap; it.r -= gap; } HB.l -= gap; HB.r -= gap; } }
    B.ok = HB.ok; B.why = HB.why; B.l = HB.l; B.t = HB.t; B.r = HB.r; B.b = HB.b; B.text = HB.text; if (!HB.ok) return B;
    for (const hsb::Item& it : HB.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, it.fill, it.bold, 10, 0 });
    if (colLaid && HB.r - HB.l > extraW) {
        const stp::Draw SD = stp::layout(S.so, measSt, HB.l + 6 - stp::PX, HB.b, HB.b - HB.t, HB.t, HB.l + 6 - stp::PX + stW + 1, true);
        if (SD.ok) { B.stops = true; for (const stp::Item& it : SD.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, it.fill, it.bold, it.fs, 1 }); } }
    if (l5Laid) {
#ifdef BEFORE
        const l5::Draw P5 = l5::layoutBox(S.d, meas9, HB.r - l5W + 1, HB.t, HB.b, HB.r);
#else
        const int xD = HB.l + HB.daysX; const l5::Draw P5 = l5::layoutBox(S.d, meas9, xD, HB.t, HB.b, xD + l5W - 1);
#endif
        if (P5.ok) { B.days = true; B.nDays = P5.shown; for (const l5::Item& it : P5.items) B.v.push_back(It{ it.k, it.l, it.t, it.r, it.b, it.s, it.col, it.fill, it.bold, l5::FS_BOX, 2 }); } }
    return B;
}
static std::vector<l5::Day> rows(const std::vector<std::string>& R) {
    std::vector<l5::Day> d; for (const std::string& r : R) { std::vector<std::string> fs; std::stringstream ss(r); std::string x; while (std::getline(ss, x, ',')) fs.push_back(x); l5::Day q; if (l5::parseRow(fs, q)) d.push_back(q); } return d; }
static hl::SwCell sw(const char* n, int p, int r) { hl::SwCell c; c.name = n; c.pct = p; c.rnd = r; return c; }
static stp::Lvl lvl(const char* n) { stp::Lvl x; x.name = n; return x; }
static const int NS = 6;
static Scene scene(int k) {
    Scene S; hl::View& v = S.v; v.has = true;
    // 0 = his ES screenshot (Thu 12-24, 11:30 CT)
    v.side = 1; v.firstFinal = true; v.secondFinal = false; v.lodMod = 513; v.hodMod = 690; v.gapMed = 240;
    v.E[hl::K_1ST].s = "8:33 - 9:03"; v.E[hl::K_1ST].col = hsb::C_TXT; v.E[hl::K_1ST].s3 = "67%"; v.E[hl::K_1ST].col3 = hsb::C_TXT;
    v.A[hl::K_1ST].s = "8:33"; v.A[hl::K_1ST].col = hl::C_GREEN; v.A[hl::K_1ST].s2 = "LOD"; v.A[hl::K_1ST].col2 = hl::C_GREEN;
    v.A[hl::K_2ND].s = "HOD so far 11:30"; v.A[hl::K_2ND].col = hl::C_GREEN; v.A[hl::K_2ND].lv = { hl::LvSeg{ "ONH", hsb::C_TXT }, hl::LvSeg{ "G2", hsb::C_TXT } };
    v.tm2Ok = true; v.tm2Open = 510; { const int c[6] = { 0, 62, 78, 87, 94, 6 }; for (int i = 0; i < 6; i++) v.tm2Cum[i] = c[i]; }
    v.secOk = true; v.secOpen = 510; v.secK = 4; { const int m[4] = { 210, 270, 330, 360 }, p[4] = { 37, 53, 63, 74 }; for (int i = 0; i < 4; i++) { v.secMin[i] = m[i]; v.secPct[i] = p[i]; } } v.secLast = 26;
    v.sxHi = { sw("PHH", 43, 36), sw("ON3", 38, 36), sw("PDH", 15, 15), sw("PFH", 13, 13), sw("DPoc", 23, 19), sw("VAH", 19, 18) };
    v.sxLo = { sw("PHL", 36, 34), sw("ON3", 30, 30), sw("PDL", 7, 9), sw("PFL", 5, 7), sw("DPoc", 28, 18), sw("VAL", 8, 11) };
    S.d = rows({ "L5,2026-12-23,LOD,900,PFH,513,LonLO", "L5,2026-12-22,LOD,900,-,693,ONL", "L5,2026-12-21,HOD,513,ONH,675,LonLO", "L5,2026-12-18,LOD,690,-,516,DPoc", "L5,2026-12-17,LOD,900,-,513,-" });
    S.so.ok = true; S.so.restDn = { lvl("LLO"), lvl("ONL") }; S.so.runHi = { lvl("ONH"), lvl("PhrH") }; S.so.runLo = { lvl("PhrL") };
    if (k == 1) {   // GC 12-18: the HOD first, both called in, 3 times in the 2nd row
        v.side = 2; v.secondFinal = true; v.hodMod = 446; v.lodMod = 726; v.gapMed = 135; v.E[hl::K_1ST].s = "7:24 - 8:12"; v.A[hl::K_1ST].s = "7:26"; v.A[hl::K_1ST].s2 = "HOD"; v.A[hl::K_2ND].s = "12:06"; v.A[hl::K_2ND].s2 = "LOD"; v.A[hl::K_2ND].lv.clear();
        v.tm2Open = 440; v.secOpen = 440; v.secK = 2; v.secMin[1] = 280; v.secPct[0] = 57; v.secPct[1] = 82; v.secLast = 18;
        S.d = rows({ "L5,2026-12-18,LOD,726,PhrH,546,-", "L5,2026-12-17,LOD,747,-,549,LonLO", "L5,2026-12-16,HOD,513,-,639,-", "L5,2026-12-15,LOD,723,VAH,483,-", "L5,2026-12-14,HOD,477,-,681,-", "L5,2026-12-11,HOD,453,PhrH,558,-" }); }
    if (k == 2) { v.sxHi.clear(); v.sxLo.clear(); S.so = stp::Out(); }                    // no swept table, no Stops column
    if (k == 3) { v = hl::View(); S.d.resize(2); }                                        // an empty view ("-" / "?" cells), 2 days
    if (k == 4) S.d.clear();                                                             // no last days rows (or Show last 5 days off)
    if (k == 5) { S.d = rows({ "L5,2026-12-23,LOD,753,PhrH,693,AsiaLO", "L5,2026-12-22,LOD,752,DPoc,691,PhrL", "L5,2026-12-21,HOD,711,AsiaHI,675,DPoc", "L5,2026-12-18,LOD,690,LonHI,716,ONL", "L5,2026-12-17,LOD,900,VAH,713,VAL" });   // the widest cells
        S.so.restUp = { lvl("PDH"), lvl("PFH"), lvl("PWH") }; S.so.restDn = { lvl("PDL"), lvl("PFL"), lvl("PWL") }; S.so.runHi = { lvl("ONH"), lvl("LHI"), lvl("AHI") }; }
    return S;
}
// the box cut at its dividers: section name -> its items, relative to the section's left divider (or the box's left edge) and the box's top
struct Sec { std::string name; int l, r; std::multiset<std::string> items; };
static std::vector<Sec> sections(const Box& B) {
    std::vector<int> x = { B.l }; for (const It& i : B.v) if (i.src == 0 && i.k == 2 && i.l == i.r && i.t == B.t + 4 && i.b == B.b - 4) x.push_back(i.l);
    std::sort(x.begin(), x.end()); x.push_back(B.r);
    std::vector<Sec> o;
    for (size_t q = 0; q + 1 < x.size(); q++) { Sec s; s.l = x[q]; s.r = x[q + 1]; s.name = "?";
        for (const It& i : B.v) { if (i.src == 0 && i.k == 0) continue; if (i.src == 0 && i.k == 2 && i.l == i.r && i.t == B.t + 4 && i.b == B.b - 4) continue;
            const int m = (i.l + i.r) / 2; if (m < s.l || m >= s.r) continue;
            if (i.src == 1) s.name = "STOPS";
            else if (i.src == 2) s.name = "DAYS";
            else if (i.s == "Exp.") s.name = "EXP";
            else if (i.s == "Hod / Lod Times") s.name = "TIMES";
            char b[200]; std::snprintf(b, sizeof b, "%d|%d,%d,%d,%d|%06X|%06X|%d|%d|%s", i.k, i.l - s.l, i.t - B.t, i.r - s.l, i.b - B.t, i.col, i.fill, (int)i.bold, i.fs, i.s.c_str()); s.items.insert(b); }
        o.push_back(s); }
    return o; }
static std::string order(const Box& B) { std::string o; if (!B.ok) return "none"; for (const Sec& s : sections(B)) o += (o.empty() ? "" : " | ") + s.name; return o; }
static std::string shown(const Box& B) { std::set<std::string> n; if (!B.ok) return "none"; for (const Sec& s : sections(B)) n.insert(s.name); std::string o; for (const std::string& x : n) o += (o.empty() ? "" : "+") + x; return o; }
static const int PL = 7, W0 = 200, W1 = 1700, STEP = 5;
// one line per width with the box's state, and the sections' items at the first width of each state
static std::string goldenText() {
    std::string o;
    for (int k = 0; k < NS; k++) { const Scene S = scene(k); std::string last;
        for (int w = W0; w <= W1; w += STEP) { const Box B = host(S, PL, PL + w, 600);
            const std::string st = B.ok ? shown(B) + " " + std::to_string(B.r - B.l) + "x" + std::to_string(B.b - B.t) + " days " + std::to_string(B.nDays) : "none";
            if (st == last) continue;
            last = st; o += "S " + std::to_string(k) + " " + std::to_string(w) + " " + st + "\n";
            if (B.ok) { std::map<std::string, Sec> m; for (const Sec& s : sections(B)) m[s.name] = s;
                for (const auto& e : m) { o += "SEC " + e.first + " " + std::to_string(e.second.r - e.second.l) + "\n"; for (const std::string& i : e.second.items) o += "  " + i + "\n"; } } } }
    return o; }

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "golden")) { std::fputs(goldenText().c_str(), stdout); return 0; }
    if (argc > 3 && !std::strcmp(argv[1], "dump")) { const Box B = host(scene(std::atoi(argv[2])), 0, std::atoi(argv[3]), 125); std::printf("BOX %d %d %d %d\n", B.l, B.t, B.r, B.b);
        for (const It& i : B.v) std::printf("%d\t%d\t%d\t%d\t%d\t%06X\t%06X\t%d\t%d\t%d\t%s\n", i.k, i.l, i.t, i.r, i.b, i.col, i.fill, (int)i.bold, i.fs, i.src, i.s.c_str());
        return 0; }
    C(std::string(hl::HL_VERSION) == "2.71.0" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "lsHodLod 2.70.6 = the settings version");
    // [1] the order, on his ES chart
    { const Box B = host(scene(0), PL, PL + 1600, 600); C(order(B) == "STOPS | EXP | DAYS | TIMES", "the order: " + order(B));
      C(B.nDays == 5, "5 days"); }
    { const Box B = host(scene(2), PL, PL + 1600, 600); C(order(B) == "EXP | DAYS | TIMES", "no Stops column: " + order(B)); }
    { const Box B = host(scene(4), PL, PL + 1600, 600); C(order(B) == "STOPS | EXP | TIMES", "no last days: " + order(B)); }
    // [2] every width: inside the pane, inside the box, no text on another or on a divider, every section whole
    std::map<std::string, int> seen;
    for (int k = 0; k < NS; k++) { const Scene S = scene(k);
        for (int w = W0; w <= W1; w += 1) { const Box B = host(S, PL, PL + w, 600); const std::string at = "scene " + std::to_string(k) + ", pane " + std::to_string(w) + " px: "; seen[order(B)]++;
            if (!B.ok) continue;
            bool in = B.l == PL && B.r <= PL + w - 4 && B.b == 600; std::string bad;
            for (const It& i : B.v) if ((std::min)(i.l, i.r) < B.l || (std::max)(i.l, i.r) > B.r || (std::min)(i.t, i.b) < B.t || (std::max)(i.t, i.b) > B.b) bad = i.s.empty() ? "a line / box" : i.s;
            C(in && bad.empty(), at + "inside (" + bad + ")");
            const std::vector<Sec> sc = sections(B); bad.clear();
            for (const It& i : B.v) { if (i.k != 1 && !(i.k == 0 && i.src == 2)) continue; bool whole = false; for (const Sec& s : sc) if (i.l >= s.l + 4 && i.r <= s.r - 4) whole = true; if (!whole) bad = i.s; }   // 4 px or more off a divider / the frame
            C(bad.empty(), at + "a text or a time box on a divider: " + bad);
            for (size_t a = 0; a < B.v.size() && bad.empty(); a++) for (size_t b = a + 1; b < B.v.size(); b++) { const It& x = B.v[a]; const It& y = B.v[b];
                if (x.k == 1 && y.k == 1 && x.l < y.r && y.l < x.r && x.t < y.b && y.t < x.b) { bad = x.s + " / " + y.s; break; } }
            C(bad.empty(), at + "texts overlap: " + bad);
            const std::string o = order(B); C(o.find('?') == std::string::npos && (!has(o, "DAYS") || has(o, "EXP | DAYS | TIMES")) && has(o, "EXP"), at + "order " + o); } }
    for (const auto& e : seen) std::printf("  %5d widths: %s\n", e.second, e.first.c_str());
    C(seen["STOPS | EXP | DAYS | TIMES"] && seen["STOPS | EXP | TIMES"] && seen["EXP | TIMES"] && seen["none"], "narrower and narrower: first the last days leave the box, then the Stops column, then the box");
    // [3] against 2.70.5: at every width the same sections, box size and days; in each section the same items (text, colour, fill, bold, size, place in the section)
    { std::string g = rd("golden_2706.txt"); g.erase(std::remove(g.begin(), g.end(), '\r'), g.end()); C(g.size() > 5000 && goldenText() == g, "the same sections, sizes and items as 2.70.5 at every width (only the order differs)"); }
    // [4] a box the host moves takes the column with it (daysX is an offset)
    { const Scene S = scene(0); auto M = [](const std::string& s, bool b) { return measureLib(s, 10, b); };
      const hsb::Draw a = hsb::layout(S.v, M, 900, 600, 0, 3000, 100, 0, false, true, 220), b = hsb::layout(S.v, M, 0, 600, 0, 3000, 100, 0, false, true, 220), n = hsb::layout(S.v, M, 0, 600, 0, 3000, 100, 0, false, true);
#ifndef BEFORE
      C(a.ok && b.ok && a.l != b.l && a.daysX == b.daysX && a.daysX > 100 && n.daysX == -1, "daysX is from the box's left edge; -1 without the column");
#endif
      C(a.r - a.l == n.r - n.l + 220, "wider by the column"); }
    // [5] the host
    { const std::string h = rd("../HodLod.cpp"), g = rd("../HodLodSettings.h");
      C(has(h, "const int xD = HB.l + HB.daysX + (adLaid ? adW + 1 : 0); const l5::Draw P5 = l5::layoutBox(S->sw.l5, meas9, xD, HB.t, HB.b, xD + l5W - 1);") && !has(h, "HB.r - l5W + 1"), "the host draws the column at daysX");
      C(has(h, "if (!adLaid) HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true, l5W);") && has(h, "l5Laid = HB.ok && l5W > 0;")
        && has(h, "if (!HB.ok && l5W > 0) { HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true); l5NoRoom = \"no room in the box\"; }")
        && has(h, "if (!HB.ok && extraW > 0) { HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox);"), "what leaves a narrow box first is as before: the last days (to the panel), then the Stops column");
      C(has(h, "p->setVersion(\"2.71.0\")") && has(g, "PLUGIN_VERSION = \"2.71.0\""), "setVersion 2.71.0"); }
    std::printf("t_hl2706 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f);
    return f ? 1 : 0;
}
