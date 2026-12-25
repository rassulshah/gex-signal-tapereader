// t_hl2680.cpp -- lsHodLod 2.68.0 (Rassul 2026-12-17 15:13 CT 6E screenshot "make sure it is visible because other badges are being displayed on it":
// the LOD pill sat on Price Wave's SR PHL badge): the chips and the HOD / LOD pills keep off Price Wave's SR badges (LRA_SRX_, SrBoard.h 1.0.0)
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2680.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodConfirm.h"
#include "../SrBoard.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
int main() {
    C(std::string(hl::HL_VERSION) == "2.70.7" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION && std::string(srb::VERSION) == "1.1.0", "lsHodLod 2.68.0, SrBoard 1.1.0");
    {   // (SrBoard 1.1.0, Price Wave 2.6.3, Rassul 2026-12-17 CL: the HOD pill on the SR badge - with every session's badges shown, the newest were past
        // the 16 carried) 40 badges posted, newest first: the newest (index 0 here) and the 40th all reach lsHodLod
        std::vector<srb::Rect> M; for (int k = 0; k < 40; ++k) { srb::Rect r; r.l = 1180 - 30 * k; r.t = 300; r.r = r.l + 50; r.b = 330; M.push_back(r); }
        const std::vector<srb::Rect> D = srb::dec(srb::enc(1000, M), 2000);
        C(D.size() == 40 && D.front().l == 1180 && D.back().l == 1180 - 30 * 39, "40 SR badges all carried (was 16)"); }
    // his 6E 8:48 candle: the SR PHL badge right under the low; the LOD pill's first spot is on it, so it steps down under the badge
    const int xExt = 530, yLow = 340; const hcf::Px pane{ 0, 20, 1200, 900 };
    srb::Rect sr; sr.l = 512; sr.t = 344; sr.r = 548; sr.b = 374;   // SR / PHL, 30 px tall
    const std::vector<srb::Rect> R = srb::dec(srb::enc(1000, { sr }), 2000);
    std::vector<hcf::Px> ob; for (const srb::Rect& r : R) ob.push_back(hcf::Px{ r.l - 2, r.t - 2, r.r + 2, r.b + 2 });
    hcf::Px p0, p1;
    C(hcf::pill(xExt, xExt, yLow, false, 32, 14, pane, {}, p0) && p0.t == yLow + 4, "without the SR rectangle: the pill sits right under the low (on the badge)");
    C(hcf::pill(xExt, xExt, yLow, false, 32, 14, pane, ob, p1) && !(p1.l < sr.r && sr.l < p1.r && p1.t < sr.b && sr.t < p1.b), "with it: the pill is clear of the SR badge");
    const std::string h = rd("../HodLod.cpp");
    C(h.find("#include \"SrBoard.h\"") != std::string::npos && h.find("bb::key(srb::PREFIX, csy, getSecondsPerBar(), ccl)") != std::string::npos
          && h.find("for (const srb::Rect& r : srb::dec(sv, cms)) av.push_back(stp::Box{ r.l - 2, r.t - 2, r.r + 2, r.b + 2 });") != std::string::npos, "the host reads LRA_SRX_ into the boxes the chips and pills keep off");
    C(h.find("for (const stp::Box& b : av) ob.push_back(hcf::Px{ b.l, b.t, b.r, b.b });") != std::string::npos, "the pills keep off av");
    C(h.find("p->setVersion(\"2.70.6\")") != std::string::npos, "setVersion 2.68.0");
    std::printf("t_hl2680 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f);
    return f ? 1 : 0;
}
