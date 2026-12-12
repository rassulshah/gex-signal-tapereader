// t_lcslot.cpp -- the Limit Profile 2.94.0 room rule for the Liquidity Profile column, on ColumnBoard 1.12.0's layout (as DealerProfile::columns()):
// the published Levels width includes the 130 px column only when the laid-out Levels box keeps Key Levels >= 120 px; else it is dropped first
#include "../ColumnBoard.h"
#include <cstdio>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL %d %s\n", __LINE__, #c); } } while (0)
static int levelsW(int lc, int opt, int lv) { return std::min(cb::range(cb::LEVELS).hi, 170 + lc + opt + lv); }   // lvlW(): Key Levels 170 + the slots
struct R { int published, lc, keys; };
static R run(int axisR, int lc, int opt, int lv, int delta) {
    cb::In in; in.paneL = 0; in.paneT = 0; in.paneB = 1000; in.axisR = axisR; in.levels = true; in.levelsW = levelsW(lc, opt, lv); in.dealer = false; in.delta = delta > 0; in.deltaW = delta;
    cb::Layout L = cb::layout(in);
    if (lc > 0 && L.ok && L.levels.w() < lc + opt + lv + 120) { lc = 0; in.levelsW = levelsW(lc, opt, lv); L = cb::layout(in); }
    return R{ in.levelsW, lc, L.levels.w() - lc - opt - lv };
}
int main() {
    CHECK(cb::range(cb::LEVELS).hi == 760 && std::string(cb::VERSION) == "1.12.0");
    R a = run(2000, 130, 240, 92, 0); CHECK(a.published == 632 && a.lc == 130 && a.keys == 170);   // a wide chart: all of it
    R b = run(2000, 0, 240, 92, 0); CHECK(b.published == 502 && b.keys == 170);                      // no column on the chart: as before (2.93.0)
    R c = run(700, 130, 240, 92, 80); CHECK(c.lc == 0 && c.published == 502);                         // squeezed: the column dropped before publishing
    R d = run(2000, 130, 240, 92, 80); CHECK(d.lc == 130 && d.keys == 170);                           // with a Delta column, still room
    std::printf("%s: %d checks, %d failed\n", fails ? "FAILED" : "ALL PASS", n, fails); return fails ? 1 : 0;
}
