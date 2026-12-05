// t_pbr.cpp - PullbackReadLogic 1.0.0 + LimitColLogic 1.1.0 Lmt change (Limit Profile 2.86.0). ES 2026-12-02 after the 10:09 Cob: per candle, per 1-pt
// bucket, added - pulled and filled (es_1202_chg.txt: candle 1 = 10:09-10:12 ... 6 = 10:24-10:27, from the MBO store); the reads of cob-steps.html
#include "../PullbackReadLogic.h"
#include <cstdio>
#include <fstream>
#include <map>
static int f = 0, p = 0;
#define C(x, m) do { if (x) ++p; else { ++f; std::printf("FAIL %s\n", m); } } while (0)
static lmc::Chg bar(int i) {
    lmc::Chg c; c.ok = true; c.base = 29500; for (int s = 0; s < 2; ++s) { c.net[s].assign(300, 0); c.fill[s].assign(300, 0); }
    std::ifstream in("es_1202_chg.txt"); int k, sd; long long t, n, fl;
    while (in >> k >> t >> sd >> n >> fl) if (k == i) { c.net[sd][(size_t)(t - c.base)] += n; c.fill[sd][(size_t)(t - c.base)] += fl; }
    return c; }
static std::string px(long long t) { char b[24]; std::snprintf(b, sizeof b, "%.2f", t * 0.25); return b; }
int main() {
    const pbr::PxText P = px; const double bB = 264.5, bA = 246.5;   // the normal biggest 2-pt row (10 candles before the Cob)
    {   const pbr::Box X = pbr::limitsBox(bar(6), 8, 0.25, bB, bA, P, "Limits");
        C(X.lines.size() == 3 && X.lines[0].text == "Buyers in control \x97 accumulating while sellers pull" && X.lines[0].col == 1, "10:27: buyers in control");
        C(X.lines[1].text.rfind("Moderate buyers accumulating (1.1x) at 7404\x96" "05 (+281, 30 filled)", 0) == 0, X.lines[1].text.c_str());
        C(X.lines[2].text.rfind("Light sellers pulling (0.6x) at 7408\x96" "09 (-149)", 0) == 0 && X.lines[2].col == 0, X.lines[2].text.c_str()); }
    {   const pbr::Box X = pbr::limitsBox(bar(5), 8, 0.25, bB, bA, P, "Limits");
        C(X.lines[0].text == "Sellers in control \x97 stacking ahead of price" && X.lines[0].col == -1, "10:24: sellers in control");
        C(X.lines[2].text.rfind("Moderate sellers stacking (1.3x) at 7410\x96" "11 (+313)", 0) == 0, X.lines[2].text.c_str()); }
    {   lmc::Chg z; C(pbr::limitsBox(z, 8, 0.25, bB, bA, P, "L").lines[0].text == "Balanced", "no change: balanced, buyers / sellers quiet"); }
    // the column: the bigger side per row; fills; snapshots
    {   const std::vector<lmc::CRow> R = lmc::chgColumn(bar(6), 0, 99999, 8); bool a = false; for (auto& x : R) if (x.lo == 29616 && x.side == 0 && x.net == 281 && x.fill == 30) a = true; C(a, "column row 7404-05 +281 F30"); }
    {   lmc::Counts K; lmc::begin(K, 100, 0, false); lmc::add(K, 0, 98, 10, 0, 0, 0); lmc::add(K, 1, 103, 5, 0, 0, 0);
        std::map<std::pair<int, long long>, long long> F; auto fa = [&](int s, long long t) { auto it = F.find({ s, t }); return it == F.end() ? 0LL : it->second; };
        lmc::Snap a; lmc::snap(a, K, 1000, fa);
        lmc::begin(K, 101, 5000, false); lmc::add(K, 0, 98, 4, 0, 5000, 0); lmc::add(K, 0, 99, 7, 4000, 5000, 0); F[{ 0, 98 }] = 3;   // 6 left at 98: 3 traded, 3 pulled; 7 new at 99 (placed 1 s ago - still counted)
        lmc::Snap b; lmc::snap(b, K, 2000, fa); const lmc::Chg c = lmc::diff(a, b);
        C(c.ok && c.barT == 1000 && c.net[0][(size_t)(98 - c.base)] == -3 && c.fill[0][(size_t)(98 - c.base)] == 3 && c.net[0][(size_t)(99 - c.base)] == 7 && c.net[1][(size_t)(103 - c.base)] == -5, "snapshot diff: pulled -3 (3 filled added back), +7 new, the offer gone");
        C(lmc::biggestAdded(c, 0, 1) == 7 && lmc::biggestAdded(c, 1, 1) == 0, "biggest added row"); }
    {   const pbr::Zone z = pbr::zone(7402, 7400, 5); C(z.ok && z.lo == 7400 && z.hi == 7402, "zone P + PS within 0.5 ATR");
        C(pbr::zoneText(pbr::Zone{ true, 7400, 7403 }, 0.25, P) == "7400\x96" "03", "zone text");
        C(!std::string(pbr::zoneState(z, 1, 7406.25, 0.25)).compare("not reached") && !std::string(pbr::zoneState(z, 1, 7401, 0.25)).compare("testing") && !std::string(pbr::zoneState(z, -1, 7410, 0.25)).compare("above"), "zone state");
        C(pbr::zone(7402, 7390, 5).lo == 7402, "PS too far: P alone"); }
    C(pbr::clock12(10 * 60 + 27) == "10:27 AM" && pbr::clock12(13 * 60 + 5) == "1:05 PM" && pbr::clock12(0) == "12:00 AM", "12-hour CT");
    {   const auto W = pbr::wrap("aaa bbb ccc dddd", 8 * 7, [](const std::string& s) { return (int)s.size() * 7; }); C(W.size() == 2 && W[0] == "aaa bbb" && W[1] == "ccc dddd", "wrap"); }
    std::printf("t_pbr: %d passed, %d failed\n", p, f); return f ? 1 : 0; }
