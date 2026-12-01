// t_hl2590.cpp -- lsHodLod 2.59.0 (Rassul 2026-12-01 09:16-09:19 CT, HodLod-Gap-Mockup.html, "build"): the GAPAVG row read; the box shows
// "2nd \xB7 21m so far" (today's HOD <-> LOD time) and "Avg Time Gap: 4h 6m" centred on the extreme-in-by line.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2590.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodSweeps.h"
#include <cstdio>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static bool has(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
static int M(const std::string& s, bool b) { return (int)s.size() * 6 + (b ? (int)s.size() : 0); }
int main() {
    C(std::string(hl::HL_VERSION) == "2.59.0" && std::string(hlset::PLUGIN_VERSION) == "2.59.0" && std::string(hsw::VERSION) >= "1.5.0", "versions");
    const std::string txt = "VERSION,1\nMARKET,ES\nROW,HI,PHH,41,47,116\nROW,LO,PHL,36,49,135\nGAPAVG,246,348\n";
    const hsw::File F = hsw::parse(txt, "ES");
    C(F.ok && F.gapAvg == 246 && F.gapN == 348, "GAPAVG read");
    C(hsw::parse("VERSION,1\nMARKET,ES\nROW,HI,PHH,41,47,116\nGAPAVG,x,3\n", "ES").gapAvg == -1 && hsw::parse("VERSION,1\nMARKET,ES\nROW,HI,PHH,41,47,116\nGAPAVG,2000,3\n", "ES").gapAvg == -1, "bad GAPAVG ignored");
    hl::View v; v.gapAvg = 246; v.side = 1; v.lodMod = 519; v.hodMod = 540; v.secondFinal = false;
    for (const hl::SwCell& c : std::vector<hl::SwCell>()) (void)c;
    const hsb::Draw D = hsb::layout(v, M, 600, 900, 0, 1400);
    C(D.ok, "drawn");
    C(has(D.text, "Avg Time Gap: 4h 6m ; 2nd \xB7 21m so far"), "today's 21m so far + the average: " + D.text.substr(0, 60));
    int yAvg = -1, yLab = -1, xAvg = -1, xLab = -1, wLab = 0; for (const auto& it : D.items) { if (it.k == 1 && it.s == "Avg Time Gap: 4h 6m") { yAvg = it.t; xAvg = it.l; } if (it.k == 1 && it.s == "extreme in by \xB7 % of days") { yLab = it.t; xLab = it.l; wLab = it.r - it.l; } }
    C(yAvg >= 0 && yAvg == yLab && xAvg > xLab + wLab, "on the extreme-in-by line, right of its label");
    v.secondFinal = true; C(has(hsb::layout(v, M, 600, 900, 0, 1400).text, "2nd \xB7 21m ;"), "no 'so far' after the close");
    v.gapAvg = -1; v.side = 0; const hsb::Draw E = hsb::layout(v, M, 600, 900, 0, 1400); C(E.ok && !has(E.text, "Avg Time Gap") && has(E.text, "2nd ; Exp"), "no row / no 1st yet: nothing added");
    std::printf("t_hl2590: %d pass, %d fail\n", ok, f);
    return f ? 1 : 0;
}
