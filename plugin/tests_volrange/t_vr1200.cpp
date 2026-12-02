// t_vr1200.cpp - VolRangeLogic 1.20.0 (Rassul 2026-12-02 14:15 CT): the thrust dot only after a same-side Price Wave Rly / Cob that still holds;
// bearish = red. Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_vr1200.cpp -o t && ./t
#include "../VolRangeLogic.h"
#include <cstdio>
static int fails = 0; static void C(bool c, const char* w) { std::printf("%s: %s\n", c ? "PASS" : "FAIL", w); if (!c) ++fails; }
int main() {
    std::vector<std::array<long long, 3> > R;
    C(!vrr::dotAfterRly(100, 1, R), "no Rly / Cob: no dot");
    R.push_back({ { 100, 1, 0 } });
    C(vrr::dotAfterRly(150, 1, R), "after a bullish Rly that holds: bullish dot");
    C(!vrr::dotAfterRly(150, -1, R), "after a bullish Rly: no bearish dot");
    C(!vrr::dotAfterRly(90, 1, R), "before the Rly: no dot");
    R[0][2] = 140; C(!vrr::dotAfterRly(150, 1, R), "after a close through its origin: no dot");
    C(vrr::dotAfterRly(130, 1, R), "before that close: dot");
    R.push_back({ { 200, -1, 0 } });
    C(vrr::dotAfterRly(210, -1, R) && !vrr::dotAfterRly(210, 1, R), "a later bearish Cob: only bearish dots");
    C(vrr::C_TD_DN == 0x00EF4444, "bearish dot red");
    std::printf("t_vr1200: %s\n", fails ? "FAILED" : "all passed"); return fails ? 1 : 0;
}
