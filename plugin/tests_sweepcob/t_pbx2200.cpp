// t_pbx2200.cpp - Price Wave 2.2.0 (Rassul 2026-12-16 18:12 CT "lets go back to pullback , target (updto 1.68) and levels liquidity. on the ltf
// ... include waves that have breakouts even if they are not completed rly, so i know where to enter and exit , and we can have poc for breakout
// waves also", 20:15 "go"): on a 3-minute chart a BO / BD wave (w.bko) gets its block profile and P (swc::blockWaves) and Price Wave posts
// LRA_PBX_ = the newest Rly / Cob or BO / BD wave for lsLiquidityColumn; LRA_PBA_ (the Limit / Options Profiles' feed) keeps the Rly / Cob.
// CL Wed 12/16 3-minute up to the 9:03 AM candle: the BD wave from 78.23 (8:36 AM) is not a Rly / Cob yet. Mock-SDK host test (run from tests_sweepcob).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static std::vector<std::string> fields(const std::string& v) { const size_t b = v.find('|'); std::string f = b == std::string::npos ? std::string() : v.substr(b + 1);
    std::vector<std::string> F; size_t i = 0; while (i <= f.size()) { size_t e = f.find(',', i); if (e == std::string::npos) e = f.size(); F.push_back(f.substr(i, e - i)); i = e + 1; } return F; }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    chk(std::string(swc::VERSION) == "2.13.8", std::string("Price Wave ") + swc::VERSION);
    const std::string root = "pbxhost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host cl; cl.symbol = "QCLF7"; cl.root = "CL"; cl.chart = "cl3m"; cl.seconds = 180; cl.tick = 0.01f; cl.barW = 6; cl.priceBase = -77.0f; mock::current = &cl;
    { std::ifstream in("cl3m_1216_0903.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; cl.bars.push_back(b); } }
    chk(cl.bars.size() > 1000, "fixture loaded: " + std::to_string(cl.bars.size()) + " candles");
    cl.visFrom = (int)cl.bars.size() - 150; cl.visTo = (int)cl.bars.size() - 1;
    swcTestClock = (long long)cl.bars.back().time - 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    x->calc(0); burn(1.2); x->calc(0); burn(1.2); x->calc(0); cl.draws.clear(); x->draw();
    std::string pa, px; const bool ga = bb::bbGet(bb::key("LRA_PBA_", "QCLF7", 180, "cl3m"), pa), gx = bb::bbGet(bb::key("LRA_PBX_", "QCLF7", 180, "cl3m"), px);
    std::printf("PBA %s\nPBX %s\n", pa.c_str(), px.c_str());
    const std::vector<std::string> A = fields(pa), X = fields(px);
    chk(gx && X.size() >= 8 && X[0] == "-1" && std::fabs(std::atof(X[1].c_str()) - 78.23) < 0.005, "LRA_PBX_ = the BD wave down from 78.23 (" + px + ")");
    SWState* S = x->slot_.get(x, false);
    bool bd = false, inBlock = false;
    if (S && S->vOk && X.size() >= 4) { const long long te = std::atoll(X[3].c_str());
        for (size_t k = 0; k < S->V.W.size(); ++k) { const swc::Wave& w = S->V.W[k]; if (w.e >= 0 && w.e < (int)S->raw.size() && (long long)S->raw[(size_t)w.e] == te) {
            bd = w.bko && !w.rly && !w.cob; for (int q : swc::blockWaves(S->V)) if (q == (int)k) inBlock = true;
            chk(S->wpAll.count(S->V.B[(size_t)w.s].t) == 1, "its block profile is built (wpAll has its origin candle)"); } } }
    chk(bd, "the posted wave is a BO / BD wave, not a Rly / Cob");
    chk(inBlock, "the BD wave is one of the block-profile waves (blockWaves)");
    chk(ga && A.size() >= 8 && pa != px, "LRA_PBA_ keeps the newest Rly / Cob - another wave (" + pa + ")");
    bool aIsRc = false;
    if (S && S->vOk && A.size() >= 4) { const long long te = std::atoll(A[3].c_str()); for (const swc::Wave& w : S->V.W) if (w.e >= 0 && w.e < (int)S->raw.size() && (long long)S->raw[(size_t)w.e] == te && (w.rly || w.cob)) aIsRc = true; }
    chk(aIsRc, "LRA_PBA_'s wave is a Rly / Cob");
    // the old rule (2.1.0) would not have had a profile for it: blockWaves of the same view without the BO / BD flags
    if (S && S->vOk) { swc::Engine V2 = S->V; for (swc::Wave& w : V2.W) w.bko = false; size_t n1 = swc::blockWaves(S->V, swc::WB_MAXW).size(), n2 = swc::blockWaves(V2, swc::WB_MAXW).size();   /* (2.13.6) the last session's set */
        chk(n1 == n2 + 1 || (n1 == n2 && n1 == (size_t)swc::WB_MAXW), "exactly one more profile than without BO / BD waves (" + std::to_string(n1) + " vs " + std::to_string(n2) + ")"); }
    x->destroy(); delete x;
    // (review H1 / M3) CL to the 1:03 PM candle: the up Rly 10:57 -> 11:51 AM still has its pullback running and a newer BO wave exists - LRA_PBX_
    // keeps the Rly (its LPoc / TgPoc history for the TLpoc / TgPoc badges stays on it); the BO wave's block profile is still drawn
    {   mock::Host c2; c2.symbol = "QCLF7"; c2.root = "CL"; c2.chart = "cl3mb"; c2.seconds = 180; c2.tick = 0.01f; c2.barW = 6; c2.priceBase = -77.0f; mock::current = &c2;
        std::ifstream in("cl3m_1216_1303.txt"); long long t; double o, h, l, c, v;
        while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; c2.bars.push_back(b); }
        c2.visFrom = (int)c2.bars.size() - 150; c2.visTo = (int)c2.bars.size() - 1; swcTestClock = (long long)c2.bars.back().time - 60;
        SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); burn(1.2); y->calc(0); burn(1.2); y->calc(0); c2.draws.clear(); y->draw();
        std::string pa2, px2; bb::bbGet(bb::key("LRA_PBA_", "QCLF7", 180, "cl3mb"), pa2); bb::bbGet(bb::key("LRA_PBX_", "QCLF7", 180, "cl3mb"), px2);
        const std::vector<std::string> A2 = fields(pa2), X2 = fields(px2);
        chk(A2.size() >= 8 && A2[0] == "1" && A2[4] == "1", "1:03 PM: LRA_PBA_ = the up Rly, its pullback still running (" + pa2 + ")");
        chk(X2.size() >= 8 && X2[1] == A2[1] && X2[2] == A2[2] && X2[3] == A2[3], "LRA_PBX_ keeps that Rly while its pullback runs (" + px2 + ")");
        SWState* S2 = y->slot_.get(y, false); bool newerBko = false;
        if (S2 && S2->vOk && A2.size() >= 4) { const long long te = std::atoll(A2[3].c_str()); int ka = -1;
            for (size_t k = 0; k < S2->V.W.size(); ++k) { const swc::Wave& w = S2->V.W[k]; if (w.e >= 0 && w.e < (int)S2->raw.size() && (long long)S2->raw[(size_t)w.e] == te) ka = (int)k; }
            for (size_t k = (size_t)std::max(0, ka + 1); ka >= 0 && k < S2->V.W.size(); ++k) if (S2->V.W[k].bko) { newerBko = true; bool inB = false; for (int q : swc::blockWaves(S2->V)) if (q == (int)k) inB = true; chk(inB, "the newer BO wave still has its block profile"); break; } }
        chk(newerBko, "a newer BO / BD wave exists at 1:03 PM");
        y->destroy(); delete y; }
    std::printf("t_pbx2200: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
