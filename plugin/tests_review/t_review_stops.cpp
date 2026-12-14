// tests_review/t_review_stops.cpp (2026-12-13 pre-trading review) - HodLodStops (the Stops resting / Stops run (RTH) column of lsHodLod) on
// an ES session built bar by bar: every level's window (Asia until 2:00 AM, London until 7:30 AM, ON / prior hour until the 8:30 open, prior-day
// / weekly from 5:00 PM), 1 tick through = run, a touch is not, highs only by highs and lows only by lows, and the "Stops run (RTH)" list =
// runs from the RTH open to the RTH close only (a run in the 3:00 - 4:00 PM hour after the close is run, not listed under "(RTH)").
// Build: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -I.. t_review_stops.cpp -o ts && ./ts
#include "../HodLodStops.h"
#include <cstdio>
#include <string>

static int ok = 0, nf = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
// a bar END at h:m CT; day 0 = Thu 2026-12-10 (the session starts Wed 5:00 PM = day -1 17:00)
static long long T(int dayOff, int h, int m) { return 1796860800LL + (long long)dayOff * 86400 + h * 3600 + m * 60; }
static std::string st(const stp::Out& o, const char* n) { for (const stp::Lvl& x : o.all) if (x.name == n) return std::string(x.run ? (x.before ? "before" : "run") : "rest"); return "none"; }
static bool listed(const std::vector<stp::Lvl>& v, const char* n) { for (const stp::Lvl& x : v) if (x.name == n) return true; return false; }

int main() {
    C(std::string(stp::VERSION) == "1.4.1", "HodLodStops 1.4.1");
    const double tk = 0.25;
    const std::vector<stp::Lv> K = { { "AsiaHI", 110 }, { "AsiaLO", 90 }, { "LonHI", 120 }, { "LonLO", 80 }, { "ONH", 130 }, { "ONL", 70 },
                                     { "PHH", 105 }, { "PHL", 95 }, { "PDH", 140 }, { "PDL", 60 } };
    std::vector<stp::Bar> B; auto add = [&](long long t, double h, double l) { stp::Bar b; b.t = t; b.o = 100; b.h = h; b.l = l; b.c = 100; B.push_back(b); };
    add(T(-1, 17, 3), 101, 99);                                   // the session's first bar (Wed 5:03 PM), inside every level
    auto at = [&]() { return stp::compute(K, B, 510, tk, 100, nullptr, nullptr, 900); };
    // [1] Asia: through AsiaHI / AsiaLO while Asia is still forming (bar ENDS at / before 2:00 AM) = not a run
    add(T(0, 1, 57), 111, 89); add(T(0, 2, 0), 111, 89);
    { const stp::Out O = at(); C(st(O, "AHI") == "rest" && st(O, "ALO") == "rest", "Asia levels not run before the Asia window closes (2:00 AM)"); }
    add(T(0, 2, 3), 110, 90);                                    // a touch (no tick through) after the window
    { const stp::Out O = at(); C(st(O, "AHI") == "rest" && st(O, "ALO") == "rest", "a touch is not a run"); }
    add(T(0, 2, 6), 110.25, 99);                                 // 1 tick through the high only
    { const stp::Out O = at(); C(st(O, "AHI") == "run" && st(O, "ALO") == "rest", "AsiaHI run 1 tick through after 2:00 AM; AsiaLO untouched by a high");
      C(!listed(O.runHi, "AHI"), "a run before the RTH open is not listed under Stops run (RTH)"); }
    // [2] London: until 7:30 AM (ES opens 8:30)
    add(T(0, 7, 30), 121, 79);
    { const stp::Out O = at(); C(st(O, "LHI") == "rest" && st(O, "LLO") == "rest", "London levels not run before 7:30 AM"); }
    add(T(0, 7, 33), 101, 79.75);
    { const stp::Out O = at(); C(st(O, "LLO") == "run" && st(O, "LHI") == "rest", "LonLO run after 7:30 AM by a low; LonHI not"); }
    // [3] ON / prior hour: from the open (the 8:30 bar ENDS at the open = pre-open)
    add(T(0, 8, 30), 131, 69);
    { const stp::Out O = at(); C(st(O, "ONH") == "rest" && st(O, "ONL") == "rest" && st(O, "PhrH") == "rest" && st(O, "PhrL") == "rest", "ON / prior-hour levels not run by the 8:30 bar"); }
    add(T(0, 8, 33), 105.25, 99);
    { const stp::Out O = at(); C(st(O, "PhrH") == "run" && listed(O.runHi, "PhrH"), "PhrH run in RTH (8:33) and listed"); }
    // [4] prior day: any time in the session; a run in RTH is listed
    add(T(0, 10, 0), 101, 59.75);
    { const stp::Out O = at(); C(st(O, "PDL") == "run" && listed(O.runLo, "PDL") && !listed(O.runHi, "PDL"), "PDL run at 10:00 AM: listed under the lows (RTH)"); }
    // [5] the hour after the RTH close (3:00 - 4:00 PM): run, but not an RTH run
    add(T(0, 15, 0), 101, 99); add(T(0, 15, 33), 140.25, 99);
    { const stp::Out O = at();
      C(st(O, "PDH") == "run" && stp::status(O, "PDH") == 1 && !listed(O.restUp, "PDH"), "PDH run at 3:33 PM: run (status swept, never resting)");
      C(!listed(O.runHi, "PDH"), "PDH run at 3:33 PM (after the 3:00 PM RTH close) is not listed under Stops run (RTH)"); }
    // [6] old callers (no close given): unchanged - every run after the open is listed
    { const stp::Out O = stp::compute(K, B, 510, tk, 100); C(listed(O.runHi, "PDH"), "no RTH close given: listed as before (1.3.2)"); }
    std::printf("t_review_stops: %d pass, %d fail\n", ok, nf);
    return nf ? 1 : 0;
}
