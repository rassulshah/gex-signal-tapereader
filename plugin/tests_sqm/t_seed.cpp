// SRLogic 1.2.1: the normal after a restart. No seed = the old rule (1.0 with no candles); a seed fills the window; an old seed is ignored;
// the engine's own candles replace the seed one by one.
#define private public
#include "SRLogic.h"
#undef private
#include <iostream>
static int fails = 0;
static void eq(double a, double b, const char* w) { if (a < b - 1e-9 || a > b + 1e-9) { ++fails; std::cout << "FAIL " << w << ": " << a << " want " << b << "\n"; } }
int main() {
    { sr::Engine e; sr::Bar b; b.end = 10000; e.bars.push_back(b); eq(e.normOf(0, 0), 1.0, "no seed, no candles"); eq(e.normKnown(0, 0) ? 1 : 0, 0, "no seed: not known"); }
    { sr::Engine e; sr::Bar b; b.end = 10000; e.bars.push_back(b); e.seedNorm({ 10, 12, 0, 14, 16 }, { 5, 5, 5, 5, 5 }, 9820);
      eq(e.normOf(0, 0), 13.0, "seeded median (zeros skipped)"); eq(e.normOf(1, 0), 5.0, "seeded other side"); eq(e.normKnown(0, 0) ? 1 : 0, 1, "seeded: known");
      e.pmax_[0].push_back(40); e.pmax_[1].push_back(0); eq(e.normOf(0, 1), 14.0, "own candle joins the seed"); }
    { sr::Engine e; sr::Bar b; b.end = 10000 + 5 * 3600; e.bars.push_back(b); e.seedNorm({ 10, 12, 14 }, { 5, 5, 5 }, 9820); eq(e.normOf(0, 0), 1.0, "seed older than 4 hours ignored"); }
    { sr::Engine e; sr::Bar b; b.end = 10000; e.bars.push_back(b); e.seedNorm({ 100, 100, 100 }, { 1, 1, 1 }, 9820); for (int i = 0; i < e.P.normBars; ++i) e.pmax_[0].push_back(8);
      eq(e.normOf(0, (size_t)e.P.normBars), 8.0, "a full window of own candles: the seed is gone"); }
    std::cout << (fails ? "FAILED " : "all passed ") << fails << "\n"; return fails ? 1 : 0;
}
