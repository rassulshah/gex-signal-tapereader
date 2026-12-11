#include "IRTReaderLogic.h"
#include <cstdio>
static int fails = 0, n = 0;
#define CHECK(c) do { ++n; if (!(c)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
int main() {
    int t = 0;
    CHECK(irl::guardTries("opening MARKET_DEPTH GCG7") == 1);                 // 0.8.5 guard: 1 try
    CHECK(irl::guardTries("opening DEPTH_BY_ORDER GCG7 | tries 2") == 2);
    CHECK(irl::guardTries("x | tries 0") == 1 && irl::guardTries("x | tries 500") == 99);
    CHECK(irl::guardAllows("opening MARKET_DEPTH GCG7", 7 * 86400, t) && t == 1);   // the Dec 3 guard: old -> try again from 0
    CHECK(irl::guardAllows("opening MARKET_DEPTH GCG7", 60, t) && t == 2);          // fresh 0.8.5 guard: one more try
    CHECK(!irl::guardAllows("opening MARKET_DEPTH GCG7 | tries 2", 60, t) && t == 2); // second stop in a row: blocked
    CHECK(irl::guardAllows("opening MARKET_DEPTH GCG7 | tries 2", 12 * 3600, t) && t == 1);   // 12 h later: a new day
    CHECK(irl::guardAllows("anything | tries 3", -1, t) && t == 1);                  // unknown age: try
    CHECK(!irl::guardAllows("x | tries 3", 100, t));
    std::printf("%d checks, %d failed\n", n, fails); return fails ? 1 : 0;
}
