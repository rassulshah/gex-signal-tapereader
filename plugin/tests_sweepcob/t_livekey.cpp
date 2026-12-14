// t_livekey.cpp - review 2026-12-13: Price Wave's live view (SweepCob.cpp live()) is rebuilt when the forming candle's VOLUME changes and after a
// replay of the bars, not only when the forming candle's high / low / close or the bar count change (the volume-based rules - the pullback limit's
// "more volume than the Rly", the Tpoc / TLpoc / Tor "less volume" tests - read the forming candle's volume in the live view).
// Mock-SDK host test (no IRT): g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-misleading-indentation
//   -Wno-unknown-pragmas -I../tests_liqprofile/mock -I.. t_livekey.cpp -o x && ./x   (run from tests_sweepcob)
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const char* m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m); c ? ++np : ++nf; }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }   // swcMs() is CPU time on Linux
int main() {
    const std::string root = "livekey_tmp"; mkdir(root.c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);   // no lsFlexLevels folder: nothing is written
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f; mock::current = &es;
    const unsigned long t0 = 1796900000UL - 1796900000UL % 180; float px = 6000;
    for (int i = 0; i < 160; ++i) { mock::Bar b; b.time = t0 + (unsigned long)i * 180; b.open = px; const float d = (float)((i * 37) % 11 - 5) * 0.25f; b.close = px + d;
        b.high = std::max(b.open, b.close) + 0.5f; b.low = std::min(b.open, b.close) - 0.5f; b.volume = 400 + (unsigned long)((i * 53) % 300); es.bars.push_back(b); px = b.close; }
    SweepCob* x = static_cast<SweepCob*>(CreateExtension());
    x->calc(0); SWState* S = x->slot_.get(x, false);
    chk(S && S->vOk && S->V.B.size() == es.bars.size() && S->V.B.back().v == (double)es.bars.back().volume, "the live view holds the forming candle");
    // 1. the forming candle trades 5000 more contracts at prices already inside it: high / low / close unchanged
    es.bars.back().volume += 5000; burn(0.3); x->calc(0);
    chk(S->V.B.back().v == (double)es.bars.back().volume, "a volume-only change of the forming candle rebuilds the live view (after the 250 ms throttle)");
    // 2. the history is replaced with the same number of bars and the same forming candle (a reload): the live view is rebuilt from the new bars
    for (mock::Bar& b : es.bars) b.time -= 180UL * 480; burn(0.3); x->calc(0);
    chk(S->E.B.front().t == S->V.B.front().t, "after a replay of the bars the live view is the new bars' (no stale copy)");
    x->destroy(); delete x;
    std::printf("%s %d pass, %d fail\n", nf ? "FAILED" : "ALL PASS", np, nf); return nf ? 1 : 0;
}
