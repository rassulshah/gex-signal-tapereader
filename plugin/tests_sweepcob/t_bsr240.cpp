// t_bsr240.cpp - BarStopRun.h 1.3.0 (Price Wave 2.4.0): RTH_RUNS (Rassul 2026-12-17 11:09 CT on 6E "its there .. look" - the 8:48 AM LOD ran PhrL
// on a 99+ candle, no SR badge because it was not a new SESSION low; 11:10 "yeah , fix it , i need to see stop runs badge !").
// Fixture eu3m_1217.txt: 6E 3-minute candles (END times) to Dec 17 10:45 AM (the IRT store + his ChartView export; Dec 16 5:03-7:15 PM missing in
// the store, filled flat at 1.0718 so the session is whole - no low there); levels from his chart: PhrL 1.07375, LonLO 1.07160, ONL / AsiaLO 1.07075,
// PDL / PFL 1.07040, PDH 1.07545, AsiaHI 1.07255, LonHI / ONH 1.07630.
// + (Rassul 11:28 "use VolTh value >=2 and bigger than the prior bar") the SR candle's volume: BV 50+ or BVMax 99+ or (VolTH 2.0x+ and more than the candle before).
#include "../BarStopRun.h"
#include <cstdio>
#include <fstream>
static int fails = 0, passes = 0;
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
static long long T(int d, int hh, int mm) { return 1797465600LL + (long long)(d - 17) * 86400 + hh * 3600 + mm * 60; }   // Dec d, local seconds
int main() {
    CHECK(std::string(bsr::VERSION) == "1.4.0" && bsr::RTH_RUNS, "BarStopRun 1.4.0, RTH runs on");
    std::vector<bsr::Bar> A; { std::ifstream in("eu3m_1217.txt"); bsr::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) A.push_back(b); }
    CHECK(A.size() == 2000 && A.back().t == T(17, 10, 45), "fixture: 2,000 candles to 10:45 AM");
    const std::vector<bsr::Lv> L = { {"PDH", 1.07545}, {"PDL", 1.07040}, {"AsiaHI", 1.07255}, {"AsiaLO", 1.07075}, {"LonHI", 1.07630}, {"LonLO", 1.07160},
                                     {"PHH", 1.07630}, {"PHL", 1.07375}, {"ONH", 1.07630}, {"ONL", 1.07075}, {"PFL", 1.07040} };
    std::vector<bsr::Why> W; const std::vector<spm::Mark> M = bsr::calls(A, L, 180, 440, 0.00005, &W);
    std::string got; for (const spm::Mark& m : M) { long long s = m.t % 86400; char b[64]; std::snprintf(b, sizeof b, "%s%s@%lld:%02lld ", m.c ? "c" : (m.self ? "SRc" : "SR"), m.c ? "" : ("[" + m.lvl + "]").c_str(), s / 3600, s % 3600 / 60); got += b; }
    std::printf("  marks: %s\n", got.c_str());
    CHECK(got == "SR[PDH]@7:00 c@7:03 SR[PHL]@8:48 c@8:51 ", "6E Dec 17: SR PDH at 7:00 AM (BV 15, VolTH 2x+ and up: the new volume rule), c 7:03; SR PhrL on the 8:48 AM LOD (a new RTH low, not a session low), c 8:51");
    bool w15 = false, wPdh = false; for (const bsr::Why& w : W) { if (w.t == T(17, 8, 15) && w.lvl == "PHL" && w.why.find("BV 2 < 50") != std::string::npos && w.why.find("VolTH 1.98x") != std::string::npos) w15 = true; if (w.t == T(17, 7, 0) && w.lvl == "PDH") wPdh = true; }
    CHECK(w15, "8:15 AM (the first new RTH low past PhrL): turned away, BV 2, VolTH 1.98x (just under 2.0x)");
    CHECK(!wPdh, "7:00 AM PDH: no longer turned away (VolTH rule)");
    {   double pv = 0; const int k = [&]() { for (int i = 0; i < (int)A.size(); ++i) if (A[(size_t)i].t == T(17, 7, 0)) return i; return -1; }(); const double th = bsr::volTh(A, k, &pv);
        std::printf("  7:00 AM VolTH %.2f, volume %.0f vs %.0f\n", th, A[(size_t)k].v, pv); CHECK(th >= 2.0 && A[(size_t)k].v > pv, "7:00 AM: VolTH 2.0x+ and more volume than the candle before"); }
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
        const std::vector<spm::Mark> Q = bsr::calls(B, L3, 180, 440, 0.01); int n = 0, lod = 0; for (const spm::Mark& m : Q) if (!m.c) { if (m.lvl == "PHL") ++n; if (m.lvl == "LOD") ++lod; }
        CHECK(n == 0 && lod == 1, "PHL run at 7:45 before the 9:00 push (which started at the 8:30 high): no PHL badge at 9:00 (its stops were gone) - a climax SR LOD instead (the 7:45 low's stops)");
        { bsr::Bar& b = at(7, 45); b.l = 99.6; }   // no earlier run: the 9:00 new RTH low runs PHL's stops
        const std::vector<spm::Mark> Q2 = bsr::calls(B, L3, 180, 440, 0.01); std::string g2; for (const spm::Mark& m : Q2) if (!m.c) g2 += m.lvl + " ";
        CHECK(g2 == "PHL ", "no earlier run: SR PHL on the 9:00 new RTH low (" + g2 + ")"); }
    // (Rassul 11:35 GC "this is a bar that breaks but is a stop run , do you see the volth ratio .. do you see how it reversed and went up") GC Dec 17:
    // the 9:03 AM break candle (888 lots, VolTH 2.35x, BV small, not a 20-candle low - 8:05 was lower) drove into the 9:09 LOD (a new RTH low under
    // 8:05's 3680.2) and 9:12 closed back over LonLO 3689.4: SR LonLO on 9:03, c on 9:09 (green)
    {   std::vector<bsr::Bar> G; { std::ifstream in("gc3m_1217.txt"); bsr::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) G.push_back(b); }
        const std::vector<bsr::Lv> LG = { {"PDH", 3669.5}, {"PDL", 3632.7}, {"AsiaHI", 3706.4}, {"AsiaLO", 3671.0}, {"LonHI", 3718.2}, {"LonLO", 3689.4}, {"PHH", 3712.0}, {"PHL", 3700.3},
                                          {"ONH", 3718.2}, {"ONL", 3671.0}, {"PWL", 3662.3}, {"PFH", 3718.2} };
        const std::vector<spm::Mark> Q = bsr::calls(G, LG, 180, 440, 0.1); std::string g; for (const spm::Mark& m : Q) { long long s2 = m.t % 86400; char b[64]; std::snprintf(b, sizeof b, "%s%s@%lld:%02lld ", m.c ? "c" : (m.self ? "SRc" : "SR"), m.c ? "" : ("[" + m.lvl + "]").c_str(), s2 / 3600, s2 % 3600 / 60); g += b; }
        std::printf("  GC marks: %s\n", g.c_str());
        CHECK(G.size() == 2000 && g.find("SR[LonLO]@9:03 c@9:09 ") != std::string::npos, "GC Dec 17: SR LonLO on the 9:03 AM break candle (VolTH 2.35x), c on 9:09");
        CHECK(g.find("SR[AsiaHI]@6:24 ") != std::string::npos, "GC Dec 17: SR AsiaHI at 6:24 AM (a session high, as before)"); }
    // (Rassul 12:19-12:28 CL "do you see the sr in cl ?" - the 10:42 AM HOD on two 99+ candles, no key level with stops near: ONH / LonHI / PhrH 80.57
    // run at 8:03) a CLIMAX run: SR HOD on 10:39 (1,472 lots, BVMax 99+, VolTH 2.22x), c on 10:45 (red, closed 81.16 under 10:39's open 81.21);
    // it ran the 10:15 - 10:18 double top 80.92 (9 candles old)
    {   std::vector<bsr::Bar> C; { std::ifstream in("cl3m_1217.txt"); bsr::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) C.push_back(b); }
        const std::vector<bsr::Lv> LC = { {"CWL", 75.18}, {"PFL", 75.44}, {"PWL", 75.68}, {"PDL", 77.18}, {"ONL", 78.14}, {"AsiaLO", 78.21}, {"PFH", 78.68}, {"PDH", 78.68},
                                          {"LonLO", 78.98}, {"AsiaHI", 79.67}, {"PHL", 80.12}, {"ONH", 80.57}, {"PHH", 80.57}, {"LonHI", 80.57}, {"PWH", 84.86} };
        auto str = [](const std::vector<spm::Mark>& Q) { std::string g; for (const spm::Mark& m : Q) { long long s2 = m.t % 86400; char b[64]; std::snprintf(b, sizeof b, "%s%s@%lld:%02lld ", m.c ? "c" : (m.self ? "SRc" : "SR"), m.c ? "" : ("[" + m.lvl + "]").c_str(), s2 / 3600, s2 % 3600 / 60); g += b; } return g; };
        const std::string g = str(bsr::calls(C, LC, 180, 480, 0.01)); std::printf("  CL marks: %s\n", g.c_str());
        CHECK(C.size() == 2000 && g == "SR[LOD]@9:21 c@9:24 SR[HOD]@10:39 c@10:45 ", "CL Dec 17: SR LOD on the 9:21 spike, c on 9:24; SR HOD (a climax run, no key level) on 10:39, c on 10:45 - and no overnight climax badges (RTH only)");
        // (1.4.0, Rassul 13:38-13:52 "first explain why it would get a SR" / "go") the 9:21 spike (red, BVMax 99, low 80.27 = 3 ticks over the 8:03 RTH low 80.24)
        // is the SR candle of the 9:24 run (80.18, BVMax 2, VolTH 1.20x); 9:24 green, closed 80.30 back over 80.24
        {   std::vector<bsr::Bar> C3 = C; for (bsr::Bar& b : C3) if (b.t == T(17, 9, 21)) b.c = 80.50;   // 9:21 green: not a push into the low
            CHECK(str(bsr::calls(C3, LC, 180, 480, 0.01)).find("LOD") == std::string::npos, "a green candle before the low is not a spike SR candle"); }
        {   std::vector<bsr::Bar> C3 = C; for (bsr::Bar& b : C3) { if (b.t == T(17, 9, 24)) { b.c = 80.20; } if (b.t == T(17, 9, 27) || b.t == T(17, 9, 30)) { b.o = 80.30; b.c = 80.21; } }
            CHECK(str(bsr::calls(C3, LC, 180, 480, 0.01)).find("LOD") == std::string::npos, "no close back over the earlier low (80.24) or the spike's open from E on: no badge"); }
        {   std::vector<bsr::Bar> C3 = C; for (bsr::Bar& b : C3) if (b.t == T(17, 9, 24)) { b.v = 5000; }   // the run candle itself qualifies: it is the SR candle, not the spike
            const std::string g3 = str(bsr::calls(C3, LC, 180, 480, 0.01)); CHECK(g3.find("SRc[LOD]@9:24 ") != std::string::npos, "a run candle with the volume beats the spike (SRc on 9:24)"); std::printf("  CL big 9:24: %s\n", g3.c_str()); }
        CHECK(str(bsr::calls(C, LC, 180, 480, 0.01, nullptr, bsr::BV_MIN, bsr::DEEPER_RUNS, true, false)) == "", "climax runs off: no badge");
        std::vector<bsr::Bar> C2 = C; for (bsr::Bar& b : C2) if (b.t == T(17, 10, 45)) b.c = 81.25;   // 10:45 closes over 10:39's open 81.21 (and 10:48 at 81.25): no close back
        CHECK(str(bsr::calls(C2, LC, 180, 480, 0.01)).find("HOD") == std::string::npos, "no close back past the SR candle's open: no climax badge"); }
    // the VolTH rule alone: a candle with BV < 50 and BVMax < 99 (an even bigger candle 30 back) but 2.0x+ the 14 before and more than the prior candle
    {   std::vector<bsr::Bar> B; for (int k = 0; k < 400; ++k) { bsr::Bar b; b.t = T(17, 0, 0) - 7 * 3600 + 180 * (k + 1); b.o = b.c = 100.0; b.h = 100.5; b.l = 99.5; b.v = 100; B.push_back(b); }
        auto idx = [&](int hh, int mm) { for (int i = 0; i < (int)B.size(); ++i) if (B[(size_t)i].t == T(17, hh, mm)) return i; return -1; };
        B[(size_t)idx(8, 0)].v = 5000;   // a bigger candle 30 back: BV / BVMax of 9:30 stay under 50 / 99
        const int e = idx(9, 30); B[(size_t)e].o = 99.6; B[(size_t)e].l = 99.0; B[(size_t)e].c = 99.3; B[(size_t)e].v = 250;   // VolTH 2.5x, more than 100 before
        B[(size_t)e + 1].o = 99.3; B[(size_t)e + 1].c = 99.6;   // green: confirms, closes back over 99.2
        const std::vector<bsr::Lv> L4 = { {"PHL", 99.2} };
        auto srs = [&]() { int n = 0; for (const spm::Mark& m : bsr::calls(B, L4, 180, 440, 0.01)) if (!m.c) ++n; return n; };
        CHECK(srs() == 1, "VolTH 2.5x and up (BV < 50, BVMax < 99): SR");
        B[(size_t)e - 1].v = 300; CHECK(srs() == 0, "the same VolTH but LESS volume than the candle before: no SR");
        B[(size_t)e - 1].v = 100; B[(size_t)e].v = 190; CHECK(srs() == 0, "VolTH 1.9x: no SR"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
