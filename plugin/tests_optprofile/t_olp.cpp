// t_olp.cpp -- OptLeftLogic 1.0.0 (lsOptionsProfile 2.0.0): the left Options profile on the GC 12/18 10:46 AM example
// (mockup put-support-options.html View 1), a down wave, the snapshot parse, the zone end and the layout.
// Build: g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. t_olp.cpp -o t && ./t
#include "../OptLeftLogic.h"
#include <functional>
#include <cstdio>
static int np = 0, nf = 0;
static void C(bool ok, const std::string& m) { if (ok) np++; else { nf++; std::printf("FAIL %s\n", m.c_str()); } }
static bool hasText(const olp::Draw& d, const std::string& s) { for (const olp::Item& it : d.items) if (it.k == 1 && it.s == s) return true; return false; }
int main() {
    C(std::string(olp::VERSION) == "1.2.0", "OptLeftLogic 1.2.0");
    C(olp::C_ZONE_PUT != olp::C_PUT && olp::C_ZONE_CALL != olp::C_CALL, "zone fill fainter than the badge colours");
    // the dealer file: 3650 .. 3675; the grid at 10:27 (the Rly top) and 10:46
    ovl::Hist H; const char* L[] = {
        "OVK|3650.00,3655.00,3660.00,3665.00,3670.00,3675.00",
        "OVH|37620|2026-12-18|700,456,634,129,310,600",      // 10:27: total = puts + calls
        "OVP|37620|2026-12-18|500,305,439,65,178,90",
        "OVH|38760|2026-12-18|756,459,646,160,343,689",      // 10:46
        "OVP|38760|2026-12-18|530,307,450,87,183,89" };
    for (const char* l : L) C(ovl::parseLine(H, l), std::string("parse ") + l);
    olp::Snap N;
    C(olp::parseSnapLine(N, H, "OVOP|38760|2026-12-18|2164,174,435,232,356,1811") && olp::parseSnapLine(N, H, "OVOC|38760|2026-12-18|865,62,204,246,119,713")
      && olp::parseSnapLine(N, H, "OVG|38760|2026-12-18|-3318888,-318545,-666574,-145772,-1027483,-2684129") && N.ok, "snapshot rows");
    { olp::Snap X = N; C(!olp::parseSnapLine(X, H, "OVOP|38760|2026-12-18|1,2,3") && X.ok, "wrong length refused, the snapshot kept");
      C(!olp::parseSnapLine(X, H, "OVOC|38760|2026-12-18|1,2,-3,4,5,6") && X.ok, "negative OI refused");
      C(olp::parseSnapLine(X, H, "NODE|1|2") && X.ok, "other rows ignored"); }
    const long long tExt = ovl::ctKey(2026, 12, 18, 10 * 3600 + 27 * 60);
    const olp::Out o = olp::build(H, N, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6);
    C(o.ok && o.oiOk && o.rows.size() == 4 && o.rows.front().k == 3655 && o.rows.back().k == 3670, "rows 3655 .. 3670 (3650 / 3675 outside the wave + 0.25 ATR): " + o.why);
    auto R = [&](double k) -> const olp::Row& { for (const olp::Row& r : o.rows) if (r.k == k) return r; return o.rows.front(); };
    C(R(3660).putOI == 435 && R(3660).putVol == 450 && R(3660).callOI == 204 && R(3660).callVol == 196 && olp::putInt(R(3660)) == 885, "3660: 435 + 450 = 885 puts, 204 + 196 calls");
    C(R(3670).callAdd == 28 && R(3665).callAdd == 9 && R(3665).putAdd == 22 && R(3660).putAdd == 11, "added since the top: 3670 +28 calls, 3665 +22 puts / +9 calls, 3660 +11 puts");
    C(o.ps >= 0 && o.rows[(size_t)o.ps].k == 3660 && o.cr >= 0 && o.rows[(size_t)o.cr].k == 3670, "PS 3660 (strongest put interest at / below 3663.6), CR 3670 (most calls added above)");
    C(R(3660).mOI && !R(3670).mOI && R(3660).vOI && R(3655).vOI && !R(3665).vOI && !R(3670).vOI && R(3670).mG && !R(3660).mG, "mOI 3660, V>OI 3660 / 3655, mG 3670");
    C(olp::tags(R(3660)) == "mOI\nV>OI" && olp::tags(R(3670)) == "mG" && olp::tags(R(3665)).empty(), "tags, two at most");
    C(o.zone && std::fabs(o.zLo - 3660) < 1e-9 && std::fabs(o.zHi - 3661.865) < 1e-6, "zone 3660.0 - 3661.9 (PS + 0.5 ATR)");
    // the zone end: the first close under 3660 after the extreme
    { const std::vector<double> cl = { 3660, 3670, 3665, 3662.3, 3663, 3659.9, 3664 };
      C(olp::zoneEnd(cl, 1, o) == 5 && olp::zoneEnd({ 3660, 3670, 3662, 3661 }, 1, o) == -1, "zone ends at the first close under it, else runs on"); }
    // no snapshot: bars from volume only, no tags
    { const olp::Out q = olp::build(H, olp::Snap(), tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6);
      C(q.ok && !q.oiOk && q.ps >= 0 && q.rows[(size_t)q.ps].k == 3660 && olp::tags(q.rows[1]).empty(), "no OI snapshot: PS from today's puts, no tags"); }
    // a stale snapshot (an hour older than the newest volume row) is not used
    { olp::Snap S2 = N; S2.t -= 3600; const olp::Out q = olp::build(H, S2, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6); C(q.ok && !q.oiOk, "an hour-old snapshot is not used"); }
    // the contract offset moves the prices, not the strikes
    { const olp::Out q = olp::build(H, N, tExt, 1.4, +1, 3654.7, 3671.7, 3.73, 3665.0); C(q.ok && q.rows[(size_t)q.ps].k == 3660 && std::fabs(q.rows[(size_t)q.ps].px - 3661.4) < 1e-9, "offset: strike 3660 at 3661.4"); }
    // a down wave: CR = the strongest call interest at / above price, PS = the most puts added below; mOI on calls; zone under CR
    { const olp::Out q = olp::build(H, N, tExt, 0.0, -1, 3672.0, 3654.0, 4.0, 3662.0);
      C(q.ok && q.cr >= 0 && q.rows[(size_t)q.cr].k == 3665, "down wave CR 3665 (call interest 319 at / above 3662)");
      C(q.oiMax >= 0 && q.rows[(size_t)q.oiMax].k == 3665 && q.zone && std::fabs(q.zHi - 3665) < 1e-9 && std::fabs(q.zLo - 3663) < 1e-9, "down wave: mOI on calls (3665: 246), zone 3663 - 3665"); }
    // bad input
    C(!olp::build(ovl::Hist(), N, tExt, 0, 1, 1, 2, 1, 1).ok && !olp::build(H, N, 0, 0, 1, 3653.3, 3670.3, 3.73, 3663.6).ok && !olp::build(H, N, tExt, 0, 1, 3653.3, 3670.3, 0, 3663.6).ok, "no data / no wave / no ATR: nothing");
    // the layout
    auto yOf = [](double p) { return (int)std::lround(600 - (p - 3640) * 12); };   // 12 px a point
    const olp::Draw d = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0x00000000, "");
    C(d.ok && d.shown == 4 && d.l == 1 && d.r == 191, "4 rows shown in a 190 px column");
    C(hasText(d, "Options") && hasText(d, "since 10:27 AM") && hasText(d, "885") && hasText(d, "PS") && hasText(d, "CR") && hasText(d, "mOI") && hasText(d, "V>OI") && hasText(d, "mG") && hasText(d, "3660"), "header, number, badges, tags, strike");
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
      C(hasText(a2, "mOI") && !hasText(a2, "V>OI") == false, "20 px apart: one tag on 3660 (mOI), V>OI still on 3655");
      bool two = false; for (const olp::Item& it : a2.items) if (it.k == 1 && it.s == "V>OI" && std::abs(it.t - yd(3660)) < 10) two = true; C(!two, "20 px apart: 3660 keeps mOI only");
      auto yz = [](double p) { return (int)std::lround(600 - (p - 3640) * 2); };      // 10 px apart: text only on the key rows
      const olp::Draw z2 = olp::layout(o, yz, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "");
      C(!hasText(z2, "3665") && hasText(z2, "3660") && hasText(z2, "3670") && z2.shown == 4, "10 px apart: no text on 3665 / 3655, bars still drawn"); }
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
          if (it.s == "Ready \xB7 live 1s") statOk = it.bold && it.maxW == olp::COL_W - 23 && it.l == 1 + 21;
          if (it.s.compare(0, 2, "IV") == 0 || it.s.compare(0, 4, "Puts") == 0 || it.s.compare(0, 5, "Calls") == 0) linesOk = linesOk && !it.bold && it.maxW == olp::COL_W - 8 && it.l + it.maxW <= 1 + olp::COL_W; }
      C(statOk && linesOk, "status bold, lines regular, both limited to the column");
      // (1.2.0, the review) the Event Calendar's box at the top-left: the column (header, read, rows) starts under it
      const olp::Draw ec = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr, 90);
      int yOpt = -1, yRead = -1, topBg = 10000; for (const olp::Item& it : ec.items) { if (it.k == 1 && it.s == "Options") yOpt = it.t; if (it.k == 1 && it.s == "Ready \xB7 live 1s") yRead = it.t; if (it.k == 0) topBg = std::min(topBg, it.t); }
      C(yOpt == 90 + 9 && yRead > 90 + 36 && topBg >= 90, "under the calendar box (bottom 90): Options at 99, nothing above 90");
      const olp::Draw ec0 = olp::layout(o, yOf, [](int, int, int, int) { return true; }, 1, 0, 700, 0, "", 10, std::function<std::vector<std::vector<int> >(int, int, int, int)>(), &hr, 5);
      int yOpt0 = -1; for (const olp::Item& it : ec0.items) if (it.k == 1 && it.s == "Options") yOpt0 = it.t;
      C(yOpt0 == 22 + 9, "a calendar bottom above the title row changes nothing"); }
    { olp::Snap Z = N; for (double& x : Z.putOI) x = 0; for (double& x : Z.callOI) x = 0; const olp::Out q = olp::build(H, Z, tExt, 0.0, +1, 3653.3, 3670.3, 3.73, 3663.6); C(q.ok && !q.oiOk, "all-zero OI = no OI"); }
    { const std::vector<double> sl = { 3670, 3665, 3662.3, 3663, 3659.9 }; C(olp::zoneEnd(sl, 0, o) == 4, "zone end on a slice from the extreme"); }
    // the HOD / LOD table keep-out: the column's ground is cut around it (the host's rectParts)
    { auto parts = [](int l, int t, int r, int b) { std::vector<std::vector<int> > v; v.push_back(std::vector<int>{ l, t, r, 400 }); if (b > 500) v.push_back(std::vector<int>{ l, 500, r, b }); return v; };
      const olp::Draw k2 = olp::layout(o, yOf, [](int, int t, int, int b) { return b < 400 || t > 500; }, 1, 0, 700, 0, "", 10, parts);
      bool onTable = false; for (const olp::Item& it : k2.items) if ((it.k == 0 || it.k == 2) && it.t < 500 && it.b > 400 && it.t >= 22) onTable = true;
      C(!onTable, "nothing of the column between y 400 and 500 (the table)"); }
    C(olp::statusText(o, 1).find("PS 3660 (interest 885), CR 3670 (added 28), mOI 3660, mG 3670, zone 3660.0 - 3661.9") != std::string::npos, "status: " + olp::statusText(o, 1));
    std::printf("t_olp: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
