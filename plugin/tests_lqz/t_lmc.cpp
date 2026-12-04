// t_lmc.cpp - LimitColLogic 1.0.0 (Limit Profile 2.85.0 limit columns)
#include "../LimitColLogic.h"
#include <cstdio>
static int f = 0, p = 0;
#define C(x, m) do { if (x) ++p; else { ++f; std::printf("FAIL %s\n", m); } } while (0)
int main() {
    lmc::Counts K; const long long now = 1000000, since = 900000;   // the Rly high 100 s ago
    lmc::begin(K, 29300, now, true);                                // last price 7325.00 (ES ticks of 0.25 -> 29300)
    lmc::add(K, 0, 29296, 50, now - 200000, now, since);   // bid 7324.00, resting before the high
    lmc::add(K, 0, 29297, 30, now - 60000, now, since);    // bid 7324.25, placed after the high
    lmc::add(K, 0, 29298, 99, now - 10000, now, since);    // rested only 10 s: never counted
    lmc::add(K, 1, 29305, 80, now - 50000, now, since);    // offer 7326.25 after the high
    lmc::add(K, 1, 29999, 500, now - 50000, now, since);   // beyond +-400 ticks: ignored
    C(K.used == 3 && K.orders == 5, "30 s rest rule and span");
    auto R = lmc::rows(K, false, 29200, 29400, 4);         // 1-point rows
    C(R.size() == 2 && R[0].lo == 29296 && R[0].val == 80 && R[0].side == 0 && R[1].side == 1 && R[1].val == 80, "rows on round prices, both sides");
    auto A = lmc::rows(K, true, 29200, 29400, 4);
    C(A.size() == 2 && A[0].val == 30 && A[1].val == 80 && A[0].top && A[1].top, "added = placed after the high only, top per side");
    { lmc::Counts Z; lmc::begin(Z, 29300, now, false); lmc::add(Z, 0, 29296, 50, now - 60000, now, since); C(lmc::rows(Z, true, 0, 99999, 4).empty() && !lmc::rows(Z, false, 0, 99999, 4).empty(), "book too new: no added column"); }
    { lmc::Counts M; lmc::begin(M, 100, now, true); lmc::add(M, 0, 100, 10, 0, now, 1); lmc::add(M, 1, 101, 30, 0, now, 1); auto Q = lmc::rows(M, false, 0, 200, 4);
      C(Q.size() == 1 && Q[0].side == 1 && Q[0].val == 30, "a row holding both sides shows the bigger"); }
    C(lmc::ticksPerRow(3.0, 14) == 5 && lmc::ticksPerRow(20, 14) == 1 && lmc::ticksPerRow(0.01, 14) == 400, "rows fit a text line");
    C(lmc::tier(0.9) == 0 && lmc::tier(1.2) == 1 && lmc::tier(1.7) == 2 && lmc::tier(2.0) == 3, "tiers");
    C(lmc::blend(0x00FFFFFF, 0x00000000, 3) == 0x00FFFFFF && lmc::blend(0x00FFFFFF, 0, 1) == 0x007F7F7F, "blend");
    { lmc::Counts B2; lmc::begin(B2, 0, now, true); C(B2.base == -400, "negative base"); lmc::add(B2, 0, -3, 5, 0, now, 1); auto Q = lmc::rows(B2, false, -10, 10, 4); C(!Q.empty() && Q[0].lo == -4, "rows below zero stay aligned"); }
    std::printf("t_lmc: %d passed, %d failed\n", p, f); return f ? 1 : 0; }
