// t_partial (StopSpike 1.3.2): 6E 2026-12-08 5-min. The whole session -> the London runs at 2:50 / 3:20 (PDL / AsiaLO) and nothing at 5:30.
// A decider that starts at 5:00 (partial history) with no session start reproduces the wrong 5:3x "AsiaLO" call; with sessStart it calls nothing.
#include "../StopSpikeLogic.h"
#include <fstream>
#include <iostream>
#include <ctime>
static int fails = 0, passes = 0;
#define C_(x, m) do { if (x) ++passes; else { ++fails; std::cout << "FAIL " << m << "\n"; } } while (0)
static long long civ(const std::string& s) { int Y, M, D, h, m, sec; if (std::sscanf(s.c_str(), "%d-%d-%d %d:%d:%d", &Y, &M, &D, &h, &m, &sec) != 6) return -1;
    struct tm t = {}; t.tm_year = Y - 1900; t.tm_mon = M - 1; t.tm_mday = D; t.tm_hour = h; t.tm_min = m; t.tm_sec = sec; return (long long)timegm(&t); }
static std::vector<sspk::Call> run(long long from, bool sess, long long holeA = -1, long long holeB = -1) {
    const double tick = 0.00005; const int spb = 300; sspk::Decider D; D.setMarket("EU"); D.spb = spb;
    if (sess) D.sessStart = civ("2026-12-07 17:00:00");
    { std::ifstream in("eu_1208_levels.txt"); std::string ln; while (std::getline(in, ln)) { if (ln.size() < 3 || ln[0] != 'L') continue; size_t a = ln.find('|', 2), b = ln.find('|', a + 1);
        sspk::Level l; l.name = ln.substr(2, a - 2); l.px = std::llround(std::atof(ln.substr(a + 1, b - a - 1).c_str()) / tick); l.side = sspk::levelSide(l.name); if (l.side) D.levels.push_back(l); } }
    std::vector<sspk::Call> out; std::ifstream in("eu_1208_bars.txt"); std::string ln; std::getline(in, ln);
    while (std::getline(in, ln)) { const size_t p = ln.find('|'); const long long e = civ(ln.substr(0, p)); double o, h, l, c; long long v;
        if (std::sscanf(ln.c_str() + p + 1, "%lf|%lf|%lf|%lf|%lld", &o, &h, &l, &c, &v) != 5 || e < from || (e > holeA && e < holeB)) continue;
        sspk::Candle k; k.end = e; k.o = std::llround(o / tick); k.h = std::llround(h / tick); k.l = std::llround(l / tick); k.c = std::llround(c / tick); k.vol = v; k.rth = D.rthOf(e);
        D.add(k); if (!sess) D.holes = 0;   // !sess = the 1.3.1 behaviour (no session / hole check)
        for (const sspk::Call& x : D.calls) out.push_back(x); D.calls.clear(); }
    return out;
}
static int hm(long long t) { return (int)((t % 86400) / 60); }
int main() {
    const std::vector<sspk::Call> full = run(civ("2026-12-07 17:05:00"), true);
    bool at250 = false, after5 = false; for (const auto& x : full) { if (hm(x.srEnd) == 2 * 60 + 50 && x.lvl.find("AsiaLO") != std::string::npos) at250 = true; if (hm(x.srEnd) >= 5 * 60 && hm(x.srEnd) < 7 * 60) after5 = true; }
    C_(at250, "whole session: the 2:50 London run through PDL / AsiaLO"); C_(!after5, "whole session: no 5-7 AM run (AsiaLO / PDL long taken, not a new London low)");
    // IRT closed 01:00, reopened 05:05 before the backfill: a hole in the history
    const long long ha = civ("2026-12-08 01:00:00"), hb = civ("2026-12-08 05:05:00");
    const std::vector<sspk::Call> bad = run(civ("2026-12-07 17:05:00"), false, ha, hb);
    bool wrong = false; for (const auto& x : bad) if (hm(x.srEnd) >= 5 * 60 && x.lvl.find("AsiaLO") != std::string::npos) wrong = true;
    C_(wrong, "cause reproduced: a 01:00 - 05:05 hole makes the long-taken AsiaLO look fresh after 5 AM");
    const std::vector<sspk::Call> fixed = run(civ("2026-12-07 17:05:00"), true, ha, hb);
    bool any5 = false; for (const auto& x : fixed) if (hm(x.srEnd) >= 5 * 60 && hm(x.srEnd) < 12 * 60) any5 = true;
    C_(!any5, "1.3.2: a hole in the history -> no call after it");
    const std::vector<sspk::Call> late = run(civ("2026-12-08 05:00:00"), true);
    C_(late.empty(), "1.3.2: history starting at 5:00 (session start known) -> no call");
    { sspk::Decider D; D.spb = 300; D.sessStart = 0; sspk::Candle c; c.end = 300; D.add(c); C_(D.covered(), "first candle at the start -> covered");
      c.end = 300 + 31 * 60; D.add(c); C_(!D.covered() && D.holes == 1, "a 31-min gap -> a hole"); D.restart(); C_(D.C.empty() && D.holes == 0, "restart clears");
      c.end = 900; D.add(c); C_(!D.covered(), "restart then a first candle 3 candles late -> not covered"); }
    std::cout << "t_partial: " << passes << " passed, " << fails << " failed\n"; return fails ? 1 : 0;
}
