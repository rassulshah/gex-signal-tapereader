// t_blk2136.cpp - Price Wave 2.13.6 (Rassul 2026-12-19 21:36 CT [6E Thu 12/17 on Saturday, Cob PDH / Cob PHL] "why do these cobs dont have block
// profiles", 22:25 "yes" to "keep profiles for the last 5 days instead (up to 40 waves)"): the 3-minute block profiles = the last RTH session as before
// (12, its BO / BD waves in the free slots) + the Rlys / Cobs of the 4 sessions before it, up to 40. 6E Dec 11-18 3-minute candles (eu3m_1211_1218.txt).
#include "../SweepCobLogic.h"
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
int main() {
    chk(std::string(swc::VERSION) == "2.13.8", std::string("Price Wave ") + swc::VERSION);
    chk(swc::BLOCK_DAYS == 5 && swc::WB_MAXW_LTF == 40 && swc::WB_MAXW == 12, "5 days, 40 waves (the 3-hour keeps 12)");
    std::vector<swc::Bar> B; { std::ifstream in("eu3m_1211_1218.txt"); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); }
    chk(B.size() == 2554, "fixture " + std::to_string(B.size()));
    swc::Engine E; E.setMarket("6E", 0.00005, 180); for (const auto& b : B) E.addBar(b); const swc::Engine V = swc::liveView(E, nullptr);
    const long long fri = 20805LL * 86400, thu = fri - 86400, mon = fri - 4 * 86400;
    chk(swc::blockCutoff(V) == fri + 7 * 3600 + 18 * 60 && swc::blockCutoff(V, 5) == mon + 7 * 3600 + 18 * 60, "cutoffs: Fri 7:18 AM (last session), Mon 7:18 AM (the 5th back)");
    const std::vector<int> K = swc::blockWaves(V); int thuCob = -1, nThu = 0; bool inRange = true, onlyMainOld = true;
    for (int k : K) { const swc::Wave& w = V.W[(size_t)k]; const long long ts = V.B[(size_t)w.s].t;
        if (ts <= mon + 7 * 3600 + 18 * 60) inRange = false;
        if (ts <= fri + 7 * 3600 + 18 * 60 && !(w.rly || w.cob)) onlyMainOld = false;
        if (ts >= thu && ts < fri) ++nThu;
        if (w.cob && !w.cobT && w.dir < 0 && ts == thu + 7 * 3600 + 18 * 60) thuCob = k; }
    chk((int)K.size() <= 40 && K.size() > 12, "the block waves: " + std::to_string(K.size()) + " (more than the last session's 12, at most 40)");
    chk(inRange && onlyMainOld, "all after the 5th RTH open back; before the last session only Rlys / Cobs");
    chk(thuCob >= 0, "Thu 12/17 7:18 AM Cob PDH (his screenshot) has its block profile now (" + std::to_string(nThu) + " Thursday waves)");
    {   const std::vector<int> K1 = swc::blockWaves(V, swc::WB_MAXW); bool fri1 = true; for (int k : K1) if (V.B[(size_t)V.W[(size_t)k].s].t <= fri + 7 * 3600 + 18 * 60) fri1 = false;
        bool sub = true; for (int k : K1) { bool f = false; for (int q : K) if (q == k) f = true; if (!f) sub = false; }
        chk(fri1 && sub && (int)K1.size() <= 12, "the last session's set unchanged (" + std::to_string(K1.size()) + "), all in the 5-day set"); }
    {   std::vector<int> s = K; bool asc = true; for (size_t i = 1; i < s.size(); ++i) if (s[i] <= s[i - 1]) asc = false; chk(asc, "oldest first, no duplicates"); }
    {   swc::Engine H; H.htfMode = true; H.setMarket("6E", 0.00005, 10800); chk(swc::blockWaves(H).empty(), "3-hour: unchanged (cap 12, any day)"); }
    std::printf("t_blk2136: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
