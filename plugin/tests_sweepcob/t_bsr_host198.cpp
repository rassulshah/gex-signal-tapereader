// t_bsr_host198.cpp - Price Wave 1.98.0 (BarStopRun 1.2.0: BV 50+ or BVMax 99+, Rassul 2026-12-14 17:46 CT "change it to BV 50+ or BV Max 99+") on the price chart (lsSweepCobZig): with no lsStopSpike journal of today it draws its own SR / SRc / c
// (BarStopRun.h) and the RS box's SR row (LRA_SRH_<MKT>) carries the same latest run; with today's journal present it stands aside.
// Mock-SDK host test: g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -Wno-unknown-pragmas
//   -I../tests_liqprofile/mock -I.. t_bsr_host198.cpp -o x && ./x   (run from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static int countPre(const mock::Host& h, const std::string& t) { int n = 0; for (const mock::Draw& d : h.draws) if (d.type == "text" && d.text.compare(0, t.size(), t) == 0 && d.x > 60) ++n; return n; }   // (2.6.3) "SR 99+" / "SRc 29": the BVMax after SR
static std::string srTexts(const mock::Host& h) { std::string g; for (const mock::Draw& d : h.draws) if (d.type == "text" && d.x > 60 && (d.text.compare(0, 3, "SR ") == 0 || d.text.compare(0, 4, "SRc ") == 0)) g += d.text + ";"; return g; }
static int countText(const mock::Host& h, const std::string& t) { int n = 0; for (const mock::Draw& d : h.draws) if (d.type == "text" && d.text == t && d.x > 60) ++n; return n; }   // x > 60: not the RS box's "SR" row header
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "bsrhost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755); mkdir((flex + "/StopSpike").c_str(), 0755);
    std::remove((flex + "\\StopSpike\\HG-180-2026-12-14.csv").c_str());
    setenv("USERPROFILE", root.c_str(), 1);
    {   std::ofstream k((flex + "/LRA-KeyLevels-HG.csv").c_str()); k << "KEYLV,1," << (long long)std::time(nullptr) << "\n";
        std::ifstream in("hg_1214_keys.txt"); std::string n; double p; while (in >> n >> p) k << "L|" << n << "|" << p << "|0\n"; }
    mock::Host hg; hg.symbol = "HGH7"; hg.root = "HG"; hg.chart = "hg3"; hg.seconds = 180; hg.tick = 0.0005f; hg.barW = 2; hg.priceBase = -19.6f; mock::current = &hg;
    { std::ifstream in("hg_1214_bars.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; hg.bars.push_back(b); } }
    hg.visFrom = (int)hg.bars.size() - 400; hg.visTo = (int)hg.bars.size() - 1;
    swcTestClock = (long long)hg.bars.back().time + 1200;   // (review) the PC's clock: 20 minutes after the last candle
    SweepCobZig* x = static_cast<SweepCobZig*>(CreateExtension());
    x->calc(0); burn(1.2); x->calc(0); burn(1.2); x->calc(0);
    SWState* S = x->slot_.get(x, false);
    chk(S && S->bsrOn, "no Stop Spike journal of today: Price Wave's own badges are on");
    std::string got; for (const spm::Mark& m : S->bsrM) got += std::string(m.c ? "c" : (m.self ? "SRc" : "SR")) + (m.c ? "" : "[" + m.lvl + "]") + " ";
    chk(S->bsrM.size() == 7 && got == "SR[PFL] c SR[AsiaLO] c SRc[ONL] SRc[LonLO] SRc[LOD] ", "copper Dec 14: SR PFL + c, SR AsiaLO + c, SRc ONL at 7:21, + (BarStopRun 1.3.0 climax run, Rassul 2026-12-17) SRc LOD at 9:57, + (1.5.0, 15:32 \"Yes\") SRc LonLO at 8:33, a Cob origin (" + got + ")");
    {   // (2.7.3, Rassul 2026-12-18 06:40 CT the session chart's price line) the price under the mouse on the banner board LRA_XHP_<market>; never used up
        RTX_EVENT e; std::memset(&e, 0, sizeof e); e.type = E_MOUSE_MOVE; e.v.mouse.h = 300; e.v.mouse.v = 120; e.v.mouse.price = 5.4785f;
        const int r = x->mouse(&e); std::string xv; const bool got = bb::bbGet("LRA_XHP_HG", xv); const size_t bar = xv.find('|');
        chk(r == RTX_FAIL && got && bar != std::string::npos && std::fabs(std::atof(xv.c_str() + bar + 1) - 5.4785) < 1e-4, "(2.7.3) the mouse price posted for the session pane (LRA_XHP_HG = " + xv + "), the event not used up");
        e.v.mouse.price = 5.4790f; x->mouse(&e); std::string xv2; bb::bbGet("LRA_XHP_HG", xv2);
        chk(xv2 == xv, "(2.7.3) a 1-tick move within 50 ms: not posted again");
        e.type = E_MOUSE_UP; e.v.mouse.price = 6.0f; chk(x->mouse(&e) == RTX_FAIL, "(2.7.3) a click: left to IRT"); std::string xv3; bb::bbGet("LRA_XHP_HG", xv3); chk(xv3 == xv, "(2.7.3) a click posts nothing"); }
    std::string v; const bool pub = bb::bbGet("LRA_SRH_HG", v); srh::Line L;
    chk(pub && srh::decode("HG", v, -1, L) && L.dir == 1 && L.name == "LOD", "the RS box's SR row = the latest badge (the 9:57 LOD, a low): " + v);
    std::string info; const bool gotInfo = bb::bbGet("LRA_BSR_HG_180", info);
    chk(gotInfo && info.find("SR 04:00 AsiaLO") != std::string::npos && info.find("07:21 ONL") != std::string::npos && info.find("no spike") == std::string::npos && info.find("BV 50 or BVMax 99") != std::string::npos && info.find("SRc 08:33 LonLO") != std::string::npos && info.find(",cob origins 1,") != std::string::npos, "the status line: " + info);
    auto sync = [&](int c) { aln::Tl G; G.curS = 0; G.curK = 0; G.dNow = c; G.hNow = c; S->tl = G; S->tlOk = true; };   // (2.0.0) a test timeline: D and 3H both c
    sync(-1); hg.draws.clear(); x->draw(); chk(countPre(hg, "SR ") == 2 && countText(hg, "c") == 2 && countPre(hg, "SRc ") == 3, "(Price Wave 2.4.0, Rassul 2026-12-17 11:10 \"i need to see stop runs badge !\") D and 3H red: the stop runs under lows still drawn (no rotation gate)");
    sync(1);
    hg.draws.clear(); x->draw();
    { std::string all; for (const mock::Draw& d : hg.draws) if (d.type == "text" && (d.text.compare(0, 3, "SR ") == 0 || d.text.compare(0, 4, "SRc ") == 0 || d.text == "c" || d.text == "PFL" || d.text == "AsiaLO")) all += d.text + "@" + std::to_string(d.x) + "," + std::to_string(d.y) + " "; std::printf("texts: %s\n", all.substr(0, 1500).c_str()); }
    chk(countPre(hg, "SR ") == 2 && countText(hg, "c") == 2 && countPre(hg, "SRc ") == 3 && countText(hg, "LonLO") >= 1 && countText(hg, "LOD") >= 1 && countText(hg, "AsiaLO") >= 1 && countText(hg, "PFL") >= 1 && countText(hg, "ONL") >= 1, "drawn: SR / c twice, SRc 3 times (ONL, LonLO, LOD), with the level on line 2");
    chk(srTexts(hg) == "SR 55;SR 99+;SRc 99+;SRc 99+;SRc 21;", "(2.6.3, Rassul 2026-12-17 20:38 CT \"ad the bv max\") the BVMax after SR / SRc: " + srTexts(hg));
    {   // (2.7.1, Rassul 2026-12-17 22:02 CT "color the stop run bars too") every SR / SRc candle on the banner board for lsVolRead: "<ms>|<local t>,<side>;..."
        std::string sv; const bool got = bb::bbGet(bb::key("LRA_SRT_", "HGH7", 180, "hg3"), sv); int n = 0, lows = 0; size_t a = sv.find('|');
        while (a != std::string::npos && a + 1 < sv.size()) { const size_t e = sv.find(';', a + 1); if (e == std::string::npos) break; const std::string f = sv.substr(a + 1, e - a - 1); ++n; if (f.size() > 3 && f.compare(f.size() - 3, 3, ",-1") == 0) ++lows; a = e; }
        chk(got && n == 5 && lows == 5, "LRA_SRT_: the 5 SR / SRc candles (all under lows) posted for the Volume pane (" + std::to_string(n) + ", " + std::to_string(lows) + " lows): " + sv.substr(0, 120)); }
    {   // (2.6.3) swc::bvMaxAt = the stop-run rule's own count (bsr::bvStats, = the Volume pane's BVMax) on every candle
        const swc::Engine& E0 = S->E; std::vector<bsr::Bar> BB; for (const swc::Bar& b : E0.B) { bsr::Bar y; y.t = b.t; y.o = b.o; y.h = b.h; y.l = b.l; y.c = b.c; y.v = b.v; BB.push_back(y); }
        const std::vector<int> mx = bsr::bvMax(BB); int bad = 0; for (size_t i = 0; i < mx.size(); ++i) if (swc::bvMaxAt(E0.B, (int)i) != mx[i]) ++bad;
        chk(!mx.empty() && bad == 0, "bvMaxAt = bvStats on all " + std::to_string(mx.size()) + " candles (" + std::to_string(bad) + " differ)");
        chk(swc::bvTxt(99) == "99+" && swc::bvTxt(150) == "99+" && swc::bvTxt(7) == "7" && swc::srTop(true, 21) == "SRc 21" && swc::srTop(false, 99) == "SR 99+", "SR 99+ / SRc 21 text"); }
    {   // (review) 5:00-5:30 PM before the new session's first candle: the last decision is kept (the key levels file has already rolled)
        const long long d0 = (long long)hg.bars.back().time / 86400 * 86400; swcTestClock = d0 + 17 * 3600 + 600;   // 5:10 PM
        mock::Bar b = hg.bars.back(); b.time += 180; b.volume = 5; hg.bars.push_back(b); burn(1.2); x->calc(0); burn(1.2); x->calc(0);
        chk(S->bsrM.size() == 7 && S->bsrN != S->E.B.size(), "5:10 PM, old session's candle: not recomputed, the 7 badges kept");
        b.time = (unsigned long)(d0 + 17 * 3600 + 180); b.open = b.high = b.low = b.close = 5.36f; b.volume = 40; hg.bars.push_back(b);   // the new session's first candle (5:03 PM)
        b.time += 180; hg.bars.push_back(b);   // forming
        swcTestClock = d0 + 17 * 3600 + 400; burn(1.2); x->calc(0); burn(1.2); x->calc(0);
        chk(S->bsrPrevM.size() == 7 && S->bsrM.empty(), "the new session's first candle closed: yesterday's 7 badges frozen, none today yet");
        sync(1); hg.draws.clear(); x->draw();
        chk(countPre(hg, "SR ") == 2 && countText(hg, "c") == 2 && countPre(hg, "SRc ") == 3, "the frozen badges are still drawn after the roll");
        {   // (2.6.1, Rassul 2026-12-17 18:14-18:19 CT "fix it": IRT reopened after the 5 PM roll lost the day's badges) a fresh start on the same chart in
            // the new session works the old session out from its own candles and the engine's key levels
            mock::Host h2 = hg; h2.data = nullptr; h2.draws.clear(); mock::current = &h2;
            SweepCobZig* y = static_cast<SweepCobZig*>(CreateExtension());
            y->calc(0); burn(1.2); y->calc(0); burn(1.2); y->calc(0);
            SWState* S2 = y->slot_.get(y, false);
            size_t np = 0; std::string g2; if (S2) for (const auto& kv : S2->bsrPast) for (const spm::Mark& m : kv.second) { if (!m.c) { ++np; g2 += std::string(m.self ? "SRc" : "SR") + "[" + m.lvl + "] "; } }
            sync(1); h2.draws.clear(); y->draw();
            std::printf("  fresh start after the roll: %s| drawn SR %d SRc %d c %d\n", g2.c_str(), countPre(h2, "SR "), countPre(h2, "SRc "), countText(h2, "c"));
            chk(S2 && S2->bsrM.empty() && np >= 4 && countPre(h2, "SR ") + countPre(h2, "SRc ") >= 4, "a fresh start in the new session: the old session's stop runs worked out and drawn");
            y->destroy(); delete y; mock::current = &hg; }
        hg.bars.pop_back(); hg.bars.pop_back(); hg.bars.pop_back(); swcTestClock = (long long)hg.bars.back().time + 1200;
        burn(1.2); x->calc(0); burn(1.2); x->calc(0);
        chk(S->bsrM.size() == 7 && S->bsrPrevM.empty(), "back to the old session (test only): recomputed, nothing frozen"); }
    // with today's Stop Spike journal present Price Wave stands aside (its journal is the one source)
    { std::ofstream j((flex + "\\StopSpike\\HG-180-2026-12-14.csv").c_str()); j << "VERSION,1.7.2\n"; }   // spm::pathOf joins with backslashes (Windows): the same name here
    burn(1.2); hg.bars.back().volume += 1; x->calc(0); burn(1.2); x->calc(0);
    chk(!S->bsrOn && S->bsrM.empty(), "today's Stop Spike journal present: Price Wave's own badges off");
    hg.draws.clear(); x->draw();
    { std::string all; for (const mock::Draw& d : hg.draws) if (d.type == "text" && (d.text.compare(0, 3, "SR ") == 0 || d.text.compare(0, 4, "SRc ") == 0 || d.text == "c")) all += d.text + "@" + std::to_string(d.x) + " "; std::printf("texts2: %s\n", all.c_str()); }
    chk(countPre(hg, "SR ") == 0 && countPre(hg, "SRc ") == 0, "nothing drawn from an empty journal");
    std::remove((flex + "\\StopSpike\\HG-180-2026-12-14.csv").c_str());
    x->destroy(); delete x;
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
