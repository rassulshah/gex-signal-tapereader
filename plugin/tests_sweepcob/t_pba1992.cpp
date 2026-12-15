// t_pba1992.cpp - Price Wave 1.99.2 (Rassul 2026-12-15 06:06-07:10 CT "build" the Liquidity Profile for the 3-hour chart): Price Wave HTF posts
// LRA_PBA_ for its chart - the latest Rly / Cob or wave over 3 ATR - so lsLiquidityColumn on the 3-hour chart has its wave. ES 3-hour, Dec 1-14.
// Mock-SDK host test (run from tests_sweepcob): g++ -std=c++17 -DLSPERF_FAKE -DHB_FAKE -fsanitize=address,undefined -Wall -Wextra
//   -Wno-misleading-indentation -Wno-unknown-pragmas -I../tests_liqprofile/mock -I.. t_pba1992.cpp -o x && ./x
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
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "pbahost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3h"; es.seconds = 10800; es.tick = 0.25f; es.barW = 12; es.priceBase = -6900.0f; mock::current = &es;
    { std::ifstream in("es3h_1214_bars.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; es.bars.push_back(b); } }
    es.visFrom = 0; es.visTo = (int)es.bars.size() - 1;
    swcTestClock = (long long)es.bars.back().time + 1200;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    x->calc(0); burn(1.2); x->calc(0); burn(1.2); x->calc(0); es.draws.clear(); x->draw();
    std::string v; const bool got = bb::bbGet(bb::key("LRA_PBA_", "ESH7", 10800, "es3h"), v);
    chk(got && !v.empty(), "Price Wave HTF posted LRA_PBA_ for its 3-hour chart: " + v);
    // (review H4) the down Rly 7368 -> 6990.5 is still active (its pullback 6990.5 -> 7197.75, 55%, is itself over 3 ATR, and the forming down
    // wave 7197.75 -> 7038.75 is over 3 ATR too): the Rly stays posted - its pullback's boxes / LPoc / TLpoc are needed now (was 1.99.2 draft: the forming wave)
    auto fields = [](const std::string& v) { const size_t b = v.find('|'); std::string f = b == std::string::npos ? std::string() : v.substr(b + 1);
        std::vector<std::string> F; size_t i = 0; while (i <= f.size()) { size_t e = f.find(',', i); if (e == std::string::npos) e = f.size(); F.push_back(f.substr(i, e - i)); i = e + 1; } return F; };
    std::vector<std::string> F = fields(v);
    chk(F.size() >= 8 && F[0] == "-1" && std::atof(F[1].c_str()) == 7368 && std::atof(F[2].c_str()) == 6990.5 && F[4] == "1", "the active down Rly 7368 -> 6990.5 stays posted (" + v + ")");
    chk(F.size() >= 8 && std::atof(F[6].c_str()) == 7197.75 && F[7] == "1", "its pullback's extreme 7197.75, confirmed");
    // the 3-minute keys of the same symbol are untouched (the key holds the bar size)
    std::string v3; chk(!bb::bbGet(bb::key("LRA_PBA_", "ESH7", 180, "es3h"), v3) || v3.empty(), "nothing posted under the 3-minute key");
    // (1.99.2, "add it to today's build") the 3-hour TLpoc: Price Wave HTF reads the 3-hour Liquidity column's LPoc record (LRA_LPC_ of ITS chart)
    { SWState* S = x->slot_.get(x, false);
      chk(S && S->E.lpf.dir == 0 && S->lpcWhy == "no Liquidity column", "no column yet: no LPoc feed (" + (S ? S->lpcWhy : std::string("-")) + ")");
      const long long t0 = (long long)es.bars[es.bars.size() - 5].time;
      bb::bbSet(bb::key("LRA_LPC_", "ESH7", 10800, "es3h"), std::to_string(swcSteady()) + "|-1|7197.75|7038.75|0.15|" + std::to_string(t0) + ":7120.5");
      burn(1.2); x->calc(0);
      chk(S && S->E.lpf.dir == -1 && S->lpcWhy == "live" && S->E.lpf.h.size() == 1 && S->E.lpf.h[0].second == 7120.5, "the 3-hour column's LPoc read: " + (S ? S->lpcWhy : std::string("-")));
      // the 3-minute key of the same chart is not read
      bb::bbSet(bb::key("LRA_LPC_", "ESH7", 10800, "es3h"), std::string()); bb::bbSet(bb::key("LRA_LPC_", "ESH7", 180, "es3h"), std::to_string(swcSteady()) + "|-1|7197.75|7038.75|0.15|" + std::to_string(t0) + ":7120.5");
      burn(1.2); x->calc(0); chk(S && S->E.lpf.dir == 0, "a 3-minute record is not the 3-hour chart's"); }
    x->destroy(); delete x;
    // (review H4) the reviewer's case: the last 6 candles cut - the Rly's pullback 6990.5 -> 7197.75 is the newest complete wave over 3 ATR
    // while the Rly's pullback still runs: the Rly stays posted (the draft flipped to the pullback)
    { mock::Host e2 = es; e2.chart = "es3hb"; e2.bars.resize(e2.bars.size() - 6); e2.visTo = (int)e2.bars.size() - 1; mock::current = &e2;
      swcTestClock = (long long)e2.bars.back().time + 1200;
      SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); burn(1.2); y->calc(0); burn(1.2); y->calc(0); e2.draws.clear(); y->draw();
      std::string v2; bb::bbGet(bb::key("LRA_PBA_", "ESH7", 10800, "es3hb"), v2); const std::vector<std::string> G = fields(v2);
      chk(G.size() >= 8 && G[0] == "-1" && std::atof(G[1].c_str()) == 7368 && std::atof(G[2].c_str()) == 6990.5, "6 candles earlier: still the Rly, not its pullback (" + v2 + ")");
      y->destroy(); delete y; }
    // (second review H4b) price runs on past the Rly's low (the forming candle 6980 < 6990.5): the Rly is no longer active, but its own pullback
    // (6990.5 -> 7197.75, over 3 ATR) is never posted in its place - the Rly stays posted, inactive
    { mock::Host e4 = es; e4.chart = "es3hd"; mock::Bar nb = e4.bars.back();
      nb.time += 10800; nb.open = 7095; nb.high = 7100; nb.low = 7000; nb.close = 7010; e4.bars.push_back(nb);
      nb.time += 10800; nb.open = 7010; nb.high = 7015; nb.low = 6980; nb.close = 6990; e4.bars.push_back(nb); e4.visTo = (int)e4.bars.size() - 1; mock::current = &e4;
      swcTestClock = (long long)e4.bars.back().time + 1200;
      SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); burn(1.2); y->calc(0); burn(1.2); y->calc(0); e4.draws.clear(); y->draw();
      std::string v4; bb::bbGet(bb::key("LRA_PBA_", "ESH7", 10800, "es3hd"), v4); const std::vector<std::string> G = fields(v4);
      chk(G.size() >= 8 && G[0] == "-1" && std::atof(G[1].c_str()) == 7368 && std::atof(G[2].c_str()) == 6990.5 && G[4] == "0",
          "a break of the Rly's low: still the Rly (inactive), never its own pullback 6990.5 -> 7197.75 (" + v4 + ")");
      y->destroy(); delete y; }
    // the Rly no longer active (a candle closes above its origin 7368): a complete wave over 3 ATR newer than it may be posted - never a forming one
    { mock::Host e3 = es; e3.chart = "es3hc"; mock::Bar nb = e3.bars.back(); nb.time += 10800; nb.open = 7050; nb.high = 7420; nb.low = 7040; nb.close = 7410; e3.bars.push_back(nb);
      nb.time += 10800; nb.open = 7410; nb.high = 7415; nb.low = 7380; nb.close = 7390; e3.bars.push_back(nb); e3.visTo = (int)e3.bars.size() - 1; mock::current = &e3;
      swcTestClock = (long long)e3.bars.back().time + 1200;
      SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); burn(1.2); y->calc(0); burn(1.2); y->calc(0); e3.draws.clear(); y->draw();
      std::string v3; bb::bbGet(bb::key("LRA_PBA_", "ESH7", 10800, "es3hc"), v3); const std::vector<std::string> G = fields(v3);
      const bool rlyGone = !(G.size() >= 8 && std::atof(G[1].c_str()) == 7368 && std::atof(G[2].c_str()) == 6990.5 && G[4] == "1");
      SWState* S3 = y->slot_.get(y, false); bool liveOk = true;
      bool isRly = false;
      if (S3 && S3->vOk && G.size() >= 4) { const long long te = std::atoll(G[3].c_str()); for (const swc::Wave& w : S3->V.W) if (w.e >= 0 && w.e < (int)S3->raw.size() && (long long)S3->raw[(size_t)w.e] == te) {
          if (w.rly || w.cob) isRly = true; else if (w.live) liveOk = false; } }
      chk(rlyGone && liveOk, "the Rly closed past its origin: no longer posted as active; a wave over 3 ATR is posted only once complete (" + v3 + (isRly ? ", a new Rly" : "") + ")");
      y->destroy(); delete y; }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
