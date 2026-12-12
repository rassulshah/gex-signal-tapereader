// t_lqp_host.cpp -- lsLiqProfile 1.6.0's LRA_LCD_ record lifecycle on the mock SDK (no MBO: zero boxes, the record itself): published for Price
// Wave's Rly, cleared when the wave goes, back, cleared (not re-stamped) when the chart can no longer be identified, a symbol change, removal.
// Written by the independent review (2026-12-11), its identify() finding turned into a check.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unknown-pragmas
//     -Wno-delete-non-virtual-dtor -Imock -I.. t_lqp_host.cpp ; run from tests_liqprofile (about 10 s: the 2 s throttles are waited out)
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../LiqProfile.cpp"
#include <cstdio>
#include <ctime>
#include <thread>
#include <chrono>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %d  %s\n", __LINE__, #c); } } while (0)
static std::string K(const char* p, const mock::Host& H) { return bb::key(p, H.symbol, H.seconds, H.chart); }
static void cyc(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); x->calc(0); x->draw(); }
static long long chartNowDbg(LQState* S) { return lqNowLocal() + S->tzOff; }
static void nap(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
int main() {
    unsetenv("USERPROFILE");
    mock::Host es; es.symbol = "ESZ26"; es.root = "ES"; es.chart = "es3"; es.seconds = 180; es.tick = 0.25f;
    const unsigned long now = (unsigned long)lqNowLocal(); const unsigned long t0 = (now / 180) * 180 - 180 * 60;
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)(i + 1) * 180; b.open = 104; b.high = 106; b.low = 103; b.close = 105; es.bars.push_back(b); }
    es.bars[40].low = 100; es.bars[50].high = 112;   // Rly 100 (bar 40) -> 112 (bar 50)
    auto pba = [&](const mock::Host& H) { return std::to_string(lqMs()) + "|1,100,112," + std::to_string(H.bars[50].time) + ",x"; };
    bb::bbSet(K("LRA_PBA_", es), pba(es));
    mock::current = &es; cppExtension* x = CreateExtension(); x->setup(); x->init();
    cyc(x, es);
    std::string v; lqc::Col c; std::string why;
    CHECK(bb::bbGet(K("LRA_LCD_", es), v) && lqc::dec(v, lqMs(), 30000, c, why));
    std::printf("record: %s | %s\n", v.c_str(), why.c_str());
    { LQState* S = static_cast<LQState*>(es.data); std::printf("keyed %d tools %zu pw %d note %s prof %zu ok %d n %ld now %lld t2 %lld lcdOk %d\n", S->keyed, S->tools.size(), S->pwIdx, S->pwNote.c_str(), S->prof.size(), S->prof.empty() ? -1 : (int)S->prof[0].ok, S->n, chartNowDbg(S), (long long)es.bars[50].time, S->lcdOk); }
    CHECK(c.dir == 1 && c.org == 100 && c.ext == 112 && c.t2 == (long long)es.bars[50].time);
    // the wave disappears (Price Wave signal removed): after the 2 s tool / profile throttles the record clears
    bb::bbSet(K("LRA_PBA_", es), std::string()); nap(2100); cyc(x, es);
    CHECK(!bb::bbGet(K("LRA_LCD_", es), v));
    // back
    bb::bbSet(K("LRA_PBA_", es), pba(es)); nap(2100); cyc(x, es);
    CHECK(bb::bbGet(K("LRA_LCD_", es), v) && !v.empty());
    // identify() fails after being keyed (tick unusable): calc stops, draw keeps re-stamping the OLD record
    es.tick = 0.0f; bb::bbSet(K("LRA_PBA_", es), std::string());
    for (int k = 0; k < 3; ++k) { nap(1100); mock::current = &es; es.draws.clear(); x->calc(0); x->draw(); }
    { long long st = bb::stampOf(v); std::string v2; const bool has = bb::bbGet(K("LRA_LCD_", es), v2); const long long st2 = has ? bb::stampOf(v2) : -1;
      (void)st; (void)st2; CHECK(!has); }   // (1.6.0 review) cleared, never re-stamped by draw
    es.tick = 0.25f;
    // symbol change: old key cleared, new key published
    const std::string oldK = K("LRA_LCD_", es);
    bb::bbSet(K("LRA_PBA_", es), pba(es)); nap(2100); cyc(x, es);
    es.symbol = "ESH27"; bb::bbSet(K("LRA_PBA_", es), pba(es)); nap(1100); cyc(x, es);
    CHECK(!bb::bbGet(oldK, v)); CHECK(bb::bbGet(K("LRA_LCD_", es), v) && !v.empty());
    // removal
    mock::current = &es; x->destroy(); CHECK(!bb::bbGet(K("LRA_LCD_", es), v)); CHECK(!bb::bbGet(K("LRA_LVW_", es), v));
    delete static_cast<LiqProfile*>(x);
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", checks, fails); return fails ? 1 : 0;
}
