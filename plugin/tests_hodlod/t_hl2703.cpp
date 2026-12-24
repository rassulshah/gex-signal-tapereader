// t_hl2703.cpp -- lsHodLod 2.70.3 (Rassul 2026-12-21 18:10 CT "move the nearest stop level to the center of the hod lod box"): the Level
//   line (the "PFL stops" chip) is centred on the HOD / LOD box; the 2.64.0 shift to the box's left edge is gone; it stays inside [l, r].
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2703.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "NowLevels.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream f(p, std::ios::binary); std::stringstream b; b << f.rdbuf(); return b.str(); }
static bool has(const std::string& s, const std::string& k) { return s.find(k) != std::string::npos; }
int main() {
    C(std::string(hl::HL_VERSION) == "2.70.5" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "lsHodLod 2.70.3 = settings");
    const std::string s = rd("../HodLod.cpp");
    C(!s.empty() && has(s, "p->setVersion(\"2.70.3\")"), "setVersion 2.70.3");
    C(!has(s, "int dx = HB.l - D.l;"), "no shift to the box's left edge");
    C(has(s, "D = nowl::layout(nlSegs2, meas, HB.ok ? (HB.l + HB.r) / 2 :"), "laid out on the box's centre");
    // the layout: a chip centred on the box, kept inside [l, r]
    auto meas = [](const std::string& t, bool) { return (int)t.size() * 7; };
    std::vector<nowl::Seg> v; nowl::Seg g; g.s = "\xE2\x86\x93 PFL"; g.chip = true; g.tag = "stops"; v.push_back(g);
    { const int boxL = 0, boxR = 986, l = 4, r = 763;   // GC 12-21: box 0..986, the Level line inside [4, 763]
      const nowl::Draw D = nowl::layout(v, meas, (boxL + boxR) / 2, 440, l, r, 10);
      C(D.ok && std::abs((D.l + D.r) / 2 - 493) <= 1 && D.l >= l && D.r <= r && D.b == 440, "GC: centred on the box (493), on its top edge");
      std::printf("GC chip %d..%d (centre %d)\n", D.l, D.r, (D.l + D.r) / 2); }
    { const int l = 4, r = 300;   // a box centre past the Level line's room: it stops at r, never past it
      const nowl::Draw D = nowl::layout(v, meas, 493, 440, l, r, 10);
      C(D.ok && D.r == r && D.l >= l, "box centre past the room: flush with r"); }
    { const nowl::Draw D = nowl::layout(v, meas, 10, 440, 4, 763, 10);
      C(D.ok && D.l == 4, "box centre near the left: flush with l"); }
    std::printf("%d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
