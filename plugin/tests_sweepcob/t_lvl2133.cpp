// t_lvl2133.cpp - Price Wave 2.13.3 (Rassul 2026-12-19 19:37 CT "what would it be for eth cl example and the earlier hg exampel i gave you",
// 19:40 "i'll go with your recommendation"): line 2 of the BO / BD badge names the key level swept at the turn before the break first (brkSwept),
// then the level the candle closed through (brkLevel), then "Swing".
// CL 12/18 9:54 AM BD: the 9:24 high swept R1 / PDH / PFH -> PDH (was Swing); HG 12/18 9:21 AM BO: the 9:09 low swept ONL / LonLO / AsiaLO / PHL -> ONL
// (was Open). Fixtures: hg3m_1211_1218.txt, cl3m_1211_1218.txt (3-minute candles, Dec 11-18).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
static bool sigAt(const std::vector<swc::BrkSig>& BS, const swc::Engine& E, long long t, swc::BrkSig& out) { for (const auto& g : BS) if (E.B[(size_t)g.bar].t == t) { out = g; return true; } return false; }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    chk(std::string(swc::VERSION) == "2.13.8", std::string("Price Wave ") + swc::VERSION);
    chk(swc::BRK_SWEPT, "BRK_SWEPT on");
    // CL Fri 12/18 9:54 AM BD (logic)
    {   const std::vector<swc::Bar> X = bars("cl3m_1211_1218.txt"); chk(X.size() == 2592, "CL fixture " + std::to_string(X.size()));
        swc::Engine E; E.setMarket("CL", 0.01, 180); for (const auto& b : X) E.addBar(b); const swc::Engine D = swc::liveView(E, nullptr);
        swc::BrkSig g; const bool ok = sigAt(swc::brkSignals(E), E, 1797587640LL, g);
        chk(ok && g.dir < 0, "CL 9:54 AM BD found");
        if (ok) { chk(swc::brkLevel(E, g) == "Swing", "CL 9:54 BD: closed through no key level (brkLevel " + swc::brkLevel(E, g) + ")");
            chk(swc::brkSwept(D, g) == "PDH", "CL 9:54 BD: the 9:24 high swept PDH (brkSwept '" + swc::brkSwept(D, g) + "')");
            chk(swc::brkLabel(E, D, g) == "PDH", "CL 9:54 BD: line 2 reads PDH"); } }
    // HG Fri 12/18 9:21 AM BO (logic + drawn)
    const std::vector<swc::Bar> X = bars("hg3m_1211_1218.txt"); chk(X.size() == 2529, "HG fixture " + std::to_string(X.size()));
    swc::Engine E; E.setMarket("HG", 0.0005, 180); for (const auto& b : X) E.addBar(b); const swc::Engine D = swc::liveView(E, nullptr);
    const std::vector<swc::BrkSig> BS = swc::brkSignals(E);
    swc::BrkSig gh; const bool okh = sigAt(BS, E, 1797585660LL, gh); chk(okh && gh.dir > 0, "HG 9:21 AM BO found");
    if (okh) { chk(swc::brkLevel(E, gh) == "Open", "HG 9:21 BO: closed through the Open (brkLevel " + swc::brkLevel(E, gh) + ")");
        chk(swc::brkSwept(D, gh) == "ONL", "HG 9:21 BO: the 9:09 low swept ONL (brkSwept '" + swc::brkSwept(D, gh) + "')");
        chk(swc::brkLabel(E, D, gh) == "ONL", "HG 9:21 BO: line 2 reads ONL (the swept level before the level it closed through)"); }
    {   int nSw = 0, nFb = 0; bool fbOk = true;
        for (const auto& g : BS) { const std::string a = swc::brkSwept(D, g), l = swc::brkLabel(E, D, g); if (!a.empty()) { ++nSw; if (l != a) fbOk = false; } else { ++nFb; if (l != swc::brkLevel(E, g)) fbOk = false; } }
        chk(nSw > 0 && nFb > 0 && fbOk, "every HG BO / BD: the swept level when there is one (" + std::to_string(nSw) + "), else brkLevel (" + std::to_string(nFb) + ")"); }
    // drawn: the host on the HG fixture, the hourly with the BO
    const std::string root = "lvl2133_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host hg; hg.symbol = "HGH7"; hg.root = "HG"; hg.chart = "hg3m"; hg.seconds = 180; hg.tick = 0.0005f; hg.barW = 8; mock::current = &hg;
    for (const auto& b : X) { mock::Bar m; m.time = (unsigned long)b.t; m.open = (float)b.o; m.high = (float)b.h; m.low = (float)b.l; m.close = (float)b.c; m.volume = (unsigned long)b.v; hg.bars.push_back(m); }
    swcTestClock = (long long)hg.bars.back().time + 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    if (!S) { chk(false, "state"); return 1; }
    auto view = [&](int j) { hg.visFrom = std::max(0, j - 40); hg.visTo = std::min((int)hg.bars.size() - 1, j + 25);
        float lo = 1e9f, hi = -1e9f; for (int i = hg.visFrom; i <= hg.visTo; ++i) { lo = std::min(lo, hg.bars[(size_t)i].low); hi = std::max(hi, hg.bars[(size_t)i].high); }
        const float rg = std::max(1e-4f, hi - lo); hg.priceBase = lo - 0.3f * rg; hg.ppp = (float)(hg.paneBottom - hg.paneTop) / (1.6f * rg); hg.xFrom = hg.visFrom; };
    if (okh) { const int j = gh.bar; view(j); aln::Tl G; G.curK = 0; G.hNow = 1; S->tl1 = G; S->alMs = swcSteady() + 100000; hg.draws.clear(); x->draw();
        const int xc = 50 + (j + S->off - hg.xFrom) * hg.barW; int y1 = -1, y2 = -1, yOpen = -1;
        for (const auto& d : hg.draws) if (d.type == "text" && std::abs(d.x - xc) < 30) { if (d.text == "BO") y1 = d.y; else if (d.text == "ONL") y2 = d.y; else if (d.text == "Open") yOpen = d.y; }
        chk(y1 >= 0 && y2 > y1 && yOpen < 0, "drawn (hourly with it): BO, then ONL under it, no Open (" + std::to_string(y1) + ", " + std::to_string(y2) + ")");
        // (2.13.5, Rassul 21:21 CT "you can round it to 1.8 right ?") its wave is 1.77x: rounded 1.8x, so against the hourly it shows too
        G.hNow = -1; S->tl1 = G; S->alMs = swcSteady() + 100000; hg.draws.clear(); x->draw(); int ya = -1;
        for (const auto& d : hg.draws) if (d.type == "text" && std::abs(d.x - xc) < 30 && d.text == "BO") ya = d.y;
        chk(ya >= 0, "(2.13.5) the hourly against it: the 1.77x wave rounds to 1.8x - the BO shows (" + std::to_string(ya) + ")"); }
    chk(!swc::brkBigDr(1.74) && swc::brkBigDr(1.75) && swc::brkBigDr(1.77) && swc::brkBigDr(1.8) && swc::brkBigDr(3.0) && !swc::brkBigDr(NAN), "(2.13.5) brkBigDr: 1.74 no, 1.75 / 1.77 / 1.8 yes");
    {   std::ifstream in("../SweepCobLogic.h"); std::string h((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        chk(h.find("l2 = brkLabel(E0, E, g);") != std::string::npos, "the source: the badge's line 2 comes from brkLabel"); }
    S->alMs = -100000; x->destroy(); delete x;
    std::printf("t_lvl2133: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
