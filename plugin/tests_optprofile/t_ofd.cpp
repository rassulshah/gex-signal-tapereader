// t_ofd.cpp - OptFeedLogic 1.0.0 (lsOptionsProfile 2.4.0, Rassul 2026-12-21 20:52 CT "yes"): the options imported into IRT -> the stream file
// the Excel reader wrote. g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_ofd.cpp -o t && ./t
#include "../OptFeedLogic.h"
#include <cstdio>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
int main() {
    C(std::string(ofd::VERSION) == "1.0.0", "OptFeedLogic 1.0.0");
    ofd::Sym s;
    C(ofd::parseSym("G4TZ6 P3640", "GC", s) && s.series == "G4TZ6" && s.cp == 'P' && s.k == 3640, "GC put 3640");
    C(ofd::parseSym("H3MZ6 C491", "HG", s) && std::fabs(s.k - 4.91) < 1e-12 && s.cp == 'C', "HG C491 = 4.91");
    C(ofd::parseSym("ML3Z6 C8150", "CL", s) && std::fabs(s.k - 81.5) < 1e-12, "CL C8150 = 81.50");
    C(ofd::parseSym("HN3Z6 P2950", "NG", s) && std::fabs(s.k - 2.95) < 1e-12, "NG P2950 = 2.95");
    C(ofd::parseSym("MO3Z6 C1075", "6E", s) && std::fabs(s.k - 1.075) < 1e-12, "6E C1075 = 1.075");
    C(!ofd::parseSym("GCG7", "GC", s) && !ofd::parseSym("G4TZ6  P3640", "GC", s) && !ofd::parseSym("G4TZ6 X3640", "GC", s) && !ofd::parseSym("G4TZ6 P36a0", "GC", s)
      && !ofd::parseSym("g4tz6 P3640", "GC", s) && !ofd::parseSym("G4TZ6 P0", "GC", s) && !ofd::parseSym("G4TZ6 P3640.COMEX", "GC", s), "not options: futures, 2 spaces, X, letters, lower case, 0, an exchange suffix");
    // the series: Mon 2026-12-21 20:52 CT (the Tuesday session): G4TZ6 (Tue 12-22 12:30) is next; G3MZ6 (Mon 12-21) expired; G4WZ6 (Wed) later; ES ignored
    const long long now = ovl::ctKey(2026, 12, 21, 20 * 3600 + 52 * 60);
    std::vector<std::string> L = { "GCG7", "G3MZ6 P3700", "G4TZ6 C3620", "G4TZ6 P3620", "G4TZ6 C3625", "G4TZ6 P3640", "G4WZ6 C3650", "E3AZ6 C7400", "ESH7", "XYZ" };
    {   const ofd::Pick p = ofd::pickSeries(L, "GC", now, 2026);
        C(p.series == "G4TZ6" && p.expiry == ovl::ctKey(2026, 12, 22, 12 * 3600 + 30 * 60) && p.seriesSeen == 3, "next series G4TZ6, Tue 12:30 (3 gold series seen): " + p.series + " " + std::to_string(p.seriesSeen)); }
    {   const ofd::Pick p = ofd::pickSeries(L, "GC", ovl::ctKey(2026, 12, 22, 13 * 3600), 2026);
        C(p.series == "G4WZ6", "after Tuesday 12:30: Wednesday's G4WZ6"); }
    {   const ofd::Pick p = ofd::pickSeries({ "G3MZ6 P3700" }, "GC", now, 2026); C(p.series.empty() && p.why.find("expired") != std::string::npos, "only an expired series: says import the next: " + p.why); }
    {   const ofd::Pick p = ofd::pickSeries({ "GCG7" }, "GC", now, 2026); C(p.series.empty() && p.why.find("no option") != std::string::npos, "no options: " + p.why); }
    {   const ofd::Pick p = ofd::pickSeries(L, "ES", now, 2026); C(p.series.empty(), "ES: E3AZ6 expired Monday 15:00"); }
    // rows, paired, ordered; a strike with one side only
    const std::vector<ofd::Row> R = ofd::rowsOf(L, "GC", "G4TZ6");
    C(R.size() == 3 && R[0].k == 3620 && R[0].c.on && R[0].p.on && R[1].k == 3625 && R[1].c.on && !R[1].p.on && R[2].k == 3640 && !R[2].c.on && R[2].p.on, "rows 3620 (C+P), 3625 (C), 3640 (P)");
    // the text, parsed back by the Options Profile's own parser
    std::vector<ofd::Row> R2 = R;
    R2[0].c.bid = 22.6; R2[0].c.ask = 24.1; R2[0].c.bidq = 10; R2[0].c.askq = 19; R2[0].c.vol = 0; R2[0].c.last = 0; R2[0].c.settle = 28.6;
    R2[0].p.bid = 11.2; R2[0].p.ask = 12.1; R2[0].p.vol = 2; R2[0].p.last = 12.7;
    R2[2].p.bid = 19.5; R2[2].p.ask = 21.3; R2[2].p.vol = 3; R2[2].p.last = 19.6;
    for (ofd::Row& r : R2) { r.c.seen = ofd::VOL_AFTER; r.p.seen = ofd::VOL_AFTER; }   // (REVIEW-240 S1) the legs have had data for 3 writes
    ofd::Fut F; F.und = "GCG7"; F.exch = "COMEX"; F.prod = "GC"; F.bid = 3630.4; F.ask = 3630.6; F.last = 3630.5; F.vol = 80660; F.settle = 3635.9; F.uTime = "2026-12-21 20:52:00";
    int rows = 0; const std::string t = ofd::streamText("2026-12-21 20:52:01", "IRT|.All Symbols", F, R2, &rows);
    const ofl::Snap S = ofl::parse(t);
    C(S.ok && rows == 3 && S.rows.size() == 3 && S.series == "G4TZ6" && S.und == "GCG7" && S.prod == "GC" && S.exch == "COMEX" && S.tag == "IRT_.All_Symbols", "the Options Profile parses it: " + S.why + " series " + S.series + " tag " + S.tag);
    C(S.wKey == ovl::ctKey(2026, 12, 21, 20 * 3600 + 52 * 60 + 1) && S.uKey == ovl::ctKey(2026, 12, 21, 20 * 3600 + 52 * 60), "W and U times");
    C(S.rows[0].c.bid == 22.6 && S.rows[0].c.ask == 24.1 && std::isnan(S.rows[0].c.last) && S.rows[0].c.vol == 0 && S.rows[0].p.vol == 2 && S.rows[0].p.last == 12.7, "call 3620: bid / ask, no last (0 = none), volume 0 kept; put 3620 vol 2 last 12.7");
    C(std::isnan(S.rows[1].p.bid) && std::isnan(S.rows[1].p.vol) && std::isnan(S.rows[2].c.bid), "a missing side is empty");
    C(std::fabs(S.fmid() - 3630.5) < 1e-9 && std::isnan(S.fbought), "futures mid 3630.5, no Rithmic bought / sold");
    C(t.find("S,3620,G4TZ6_C3620,10,22.6,24.1,19,,0,28.6,G4TZ6_P3620,,11.2,12.1,,12.7,2,\r\n") != std::string::npos, "the S line as the Excel reader wrote it: " + t.substr(t.find("S,3620"), 90));
    // HALF strikes each side of the money: 200 strikes 3000..3995, the money at 3600 -> 121 rows 3300..3900; at 3990 -> clipped at the top
    std::vector<std::string> big; for (int k = 3000; k < 4000; k += 5) { big.push_back("G4TZ6 C" + std::to_string(k)); big.push_back("G4TZ6 P" + std::to_string(k)); }
    const std::vector<ofd::Row> RB = ofd::rowsOf(big, "GC", "G4TZ6"); ofd::Fut F2 = F; F2.bid = 3599.9; F2.ask = 3600.1;
    const ofl::Snap SB = ofl::parse(ofd::streamText("2026-12-21 20:52:01", "IRT", F2, RB, &rows));
    C(RB.size() == 200 && rows == 121 && SB.ok && SB.rows.front().k == 3300 && SB.rows.back().k == 3900, "200 strikes: 121 rows 3300..3900 around 3600: " + std::to_string(rows));
    { ofd::Fut F3 = F; F3.bid = 3989.9; F3.ask = 3990.1; const ofl::Snap S3 = ofl::parse(ofd::streamText("2026-12-21 20:52:01", "IRT", F3, RB, &rows));
      C(S3.ok && rows == 62 && S3.rows.front().k == 3690 && S3.rows.back().k == 3995, "the money near the top: 3690..3995 (62 rows): " + std::to_string(rows)); }
    C(ofd::streamText("x", "y", F, {}, &rows).empty() && rows == 0, "no rows: no text");
    C(ofd::fileName("GC", "G4TZ6") == "LRA-OptStream-GC-G4TZ6.csv" && ofd::exchOf("CL") == "NYMEX" && ofd::exchOf("6E") == "CME" && ofd::prodOf("EU") == "6E", "names");
    // ---- REVIEW-240
    {   // S1: a leg's volume only once it has had data for VOL_AFTER writes; nothing before the futures has a two-sided quote
        std::vector<ofd::Row> R3 = R2; R3[0].p.seen = ofd::VOL_AFTER - 1;
        const std::string t3 = ofd::streamText("2026-12-21 20:52:01", "IRT", F, R3, &rows);
        C(t3.find("G4TZ6_P3620,,11.2,12.1,,12.7,,\r\n") != std::string::npos, "S1: a fresh leg's volume is blank (not 0): " + t3.substr(t3.find("S,3620"), 90));
        ofd::Fut Fq = F; Fq.bid = 0; C(ofd::streamText("x", "IRT", Fq, R2, &rows).empty(), "S1: no futures bid: nothing written");
        Fq = F; Fq.ask = std::nan(""); C(ofd::streamText("x", "IRT", Fq, R2, &rows).empty(), "S1: no futures ask: nothing written"); }
    {   // S8: getProperty's floats without float noise; sizes / volumes whole numbers
        std::vector<ofd::Row> R4 = R2; R4[0].p.bid = (double)14.6f; R4[0].p.ask = (double)15.7f; R4[0].p.last = (double)0.05f; R4[0].p.vol = (double)25.0f; R4[0].p.bidq = (double)4.0f;
        ofd::Fut F4 = F; F4.bid = (double)3636.2f; F4.ask = (double)3636.3f; F4.last = (double)3630.1f; F4.vol = (double)123456.0f;
        const std::string t4 = ofd::streamText("2026-12-21 20:52:01", "IRT", F4, R4, &rows);
        C(t4.find("U,GCG7,COMEX,GC,3636.2,3636.3,3630.1,123456,,,") != std::string::npos, "S8: the futures line without float noise: " + t4.substr(t4.find("U,"), 60));
        C(t4.find("G4TZ6_P3620,4,14.6,15.7,,0.05,25,\r\n") != std::string::npos, "S8: an option leg without float noise: " + t4.substr(t4.find("S,3620"), 90));
        C(ofd::numQ(4.0) == "4" && ofd::numQ(0) == "" && ofd::numQ(0, true) == "0" && ofd::num(1.175250053) == "1.17525" && ofd::num(21500.25) == "21500.25", "S8: numQ / num"); }
    {   // B1: expired series and other markets never fill the cap; the live series is found behind 10,000 of them
        ofd::Scan sc; std::map<std::string, long long> dead;
        for (int i = 0; i < 6000; ++i) ofd::scanAdd("G3MZ6 C" + std::to_string(3000 + i), "GC", now, 2026, dead, 0, sc);      // expired Monday's
        for (int i = 0; i < 4000; ++i) ofd::scanAdd("E3AZ6 C" + std::to_string(7000 + i), "GC", now, 2026, dead, 0, sc);      // ES options
        ofd::scanAdd("GCG7", "GC", now, 2026, dead, 0, sc); ofd::scanAdd("G4TZ6 C3640", "GC", now, 2026, dead, 0, sc); ofd::scanAdd("G4TZ6 P3640", "GC", now, 2026, dead, 0, sc);
        const ofd::Pick p = ofd::pickSeries(sc.live, "GC", now, 2026);
        C(sc.live.size() == 2 && sc.expired == 6000 && sc.optLike == 10002 && !sc.capped && p.series == "G4TZ6", "B1: the live series behind 10,000 expired / ES options: " + p.series + " kept " + std::to_string(sc.live.size()));
        C(sc.exp.size() == 3, "B1: each series code looked up once (" + std::to_string(sc.exp.size()) + ")");
        ofd::Scan sc2; dead["G4TZ6"] = 1000; ofd::scanAdd("G4TZ6 C3640", "GC", now, 2026, dead, 500, sc2); ofd::scanAdd("G4WZ6 C3640", "GC", now, 2026, dead, 500, sc2);
        C(sc2.dead == 1 && sc2.live.size() == 1 && ofd::pickSeries(sc2.live, "GC", now, 2026).series == "G4WZ6", "S6: a dead series is skipped while marked");
        ofd::Scan sc3; ofd::scanAdd("G4TZ6 C3640", "GC", now, 2026, dead, 1000, sc3); C(sc3.dead == 0 && sc3.live.size() == 1, "S6: ... and tried again after");
        ofd::Scan e1; e1.expired = 3; ofd::Scan e2; e2.dead = 1; ofd::Scan e3;
        C(ofd::whyNone(e1).find("expired") != std::string::npos && ofd::whyNone(e2).find("no data") != std::string::npos && ofd::whyNone(e3).find("no option") != std::string::npos, "why none: expired / no data / none");
        ofd::Scan cap; for (size_t i = 0; i <= ofd::MAX_LEGS * 4; ++i) ofd::scanAdd("G4TZ6 C" + std::to_string(1000 + i), "GC", now, 2026, dead, 2000, cap);
        C(cap.capped && cap.live.size() == ofd::MAX_LEGS * 4, "B1: the cap counts live legs only, and says so"); }
    {   // S3 / S6: the window read and written; no data in the whole window
        int lo = 0, hi = 0; C(ofd::windowOf(RB, 3600, lo, hi) && RB[(size_t)lo].k == 3300 && RB[(size_t)hi].k == 3900, "S3: the window = the rows written");
        C(ofd::windowEmpty(RB, lo, hi) && !ofd::windowEmpty(R2, 0, 2), "S6: a window with no data / with data"); }
    {   // S7: the chart's words when the options come from IRT
        C(ofd::chartStatus("No stream - open board", false, true, true, false, "no option of this market imported into IRT", "GC") == "Import GC strikes", "S7: none imported");
        C(ofd::chartStatus("No stream - open board", false, true, true, false, "every imported series has expired - import the next session's strikes", "GC") == "Import next GC strikes", "S7: all expired");
        C(ofd::chartStatus("No stream - open board", false, true, true, true, "waiting for the futures quote", "GC") == "IRT feed starting", "S7: starting");
        C(ofd::chartStatus("OptStream off - start it", true, false, false, true, "", "GC") == "IRT feed paused" && ofd::chartStatus("Sheet stopped - reopen it", true, true, true, true, "", "GC") == "Futures quiet - no ticks", "S7: paused / quiet");
        C(ofd::chartStatus("Expired - pick next expiry", true, true, true, true, "", "GC") == "Import next GC strikes", "S7: expired");
        C(ofd::chartStatus("No stream - open board", false, true, false, false, "no option", "ES") == "No stream - open board", "S7: ES (no import list, Excel): the old words");
        C(ofd::chartStatus("Ready - no wave yet", true, true, true, true, "ok", "GC") == "Ready - no wave yet", "S7: a working read is left alone");
        for (const char* m : { "Import next GC strikes", "Futures quiet - no ticks", "No IRT feed - GC chart?" }) C(std::string(m).size() <= 24, std::string("S7: fits the column: ") + m); }
    std::printf("t_ofd: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
