// t_hl2600.cpp -- lsHodLod 2.60.0 (Rassul 2026-12-04 "update the indicator to have options for hod lod box and the last 7, both which are
// unselected by defaults ... then i will be able to see the levels line and the levels that have stops or are swept"): two settings, both off;
// a saved file written before 2.60.0 (no keys) reads them OFF without opening the dialog; the Level line, the Stops / Swept chips stay.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2600.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
static bool has(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
int main() {
    using namespace hlset;
    const ss::Spec& S = spec();
    C(std::string(hl::HL_VERSION) >= "2.60.0" && std::string(PLUGIN_VERSION) == hl::HL_VERSION && S.paramVersion == 9, "versions 2.60.0, parameter version 9");
    C(ss::find(S, "show_box") == K_SHOW_BOX && ss::find(S, "show_last7") == K_SHOW_LAST7, "the two rows at their keys");
    for (int m = 0; m < ss::M_N; ++m) { const ss::Values D = ss::defaults(S, m); C(D.b(K_SHOW_BOX) && D.b(K_SHOW_LAST7), std::string("(2.64.0) defaults ON ") + ss::MARKETS[m]); }
    {   // his saved ES file from 2.59.x (no new keys): both off, the old values kept
        ss::Values V; const std::string old = "SPEC1|HodLod|2.59.2|ES\nposition=7\nshow_table=1\nshow_pre=0\npre_min=20\n";
        C(ss::parse(S, ss::M_ES, old, V) && V.b(K_SHOW_BOX) && V.b(K_SHOW_LAST7) && !V.b(K_SHOW_PRE) && V.i(K_PRE_MIN) == 20, "old file: both ON (2.64.0 defaults), the rest kept");
        ss::Values W; C(ss::parse(S, ss::M_ES, old + "show_box=1\nshow_last7=1\n", W) && W.b(K_SHOW_BOX) && W.b(K_SHOW_LAST7), "checked = on");
        ss::Values G; C(ss::parse(S, ss::M_ES, old + "show_box=7\nshow_last7=x\n", G) && G.b(K_SHOW_BOX) && G.b(K_SHOW_LAST7), "garbage = the default (2.64.0: on)");
    }
    const std::string src = rd("../HodLod.cpp");
    C(has(src, std::string("p->setVersion(\"") + hl::HL_VERSION + "\")"), "setVersion literal");
    C(has(src, "P.showBox = V.b(K_SHOW_BOX); P.showLast7 = V.b(K_SHOW_LAST7);"), "read every draw from the chart's settings");
    C(has(src, "if (!PL.showBox) S->hbWhy = \"off") && has(src, "const bool l5Panel = PL.showLast7 && !S->l5In;") && has(src, "const l5::Draw P = l5Panel ? l5::layout(")   /* (2.69.0) the panel only when the last 5 are not in the box */, "box and last 7 gated");
    // the Level line and the chips are not gated: they only use stOut (computed before the box) and the box rectangle when it exists
    const size_t a = src.find("const stp::Out SO = stp::compute("), b = src.find("if (!PL.showBox) S->hbWhy");
    C(a != std::string::npos && b != std::string::npos && a < b, "Stops computed before the box gate (the chips / Now line tags stay)");
    C(has(src, "const int anchorB = HB.ok ? HB.t : botY;") && has(src, "int botY = (int)pane.bottom;"), "no box = the Level line on the pane's bottom edge (2.61.0: or on the Cob box)");
    C(has(src, "bb::key(\"LRA_CBB_\"") && has(src, "botY = rc.t - 1;") && has(src, "HB = hsb::layout(S->view, meas, cxC, botY, (int)pb.l, rBox, extraW, stH, false, true") /* (2.64.0) centred, Stops column at the left */, "(2.61.0) the Cob box lifts the box and the Level line");
    std::printf("%d passed, %d failed\n", ok, f); return f ? 1 : 0;
}
