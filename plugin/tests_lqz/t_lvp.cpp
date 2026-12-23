// t_lvp.cpp - LevelsProfLogic 1.0.0 (Limit Profile 2.98.0): the Levels Profile (the Options Profile mirrored, with the key levels).
// Fixture: the real ES dealer file of 2026-12-21 cut at 2:36 PM (MenthorQ grid 2:33 PM) behind the approved mockup levels-profile-step2.html.
#include "../LevelsProfLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <limits>
static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) ++pass; else { ++fail; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, m); } } while (0)
static kol::Grid load(const char* p) { std::ifstream f(p); std::string l; kol::Parser P; while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); P.line(l); } return P.finish(); }
static int tw(const std::string& s, int pt, bool) { return (int)std::lround(s.size() * pt * 1.33 * 0.58); }
static const double LO = 7378, HI = 7425;
static int yOf(double p) { return (int)std::lround(30 + (HI - p) / (HI - LO) * 680); }
static const lvp::Item* textAt(const lvp::Out& o, const std::string& s, int y, int tol = 9) {
    for (const lvp::Item& it : o.items) { if (it.k == 1 && it.s == s && std::abs(it.t - y) <= tol) return &it; }
    return nullptr; }
static int countText(const lvp::Out& o, const std::string& s) { int c = 0; for (const lvp::Item& it : o.items) if (it.k == 1 && it.s == s) ++c; return c; }

int main() {
    const kol::Grid G = load("lvp_es_1436.csv");
    CHECK(G.ok(), "the 2:36 PM ES grid parses");
    const double last = 7410.5, off = 0;
    // the shown key-level rows (names as the Limit Profile compacts them), and KeyOptLogic's PS / CR for the key ones
    struct L0 { const char* name; double px; bool key; };
    const L0 L0s[] = { { "PFH+", 7383.75, true }, { "LonLO", 7391.0, true }, { "CR+", 7400.0, false }, { "AsiaHI", 7402.5, true }, { "PHL", 7404.5, true },
                       { "G2", 7410.0, false }, { "Open", 7412.75, true }, { "PHH", 7417.25, true }, { "ONH+", 7418.0, true } };
    std::vector<double> kp; for (const L0& x : L0s) kp.push_back(x.key ? x.px - off : std::nan(""));
    const kol::Walls wa = kol::walls(G, kp, last - off);
    std::vector<lvp::Lvl> lv;
    for (size_t i = 0; i < sizeof L0s / sizeof L0s[0]; ++i) { lvp::Lvl x; x.name = L0s[i].name; x.px = L0s[i].px;
        if (wa.ps.level == (long)i) { x.chip = true; x.chipK = wa.ps.c.k; } if (wa.cr.level == (long)i) { x.chip = true; x.chipK = wa.cr.c.k; } lv.push_back(x); }
    lvp::In in; in.G = &G; in.off = off; in.last = last; in.L = 1000; in.R = 1250; in.top = 3; in.bot = 736; in.fs = 10; in.kf = 9; in.bh = 16; in.gridTime = "2:33 PM";
    in.ps = wa.ps.c; in.cr = wa.cr.c; in.psName = wa.ps.level >= 0 ? L0s[wa.ps.level].name : ""; in.crName = wa.cr.level >= 0 ? L0s[wa.cr.level].name : "";
    std::printf("  PS %s %s %s | CR %s %s %s\n", kol::strikeText(in.ps.k).c_str(), kol::ratioText(in.ps).c_str(), in.psName.c_str(), kol::strikeText(in.cr.k).c_str(), kol::ratioText(in.cr).c_str(), in.crName.c_str());
    const lvp::Out o = lvp::layout(in, lv, yOf, tw);
    CHECK(o.ok && o.why == "ok", "laid out");
    CHECK(textAt(o, "Levels", 12) && textAt(o, "MenthorQ 2:33 PM", 29), "header: Levels + the grid time");
    CHECK(o.rows == 9, "rows: the strikes 7380 .. 7420 (7425 sits on the header)");
    CHECK(o.gap == 72, "rows 72 px apart");
    // amounts: puts at / below price, calls above
    CHECK(textAt(o, "32k", yOf(7400)) && textAt(o, "32k", yOf(7400))->col == lvp::C_PUT, "7400: puts 31.6k (OI 22,818 + today 8,827), green, \"32k\" beside mV,OI");
    {   double pI = 0, cI = 0; for (size_t q = 0; q < G.k.size(); ++q) if (std::fabs(G.k[q] - 7410) < 1e-6) { pI = G.oiP[q] + G.put[q]; cI = G.oiC[q] + G.vol[q] - G.put[q]; }
        const std::string ct = lvp::amountText(cI); CHECK(pI < cI && !textAt(o, "7,007", yOf(7410)) && textAt(o, ct.c_str(), yOf(7410)) && textAt(o, ct.c_str(), yOf(7410))->col == lvp::C_CALL, "7410 (under 7410.50): the longer bar is the calls (1.1.2)"); }
    CHECK(textAt(o, "6,918", yOf(7415)) && textAt(o, "6,918", yOf(7415))->col == lvp::C_CALL, "7415: calls 6,918, red");
    CHECK(textAt(o, "8.1k", yOf(7420)) && !textAt(o, "8,146", yOf(7420)), "7420: calls 8,146, short beside the wide mV,OI (1.1.1)");
    // PS / CR: every qualifying key level (his pick) vs the strikes NEAR price (KeyOptLogic 1.1.0, his 18:01 pick): only the 7400 wall
    CHECK(o.ps == 1 && o.cr == 0, "one PS (AsiaHI), no CR: the other levels sit on ordinary strikes (1.0-1.3x near price)");
    CHECK(textAt(o, "PS", yOf(7400)) && textAt(o, "5.0x", yOf(7400) + 16, 2), "AsiaHI's PS 5.0x on 7400 (31.6k v the average strike near price), the ratio under the badge");
    CHECK(!textAt(o, "CR", yOf(7420)) && countText(o, "CR") == 0, "no CR badge (ONH's 7420 calls 1.2x the calls near price)");
    CHECK(countText(o, "V>OI") == 0 && o.voi == 0, "(2026-12-22 15:58) no V>OI tag");
    {   lvp::In b = in; b.R = b.L + 280; const lvp::Out q = lvp::layout(b, lv, yOf, tw);
        CHECK(textAt(q, "PS AsiaHI 7400 5.0x \xB7 10.50 pts", 45, 3), "(1.1.0) the read on top names the PS: its key level, strike, ratio, distance");
        CHECK(textAt(o, "PS AsiaHI 5.0x \xB7 10.50 pts", 45, 3), "(1.1.0) ... a line too long for the column drops the strike, never the level or the ratio");
        b.ps.vol = b.ps.oi + 1; const lvp::Out v = lvp::layout(b, lv, yOf, tw); CHECK(v.voi == 1 && countText(v, "V>OI") == 0, "today beats the open interest at the PS: counted for the status file, not drawn"); }
    CHECK(textAt(o, "CR 7450 3.0x \xB7 39.50 pts", 64, 3) && textAt(o, "CR 7450 3.0x \xB7 39.50 pts", 64, 3)->col == lvp::C_CALL && countText(o, "CR") == 0, "(1.1.0) ... and the CR, although 7450 is off screen (no badge) and no key level is near it");
    {   int mv = 0, mo = 0, mg = 0; for (const lvp::Item& it : o.items) if (it.k == 1) { mv += it.s == "mV" || it.s == "mV,OI"; mo += it.s == "mOI" || it.s == "mV,OI"; mg += it.s == "mG"; }
        CHECK(mv == 2 && o.mv == 2 && mo == 2 && mg == 1 && o.mg == 1, "one mV and one mOI a side (puts below, calls above), one mG");
        kol::Grid g0 = G; g0.gex.clear(); lvp::In b = in; b.G = &g0; const lvp::Out q = lvp::layout(b, lv, yOf, tw); CHECK(q.ok && q.mg == 0 && countText(q, "mG") == 0, "no gamma row in the file: no mG"); }
    {   kol::Grid gg = G; gg.gex.assign(gg.k.size(), 1000); size_t at = 0; for (size_t i = 0; i < gg.k.size(); ++i) if (std::fabs(gg.k[i] - 7415) < 1e-9) at = i; gg.gex[at] = -9e6; gg.gex[0] = 5e9;
        lvp::In b = in; b.G = &gg; const lvp::Out q = lvp::layout(b, lv, yOf, tw); int mg = 0; for (const lvp::Item& it : q.items) mg += it.k == 1 && it.s == "mG";
        CHECK(mg == 1 && q.mg == 1 && textAt(q, "mG", yOf(7415), 8), "mG: the biggest net gamma on screen, either sign (a bigger one off screen is not tagged)");
        gg.gex.pop_back(); const lvp::Out q2 = lvp::layout(b, lv, yOf, tw); CHECK(q2.ok && q2.mg == 0, "a gamma row of the wrong length: no mG"); }
    CHECK((textAt(o, "mOI", yOf(7400), 8) || textAt(o, "mV,OI", yOf(7400), 8)) && o.moi == 2, "mOI: 7400 (puts, 22,818 OI) and the biggest call OI above price");
    // names: the PS owner first on its row, every level on a row, no overlap, inside the names area
    std::map<std::string, lvp::Pos> P; for (size_t i = 0; i < lv.size(); ++i) P[lv[i].name] = o.pos[i];
    CHECK(P["AsiaHI"].on && P["CR+"].on && P["AsiaHI"].y == yOf(7400) && P["AsiaHI"].x < P["CR+"].x, "7400 row: AsiaHI (the PS owner) then CR+");
    CHECK(P["PHH"].on && P["Open"].on && P["Open"].y == yOf(7415) && P["PHH"].y == yOf(7415), "7415 row: Open and PHH (both 2.25 from it)");
    CHECK(P["PHH"].x < P["Open"].x, "no owner: equally near, the higher first");
    CHECK(P["G2"].y == yOf(7410) && P["PHL"].y == yOf(7405) && P["LonLO"].y == yOf(7390) && P["ONH+"].y == yOf(7420) && P["PFH+"].y == yOf(7385), "each level on its nearest strike row (no PS / CR strike now)");
    CHECK(P["AsiaHI"].x < P["CR+"].x && P["CR+"].tickX == in.L + 4, "a key level before a gamma outline; every tick ends at the row's first badge");
    bool allOn = true, inside = true, overl = false;
    for (size_t i = 0; i < lv.size(); ++i) { const lvp::Pos& a = o.pos[i]; if (!a.on) allOn = false; if (a.x < in.L + 4 || a.x + a.w > in.L + 100 - 4) inside = false;
        for (size_t j = i + 1; j < lv.size(); ++j) { const lvp::Pos& b = o.pos[j]; if (a.on && b.on && std::abs(a.y - b.y) < in.bh && a.x < b.x + b.w && b.x < a.x + a.w) overl = true; } }
    CHECK(allOn && inside && !overl && o.hidden == 0 && o.moved == 0, "all 9 names shown, inside the names area, none overlapping");
    // geometry: bars anchored at R - 6 pointing left, never past the amount; everything inside the column
    int maxBar = 0; bool barsRight = true, inCol = true;
    for (const lvp::Item& it : o.items) { if (it.k == 0 && it.fill != lvp::C_PUT && it.fill != lvp::C_CALL && it.fill != lvp::C_PUT_OI && it.fill != lvp::C_CALL_OI) continue;
        if (it.k == 0 && it.t > 60) { if (it.r > in.R - 6) barsRight = false; if (it.r == in.R - 6) maxBar = std::max(maxBar, it.r - it.l); }
        if (it.k == 0 && (it.l < in.L || it.r > in.R)) inCol = false; }
    CHECK(barsRight && inCol, "bars end at the right edge - 6, nothing outside the column");
    {   int sumC = 0, sumP = 0; for (const lvp::Item& it : o.items) if (it.k == 0 && it.t > 60 && std::abs(it.b - (yOf(7400) - 1)) <= 1) sumC += it.r - it.l;
        for (const lvp::Item& it : o.items) if (it.k == 0 && it.t > 60 && std::abs(it.t - (yOf(7400) + 1)) <= 1) sumP += it.r - it.l;
        CHECK(sumP >= 41 && sumP <= 42 && sumC >= 39 && sumC <= 42, "7400: the puts bar is the full scale (31.6k), calls 30.6k a little shorter"); }
    {   bool okOrder = true; for (const lvp::Item& it : o.items) if (it.k == 0 && it.fill == lvp::C_CALL && it.t > 60 && it.b - it.t <= lvp::BAR_H) { bool hasOi = false;
            for (const lvp::Item& d : o.items) if (d.k == 0 && d.fill == lvp::C_CALL_OI && d.t == it.t && d.l == it.r) hasOi = true;
            if (it.r - it.l > 0 && !hasOi && it.r != in.R - 6) okOrder = false; }
        CHECK(okOrder, "today's part (bright) sits at the tip, left of the open-interest base"); }
    // determinism
    {   const lvp::Out o2 = lvp::layout(in, lv, yOf, tw); bool same = o2.items.size() == o.items.size();
        for (size_t i = 0; same && i < o.items.size(); ++i) same = o.items[i].l == o2.items[i].l && o.items[i].t == o2.items[i].t && o.items[i].s == o2.items[i].s && o.items[i].r == o2.items[i].r;
        CHECK(same, "same input, same drawing"); }
    // a tie: a level exactly between two strikes goes to the bigger interest on its side
    {   std::vector<lvp::Lvl> t1(1); t1[0].name = "X"; t1[0].px = 7402.5; const lvp::Out q = lvp::layout(in, t1, yOf, tw);
        CHECK(q.pos[0].on && q.pos[0].y == yOf(7400), "7402.50 (puts side): 7400's 31.6k beats 7405's 5,725");
        t1[0].px = 7417.5; const lvp::Out q2 = lvp::layout(in, t1, yOf, tw);
        CHECK(q2.pos[0].on && q2.pos[0].y == yOf(7420), "7417.50 (calls side): 7420's 8,146 beats 7415's 6,918"); }
    // a PS strike off screen -> the nearest row
    {   std::vector<lvp::Lvl> t1(1); t1[0].name = "Y"; t1[0].px = 7381; t1[0].chip = true; t1[0].chipK = 7375;
        lvp::In b = in; b.ps = kol::Chip(); b.ps.on = b.ps.ps = true; b.ps.k = 7375; b.ps.ratio = 3; b.psName = "Y"; b.cr.on = false; const lvp::Out q = lvp::layout(b, t1, yOf, tw);
        CHECK(textAt(q, "PS Y 7375 3.0x \xB7 35.50 pts", 45, 3), "(1.1.0) ... but the read on top still names it");
        CHECK(q.pos[0].on && q.pos[0].y == yOf(7380) && q.ps == 0, "PS strike 7375 not on screen: the name on 7380, no PS badge drawn elsewhere"); }
    // dense rows (zoomed out): no ratio under the badge, one tag, text only on key rows, names moved instead of overlapping
    {   lvp::In d = in; auto yD = [](double p) { return (int)std::lround(30 + (7600 - p) / (7600 - 7200) * 680); };
        std::vector<lvp::Lvl> l2 = lv; const lvp::Out q = lvp::layout(d, l2, yD, tw);
        CHECK(q.ok && q.gap < 14, "zoomed out: rows under 14 px apart");
        CHECK(countText(q, "10.0x") == 0 && q.rowsText < q.rows, "no ratio under the badge; plain rows lose their text");
        bool ov = false; for (size_t i = 0; i < l2.size(); ++i) for (size_t j = i + 1; j < l2.size(); ++j) { const lvp::Pos& a = q.pos[i]; const lvp::Pos& b = q.pos[j];
            if (a.on && b.on && std::abs(a.y - b.y) < d.bh && a.x < b.x + b.w && b.x < a.x + a.w) ov = true; }
        CHECK(!ov && q.moved > 0, "the name badges stack (moved) and never overlap"); }
    // edge-marker rows reserve the band
    {   lvp::In e = in; e.upRows = 1; e.dnRows = 1; const lvp::Out q = lvp::layout(e, lv, yOf, tw);
        CHECK(q.bandTop == o.bandTop + 18 && q.bandBot == in.bot - 18 && q.upY < q.bandTop && q.dnY > q.bandBot, "one marker row each side, under the header lines"); }
    // failures and odd input
    {   lvp::In b = in; b.G = nullptr; CHECK(!lvp::layout(b, lv, yOf, tw).ok, "no grid"); }
    {   kol::Grid e; lvp::In b = in; b.G = &e; CHECK(lvp::layout(b, lv, yOf, tw).why == "no grid", "empty grid"); }
    {   lvp::In b = in; b.R = b.L + 120; const lvp::Out q = lvp::layout(b, lv, yOf, tw); CHECK(!q.ok && q.why == "column too narrow" && q.items.empty(), "a 120 px column: the host keeps the old badges"); }
    {   lvp::In b = in; b.last = std::nan(""); CHECK(lvp::layout(b, lv, yOf, tw).why == "no price", "NaN price"); }
    {   lvp::In b = in; b.off = std::numeric_limits<double>::infinity(); CHECK(lvp::layout(b, lv, yOf, tw).why == "no price", "Inf offset"); }
    {   lvp::In b = in; b.bot = b.top + 60; CHECK(lvp::layout(b, lv, yOf, tw).why == "no room", "a pane with no room under the header"); }
    {   auto yFar = [](double p) { return (int)std::lround(30 + (8000 - p) * 10.0); }; const lvp::Out q = lvp::layout(in, lv, yFar, tw);
        CHECK(!q.ok && q.rows == 0 && q.why == "no strike on screen" && q.items.empty(), "no strike on screen: the host keeps the old badges"); bool any = false; for (const lvp::Pos& p : q.pos) any = any || p.on; CHECK(!any, "no name drawn"); }
    {   std::vector<lvp::Lvl> bad(2); bad[0].name = "N"; bad[0].px = std::nan(""); bad[1].name = "Z"; bad[1].px = 7405;
        const lvp::Out q = lvp::layout(in, bad, yOf, tw); CHECK(!q.pos[0].on && q.pos[1].on, "a NaN level is skipped, the others drawn"); }
    {   kol::Grid z = G; for (double& v : z.oiP) v = 0; for (double& v : z.oiC) v = 0; for (double& v : z.vol) v = 0; for (double& v : z.put) v = 0;
        lvp::In b = in; b.G = &z; const lvp::Out q = lvp::layout(b, lv, yOf, tw); CHECK(q.ok && q.mx == 0 && q.moi == 0, "all-zero grid: no division, no mOI"); }
    {   kol::Grid big = G; for (double& v : big.oiP) v *= 1e7; lvp::In b = in; b.G = &big; const lvp::Out q = lvp::layout(b, lv, yOf, tw);
        bool inC = true; for (const lvp::Item& it : q.items) if (it.k == 0 && (it.l < b.L || it.r > b.R)) inC = false; CHECK(q.ok && inC, "huge open interest: bars stay inside"); }
    {   std::vector<lvp::Lvl> many; for (int i = 0; i < 6; ++i) { lvp::Lvl x; x.name = "LONGNAME" + std::to_string(i); x.px = 7400.5 + 0.1 * i; many.push_back(x); }
        const lvp::Out q = lvp::layout(in, many, yOf, tw); int on = 0, own = 0, plus = 0; for (const lvp::Pos& p : q.pos) { on += p.on; own += p.on && !p.merged; plus += p.plus; }
        CHECK(on == 6 && q.hidden == 0, "(review 1.1) six long names on one row: none dropped");
        CHECK(own >= 1 && own < 6 && plus == 1 && q.namesCut == 6 - own, "the ones that fit as badges, the rest merged into the last one's \"+\"");
        int right = 0; for (const lvp::Pos& p : q.pos) if (p.on && !p.merged) right = std::max(right, p.x + p.w); CHECK(right <= in.L + 100 - 4, "the \"+\" badge stays in the names area"); }
    // (review 1.3) dense rows with a push cap: a name never sits far from its row - it joins the badge above
    {   auto yD = [](double p) { return (int)std::lround(30 + (7600 - p) / (7600 - 7200) * 680); }; lvp::In d = in; d.maxPush = 2 * (in.bh + 1);
        const lvp::Out q = lvp::layout(d, lv, yD, tw); int far = 0, on = 0;
        for (size_t i = 0; i < lv.size(); ++i) { const lvp::Pos& p = q.pos[i]; on += p.on; if (p.on && !p.merged && std::abs(p.y - yD(lv[i].px)) > d.maxPush + 3 * 9) ++far; }
        CHECK(on == (int)lv.size() && q.hidden == 0 && far == 0, "zoomed out with the cap: every level kept, none far from its price"); }
    // (review 1.4) a grid that is not fresh: the profile stays, the dot is amber
    {   lvp::In st = in; st.stale = true; st.ps.on = st.cr.on = false; std::vector<lvp::Lvl> nc = lv; for (lvp::Lvl& x : nc) x.chip = false; const lvp::Out q = lvp::layout(st, nc, yOf, tw);
        bool amber = false; for (const lvp::Item& it : q.items) if (it.k == 0 && it.fill == lvp::C_AMBER && it.t < 40) amber = true;
        CHECK(q.ok && amber && q.ps == 0 && q.rows == o.rows, "stale: amber dot, the rows, no PS / CR"); }
    // (review minors) no zero-width box; the ratio / tags inside the band
    {   bool zero = false, outB = false; for (const lvp::Item& it : o.items) { if (it.k == 0 && it.t > 60 && it.r <= it.l) zero = true; if (it.k == 1 && it.t > o.bandTop - 10 && (it.t + 7 > o.bandBot || it.t - 7 < o.bandTop)) outB = true; }
        CHECK(!zero && !outB, "no zero-width bar; every row text inside the band"); }
    {   lvp::In b = in; b.R = b.L + 210; CHECK(lvp::layout(b, lv, yOf, tw).why == "column too narrow", "(review 1.2) a 210 px column: the old badges"); }
    CHECK(lvp::shortName("PFH/PDH/VAH/PWH", false) == "PFH+" && lvp::shortName("LonLO", true) == "LonLO+" && lvp::shortName("AsiaHI", false) == "AsiaHI", "badge names");
    CHECK(lvp::ratioText(9.95) == "10.0x" && lvp::ratioText(1.449) == "1.4x" && lvp::amountText(31645) == "31.6k" && lvp::amountText(6357) == "6,357", "texts");
    // (1.1.0) both walls on screen: exactly one PS and one CR badge, whatever the key levels; a long name never leaves the column
    {   lvp::In b = in; auto yW = [](double p) { return (int)std::lround(90 + (7455 - p) / 80 * 600); }; const lvp::Out q = lvp::layout(b, lv, yW, tw);
        CHECK(q.ok && q.ps == 1 && q.cr == 1 && countText(q, "PS") == 1 && countText(q, "CR") == 1 && textAt(q, "CR", yW(7450)) && textAt(q, "PS", yW(7400)), "zoomed out to 7450: one PS, one CR");
        const lvp::Out q0 = lvp::layout(b, std::vector<lvp::Lvl>(), yW, tw); CHECK(q0.ps == 1 && q0.cr == 1, "no key levels: still one of each");
        b.psName = "AVERYLONGLEVELNAME+"; const lvp::Out q1 = lvp::layout(b, lv, yW, tw); int wmax = 0; for (const lvp::Item& it : q1.items) if (it.k == 1 && it.align == 0 && it.l == b.L + 6) wmax = std::max(wmax, tw(it.s, it.fs, false));
        CHECK(wmax > 0 && wmax <= b.R - b.L - 12, "a long level name: the read line stays inside the column"); }
    {   kol::Grid gs = G; gs.src = "SPX"; lvp::In b = in; b.G = &gs; const lvp::Out q = lvp::layout(b, lv, yOf, tw);   // (2026-12-22) the SPX chain is named in the header
        CHECK(textAt(q, "SPX 2:33 PM", 29) && !textAt(q, "MenthorQ 2:33 PM", 29) && q.items.size() == o.items.size(), "header: SPX + the grid time"); }
    {   // (2026-12-22 15:46, his screenshot: "153.3k" under "V>OI") SPX amounts never run into the tags, at his column's real text widths
        kol::Grid gs; gs.key = in.G->key; gs.src = "SPX"; const double kk[] = { 7352, 7357, 7362, 7367, 7372, 7377, 7382, 7387, 7392, 7397, 7402 };
        for (double k : kk) { gs.k.push_back(k); gs.put.push_back(k == 7367 ? 258293 : 45941); gs.vol.push_back(k == 7367 ? 434047 : k == 7392 ? 160147 : 91882); gs.oiP.push_back(k == 7367 ? 143613 : 2693); gs.oiC.push_back(k == 7392 ? 82050 : 6519); gs.gex.push_back(k == 7367 ? -4.2e7 : 1e6); }
        auto tws = [](const std::string& t, int, bool) { double w = 0; for (char c : t) w += c == '.' || c == ',' ? 3.5 : c == 'I' ? 4 : c >= '0' && c <= '9' ? 7 : c == 'm' || c == 'M' ? 10 : c == 'O' ? 9 : 8; return (int)std::ceil(w); };
        auto yS = [](double p) { return (int)std::lround(90 + (7404 - p) / 56 * 620); };
        lvp::In b = in; b.G = &gs; b.off = 0; b.last = 7390; b.head.clear(); const kol::Walls w = kol::walls(gs, {}, 7390); b.ps = w.ps.c; b.cr = w.cr.c;
        const lvp::Out q = lvp::layout(b, std::vector<lvp::Lvl>(), yS, tws); int amts = 0, bad = 0; bool shortK = false;
        for (const lvp::Item& a : q.items) if (a.k == 1 && a.align == 1) { ++amts; if (a.s == "46k") shortK = true;
            for (const lvp::Item& t : q.items) if (t.k == 1 && t.align == 0 && (t.s == "mV" || t.s == "mV,OI" || t.s == "mOI" || t.s == "mG") && std::abs(t.t - a.t) < 14 && t.l + tws(t.s, 10, false) + 3 > a.l - tws(a.s, 10, false)) ++bad; }
        CHECK(q.ok && amts == 11 && q.mv == 2 && q.mg == 1 && q.moi == 2 && bad == 0, "no amount touches a tag"); (void)shortK; }
    std::printf("t_lvp: %d pass, %d fail\n", pass, fail);
    return fail ? 1 : 0;
}
