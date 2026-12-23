// t_hl2702.cpp -- lsHodLod 2.70.2 (Rassul 2026-12-21 09:41 CT "what is this": the HOD? / LOD? marker's "called 9:03" box sat on the
//   Options profile's header): the left Options column (lsOptionsProfile 2.3.0, LRA_OPC_ on the banner board) is a block the marker
//   keeps off - beside the candle, or no box; the block is only for that call.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2702.cpp -o t && ./t
#include "../HodLodFx.h"
#include "../HodLodSettings.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
int main() {
    C(std::string(hl::HL_VERSION) == "2.70.3" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "lsHodLod 2.70.2 = settings");
    // the 12-21 case: the 7:27 HOD candle at x 195 (just right of the 190 px column), its price near the pane's top
    const hl::Box pane = { 0, 22, 1400, 900 };
    fx2::View V; V.called = true; V.side = 2; V.price = 3665.5; V.prob = 0.76; V.proxy = 510; V.declared = 33;
    auto yOf = [](double p) { return (int)std::lround(60 + (3670 - p) * 12); };   // 3665.5 -> y 114
    hl::Measure M = [](const std::string& s, int, bool) { return (int)s.size() * 6; };
    auto boxOf = [](const hl::Layout& L) { for (const hl::Item& it : L.items) if (it.k == hl::K_RECT) return hl::Box{ it.l, it.t, it.r, it.b }; return hl::Box{ 0, 0, 0, 0 }; };
    const hl::Box col = { 1, 22, 191, 900 };
    {   hl::Layout L; hlfx::marker(L, V, pane, 195, yOf, M); const hl::Box b = boxOf(L);
        C(b.r > b.l && hl::overlap(b, col), "without the column known: the box sits over the column (the screenshot)"); }
    {   hl::Layout L; L.blocks.push_back(col); hlfx::marker(L, V, pane, 195, yOf, M); const hl::Box b = boxOf(L);
        C(b.r > b.l && !hl::overlap(b, col) && b.l > 195, "with the column as a block: the box goes beside the candle, right of the column"); }
    {   hl::Layout L; L.blocks.push_back(hl::Box{ 1, 22, 1399, 900 }); hlfx::marker(L, V, pane, 195, yOf, M); const hl::Box b = boxOf(L);
        C(!(b.r > b.l), "nowhere clear: no box (the header line still carries the call)"); }
    // (review F7) the host's sequence: the column pushed, the marker (which pushes its own box), then only the column erased - the
    // marker's box stays a block for what is placed after it (the prior-day pills)
    {   hl::Layout L; L.blocks.push_back(hl::Box{ 500, 500, 520, 520 }); const size_t nb0 = L.blocks.size(); L.blocks.push_back(col);
        hlfx::marker(L, V, pane, 195, yOf, M); const hl::Box b = boxOf(L);
        if (L.blocks.size() > nb0) L.blocks.erase(L.blocks.begin() + (long)nb0);
        bool kept = false; for (const auto& x : L.blocks) if (x.l == b.l && x.t == b.t && x.r == b.r && x.b == b.b) kept = true;
        C(b.r > b.l && kept && L.blocks.size() == nb0 + 1 && L.blocks[0].l == 500, "the column erased, the marker's own box kept, the earlier block untouched"); }
    // the host: reads LRA_OPC_ for this chart, adds it only for the marker call, takes it off again
    std::ifstream f("../HodLod.cpp", std::ios::binary); std::stringstream ss; ss << f.rdbuf(); const std::string h = ss.str();
    const size_t a = h.find("bb::key(\"LRA_OPC_\", osy, getSecondsPerBar(), ocl)"), m = h.find("hlfx::marker(L, S->fxView, pb, mx, yPx, M);"), r = h.find("if (opc && L.blocks.size() > nb0) L.blocks.erase(L.blocks.begin() + (long)nb0);");
    C(a != std::string::npos && m != std::string::npos && r != std::string::npos && a < m && m < r && h.find("const size_t nb0 = L.blocks.size();") < a, "host: LRA_OPC_ read before the marker, removed after");
    C(h.find("p->setVersion(\"2.70.2\")") != std::string::npos, "setVersion 2.70.2");
    std::printf("t_hl2702: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
