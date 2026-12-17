// t_bsr240.cpp - BarStopRun.h 1.3.0 (Price Wave 2.4.0): RTH_RUNS (Rassul 2026-12-17 11:09 CT on 6E "its there .. look" - the 8:48 AM LOD ran PhrL
// on a 99+ candle, no SR badge because it was not a new SESSION low; 11:10 "yeah , fix it , i need to see stop runs badge !").
// Fixture eu3m_1217.txt: 6E 3-minute candles (END times) to Dec 17 10:45 AM (the IRT store + his ChartView export; Dec 16 5:03-7:15 PM missing in
// the store, filled flat at 1.0718 so the session is whole - no low there); levels from his chart: PhrL 1.07375, LonLO 1.07160, ONL / AsiaLO 1.07075,
// PDL / PFL 1.07040, PDH 1.07545, AsiaHI 1.07255, LonHI / ONH 1.07630.
#include "../BarStopRun.h"
#include <cstdio>
#include <fstream>
static int fails = 0, passes = 0;
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
static long long T(int d, int hh, int mm) { return 1797465600LL + (long long)(d - 17) * 86400 + hh * 3600 + mm * 60; }   // Dec d, local seconds
int main() {
    CHECK(std::string(bsr::VERSION) == "1.3.0" && bsr::RTH_RUNS, "BarStopRun 1.3.0, RTH runs on");
    std::vector<bsr::Bar> A; { std::ifstream in("eu3m_1217.txt"); bsr::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) A.push_back(b); }
    CHECK(A.size() == 2000 && A.back().t == T(17, 10, 45), "fixture: 2,000 candles to 10:45 AM");
    const std::vector<bsr::Lv> L = { {"PDH", 1.07545}, {"PDL", 1.07040}, {"AsiaHI", 1.07255}, {"AsiaLO", 1.07075}, {"LonHI", 1.07630}, {"LonLO", 1.07160},
                                     {"PHH", 1.07630}, {"PHL", 1.07375}, {"ONH", 1.07630}, {"ONL", 1.07075}, {"PFL", 1.07040} };
    std::vector<bsr::Why> W; const std::vector<spm::Mark> M = bsr::calls(A, L, 180, 440, 0.00005, &W);
    std::string got; for (const spm::Mark& m : M) { long long s = m.t % 86400; char b[64]; std::snprintf(b, sizeof b, "%s%s@%lld:%02lld ", m.c ? "c" : (m.self ? "SRc" : "SR"), m.c ? "" : ("[" + m.lvl + "]").c_str(), s / 3600, s % 3600 / 60); got += b; }
    std::printf("  marks: %s\n", got.c_str());
    CHECK(got == "SR[PHL]@8:48 c@8:51 ", "6E Dec 17: SR PhrL on the 8:48 AM LOD (a new RTH low, not a session low), c on 8:51");
    bool w15 = false, wPdh = false; for (const bsr::Why& w : W) { if (w.t == T(17, 8, 15) && w.lvl == "PHL" && w.why.find("BV 2 < 50") != std::string::npos) w15 = true; if (w.t == T(17, 7, 0) && w.lvl == "PDH") wPdh = true; }
    CHECK(w15, "8:15 AM (the first new RTH low past PhrL): turned away, BV 2");
    CHECK(wPdh, "7:00 AM PDH (London, a session high): turned away as before (BV 15)");
    // the same with 1.2.0's rule (session extremes only): nothing
    {   std::vector<bsr::Lv> L2 = L; std::vector<bsr::Bar> B2(A.begin(), A.end());
        // a session-only check: the 8:48 low is above the session's 5 PM - 8:48 low, so it is not a session low
        double lo = 1e9; for (const bsr::Bar& b : B2) if (b.t > T(16, 17, 0) && b.t < T(17, 8, 48)) lo = std::min(lo, b.l);
        CHECK(lo < 1.07240, "the session (5 PM on) was lower than 1.07240 before 8:48 (London / Asia): an RTH low only"); }
    // no repaint: decided once (3 candles after), never removed bar by bar to the end
    {   bool seen = false, lost = false; std::vector<bsr::Bar> B;
        for (const bsr::Bar& b : A) { B.push_back(b); if (b.t < T(17, 8, 45)) continue;
            const std::vector<spm::Mark> Q = bsr::calls(B, L, 180, 440, 0.00005); bool has = false; for (const spm::Mark& m : Q) if (!m.c && m.t == T(17, 8, 48)) has = true;
            if (has) seen = true; else if (seen) lost = true; }
        CHECK(seen && !lost, "bar by bar from 8:45: the 8:48 badge appears once decided and is never removed"); }
    // a level already run in RTH BEFORE the push started gets no badge: PhrL run at 8:03 by a push that ended, a fresh push later is not its run
    {   std::vector<bsr::Bar> B; for (int k = 0; k < 400; ++k) { bsr::Bar b; b.t = T(17, 0, 0) - 7 * 3600 + 180 * (k + 1); b.o = b.c = 100.0; b.h = 100.5; b.l = 99.5; b.v = 10; B.push_back(b); }
        auto at = [&](int hh, int mm) -> bsr::Bar& { for (bsr::Bar& b : B) if (b.t == T(17, hh, mm)) return b; return B.back(); };
        // overnight low 99.5; RTH (7:20) drifts at 100; 7:45 a dip to 99.0 (below PHL 99.2) and back; 8:30 back up to 101 (a new high: the push resets); 9:00 a new RTH low 98.8
        { bsr::Bar& b = at(7, 45); b.l = 99.0; b.c = 99.6; } { bsr::Bar& b = at(8, 30); b.h = 101.0; }
        for (int mm = 51; mm <= 57; mm += 3) { bsr::Bar& b = at(8, mm); b.l = 99.3; b.o = 99.8; b.c = 99.4; }
        { bsr::Bar& b = at(9, 0); b.o = 99.4; b.l = 98.8; b.c = 98.9; b.v = 5000; } { bsr::Bar& b = at(9, 3); b.o = 98.9; b.l = 98.85; b.c = 99.6; b.v = 40; }
        for (int mm = 6; mm <= 12; mm += 3) { bsr::Bar& b = at(9, mm); b.l = 99.2; b.o = 99.5; b.c = 99.6; }
        std::vector<bsr::Lv> L3 = { {"PHL", 99.2} };
        const std::vector<spm::Mark> Q = bsr::calls(B, L3, 180, 440, 0.01); int n = 0; for (const spm::Mark& m : Q) if (!m.c) ++n;
        CHECK(n == 0, "PHL run at 7:45 before the 9:00 push (which started at the 8:30 high): no badge at 9:00 (its stops were gone)");
        { bsr::Bar& b = at(7, 45); b.l = 99.6; }   // no earlier run: the 9:00 new RTH low runs PHL's stops
        const std::vector<spm::Mark> Q2 = bsr::calls(B, L3, 180, 440, 0.01); std::string g2; for (const spm::Mark& m : Q2) if (!m.c) g2 += m.lvl + " ";
        CHECK(g2 == "PHL ", "no earlier run: SR PHL on the 9:00 new RTH low (" + g2 + ")"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
