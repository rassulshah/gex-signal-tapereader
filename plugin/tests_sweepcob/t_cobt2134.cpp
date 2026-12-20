// t_cobt2134.cpp - Price Wave 2.13.4 (Rassul 2026-12-19 20:26 CT "even if it is a lower high , it can be a test of  the sweep  because many times there is
// a sweep of a fresh level with stops and then multiple tests prior to a cob", 20:27 "Rest of the session", "Build now as Cob?", 20:28 "as long as the frist
// trade takes out the stops and then the cob high is abvoe the low of the uppivot"): a Cob from a TEST of an earlier sweep (testOf), badge "Cob?".
// CL Fri 12/18: the 9:24 HOD (81.53, its candle's low 81.35) swept R1 / PDH / PFH; the 9:39 lower high (81.50) tests it; the 1.85x wave 9:39 - 9:57 -> "Cob? PDH".
// Fixtures: cl3m_1211_1218.txt, hg3m_1211_1218.txt.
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
static const long long T939 = 1797586200LL + 9 * 60, T957 = 1797586200LL + 27 * 60;   // CL 12/18 9:39 / 9:57 AM (bar end, CT)
static int waveAt(const swc::Engine& V, long long ts, long long te) { for (size_t k = 0; k < V.W.size(); ++k) { const swc::Wave& w = V.W[k]; if (w.s >= 0 && w.e >= 0 && w.e < (int)V.B.size() && V.B[(size_t)w.s].t == ts && V.B[(size_t)w.e].t == te) return (int)k; } return -1; }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    chk(std::string(swc::VERSION) == "2.13.5", std::string("Price Wave ") + swc::VERSION);
    chk(swc::COB_TEST_ON, "COB_TEST_ON");
    const std::vector<swc::Bar> X = bars("cl3m_1211_1218.txt"); chk(X.size() == 2592, "CL fixture " + std::to_string(X.size()));
    {   swc::Engine E; E.setMarket("CL", 0.01, 180); chk(E.cobTest, "Engine::cobTest on by default"); for (const auto& b : X) E.addBar(b);
        const swc::Engine V = swc::liveView(E, nullptr); const int k = waveAt(V, T939, T957); chk(k >= 0, "the CL 9:39 - 9:57 wave");
        if (k >= 0) { const swc::Wave& w = V.W[(size_t)k];
            chk(V.sweptBy(w).empty(), "its 9:39 origin swept nothing new (PDH was taken at 9:21)");
            chk(w.cob && w.cobT, "it is a Cob from a test (cob " + std::to_string(w.cob) + ", cobT " + std::to_string(w.cobT) + ")");
            chk(w.lv == "R1/PDH/PFH", "the levels of the 9:24 sweep: " + w.lv);
            chk(swc::cobText(w) == "Cob? PDH", "named " + swc::cobText(w));
            const int s0 = w.s; int hod = -1; for (int i = s0; i >= 0 && V.B[(size_t)i].t >= 1797586200LL - 60 * 60; --i) if (V.B[(size_t)i].t == 1797586200LL - 6 * 60) hod = i;
            chk(hod >= 0 && V.B[(size_t)s0].h > V.B[(size_t)hod].l && V.B[(size_t)s0].h < V.B[(size_t)hod].h, "the 9:39 high (81.50) is above the 9:24 HOD candle's low (81.35), under its high (81.53)"); }
        // as it happened: at 9:57 the hourly was against it (hidden), shown once the hourly turned (11:03 AM)
        swc::Engine L; L.setMarket("CL", 0.01, 180); for (const auto& b : X) { if (b.t > T957) break; L.addBar(b); }
        { const swc::Engine V2 = swc::liveView(L, nullptr); const int k2 = waveAt(V2, T939, T957); chk(k2 >= 0 && V2.W[(size_t)k2].cobT && V2.W[(size_t)k2].cobHid && !V2.W[(size_t)k2].cob, "at 9:57 AM: a Cob? held back by the hourly gate (cobHid)"); } }
    {   swc::Engine E; E.setMarket("CL", 0.01, 180); E.cobTest = false; for (const auto& b : X) E.addBar(b);
        const swc::Engine V = swc::liveView(E, nullptr); const int k = waveAt(V, T939, T957); chk(k >= 0 && !V.W[(size_t)k].cob && !V.W[(size_t)k].cobT, "cobTest off: not a Cob (2.13.3)"); }
    {   // HG: the regular Cobs stay Cobs (no '?'); the tests add Cob?s
        const std::vector<swc::Bar> Y = bars("hg3m_1211_1218.txt"); swc::Engine E; E.setMarket("HG", 0.0005, 180); for (const auto& b : Y) E.addBar(b);
        swc::Engine F; F.setMarket("HG", 0.0005, 180); F.cobTest = false; for (const auto& b : Y) F.addBar(b);
        int nC = 0, nT = 0, nOff = 0; for (const auto& w : E.W) if (w.cob) (w.cobT ? nT : nC)++; for (const auto& w : F.W) if (w.cob) ++nOff;
        chk(nC == nOff, "HG Dec 11-18: the regular Cobs unchanged (" + std::to_string(nC) + " = " + std::to_string(nOff) + ")");
        bool allT = true; for (const auto& w : E.W) if (w.cobT && (!w.cob || !E.sweptBy(w).empty())) allT = false;
        chk(allT, "every Cob? (" + std::to_string(nT) + ") is a Cob whose own origin swept nothing new"); }
    // drawn: the host on the CL fixture, the hourly with the Cob
    const std::string root = "cobt2134_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host hg; hg.symbol = "CLG7"; hg.root = "CL"; hg.chart = "cl3m"; hg.seconds = 180; hg.tick = 0.01f; hg.barW = 8; mock::current = &hg;
    for (const auto& b : X) { mock::Bar m; m.time = (unsigned long)b.t; m.open = (float)b.o; m.high = (float)b.h; m.low = (float)b.l; m.close = (float)b.c; m.volume = (unsigned long)b.v; hg.bars.push_back(m); }
    swcTestClock = (long long)hg.bars.back().time + 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    if (!S) { chk(false, "state"); return 1; }
    int j = -1; for (size_t i = 0; i < hg.bars.size(); ++i) if ((long long)hg.bars[i].time == T957) j = (int)i;
    chk(j >= 0, "the 9:57 candle on the host");
    if (j >= 0) { hg.visFrom = std::max(0, j - 40); hg.visTo = std::min((int)hg.bars.size() - 1, j + 25);
        float lo = 1e9f, hi = -1e9f; for (int i = hg.visFrom; i <= hg.visTo; ++i) { lo = std::min(lo, hg.bars[(size_t)i].low); hi = std::max(hi, hg.bars[(size_t)i].high); }
        const float rg = std::max(1e-4f, hi - lo); hg.priceBase = lo - 0.3f * rg; hg.ppp = (float)(hg.paneBottom - hg.paneTop) / (1.6f * rg); hg.xFrom = hg.visFrom;
        aln::Tl G; G.curK = 0; G.hNow = -1; S->tl1 = G; S->alMs = swcSteady() + 100000; hg.draws.clear(); x->draw();
        const int xc = 50 + (j + S->off - hg.xFrom) * hg.barW; int y1 = -1, y2 = -1;
        for (const auto& d : hg.draws) if (d.type == "text" && std::abs(d.x - xc) < 30 && d.text == "Cob?") y1 = d.y;
        for (const auto& d : hg.draws) if (d.type == "text" && std::abs(d.x - xc) < 30 && d.text == "PDH" && y1 >= 0 && d.y > y1 && d.y <= y1 + 40) y2 = d.y;   // its 2nd line (the 9:54 BD badge also reads PDH, above)
        chk(y1 >= 0 && y2 > y1, "drawn: Cob? with PDH under it at the 9:57 pivot (" + std::to_string(y1) + ", " + std::to_string(y2) + ")"); }
    {   std::ifstream in("../SweepCobLogic.h"); std::string h((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        chk(h.find("if (lv.empty() && cobTest) { lv = testOf(w); viaT = !lv.empty(); }") != std::string::npos, "the source: the test only when the origin swept nothing new"); }
    S->alMs = -100000; x->destroy(); delete x;
    std::printf("t_cobt2134: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
