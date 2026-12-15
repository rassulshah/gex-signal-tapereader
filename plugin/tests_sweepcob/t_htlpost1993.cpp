// t_htlpost1993.cpp - Price Wave 1.99.3 review L7 / L5 / M4: the POSTING side - Price Wave HTF on a 3-hour ES chart (Dec 14 bars) posts LRA_HTL_
// with the column's LPoc and its box; only a 3-hour chart posts (a daily chart does not); calc re-stamps the last post every 5 s (an unpainted
// 3-hour chart keeps the 3-minute lines); the value decodes.
// g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation -Wno-unknown-pragmas
//   -I../tests_liqprofile/mock -I.. t_htlpost1993.cpp -o x && ./x   (run from tests_sweepcob)
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static void load(mock::Host& h) { std::ifstream in("es3h_1214_bars.txt"); long long t; double o, hi, l, c, v;
    while (in >> t >> o >> hi >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); } }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "htlpost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string key = bb::key("LRA_HTL_", "ESH7", 0, std::string());
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3h"; es.seconds = 10800; es.tick = 0.25f; es.barW = 12; es.priceBase = -6900.0f; mock::current = &es;
    load(es); chk(es.bars.size() > 30, "the ES 3-hour bars loaded: " + std::to_string(es.bars.size()));
    es.visFrom = 0; es.visTo = (int)es.bars.size() - 1; swcTestClock = (long long)es.bars.back().time + 1200;
    bb::bbSet(key, std::string());
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    x->calc(0); burn(1.2); x->calc(0); burn(1.2); x->calc(0); es.draws.clear(); x->draw();
    const long long t0 = (long long)es.bars[es.bars.size() - 5].time;
    bb::bbSet(bb::key("LRA_LPC_", "ESH7", 10800, "es3h"), std::to_string(swcSteady()) + "|-1|7368|6990.5|0.15|" + std::to_string(t0) + ":7120.5");
    burn(1.2); x->calc(0); es.draws.clear(); x->draw();
    std::string v; bb::bbGet(key, v); swc::HtfLv h; std::string why;
    chk(swc::decHtl(v, swcSteady(), 900000, h, why) && h.lpoc == 7120.5 && h.dir == -1 && h.bLo < 7120.5 && h.bHi > 7120.5 && h.atr > 0 && h.act == 1,
        "the 3-hour chart posts the column's LPoc 7120.5 in its box, the 3-hour ATR, active: " + v);
    const long long ms1 = h.ms;
    // M4: no draw for 6 s - calc re-stamps it
    burn(5.6); x->calc(0); std::string v2; bb::bbGet(key, v2); swc::HtfLv h2;
    chk(swc::decHtl(v2, swcSteady(), 900000, h2, why) && h2.ms >= ms1 + 5000 && h2.lpoc == 7120.5, "calc re-stamped the post without a draw (an unpainted 3-hour chart keeps the 3-minute lines)");
    x->destroy(); delete x;
    // L5: a daily chart of the same contract does not post
    bb::bbSet(key, std::string());
    mock::Host dy = es; dy.chart = "esD"; dy.seconds = 86400; dy.draws.clear(); mock::current = &dy;
    SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension());
    bb::bbSet(bb::key("LRA_LPC_", "ESH7", 86400, "esD"), std::to_string(swcSteady()) + "|-1|7368|6990.5|0.15|" + std::to_string(t0) + ":7120.5");
    y->calc(0); burn(1.2); y->calc(0); y->draw(); burn(5.6); y->calc(0); y->draw();
    std::string v3; bb::bbGet(key, v3); chk(v3.empty(), "a daily chart of the same contract posts nothing");
    y->destroy(); delete y;
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
