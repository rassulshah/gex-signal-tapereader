#include "IRTReaderLogic.h"
#include <cstdio>
#include <string>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
// (0.8.7) one IRT launch of depthOpen: the guard file (exists / content) -> book open, then feed open; crashAt = which open stops IRT
// (0 none, 1 book, 2 feed); returns 0 = both opened, 1 = blocked, 2 = IRT stopped (the guard left behind with its count)
struct Disk { bool exists = false; std::string content; long long age = 60; };
static int launch(Disk& d, int crashAt, bool rth = false, bool bookOn = true)
{
    int carried = 1, nt = 1;
    const char* what[2] = { "MARKET_DEPTH", "DEPTH_BY_ORDER" };
    for (int k = 0; k < 2; ++k) {
        if (k == 0 && !bookOn) continue;
        if (!irl::guardStep(d.exists, d.content, d.age, rth, carried, nt)) return 1;
        carried = nt; d.exists = true; d.content = std::string("opening ") + what[k] + " X | tries " + std::to_string(nt); d.age = 60;
        if (crashAt == k + 1) return 2;
        d.exists = false; d.content.clear();
    }
    return 0;
}
int main() {
    int t = 0;
    CHECK(irl::guardTries("opening MARKET_DEPTH GCG7") == 1);                 // 0.8.5 guard: 1 try
    CHECK(irl::guardTries("opening DEPTH_BY_ORDER GCG7 | tries 2") == 2);
    CHECK(irl::guardTries("x | tries 0") == 1 && irl::guardTries("x | tries 500") == 99 && irl::guardTries("x | tries abc") == 1);
    CHECK(irl::guardAllows("opening MARKET_DEPTH GCG7", 7 * 86400, t) && t == 1);   // the Dec 3 guard: old -> try again from 0
    CHECK(irl::guardAllows("opening MARKET_DEPTH GCG7", 60, t) && t == 2);          // fresh 0.8.5 guard: one more try
    CHECK(!irl::guardAllows("opening MARKET_DEPTH GCG7 | tries 2", 60, t) && t == 2); // second stop in a row: blocked
    CHECK(irl::guardAllows("opening MARKET_DEPTH GCG7 | tries 2", 12 * 3600, t) && t == 1);   // 12 h later: a new day
    CHECK(!irl::guardAllows("opening MARKET_DEPTH GCG7 | tries 2", 12 * 3600, t, true));   // (0.8.7) but never during RTH
    CHECK(irl::guardAllows("anything | tries 3", -1, t) && t == 1);                  // unknown age: try
    CHECK(!irl::guardAllows("anything | tries 3", -1, t, true));                     // ... not during RTH
    CHECK(!irl::guardAllows("x | tries 3", 100, t));
    // (0.8.7, review finding 1) the ORDER FEED open stops IRT at every launch -> blocked at the 3rd launch (0.8.6 never blocked it)
    { Disk d; CHECK(launch(d, 2) == 2); CHECK(d.content.find("tries 1") != std::string::npos);
      CHECK(launch(d, 2) == 2); CHECK(d.content.find("tries 2") != std::string::npos);
      CHECK(launch(d, 2) == 1); }
    // the book open read a guard (tries 2) and opened; the feed open in the same run carries the count -> a feed stop then blocks next time
    { Disk d; d.exists = true; d.content = "opening DEPTH_BY_ORDER X | tries 1"; CHECK(launch(d, 2) == 2); CHECK(d.content.find("DEPTH_BY_ORDER X | tries 2") != std::string::npos); CHECK(launch(d, 0) == 1); }
    // book off (cfg.dom off): the feed open alone reads the guard
    { Disk d; CHECK(launch(d, 2, false, false) == 2); CHECK(launch(d, 2, false, false) == 2); CHECK(launch(d, 0, false, false) == 1); }
    // a stop once, then fine: the next launch opens both and leaves no guard
    { Disk d; CHECK(launch(d, 1) == 2); CHECK(launch(d, 0) == 0); CHECK(!d.exists); }
    // the Dec 3 leftover (no count, days old) at an RTH start: one more try is allowed (count 1 -> 2)
    { Disk d; d.exists = true; d.content = "opening MARKET_DEPTH GCG7"; d.age = 7 * 86400; CHECK(launch(d, 0, true) == 0); }
    CHECK(irl::rthNow(1, 8, 30) && irl::rthNow(5, 14, 59) && !irl::rthNow(5, 15, 0) && !irl::rthNow(0, 10, 0) && !irl::rthNow(6, 10, 0) && !irl::rthNow(3, 8, 29));
    std::printf("%d checks, %d failed\n", n, fails); return fails ? 1 : 0;
}
