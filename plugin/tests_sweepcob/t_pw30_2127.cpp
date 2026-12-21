// t_pw30_2127.cpp - Price Wave 2.12.7 (Rassul 2026-12-19 10:49 CT "also make the price wave so it works on 30 min and 60 min charts", 10:5x "Like
// the 3-hour", "3-bar"): lsPriceWaveHTF on a 30 / 60-minute chart runs the 3-hour rules (Engine::htf() = htfMode and 30 minutes or slower).
// GC 60-minute candles Nov 16 - Dec 18 (built from IRT's 3-minute candles, END times); mock-SDK host test (run from tests_sweepcob).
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
    setvbuf(stdout, nullptr, _IONBF, 0); setenv("TZ", "UTC", 1); tzset();
    chk(std::string(swc::VERSION) == "2.13.9", std::string("Price Wave ") + swc::VERSION);
    auto H = [](bool mode, int spb) { swc::Engine E; E.htfMode = mode; E.setMarket("GC", 0.1, spb); return E.htf(); };
    chk(H(true, 1800) && H(true, 3600) && H(true, 10800), "lsPriceWaveHTF: the 3-hour rules on 30-min, 60-min and 3-hour charts");
    chk(!H(true, 900) && !H(true, 180), "15-min and 3-min charts: not");
    chk(!H(false, 3600) && !H(false, 1800), "the normal Price Wave (lsSweepCobZig) on a 30 / 60-min chart: not (as before)");
    const std::string root = "pw30_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    mock::Host gc; gc.symbol = "QGCG7"; gc.root = "GC"; gc.chart = "gc60"; gc.seconds = 3600; gc.tick = 0.1f; gc.barW = 12; mock::current = &gc;
    { std::ifstream in("gc60_1218.txt"); long long t; double o, h, l, c, v;
      while (in >> t >> o >> h >> l >> c >> v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)h; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v;
          const int n = std::max(1, (int)std::lround((h - l) / 0.1) + 1); const long each = std::max(1L, (long)std::lround(v / n));
          for (int i = 0; i < n; ++i) b.rows.push_back(mock::Price((float)(l + i * 0.1), each / 2, each - each / 2, each)); gc.bars.push_back(b); } }
    const int n = (int)gc.bars.size(); chk(n > 500, "fixture " + std::to_string(n) + " 60-minute candles");
    const int vf = n - 72; float hi = -1e9f, lo = 1e9f; for (int i = vf; i < n; ++i) { hi = std::max(hi, gc.bars[(size_t)i].high); lo = std::min(lo, gc.bars[(size_t)i].low); }
    gc.paneTop = 0; gc.paneBottom = 900; gc.paneLeft = 0; gc.paneRight = 50 + 72 * 12 + 260; gc.scaleLeft = gc.paneRight - 20; gc.ppp = 820.0f / (hi - lo); gc.priceBase = lo - 40.0f / gc.ppp;
    gc.visFrom = vf; gc.visTo = n - 1; gc.xFrom = vf; swcTestClock = (long long)gc.bars.back().time + 60;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    for (int k = 0; k < 4; ++k) { x->calc(0); burn(0.25); gc.draws.clear(); x->draw(); }
    SWState* S = x->slot_.get(x, false);
    chk(S && S->E.htf() && S->E.perSec == 3600, "the engine runs the 3-hour rules on the 60-minute chart");
    int piv = 0, p = 0, ratio = 0; for (const mock::Draw& d : gc.draws) if (d.type == "text") { const std::string& s = d.text;
        if (s.size() >= 6 && s.find('.') == s.size() - 2 && s.find_first_not_of("0123456789.") == std::string::npos) ++piv;   // a GC pivot price, 1 decimal ("3739.1")
        if (s.find("% POC ") != std::string::npos) ++p; if (s.size() >= 2 && s.back() == 'x' && s[0] >= '0' && s[0] <= '9') ++ratio; }
    chk(piv >= 8, "the ZigZag pivots carry their prices, 1 decimal (" + std::to_string(piv) + ")");
    chk(p >= 1 && ratio >= 4, "block profiles with their box ratios and P (" + std::to_string(p) + " P, " + std::to_string(ratio) + " ratios)");
    bool noRatio = true; if (S) for (const swc::Wave& w : S->V.W) (void)w; for (const mock::Draw& d : gc.draws) if (d.type == "text" && (d.text == "Cob" || d.text == "Lvp")) noRatio = false;
    chk(noRatio, "no 3-minute-only badges (Cob / Lvp)");
    bool h30 = false; for (const mock::Draw& d : gc.draws) if (d.type == "box" && (d.color == (COLOR)swc::C_H30_UP || d.color == (COLOR)swc::C_H30_DN)) h30 = true;
    chk(!h30, "no 30-minute candles behind a 60-minute chart");
    x->destroy(); delete x;
    std::printf("t_pw30_2127: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
