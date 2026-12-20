// t_cbo2130.cpp - Price Wave 2.13.0 - 2.13.1 (2.13.1: the Cob higher high ON; BD / CBD badges over the candle, BO / CBO under it)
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
    chk(std::string(swc::VERSION) == "2.13.5", std::string("Price Wave ") + swc::VERSION);
    chk(!swc::BRK_VWAP && swc::COB_HH_ON && !swc::COB_GATE_HR, /* (2.13.1) the higher high ON */ "the switches: BO without the VWAP close; the Cob's higher high and hourly rotation off (the 60-minute close kept)");
    const std::vector<swc::Bar> X = bars("hg3m_1211_1218.txt"); chk(X.size() == 2529, "fixture HG 3-min Dec 11 5 PM - Dec 18 4 PM: " + std::to_string(X.size()));
    swc::Engine E; E.setMarket("HG", 0.0005, 180); for (const auto& b : X) E.addBar(b);
    const long long t921 = 1797585660, t906 = 1797584760, t909 = 1797584940, t927 = 1797586020;   // 12-18 9:21 / 9:06 / 9:09 / 9:27 AM (END)
    auto at = [&](long long t) { for (int i = 0; i < (int)E.B.size(); ++i) if (E.B[(size_t)i].t == t) return i; return -1; };
    const int i921 = at(t921);
    // ---- 1. the BO candle without the VWAP close
    {   const std::vector<swc::BrkSig> S = swc::brkSignals(E); bool bo = false, bd = false;
        for (const swc::BrkSig& g : S) { if (g.bar == i921 && g.dir > 0 && std::fabs(g.piv - 5.4380) < 1e-6) bo = true; if (E.B[(size_t)g.bar].t == t906 && g.dir < 0) bd = true; }
        const double vw = (int)E.VW.size() == (int)E.B.size() ? E.VW[(size_t)i921] : 0;
        chk(i921 >= 0 && bo && E.B[(size_t)i921].c < vw, "(14:46 \"lets do it so it has a breakout\") 9:21 AM: a BO through the 9:03 swing high 5.4380 though it closed under the Session VWAP (" + std::to_string(E.B[(size_t)i921].c) + " < " + std::to_string(vw) + ")");
        chk(bd, "9:06 AM: the BD through the 8:57 swing low");
        int nBo = 0; for (const swc::BrkSig& g : S) if (g.dir > 0) ++nBo; chk(nBo > 0, "BOs in the fixture: " + std::to_string(nBo)); }
    // ---- 2. CBO: the BO wave from a sweep
    const swc::Engine D = swc::liveView(E, nullptr); swc::Engine T2 = D; const bool any = swc::markBko(T2, E);
    {   int kUp = -1, kDn = -1; for (size_t k = 0; k < T2.W.size(); ++k) { const swc::Wave& w = T2.W[k]; if (!w.bko || w.bkoBar < 0) continue; if (T2.B[(size_t)w.bkoBar].t == t921) kUp = (int)k; if (T2.B[(size_t)w.bkoBar].t == t906) kDn = (int)k; }
        chk(any && kUp >= 0 && T2.B[(size_t)T2.W[(size_t)kUp].s].t == t909 && T2.B[(size_t)T2.W[(size_t)kUp].e].t == t927, "the 9:09 - 9:27 AM up-wave is the BO wave of the 9:21 candle");
        chk(kUp >= 0 && T2.W[(size_t)kUp].cbo && !T2.sweptBy(T2.W[(size_t)kUp]).empty(), "it is a CBO: its 9:09 low (LOD 5.4255) swept " + (kUp >= 0 ? T2.sweptBy(T2.W[(size_t)kUp]) : std::string("-")) + " with their stops");
        chk(kDn >= 0 && !T2.W[(size_t)kDn].cbo, "the 9:03 - 9:09 down-wave (BD 9:06): no level swept, no CBD");
        int nC = 0, nB = 0; for (const swc::Wave& w : T2.W) if (w.bko) { ++nB; if (w.cbo) ++nC; }
        chk(nC > 0 && nC < nB, "CBO / CBD waves " + std::to_string(nC) + " of " + std::to_string(nB) + " BO / BD waves");
        swc::Engine T3 = T2; swc::markBko(T3, E); bool same = true; for (size_t k = 0; k < T3.W.size(); ++k) if (T3.W[k].cbo != T2.W[k].cbo || T3.W[k].bko != T2.W[k].bko) same = false;
        chk(same, "marked again: the same CBO / BO waves (no repaint)"); }
    // ---- 3. the Cob options (off): the higher-high test and the engine's hourly timeline
    {   swc::Engine F; F.setMarket("HG", 0.0005, 180); F.B = { swc::Bar{ 0, 10, 12, 9, 11, 1 }, swc::Bar{ 0, 11, 20, 10, 19, 1 }, swc::Bar{ 0, 19, 19, 5, 6, 1 }, swc::Bar{ 0, 6, 21, 6, 20, 1 } };
        swc::Wave dn; dn.dir = -1; dn.s = 1; dn.e = 2; F.W.push_back(dn); swc::Wave up; up.dir = 1; up.s = 2; up.e = 3;
        chk(F.makesHH(up), "makesHH: a Cob top 21 over the high it fell from (20)");
        F.B[3].h = 19.5; chk(!F.makesHH(up), "makesHH: a top 19.5 under 20 is not");
        swc::Engine G = E; const aln::Tl a = swc::hrTimelineOf(G); swc::HrCache C; swc::hrWalk(E.B, nullptr, 180, "HG", 0.0005, C); const aln::Tl b = swc::hrTimeline(C, E.B, E.B.back().t);
        chk(a.H == b.H && a.OH == b.OH && a.curK == b.curK && a.hNow == b.hNow && G.hrc && !G.hrc->tl.empty(), "hrTimelineOf = hrWalk + hrTimeline on the engine's candles (" + std::to_string(a.H.size()) + " hours), kept in the engine's cache");
        swc::Engine G2 = G; const long long k0 = G.hrc->key; (void)swc::hrTimelineOf(G2); chk(G2.hrc == G.hrc && G.hrc->key == k0, "a copy shares the cache (the live view walks the hours once)");
        int cobs = 0, hid = 0; for (const swc::Wave& w : D.W) { cobs += w.cob; hid += w.cobHid; } chk(cobs + hid > 0, "Cobs in the view (" + std::to_string(cobs) + " drawn, " + std::to_string(hid) + " hidden): the 2.12.9 rules"); }
    // ---- 4. the host: "CBO?" on the 9:21 candle when the hour is with it; hidden when it is not (it was red)
    {   setenv("TZ", "UTC", 1); tzset();
        const std::string root = "cbo2130_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
        mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
        setenv("USERPROFILE", root.c_str(), 1); std::remove((flex + "/SweepCob/align-HG.txt").c_str());
        mock::Host hg; hg.symbol = "HGH7"; hg.root = "HG"; hg.chart = "hg3m"; hg.seconds = 180; hg.tick = 0.0005f; hg.barW = 8; mock::current = &hg;
        for (const auto& b : X) { mock::Bar m; m.time = (unsigned long)b.t; m.open = (float)b.o; m.high = (float)b.h; m.low = (float)b.l; m.close = (float)b.c; m.volume = (unsigned long)b.v; hg.bars.push_back(m); }
        int j = -1; for (size_t i = 0; i < hg.bars.size(); ++i) if ((long long)hg.bars[i].time == t921) j = (int)i;
        hg.visFrom = j - 40; hg.visTo = j + 25; swcTestClock = (long long)hg.bars.back().time + 60;
        auto fit = [&]() { float lo = 1e9f, hi = -1e9f; for (int i = hg.visFrom; i <= hg.visTo; ++i) { lo = std::min(lo, hg.bars[(size_t)i].low); hi = std::max(hi, hg.bars[(size_t)i].high); }
            const float rg = std::max(1e-4f, hi - lo); hg.priceBase = lo - 0.3f * rg; hg.ppp = (float)(hg.paneBottom - hg.paneTop) / (1.6f * rg); hg.xFrom = hg.visFrom; };
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
        if (!S) { chk(false, "state"); return 1; }
        auto texts = [&]() { fit(); hg.draws.clear(); x->draw(); std::map<std::string, int> T; for (const auto& d : hg.draws) if (d.type == "text") T[d.text]++; return T; };
        chk(S->tl1Ok && swc::hrAt(S->tl1, t921) < 0, "the real hourly colour at 9:21 AM: red");
        std::map<std::string, int> a = texts(); auto boAt = [&](const std::string& w) { int y = -1; for (const auto& d : hg.draws) if (d.type == "text" && d.text == w && std::abs(d.x - (50 + (j - hg.xFrom) * hg.barW)) < 30) y = d.y; return y; };
        chk(a["CBO?"] == 0 && boAt("BO") >= 0, "the hour red: (2.13.5, Rassul 21:21 \"you can round it to 1.8\") the 9:21 BO shows - its 1.77x wave rounds to 1.8x, a VWAP close; no CBO? anywhere");
        aln::Tl G; G.curK = 0; G.hNow = 1; S->tl1 = G; S->alMs = swcSteady() + 100000;
        std::map<std::string, int> b = texts(); chk(!swc::CBO_ON && b["CBO?"] == 0 && b["CBD?"] == 0 && boAt("BO") >= 0, "(2.13.1, 17:40 \"get rid of cbo\") the hour green (test timeline): the 9:21 candle reads BO - no CBO? (" + std::to_string(b["CBO?"]) + ")");
        const bool onIt = boAt("BO") >= 0;
        chk(onIt, "on the 9:21 AM candle");
        {   // (2.13.1, Rassul 17:21 CT "put the breakdown badge above the bar and vice versa") the CBO? (a BO) UNDER its candle's low
            const float yLow = (float)hg.paneBottom - (hg.bars[(size_t)j].low - hg.priceBase) * hg.ppp, yHigh = (float)hg.paneBottom - (hg.bars[(size_t)j].high - hg.priceBase) * hg.ppp;
            const int yT = boAt("BO");
            chk(swc::BRK_FLIP && yT > (int)yLow && yT > (int)yHigh, "(2.13.1) the BO badge under the 9:21 candle (text y " + std::to_string(yT) + " > low y " + std::to_string((int)yLow) + ")"); }
        G.hNow = -1; S->tl1 = G; std::map<std::string, int> c = texts(); chk(c["CBO?"] == 0 && c["CBD?"] == 0 && boAt("BO") >= 0, "the hour red (test timeline): (2.13.5) the 9:21 BO shows (1.77x rounds to 1.8x)");
        {   // (15:38 "so keep the cob but just identify the cbo in it") a drawn Cob keeps its Cob badge; its breakout candle reads CBO? / CBD?
            const swc::Engine& V = S->vOk ? S->V : S->E; int kc = -1, bar = -1;
            for (size_t k = 0; k < V.W.size() && kc < 0; ++k) { const swc::Wave& w = V.W[k]; if (!w.cob) continue;
                for (const swc::BrkSig& g : swc::brkSignals(S->E)) if (g.dir == w.dir && w.s < g.bar && g.bar <= w.e) { kc = (int)k; bar = g.bar; break; } }
            chk(kc >= 0, "a drawn Cob with a breakout candle in its wave (" + (kc >= 0 ? std::to_string(V.B[(size_t)bar].t) : std::string("none")) + ")");
            if (kc >= 0) { const int dir = V.W[(size_t)kc].dir; const int jb = bar + S->off; hg.visFrom = std::max(0, jb - 40); hg.visTo = std::min((int)hg.bars.size() - 1, jb + 25);
                aln::Tl G2; G2.curK = 0; G2.hNow = dir; S->tl1 = G2; S->alMs = swcSteady() + 100000;
                std::map<std::string, int> t2 = texts(); const std::string want = dir > 0 ? "BO" : "BD";   /* (2.13.1) no CBO? / CBD? */
                bool onIt = false; for (const auto& d : hg.draws) if (d.type == "text" && d.text == want && std::abs(d.x - (50 + (jb - hg.xFrom) * hg.barW)) < 30) onIt = true;
                chk(t2["Cob"] >= 1 && onIt, "the Cob drawn and its breakout candle reads " + want + " (Cob " + std::to_string(t2["Cob"]) + ")");
                {   const mock::Bar& cb = hg.bars[(size_t)jb]; const float yL = (float)hg.paneBottom - (cb.low - hg.priceBase) * hg.ppp, yH = (float)hg.paneBottom - (cb.high - hg.priceBase) * hg.ppp;
                    int yT = -1; for (const auto& d : hg.draws) if (d.type == "text" && d.text == want && std::abs(d.x - (50 + (jb - hg.xFrom) * hg.barW)) < 30) yT = d.y;
                    chk(dir > 0 ? yT > (int)yL : (yT >= 0 && yT < (int)yH), "(2.13.1) " + want + (dir > 0 ? " under its candle" : " over its candle") + " (text y " + std::to_string(yT) + ", high y " + std::to_string((int)yH) + ", low y " + std::to_string((int)yL) + ")"); } } }
        S->alMs = -100000; x->destroy(); delete x; }
    std::printf("t_cbo2130: %d pass, %d fail\n", np, nf);
    return nf ? 1 : 0;
}
