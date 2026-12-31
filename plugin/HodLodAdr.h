// HodLodAdr.h -- THE ADR SECTION of the HOD / LOD box (lsHodLod 2.71.0). SDK-free.
//
// Rassul 2026-12-30 17:29 CT "before the lod hod analysis i want a section that indicates ADR statistics.  include current ADR 10 in dollars and ADR10 divided by a longer terrm ADR like ADR 50 .
// I am trying to determine if there is along of volatility to make money and if the current ADR is more than a 50 period avg", 17:38 "move today and 1st hour to the top under ADR", 17:39 "under ADR 10
// have ADR 50", 17:40 "bring the values more to the left", "build" (mockup "ADR section mockup v4.html"), 17:45 "can you adapt to different sessions too , for example if i am in asia or london etc.":
//      Day ADR    $ a contract     the session of the clock: Asia 5:00 PM - 2:00 AM, London 2:00 AM - the day session's open, Day from there to 5:00 PM (his session chart's times)
//      Today      $5,075 107%      its range so far ("So far" in Asia / London), and how much of ADR 10 that is (gold from 100%)
//      1st hour   0.4x Quiet       its first hour's range / the average one of those 10 sessions (Big from 1.2x, Quiet up to 0.8x; "so far" until the hour is over)
//      ---------
//      ADR 10     $4,731           the average range of the last 10 such sessions before it (Asia against Asia, London against London)
//      ADR 50     $5,378           ... of the last 50
//      10 / 50    0.88x Low        High from 1.10x, Low under 0.90x
//
// THE SESSIONS. By trade day (5:00 PM on = the next day), weekdays; the Day = hl::MKTS open .. close; range = high - low. Left out of the averages: an early close (the market's last candle of the date ends
// before 2:55 PM, as on Dec 24: gold's and copper's day session is whole then, but thin; the Day only), a session with a hole (candles missing for over 30 minutes, or under 90% of its minutes) and one cut by the first loaded candle.
// The chart holds about 13 days, ADR 50 needs 50: the finished sessions are kept in lsFlexLevels\HodLod\DayRange-<MKT>.csv (written by the plugin itself, the last 130 days; the chart's own replace the
// file's). ADR 10 needs all 10, ADR 50 at least 40 of 50, all inside the last 100 calendar days; fewer = "-".
// WHAT IS SHOWN: the session of the clock; before its first candle "-" with the averages. On a weekend, or a holiday without a day session, the last Day, named as in the days table ("Wed 30").
// MEASURED (ES NQ CL GC HG 6E, 2025-07 .. 2026-12-30), share that beat the average: 10 / 50 High 57% (Day, of 646), 60% (Asia, 739), 57% (London, 669), Low 26% / 24% / 27% (ADR 50); 1st hour 1.2x or
// more 73% / 69% / 67%, 0.8x or less 23% / 24% / 23% (ADR 10; the first hour is a part of the session).
#ifndef HODLOD_ADR_H
#define HODLOD_ADR_H
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "HodLodConfirm.h"

namespace hadr {
static const char* const VERSION = "1.0.0";
static const int KEEP = 130, N1 = 10, N2 = 50, N2_MIN = 40, SPAN = 100;
static const double FULL = 0.9, HI = 1.10, LO = 0.90, FH_BIG = 1.2, FH_QUIET = 0.8;
static const unsigned C_TXT = 0x00ECEEF0, C_HEAD = 0x0096999E, C_GOLD = 0x00F59E0B, C_SEP = 0x003A4048;   // the host's own colours are passed in (Look); these are the tests' defaults
enum Kind { ASIA = 0, LONDON = 1, DAY = 2 };
static const char* const HEADS[3] = { "Asia ADR", "Lon ADR", "Day ADR" };                    // (review) the column is as wide as the widest of them in every session: the box does not move at 2 AM and at the open
static const int T_ASIA = 17 * 60, T_LON = 2 * 60, EARLY = 895;                              // 5:00 PM, 2:00 AM; 2:55 PM

struct Ses { double r = 0, f = 0; int min = 0; bool half = false, sure = true; };            // the range, the first hour's range (price; 0 = not known), the session's minutes on the chart, an early close (sure = the chart can tell)
typedef std::map<long long, Ses> Days;                                                       // key = CT trade day number * 4 + Kind
inline long long key(long long day, int k) { return day * 4 + k; }
inline long long dayOfKey(long long x) { return x / 4; }
inline int kindOfKey(long long x) { return (int)(x % 4); }
inline int minutes(int k, int open, int close) { return k == ASIA ? 24 * 60 - T_ASIA + T_LON : k == LONDON ? open - T_LON : close - open; }
inline long long startOf(long long day, int k, int open) { return k == ASIA ? (day - 1) * 86400 + T_ASIA * 60LL : day * 86400 + (k == LONDON ? T_LON : open) * 60LL; }
inline long long endOf(long long day, int k, int open, int close) { return day * 86400 + (k == ASIA ? T_LON : k == LONDON ? open : close) * 60LL; }
inline bool weekdayDay(long long day) { const int w = hcf::weekday(day); return w != 0 && w != 6; }
inline bool full(const Ses& d, int k, int open, int close) { return !d.half && d.r > 0 && std::isfinite(d.r) && d.min >= FULL * minutes(k, open, close); }

static const int HOLE = 30, HOLE_1H = 15;                                                    // minutes without a candle: a hole (the longest real one in six markets' nights was 12)
// the chart's sessions from its closed candles (ticks); a session cut by the first candle is left out, the newest can still be running. Minutes = from its first to its last candle (a quiet market has
// 3 minutes without a trade at night), but only the traded ones when a hole is in it. A first hour with candles missing is not known (0). An early close can be told only by a chart that has candles
// after the day session at all (a chart of the day session alone cannot: sure = false)
inline Days ofChart(const std::vector<hcf::Bar>& B, long long per, int open, int close, double tick)
{
    Days o; if (B.empty() || per <= 0 || !(tick > 0)) return o;
    struct Acc { long long h, l, h1, l1, a, z, gap, gap1, z1; int n; bool any; }; std::map<long long, Acc> M; std::map<long long, long long> lastOf; const long long first = B.front().absEnd - per, newest = B.back().absEnd; bool after = false;
    for (const hcf::Bar& b : B) {
        const long long st = b.absEnd - per, day = hcf::tradeDayOf(b.absEnd); if (!weekdayDay(day)) continue;
        if (st >= day * 86400) { long long& z = lastOf[day]; z = (std::max)(z, b.absEnd); if (st >= endOf(day, DAY, open, close)) after = true; }
        for (int k = 0; k < 3; ++k) { const long long s0 = startOf(day, k, open); if (st < s0 || b.absEnd > endOf(day, k, open, close)) continue; if (s0 < first) break;
            const bool h1 = b.absEnd <= s0 + 3600; std::map<long long, Acc>::iterator q = M.find(key(day, k));
            if (q == M.end()) q = M.insert(std::make_pair(key(day, k), Acc{ b.h, b.l, b.h, b.l, st, st, st - s0, 0, s0, 0, false })).first;
            Acc& a = q->second; a.h = (std::max)(a.h, b.h); a.l = (std::min)(a.l, b.l); a.gap = (std::max)(a.gap, st - a.z); a.z = b.absEnd; ++a.n;
            if (h1) { a.h1 = a.any ? (std::max)(a.h1, b.h) : b.h; a.l1 = a.any ? (std::min)(a.l1, b.l) : b.l; a.any = true; a.gap1 = (std::max)(a.gap1, st - a.z1); a.z1 = b.absEnd; }
            break; }
    }
    for (std::map<long long, Acc>::iterator q = M.begin(); q != M.end(); ++q) { Acc& a = q->second; const long long day = dayOfKey(q->first), s0 = startOf(day, kindOfKey(q->first), open); Ses d; d.r = (double)(a.h - a.l) * tick;
        if (a.z > s0 + 3600) a.gap1 = (std::max)(a.gap1, s0 + 3600 - a.z1);                                            // the end of the first hour, once there is a candle after it
        d.f = a.any && a.gap1 <= HOLE_1H * 60 ? (double)(a.h1 - a.l1) * tick : 0; d.min = (int)((a.z - a.a) / 60); if (a.gap > HOLE * 60) d.min = (std::min)((int)(a.n * per / 60), (int)(FULL * minutes(kindOfKey(q->first), open, close)) - 1);   // a hole: never whole
        if (kindOfKey(q->first) == DAY && newest > day * 86400 + T_ASIA * 60LL) { const bool late = hcf::modOf(lastOf[day]) >= EARLY; d.half = after && !late; d.sure = after || late; }
        else d.sure = kindOfKey(q->first) != DAY;
        o[q->first] = d; }
    return o;
}

// ---- the file ------------------------------------------------------------------------------------------------------------------------
inline std::string head(const std::string& mkt, int open, int close) { return "DRN2," + mkt + "," + std::to_string(open) + "," + std::to_string(close); }
inline bool num(const std::string& s, double& v) { if (s.empty() || s.size() > 24) return false; char* e = nullptr; v = std::strtod(s.c_str(), &e); return e && !*e && std::isfinite(v); }
inline bool dayNo(const std::string& s, long long& d)
{
    if (s.size() != 8) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    const int y = std::atoi(s.substr(0, 4).c_str()), m = std::atoi(s.substr(4, 2).c_str()), q = std::atoi(s.substr(6, 2).c_str()); if (y < 2020 || y > 2100 || m < 1 || m > 12 || q < 1 || q > 31) return false;
    const long long y2 = y - (m <= 2), era = y2 / 400; const unsigned yoe = (unsigned)(y2 - era * 400), doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2) / 5 + (unsigned)q - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    d = era * 146097 + (long long)doe - 719468; return hcf::ymd(d) == s;
}
// false = not this market's file, or made with other session hours (then the days start again from the chart)
inline bool parse(const std::string& txt, const std::string& mkt, int open, int close, Days& o)
{
    o.clear(); std::istringstream is(txt); std::string ln; bool ok = false;
    while (std::getline(is, ln)) {
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        if (ln.empty() || ln[0] == '#') continue;
        if (!ok) { if (ln != head(mkt, open, close)) return false; ok = true; continue; }
        std::vector<std::string> f; std::string x; std::istringstream ls(ln); while (std::getline(ls, x, ',')) f.push_back(x);
        long long d = 0; double r = 0, h = 0, m = 0; const int k = f.empty() ? -1 : f[0] == "A" ? ASIA : f[0] == "L" ? LONDON : f[0] == "D" ? DAY : -1; if (f.size() < 5 || k < 0 || !dayNo(f[1], d) || !num(f[2], r) || !num(f[3], h) || !num(f[4], m)) continue;
        if (!(r > 0) || h < 0 || h > r + 1e-9 || m < 1 || m > 1440) continue;
        if (f.size() > 6 || (f.size() == 6 && f[5] != "half")) continue;
        Ses q; q.r = r; q.f = h; q.min = (int)m; q.half = f.size() == 6; o[key(d, k)] = q;
    }
    return ok;
}
inline std::string text(const Days& D, const std::string& mkt, int open, int close, int dec)
{
    std::string o = "# lsHodLod sessions for the ADR section: A(sia) | L(ondon) | D(ay),<yyyymmdd>,<range>,<first hour's range>,<minutes>[,half]\n" + head(mkt, open, close) + "\n";
    for (const auto& k : D) { char b[96]; std::snprintf(b, sizeof b, "%c,%s,%.*f,%.*f,%d%s\n", "ALD"[kindOfKey(k.first)], hcf::ymd(dayOfKey(k.first)).c_str(), dec, k.second.r, dec, k.second.f, k.second.min, k.second.half ? ",half" : ""); o += b; }
    return o;
}
// one session of the chart against the kept one; false = the kept one stays (it saw more of the session, or it is the same)
inline bool over(Days& keep, const std::pair<const long long, Ses>& c, double tick)
{
    if (!(c.second.r > 0)) return false;
    Ses n = c.second; const Days::const_iterator q = keep.find(c.first);
    if (q != keep.end()) { const Ses& k = q->second; if (k.min > n.min) return false; if (!n.sure) n.half = k.half; if (!(n.f > 0) && k.f > 0) n.f = k.f;
        if (k.min == n.min && k.half == n.half && std::fabs(k.r - n.r) < tick / 2 && std::fabs(k.f - n.f) < tick / 2) return false; }
    keep[c.first] = n; return true;
}
// the finished sessions of the chart into the kept ones; true = something new or different (the file is written)
inline bool merge(Days& keep, const Days& chart, long long now, int open, int close, double tick)
{
    bool ch = false;
    for (const auto& k : chart) if (now >= endOf(dayOfKey(k.first), kindOfKey(k.first), open, close) && over(keep, k, tick)) ch = true;
    std::vector<long long> days; for (const auto& k : keep) if (days.empty() || days.back() != dayOfKey(k.first)) days.push_back(dayOfKey(k.first));
    if (days.size() > (size_t)KEEP) { const long long from = key(days[days.size() - KEEP], 0); keep.erase(keep.begin(), keep.lower_bound(from)); ch = true; }
    return ch;
}

// ---- the numbers ---------------------------------------------------------------------------------------------------------------------
struct View {
    bool ok = false, today = false, has = false, hourDone = false;    // has = a day to show in the first two rows
    int kind = DAY; std::string name = "Today", head = "Day ADR"; long long day = 0; double r = NAN, used = NAN, fh = NAN, a10 = NAN, a50 = NAN, q = NAN; int n10 = 0, n50 = 0; };
inline double p1(double v) { return std::floor(v * 10 + 0.5 + 1e-9) / 10; }
inline double p2(double v) { return std::floor(v * 100 + 0.5 + 1e-9) / 100; }
inline std::string dayName(long long day)
{ static const char* const W[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" }; return std::string(W[hcf::weekday(day)]) + " " + std::to_string(std::atoi(hcf::ymd(day).substr(6, 2).c_str())); }
// all = the kept sessions + the chart's own (the running one too); now = CT wall-clock seconds
inline View compute(const Days& all, long long now, int open, int close)
{
    View v; if (all.empty()) return v;
    
    const int mod = hcf::modOf(now); v.kind = mod >= T_ASIA || mod < T_LON ? ASIA : mod < open ? LONDON : DAY; v.day = hcf::tradeDayOf(now + 1); bool last = false;
    if (!weekdayDay(v.day)) last = true;                                                                              // from Friday 5:00 PM to Sunday 5:00 PM
    else { v.today = true; v.has = all.count(key(v.day, v.kind)) > 0; if (!v.has && v.kind == DAY && mod >= open + 10) last = true; }          // a holiday
    if (last) { v.today = v.has = false; v.kind = DAY; const long long td = hcf::dayOf(now);
        for (Days::const_iterator q = all.upper_bound(key(td, DAY)); q != all.begin();) { --q; if (kindOfKey(q->first) == DAY) { v.has = true; v.day = dayOfKey(q->first); v.name = dayName(v.day); break; } }
        if (!v.has) return v; }
    else if (v.kind != DAY) v.name = "So far";
    v.head = HEADS[v.kind]; double s1 = 0, s2 = 0, sf = 0; int nf = 0;
    for (long long d = v.day - 1; v.day - d <= SPAN && v.n50 < N2; --d) { const Days::const_iterator q = all.find(key(d, v.kind)); if (q == all.end() || !full(q->second, v.kind, open, close)) continue;
        if (v.n10 < N1) { s1 += q->second.r; ++v.n10; if (q->second.f > 0) { sf += q->second.f; ++nf; } }
        s2 += q->second.r; ++v.n50; }
    if (v.n10 == N1) v.a10 = s1 / N1;
    if (v.n50 >= N2_MIN) v.a50 = s2 / v.n50;
    if (v.a10 > 0 && v.a50 > 0) v.q = v.a10 / v.a50;
    if (v.has) { const Ses& d = all.find(key(v.day, v.kind))->second; v.r = d.r; if (v.a10 > 0) v.used = d.r / v.a10; v.hourDone = now >= startOf(v.day, v.kind, open) + 3600; if (nf >= 8 && d.f > 0) v.fh = d.f / (sf / nf); }
    v.ok = true; return v;
}
inline std::string money(double x)
{
    if (!std::isfinite(x)) return "-";
    const long long n = std::llround(std::fabs(x)); std::string s = std::to_string(n); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert((size_t)i, ",");
    return (x < 0 && n ? "-$" : "$") + s; }

// ---- the drawing: between two dividers of the box, on the box's own rows (hsb::layout: ROW 18, RULE 5) ---------------------------------
struct Look { unsigned txt = C_TXT, head = C_HEAD, gold = C_GOLD, sep = C_SEP; };
struct Item { int k; int l, t, r, b; std::string s; unsigned col; bool bold; };                 // k 1 text, 2 line
struct Draw { bool ok = false; int l = 0, t = 0, r = 0, b = 0; std::vector<Item> items; std::string text; };
struct Seg { std::string s; unsigned col; bool bold; };
struct Row { std::string name; std::vector<Seg> v; };
inline std::vector<Row> rows(const View& v, double pv, const Look& K)
{
    std::vector<Row> o; const std::vector<Seg> none(1, Seg{ "-", K.head, false }); char b[32];
    Row a; a.name = v.name; if (v.has && std::isfinite(v.r)) { a.v.push_back(Seg{ money(v.r * pv), K.txt, true }); if (std::isfinite(v.used)) { const long long p = std::llround(v.used * 100); a.v.push_back(Seg{ " " + std::to_string(p) + "%", p >= 100 ? K.gold : K.head, true }); } } else a.v = none; o.push_back(a);
    a = Row(); a.name = "1st hour"; if (v.has && std::isfinite(v.fh)) { const double x = p1(v.fh); const bool big = x >= FH_BIG - 1e-9, qt = x <= FH_QUIET + 1e-9; const unsigned c = !v.hourDone ? K.head : big ? K.gold : qt ? K.head : K.txt;
        std::snprintf(b, sizeof b, "%.1fx", x); a.v.push_back(Seg{ b, c, true }); a.v.push_back(Seg{ !v.hourDone ? " so far" : big ? " Big" : qt ? " Quiet" : " Normal", c, false }); } else a.v = none; o.push_back(a);
    a = Row(); a.name = "ADR 10"; if (std::isfinite(v.a10)) a.v.push_back(Seg{ money(v.a10 * pv), K.txt, true }); else a.v = none; o.push_back(a);
    a = Row(); a.name = "ADR 50"; if (std::isfinite(v.a50)) a.v.push_back(Seg{ money(v.a50 * pv), K.txt, true }); else a.v = none; o.push_back(a);
    a = Row(); a.name = "10 / 50"; if (std::isfinite(v.q)) { const double x = p2(v.q); const bool hi = x >= HI - 1e-9, lo = x < LO - 1e-9; const unsigned c = hi ? K.gold : lo ? K.head : K.txt;
        std::snprintf(b, sizeof b, "%.2fx", x); a.v.push_back(Seg{ b, c, true }); a.v.push_back(Seg{ hi ? " High" : lo ? " Low" : " Normal", c, false }); } else a.v = none; o.push_back(a);
    return o;
}
static const int PX = 8, GAP = 9, ROW = 18, RULE = 5;
inline int width(const View& v, double pv, const std::function<int(const std::string&, bool)>& M)
{
    int a = (std::max)(M("1st hour", false), M("ADR 50", false)), b = (std::max)((std::max)(M("$ a contract", false), M("$0,000", true) + M(" 100%", true)), M("0.00x", true) + M(" Normal", false));      // at least as wide as a usual day's numbers: it does not jump
    for (const char* const h : HEADS) a = (std::max)(a, M(h, false)); for (const Row& r : rows(v, pv, Look())) { a = (std::max)(a, M(r.name, false)); int w = 0; for (const Seg& g : r.v) w += M(g.s, g.bold); b = (std::max)(b, w); }
    return PX + a + GAP + b + PX;
}
// left = right after the box's divider, top / bottom = the box's; w = width() of the same view
inline Draw layout(const View& v, double pv, const std::function<int(const std::string&, bool)>& M, int left, int top, int bottom, int w, const Look& K)
{
    Draw D; const std::vector<Row> R = rows(v, pv, K); if (bottom - top < 6 * ROW + RULE + 2) return D;
    int a = (std::max)(M("1st hour", false), M("ADR 50", false)); for (const char* const h : HEADS) a = (std::max)(a, M(h, false)); for (const Row& r : R) a = (std::max)(a, M(r.name, false));
    const int x = left + PX, xv = x + a + GAP, y0 = top + 2; auto put = [&](int xx, int y, const std::string& s, unsigned c, bool bd) { const int m = M(s, bd); D.items.push_back(Item{ 1, xx, y, xx + m, y + ROW, s, c, bd }); return m; };
    put(x, y0, v.head, K.head, false); put(xv, y0, "$ a contract", K.head, false);
    for (size_t i = 0; i < R.size(); ++i) { const int y = y0 + (int)(i + 1) * ROW + (i >= 2 ? RULE : 0); put(x, y, R[i].name, K.head, false); int q = xv; for (const Seg& g : R[i].v) q += put(q, y, g.s, g.col, g.bold); }
    const int yr = y0 + 3 * ROW + RULE / 2; D.items.push_back(Item{ 2, x, yr, left + w - PX, yr, "", K.sep, false });
    D.l = left; D.t = top; D.r = left + w; D.b = bottom; D.ok = true;
    D.text = v.head; for (const Row& r : R) { D.text += (D.text.empty() ? "" : " ; ") + r.name + " "; for (const Seg& g : r.v) D.text += g.s; }
    return D;
}
}   // namespace hadr
#endif
