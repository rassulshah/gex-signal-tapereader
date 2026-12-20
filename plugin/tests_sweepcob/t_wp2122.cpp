// t_wp2122.cpp - Price Wave 2.12.2 (Rassul 2026-12-18 19:35 CT, GC 3-minute "why doesn't this have the profile" - the 10:09 -> 10:27 AM Rly, 2.1):
// the block profiles (wpAll) and the P of the Tpoc (pocFill) were built at most 4 waves per update; after his restart at 17:48 on a CLOSED market
// IRT calls calc about once, so only the day's 4 oldest waves (7:39 Cob, 8:24 / 9:06 / 9:45 BO) got a profile and the 10:09 Rly did not.
// Now a candle budget (swc::WP_BUDGET_BARS) per update builds the whole day in ONE update, and a new P rebuilds the live view in the same update.
// GC Dec 14 5 PM - Dec 18 4 PM 3-minute candles (his chart's, = IRT's ChartView export), volume at price spread over each candle's range;
// ONE calc() then draw(), the clock at 7:35 PM (closed market). Mock-SDK host test (run from tests_sweepcob).
#define SWC_ZIG 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    chk(std::string(swc::VERSION) == "2.13.8" && swc::WP_BUDGET_BARS == 1500, std::string("Price Wave ") + swc::VERSION + ", budget " + std::to_string(swc::WP_BUDGET_BARS) + " candles an update");
    const std::string root = "wp2122_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host gc; gc.symbol = "QGCG7"; gc.root = "GC"; gc.chart = "gc3m"; gc.seconds = 180; gc.tick = 0.1f; gc.barW = 8; gc.priceBase = 3600.0f; gc.ppp = 10.0f; mock::current = &gc;
    { std::ifstream in("gc3m_1218_1600.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v;
          const int n = std::max(1, (int)std::lround((h - l) / 0.1) + 1); const long each = std::max(1L, (long)std::lround(v / n));
          for (int i = 0; i < n; ++i) b.rows.push_back(mock::Price((float)(l + i * 0.1), each / 2, each - each / 2, each));   // volume at price over the candle's range
          gc.bars.push_back(b); } }
    chk(gc.bars.size() == 1840, "fixture loaded: " + std::to_string(gc.bars.size()) + " candles");
    const long long t0845 = 1797583500, t1009 = 1797588540;   // Dec 18 8:45 AM and 10:09 AM (candle END, local)
    int i0845 = -1; for (size_t i = 0; i < gc.bars.size(); ++i) if ((long long)gc.bars[i].time == t0845) i0845 = (int)i;
    gc.visFrom = i0845; gc.visTo = i0845 + 45; gc.xFrom = i0845;   // his screenshot: 8:45 - 11:00 AM
    swcTestClock = 1797622500;   // 7:35 PM: the market closed
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    x->calc(0);   // ONE update - all a closed market gives after a restart
    gc.draws.clear(); x->draw();
    SWState* S = x->slot_.get(x, false);
    chk(S && S->vOk, "the live view is built");
    if (!S || !S->vOk) { std::printf("t_wp2122: %d pass, %d fail\n", np, nf); return 1; }
    const std::vector<int> K = swc::blockWaves(S->V); int built = 0, bars = 0, kR = -1;
    for (int k : K) { const swc::Wave& w = S->V.W[(size_t)k]; const long long ts = S->V.B[(size_t)w.s].t; const auto it = S->wpAll.find(ts);
        bars += w.e - w.s + 1; if (it != S->wpAll.end() && it->second.ok) ++built;
        if (ts == t1009) kR = k;
        std::printf("  wave %lld dr %.1f rly %d cob %d bko %d -> %s\n", ts, w.dr, (int)w.rly, (int)w.cob, (int)w.bko, it == S->wpAll.end() ? "no profile" : it->second.ok ? ("P " + std::to_string(it->second.pocPx)).c_str() : it->second.why.c_str()); }
    chk(K.size() > 4, "today has more than 4 block-profile waves (" + std::to_string(K.size()) + ") - the old 4-a-update cap left some out");
    chk(built == (int)K.size(), "every one has its profile after ONE update (" + std::to_string(built) + " of " + std::to_string(K.size()) + ")");
    chk(bars <= swc::WP_BUDGET_BARS, "the whole day is " + std::to_string(bars) + " candles - inside one update's budget");
    chk(kR >= 0 && S->V.W[(size_t)kR].rly, "the 10:09 -> 10:27 AM wave is a Rly");
    if (kR >= 0) { const auto it = S->wpAll.find(t1009); const bool ok = it != S->wpAll.end() && it->second.ok;
        chk(ok && it->second.pocPx >= 3653.3 - 1e-6 && it->second.pocPx <= 3661.8 + 1e-6, "its P is between the origin 3653.3 and the 50% 3661.8 (" + (ok ? std::to_string(it->second.pocPx) : std::string("none")) + ")");
        bool lab = false; if (ok) { const std::string want = swc::wpPocText(it->second, gc.tick) + " \xB7 "; for (const mock::Draw& d : gc.draws) if (d.type == "text" && d.text.compare(0, want.size(), want) == 0) lab = true; }
        chk(lab, "(2.13.8) its label \"<NN>% POC <price> \xB7 <lots>\" is drawn on the chart"); }
    // the P of the Tpoc for every finished wave of the last 600 candles in the same update, and the live view rebuilt with them at once
    { int need = 0, have = 0; const int nE = (int)S->E.B.size(); const long long tc = S->E.B[(size_t)std::max(0, nE - 600)].t;
      for (size_t k = 0; k < S->V.W.size(); ++k) { const swc::Wave& w = S->V.W[k]; if (!swc::parW(w) || !swc::waveDone(S->V, k) || w.s < 0 || w.e <= w.s || w.e >= nE) continue;
          const long long ts = S->V.B[(size_t)w.s].t; if (ts < tc) continue; ++need; if (S->E.poc.count(ts)) ++have; }
      chk(need > 4 && have == need, "every finished Rly / Cob / BO wave of the last 600 candles has its P (" + std::to_string(have) + " of " + std::to_string(need) + ")"); }
    chk(!S->vForce, "no rebuild left waiting for the next update");
    { const swc::Engine V2 = swc::liveView(S->E, &S->formBar); int a = 0, b = 0, same = 1;
      for (size_t k = 0; k < V2.W.size() && k < S->V.W.size(); ++k) { a += V2.W[k].tpoc; b += S->V.W[k].tpoc; if (V2.W[k].tpoc != S->V.W[k].tpoc) same = 0; }
      chk(same && V2.W.size() == S->V.W.size(), "the live view already has every Tpoc a full rebuild gives (" + std::to_string(b) + " = " + std::to_string(a) + ")"); }
    mock::current = &gc; x->destroy(); delete x;
    std::printf("t_wp2122: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
