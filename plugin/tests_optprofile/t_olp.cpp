// t_olp.cpp -- OptLeftLogic 1.0.0 (lsOptionsProfile 2.0.0): the left Options profile on the GC 12/18 10:46 AM example
// (mockup put-support-options.html View 1), a down wave, the snapshot parse, the zone end and the layout.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_olp.cpp -o t && ./t
#define OLP_KEY_MIN_X 1.0   // (1.12.0) the cases below were built on the minimum of 1.0x; the chart's 1.5x: t_olp112.cpp
#include "../OptLeftLogic.h"
#include <functional>
#include <cstdio>
#include <fstream>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
static bool hasText(const olp::Draw& d, const std::string& s) { for (const olp::Item& it : d.items) if (it.k == 1 && it.s == s) return true; return false; }
int main() {
    C(std::string(olp::VERSION) == "1.12.0", "OptLeftLogic 1.12.0");
    C(olp::C_ZONE_PUT != olp::C_PUT && olp::C_ZONE_CALL != olp::C_CALL, "zone fill fainter than the badge colours");
    // the dealer file: 3655 .. 3670 (the 1.3.0 block below adds 3650 / 3675); the grid at 10:27 (the Rly top) and 10:46
    ovl::Hist H; const char* L[] = {
        "OVK|3655.00,3660.00,3665.00,3670.00",
        "OVH|37620|2026-12-18|456,634,129,310",      // 10:27: total = puts + calls
        "OVP|37620|2026-12-18|305,439,65,178",
        "OVH|38760|2026-12-18|459,646,160,343",      // 10:46
        "OVP|38760|2026-12-18|307,450,87,183" };
    for (const char* l : L) C(ovl::parseLine(H, l), std::string("parse ") + l);
    olp::Snap N;
    C(olp::parseSnapLine(N, H, "OVOP|38760|2026-12-18|174,435,232,356") && olp::parseSnapLine(N, H, "OVOC|38760|2026-12-18|62,204,246,119")
      && olp::parseSnapLine(N, H, "OVG|38760|2026-12-18|-318545,-666574,-145772,-1027483") && N.ok, "snapshot rows");
    { olp::Snap X = N; C(!olp::parseSnapLine(X, H, "OVOP|38760|2026-12-18|1,2,3") && X.ok, "wrong length refused, the snapshot kept");
      C(!olp::parseSnapLine(X, H, "OVOC|38760|2026-12-18|1,2,-3,4") && X.ok, "negative OI refused");
      C(olp::parseSnapLine(X, H, "NODE|1|2") && X.ok, "other rows ignored"); }
    const long long tExt = ovl::ctKey(2026, 12, 18, 10 * 3600 + 27 * 60);
    const olp::Out o = olp::build(H, N, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6, std::nan(""), 3662.0);   // (1.4.0) the pullback so far: 3670.3 -> 3662.0
    C(o.ok && o.oiOk && o.rows.size() == 4 && o.rows.front().k == 3655 && o.rows.back().k == 3670, "rows 3655 .. 3670: " + o.why);
    // (1.3.0, the data review) the strikes reach one strike step past the wave (0.25 ATR = 0.9 here): with 3650 / 3675 in the file, the
    // 3650 put wall 3.3 under the wave's start (2,164 OI + 530 today = 2,694, 3x 3660) becomes PS; 3675 (+90 calls since the top) CR
    {   ovl::Hist H6; for (const char* l : { "OVK|3650.00,3655.00,3660.00,3665.00,3670.00,3675.00", "OVH|37620|2026-12-18|700,456,634,129,310,600", "OVP|37620|2026-12-18|500,305,439,65,178,90",
            "OVH|38760|2026-12-18|756,459,646,160,343,689", "OVP|38760|2026-12-18|530,307,450,87,183,89" }) ovl::parseLine(H6, l);
        olp::Snap N6; olp::parseSnapLine(N6, H6, "OVOP|38760|2026-12-18|2164,174,435,232,356,1811"); olp::parseSnapLine(N6, H6, "OVOC|38760|2026-12-18|865,62,204,246,119,713");
        olp::parseSnapLine(N6, H6, "OVG|38760|2026-12-18|-3318888,-318545,-666574,-145772,-1027483,-2684129");
        const olp::Out o6 = olp::build(H6, N6, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6, std::nan(""), 3662.0);
        C(o6.ok && o6.rows.size() == 6 && o6.rows.front().k == 3650 && o6.rows.back().k == 3675, "1.3.0: rows 3650 .. 3675 (one strike step past the wave)");
        // (1.6.0, Rassul 2026-12-23 14:42 CT "I agree that ps and cr need at least 1 and your recommendation .go") 3660 has 0.8x and 3665 0.5x: no badge in this move; the bigger move before it has the walls
        C(o6.ps < 0 && o6.cr < 0 && o6.psMv == -1 && o6.crMv == -1 && !o6.zone, "1.6.0: PS 3660 was 0.8x, CR 3665 0.5x: no badge (the 3650 wall is under the start, 3675 over the high)");
        {   const std::vector<olp::Move> M = { { 3648.0, 3676.0, 3662.0 }, { 3640.0, 3676.0, 3662.0 } }; const olp::Out g = olp::build(H6, N6, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6, std::nan(""), 3662.0, 0, M);
            C(g.ps >= 0 && g.rows[(size_t)g.ps].k == 3650 && g.psMv == 1 && olp::keyRatioText(g, g.ps) == "2.4x" && g.cr >= 0 && g.rows[(size_t)g.cr].k == 3675 && g.crMv == 1 && olp::keyRatioText(g, g.cr) == "2.2x" && g.zone && std::fabs(g.fib - o6.fib) < 1e-9, "the bigger move 3648 - 3676: PS 3650 2.4x, CR 3675 2.2x; the 38.2% shown stays this move's");
            C(olp::statusText(g, 1).find("PS from bigger move 1, CR from bigger move 1") != std::string::npos, "the status says so: " + olp::statusText(g, 1));
            const std::vector<olp::Move> F1 = { { 3654.0, 3676.0, 3662.0 }, { 3652.0, 3676.0, 3662.0 }, { 3648.0, 3676.0, 3662.0 }, { 3640.0, 3676.0, 3662.0 } }; const olp::Out f = olp::build(H6, N6, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6, std::nan(""), 3662.0, 0, F1);
            C(f.mv.size() == 3 && f.ps >= 0 && f.psMv == 2 && f.crMv == 1, "a start inside this move is not a bigger one; the second bigger move holds the PS; never more than two before it");
            const olp::Out e = olp::build(H6, N6, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6, std::nan(""), 3662.0, 0, { { 3648.0, 3676.0, std::nan("") }, { std::nan(""), 3676.0, 1 }, { 3640.0, 3630.0, 1 } });
            C(e.mv.size() == 2 && e.ps >= 0 && e.cr < 0, "no counter move yet in it: no CR; a broken move is left out"); }
        C(std::fabs(o6.fib - (3670.3 - 0.382 * 17.0)) < 1e-9 && !o6.kept, "the 38.2% level 3663.8");
        // the GC 12-21 7:42 case (the review): wave 3651.1 -> 3665.5, ATR 2.12, price 3653.8; strikes 3640 .. 3670 with the real put OI
        ovl::Hist G; for (const char* l : { "OVK|3640.00,3645.00,3650.00,3655.00,3660.00,3665.00,3670.00", "OVH|25200|2026-12-21|300,400,1300,500,900,700,600", "OVP|25200|2026-12-21|200,250,900,100,300,100,80",
            "OVH|27600|2026-12-21|320,420,1330,520,930,720,640", "OVP|27600|2026-12-21|210,255,912,115,310,104,82" }) ovl::parseLine(G, l);
        olp::Snap NG; olp::parseSnapLine(NG, G, "OVOP|27600|2026-12-21|197,230,1684,136,385,120,90"); olp::parseSnapLine(NG, G, "OVOC|27600|2026-12-21|100,120,300,400,600,700,800");
        const olp::Out og = olp::build(G, NG, ovl::ctKey(2026, 12, 21, 7 * 3600 + 15 * 60), 0.0, +1, 3651.1, 3665.5, 2.12, 3653.8);
        // (1.3.0, Rassul 10:14-10:19 "the most put interest from 38 to 100% of the rly", B) the range 3660.0 (38.2%) .. 3651.1 (the start)
        const long long tE = ovl::ctKey(2026, 12, 21, 7 * 3600 + 15 * 60);
        auto psAt = [&](double px, double xc) { const olp::Out q = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3665.5, 2.12, px, xc); return q.ps >= 0 ? q.rows[(size_t)q.ps].k : -1.0; };
        C(std::fabs(og.fib - 3660.0) < 0.01, "GC 12-21: the 38.2% level 3660.0");
        C(psAt(3663.4, NAN) == 3660, "7:15, price 3663.4: PS 3660 (at the 38.2% level; 3650 is under the start)");
        C(psAt(3658.4, 3658.4) < 0, "(1.6.0) price under 3660 and a close there: 3655 has 0.4x, no PS (was: steps down to 3655)");
        {   const olp::Out q = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3665.5, 2.12, 3658.4, 3658.4, NAN, 0, { { 3641.0, 3665.5, NAN } }); C(q.ps >= 0 && q.rows[(size_t)q.ps].k == 3650 && q.psMv == 1 && olp::keyRatioText(q, q.ps) == "3.8x", "the bigger move from 3641: PS 3650, 3.8x"); }
        { const olp::Out q = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3665.5, 2.12, 3659.2, 3660.3);
          C(q.ps >= 0 && q.rows[(size_t)q.ps].k == 3660 && q.kept && std::fabs(q.zLo - 3660) < 1e-9, "price 3659.2 under 3660, no close under it yet (lowest close 3660.3): 3660 (1.0x) kept"); }
        C(psAt(3653.8, 3653.6) < 0, "a candle closed at 3653.6 under 3655: no PS (3650 is under the Rly's start)");
        { const olp::Out q = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3665.5, 2.12, 3653.8, 3653.6); C(q.rows.size() == 7 && q.rows.front().k == 3640 && q.rows.back().k == 3670 && q.inWave == 5, "(1.5.5) every strike of the file is a row (3640 .. 3670), 5 of them in the wave"); }
        // (Rassul 12-21 12:49 / 12:55) the CR test strike: the most call interest from 0.25 ATR past the high to 1 ATR short of it
        {   const olp::Out q = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3665.5, 2.12, 3663.0, NAN);
            C(q.test >= 0 && q.rows[(size_t)q.test].k == 3665, "CR test: high 3665.5, ATR 2.12 -> 3665 (0.5 past the high, inside 0.53)");
            const olp::Out q2 = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3663.2, 2.12, 3662.0, NAN);
            C(q2.test >= 0 && q2.rows[(size_t)q2.test].k == 3665, "CR test: high 3663.2 -> 3665 (1.8 above, inside 1 ATR)");
            const olp::Out q3 = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3667.0, 2.12, 3664.0, NAN);
            C(q3.test < 0, "CR test: high 3667.0 went 2.0 past 3665 (over 0.25 ATR) and 3670 is 3.0 away (over 1 ATR): no test strike");
            const olp::Out q4 = olp::build(G, NG, tE, 0.0, -1, 3665.5, 3651.1, 2.12, 3653.0, NAN);
            C(q4.test >= 0 && q4.rows[(size_t)q4.test].k == 3650, "PS test (down wave): low 3651.1 -> 3650 (1.1 under, inside 1 ATR)");
            const olp::Out q5 = olp::build(G, NG, tE, 0.0, -1, 3665.5, 3649.4, 2.12, 3652.0, NAN);
            C(q5.test < 0, "PS test: low 3649.4 went 0.6 past 3650 (over 0.25 ATR = 0.53) and 3645 is 4.4 under (over 1 ATR): no test strike");
            // (REVIEW-233 M3) the CR badge (3670: +38 calls since the top, above price) wins when it lies in the window; else the most interest, "Top"
            C(!q.testBadge && std::fabs(q.testPx - 3665) < 1e-9, "the 3665.5 high: CR badge 3670 is 4.5 above (over 1 ATR): the most call interest 3665, not the badge (Top)");
            const olp::Out q6 = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3669.5, 2.12, 3667.0, NAN, 3664.0);
            C(q6.cr < 0 && !q6.testBadge && std::fabs(q6.testPx - 3670) < 1e-9, "(1.4.0) the 3669.5 high: 3670 is over it, never CR; the test is still the most call interest at the top, named Top");
            const olp::Out q6b = olp::build(G, NG, tE, 0.0, +1, 3651.1, 3670.3, 2.12, 3667.0, NAN, 3664.0);
            C(q6b.cr >= 0 && q6b.rows[(size_t)q6b.cr].k == 3670 && q6b.testBadge && q6b.test == q6b.cr, "a 3670.3 high: CR 3670, and the test names the badge");
            if (0) C(q6.cr >= 0 && q6.rows[(size_t)q6.cr].k == 3670 && q6.testBadge && q6.test == q6.cr && std::fabs(q6.testPx - 3670) < 1e-9, "the 3669.5 high: the CR badge 3670 is in the window - the test names the badge");
            // (REVIEW-233 M4) no open-interest snapshot: no writing line (it said "vol new" with no OI evidence)
            olp::Snap none; const olp::Out q7 = olp::build(G, none, tE, 0.0, +1, 3651.1, 3665.5, 2.12, 3663.0, NAN);
            C(q7.ok && !q7.oiOk && olp::writingText(q7, 1).first.empty(), "no OI snapshot: no writing line");
        }
        const olp::Out ow = olp::build(G, NG, tE, -2.5, +1, 3651.1, 3665.5, 2.12, 3658.0, 3658.0);
        C(ow.ok && ow.ps >= 0 && ow.rows[(size_t)ow.ps].k == 3660 && psAt(3658.0, 3658.0) < 0, "a -2.5 offset (the old bug) draws 3660 at 3657.5, under price: it is PS again - why the offset fix matters"); }
    auto R = [&](double k) -> const olp::Row& { for (const olp::Row& r : o.rows) if (r.k == k) return r; return o.rows.front(); };
    C(R(3660).putOI == 435 && R(3660).putVol == 450 && R(3660).callOI == 204 && R(3660).callVol == 196 && olp::putInt(R(3660)) == 885, "3660: 435 + 450 = 885 puts, 204 + 196 calls");
    C(R(3670).callAdd == 28 && R(3665).callAdd == 9 && R(3665).putAdd == 22 && R(3660).putAdd == 11, "added since the top: 3670 +28 calls, 3665 +22 puts / +9 calls, 3660 +11 puts");
    C(o.ps >= 0 && o.rows[(size_t)o.ps].k == 3660 && o.cr >= 0 && o.rows[(size_t)o.cr].k == 3665, "PS 3660 (strongest put interest at / below 3663.6), CR 3665 (the most calls in the pullback's 38-100%, 319 v 279 at 3670)");
    C(R(3660).mOI && !R(3670).mOI && R(3660).vOI && R(3655).vOI && !R(3665).vOI && !R(3670).vOI && R(3670).mG && !R(3660).mG, "mOI 3660, V>OI 3660 / 3655 (kept in the data), mG 3670");
    { int a = 0, b = 0, c = 0; double mv = 0; for (const olp::Row& r : o.rows) { a += r.mOI; b += r.mG; c += r.mV; mv = std::max(mv, r.putVol); } C(a == 2 && b == 1 && c == 2 && R(3660).mV && R(3660).putVol == mv && R(3665).mOI && R(3670).mV, "(1.5.5) as the Levels Profile: puts at / below price 3663.6 (mOI, mV 3660), calls above it (mOI 3665: 246, mV 3670: 160), one mG"); }
    C(olp::tags(R(3660)) == "mV,OI" && olp::tags(R(3670)) == "mV" && olp::tags(R(3665)) == "OI" && olp::tags(R(3655)).empty(), "tags: volume and open interest on one strike share a line (16:02 \"mV,OI\"), no V>OI (15:58)");
    { olp::Row t; t.mV = t.mG = true; olp::Row u; u.mOI = true; olp::Row w; w.mV = w.mOI = w.mG = true; C(olp::tags(t) == "mV" && olp::tags(u) == "OI" && olp::tags(w) == "mV,OI", "(1.9.0) no mG tag, one line"); }
    C(o.zone && std::fabs(o.zLo - 3660) < 1e-9 && std::fabs(o.zHi - 3661.865) < 1e-6, "zone 3660.0 - 3661.9 (PS + 0.5 ATR)");
    // the zone end: the first close under 3660 after the extreme
    { const std::vector<double> cl = { 3660, 3670, 3665, 3662.3, 3663, 3659.9, 3664 };
      C(olp::zoneEnd(cl, 1, o) == -1 && olp::zoneEnd({ 3660, 3670, 3662, 3659.9, 3659 }, 1, o) == 3, "(1.5.2) zone runs on after a close under it that came back; ends while price is through it"); }
    // no snapshot: bars from volume only, only mV
    { const olp::Out q = olp::build(H, olp::Snap(), tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6);
      C(q.ok && !q.oiOk && q.ps >= 0 && q.rows[(size_t)q.ps].k == 3660 && !hasText(olp::layout(q, [](double p) { return (int)std::lround(600 - (p - 3640) * 12); }, [](int, int, int, int) { return true; }, 1, 0, 700, 0, ""), "mOI") && olp::tags(q.rows[(size_t)q.ps]) == "mV", "no OI snapshot: PS from today's puts, only mV"); }
    // a stale snapshot (an hour older than the newest volume row) is not used
    { olp::Snap S2 = N; S2.t -= 3600; const olp::Out q = olp::build(H, S2, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6); C(q.ok && !q.oiOk, "an hour-old snapshot is not used"); }
    // the contract offset moves the prices, not the strikes
    { const olp::Out q = olp::build(H, N, tExt, 1.4, +1, 3654.7, 3671.7, 3.73, 3665.0); C(q.ok && q.rows[(size_t)q.ps].k == 3660 && std::fabs(q.rows[(size_t)q.ps].px - 3661.4) < 1e-9, "offset: strike 3660 at 3661.4"); }
    // a down wave: CR = the strongest call interest at / above price, PS = the most puts added below; mOI on calls; zone under CR
    { const olp::Out q = olp::build(H, N, tExt, 0.0, -1, 3672.0, 3654.0, 4.0, 3662.0);
      C(q.ok && q.cr >= 0 && q.rows[(size_t)q.cr].k == 3665, "down wave CR 3665 (call interest 319 at / above 3662)");
      C(q.oiMax >= 0 && q.rows[(size_t)q.oiMax].k == 3665 && q.zone && std::fabs(q.zHi - 3665) < 1e-9 && std::fabs(q.zLo - 3663) < 1e-9, "down wave: mOI on calls (3665: 246), zone 3663 - 3665"); }
    // (1.5.5, Rassul 2026-12-23 13:19 CT "where are the rest of the strikes ?") a 7-point down wave: 9 strikes 5 apart on the chart, all of them rows; PS / CR as before; the biggest
    // strike under the wave is tagged and sets the bar scale; the marks and the scale are the strikes' ON SCREEN
    {   ovl::Hist E; for (const char* l : { "OVK|7400.00,7405.00,7410.00,7415.00,7420.00,7425.00,7430.00,7435.00,7440.00", "OVH|46800|2026-12-23|60000,50000,70000,190000,90000,100000,80000,60000,50000",
            "OVP|46800|2026-12-23|40000,30000,40000,120000,50000,40000,20000,10000,5000" }) C(ovl::parseLine(E, l), "7-point wave parse");
        olp::Snap S; olp::parseSnapLine(S, E, "OVOP|46800|2026-12-23|9000,1000,2000,28000,3000,1000,500,300,200"); olp::parseSnapLine(S, E, "OVOC|46800|2026-12-23|1000,1000,1000,3000,2000,1500,900,8000,700");
        olp::parseSnapLine(S, E, "OVG|46800|2026-12-23|-10,-20,-30,9000,40,500,60,70,80");
        const long long t = ovl::ctKey(2026, 12, 23, 13 * 3600 + 18 * 60); const olp::Out q = olp::build(E, S, t, 1.0, -1, 7429.0, 7421.25, 2.85, 7423.25, NAN, 7424.0);
        C(q.ok && q.rows.size() == 9 && q.cr >= 0 && q.rows[(size_t)q.cr].k == 7425 && q.ps < 0 && q.inWave == 3, "9 rows, CR 7425 from the wave's range, no PS in it: the rule is unchanged");
        C(olp::statusText(q, 2).find("strikes 9 (3 in the wave)") != std::string::npos, "status: " + olp::statusText(q, 2).substr(0, 80));
        auto yo = [](double p) { return (int)std::lround(700 - (p - 7395) * 11); }; auto ka = [](int, int, int, int) { return true; };
        const olp::Draw d = olp::layout(q, yo, ka, 1, 0, 740, 0, ""); C(d.shown == 9 && d.hidden == 0, "all 9 on the chart");
        auto at = [&](const olp::Draw& D, double k0, const char* s0) { for (const olp::Item& it : D.items) if (it.k == 1 && it.s == s0 && std::abs(it.t - yo(k0 + 1)) < 10) return true; return false; };
        C(at(d, 7415, "mV,OI") && !at(d, 7415, "mG") && [&]() { int m = 0, oi = 0; for (const olp::Item& it : d.items) if (it.k == 1) { m += it.s == "mV" || it.s == "mV,OI"; oi += it.s == "OI" || it.s == "mV,OI"; } return m == 1 && oi == 1; }(), "(1.11.0) one mV and one OI in all: both on 7415");
        int wide = 0; for (const olp::Item& it : d.items) if (it.k == 0 && it.col == olp::C_PUT) wide = std::max(wide, it.r - 7); C(wide == olp::BAR_W, "the 7415 puts bar fills the scale (" + std::to_string(wide) + ")");
        auto y2 = [](double p) { return (int)std::lround(700 - (p - 7418) * 20); };   // zoomed in: 7420 .. 7440 only
        const olp::Draw z = olp::layout(q, y2, ka, 1, 0, 740, 0, ""); int w2 = 0; for (const olp::Item& it : z.items) if (it.k == 0 && it.r <= 7 + olp::BAR_W + 2 && it.b - it.t <= olp::BAR_H && (it.col == olp::C_CALL || it.col == olp::C_PUT)) w2 = std::max(w2, it.r - 7);
        C(z.shown == 5 && z.hidden == 4 && w2 == olp::BAR_W && !hasText(z, "mG"), "zoomed in: the marks and the scale follow the strikes on screen (" + std::to_string(w2) + ")");
        olp::Out n = q; n.price = NAN; const olp::Marks m = olp::marksOf(n, { 0, 1, 2, 99, -1 }); C(m.moiP < 0 && m.moiC == 0 && m.mvC == 2 && m.mg == 2, "no price: the wave's side; row numbers out of range are left out");
        const olp::Marks e = olp::marksOf(q, {}); C(e.mx == 0 && !e.oi(-1) && !e.v(-1) && !e.g(-1), "no rows: no marks"); }
    // (1.3.0) a down wave: CR = the most call interest between the 38.2% retracement (up from the low) and the start, at / above price;
    // price over the last strike with no close over it: kept
    {   const olp::Out q = olp::build(H, N, tExt, 0.0, -1, 3672.0, 3654.0, 4.0, 3661.0);   // 38.2% = 3654 + 0.382 x 18 = 3660.9
        C(q.ok && std::fabs(q.fib - 3660.876) < 1e-6 && q.cr >= 0 && q.rows[(size_t)q.cr].k == 3665, "down wave: CR 3665 (between 3660.9 and 3672, at / above 3661)");
        const olp::Out k = olp::build(H, N, tExt, 0.0, -1, 3672.0, 3654.0, 4.0, 3665.6, 3664.0);
        C(k.cr >= 0 && k.rows[(size_t)k.cr].k == 3665 && k.kept, "price 3665.6 over 3665 (the last strike of 1.0x; 3670 has " + std::to_string(olp::callInt(k.rows[3]) / k.typC) + "), highest close 3664: 3665 kept");
        const olp::Out g = olp::build(H, N, tExt, 0.0, -1, 3672.0, 3654.0, 4.0, 3671.0, 3670.5);
        C(g.cr < 0, "a close at 3670.5 over 3670: no CR"); }
    // (1.5.0) the ratio in the badge: against the AVERAGE put interest of the strikes near price (481, 885, 319, 539: 556); 885 / 556 = 1.6x (was: the median, 510)
    C(std::fabs(o.typP - 556) < 1e-9 && olp::keyRatioText(o, o.ps) == "1.6x" && olp::keyRatioText(o, o.cr) == "1.1x" && olp::keyRatioText(o, 0).empty(), "PS " + olp::keyRatioText(o, o.ps) + " of " + std::to_string(o.typP) + ", CR " + olp::keyRatioText(o, o.cr) + " of " + std::to_string(o.typC));
    // (2026-12-22) near price only: 20 small strikes far away change nothing (they made every strike near price look big: SPX 7300 9.6x v 3.4x on the
    // Levels Profile), 8 steps counts, 9 steps does not; the offset moves the window with the strikes
    {   ovl::Hist F; std::string k = "OVK|", v = "OVH|38760|2026-12-18|", q = "OVP|38760|2026-12-18|", op = "OVOP|38760|2026-12-18|", oc = "OVOC|38760|2026-12-18|";
        for (int i = 0; i < 41; ++i) { const int px = 3560 + 5 * i; const std::string c = i ? "," : ""; const int big = px == 3660 ? 900 : px >= 3620 && px <= 3700 ? 300 : 10;
            k += c + std::to_string(px) + ".00"; v += c + std::to_string(2 * big); q += c + std::to_string(big); op += c + "0"; oc += c + "1"; }
        for (const std::string& l : { k, v, q }) C(ovl::parseLine(F, l), "far strikes parse");
        olp::Snap FN; C(olp::parseSnapLine(FN, F, op) && olp::parseSnapLine(FN, F, oc) && FN.ok, "far strikes snapshot");
        const olp::Out a = olp::build(F, FN, 0 + ovl::ctKey(2026, 12, 18, 38760), 0.0, +1, 3645.0, 3672.0, 3.7, 3661.0);
        C(std::fabs(a.typP - 5400.0 / 16) < 1e-9 && std::fabs(a.typC - 5416.0 / 16) < 1e-9 && a.ps >= 0 && a.rows[(size_t)a.ps].k == 3660 && olp::keyRatioText(a, a.ps) == "2.7x", "near price: 900 / the average of the 16 strikes within 8 steps of 3661 (337.5) = 2.7x: " + std::to_string(a.typP) + " " + std::to_string(a.typC) + " " + olp::keyRatioText(a, a.ps));
        const olp::Out b = olp::build(F, FN, ovl::ctKey(2026, 12, 18, 38760), 2.0, +1, 3647.0, 3674.0, 3.7, 3663.0);
        C(std::fabs(b.typP - a.typP) < 1e-9 && olp::keyRatioText(b, b.ps) == "2.7x", "the same with a contract offset"); }
    // (2026-12-22) the closing grid stays usable while MenthorQ is closed; in the session 30 minutes is old
    {   auto k = [](int d, int h, int m) { return ovl::ctKey(2026, 12, d, h * 3600 + m * 60); };   // 22 = Tuesday, 25 = Friday, 27 = Sunday, 28 = Monday
        C(olp::usable(k(22, 14, 59), k(22, 15, 46)) && olp::usable(k(22, 14, 59), k(22, 23, 0)) && olp::usable(k(22, 14, 59), k(23, 7, 0)) && olp::usable(k(18, 14, 59), k(20, 20, 0)) && olp::usable(k(18, 14, 59), k(21, 8, 0)), "the close: that evening, the night, the weekend");
        C(!olp::usable(k(22, 14, 59), k(23, 9, 0)) && !olp::usable(k(22, 10, 0), k(22, 10, 30)) && olp::usable(k(22, 10, 0), k(22, 10, 29)) && !olp::usable(k(22, 11, 0), k(22, 16, 0)) && !olp::usable(k(21, 14, 59), k(22, 16, 0)) && !olp::usable(0, k(22, 9, 0)), "old in the session, a morning grid after the close, yesterday's close today"); }
    C(ovl::amountText(153341) == "153k" && ovl::amountText(99949) == "99.9k" && ovl::amountText(99950) == "100k" && ovl::amountText(1250000) == "1.2M" && ovl::amountText(45941) == "45.9k" && ovl::amountText(4486) == "4,486", "SPX amounts are short");
    // the header names the index chain
    {   C(olp::sourceName("OVSRC|SPX|1.009273|52860|2026-12-22|67.80") == "SPX" && olp::sourceName("OVSRC|NDX") == "NDX" && olp::sourceName("OVSRC|GC+GLD|10.97|1|2026-12-22|0") == "GC+GLD" && olp::sourceName("OVSRC|").empty() && olp::sourceName("OVSRC|spx|1").empty()
          && olp::sourceName("OVSRC|TOOLONGNAME|1").empty() && olp::sourceName("SRC|SPX|1").empty(), "OVSRC row");
    }
    // bad input
    C(!olp::build(ovl::Hist(), N, tExt, 0, 1, 1, 2, 1, 1).ok && olp::build(H, N, 0, 0, 1, 3653.3, 3670.3, 3.73, 3663.6).ok && !olp::build(H, N, tExt, 0, 1, 3653.3, 3670.3, 3.73, std::nan("")).ok && !olp::build(H, N, tExt, 0, 1, 3653.3, 3670.3, 0, 3663.6).ok, "no data / no price / no ATR: nothing");
    {   // (1.10.0) the title alone: nothing under it, a rule as high as the Day column's, the rows 14 px higher; without data the reason stays
        olp::HeadRead h1; h1.on = h1.titleOnly = true; h1.showStatus = false; h1.dot = olp::C_PUT; auto y1 = [](double p) { return (int)std::lround(330 - (p - 3640) * 6); }; auto all = [](int, int, int, int) { return true; };
        const olp::Draw a = olp::layout(o, y1, all, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &h1), b = olp::layout(o, y1, all, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), nullptr), n = olp::layout(o, y1, all, 1, 0, 700, 0, "MenthorQ data 35 min old", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &h1);
        int rule = 0, low = 0, dot = 0; for (const olp::Item& q : a.items) { rule += q.k == 2 && q.t == q.b && q.t == olp::TITLE_H + olp::HEAD_TITLE - 1; low += q.k == 1 && q.s != "Options" && q.t < olp::TITLE_H + olp::HEAD_TITLE + 8; dot += q.k == 0 && q.col == olp::C_PUT && q.t == olp::TITLE_H + 5; }
        C(a.ok && hasText(a, "Options") && !hasText(a, "since 10:27 AM") && rule == 1 && low == 0 && dot == 1 && a.shown >= b.shown && hasText(b, "since 10:27 AM"), "the title alone"); C(n.shown == 0 && hasText(n, "MenthorQ data 35 min old"), "old data: the reason stays"); }
    {   // (1.8.0) no wave yet: every strike, its bars and tags, no PS / CR, no zone
        const olp::Out w = olp::build(H, N, 0, 0, 0, 0, 0, 0, 3663.6), v = olp::build(H, N, tExt, 0, 1, 3653.3, 3670.3, 3.73, 3663.6); C(w.ok && w.dir == 0 && w.ps < 0 && w.cr < 0 && !w.zone && w.rows.size() == v.rows.size() && w.rows[1].putVol == v.rows[1].putVol && w.rows[1].callOI == v.rows[1].callOI && w.mx > 0, "no wave: the rows alone");
        const olp::Draw d = olp::layout(w, [](double p) { return (int)std::lround(600 - (p - 3640) * 12); }, [](int, int, int, int) { return true; }, 1, 0, 700, 0, ""); C(d.ok && hasText(d, "no wave yet") && !hasText(d, "PS") && !hasText(d, "CR") && hasText(d, "3660") && d.shown > 3, "no wave: drawn, no badge"); C(olp::statusText(w, 1).find("no wave, strikes ") == 0 && olp::topRead(w, true, 3663.6, 1).ps.empty(), "no wave: the status line"); }
    // the layout
    auto yOf = [](double p) { return (int)std::lround(600 - (p - 3640) * 12); };   // 12 px a point
    const olp::Draw d = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0x00000000, "");
    C(d.ok && d.shown == 4 && d.l == 1 && d.r == 191, "4 rows shown in a 190 px column");
    C(hasText(d, "Options") && hasText(d, "since 10:27 AM") && !hasText(d, "885") && hasText(d, "PS") && hasText(d, "1.6x") && hasText(d, "CR") && hasText(d, "mV,OI") && !hasText(d, "V>OI") && !hasText(d, "mG") && hasText(d, "3660"), "header, no number, badges, tags, strike");
    {   int yb = -1, yr = -1; for (const olp::Item& it : d.items) if (it.k == 1) { if (it.s == "PS") yb = it.t; if (it.s == "1.6x") yr = it.t; }
        C(yb > 0 && yr == yb + 16, "the ratio under the PS badge (10:31 \"put the ratio below the PS badge\")"); }
    {   olp::Out x = o; x.src = "SPX"; const olp::Draw ds = olp::layout(x, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "");   // (2026-12-22) the index chain is named
        C(hasText(ds, "SPX since 10:27 AM") && !hasText(ds, "since 10:27 AM") && ds.items.size() == d.items.size(), "header: SPX since 10:27 AM"); }
    { bool inside = true, title = true; for (const olp::Item& it : d.items) { if (it.k == 0 && (it.l < 1 || it.r > 191)) inside = false; if (it.t < 22 && it.k != 2) title = false; }
      C(inside && title, "everything inside the column and under the IRT title row"); }
    { int bars = 0; for (const olp::Item& it : d.items) if (it.k == 0 && it.l < 100 && (it.col == olp::C_PUT_OI || it.col == olp::C_PUT || it.col == olp::C_CALL_OI || it.col == olp::C_CALL)) ++bars; C(bars == 16, "4 bar parts a row (" + std::to_string(bars) + ")"); }
    { const olp::Draw k = olp::layout(o, yOf, [&](int, int t, int, int) { return t < yOf(3662); }, 1, 0, 700, 0, ""); C(k.shown == 2 && k.hidden == 2, "rows under the HOD / LOD table are not drawn"); }
    { const olp::Draw s = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "MenthorQ data 35 min old"); C(s.ok && s.shown == 0 && hasText(s, "MenthorQ data 35 min old"), "stale: the header says why"); }
    // (review) no data: only the header's ground; dense rows: one tag, then text only on the key rows; an all-zero OI snapshot is no OI
    { const olp::Draw s2 = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "MenthorQ data 35 min old");
      int maxB = 0; for (const olp::Item& it : s2.items) if (it.k == 0) maxB = std::max(maxB, it.b); C(maxB == 22 + 36, "no data: the ground only under the header (" + std::to_string(maxB) + ")"); }
    { auto yd = [](double p) { return (int)std::lround(600 - (p - 3640) * 4); };   // 20 px between strikes: one tag
      const olp::Draw a2 = olp::layout(o, yd, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "");
      C((hasText(a2, "mV,OI") || (hasText(a2, "mV") && hasText(a2, "OI"))) && !hasText(a2, "V>OI") && !hasText(a2, "mOI") && !hasText(a2, "mG"), "20 px apart: one line a row, one mV and one OI");
      { olp::Out x = o; for (olp::Row& r : x.rows) if (r.k == 3660) r.mG = true; const olp::Draw a3 = olp::layout(x, yd, [](int, int, int, int) { return true; }, 1, 0, 700, 0, ""); bool two = false;
        for (const olp::Item& it : a3.items) if (it.k == 1 && it.s == "mG" && std::abs(it.t - yd(3660)) < 10) two = true;
        C(!two, "20 px apart: a second tag line is dropped"); }
      auto yz = [](double p) { return (int)std::lround(600 - (p - 3640) * 2); };      // 10 px apart: text only on the key rows
      const olp::Draw z2 = olp::layout(o, yz, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "");
      C(!hasText(z2, "3655") && hasText(z2, "3660") && z2.shown == 4, "10 px apart: no text on 3655, bars still drawn"); }
    // (1.1.0) the read under the title: status + 3 lines, rows start under it, nothing over the IRT title row; with MenthorQ stale the
    // read still shows under the "why" line
    { olp::HeadRead hr; hr.on = true; hr.dot = olp::C_PUT; hr.statusCol = olp::C_PUT; hr.status = "Ready \xB7 live 1s";
      hr.lines.push_back(std::make_pair(std::string("IV falling 26.9 > 26.2% ?"), olp::C_PUT));
      hr.lines.push_back(std::make_pair(std::string("Puts sold 3.0x \xB7 Building ?"), olp::C_PUT));
      hr.lines.push_back(std::make_pair(std::string("Calls bought 2.1x \xB7 Building ?"), olp::C_PUT));
      const olp::Draw r = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr);
      C(r.ok && hasText(r, "Ready \xB7 live 1s") && hasText(r, "IV falling 26.9 > 26.2% ?") && hasText(r, "Calls bought 2.1x \xB7 Building ?"), "read lines drawn");
      int yIV = -1, yPuts = -1, yCalls = -1, yStat = -1, firstRow = 10000; for (const olp::Item& it : r.items) if (it.k == 1) {
          if (it.s == "Ready \xB7 live 1s") yStat = it.t;
          if (it.s.compare(0, 2, "IV") == 0) yIV = it.t;
          if (it.s.compare(0, 4, "Puts") == 0) yPuts = it.t;
          if (it.s.compare(0, 5, "Calls") == 0) yCalls = it.t;
          if (it.s == "3670" || it.s == "3665" || it.s == "3660" || it.s == "3655") firstRow = std::min(firstRow, it.t); }
      C(yStat > 22 + 26 && yStat < yIV && yIV < yPuts && yPuts < yCalls, "order: since, status, IV, puts, calls");
      C(yCalls + 8 <= 22 + 44 + olp::readH(&hr) && r.shown <= 4, "the strike rows start under the read");
      const olp::Draw rs = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "MenthorQ data 35 min old", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr);
      int maxB = 0; for (const olp::Item& it : rs.items) if (it.k == 0) maxB = std::max(maxB, it.b);
      C(hasText(rs, "MenthorQ data 35 min old") && hasText(rs, "IV falling 26.9 > 26.2% ?") && rs.shown == 0 && maxB == 22 + 36 + olp::readH(&hr), "MenthorQ stale: the read still shows, ground to its end");
      olp::HeadRead st; st.on = true; st.dot = olp::C_AMBER; st.statusCol = olp::C_TXT; st.status = "Stream stopped - reopen the sheet";
      const olp::Draw rr = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &st);
      C(hasText(rr, "Stream stopped - reopen the sheet") && olp::readH(&st) == 18 + 8, "a fix-it line alone");
      const olp::Draw tbl = olp::layout(o, yOf, [](int, int t, int, int) { return t > 200; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr);
      C(!hasText(tbl, "IV falling 26.9 > 26.2% ?") && !hasText(tbl, "Options"), "the table over the header: no header, no read");
      C(olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 120, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr).why == "pane too short", "a short pane: nothing");
      // (1.2.0, the review) the lines in regular weight with a width limit for the host's trim, the status bold within the column
      bool linesOk = true, statOk = false; for (const olp::Item& it : r.items) if (it.k == 1) {
          if (it.s == "Ready \xB7 live 1s") statOk = it.bold && it.maxW == olp::COL_W - 8 && it.l == 1 + 6;   // (1.3.0) the status text starts at the left (the dot moved to the title)
          if (it.s.compare(0, 2, "IV") == 0 || it.s.compare(0, 4, "Puts") == 0 || it.s.compare(0, 5, "Calls") == 0) linesOk = linesOk && !it.bold && it.maxW == olp::COL_W - 8 && it.l + it.maxW <= 1 + olp::COL_W; }
      C(statOk && linesOk, "status bold, lines regular, both limited to the column");
      // (1.3.0, Rassul 11:31 "remove the first line and move the rest up and put the ready dot next to the header") ready: no status line,
      // the lines move up one, the dot left of the title; not ready: the fix-it line stays
      { olp::HeadRead h2 = hr; h2.showStatus = false; const olp::Draw r2 = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &h2);
        int yIv = -1, yIv0 = -1, dotT = -1; for (const olp::Item& it : r2.items) { if (it.k == 1 && it.s.compare(0, 2, "IV") == 0) yIv = it.t; if (it.k == 1 && it.s.compare(0, 5, "Ready") == 0) yIv = -999;
            if (it.k == 0 && it.fill == hr.dot && it.r - it.l == 8 && it.b - it.t == 8) dotT = it.t; }
        for (const olp::Item& it : r.items) if (it.k == 1 && it.s.compare(0, 2, "IV") == 0) yIv0 = it.t;
        C(yIv == yIv0 - olp::READ_LH && olp::readH(&h2) == olp::readH(&hr) - olp::READ_LH, "ready: no status line, the lines one row up");
        C(dotT == 22 + 5, "the dot beside the title (same row)"); }
      // (1.3.0, Rassul 11:56 "move PS writing likely under PS Reinforced and put a slight gray seperator below between it and IV line")
      { olp::HeadRead h3; h3.on = true; h3.showStatus = false; h3.dot = olp::C_PUT;
        for (const char* t : { "PS Reinforced 3/3 ?", "PS writing likely \xB7 vol 1.6x OI ?", "IV 29.0>28.1 \xB7 skew 1.7>1.5 ?", "Puts sold 240 \xB7 Heavy 3.4x ?" }) h3.lines.push_back(std::make_pair(std::string(t), olp::C_PUT));
        h3.sepAfter = 1;
        const olp::Draw r3 = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &h3);
        int yW = -1, yIv = -1, ySep = -1; for (const olp::Item& it : r3.items) { if (it.k == 1 && it.s.compare(0, 10, "PS writing") == 0) yW = it.t;
            if (it.k == 1 && it.s.compare(0, 2, "IV") == 0) yIv = it.t;
            if (it.k == 2 && it.col == olp::C_SEP && it.l == 1 + 6) ySep = it.t; }
        C(yW > 0 && ySep > yW && yIv > ySep && yIv - yW == olp::READ_LH + olp::SEP_H && olp::readH(&h3) == 4 * olp::READ_LH + 8 + olp::SEP_H, "the writing line under the verdict, the grey rule, then IV"); }
      // the writing text: put volume over open interest at PS and the puts line green = writing likely
      { olp::Out w = o; const int ki = w.ps; if (ki >= 0) {
          w.rows[(size_t)ki].putOI = 100; w.rows[(size_t)ki].putVol = 160;
          C(olp::writingText(w, 1).first == "PS writing likely \xB7 vol 1.6x OI ?" && olp::writingText(w, 1).second == 1, "vol 1.6x OI and puts sold: writing likely, green");
          C(olp::writingText(w, 0).first == "PS vol 1.6x OI \xB7 not sold ?" && olp::writingText(w, 0).second == 0, "vol over OI but the puts line grey: not sold, grey");
          w.rows[(size_t)ki].putVol = 11; w.rows[(size_t)ki].putOI = 136;
          C(olp::writingText(w, 1).first == "PS vol 0.1x OI \xB7 no writing ?" && olp::writingText(w, 1).second == 0, "gold 12-21 3655: 11 v 136 open: no writing");
          w.rows[(size_t)ki].putOI = 0; w.rows[(size_t)ki].putVol = 25;
          C(olp::writingText(w, 1).first == "PS writing likely \xB7 vol new ?", "no open interest before today: all new"); } }
      // (1.2.0, the review) the Event Calendar's box at the top-left: the column (header, read, rows) starts under it
      const olp::Draw ec = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr, 90);
      int yOpt = -1, yRead = -1, topBg = 10000; for (const olp::Item& it : ec.items) { if (it.k == 1 && it.s == "Options") yOpt = it.t; if (it.k == 1 && it.s == "Ready \xB7 live 1s") yRead = it.t; if (it.k == 0) topBg = std::min(topBg, it.t); }
      C(yOpt == 90 + 9 && yRead > 90 + 36 && topBg >= 90, "under the calendar box (bottom 90): Options at 99, nothing above 90");
      const olp::Draw ec0 = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr, 5);
      int yOpt0 = -1; for (const olp::Item& it : ec0.items) if (it.k == 1 && it.s == "Options") yOpt0 = it.t;
      C(yOpt0 == 22 + 9, "a calendar bottom above the title row changes nothing"); }
    { olp::Snap Z = N; for (double& x : Z.putOI) x = 0; for (double& x : Z.callOI) x = 0; const olp::Out q = olp::build(H, Z, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6); C(q.ok && !q.oiOk, "all-zero OI = no OI"); }
    { const std::vector<double> sl = { 3670, 3665, 3662.3, 3663, 3659.9 }; C(olp::zoneEnd(sl, 0, o) == -1, "(1.5.2) the running candle alone does not end it"); }
    // the HOD / LOD table keep-out: the column's ground is cut around it (the host's rectParts)
    { auto parts = [](int l, int t, int r, int b) { std::vector<std::vector<int> > v; v.push_back(std::vector<int>{ l, t, r, 400 }); if (b > 500) v.push_back(std::vector<int>{ l, 500, r, b }); return v; };
      const olp::Draw k2 = olp::layout(o, yOf, [](int, int t, int, int b) { return b < 400 || t > 500; }, 1, 0, 700, 0, "", 10, parts);
      bool onTable = false; for (const olp::Item& it : k2.items) if ((it.k == 0 || it.k == 2) && it.t < 500 && it.b > 400 && it.t >= 22) onTable = true;
      C(!onTable, "nothing of the column between y 400 and 500 (the table)"); }
    C(olp::statusText(o, 1).find("PS 3660 (interest 885, 1.6x), CR 3665 (interest 319, 1.1x), counter move 38.2% 3665.17, 38.2% 3663.81, mOI 3660, mV 3660, mG 3670, zone 3660.0 - 3661.9") != std::string::npos, "status: " + olp::statusText(o, 1));
    // (1.4.0, Rassul 2026-12-22 09:52 "how can this be PS .. look at the bar", 09:55 "it should be looking for the most put interest int he retracement")
    // the real ES grid of 9:43 AM: the drop 7389.50 -> 7357 at 9:09, the bounce to 7386.75, price 7375.75
    {   ovl::Hist E; olp::Snap NE; std::ifstream f("fx/opl_es_1222.csv"); std::string l; while (std::getline(f, l)) { ovl::parseLine(E, l); olp::parseSnapLine(NE, E, l); }
        C(E.ok() && NE.ok, "the ES 9:43 grid");
        const long long tL = ovl::ctKey(2026, 12, 22, 9 * 3600 + 9 * 60);
        auto at = [&](double px, double cx, const std::vector<olp::Move>& M = {}) { return olp::build(E, NE, tL, 0.0, -1, 7389.5, 7357.0, 6.76, px, 7384.0, cx, 0, M); };   // (1.6.0) candles closed up to 7384 on the bounce
        auto k = [](const olp::Out& q, int i) { return i >= 0 ? q.rows[(size_t)i].k : -1.0; };
        const olp::Out q = at(7375.75, 7386.75);
        C(k(q, q.ps) == 7375 && olp::putInt(q.rows[(size_t)q.ps]) == 6353, "PS 7375 (6,353 puts), not 7355 (3,064, under the low)");
        C(q.cr < 0 && std::fabs(q.fibC - (7386.75 - 0.382 * 29.75)) < 1e-9, "(1.6.0) no CR: 7380 has 0.7x; the bounce's 38.2% 7375.4");
        const olp::Out q2 = at(7375.75, 7386.75, { { 7412.0, 7357.0, 7386.75 } }); C(k(q2, q2.cr) == 7400 && q2.crMv == 1 && k(q2, q2.ps) == 7375 && q2.psMv == 0, "the bigger drop from 7412: CR 7400 (5.0x), the PS stays 7375 of this move");
        { const olp::Out z = olp::build(E, NE, tL, 0.0, -1, 7389.5, 7357.0, 6.76, 7375.75, NAN, 7386.75); C(z.cr >= 0 && z.kept && z.ps != z.cr, "no closed candle yet: the CR 7375 is kept, the same strike is never the PS too"); }
        C(at(7373.75, 7386.75).ps < 0, "(1.6.0) price under 7375: 7370 has 0.7x, no PS");
        C(at(7364.0, 7386.75).ps < 0, "(1.6.0) price 7364: 7360 has 0.6x, no PS");
        C(at(7358.0, 7386.75).ps < 0, "price 7358: no strike between it and the low: no PS (7355 and the 7350 wall are under the low)");
        C(at(7358.5, 7359.0).ps < 0 && at(7358.5, NAN).ps < 0, "no bounce yet: no PS");
        C(k(at(7375.0, 7386.75), at(7375.0, 7386.75).ps) != k(at(7375.0, 7386.75), at(7375.0, 7386.75).cr), "price on a strike: never both badges on it");
        auto yE = [](double p) { return (int)std::lround(150 + (7405 - p) * 13); };
        const olp::Draw d = olp::layout(q2, yE, [](int, int, int, int) { return true; }, 1, 0, 760, 0, "", 10);
        bool num = false; for (const olp::Item& it : d.items) if (it.k == 1) { bool n = !it.s.empty(), k = false; for (char c : it.s) if (!std::isdigit((unsigned char)c) && c != ',' && c != '.' && c != 'k' && c != 'M') n = false; for (const olp::Row& r : q2.rows) if (olp::strikeText(r.k) == it.s) k = true; if (n && !k) num = true; }
        C(!num && hasText(d, "PS") && hasText(d, "CR") && hasText(d, "5.0x"), "(1.7.0) no amount beside the bars: the badges, their ratios, the strikes");

        // the up wave after it (when Price Wave labels it): the same PS
        const olp::Out u = olp::build(E, NE, ovl::ctKey(2026, 12, 22, 9 * 3600 + 24 * 60), 0.0, +1, 7357.0, 7386.75, 6.76, 7375.75, NAN, 7371.0);
        C(k(u, u.ps) == 7375 && u.cr < 0, "the up wave 7357 -> 7386.75: PS 7375 too, no CR (7380 has 0.7x)"); }
    {   // (1.6.0, review) kept needs the newest move to have been beyond that strike: the bigger move 7300 -> 7400, a drop to 7330, a small BO to 7342, price 7341: 7350 (15x) was never reached by it
        ovl::Hist Z; ovl::parseLine(Z, "OVK|7300.00,7310.00,7320.00,7330.00,7340.00,7350.00,7360.00,7370.00,7380.00,7390.00,7400.00"); ovl::parseLine(Z, "OVH|50000|2026-12-23|200,200,200,200,200,6200,200,200,200,200,200"); ovl::parseLine(Z, "OVP|50000|2026-12-23|100,100,100,100,100,3100,100,100,100,100,100");
        const long long t = ovl::ctKey(2026, 12, 23, 50000); const std::vector<olp::Move> up = { { 7300, 7400, 7330 } }, dn = { { 7400, 7300, 7365 } };
        const olp::Out a = olp::build(Z, olp::Snap(), t, 0.0, +1, 7330, 7342, 4.0, 7341, NAN, 7340.5, 60, up), b = olp::build(Z, olp::Snap(), t, 0.0, -1, 7365, 7355, 4.0, 7356, NAN, 7356.5, 60, dn);
        C(a.ok && a.ps < 0 && !a.kept && b.ok && b.cr < 0 && !b.kept, "no PS over price / CR under price from a bigger move");
        ovl::Hist Y; ovl::parseLine(Y, "OVK|7300.00,7310.00,7320.00,7330.00,7340.00,7350.00,7360.00,7370.00,7380.00,7390.00,7400.00"); ovl::parseLine(Y, "OVH|50000|2026-12-23|200,200,200,200,200,3110,200,200,200,200,200"); ovl::parseLine(Y, "OVP|50000|2026-12-23|100,100,100,100,100,3100,100,100,100,100,100");
        const olp::Out c = olp::build(Y, olp::Snap(), t, 0.0, +1, 7330, 7352, 4.0, 7349, NAN, 7348.5, 60, up); C(c.ps >= 0 && c.rows[(size_t)c.ps].k == 7350 && c.kept, "the newest move was over 7350: price 1 under it, no close there yet: kept"); }
    {   ovl::Hist Z; ovl::parseLine(Z, "OVK|100.00,101.00,102.00,103.00"); ovl::parseLine(Z, "OVH|50000|2026-12-23|190,101,102,107"); ovl::parseLine(Z, "OVP|50000|2026-12-23|95,101,102,102");
        const olp::Out a = olp::build(Z, olp::Snap(), ovl::ctKey(2026, 12, 23, 50000), 0.0, +1, 99.5, 102.5, 0.5, 100.4, NAN, 100.2, 5); C(a.ps >= 0 && std::fabs(a.typP - 100) < 1e-9 && a.rows[(size_t)a.ps].k == 100 && olp::keyRatioText(a, a.ps) == "1.0x", "95 of an average 100 passes and prints 1.0x: " + olp::keyRatioText(a, a.ps)); }
    {   // (1.6.0) the real crude of 2026-12-23, 2:24 PM, price 81.52: the small BO 81.24 -> 81.52 holds only 81.25 (0.2x) in its retracement; the move before it, 80.72 -> 81.52, holds 81
        ovl::Hist Z; olp::Snap ZN; std::ifstream f("fx/opl_cl_1223.csv"); std::string l; std::vector<std::string> sn; while (std::getline(f, l)) { ovl::parseLine(Z, l); if (l.compare(0, 3, "OVO") == 0 || l.compare(0, 4, "OVG|") == 0) sn.push_back(l); } for (const auto& x : sn) olp::parseSnapLine(ZN, Z, x);
        const long long t = ovl::ctKey(2026, 12, 23, 14 * 3600 + 24 * 60); auto k = [](const olp::Out& q, int i) { return i >= 0 ? q.rows[(size_t)i].k : -1.0; };
        const olp::Out a = olp::build(Z, ZN, t, 0.0, +1, 81.24, 81.52, 0.09, 81.49, NAN, 81.46, 1.9), b = olp::build(Z, ZN, t, 0.0, +1, 81.24, 81.52, 0.09, 81.49, NAN, 81.46, 1.9, { { 80.72, 81.52, 81.46 }, { 80.63, 81.52, 81.46 } });
        C(Z.ok() && a.ok && a.ps < 0 && k(b, b.ps) == 81 && b.psMv == 1, "crude 2:24 PM: no PS in the small move, PS " + std::to_string(k(b, b.ps)) + " " + olp::keyRatioText(b, b.ps) + " from the bigger one"); std::printf("  crude: %s\n", olp::statusText(b, 2).c_str()); }
    {   // (2026-12-22, Rassul 14:43 "we will use spx conversion") the real ES file with the SPX chain at ES prices, 2:52 PM: PS 7368 = SPX 7300 (his ES low 7368.00),
        // the ratio the Levels Profile shows for it (t_kol: 3.5x)
        std::ifstream f("fx/spx_es_1222.csv"); std::string ln; ovl::Hist S; olp::Snap SN; std::string src; bool ok = true; std::vector<std::string> sn;
        while (std::getline(f, ln)) { if (ln.compare(0, 6, "OVSRC|") == 0) src = olp::sourceName(ln); if (!ovl::parseLine(S, ln)) ok = false; if (ln.compare(0, 3, "OVO") == 0 || ln.compare(0, 4, "OVG|") == 0) sn.push_back(ln); }
        for (const std::string& l : sn) if (!olp::parseSnapLine(SN, S, l)) ok = false;
        const olp::Out q = olp::build(S, SN, ovl::ctKey(2026, 12, 22, 12 * 3600 + 48 * 60), 0.0, +1, 7356.25, 7386.75, 3.03, 7377.75, NAN, 7367.5);
        {   // (2026-12-22, Rassul 15:48 "dont forget to update the reads at the top also") the read from the same rows
            const olp::TopRead t = olp::topRead(q, true, 7377.75, 2); C(t.verdict == "PS Reinforced ?" && t.tone == 1 && t.ps == "PS 7368 3.9x \xB7 9.75 pts" && t.cr == "CR 7378 2.0x \xB7 0.25 pts" && t.grow == "Puts at PS +51% \xB7 1.8x OI", "read: [" + t.verdict + "] [" + t.ps + "] [" + t.cr + "] [" + t.grow + "]");
            C(olp::topRead(q, false, 7377.75, 2).verdict.empty() && !olp::topRead(q, false, 7377.75, 2).ps.empty(), "gold, crude ...: no verdict (not measured there)");
            olp::Out e = q; e.rows[(size_t)e.ps].putAdd = 1000; C(olp::topRead(e, true, 7377.75, 2).verdict == "PS Not Reinforced ?" && olp::topRead(e, true, 7377.75, 2).tone == 0, "+0.4%: not reinforced");
            e = q; e.rows[(size_t)e.ps].putOI = 400000; C(olp::topRead(e, true, 7377.75, 2).verdict == "PS Not Reinforced ?", "today's puts under the open interest: not reinforced");
            e = q; e.baseOk = false; C(olp::topRead(e, true, 7377.75, 2).verdict.empty() && olp::topRead(e, true, 7377.75, 2).grow.empty(), "no grid before the high: no claim");
            e = q; e.ps = -1; C(olp::topRead(e, true, 7377.75, 2).ps == "PS none in this move" && olp::topRead(olp::Out(), true, 1, 2).ps.empty(), "no PS / not built");
            const olp::Out dn = olp::build(S, SN, ovl::ctKey(2026, 12, 22, 12 * 3600 + 48 * 60), 0.0, -1, 7386.75, 7356.25, 3.03, 7362.0, NAN, 7370.0); const olp::TopRead td = olp::topRead(dn, true, 7362.0, 2);
            C(dn.cr >= 0 && td.grow.compare(0, 11, "Calls at CR") == 0 && td.verdict.compare(0, 3, "CR ") == 0, "down wave: the CR's calls [" + td.verdict + "] [" + td.grow + "]"); }
        C(ok && src == "SPX" && q.ok && q.oiOk && q.rows[(size_t)q.ps].k == 7368 && olp::keyRatioText(q, q.ps) == "3.9x" && q.rows[(size_t)q.cr].k == 7378 && olp::keyRatioText(q, q.cr) == "2.0x", "SPX: " + olp::statusText(q, 1)); }
    std::printf("t_olp: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
