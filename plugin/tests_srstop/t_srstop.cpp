// build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_srstop.cpp -o t_srstop && ./t_srstop
// SRLogic.h 1.3.0 (2026-12-06): the STOPS of a run through a level - stop chains (aggressive orders 1 ms apart, the market's rule),
// through the level from no more than 0.5 ATR past it, graded vs the market's size, the visit (only the first is a stop run), the S line.
#include "../SRLogic.h"
#include "../SRParams.h"
#include <cstdio>
static int passes = 0, fails = 0;
#define C(x, m) do { if (x) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", m, __LINE__); } } while (0)
static const long long D0 = 20790LL * 86400;   // a day, local seconds
static std::vector<std::string> S(const sr::Engine& e) { std::vector<std::string> o; for (const std::string& l : e.journal) if (l.size() > 1 && l[0] == 'S') o.push_back(l); return o; }
static sr::Engine mk(const std::string& m) {
    sr::Engine e; e.spb = 180; e.rthOpenSec = 510 * 60; e.rthCloseSec = 900 * 60;
    const srp::StopRule& Q = srp::stopRule(m); e.P.chainN = Q.n; e.P.chainT = Q.t; e.P.stopThr = Q.thr;
    sr::Level L; L.name = "LonLO"; L.px = 1000; L.side = -1; L.fromSec = 0; e.setLevels({ L });
    return e;
}
int main() {
    const long long t0 = (D0 + 9 * 3600) * 1000;   // 9:00:00.000
    std::printf("[1] a chain of 3 sellers 1 ms apart through LonLO = Light stops (300 of 800)\n");
    { sr::Engine e = mk("ES");
      for (int i = 0; i < 20; ++i) e.onFill(t0 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 100 + i);          // trading above the level
      e.onFill(t0 + 30000, 1001, 100, -1, 501); e.onFill(t0 + 30001, 999, 100, -1, 502); e.onFill(t0 + 30002, 998, 100, -1, 503);   // the stops: 1 ms apart, 1001 -> 998
      e.onFill(t0 + 30500, 998, 1, 1, 600);
      e.advance(t0 + 400000);                                                                          // the run candle and the next are over
      const auto s = S(e); C(s.size() == 1, "one S line"); if (!s.empty()) std::printf("  %s\n", s[0].c_str());
      sr::Journal J; for (const auto& l : e.journal) J.add(l);
      C(J.stops.size() == 1 && J.stops.begin()->second.grade == 1 && J.stops.begin()->second.thru == 300 && J.stops.begin()->second.nThru == 1 && J.stops.begin()->second.visit == 1, "Light, 300 lots through, 1 chain, 1st visit");
      C(J.stops.begin()->second.past == -1, "the chain began 1 tick before the level (1001 over 1000)"); C(J.bad == 0, "the journal reads clean"); C(!s.empty() && s[0].compare(0, 4, "S|0|") != 0, "the S line carries the run id"); }
    std::printf("[2] the same 3 orders 5 ms apart = no chain = no stops\n");
    { sr::Engine e = mk("ES");
      for (int i = 0; i < 20; ++i) e.onFill(t0 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 100 + i);
      e.onFill(t0 + 30000, 1001, 100, -1, 501); e.onFill(t0 + 30005, 999, 100, -1, 502); e.onFill(t0 + 30010, 998, 100, -1, 503);
      e.advance(t0 + 400000); sr::Journal J; for (const auto& l : e.journal) J.add(l);
      C(J.stops.size() == 1 && J.stops.begin()->second.grade == 0 && J.stops.begin()->second.thru == 0, "grade 0: a push with no stops"); }
    std::printf("[3] HG: one order sweeping 2 ticks is a stop; Big vs the market's size\n");
    { sr::Engine e = mk("HG");
      for (int i = 0; i < 20; ++i) e.onFill(t0 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 100 + i);
      e.onFill(t0 + 30000, 1001, 60, -1, 501); e.onFill(t0 + 30000, 999, 60, -1, 501);   // ONE order, 2 fills, 1001 -> 999
      e.advance(t0 + 400000); sr::Journal J; for (const auto& l : e.journal) J.add(l);
      C(J.stops.size() == 1 && J.stops.begin()->second.grade == 3 && J.stops.begin()->second.all == 120, "120 lots >= HG 113: Big"); }
    { sr::Engine e = mk("ES");   // the same single order in ES is not a chain
      for (int i = 0; i < 20; ++i) e.onFill(t0 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 100 + i);
      e.onFill(t0 + 30000, 1001, 60, -1, 501); e.onFill(t0 + 30000, 999, 60, -1, 501);
      e.advance(t0 + 400000); sr::Journal J; for (const auto& l : e.journal) J.add(l);
      C(J.stops.size() == 1 && J.stops.begin()->second.grade == 0, "ES needs 3 orders: grade 0"); }
    std::printf("[4] the second visit is a re-test\n");
    { sr::Engine e = mk("ES");
      for (int i = 0; i < 20; ++i) e.onFill(t0 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 100 + i);
      e.onFill(t0 + 30000, 1001, 100, -1, 501); e.onFill(t0 + 30001, 999, 100, -1, 502); e.onFill(t0 + 30002, 998, 100, -1, 503);
      for (int i = 0; i < 30; ++i) e.onFill(t0 + 600000 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 900 + i);   // back well above (beyond the zone)
      e.onFill(t0 + 700000, 1001, 100, -1, 701); e.onFill(t0 + 700001, 999, 100, -1, 702); e.onFill(t0 + 700002, 998, 100, -1, 703);
      e.advance(t0 + 1200000); const auto s = S(e); sr::Journal J; for (const auto& l : e.journal) J.add(l);
      C(s.size() == 2, "two S lines"); if (s.size() == 2) { { sr::Journal::split(s[0]); } C(sr::Journal::split(s[0])[12] == "1" && sr::Journal::split(s[1])[12] == "2", "visit 1, then visit 2"); std::printf("  %s\n", s[1].c_str()); } }
    std::printf("[4b] a re-push finds only the stops beyond the earlier reach (ES Dec 4 PDL: 8:30 6 ticks through, 8:48 stops from 6 ticks past)\n");
    { sr::Engine e = mk("ES");
      for (int i = 0; i < 20; ++i) e.onFill(t0 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 100 + i);
      e.onFill(t0 + 30000, 994, 5, -1, 501);                                                            // 1st push: 6 ticks through, no chain
      for (int i = 0; i < 30; ++i) e.onFill(t0 + 600000 + i * 1000, 1010, 1, i % 2 ? 1 : -1, 900 + i);
      e.onFill(t0 + 700000, 999, 100, -1, 701); e.onFill(t0 + 700001, 997, 100, -1, 702); e.onFill(t0 + 700002, 996, 100, -1, 703);   // inside the old reach: old stops, gone
      e.onFill(t0 + 701000, 994, 120, -1, 711); e.onFill(t0 + 701001, 992, 120, -1, 712); e.onFill(t0 + 701002, 991, 120, -1, 713);   // beyond 994: new stops
      e.advance(t0 + 1200000); sr::Journal J; for (const auto& l : e.journal) J.add(l);
      const sr::JStop* v2 = nullptr; for (const auto& kv : J.stops) if (kv.second.visit == 2) v2 = &kv.second;
      C(v2 && v2->thru == 360 && v2->nThru == 1, "visit 2: only the chain beyond the 6-tick reach counts (360 of 660 lots)");
      const auto s = S(e); C(s.size() == 2 && s[1].substr(s[1].rfind('|')) == "|6", "floor 6 ticks on the S line"); }
    std::printf("[5] the journal: an old S line without the visit, a bad one\n");
    { sr::Journal J; J.add("S|1|100|PDL|1000|-1|300|300|1|0|1|800"); C(J.stops.size() == 1 && J.stops.begin()->second.visit == 1 && J.bad == 0, "12 fields = visit 1");
      J.add("S|2|200|PDL|1000|0|300|300|1|0|1|800|1"); C(J.bad == 1, "side 0 refused"); }
    std::printf("%d passed, %d failed\n", passes, fails); return fails ? 1 : 0;
}
