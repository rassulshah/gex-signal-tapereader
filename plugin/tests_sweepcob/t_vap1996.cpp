// t_vap1996.cpp - Price Wave 1.99.6 (Rassul 2026-12-15 16:36 CT "why is linnsofit irt crashing.. fix it .. and check for memory leaks and see if
// there is any code you made that is crashing it"): IRT froze while downloading months of ticks - 1.99.4's delta fill asked for the volume at
// price of 600 candles (75 days on the 3-hour chart). Now: no candle older than SWC_VAP_REACH is ever asked for (3-hour 120), the delta fill
// reads the last 40 3-hour candles, 60 a pass, a candle not loaded 3 tries, a failed pass waits 30 s. Host test on a 3-hour chart of 600 candles.
#define SWC_ZIG 1
#define SWC_HTF 1
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
int main() {
    setenv("TZ", "UTC", 1); tzset();
    const std::string root = "vap_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    mkdir(root.c_str(), 0755); mkdir((root + "/InvestorRT").c_str(), 0755); mkdir((root + "/InvestorRT/rtx").c_str(), 0755); mkdir(flex.c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    chk(SWC_VAP_REACH == 120 && SWC_DELTA_BARS == 40, "3-hour build: reach 120, delta fill 40");
    mock::Host es; es.symbol = "ESH7"; es.root = "ES"; es.chart = "es3h"; es.seconds = 10800; es.tick = 0.25f; es.barW = 2; es.priceBase = 6900.0f; mock::current = &es;
    const unsigned long t0 = 1790000000UL - 1790000000UL % 10800;
    for (int i = 0; i < 600; ++i) { mock::Bar b; b.time = t0 + (unsigned long)i * 10800; const float p = 7000.0f + 40.0f * (float)std::sin(i / 7.0) + (float)(i % 5);
        b.open = p; b.high = p + 12; b.low = p - 12; b.close = p + (i % 2 ? 4.0f : -4.0f); b.volume = 1000;
        b.rows.push_back(mock::Price(p, 500 + (i % 3) * 10, 500, 1000)); es.bars.push_back(b); }
    es.visFrom = 0; es.visTo = 599; swcTestClock = (long long)es.bars.back().time + 1200;
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension());
    for (int k = 0; k < 4; ++k) { x->calc(0); burn(0.3); es.draws.clear(); x->draw(); }
    SWState* S = x->slot_.get(x, false);
    chk(S && S->E.B.size() >= 590, "the 3-hour chart loaded: " + std::to_string(S ? S->E.B.size() : 0));
    if (S) {
        const int n = (int)S->E.B.size(); const long long tOld = S->E.B[(size_t)(n - SWC_DELTA_BARS)].t;
        bool fresh = true; for (const auto& kv : S->dl) if (kv.first < tOld) fresh = false;
        chk(!S->dl.empty() && (int)S->dl.size() <= SWC_DELTA_BARS && fresh, "the delta fill read only the newest 40 candles: " + std::to_string(S->dl.size()));
        // the reach: an old candle is "not loaded" without asking IRT; a recent one asks IRT
        cppExtension::RTARRAYP vap(barVolumeProfile); cppExtension::BARSTATISTICS st; const int c0 = es.statsCalls;
        chk(swcVapAt(*S, n - SWC_VAP_REACH - 1, &vap, &st) == -3 && es.statsCalls == c0, "a candle 121 back: not asked for");
        chk(swcVapAt(*S, 0, &vap, &st) == -3 && es.statsCalls == c0, "the first candle (600 back): not asked for");
        chk(swcVapAt(*S, n - 1, &vap, &st) > 0 && es.statsCalls == c0 + 1, "the newest candle: asked for");
        chk(swcVapAt(*S, n - SWC_VAP_REACH, &vap, &st) > 0, "120 back: asked for");
        // every volume-at-price read the plugin made reached at most 120 candles back: the per-pass calls stay bounded
        const int c1 = es.statsCalls; for (int k = 0; k < 3; ++k) { burn(0.3); x->calc(0); es.draws.clear(); x->draw(); }
        chk(es.statsCalls - c1 < 3 * 400, "later passes: bounded reads (" + std::to_string(es.statsCalls - c1) + ")");
        // a candle whose volume at price fails: tried 3 times, then left alone
        for (int i = 0; i < 600; ++i) es.bars[(size_t)i].failStats = true;
        S->dl.clear(); S->dlTry.clear(); S->dlFailed = false;
        for (int k = 0; k < 6; ++k) { S->dlMs = -100000; x->calc(0); }
        int maxTry = 0; for (const auto& kv : S->dlTry) maxTry = std::max(maxTry, kv.second);
        chk(S->dl.empty() && maxTry == 3, "a candle not loaded: 3 tries, then given up (max " + std::to_string(maxTry) + ")");
        const int c2 = es.statsCalls; S->dlMs = -100000; x->calc(0); chk(es.statsCalls - c2 < 200, "given-up candles are not asked again by the delta fill");
    }
    mock::current = &es; x->destroy(); delete x;
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
