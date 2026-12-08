// t_spm.cpp -- SpikeMarks.h 1.0.0 (lsSweepCobZig 1.60.0): the Stop Spike SR / SRc / c badges read from lsStopSpike's journal.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_spm.cpp -o t_spm && ./t_spm
#include "../SpikeMarks.h"
#include <cstdio>
#include <fstream>
#include <cstdlib>
static int passes = 0, fails = 0;
static void C(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); ok ? ++passes : ++fails; }
// local seconds of a CT wall-clock time (no time zone: the journal and the bars use the same local clock)
static long long at(int y, int m, int d, int hh, int mm) {
    y -= m <= 2; const long long era = (y >= 0 ? y : y - 399) / 400; const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + (long long)doe - 719468) * 86400LL + hh * 3600 + mm * 60; }
int main() {
    // session dates: 17:00 starts the next date (Sunday evening = Monday), 16:59 is still today
    C(spm::dateOf(at(2026, 12, 7, 8, 9)) == "2026-12-07", "08:09 Monday = session 2026-12-07");
    C(spm::dateOf(at(2026, 12, 6, 17, 0)) == "2026-12-07" && spm::dateOf(at(2026, 12, 6, 16, 59)) == "2026-12-06", "17:00 starts the next session date");
    C(spm::dateOf(at(2026, 12, 31, 18, 0)) == "2027-01-01" && spm::dateOf(at(2028, 2, 28, 20, 0)) == "2028-02-29", "year end, leap day");
    // a journal like GC 2026-12-07 (the real R line of 7:33 AM) + an SRc at a high + an X (not confirmed) + garbage
    const std::string flex = "tflex"; std::system("mkdir -p tflex");
    const std::string p = spm::pathOf(flex, "GC", 180, "2026-12-07");
    C(p == "tflex\\StopSpike\\GC-180-2026-12-07.csv", "journal path = lsFlexLevels\\StopSpike\\<MKT>-<spb>-<session>.csv");
    const long long sr = at(2026, 12, 7, 7, 33), cf = at(2026, 12, 7, 7, 36), sr2 = at(2026, 12, 7, 9, 0), x = at(2026, 12, 7, 10, 0);
    {   std::ofstream o(p.c_str(), std::ios::binary);
        o << "H|0.1000000015|1.1.0\n";
        o << "R|-1|" << sr << "|" << cf << "|1|S1|50|3|4|50|6|2.197|46|4.767|361|1.403|20|5|4.000|0|1|9|1|83|15|5.533|0|1|50|1|361|40|9.025|0|1|50|1|6|0|6.000|1|1|29|1\n";
        o << "R|1|" << sr2 << "|" << sr2 << "|0|PDH / ONH|50|3|4|50|6|2.197|46|4.767|361|1.403|20|5|4.000|0|1|9|1|83|15|5.533|0|1|50|1|361|40|9.025|0|1|50|1|6|0|6.000|1|1|29|1\n";
        o << "X|1|" << x << "|" << x << "|-1|PDH|50|3|4|50|6|2.197|46|4.767|361|1.403|20|5|4.000|0|1|9|1|83|15|5.533|0|1|50|1|361|40|9.025|0|1|50|1|6|0|6.000|1|1|29|1\n";
        o << "garbage|line\n"; }
    spm::Reader R;
    C(R.refresh(flex, "GC", 180, at(2026, 12, 7, 8, 9), 1000) && R.files.size() == 1, "reader finds today's journal");
    std::vector<spm::Mark> M = spm::marks(R.files);
    int nSR = 0, nSRc = 0, nC = 0; bool okSR = false, okC = false, okSRc = false;
    for (const spm::Mark& m : M) { if (m.c) { ++nC; okC = m.t == cf && m.side == -1; } else if (m.self) { ++nSRc; okSRc = m.t == sr2 && m.side == 1 && m.lvl == "ONH"; } else { ++nSR; okSR = m.t == sr && m.side == -1 && m.lvl == "S1"; } }
    C(nSR == 1 && okSR, "SR on the 7:33 candle, sell stops (green, under the low), level S1");
    C(nC == 1 && okC, "c on the 7:36 confirming candle");
    C(nSRc == 1 && okSRc, "SRc when the stop-run candle confirmed itself, one level by rank (ONH of 'PDH / ONH': overnight first), no c");
    C(M.size() == 3, "an X (not confirmed) and a garbage line give no badge");
    C(!R.refresh(flex, "GC", 180, at(2026, 12, 7, 8, 9), 1500), "looked at no more than every 2 s");
    {   std::ofstream o(p.c_str(), std::ios::binary | std::ios::app);
        o << "R|1|" << at(2026, 12, 7, 11, 0) << "|" << at(2026, 12, 7, 11, 3) << "|1|R1|50|3|4|50|6|2.197|46|4.767|361|1.403|20|5|4.000|0|1|9|1|83|15|5.533|0|1|50|1|361|40|9.025|0|1|50|1|6|0|6.000|1|1|29|1\n"; }
    C(R.refresh(flex, "GC", 180, at(2026, 12, 7, 11, 5), 4000) && spm::marks(R.files).size() == 5, "an appended run is read (incrementally)");
    // the session before: Monday's chart also reads Friday's journal (the latest earlier one within 5 days)
    {   std::ofstream o(spm::pathOf(flex, "GC", 180, "2026-12-04").c_str(), std::ios::binary);
        o << "R|-1|" << at(2026, 12, 4, 9, 0) << "|" << at(2026, 12, 4, 9, 0) << "|0|PDL|50|3|4|50|6|2.197|46|4.767|361|1.403|20|5|4.000|0|1|9|1|83|15|5.533|0|1|50|1|361|40|9.025|0|1|50|1|6|0|6.000|1|1|29|1\n"; }
    C(R.refresh(flex, "GC", 180, at(2026, 12, 7, 11, 5), 7000) && R.files.size() == 2 && spm::marks(R.files).size() == 6, "the previous session's journal (Friday) is read too");
    C(R.refresh(flex, "NQ", 180, at(2026, 12, 7, 11, 5), 7100) && R.files.empty() && spm::marks(R.files).empty(), "another market: nothing carried over, no journal = no badge");
    {   // (1.1.0) only the latest stop run per wave (and its c): two runs in wave 100 (side +1), one in wave 200, one in no wave
        std::vector<spm::Mark> M; auto sr = [&](long long t, int sd, long long conf) { spm::Mark m; m.t = t; m.side = sd; m.sr = t; m.lvl = "ONH"; M.push_back(m);
            if (conf > t) { spm::Mark c; c.t = conf; c.side = sd; c.c = true; c.sr = t; M.push_back(c); } };
        sr(1000, 1, 1360); sr(1540, 1, 1720); sr(3000, -1, 0); sr(9000, 1, 9180);
        auto wave = [](long long t, int) -> long long { return t < 2000 ? 100 : t < 4000 ? 200 : -1; };
        const std::vector<spm::Mark> K = spm::latestPerWave(M, wave);
        bool has1000 = false, has1540 = false, c1360 = false, c1720 = false; for (const auto& m : K) { if (!m.c && m.t == 1000) has1000 = true; if (!m.c && m.t == 1540) has1540 = true; if (m.c && m.t == 1360) c1360 = true; if (m.c && m.t == 1720) c1720 = true; }
        C(!has1000 && !c1360 && has1540 && c1720 && K.size() == 5, "(1.1.0) two stop runs in one wave: only the latest (and its c); the others stay"); }
    std::system("rm -rf tflex 'tflex\\StopSpike\\GC-180-2026-12-07.csv' 'tflex\\StopSpike\\GC-180-2026-12-04.csv'");
    std::printf("t_spm: %d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
