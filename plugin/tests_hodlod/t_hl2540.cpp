// t_hl2540.cpp -- lsHodLod 2.54.0 / HodLodSweeps 1.4.0 / HodLodLast5 1.0.0 (Rassul 2026-11-26 14:59-15:18 CT, LastFive-Vertical-mockup.html,
// "build"): the LAST 5 DAYS panel - L5 rows parsed (bad rows skipped), day above the date, HOD / LOD time + <= 2 levels + the 1st tag,
// flush left, centred vertically in the band between the Event Calendar and the Level line, oldest days dropped when short; the
// HOD / LOD box centred on the candles again (cx).
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_hl2540.cpp -o t && ./t
#include "../HodLodLogic.h"
#include "../HodLodSettings.h"
#include "../HodLodSweeps.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
static int ok = 0, f = 0;
static void C(bool c, const std::string& m) { if (c) ++ok; else { ++f; std::printf("FAIL %s\n", m.c_str()); } }
static bool has(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
static int M(const std::string& s, bool b) { return (int)s.size() * 6 + (b ? (int)s.size() : 0); }
int main() {
    C(std::string(hl::HL_VERSION) >= "2.54.0" && std::string(hl::HL_VERSION) == std::string(hlset::PLUGIN_VERSION), "versions 2.54.0 or later, matching");
    C(std::string(hsw::VERSION) >= "1.4.0" && std::string(l5::VERSION) >= "1.2.0", "sweeps 1.4.0, last5 1.2.0");
    // the real nightly file (hodlod_levels 1.15.0, ES built 2026-11-26)
    std::ifstream in("es_sweeps_1126.csv"); std::stringstream ss; ss << in.rdbuf(); const std::string txt = ss.str();
    const hsw::File F = hsw::parse(txt, "ES");
    C(F.ok && F.l5.size() == 5, "real ES file: 5 days");
    C(F.l5.size() == 5 && F.l5[0].date == "2026-11-25" && F.l5[0].first == "LOD" && F.l5[0].hodT == 897 && F.l5[0].hodLv == "AsiaHI PS0" && F.l5[0].lodLv == "CWL PS", "11/25 row");
    C(F.l5.size() == 5 && F.l5[2].hodLv.empty() && F.l5[2].lodLv.empty(), "11/23: none swept = empty");
    C(F.l5.size() == 5 && F.l5[4].date == "2026-11-19" && F.l5[4].first == "HOD", "oldest last");
    C(!F.hi.empty() && F.secK == 4, "the other rows still read");
    // bad rows skipped, never a crash
    const std::string bad = "VERSION,1\nMARKET,ES\nROW,HI,PHH,45,52,120\n"
        "L5,2026-11-25,LOD,897,A B C,528,-\nL5,2026-13-01,HOD,500,-,600,-\nL5,2026-11-24,MID,500,-,600,-\nL5,2026-11-24,HOD,1500,-,600,-\n"
        "L5,2026-11-24,HOD,500,ONH;rm,600,-\nL5,2026-11-24,HOD,500,ONH  PDH,600,-\nL5,2026-11-24,HOD,500\nL5,2026-11-24,HOD,500,,600,-\n"
        "L5,2026-11-23,HOD,543,ONH AsiaHI,897,-\n";
    const hsw::File B = hsw::parse(bad, "ES");
    C(B.ok && B.l5.size() == 1 && B.l5[0].date == "2026-11-23", "8 bad L5 rows skipped, the good one kept");
    std::string many = "VERSION,1\nMARKET,ES\nROW,HI,PHH,45,52,120\n"; for (int i = 1; i <= 9; i++) many += "L5,2026-11-0" + std::to_string(i) + ",HOD,500,-,600,-\n";
    C(hsw::parse(many, "ES").l5.size() == 7, "(HodLodLast5 1.3.0) at most 7 days kept");
    C(hsw::parse("VERSION,1\nMARKET,ES\nROW,HI,PHH,45,52,120\n", "ES").l5.empty(), "an older file: no days");
    // day / date / time
    C(l5::dow("2026-11-25") == "Wed" && l5::dow("2026-11-19") == "Thu" && l5::dow("2026-11-23") == "Mon" && l5::dow("2024-02-29") == "Thu" && l5::dow("2027-01-01") == "Fri", "day of the week");
    C(l5::md("2026-11-25") == "11/25" && l5::md("2026-01-05") == "1/05", "date");
    C(l5::clk(897) == "2:57" && l5::clk(510) == "8:30" && l5::clk(720) == "12:00", "12-hour CT time");
    // the calendar's height from its status file
    C(l5::calHeight("lsEventCal 1.1.0\nVERSION,1.1.0\nMARKET,ES\nSOURCE,file\nPLACE,top left 0,0 212x34\nROW,none\n") == 34, "calendar 34 px");
    C(l5::calHeight("VERSION,1.1.0\nPLACE,nothing to show\n") == -1 && l5::calHeight("PLACE,top left 0,0 212x\n") == -1 && l5::calHeight("") == -1 && l5::calHeight("PLACE,top left 0,0 2x9999\n") == -1, "calendar not drawn / garbled = -1");
    C(l5::calHeight("PLACE,top left 0,0 212x30\r\n") == 30, "CRLF ok");
    C(l5::calHeight("VERSION,1.2.0\nPLACE,top centre 412,15 350x30\n") == 30, "(1.0.1) top centre: 30 px");
    // layout: band 70 .. 470, pane left 0, last bar 800
    const l5::Draw P = l5::layout(F.l5, M, 0, 70, 470, 800);
    C(P.ok && P.shown == 5, "drawn, 5 days");
    C(P.l == -1, "flush left: the left border just off the pane edge (no black space)");
    C(std::abs((P.t - 70) - (470 - P.b)) <= 1, "5 days: centred vertically in the band");
    C(P.b - P.t == l5::height(5), "height");
    // (HodLodLast5 1.1.0, Rassul 2026-12-01 08:21-08:24 CT, Swept-Box-Columns.html) one row per day: Day | LOD | HOD; the 1st extreme's time boxed in amber
    int boxes = 0, days = 0, amber = 0; bool inBox = true;
    for (const l5::Item& it : P.items) { if (it.k == 0 && it.col == l5::C_TAG) boxes++; if (it.k == 1 && (it.s.rfind("Wed ", 0) == 0 || it.s.rfind("Tue ", 0) == 0 || it.s.rfind("Mon ", 0) == 0 || it.s.rfind("Fri ", 0) == 0 || it.s.rfind("Thu ", 0) == 0)) days++;
        if (it.k == 1 && it.col == l5::C_AMBER) amber++;
        if (it.k != 0 && (it.l < P.l || it.r > P.r || it.t < P.t || it.b > P.b)) inBox = false; }
    C(boxes == 5 && amber == 5 && days == 5, "a boxed amber 1st time and a 'Wed 25' label per day");
    C(inBox, "everything inside the panel");
    int yW = -1, yL = -1, yH = -1, xL = -1, xH = -1, yLodT = -1, yHodT = -1; for (const l5::Item& it : P.items) { if (it.k == 1 && it.s == "Wed 25") yW = it.t; if (it.k == 1 && it.s == "LOD") { yL = it.t; xL = it.l; } if (it.k == 1 && it.s == "HOD") { yH = it.t; xH = it.l; }
        if (it.k == 1 && it.s == "8:48") { yLodT = it.t; } if (it.k == 1 && it.s == "2:57") { yHodT = it.t; } }
    (void)yLodT; (void)yHodT; bool lodOn = false, hodOn = false; for (const l5::Item& it : P.items) if (it.k == 1 && it.t == yW) { if (it.s == "8:48") lodOn = true; if (it.s == "2:57") hodOn = true; }
    C(yW >= 0 && lodOn && hodOn, "11/25: LOD and HOD on the day's one row");
    C(yL >= 0 && yL == yH && xL < xH, "LOD and HOD headers on one row, LOD first");
    int wLodHdr = 0, l2 = -1, r2 = -1; for (const l5::Item& it : P.items) if (it.k == 1 && it.s == "LOD") { wLodHdr = it.r - it.l; l2 = it.l; r2 = it.r; }
    C(wLodHdr > M("LOD", true), "the LOD header spans its column (the host centres it)");
    bool timeIn = false; for (const l5::Item& it : P.items) if (it.k == 1 && it.s == "8:48" && it.l >= l2 && it.r <= r2) timeIn = true;
    C(timeIn, "the LOD time sits in the LOD column");
    C(P.b - P.t < 2 * 10 * l5::ROW / 2 + 60, "about half the old height (5 rows + headers)");
    bool ov = false; for (size_t a = 0; a < P.items.size(); a++) for (size_t b = a + 1; b < P.items.size(); b++) { const l5::Item& x = P.items[a]; const l5::Item& y = P.items[b];
        if (x.k == 1 && y.k == 1 && x.t == y.t && x.l < y.r && y.l < x.r) ov = true; }
    C(!ov, "no overlapping text");
    C(l5::favorite(F.l5, 5, 1) == "AHI / ONH 1 of 5", "(1.2.0) HOD favorite over 5 days (11/25, 11/20, 11/19); (1.4.0) one level a cell: AsiaHI, ONH, PhrH");
    { std::vector<l5::Day> v(3); v[0].lodLv = "PhrL LonLO"; v[1].lodLv = "ONL"; v[2].lodLv = "PhrL PDL"; v[0].hodLv = "ONH"; v[1].hodLv = "PhrH"; C(l5::favorite(v, 3, 0) == "PhrL 2 of 3", "favorite: most often");
      C(l5::favorite(v, 3, 1) == "ONH / PhrH 1 of 3", "favorite: a tie shows both, newest first"); std::vector<l5::Day> e(2); C(l5::favorite(e, 2, 0) == "-", "favorite: none swept"); }
    bool favRow = false; for (const l5::Item& it : P.items) if (it.k == 1 && it.s == "Favorite") favRow = true;
    bool noTitle = true; for (const l5::Item& it : P.items) if (it.k == 1 && it.s == "Last 5 days swept") noTitle = false;
    C(favRow && noTitle, "(1.2.0) a Favorite row, no title");
    C(has(P.text, "Favorite LOD ") && has(P.text, "Wed 25 LOD 8:48 - [1st] HOD 2:57 AHI")   /* (1.4.1) short names */ && has(P.text, "Thu 19 LOD") && has(P.text, "HOD 8:36 PhrH [1st]")   /* (1.4.0) one stats level a cell */, "status text");
    // short band: the oldest days drop; none fit = not drawn
    const l5::Draw S3 = l5::layout(F.l5, M, 0, 100, 100 + l5::height(3) + 5, 800);
    C(S3.ok && S3.shown == 3 && has(S3.text, "Wed 25") && !has(S3.text, "Thu 19"), "short band: the newest 3 days");
    C(!l5::layout(F.l5, M, 0, 100, 140, 800).ok, "no room: not drawn");
    C(!l5::layout(F.l5, M, 0, 70, 470, 120).ok, "too narrow: not drawn");
    C(!l5::layout(std::vector<l5::Day>(), M, 0, 70, 470, 800).ok, "no rows: not drawn");
    // the box centred on the candles (cx = the middle of the room)
    hl::View v; v.tmOk = hsw::timeCum(F, v.tmCum); v.tmOpenMin = 510; v.tm2Ok = hsw::timeCum2(F, v.tm2Cum, v.tm2Open); v.secOk = hsw::secRow(F, v.secK, v.secMin, v.secPct, v.secLast, v.secOpen);
    const hsb::Draw H = hsb::layout(v, M, 0, 900, 0, 1200);   // (2.54.1) the host docks it bottom-left again (cx = the pane's left edge)
    C(H.ok && H.l == 0 && H.b == 900, "HOD / LOD box docked bottom-left");
    std::printf("t_hl2540: %d pass, %d fail\n", ok, f);
    return f ? 1 : 0;
}
