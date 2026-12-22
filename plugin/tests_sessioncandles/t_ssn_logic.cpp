// t_ssn_logic.cpp - SessionCandlesLogic 1.0.0: session windows per market (bar END), the after-close hour in no session, the weekend, a broken
// candle, penetrations (look back 3, prior day = PDH / PDL only, a level an earlier session took is not named again, at most 2), Stops, the read
// (PDH / PDL + today's finished sessions, taken = a tick past, the nearest untaken above / below), and the layout's texts in the pane.
// g++ -std=c++17 -fsanitize=address,undefined -Wall -Wextra -Werror -I.. t_ssn_logic.cpp
#include "../SessionCandlesLogic.h"
#include <cstdio>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static const long long D0 = 20803LL * 86400;   // Wed 2026-12-16 00:00 (Central clock as epoch)
static ssn::Bar B(long long t, double o, double h, double l, double c) { ssn::Bar b; b.t = t; b.o = o; b.h = h; b.l = l; b.c = c; return b; }
static long long hm(int day, int h, int m) { return D0 + (long long)day * 86400 + h * 3600 + m * 60; }
int main() {
    chk(ssn::weekdayOf(20803) == 3, "12/16 is a Wednesday");
    chk(ssn::dayLabel(20803) == "Wed 12/16" && ssn::hm12(hm(0, 15, 0)) == "3:00 PM" && ssn::hm12(hm(0, 0, 3)) == "12:03 AM", "labels");
    const ssn::Rth es = ssn::rthOf("ES"), cl = ssn::rthOf("QCL"), gc = ssn::rthOf("GC"), hg = ssn::rthOf("QHG"), eu = ssn::rthOf("EU");
    chk(es.open == 510 && es.close == 900 && cl.open == 480 && cl.close == 810 && gc.open == 440 && gc.close == 750 && hg.open == 430 && eu.close == 840, "RTH hours per market");
    chk(ssn::kindOf(hm(-1, 17, 3), es) == ssn::ASIA && ssn::kindOf(hm(0, 2, 0), es) == ssn::ASIA && ssn::kindOf(hm(0, 2, 3), es) == ssn::LONDON, "Asia ends at 2:00 AM (bar END)");
    chk(ssn::kindOf(hm(0, 8, 30), es) == ssn::LONDON && ssn::kindOf(hm(0, 8, 33), es) == ssn::DAY && ssn::kindOf(hm(0, 15, 0), es) == ssn::DAY && ssn::kindOf(hm(0, 15, 3), es) == -1, "ES: London to 8:30, Day 8:30 - 3:00, after it none");
    chk(ssn::kindOf(hm(0, 8, 3), cl) == ssn::DAY && ssn::kindOf(hm(0, 13, 33), cl) == -1 && ssn::kindOf(hm(0, 7, 21), gc) == ssn::DAY, "CL Day from 8:00, after 1:30 none; GC Day from 7:20");
    chk(ssn::dayOf(hm(-1, 17, 3)) == 20803 && ssn::dayOf(hm(-1, 17, 0)) == 20802 && ssn::dayOf(hm(0, 16, 0)) == 20803, "a candle ending after 5:00 PM belongs to the next trading day");
    // a synthetic day: prior Day (Tue) 100-110, Asia 98-104 (took PDL), London 101-106 (took AH), Day 97-108 (DL<AL? no: AL taken? see below)
    std::vector<ssn::Bar> b;
    b.push_back(B(hm(-1, 8, 33), 105, 110, 100, 101)); b.push_back(B(hm(-1, 15, 0), 101, 102, 100.5, 101.5));   // Tue Day: 100 - 110
    b.push_back(B(hm(-1, 15, 30), 101.5, 102, 100.5, 101));                                                      // after the close: no session, never a level
    b.push_back(B(hm(-1, 17, 3), 101, 104, 98, 103)); b.push_back(B(hm(0, 2, 0), 103, 103.5, 102, 103));          // Asia 98 - 104 (PDL taken)
    b.push_back(B(hm(0, 2, 3), 103, 106, 101, 105)); b.push_back(B(hm(0, 8, 30), 105, 105.5, 102, 104));          // London 101 - 106 (AH taken)
    b.push_back(B(hm(0, 8, 33), 104, 105, 96, 97)); b.push_back(B(hm(0, 9, 0), 97, std::nan(""), 95, 96));        // Day: 96 (LL, AL taken); a broken candle skipped
    b.push_back(B(hm(0, 9, 3), 97, 107, 96.5, 106));                                                              // Day high 107 (LH taken)
    const std::vector<ssn::Sess> S = ssn::sessions(b, es, 180);
    chk(S.size() == 4 && S[0].kind == ssn::DAY && S[1].kind == ssn::ASIA && S[2].kind == ssn::LONDON && S[3].kind == ssn::DAY, "4 sessions (the after-close candle in none)");
    chk(S[0].h == 110 && S[0].l == 100 && S[0].done && S[1].done && S[2].done && !S[3].done && S[3].l == 96 && S[3].h == 107, "highs / lows, done flags, the broken candle skipped");
    const ssn::Pen pa = ssn::pens(S, 1, 0.25), pl = ssn::pens(S, 2, 0.25), pd = ssn::pens(S, 3, 0.25);
    chk(ssn::penLines(S, 1, pa.lo, false) == std::vector<std::string>{ "AL<PDL" } && pa.hi.empty(), "Asia: AL<PDL");
    chk(ssn::penLines(S, 2, pl.hi, true) == std::vector<std::string>{ "LH>AH" } && pl.lo.empty(), "London: LH>AH");
    chk(ssn::penLines(S, 3, pd.lo, false) == std::vector<std::string>({ "DL<LL", "AL" }) && ssn::penLines(S, 3, pd.hi, true) == std::vector<std::string>{ "DH>LH" },
        "Day: DL<LL with AL under it (PDL not named again - Asia took it), DH>LH (AH not named again - London took it)");
    chk(!ssn::untaken(S, 0, false, 0.25) && !ssn::untaken(S, 1, false, 0.25) && ssn::untaken(S, 0, true, 0.25) && ssn::untaken(S, 3, true, 0.25), "Stops: PDL / AL taken, PDH and today's Day high not");
    // the read at 9:03: PDH 110 / PDL 100 (taken), AH 104 / AL 98, LH 106 / LL 101 - the Day is running, not a level yet
    const ssn::Read R = ssn::cobLevels(b, S, 0.25);
    chk(R.ok && R.all.size() == 6 && R.up && R.up->nm == "PDH" && R.dn == nullptr, "above PDH 110 (AH / LH taken), below none (PDL, AL, LL taken)");
    bool tk = true; for (const auto& v : R.all) if ((v.nm == "AH" || v.nm == "LH" || v.nm == "PDL" || v.nm == "AL" || v.nm == "LL") && !v.taken) tk = false;
    chk(tk, "taken: PDL (Asia), AH (London), AL / LL / LH (Day)");
    // a half-tick is not through
    { std::vector<ssn::Bar> c = b; c.back().h = 106.1; c.back().c = 105.5; const auto S2 = ssn::sessions(c, es, 180); const ssn::Read R2 = ssn::cobLevels(c, S2, 0.25);
      const ssn::Lvl* lh = nullptr; for (const auto& v : R2.all) if (v.nm == "LH") lh = &v; chk(lh && !lh->taken && R2.up && R2.up->nm == "LH", "106.1 is not a tick past LH 106: LH keeps its stops"); }
    // the layout in a small pane: everything inside, nothing on a negative width
    { ssn::View v; v.l = 0; v.t = 0; v.r = 900; v.b = 300; v.tick = 0.25; v.dec = 2; int shown = 0; ssn::Box bx;
      const auto P = ssn::layout(S, v, [](const std::string& s) { return (int)s.size() * 7; }, &shown, &R, "ES", &bx);
      bool in = true; for (const auto& p : P) if (p.x0 < v.l || p.x1 > v.r + 2 || p.y0 < v.t || p.y1 > v.b + 1 || p.x1 < p.x0 || p.y1 < p.y0) in = false;
      chk(!P.empty() && in && shown == 3 && bx.ok, "layout: 3 candles (the oldest session may have started before the data: not shown), the read, everything inside the pane");
      chk(ssn::layout(S, ssn::View(), [](const std::string&) { return 10; }).empty(), "no pane: nothing"); }
    {   // (1.3.4, Rassul 2026-12-18 08:12 CT "the current session shouldn't indicate stops until it ends") today's Day (running, its high untaken): no Stops;
        // the same session once it has ended: Stops over it
        ssn::View v; v.l = 0; v.t = 0; v.r = 900; v.b = 300; v.tick = 0.25; v.dec = 2; auto tw = [](const std::string& s) { return (int)s.size() * 7; };
        auto stops = [&](const std::vector<ssn::Sess>& X) { int k = 0; for (const auto& p : ssn::layout(X, v, tw)) if (p.k == 1 && p.s == "Stops") ++k; return k; };
        std::vector<ssn::Sess> E = S; E.back().done = true;
        chk(!S.back().done && ssn::untaken(S, 3, true, 0.25) && stops(S) == 0 && stops(E) == 0, "the running Day session: no Stops (its high and low untaken) (" + std::to_string(stops(S)) + "); ended, no book read: no label - never Stops (1.5.0) (" + std::to_string(stops(E)) + ")");
        // (1.5.0) with the book read: "beyond book" over / under the ended session's untaken high / low, still nothing on the running one
        ssn::Read R; ssn::Liq L3; L3.st = 3; for (const auto& z : E) { R.sesL[ssn::sesKey(z.t1, true)] = L3; R.sesL[ssn::sesKey(z.t1, false)] = L3; }
        auto beyond = [&](const std::vector<ssn::Sess>& X) { int k = 0; for (const auto& p : ssn::layout(X, v, tw, nullptr, &R)) if (p.k == 1 && p.s == "beyond book") ++k; return k; };
        chk(beyond(S) < beyond(E) && beyond(E) >= 2, "(1.5.0) the book read: beyond book over / under the ended Day (" + std::to_string(beyond(S)) + " -> " + std::to_string(beyond(E)) + ")"); }
    // the after-close hour trades: it takes a level set before it (PDH 110 here)
    { std::vector<ssn::Bar> c = b; c[2].h = 111; const auto S3 = ssn::sessions(c, es, 180); const ssn::Read R3 = ssn::cobLevels(c, S3, 0.25);
      chk(R3.ok && R3.up == nullptr && R3.all[0].nm == "PDH" && R3.all[0].taken == hm(-1, 15, 30), "the after-close candle took PDH: no level above"); }
    // (review M2) the hour after the close takes a level too: the Day's high taken at 3:30 PM = no Stops on it, and the next Asia does not name PDH
    { std::vector<ssn::Bar> c; c.push_back(B(hm(-1, 8, 33), 105, 110, 100, 101)); c.push_back(B(hm(-1, 15, 0), 101, 102, 100.5, 101.5));
      c.push_back(B(hm(-1, 15, 30), 101.5, 111, 101, 110.5));                                                    // after the close: through the Day's high 110
      c.push_back(B(hm(-1, 17, 3), 110.5, 112, 109, 111));                                                       // Asia: above 110 and above 111 (the after-close high)
      const auto S4 = ssn::sessions(c, es, 180); const ssn::Pen p4 = ssn::pens(S4, 1, 0.25);
      chk(S4.size() == 2 && S4[0].xh == 111 && !ssn::untaken(S4, 0, true, 0.25) && ssn::untaken(S4, 0, false, 0.25), "the after-close candle took the Day's high: no Stops on it (the low keeps them)");
      chk(p4.hi.empty(), "the next Asia does not name PDH (its stops went in the hour after the close)"); }
    chk(ssn::rthOf("QM").open == 480 && ssn::rthOf("QO").open == 440, "(review L3) E-mini crude / gold: CL / GC hours");
    // (review L2) a narrow pane shows the newest sessions that fit at 40 px each
    chk(ssn::shownFrom(S, 64 + 16 + 80) == 2 && ssn::shownFrom(S, 2000) == 1, "a narrow pane: the newest 2 sessions");
    chk(ssn::sessions(std::vector<ssn::Bar>(), es, 180).empty() && !ssn::cobLevels(std::vector<ssn::Bar>(), S, 0.25).ok, "no candles: nothing");
    std::printf("t_ssn_logic: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
