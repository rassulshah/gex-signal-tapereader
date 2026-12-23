// t_cbo2130.cpp - (2.16.0) the BO / CBO checks moved to t_simple2160.cpp (new rules); here: the Cob options and the engine's hourly timeline.
// was: Price Wave 2.13.0 - 2.13.1 (2.13.1: the Cob higher high ON; BD / CBD badges over the candle, BO / CBO under it)
// was: Price Wave 2.13.0 (Rassul 2026-12-19 14:39-14:48 CT): the BO / BD candle without the Session VWAP close (the hourly gate decides);
// a BO / BD wave whose origin swept a key level with its stops reads "CBO?" / "CBD?" ("we will call the breakout that is coming from the sweep a CBO");
// the Cob's higher-high and hourly-rotation options (COB_HH_ON / COB_GATE_HR) off - the study kept the 60-minute close. HG Dec 11-18 3-minute candles.
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <set>
#include <algorithm>
#include <cmath>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::vector<swc::Bar> bars(const char* f) { std::vector<swc::Bar> B; std::ifstream in(f); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); return B; }
int main() {
    setvbuf(stdout, NULL, _IONBF, 0);
    chk(std::string(swc::VERSION) == swc::VERSION, std::string("Price Wave ") + swc::VERSION);
    chk(swc::COB_HH_ON && !swc::COB_GATE_HR, /* (2.13.1) the higher high ON */ "the switches: BO without the VWAP close; the Cob's higher high and hourly rotation off (the 60-minute close kept)");
    const std::vector<swc::Bar> X = bars("hg3m_1211_1218.txt"); chk(X.size() == 2529, "fixture HG 3-min Dec 11 5 PM - Dec 18 4 PM: " + std::to_string(X.size()));
    swc::Engine E; E.setMarket("HG", 0.0005, 180); for (const auto& b : X) E.addBar(b);
    const swc::Engine D = swc::liveView(E, nullptr);
    // ---- 3. the Cob options (off): the higher-high test and the engine's hourly timeline
    {   swc::Engine F; F.setMarket("HG", 0.0005, 180); F.B = { swc::Bar{ 0, 10, 12, 9, 11, 1 }, swc::Bar{ 0, 11, 20, 10, 19, 1 }, swc::Bar{ 0, 19, 19, 5, 6, 1 }, swc::Bar{ 0, 6, 21, 6, 20, 1 } };
        swc::Wave dn; dn.dir = -1; dn.s = 1; dn.e = 2; F.W.push_back(dn); swc::Wave up; up.dir = 1; up.s = 2; up.e = 3;
        chk(F.makesHH(up), "makesHH: a Cob top 21 over the high it fell from (20)");
        F.B[3].h = 19.5; chk(!F.makesHH(up), "makesHH: a top 19.5 under 20 is not");
        swc::Engine G = E; const aln::Tl a = swc::hrTimelineOf(G); swc::HrCache C; swc::hrWalk(E.B, nullptr, 180, "HG", 0.0005, C); const aln::Tl b = swc::hrTimeline(C, E.B, E.B.back().t);
        chk(a.H == b.H && a.OH == b.OH && a.curK == b.curK && a.hNow == b.hNow && G.hrc && !G.hrc->tl.empty(), "hrTimelineOf = hrWalk + hrTimeline on the engine's candles (" + std::to_string(a.H.size()) + " hours), kept in the engine's cache");
        swc::Engine G2 = G; const long long k0 = G.hrc->key; (void)swc::hrTimelineOf(G2); chk(G2.hrc == G.hrc && G.hrc->key == k0, "a copy shares the cache (the live view walks the hours once)");
        int cobs = 0, hid = 0; for (const swc::Wave& w : D.W) { cobs += w.cob; hid += w.cobHid; } chk(cobs + hid > 0, "Cobs in the view (" + std::to_string(cobs) + " drawn, " + std::to_string(hid) + " hidden): the 2.12.9 rules"); }
    std::printf("t_cbo2130: %d pass, %d fail\n", np, nf);
    return nf ? 1 : 0;
}
