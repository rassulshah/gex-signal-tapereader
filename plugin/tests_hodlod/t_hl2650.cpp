// t_hl2650.cpp -- lsHodLod 2.65.0 (Rassul 2026-12-13 16:34 CT "can you make sue the hod and lod badges are placed on prior days so i can check
// them", 18:29 "go"; prior-day-badges-mockup.html):
//   * HodLodConfirm 1.1.0 priorExtremes: the RTH HOD / LOD candle of each of the last 7 sessions before today (oldest first, first bar of a tie,
//     a session cut by the first loaded bar skipped, today excluded until its RTH is over)
//   * HodLodStops 1.4.0: a PDH / PDL gone through after the prior day's RTH close, a PWH / PWL gone through earlier this week (from Sunday
//     5:00 PM), count as run before the session even when price is back inside (16:20 "if pdh has gone through then the stops are run")
//   * the host: the bars before the session, the PRIORDAY status line, pills only with "Show last 7"
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2650.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodConfirm.h"
#include "../HodLodStops.h"
#include "../NowLevels.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static bool has(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
static std::string rd(const char* p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
// a bar END at h:m CT, dayOff days from Fri 2026-12-11 (local seconds since 1970)
static long long T(int dayOff, int h, int m) { return 1796947200LL + (long long)dayOff * 86400 + h * 3600 + m * 60; }
static long long DAY(int dayOff) { return (1796947200LL + (long long)dayOff * 86400) / 86400; }

int main() {
    C(std::string(hl::HL_VERSION) == "2.70.6" && std::string(hlset::PLUGIN_VERSION) == hl::HL_VERSION, "lsHodLod 2.69.1 = the settings version");   // (2.66.0) was 2.65.2   // (review 2.65.2) was 2.65.1
    C(std::string(hcf::VERSION) == "1.1.0" && std::string(stp::VERSION) == "1.5.0", "HodLodConfirm 1.1.0, HodLodStops 1.5.0");   // (review) was 1.4.0

    // ---- [1] prior-day extremes: RTH bars Mon Dec 7 .. Fri Dec 11 (3-min, 8:33 .. 15:00), day k: highs 1000 + 10k, one HOD tie, one LOD
    std::vector<hcf::Bar> B;
    auto day = [&](int off, int hiAt, int hiAt2, int loAt) {
        B.push_back(hcf::Bar{ T(off, 8, 0), 1000, 990, 995, 995 });   // a pre-open bar: higher / lower than the RTH extremes, never used
        for (int k = 0; k < 130; k++) {
            const long long e = T(off, 8, 33) + k * 180; long long h = 1010 + 10 * (off + 4), l = 980 - 10 * (off + 4);
            hcf::Bar b{ e, h - 5, l + 5, h - 6, l + 6 };
            if (k == hiAt || k == hiAt2) b.h = h;
            if (k == loAt) b.l = l;
            B.push_back(b); } };
    for (int off = -4; off <= 0; off++) day(off, 20 + off, 60 + off, 100 + off);   // the HOD printed twice (k 20+off and 60+off): the FIRST wins
    B[0].h = 99999; B[0].l = -99999;   // the Monday pre-open bar is the chart's highest / lowest: not RTH, never a badge
    const std::vector<hcf::Session> SS = hcf::sessions(B, 180, 510, 900);
    C(SS.size() == 5, "5 weekday RTH sessions");
    const std::vector<hcf::DayExt> X = hcf::priorExtremes(B, SS, 180, 510, DAY(0), 7);
    C(X.size() == 4 && X.front().day == DAY(-4) && X.back().day == DAY(-1), "today (Fri) excluded, Mon..Thu, oldest first");
    bool firstTie = true, rthOnly = true;
    for (const hcf::DayExt& d : X) { const int off = (int)(d.day - DAY(0));
        if (B[(size_t)d.hi].absEnd != T(off, 8, 33) + (20 + off) * 180) firstTie = false;
        if (B[(size_t)d.lo].absEnd != T(off, 8, 33) + (100 + off) * 180 || d.hpx != 1010 + 10 * (off + 4) || d.lpx != 980 - 10 * (off + 4)) rthOnly = false; }
    C(firstTie, "a tied HOD: the FIRST candle that printed it");
    C(rthOnly, "the RTH extremes (the pre-open bar is not RTH), prices in ticks");
    C(hcf::priorExtremes(B, SS, 180, 510, DAY(1), 7).size() == 5, "Fri's RTH over (trade day Sat): Fri counts as a prior day");
    { const std::vector<hcf::DayExt> X2 = hcf::priorExtremes(B, SS, 180, 510, DAY(0), 2); C(X2.size() == 2 && X2[0].day == DAY(-2) && X2[1].day == DAY(-1), "n = 2: the newest two (Wed, Thu)"); }
    {   std::vector<hcf::Bar> B2(B.begin() + 50, B.end());   // the chart's history starts mid-Monday: Monday cut, skipped
        const std::vector<hcf::Session> S2 = hcf::sessions(B2, 180, 510, 900); const std::vector<hcf::DayExt> X3 = hcf::priorExtremes(B2, S2, 180, 510, DAY(0), 7);
        C(X3.size() == 3 && X3.front().day == DAY(-3), "a session cut by the first loaded bar is skipped"); }
    C(hcf::priorExtremes(std::vector<hcf::Bar>(), SS, 180, 510, DAY(0), 7).empty() && hcf::priorExtremes(B, SS, 180, 510, DAY(0), 0).empty(), "no bars / n 0: none");
    C(hcf::tradeDayOf(T(-1, 17, 3)) == DAY(0) && hcf::tradeDayOf(T(0, 16, 0)) == DAY(0) && hcf::tradeDayOf(T(0, 17, 0)) == DAY(0) && hcf::tradeDayOf(T(0, 9, 0)) == DAY(0),
      "trade day: 5:03 PM Thu -> Fri; 4:00 PM / 5:00 PM / 9:00 AM Fri -> Fri");

    // ---- [2] HodLodStops 1.4.0: levels gone through before the session and back inside
    const std::vector<stp::Lv> K = { stp::Lv{ "PDH", 110 }, stp::Lv{ "PDL", 90 }, stp::Lv{ "PWH", 120 }, stp::Lv{ "PWL", 80 }, stp::Lv{ "PFH", 111 }, stp::Lv{ "CWH", 125 } };
    std::vector<stp::Bar> SB; auto sb = [&](long long t, double o, double h, double l, double c) { stp::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; SB.push_back(b); };
    sb(T(-1, 17, 3), 100, 101, 99, 100); sb(T(0, 9, 0), 100, 102, 98, 101);   // Friday's session, inside every level
    std::vector<stp::Bar> H; auto hb = [&](long long t, double h, double l) { stp::Bar b; b.t = t; b.o = (h + l) / 2; b.h = h; b.l = l; b.c = (h + l) / 2; H.push_back(b); };
    hb(T(-7, 10, 0), 101, 79);     // Fri Dec 4 (LAST week): under PWL - before this week's start, not counted
    hb(T(-3, 10, 0), 121, 95);     // Tue Dec 8: over PWH - this week: counted
    hb(T(-2, 10, 0), 126, 95);     // Wed: over CWH / PFH (only PD / PW are checked)
    hb(T(-1, 14, 0), 112, 95);     // Thu 2:00 PM, RTH: over PDH - inside the prior day itself, not counted
    hb(T(-1, 15, 0), 105, 95);     // Thu 3:00 PM: the last RTH bar (the close)
    hb(T(-1, 15, 30), 104, 89);    // Thu 3:30 PM, after the RTH close: under PDL, back inside by 5:00 PM - counted
    auto st = [](const stp::Out& o, const char* n) { for (const stp::Lvl& x : o.all) if (x.name == n) return std::string(x.run ? (x.before ? "before" : "run") : "rest"); return std::string("none"); };
    const stp::Out O = stp::compute(K, SB, 510, 0.25, 101, nullptr, &H, 900);
    C(st(O, "PDL") == "before" && stp::names(O.restDn).find("PDL") == std::string::npos && stp::names(O.runLo) == "-", "PDL gone through after Thursday's RTH close: run before, not resting, not listed (RTH)");
    C(st(O, "PWH") == "before" && stp::names(O.restUp).find("PWH") == std::string::npos, "PWH gone through on Tuesday (this week): run before");
    C(st(O, "PWL") == "rest" && stp::names(O.restDn).find("PWL") != std::string::npos, "PWL gone through LAST week only: still resting");
    C(st(O, "PDH") == "rest", "PDH exceeded inside Thursday's RTH (the prior day itself): not counted");
    C(st(O, "PFH") == "rest" && st(O, "CWH") == "rest", "PFH / CWH: not checked against earlier bars");
    C(stp::status(O, "PDL") == 1 && stp::status(O, "PWH") == 1 && stp::status(O, "PWL") == 0, "status: PDL / PWH swept, PWL stops");
    { const stp::Out O0 = stp::compute(K, SB, 510, 0.25, 101); C(st(O0, "PDL") == "rest" && st(O0, "PWH") == "rest", "no hist: as 1.3.2"); }
    { const stp::Out O1 = stp::compute(K, SB, 510, 0.25, 101, nullptr, &H, -1); C(st(O1, "PDL") == "rest", "no RTH close: not checked"); }
    {   // a Monday session: no weekly window (the week starts at this session); the prior day = Friday, its after-close bars count
        std::vector<stp::Bar> SBm; stp::Bar b; b.t = T(2, 17, 3); b.o = 100; b.h = 101; b.l = 99; b.c = 100; SBm.push_back(b);   // Sun Dec 13 5:03 PM = Monday's session
        std::vector<stp::Bar> Hm; auto hm2 = [&](long long t, double h, double l) { stp::Bar q; q.t = t; q.o = (h + l) / 2; q.h = h; q.l = l; q.c = q.o; Hm.push_back(q); };
        hm2(T(0, 10, 0), 121, 95); hm2(T(0, 15, 0), 105, 95); hm2(T(0, 15, 45), 104, 89);   // Fri: over PWH (last week for Monday), RTH close, under PDL after the close
        const stp::Out Om = stp::compute(K, SBm, 510, 0.25, 100, nullptr, &Hm, 900);
        C(st(Om, "PWH") == "rest" && st(Om, "PDL") == "before", "Monday: last week's PWH break not counted; Friday after-close PDL break counted"); }
    {   // opened beyond still wins; a later-week level gone through and the session opening beyond: one entry
        std::vector<stp::Bar> SB2 = SB; SB2[0].o = 89.5; const stp::Out O2 = stp::compute(K, SB2, 510, 0.25, 101, nullptr, &H, 900);
        int n = 0; for (const stp::Lvl& x : O2.all) if (x.name == "PDL") n++; C(n == 1 && st(O2, "PDL") == "before", "opened beyond + gone through: one PDL, run before"); }

    {   // (review) the window edges: a bar ENDING at the prior RTH close (3:00 PM) is not after it; a bar ending at this session's 5:00 PM start is before it
        std::vector<stp::Bar> He; auto he = [&](long long t, double h, double l) { stp::Bar q; q.t = t; q.o = (h + l) / 2; q.h = h; q.l = l; q.c = q.o; He.push_back(q); };
        he(T(-1, 15, 0), 105, 89);   // the close bar itself under PDL: the prior day, not counted
        C(st(stp::compute(K, SB, 510, 0.25, 101, nullptr, &He, 900), "PDL") == "rest", "the 3:00 PM close bar is inside the prior day");
        he(T(-1, 17, 0), 105, 89);   // ends exactly at this session's start: counted
        C(st(stp::compute(K, SB, 510, 0.25, 101, nullptr, &He, 900), "PDL") == "before", "a bar ending at 5:00 PM (the session start) counts");
        std::vector<stp::Bar> Hc; stp::Bar q; q.t = T(-1, 13, 30); q.o = 100; q.h = 105; q.l = 95; q.c = 100; Hc.push_back(q); q.t = T(-1, 14, 0); q.l = 89; Hc.push_back(q);   // CL: RTH 8:00 - 1:30 PM
        C(st(stp::compute(K, SB, 480, 0.01, 101, nullptr, &Hc, 810), "PDL") == "before", "CL (close 1:30 PM): a 2:00 PM break counts"); }
    // ---- [3] the host
    const std::string h = rd("../HodLod.cpp");
    C(has(h, "p->setVersion(\"2.70.6\");"), "HodLod.cpp setVersion 2.69.1");   // (2.66.0) was 2.65.2
    C(has(h, "S.stHist.push_back(stp::Bar{ b.absEnd, b.h, b.l, b.c, b.o })") && has(h, "b.absEnd > s0 - 6LL * 86400 && b.absEnd <= s0"), "the 6 days of bars before the session");
    C(has(h, "&S->stHist, S->mi >= 0 ? hl::MKTS[S->mi].close : -1"), "the Stops compute gets the bars before the session and the RTH close");
    C(has(h, "hcf::priorExtremes(CB, SS, per, K.open, td, 7)") && has(h, "if (lastE >= td * 86400 + (long long)K.close * 60 ||"), "the last 7 sessions; today counts once its RTH is over");
    C(has(h, "if (PL.showLast7 && !S->pdDraw.empty())"), "the pills only with Show last 7");
    C(has(h, "hcf::pill(xe, xe, y, d.hod, pw, ph, pz, ob, p)") && has(h, "for (const stp::Box& b : av) ob.push_back") && has(h, "for (const stp::Item& it : CH) if (it.k == 0) ob.push_back"),
      "the pill keeps off the boxes and the chips");
    C(has(h, "S->placeLine += S->pdWhy"), "the PRIORDAY status line");
    C(has(h, "S.pdDraw.clear(); S.stHist.clear(); S.pdWhy = \"PRIORDAY,not run (no bars yet)\";") && has(h, "(long long)getSecondsPerBar() != (long long)S->per"), "(review) nothing kept from another symbol / bar size");
    C(has(h, "|| hlNowCt() >= td * 86400 + (long long)K.close * 60) td++;"), "(review) a half day ends by the clock");
    { const std::string g = rd("../HodLodSettings.h"); C(has(g, "\"2.70.6\""), "settings version literal"); }   // (review) was 2.65.1
    // ---- [4] 2.65.1 (19:16): the box flush left near the edge; the Level line's chips without the word "Next"
    C(has(h, "if (gap > 0) { for (hsb::Item& it : HB.items) { it.l -= gap; it.r -= gap; } HB.l -= gap; HB.r -= gap; }") && !has(h, "BOX_SNAP") && has(h, "p->setVersion(\"2.70.6\")"), "(2.66.0) the box always docks flush left");
    {   nowl::Out o; o.ok = true; o.dn = nowl::Next{ true, "ONL", 6990.5, 0 }; o.up = nowl::Next{ true, "PDH", 7273.75, 0 }; o.haveBk = true; o.bk.lv = "ONH"; o.bk.dir = 1;
        const std::vector<nowl::Seg> q = nowl::segments(o, nowl::Liq(), false); std::string w; int chips = 0;
        for (const nowl::Seg& g : q) { w += g.s + "|"; if (g.chip) chips++; }
        C(chips == 2 && w.find("Next") == std::string::npos && w.find("NEXT") == std::string::npos && w.find("LAST BK") != std::string::npos, "nothing tested: the 2 level chips + LAST BK, no 'Next' word (" + w + ")");
        const std::vector<nowl::Seg> q2 = nowl::segments(o, nowl::Liq(), true); bool word = false; for (const nowl::Seg& g : q2) if (g.s == "Next") word = true;
        C(word, "next = true keeps the word (other callers)");
        nowl::Out t = o; t.bs.state = 3; t.bs.name = "PDH"; t.up = nowl::Next{ true, "PFH", 7302.0, 0 };
        std::string w3; for (const nowl::Seg& g : nowl::segments(t, nowl::Liq(), false)) w3 += g.s + g.s2 + "|";
        C(w3.find("NEXT") == std::string::npos && w3.find("PFH") == std::string::npos && w3.find("TESTING") != std::string::npos, "testing: no NEXT part (" + w3 + ")"); }
    std::printf("t_hl2650 (lsHodLod %s): %d passed, %d failed\n", hl::HL_VERSION, ok, f);
    return f ? 1 : 0;
}
