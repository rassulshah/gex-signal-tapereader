// t_h42200.cpp - Price Wave 2.20.0 (Rassul 2026-12-24 19:29 CT "yes move to 4h"): lsPriceWaveHTF on a 240-MINUTE chart - its pullback tests show, it posts its levels (LRA_HTL_)
// and its colour (LRA_PWR_<MKT>_14400); a 180-minute chart still shows its own tests but posts nothing any more; the 3-minute label reads "4H".
// g++ -std=c++17 -w -DLSPERF_FAKE -DHB_FAKE -I../tests_liqprofile/mock -I.. t_h42200.cpp -o x && ./x   (run from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_TEST_CLOCK 1
// (2026-12-26, Price Wave 2.24.0) no Buy / Sell badge, dot or painted candle in the code any more
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static void load(mock::Host& h) { std::ifstream in("nq4h_1224_bars.txt"); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "h42200_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    const std::string key = bb::key("LRA_HTL_", "NQH7", 0, std::string());
    int tests4 = 0, tests3 = 0;
    for (const int per : { 14400, 10800 }) {
        mock::Host es; es.symbol = "NQH7"; es.root = "NQ"; es.chart = per == 14400 ? "es4h" : "es3h"; es.seconds = per; es.tick = 0.25f; es.barW = 12; es.priceBase = 26800.0f; es.ppp = 0.3f; mock::current = &es; load(es); chk(es.bars.size() > 150, "the NQ 4-hour candles loaded: " + std::to_string(es.bars.size()));
        es.visFrom = (int)es.bars.size() - 160; es.xFrom = es.visFrom; es.visTo = (int)es.bars.size() - 1; es.barW = 7; { float lo = 1e9f, hi = 0; for (int i = es.visFrom; i <= es.visTo; ++i) { lo = std::min(lo, es.bars[(size_t)i].low); hi = std::max(hi, es.bars[(size_t)i].high); } es.priceBase = lo; es.ppp = 600.0f / (hi - lo); } swcTestClock = (long long)es.bars.back().time + 1200; bb::bbSet(key, std::string()); const std::string kw = bb::key("LRA_PWR_", "NQ", per, std::string()); bb::bbSet(kw, std::string());
        SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); burn(1.2); x->calc(0); burn(1.2); x->calc(0); es.draws.clear(); x->draw(); SWState* S = x->slot_.get(x, false); chk(S && S->tlOk, std::to_string(per) + ": the chart's own colours are known (the tests' gate)");
        const long long t0 = (long long)es.bars[es.bars.size() - 5].time; std::string pa; bb::bbGet(bb::key("LRA_PBA_", "NQH7", per, es.chart), pa); const std::vector<std::string> pf = bb::split(pa.substr(pa.find('|') == std::string::npos ? 0 : pa.find('|') + 1), ',', 12); chk(pf.size() >= 4, "the chart has a wave: " + pa);
        const double wo = pf.size() > 2 ? std::atof(pf[1].c_str()) : 0, we = pf.size() > 2 ? std::atof(pf[2].c_str()) : 0, lp = std::round((wo + we) * 2) / 4; bb::bbSet(bb::key("LRA_LPC_", "NQH7", per, es.chart), std::to_string(swcSteady()) + "|" + (pf.empty() ? "1" : pf[0]) + "|" + pf[1] + "|" + pf[2] + "|0.15|" + std::to_string(t0) + ":" + std::to_string(lp)); burn(1.2); x->calc(0); es.draws.clear(); x->draw();
        std::map<std::string, int> w; for (const auto& d : es.draws) if (d.type == "text") ++w[d.text]; int n = 0; { const swc::Engine LV = swc::liveView(S->E, nullptr); for (const swc::Wave& q : LV.W) if (q.tst || q.bkt || q.tpoc || q.tlpoc || q.toi) ++n; }   /* (2.24.0) from the engine: only the Buy / Sell badges were on this view */ (per == 14400 ? tests4 : tests3) = n; for (const auto& q : w) if (q.second > 0 && q.first.size() < 9 && q.first.find_first_of("0123456789") == std::string::npos) std::printf("%s x%d  ", q.first.c_str(), q.second); std::printf("(%d)\n", per);
        std::string v; bb::bbGet(key, v); swc::HtfLv h; std::string why; const bool got = swc::decHtl(v, swcSteady(), 900000, h, why);
        if (per == 14400) { chk(got && (h.P > 0 || h.lpoc == lp) && h.atr > 0, "the 4-hour chart posts its levels to the 3-minute chart: " + v); const long long ms1 = h.ms; burn(5.6); x->calc(0); std::string v2; bb::bbGet(key, v2); swc::HtfLv h2; chk(swc::decHtl(v2, swcSteady(), 900000, h2, why) && h2.ms >= ms1 + 5000, "re-stamped without a draw");
            std::string p; bb::bbGet(kw, p); int st = 9; chk(swc::decPwr(p, swcSteady(), 600000, st) && st >= -1 && st <= 1, "its colour is posted: " + p); chk(swc::htfLvText("P", lp, lp + 5, h.atr, 0.25, false).find("4H P ") == 0, "the label: " + swc::htfLvText("P", lp, lp + 5, h.atr, 0.25, false)); }
        else chk(v.empty(), "a 180-minute chart posts no levels any more: " + v);
        x->destroy(); delete x; }
    chk(tests4 > 0, "pullback tests on the 240-minute chart: " + std::to_string(tests4)); chk(tests4 == tests3, "the same candles give the same tests on a 180-minute chart (" + std::to_string(tests3) + ")");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
