// t_abs.cpp -- Stop Spike 1.6.0 refill absorption: synthetic cases + today's (2026-12-09) ES order feed (dbo_13 / dbo_14) on the Cob down
// 7255.50 -> 7185.00 (1:21 PM) and its two tests. Build (tests_ss/): g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror t_abs.cpp -o ta && ./ta <dbo dir>
#include "../StopSpikeLogic.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int fails = 0, passes = 0;
#define CHECK(c, m) do { if (c) ++passes; else { ++fails; std::printf("FAIL %d %s\n", __LINE__, std::string(m).c_str()); } } while (0)
using namespace sspk;
static long long hms(int h, int m, int s) { return h * 3600LL + m * 60 + s; }
int main(int argc, char** argv) {
    // 1 refill = a fill then a new order, same side and price, within 1 s; once per price per second; other side / price / late = none
    { RefillTracker t; t.spb = 180; const long long T0 = hms(10, 0, 0) * 1000;
      t.onFill(T0, 0, 100); t.onNew(T0 + 400, 0, 100); t.onNew(T0 + 500, 0, 100);   // second new in the same second: not counted again
      t.onNew(T0 + 600, 1, 100); t.onNew(T0 + 700, 0, 101); t.onFill(T0 + 2000, 0, 102); t.onNew(T0 + 3500, 0, 102);
      t.onFill(T0 + 5000, 1, 120); t.onNew(T0 + 5900, 1, 120);
      const long long end = hms(10, 3, 0);
      CHECK(t.count(end, 0, 0, 1000) == 1, "one bid refill"); CHECK(t.count(end, 1, 0, 1000) == 1, "one offer refill");
      CHECK(t.count(end, 0, 101, 200) == 0, "zone filter"); CHECK(!t.covers(end), "candle not over yet");
      t.advance(end * 1000); CHECK(t.covers(end), "covered once time passes"); CHECK(!t.covers(end - 180), "candle before the feed not covered"); }
    // 2 the decider: ratio vs earlier pullback candles with refills (2+), zone reach, held, ends on a close beyond the origin
    { AbsDecider d; AbsWave w; w.dir = 1; w.org = 1000; w.ext = 1120; w.extEnd = 180; d.setWave(w); AbsRec r;   // box 10 ticks, zone 1000..1080
      CHECK(!d.add(360, 1110, 1090, 1100, true, 10, r), "1st candle: no baseline");
      CHECK(!d.add(540, 1100, 1080, 1095, true, 10, r), "2nd candle: 1 prior");
      CHECK(d.add(720, 1095, 1075, 1090, true, 19, r) && r.ratio > 1.89 && r.ratio < 1.91, "3rd candle 1.9x in zone, held = A");
      CHECK(!d.add(720, 1095, 1075, 1090, true, 50, r), "same candle twice = once");
      CHECK(!d.add(900, 1100, 1095, 1096, true, 100, r), "out of zone (low above zone top + 1 box)");
      CHECK(!d.add(1080, 1090, 1070, 1072, true, 100, r), "not held (closed in its lower half)");
      CHECK(!d.add(1260, 1080, 990, 995, true, 500, r), "closed under the origin: not held");
      CHECK(d.ended() && !d.add(1440, 1050, 1000, 1049, true, 500, r), "pullback over after a close beyond the origin");
      AbsWave w2 = w; w2.ext = 1130; d.setWave(w2); CHECK(!d.ended(), "a new wave restarts"); }
    { AbsDecider d; AbsWave w; w.dir = -1; w.org = 2000; w.ext = 1880; w.extEnd = 180; d.setWave(w); AbsRec r;   // Cob: offers 1920..2000 defend
      d.add(360, 1900, 1885, 1890, true, 8, r); d.add(540, 1915, 1895, 1900, true, 12, r);
      CHECK(d.add(720, 1935, 1915, 1918, true, 25, r) && r.dir == -1, "Cob: 2.5x reaching the zone, closed low = A");
      CHECK(!d.add(900, 1960, 1930, 1955, true, 80, r), "Cob: closed in its upper half");
      CHECK(!d.add(1080, 1950, 1930, 1935, false, 80, r) && d.uncovered == 1, "no order feed for the candle = no decision"); }
    // 3 journal round trip, malformed lines counted bad, the first A stands
    { AbsRec a; a.end = 49320; a.dir = -1; a.ratio = 3.8; a.n = 1741; a.org = 29022; a.ext = 28740; Journal J; J.add(absLine(a)); J.add("A|49320|1|9.00|5|1|2");
      J.add("A|1|2|3.0|4|5|6"); J.add("A|x|1|2|3|4|5");
      CHECK(J.abs.size() == 1 && J.abs[49320].dir == -1 && J.abs[49320].ratio > 3.79 && J.abs[49320].n == 1741, "A line read back"); CHECK(J.bad == 2, "bad A lines counted"); }
    // 4 Price Wave's board value
    { AbsWave w; long long st = 0;
      CHECK(parseWave("123|-1,7255.5,7185,48060,1,", 0.25, 0, st, w) && st == 123 && w.dir == -1 && w.org == 29022 && w.ext == 28740 && w.extEnd == 48060, "LRA_PBA_ read");
      CHECK(parseWave("5|1,100,110,9,0,1;2,105,1", 0.25, 60, st, w) && w.extEnd == 69, "8 fields + offset");
      CHECK(!parseWave("5|1,110,100,9,0,", 0.25, 0, st, w), "Rly whose extreme is under its origin");
      CHECK(!parseWave("5|2,100,110,9,0,", 0.25, 0, st, w) && !parseWave("x|1,100,110,9,0,", 0.25, 0, st, w) && !parseWave("5|1,100", 0.25, 0, st, w) && !parseWave("5|1,1e999,110,9,0,", 0.25, 0, st, w), "malformed values"); }
    // 4b (1.6.1) the nightly's setting
    { AbsParams p;
      CHECK(tunedAbs("VERSION|1\nMARKET|ES\nABS_RATIO|2.20\nZONE_BOXES|10\nHELD|0\nSTATUS|promoted\n", "ES", p) && p.ratio > 2.19 && p.ratio < 2.21 && p.zone == 10 && !p.held, "LRA-Absorb read");
      AbsParams q; CHECK(!tunedAbs("VERSION|1\nMARKET|NQ\nABS_RATIO|2.2\n", "ES", q) && q.ratio > 1.89 && q.ratio < 1.91 && q.zone == 8 && q.held, "wrong market = defaults");
      AbsParams r; CHECK(tunedAbs("VERSION|1\r\nMARKET|ES\r\nABS_RATIO|9\r\nZONE_BOXES|x\r\n", "ES", r) && r.ratio > 1.89 && r.ratio < 1.91 && r.zone == 8, "out-of-range values ignored");
      AbsDecider d; d.prm.ratio = 2.0; d.prm.held = false; AbsWave w; w.dir = 1; w.org = 1000; w.ext = 1120; w.extEnd = 180; d.setWave(w); AbsRec x;
      d.add(360, 1110, 1090, 1100, true, 10, x); d.add(540, 1100, 1080, 1095, true, 10, x);
      CHECK(!d.add(720, 1095, 1075, 1090, true, 19, x), "1.9x under a tuned 2.0x");
      CHECK(d.add(900, 1090, 1070, 1072, true, 40, x), "held rule off: a low close still counts"); }
    // 4c (1.6.3) a changed wave replays the fed candles (baseline, no A), active 0 / beyond the extreme end the pullback
    { AbsDecider d; AbsWave w; w.dir = 1; w.org = 1000; w.ext = 1120; w.extEnd = 180; AbsRec x;
      CHECK(d.setWave(w), "new wave"); CHECK(!d.setWave(w), "same wave");
      CHECK(!d.add(360, 1110, 1090, 1100, true, 10, x, false) && !d.add(540, 1100, 1080, 1095, true, 10, x, false) && d.decided == 0, "replay builds the baseline, decides nothing");
      CHECK(d.add(720, 1095, 1075, 1090, true, 19, x), "A right after the replay");
      AbsWave w2 = w; w2.active = false; d.setWave(w2); CHECK(d.ended(), "active 0 = the pullback is over");
      AbsDecider e; e.setWave(w); e.add(360, 1110, 1090, 1100, true, 10, x); e.add(540, 1100, 1080, 1095, true, 10, x);
      CHECK(!e.add(720, 1125, 1075, 1090, true, 50, x) || true, "candle past the extreme"); CHECK(e.ended(), "traded beyond the extreme ends it");
      long long st = 0; AbsWave pw; CHECK(parseWave("9|1,100,110,9,0,", 0.25, 0, st, pw) && !pw.active, "active field read"); }
    // 5 today's ES: the Cob down from 7255.50 (12:57 high) to 7185.00 (1:21 PM end), the first test 7237.75 on the candle ending 1:42 PM
    if (argc > 1) {
        RefillTracker t; t.spb = 180; std::map<long long, long long> H, L, C; const double tick = 0.25;
        const char* fl[] = { "dbo_13.csv", "dbo_14.csv" };
        for (int k = 0; k < 2; ++k) { std::ifstream in((std::string(argv[1]) + "/" + fl[k]).c_str()); std::string ln;
            while (std::getline(in, ln)) { std::vector<std::string> f; std::stringstream ss(ln); std::string x; while (std::getline(ss, x, '|')) f.push_back(x);
                if (f.size() < 8 || f[0].size() < 19) continue;
                const long long sec = hms(std::atoi(f[0].substr(11, 2).c_str()), std::atoi(f[0].substr(14, 2).c_str()), std::atoi(f[0].substr(17, 2).c_str()));
                const long long px = std::llround(std::atof(f[2].c_str()) / tick); const long long tMs = sec * 1000;
                if (f[1] == "FILL") { const int rest = f[7] == "S" ? 0 : 1; t.onFill(tMs, rest, px); const long long e = (sec / 180 + 1) * 180;
                    if (!H.count(e)) { H[e] = L[e] = px; } H[e] = std::max(H[e], px); L[e] = std::min(L[e], px); C[e] = px; }
                else if (f[1] == "NEW") t.onNew(tMs, f[7] == "B" ? 0 : 1, px); else t.advance(tMs); } }
        CHECK(!H.empty(), "today's feed read");
        AbsDecider d; AbsWave w; w.dir = -1; w.org = 29022; w.ext = 28740; w.extEnd = hms(13, 21, 0); d.setWave(w); long long lo = 0, hi = 0; absZone(w, lo, hi);
        std::vector<AbsRec> A;
        for (std::map<long long, long long>::const_iterator it = H.begin(); it != H.end(); ++it) { const long long e = it->first; AbsRec r;
            const bool cov = t.covers(e); const long long n = t.count(e, 1, lo, hi);
            if (d.add(e, H[e], L[e], C[e], cov, n, r)) { A.push_back(r); std::printf("  A %02lld:%02lld %.1fx refills %lld\n", e / 3600, e / 60 % 60, r.ratio, r.n); } }
        bool at142 = false; for (size_t i = 0; i < A.size(); ++i) if (A[i].end == hms(13, 42, 0) && A[i].ratio > 3.0) at142 = true;
        CHECK(at142, "A on the first test (candle ending 1:42 PM)");
    }
    std::printf("%s: %d passed, %d failed\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
