// HodLodLast5.h 1.1.0 (2026-12-01): LOD and HOD in columns, one row per day (see VERSION).
// HodLodLast5.h 1.0.0 (2026-11-26 15:16 CT, Rassul "build") - the SDK-free LAST 5 DAYS panel of lsHodLod 2.54.0 (Linux-tested).
// Requests (CT, 2026-11-26): 14:59 "a side panel that shows the last 5 days and the hod and lod levels that were swept"; 15:01 "it should be
// vertical and left justified, no black space between the left side and it"; 15:02 "if there are multiple levels that were swept, show at most
// two"; 15:06 "put the date below and the day above it"; 15:07 "vertically center it"; 15:08 "some space above and below the separator ..
// add a little more"; 15:12 "i just want to see it for the last 5 days swept box"; 15:18 order: session, daily, volume, weekly, gamma.
// Mockup: LastFive-Vertical-mockup.html. Data: the nightly's L5 rows in LRA-HodLodSweeps-<MKT>.csv (hodlod_levels 1.15.0):
//   L5,<session YYYY-MM-DD>,<HOD|LOD = the 1st extreme>,<HOD CT min>,<levels or ->,<LOD CT min>,<levels or ->   (newest first, <= 2 names)
#pragma once
#include <string>
#include <vector>
#include <functional>
#include <cstdlib>
#include <cstdio>
#include <algorithm>

namespace l5 {
static const char* const VERSION = "1.6.0";   // (1.6.0 = lsHodLod 2.69.0) Rassul 2026-12-19 17:05 CT "i want the last 7 days to be in the same lod hod box but only the last 5 so it doesn't increase the height of the box": layoutBox() = the last 5 days as a column at the RIGHT of the HOD / LOD box, the box's own height (Day / LOD / HOD, Favorite, 5 days; no Today row - the box's Act. cells are today)
// was static const char* const VERSION = "1.5.0";   // (1.5.0 = lsHodLod 2.67.0) Rassul 2026-12-16 16:26 CT "under favorite add a line for today , which will indicate the lod and hod swepp till now , which is subject to change", hodlod-today-row-mockup.html, 16:4x "Go": a Today row under Favorite - today's LOD / HOD so far (time, the level swept), the 1st extreme boxed; gone once the nightly's row for today arrives
// was static const char* const VERSION = "1.4.1";   // (1.4.1) Rassul 2026-12-13 16:22 CT "you may need to abreviate to LHI and AHI etc.", 16:23 "make the font slightly smaller in the stops run box": a cell / the Favorite shows LHI / LLO / AHI / ALO
// was static const char* const VERSION = "1.4.0";   // (1.4.0 = lsHodLod 2.64.0, Rassul 2026-12-13 13:13 CT "the 7 day will only mention 1 level using our levels approach of showing Session levels first", 13:49 "the panel should be using the same as the stats", 14:06 "update and build"): each cell shows ONE level - the first of the row's names that the HOD / LOD stats track (overnight / London / Asia, prior hour, prior day, prior full session, DPoc, VAH / VAL; the nightly lists them in that order); none = "-"; Favorite counts those
// was static const char* const VERSION = "1.3.0";   // (1.3.0, Rassul 2026-12-01 09:26 CT "lets make it last 7 and slightly move the box higher so it doesnt take up any more space below"): up to 7 days; the panel keeps the bottom edge the 5-day panel had and grows UP (never lower)
// was "1.2.0";   // (1.2.0, Rassul 2026-12-01 08:27-08:28 CT "remove last 5 days swept with favorite and add the most frequent level swept for lod and hod", "bui"): no title; a Favorite row under the headers = the level swept most often in each column over the days shown ("PhrL 3 of 5", a tie "PhrH / ONH 2 of 5")
// was "1.1.0";   // (1.1.0, Rassul 2026-12-01 08:21-08:24 CT "i want another format where i can see the lod in a column and hod in a column", "make it less wide", "ceenter lod and hod on its column", "build"; Swept-Box-Columns.html): one row per day - Day | LOD | HOD, the 1st extreme's time boxed in amber
// was "1.0.1";   // (1.0.1) the calendar height read from "PLACE,top left" or "PLACE,top centre"
static const int MAX_DAYS = 7, BASE_DAYS = 5, MAX_NAMES = 2, ROW = 17, PX = 5, GAP = 6, SEP = 8, SEP2 = 2, BOXPAD = 3;   // SEP2 = the space around a day line (1.1.0)   // SEP = the space above and below a day separator
static const unsigned C_BG = 0x000B0F14, C_EDGE = 0x00444444, C_SEPV = 0x002A2F36, C_HEAD = 0x009A9A9A, C_TXT = 0x00E5E7EB,
                      C_RED = 0x00EF4444, C_GREEN = 0x0022C55E, C_AMBER = 0x00F59E0B, C_TAG = 0x006B5212, C_ROWSEP = 0x001E2228;

struct Day { std::string date, first, hodLv, lodLv; int hodT = -1, lodT = -1; };

inline bool num(const std::string& s, long lo, long hi, int& out) {
    if (s.empty()) return false;
    char* e = nullptr; const long v = std::strtol(s.c_str(), &e, 10);
    if (!e || *e || v < lo || v > hi) return false;
    out = (int)v; return true;
}
inline bool isDate(const std::string& d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
    for (size_t i = 0; i < 10; i++) if (i != 4 && i != 7 && (d[i] < '0' || d[i] > '9')) return false;
    const int mo = std::atoi(d.substr(5, 2).c_str()), dy = std::atoi(d.substr(8, 2).c_str());
    return mo >= 1 && mo <= 12 && dy >= 1 && dy <= 31;
}
// (1.4.0) the levels the HOD / LOD stats track (HodLodLogic's swept table); a cell shows the first of these in its names
inline bool statsLevel(const std::string& n) {
    static const char* const S[15] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "PhrH", "PhrL", "PDH", "PDL", "PFH", "PFL", "DPoc", "VAH", "VAL" };
    for (const char* x : S) { if (n == x) return true; }
    return false; }
inline std::string shortLv(const std::string& n) { return n == "LonHI" ? "LHI" : n == "LonLO" ? "LLO" : n == "AsiaHI" ? "AHI" : n == "AsiaLO" ? "ALO" : n; }   // (1.4.1)
inline std::string oneLevel(const std::string& lv) {
    size_t p = 0; while (p < lv.size()) { size_t q = lv.find(' ', p); if (q == std::string::npos) q = lv.size(); const std::string nm = lv.substr(p, q - p); if (statsLevel(nm)) return shortLv(nm); p = q + 1; }   // (1.4.1) the short name
    return std::string(); }
// "-" = none; else 1-2 names of letters / digits, one space between, each <= 12 chars
inline bool levels(const std::string& s, std::string& out) {
    if (s == "-") { out.clear(); return true; }
    if (s.empty() || s.size() > 26) return false;
    int names = 0; size_t i = 0;
    while (i < s.size()) {
        size_t j = i; while (j < s.size() && s[j] != ' ') { const char c = s[j]; if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) return false; j++; }
        if (j == i || j - i > 12) return false;
        if (++names > MAX_NAMES) return false;
        i = j; if (i < s.size()) { i++; if (i >= s.size()) return false; }
    }
    out = s; return true;
}
// one L5 row (already split on ','): true = good
inline bool parseRow(const std::vector<std::string>& f, Day& d) {
    if (f.size() < 7 || f[0] != "L5" || !isDate(f[1]) || (f[2] != "HOD" && f[2] != "LOD")) return false;
    Day x; x.date = f[1]; x.first = f[2];
    if (!num(f[3], 0, 1439, x.hodT) || !num(f[5], 0, 1439, x.lodT)) return false;
    if (!levels(f[4], x.hodLv) || !levels(f[6], x.lodLv)) return false;
    d = x; return true;
}
// "Wed" (Sakamoto's day of the week)
inline std::string dow(const std::string& date) {
    if (!isDate(date)) return "";
    static const int T[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; static const char* const N[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    int y = std::atoi(date.substr(0, 4).c_str()); const int m = std::atoi(date.substr(5, 2).c_str()), d = std::atoi(date.substr(8, 2).c_str());
    if (m < 3) y -= 1;
    return N[(y + y / 4 - y / 100 + y / 400 + T[m - 1] + d) % 7];
}
inline std::string md(const std::string& date) {   // "11/25"
    if (!isDate(date)) return "";
    return std::to_string(std::atoi(date.substr(5, 2).c_str())) + "/" + date.substr(8, 2);
}
inline std::string clk(int mod) { char b[16]; const int h = (mod / 60) % 24; std::snprintf(b, sizeof b, "%d:%02d", (h + 11) % 12 + 1, mod % 60); return b; }
// lsEventCal's status line "PLACE,top left <l>,<t> <w>x<h>" -> its height in px (-1 = not drawn / unreadable)
inline int calHeight(const std::string& status) {
    const std::string key = "\nPLACE,top ";   // (2.57.2) "top left" (lsEventCal 1.1.0) or "top centre" (1.2.0, 11-27 08:40 "move the calendar to the top center")
    const size_t p = ("\n" + status).find(key); if (p == std::string::npos) return -1;
    const std::string rest = ("\n" + status).substr(p + key.size());
    const size_t x = rest.find('x'), sp = rest.find(' '), nl = rest.find('\n');
    if (x == std::string::npos || sp == std::string::npos || x < sp || (nl != std::string::npos && x > nl)) return -1;
    char* e = nullptr; const long h = std::strtol(rest.c_str() + x + 1, &e, 10);
    if (!e || (*e && *e != '\n' && *e != '\r') || h <= 0 || h > 400) return -1;
    return (int)h;
}

struct Item { int k = 0; int l = 0, t = 0, r = 0, b = 0; std::string s; unsigned col = 0, fill = 0; bool bold = false; bool right = false; };   // k 0 box, 1 text, 2 line
struct Draw { bool ok = false; int l = 0, t = 0, r = 0, b = 0, shown = 0; std::vector<Item> items; std::string text, why; };

// (1.1.0) one row per day: Day | LOD (time, levels) | HOD (time, levels); the 1st extreme's time in amber in a box
inline int height(int n, bool today = false) { return n <= 0 ? 0 : 3 + ROW + ROW + (today ? ROW : 0) + 3 + n * ROW + (n - 1) * (2 * SEP2 + 1) + 3; }   // (1.5.0) + the Today row
// (1.5.0) the names of lsHodLod's swept list ("PFH 78.05;ONH 78.10" -> "PFH ONH"), for oneLevel
inline std::string namesOf(const std::string& swept) {
    std::string o; size_t p = 0;
    while (p < swept.size()) { size_t q = swept.find(';', p); if (q == std::string::npos) q = swept.size(); const std::string part = swept.substr(p, q - p);
        const std::string nm = part.substr(0, part.find(' ')); if (!nm.empty()) o += (o.empty() ? "" : " ") + nm; p = q + 1; }
    return o; }
inline std::string clkOr(int mod) { return mod < 0 ? std::string("-") : clk(mod); }   // (1.5.0) no extreme yet: "-"
// (1.5.0 review M3) today's levels swept by the HOD (hi) / LOD: every key level the extreme traded through from the RTH open (HOD: open <= level <
// HOD; LOD: LOD < level <= open), named and ordered as the stats levels (session, prior hour, daily, volume) so oneLevel picks what the nightly's row
// will show. keys = LRA-KeyLevels names / prices (PHH / PHL = PhrH / PhrL).
inline std::string sweptNames(const std::vector<std::pair<std::string, double> >& keys, double open, double ext, bool hi) {
    static const char* const H[9] = { "ONH", "LonHI", "AsiaHI", "PhrH", "PDH", "PFH", "DPoc", "VAH", "VAL" };
    static const char* const L[9] = { "ONL", "LonLO", "AsiaLO", "PhrL", "PDL", "PFL", "DPoc", "VAH", "VAL" };
    std::string o; if (!(open > 0) || !(ext > 0)) return o;
    for (const char* nm : hi ? H : L) {
        const std::string want = nm; const std::string file = want == "PhrH" ? "PHH" : want == "PhrL" ? "PHL" : want;
        for (const auto& k : keys) { if (k.first != file && k.first != want) continue; const double x = k.second; if (!(x > 0)) continue;
            if (hi ? (open <= x && x < ext) : (ext < x && x <= open)) { o += (o.empty() ? "" : " ") + want; break; } } }
    return o; }
// (1.5.0 review M1) the session a CT clock time belongs to (17:00 starts the next day's): "YYYY-MM-DD"
inline std::string sessDate(long long nowCt) {
    long long z = (nowCt + 7 * 3600) / 86400; if ((nowCt + 7 * 3600) % 86400 < 0) --z; z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097; const long long doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153; const int dd = (int)(doy - (153 * mp + 2) / 5 + 1), mm = (int)(mp < 10 ? mp + 3 : mp - 9);
    const long long yy = yoe + era * 400 + (mm <= 2 ? 1 : 0); char b[48]; std::snprintf(b, sizeof b, "%04lld-%02d-%02d", yy, mm, dd); return b; }

// M(text, bold) = pixel width at the panel font. left = the pane's left edge (docked flush: the panel's left border sits just off it);
// [top, bottom] = the free band (under the Event Calendar, over the Level line / HOD-LOD box); right = the last bar. Centred vertically
// in the band; the oldest days drop when the band is too short.
inline std::string dayLabel(const std::string& date) { return isDate(date) ? dow(date) + " " + std::to_string(std::atoi(date.substr(8, 2).c_str())) : ""; }   // "Mon 30"
// (1.2.0) the level swept most often by the LOD (k 0) / HOD (k 1) over days[0..n): "PhrL 3 of 5", ties joined "PhrH / ONH 2 of 5", "-" none
inline std::string favorite(const std::vector<Day>& days, int n, int k) {
    std::vector<std::pair<std::string, int> > c;
    for (int i = 0; i < n && i < (int)days.size(); i++) { const std::string nm = oneLevel(k ? days[(size_t)i].hodLv : days[(size_t)i].lodLv); if (nm.empty()) continue;   // (1.4.0) the level the cell shows
        bool f = false; for (auto& e : c) if (e.first == nm) { e.second++; f = true; } if (!f) c.push_back(std::make_pair(nm, 1)); }
    int best = 0; for (const auto& e : c) best = (std::max)(best, e.second);
    if (best <= 0) return "-";
    std::string o; int nb = 0; for (const auto& e : c) if (e.second == best && nb < 2) { if (nb) o += " / "; o += e.first; nb++; }   // first seen = the newest day first
    return o + " " + std::to_string(best) + " of " + std::to_string(n);
}
// (1.5.0) today = the live session (lsHodLod's own HOD / LOD so far; nullptr = none): its row under Favorite, until the nightly's row for it arrives
inline Draw layout(const std::vector<Day>& days, const std::function<int(const std::string&, bool)>& M, int left, int top, int bottom, int right, const Day* today = nullptr) {
    Draw D;
    if (days.empty()) { D.why = "no L5 rows (nightly 1.15.0 not run yet)"; return D; }
    if (today && (!isDate(today->date) || today->date <= days[0].date)) today = nullptr;   // the nightly's row for it (or a later day) is in: no Today row (review M2: never a day twice)
    const bool td = today != nullptr;
    int n = (std::min)((int)days.size(), MAX_DAYS);
    while (n > 0 && height(n, td) > bottom - top) n--;
    if (n <= 0) { D.why = "no room (" + std::to_string(bottom - top) + " px tall)"; return D; }
    int wDay = (std::max)((std::max)(M("Day", false), M("Favorite", false)), td ? M("Today", true) : 0), wT = 0, wLv[2] = { 0, 0 };   // [0] = LOD, [1] = HOD
    if (td) { wT = (std::max)(M(clkOr(today->hodT), false), M(clkOr(today->lodT), false));
        const std::string l1 = oneLevel(today->lodLv), h1 = oneLevel(today->hodLv); wLv[0] = M(l1.empty() ? "-" : l1, false); wLv[1] = M(h1.empty() ? "-" : h1, false); }
    for (int i = 0; i < n; i++) {
        const Day& d = days[(size_t)i];
        wDay = (std::max)(wDay, M(dayLabel(d.date), false));
        wT = (std::max)(wT, (std::max)(M(clk(d.hodT), false), M(clk(d.lodT), false)));
        const std::string l1 = oneLevel(d.lodLv), h1 = oneLevel(d.hodLv);   // (1.4.0) one level a cell
        wLv[0] = (std::max)(wLv[0], M(l1.empty() ? "-" : l1, false)); wLv[1] = (std::max)(wLv[1], M(h1.empty() ? "-" : h1, false));
    }
    const int wTB = wT + 2 * BOXPAD;   // the time cell (room for the 1st box)
    const std::string fav[2] = { favorite(days, n, 0), favorite(days, n, 1) };
    int wCol[2]; for (int k = 0; k < 2; k++) wCol[k] = (std::max)((std::max)(wTB + GAP + wLv[k], M(k ? "HOD" : "LOD", true)), M(fav[k], false));
    const int W = PX + wDay + GAP + wCol[0] + 2 * GAP + wCol[1] + PX;
    if (left + W > right) { D.why = "no room (" + std::to_string(W) + " px wide)"; return D; }
    const int H = height(n, td);
    // (1.3.0) the bottom stays where a 5-day panel centred in the band ends; more days grow the panel upward (down only when the top would leave the band)
    const int hb = height((std::min)(n, BASE_DAYS)); int bAnchor = top + (bottom - top - hb) / 2 + hb; if (bAnchor > bottom) bAnchor = bottom;   // (1.5.0 review L1) the bottom stays put with or without the Today row (it grows the panel upward)
    D.l = left - 1; D.r = left + W; D.b = bAnchor; D.t = D.b - H; if (D.t < top) { D.t = top; D.b = top + H; } D.shown = n;
    D.items.push_back(Item{ 0, D.l, D.t, D.r, D.b, "", C_EDGE, C_BG, false, false });
    int y = D.t + 3;
    const int xCol[2] = { left + PX + wDay + GAP, left + PX + wDay + GAP + wCol[0] + 2 * GAP };
    D.items.push_back(Item{ 1, left + PX, y, left + PX + M("Day", false), y + ROW, "Day", C_HEAD, 0, false, false });   // text boxes = their measured width (the host centres text in its box)
    for (int k = 0; k < 2; k++) D.items.push_back(Item{ 1, xCol[k], y, xCol[k] + wCol[k], y + ROW, k ? "HOD" : "LOD", k ? C_RED : C_GREEN, 0, true, false });   // centred on its column
    y += ROW;
    D.items.push_back(Item{ 1, left + PX, y, left + PX + M("Favorite", false), y + ROW, "Favorite", C_HEAD, 0, false, false });
    for (int k = 0; k < 2; k++) D.items.push_back(Item{ 1, xCol[k], y, xCol[k] + wCol[k], y + ROW, fav[k], fav[k] == "-" ? C_HEAD : C_TXT, 0, false, false });   // centred on its column
    D.text = "Favorite LOD " + fav[0] + " HOD " + fav[1];
    auto cells = [&](const Day& d, int yy, bool live) {   // the LOD / HOD cells of a row: the time (the 1st extreme boxed), the level
        for (int k = 0; k < 2; k++) {
            const bool hi = k == 1; const std::string lv = oneLevel(hi ? d.hodLv : d.lodLv); const int t = hi ? d.hodT : d.lodT;   // (1.4.0) one level
            const bool f1 = hi == (d.first == "HOD") && (d.first == "HOD" || d.first == "LOD") && t >= 0;
            const std::string ts = live ? clkOr(t) : clk(t); const int xt = xCol[k], wt = M(ts, false);
            if (f1) D.items.push_back(Item{ 0, xt, yy + 1, xt + wTB, yy + ROW - 1, "", C_TAG, C_BG, false, false });   // the 1st extreme: its time boxed
            D.items.push_back(Item{ 1, xt + wTB - BOXPAD - wt, yy, xt + wTB - BOXPAD, yy + ROW, ts, f1 ? C_AMBER : (live ? C_TXT : C_HEAD), 0, false, true });   // right-aligned
            const std::string s2 = lv.empty() ? "-" : lv; const int ws = M(s2, false), xl = xt + wTB + GAP;
            D.items.push_back(Item{ 1, xl, yy, xl + ws, yy + ROW, s2, lv.empty() ? C_HEAD : C_TXT, 0, false, false });
            D.text += std::string(hi ? " HOD " : " LOD ") + ts + " " + s2 + (f1 ? " [1st]" : "");
        } };
    if (td) {   // (1.5.0) Today: today's LOD / HOD so far - changes until the close
        y += ROW; D.items.push_back(Item{ 1, left + PX, y, left + PX + M("Today", true), y + ROW, "Today", C_TXT, 0, true, false });
        D.text += " ; Today"; cells(*today, y, true); }
    y += ROW + 1; D.items.push_back(Item{ 2, left + PX, y, D.r - PX, y, "", C_SEPV, 0, false, false }); y += 2;
    for (int i = 0; i < n; i++) {
        const Day& d = days[(size_t)i];
        if (i > 0) { y += SEP2; D.items.push_back(Item{ 2, left + PX, y, D.r - PX, y, "", C_ROWSEP, 0, false, false }); y += 1 + SEP2; }
        const std::string dl = dayLabel(d.date);
        D.items.push_back(Item{ 1, left + PX, y, left + PX + M(dl, false), y + ROW, dl, C_HEAD, 0, false, false });
        D.text += " ; " + dl;
        cells(d, y, false);
        y += ROW;
    }
    D.ok = true; return D;
}
// (1.6.0, Rassul 2026-12-19 17:05 CT) THE LAST 5 DAYS INSIDE THE HOD / LOD BOX: a column at the box's right, [left, right] x [top, bottom] = the
// column's room inside the box (its height = the box's, never more). Rows: Day | LOD | HOD, Favorite (over the days shown), a thin line, then up
// to BOX_DAYS days, newest first; the 1st extreme's time boxed in amber as in the panel. Text at FS_BOX pt (M measures at that size). The row
// height shrinks to fit (down to BOX_ROW_MIN); fewer days when even that does not fit. right <= left = a dry run for the width (D.r - D.l).
static const int BOX_DAYS = 5, FS_BOX = 9, BOX_ROW = 16, BOX_ROW_MIN = 13, BOX_PX = 8;
inline int boxHeight(int n, int row) { return n <= 0 ? 0 : 2 + 2 * row + 3 + n * row + 2; }
inline Draw layoutBox(const std::vector<Day>& days, const std::function<int(const std::string&, bool)>& M, int left, int top, int bottom, int right) {
    Draw D;
    if (days.empty()) { D.why = "no L5 rows (nightly 1.15.0 not run yet)"; return D; }
    int n = (std::min)((int)days.size(), BOX_DAYS), row = BOX_ROW;
    while (row > BOX_ROW_MIN && boxHeight(n, row) > bottom - top) row--;
    while (n > 0 && boxHeight(n, row) > bottom - top) n--;
    if (n <= 0) { D.why = "no room (" + std::to_string(bottom - top) + " px tall)"; return D; }
    int wDay = (std::max)(M("Day", false), M("Favorite", false)), wT = 0, wLv[2] = { 0, 0 };
    for (int i = 0; i < n; i++) { const Day& d = days[(size_t)i];
        wDay = (std::max)(wDay, M(dayLabel(d.date), false));
        wT = (std::max)(wT, (std::max)(M(clk(d.hodT), false), M(clk(d.lodT), false)));
        const std::string l1 = oneLevel(d.lodLv), h1 = oneLevel(d.hodLv);
        wLv[0] = (std::max)(wLv[0], M(l1.empty() ? "-" : l1, false)); wLv[1] = (std::max)(wLv[1], M(h1.empty() ? "-" : h1, false)); }
    const int wTB = wT + 2 * BOXPAD;
    const std::string fav[2] = { favorite(days, n, 0), favorite(days, n, 1) };
    int wCol[2]; for (int k = 0; k < 2; k++) wCol[k] = (std::max)((std::max)(wTB + GAP + wLv[k], M(k ? "HOD" : "LOD", true)), M(fav[k], false));
    const int W = BOX_PX + wDay + GAP + wCol[0] + 2 * GAP + wCol[1] + BOX_PX;
    D.l = left; D.r = left + W; D.t = top; D.b = bottom; D.shown = n;
    if (right > left && left + W > right) { D.why = "no room (" + std::to_string(W) + " px wide, " + std::to_string(right - left) + " free)"; return D; }
    const int H = boxHeight(n, row); int y = top + (bottom - top - H) / 2 + 2;   // centred in the box's height
    const int x0 = left + BOX_PX, xCol[2] = { x0 + wDay + GAP, x0 + wDay + GAP + wCol[0] + 2 * GAP };
    D.items.push_back(Item{ 1, x0, y, x0 + M("Day", false), y + row, "Day", C_HEAD, 0, false, false });
    for (int k = 0; k < 2; k++) D.items.push_back(Item{ 1, xCol[k], y, xCol[k] + wCol[k], y + row, k ? "HOD" : "LOD", k ? C_RED : C_GREEN, 0, true, false });   // centred on its column
    y += row;
    D.items.push_back(Item{ 1, x0, y, x0 + M("Favorite", false), y + row, "Favorite", C_HEAD, 0, false, false });
    for (int k = 0; k < 2; k++) D.items.push_back(Item{ 1, xCol[k], y, xCol[k] + wCol[k], y + row, fav[k], fav[k] == "-" ? C_HEAD : C_TXT, 0, false, false });
    D.text = "Favorite LOD " + fav[0] + " HOD " + fav[1];
    y += row + 1; D.items.push_back(Item{ 2, x0, y, D.r - BOX_PX, y, "", C_SEPV, 0, false, false }); y += 2;
    for (int i = 0; i < n; i++) {
        const Day& d = days[(size_t)i]; const std::string dl = dayLabel(d.date);
        D.items.push_back(Item{ 1, x0, y, x0 + M(dl, false), y + row, dl, C_HEAD, 0, false, false }); D.text += " ; " + dl;
        for (int k = 0; k < 2; k++) {
            const bool hi = k == 1; const std::string lv = oneLevel(hi ? d.hodLv : d.lodLv); const int t = hi ? d.hodT : d.lodT;
            const bool f1 = hi == (d.first == "HOD") && (d.first == "HOD" || d.first == "LOD") && t >= 0;
            const std::string ts = clk(t); const int xt = xCol[k], wt = M(ts, false);
            if (f1) D.items.push_back(Item{ 0, xt, y + 1, xt + wTB, y + row - 1, "", C_TAG, C_BG, false, false });   // the 1st extreme: its time boxed
            D.items.push_back(Item{ 1, xt + wTB - BOXPAD - wt, y, xt + wTB - BOXPAD, y + row, ts, f1 ? C_AMBER : C_HEAD, 0, false, true });
            const std::string s2 = lv.empty() ? "-" : lv; const int ws = M(s2, false), xl = xt + wTB + GAP;
            D.items.push_back(Item{ 1, xl, y, xl + ws, y + row, s2, lv.empty() ? C_HEAD : C_TXT, 0, false, false });
            D.text += std::string(hi ? " HOD " : " LOD ") + ts + " " + s2 + (f1 ? " [1st]" : ""); }
        y += row; }
    D.ok = true; D.why = "drawn"; return D;
}
}  // namespace l5
