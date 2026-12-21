// OptFlowLogic.h 1.1.0 (2026-12-20, lsOptionsProfile 2.1.0) - THE OPTIONS READ from the Rithmic stream (R|Trader Pro Options Board ->
// Excel -> the LRA OptStream reader -> lsFlexLevels\LRA-OptStream-<product>-<series>.csv, rewritten every second).
// Rassul 2026-12-20 22:35 "now that you have the data , how will the read look ?", 22:46 "i dont want to overdue it but i want to keep the
// most valueable informaiton", 22:48 "put this read at the top , below the ready line", 22:51 "yes" (a 3rd line: calls bought), 22:54
// "put the IV line first.. double check for memory leaks, design, code reviews and test" (mockup options-read-rithmic-mockup.html v5).
//   status   "Ready � live 1s" (green dot) or ONE line saying what to fix (amber dot): no stream / reader off / stream stopped / board on
//            another contract / expired / not an option tab / market closed
//   line 1   IV at the key strike (PS in an up wave, CR in a down wave) since the wave's extreme: "IV falling 26.9 > 26.2% ?" (green = fear
//            easing), "IV rising ..." (red), "IV flat 26.2% ?" (grey); Black-76 on the out-of-the-money option's bid / ask midpoint, the
//            series' own expiry (CME weekly codes, close-of-trading time per market)
//   line 2   the key strike's flow since the extreme: up wave puts at PS - "Puts sold 3.0x � Building ?" (green: writers adding support),
//            "Puts bought ..." (red); down wave calls at CR - "Calls sold ..." (red: a cap), "Calls bought ..." (green)
//   line 3   near the money: up wave the 3 call strikes at / above the futures - "Calls bought 2.1x � Building ?" (green), "Calls sold" (red);
//            down wave the 3 put strikes at / below - "Puts bought" (red), "Puts sold" (green)
//   words    Building = the leading side 60%+ of the sided volume and its last 5 minutes 1.2x+ the 5 before; Fading = under 0.8x; else
//            Steady; no word before 10 minutes since the extreme. Fewer than 10 sided contracts: "<n> traded" in grey, no verdict.
// SOLD / BOUGHT (1.1.0, the independent review): counted by the LRA OptStream reader 1.3.0, not here - one counter for every chart, every
// second, whatever IRT's ticks do. Each time a strike's volume rises over its high-water mark the reader appends a T line to
// lsFlexLevels\LRA-OptFlow-<product>-<series>-<YYYYMMDD session>.csv: the trade price (Last) at / under the bid the second before =
// S sold, at / over the ask = B bought, between = U unknown (a blank volume = 0 on a strike already on the board, so the first print of the
// session counts; a 0 blip is not counted twice; Excel error values are not numbers). It also writes F (the futures midpoint) once a
// minute and M (each strike's median call / put midpoint over the minute, when it changed) - the IV history. This header reads that file
// line by line as it grows (feed), so an IRT restart simply reads it again. Every line ends in "?" until the pullback study measures it
// per market ("i just want what works"). SDK-free; tests_optprofile/t_ofl.cpp.
// 1.1.0 also: the pace compares COMPLETED minutes (the minute in progress read as Fading in its first seconds); a ratio under 1.5x (the
// leading side under 60%) is grey, not green / red; IV moves only count past max(2% of its level, 2 option ticks / vega) (a half-tick
// mid change on a cheap 6E option was 2.8% of IV); the nearby strike used for IV is at most 2 strike steps away; the stream file kept
// while it is fine and fresh (a second board of the same market no longer flips it); shorter status texts that fit the 190 px column.
#pragma once
#include "OptVolLogic.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ofl {

static const char* const VERSION = "1.1.0";   // was "1.0.0" (the plugin counted sold / bought from its own snapshot reads)
static const double MIN_SIDED = 10;            // sided contracts (sold + bought) before a verdict
static const int NEAR_N = 3;                   // strikes near the money in line 3
static const int WORD_MIN_MIN = 10;            // minutes since the extreme before Building / Steady / Fading
static const double BUILD_PACE = 1.2, FADE_PACE = 0.8, BUILD_SHARE = 0.6;
static const double IV_MOVE = 0.02;            // IV falling / rising: 2% of its level (and 2 option ticks of price, 1.1.0)
static const double IV_TICKS = 2;              // (1.1.0) the IV move must also be worth this many option ticks (tick / vega)
static const double TONE_RATIO = 1.5;          // (1.1.0) under 1.5x (the leading side under 60%) the line is grey
static const long long FRESH_FILE_S = 60;      // (1.1.0) a stream file not written for this long is not even opened (unless none is fresh)
static const size_t MAX_FRESH = 6;             // (1.1.0) fresh stream files parsed per pass
static const size_t FLOW_CHUNK = 4u << 20;     // (1.1.0) bytes of the flow file read per pass (a whole day is ~2-3 MB)
static const size_t MAX_MID_PER_STRIKE = 3000; // (1.1.0) M entries kept per strike
static const long long STALE_W_S = 10;         // the stream file older than this = the reader is off
static const long long STALE_U_S = 180;        // the board's futures update older than this (market open) = the stream stopped
static const size_t MAX_TEXT = 512 * 1024;     // a stream file bigger than this is refused
static const size_t MAX_ROWS = 400;            // strike rows per file
static const size_t MAX_MINUTES = 1500;        // minutes kept per session (a day is 1380)
static const double MAX_ABS = 9e15;            // (1.1.0) a number past this is refused before any cast to long long

inline bool fin(double x) { return std::isfinite(x); }
inline double NaN() { return std::nan(""); }

// ---- the stream file ---------------------------------------------------------------------------------------------------------------
struct Quote { double bid = NaN(), ask = NaN(), last = NaN(), vol = NaN(); };
struct SRow { double k = 0; Quote c, p; };
struct Snap {
    bool ok = false; std::string why;
    std::string series, prod, und, exch, mode, tag;
    long long wKey = 0, uKey = 0;              // the reader's write time / the board's futures update time (ctKey, Central)
    double fbid = NaN(), fask = NaN(), flast = NaN(), fvol = NaN(), fbought = NaN(), fsold = NaN(), settle = NaN(), scale = 1;
    std::vector<SRow> rows;                    // strike order (low to high)
    double fmid() const { return fin(fbid) && fin(fask) && fbid > 0 && fask >= fbid ? (fbid + fask) / 2 : (fin(flast) && flast > 0 ? flast : NaN()); }
};

inline double num(const std::string& s)
{
    if (s.empty() || s.size() > 40) return NaN();
    char* e = nullptr; const double v = std::strtod(s.c_str(), &e);
    return (e && *e == 0 && std::isfinite(v)) ? v : NaN();
}
// "YYYY-MM-DD HH:MM:SS" -> ctKey, 0 = bad
inline long long timeKey(const std::string& s)
{
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
    if (s.size() != 19 || std::sscanf(s.c_str(), "%4d-%2d-%2d %2d:%2d:%2d", &y, &mo, &d, &h, &mi, &se) != 6) return 0;
    if (y < 2000 || y > 2100 || mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || h > 23 || mi < 0 || mi > 59 || se < 0 || se > 59) return 0;
    return ovl::ctKey(y, mo, d, (long long)h * 3600 + mi * 60 + se);
}
inline std::vector<std::string> split(const std::string& s, char c)
{
    std::vector<std::string> v; size_t i = 0;
    while (v.size() < 64) { const size_t j = s.find(c, i); v.push_back(s.substr(i, j == std::string::npos ? std::string::npos : j - i)); if (j == std::string::npos) break; i = j + 1; }
    return v;
}

// the whole file text -> Snap; strict: the header, W, U, H, every S row 18 fields, END = the row count
inline Snap parse(const std::string& text)
{
    Snap s;
    if (text.empty()) { s.why = "empty"; return s; }
    if (text.size() > MAX_TEXT) { s.why = "too big"; return s; }
    bool head = false, hasW = false, hasU = false, hasH = false; long long endN = -1;
    size_t i = 0;
    while (i < text.size()) {
        size_t j = text.find('\n', i); if (j == std::string::npos) j = text.size();
        std::string ln = text.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1;
        if (ln.empty()) continue;
        const std::vector<std::string> f = split(ln, ',');
        if (f[0] == "#LRA-OptStream") { head = true; continue; }
        if (f[0] == "W" && f.size() >= 3) { s.wKey = timeKey(f[1]); s.tag = f[2]; hasW = s.wKey > 0; continue; }
        if (f[0] == "U" && f.size() >= 14) {
            s.und = f[1]; s.exch = f[2]; s.prod = f[3]; s.fbid = num(f[4]); s.fask = num(f[5]); s.flast = num(f[6]); s.fvol = num(f[7]);
            s.fbought = num(f[8]); s.fsold = num(f[9]); s.uKey = timeKey(f[10]); s.settle = num(f[11]); s.mode = f[12];
            const double sc = num(f[13]); s.scale = fin(sc) && sc > 0 ? sc : 1; hasU = !s.und.empty() && !s.prod.empty(); continue; }
        if (f[0] == "H") { hasH = true; continue; }
        if (f[0] == "S") {
            if (f.size() != 18) { s.why = "bad strike row"; return s; }
            if (s.rows.size() >= MAX_ROWS) { s.why = "too many strike rows"; return s; }
            SRow r; r.k = num(f[1]); if (!fin(r.k) || !(r.k > 0) || r.k > 1e9) { s.why = "bad strike"; return s; }   // (1.1.0) bounded before any llround
            r.c.bid = num(f[4]); r.c.ask = num(f[5]); r.c.last = num(f[7]); r.c.vol = num(f[8]);
            r.p.bid = num(f[12]); r.p.ask = num(f[13]); r.p.last = num(f[15]); r.p.vol = num(f[16]);
            if (s.series.empty()) { const std::string sym = !f[2].empty() ? f[2] : f[10]; const size_t u = sym.find('_'); s.series = sym.substr(0, u); }
            if (!s.rows.empty() && !(r.k > s.rows.back().k)) { s.why = "strikes out of order"; return s; }
            s.rows.push_back(r); continue; }
        if (f[0] == "END" && f.size() >= 2) { const double n = num(f[1]); endN = fin(n) && std::fabs(n) < MAX_ABS ? (long long)n : -2; continue; }   // (1.1.0 review) no cast of a huge double
    }
    if (!head || !hasW || !hasU || !hasH) { s.why = "incomplete file"; return s; }
    if (endN != (long long)s.rows.size()) { s.why = "torn file (END does not match)"; return s; }
    if (s.rows.empty()) { s.why = "no strikes"; return s; }
    s.ok = true; return s;
}

// ---- the series' expiry (CME weekly option codes, close of trading in Central time) --------------------------------------------
// GC  G<w>M/T/W/R Mon-Thu, OG<w> Fri, 12:30 (gold settles 1:30 PM ET)        HG  H<w>M/T/W/R, H<w>E Fri, 12:00 (copper 1:00 PM ET)
// ES  E<w>A/B/C/D Mon-Thu, EW<w> Fri, 15:00                                    NQ  Q<w>A/B/C/D, QN<w> Fri, 15:00
// CL  ML<w> Mon, WL<w> Wed, LO<w> Fri, 13:30 (settlement 2:30 PM ET; assumed) NG  HN<w> Mon, JN<w> Wed, LN<w> Fri, 13:30 (assumed)
// 6E  MO<w> Mon, TU<w> Tue, WE<w> Wed, SU<w> Thu, <w>EU Fri, 09:00 (CME FX options 9 AM CT)
// <w> = the week: the w-th such weekday of the series' month; the series ends in the month letter + the year's last digit ("G3MZ6").
inline int monthOf(char c) { static const char* M = "FGHJKMNQUVXZ"; const char* p = std::strchr(M, c); return (p && c) ? (int)(p - M) + 1 : 0; }
inline int weekdayOf(long long days) { long long w = (days + 4) % 7; if (w < 0) w += 7; return (int)w; }   // days since 1970-01-01 -> 0 Sunday .. 6 Saturday
inline long long daysCivil(int y, int m, int d) { return ovl::ctKey(y, m, d, 0) / 86400; }
// returns the expiry ctKey or 0 (unknown); nowYear picks the decade
inline long long seriesExpiry(const std::string& series, const std::string& prod, int nowYear, std::string* why = nullptr)
{
    auto no = [&](const char* w) { if (why) *why = w; return 0LL; };
    if (series.size() < 4) return no("short series code");
    const int mo = monthOf(series[series.size() - 2]); const char yd = series[series.size() - 1];
    if (!mo || yd < '0' || yd > '9') return no("no month / year in the series code");
    int y = nowYear / 10 * 10 + (yd - '0'); if (y < nowYear - 1) y += 10;
    const std::string b = series.substr(0, series.size() - 2);
    int wk = 0, wd = -1; long long sod = -1;
    auto pat = [&](const char* pre, const char* post, int weekday) {   // pre + digit + post
        const size_t lp = std::strlen(pre), lq = std::strlen(post);
        if (b.size() != lp + 1 + lq || b.compare(0, lp, pre) != 0 || b.compare(lp + 1, lq, post) != 0) return false;
        const char c = b[lp]; if (c < '1' || c > '5') return false;
        wk = c - '0'; wd = weekday; return true; };
    if (prod == "GC") { sod = 12 * 3600 + 30 * 60; (void)(pat("G", "M", 1) || pat("G", "T", 2) || pat("G", "W", 3) || pat("G", "R", 4) || pat("OG", "", 5)); }
    else if (prod == "HG") { sod = 12 * 3600; (void)(pat("H", "M", 1) || pat("H", "T", 2) || pat("H", "W", 3) || pat("H", "R", 4) || pat("H", "E", 5)); }
    else if (prod == "ES") { sod = 15 * 3600; (void)(pat("E", "A", 1) || pat("E", "B", 2) || pat("E", "C", 3) || pat("E", "D", 4) || pat("EW", "", 5)); }
    else if (prod == "NQ") { sod = 15 * 3600; (void)(pat("Q", "A", 1) || pat("Q", "B", 2) || pat("Q", "C", 3) || pat("Q", "D", 4) || pat("QN", "", 5)); }
    else if (prod == "CL") { sod = 13 * 3600 + 30 * 60; (void)(pat("ML", "", 1) || pat("WL", "", 3) || pat("LO", "", 5)); }
    else if (prod == "NG") { sod = 13 * 3600 + 30 * 60; (void)(pat("HN", "", 1) || pat("JN", "", 3) || pat("LN", "", 5)); }
    else if (prod == "6E") { sod = 9 * 3600; (void)(pat("MO", "", 1) || pat("TU", "", 2) || pat("WE", "", 3) || pat("SU", "", 4) || pat("", "EU", 5)); }
    else return no("market without a weekly code table");
    if (wd < 0) return no("not a weekly series this read knows (monthly or new code)");
    const long long d1 = daysCivil(y, mo, 1); int first = (wd - weekdayOf(d1) + 7) % 7;
    const long long day = d1 + first + 7LL * (wk - 1);
    const long long nextMonth = mo == 12 ? daysCivil(y + 1, 1, 1) : daysCivil(y, mo + 1, 1);
    if (day >= nextMonth) return no("that week does not exist in the month");
    if (why) why->clear();
    return day * 86400 + sod;
}

// ---- Black-76 (r = 0) ---------------------------------------------------------------------------------------------------------
inline double ncdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }
inline double b76(double F, double K, double T, double s, bool call)
{
    if (!(F > 0) || !(K > 0) || !(T > 0) || !(s > 0)) return NaN();
    const double sq = s * std::sqrt(T), d1 = (std::log(F / K) + 0.5 * s * s * T) / sq, d2 = d1 - sq;
    return call ? F * ncdf(d1) - K * ncdf(d2) : K * ncdf(-d2) - F * ncdf(-d1);
}
// implied vol by bisection (0.1% .. 500%); NaN when the price is outside what any vol can give
inline double impliedVol(double F, double K, double T, double price, bool call)
{
    if (!fin(price) || !(price > 0) || !(F > 0) || !(K > 0) || !(T > 0)) return NaN();
    double lo = 0.001, hi = 5.0; const double plo = b76(F, K, T, lo, call), phi = b76(F, K, T, hi, call);
    if (!fin(plo) || !fin(phi) || price <= plo || price >= phi) return NaN();
    for (int it = 0; it < 80; ++it) { const double m = 0.5 * (lo + hi); if (b76(F, K, T, m, call) > price) hi = m; else lo = m; }
    return 0.5 * (lo + hi);
}
inline double midOf(const Quote& q) { return fin(q.bid) && fin(q.ask) && q.bid > 0 && q.ask >= q.bid ? 0.5 * (q.bid + q.ask) : NaN(); }

// ---- (1.1.0) the flow file the reader writes: T (sold / bought), F (futures mid per minute), M (midpoints on change) -----------------
struct Cnt { double sold = 0, bought = 0, unk = 0; };
inline long long skey(double k) { return std::llround(k * 10000.0); }
inline long long sessionOf(long long key) { return (key + 7 * 3600) / 86400; }   // the CME day (17:00 CT starts the next)
// days since 1970-01-01 -> "YYYYMMDD" (H. Hinnant's civil_from_days)
inline std::string ymdOf(long long z)
{
    z += 719468; const long long era = (z >= 0 ? z : z - 146096) / 146097; const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; long long y = yoe + era * 400;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100); const long long mp = (5 * doy + 2) / 153;
    const long long d = doy - (153 * mp + 2) / 5 + 1, m = mp + (mp < 10 ? 3 : -9); if (m <= 2) ++y;
    char b[72]; std::snprintf(b, sizeof b, "%04lld%02lld%02lld", y, m, d); return b;
}
// the flow file of a stream file for the session of time key `now`: LRA-OptStream-GC-G3MZ6.csv -> LRA-OptFlow-GC-G3MZ6-20261221.csv
inline std::string flowName(const std::string& streamName, long long now)
{
    static const char* const P = "LRA-OptStream-";
    if (streamName.size() <= std::strlen(P) + 4 || streamName.compare(0, std::strlen(P), P) != 0) return std::string();
    return "LRA-OptFlow-" + streamName.substr(std::strlen(P), streamName.size() - std::strlen(P) - 4) + "-" + ymdOf(sessionOf(now)) + ".csv";
}
struct Flow {
    std::string name, head, why = "not read yet";       // the file followed, its header line
    long long used = 0;                                    // bytes consumed (up to the last full line)
    std::map<long long, std::map<long long, std::array<Cnt, 2> > > m;   // minute -> strike key -> [call, put]
    std::map<long long, double> fmid;                      // minute -> the futures midpoint (median of the minute)
    std::map<long long, std::map<long long, std::array<double, 2> > > mid;   // strike key -> minute -> [call mid, put mid] (written on change)
    size_t tLines = 0, fLines = 0, mLines = 0, bad = 0; double sold = 0, bought = 0, unk = 0;
    void reset(const std::string& n) { *this = Flow(); name = n; why = "empty"; }
};
// complete lines of the flow file (text = the bytes from F.used on); returns the bytes consumed (up to and including the last '\n')
inline size_t feed(Flow& F, const std::string& text)
{
    size_t i = 0, done = 0;
    while (i < text.size()) {
        const size_t j = text.find('\n', i); if (j == std::string::npos) break;   // a torn last line waits for the next pass
        std::string ln = text.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1; done = i;
        if (ln.empty()) continue;
        const std::vector<std::string> f = split(ln, ',');
        if (f[0] == "#LRA-OptFlow") { F.head = ln; continue; }
        if (F.head.empty()) { ++F.bad; continue; }
        if (f[0] == "T" && f.size() >= 6) {
            const long long t = timeKey(f[1]); const double k = num(f[2]), n = num(f[4]);
            if (t <= 0 || !fin(k) || !(k > 0) || k > 1e9 || !fin(n) || !(n > 0) || n > MAX_ABS || (f[3] != "C" && f[3] != "P")) { ++F.bad; continue; }
            Cnt& c = F.m[t / 60][skey(k)][f[3] == "C" ? 0u : 1u];
            if (f[5] == "S") { c.sold += n; F.sold += n; } else if (f[5] == "B") { c.bought += n; F.bought += n; } else { c.unk += n; F.unk += n; }
            ++F.tLines; continue; }
        if (f[0] == "F" && f.size() >= 3) {
            const long long t = timeKey(f[1]); const double v = num(f[2]);
            if (t <= 0 || !fin(v) || !(v > 0) || v > MAX_ABS) { ++F.bad; continue; }
            F.fmid[t / 60] = v; ++F.fLines; continue; }
        if (f[0] == "M" && f.size() >= 5) {
            const long long t = timeKey(f[1]); const double k = num(f[2]);
            if (t <= 0 || !fin(k) || !(k > 0) || k > 1e9) { ++F.bad; continue; }   // strikes bounded before llround
            const double c = f[3].empty() ? NaN() : num(f[3]), p = f[4].empty() ? NaN() : num(f[4]);
            auto& mk = F.mid[skey(k)]; std::array<double, 2> v = { c, p }; mk[t / 60] = v;
            while (mk.size() > MAX_MID_PER_STRIKE) mk.erase(mk.begin());
            ++F.mLines; continue; }
        ++F.bad;
    }
    while (F.m.size() > MAX_MINUTES) F.m.erase(F.m.begin());
    while (F.fmid.size() > MAX_MINUTES) F.fmid.erase(F.fmid.begin());
    F.why = F.head.empty() ? "no header" : "ok";
    return done;
}
// the midpoints of strike kk at minute mi: the last M line at or before mi (they are written only when they change)
inline const std::array<double, 2>* midAt(const Flow& F, long long kk, long long mi)
{
    auto it = F.mid.find(kk); if (it == F.mid.end()) return nullptr;
    auto jt = it->second.upper_bound(mi); if (jt == it->second.begin()) return nullptr; --jt; return &jt->second;
}

// (1.1.0) which stream files to open: the fresh ones (written in the last FRESH_FILE_S s), newest first, at most MAX_FRESH; none fresh = the
// newest one only (to say what is wrong). ageS = seconds since each file was written (by its file time, before opening it)
inline std::vector<size_t> chooseFiles(const std::vector<long long>& ageS)
{
    std::vector<size_t> ix; for (size_t i = 0; i < ageS.size(); ++i) ix.push_back(i);
    std::sort(ix.begin(), ix.end(), [&](size_t a, size_t b) { return ageS[a] < ageS[b] || (ageS[a] == ageS[b] && a < b); });
    std::vector<size_t> out;
    for (size_t i : ix) if (ageS[i] <= FRESH_FILE_S && out.size() < MAX_FRESH) out.push_back(i);
    if (out.empty() && !ix.empty()) out.push_back(ix[0]);
    return out;
}

// (1.1.0) the option tick, estimated from the board: the smallest step between the distinct bid / ask prices on it (the fixtures: 6E
// 0.00005, CL 0.01, ES 0.05, GC 0.1, HG 0.0005, NG 0.001, NQ 0.1 - the smallest spread was 4x too big on 6E, 85x on NQ); NaN = none
inline double optTick(const Snap& s)
{
    std::vector<double> px; px.reserve(s.rows.size() * 4);
    for (const SRow& r : s.rows) for (const Quote* q : { &r.c, &r.p }) { if (fin(q->bid) && q->bid > 0) px.push_back(q->bid); if (fin(q->ask) && q->ask > 0) px.push_back(q->ask); }
    std::sort(px.begin(), px.end());
    double t = NaN();
    for (size_t i = 1; i < px.size(); ++i) { const double d = px[i] - px[i - 1]; if (d > 1e-9 * std::max(1.0, px[i]) && (!fin(t) || d < t)) t = d; }
    return t;
}

// ---- the read ---------------------------------------------------------------------------------------------------------------------
struct Line { std::string text; int tone = 0; };   // tone +1 green (bullish), -1 red (bearish), 0 grey
struct Read { bool ready = false; std::string status; Line iv, key, near; long long expiry = 0; std::string expiryWhy; double ivFloor = NaN(); long long ivUsed = 0; };

inline std::string fmt1(double x) { char b[32]; std::snprintf(b, sizeof b, "%.1f", x); return b; }
// contracts: "40", "1.2k", "12k" (1.1.0, the 190 px column)
inline std::string amount(double x)
{
    char b[32];
    if (x >= 9999.5) std::snprintf(b, sizeof b, "%.0fk", x / 1000.0); else if (x >= 999.5) std::snprintf(b, sizeof b, "%.1fk", x / 1000.0); else std::snprintf(b, sizeof b, "%.0f", x);
    return b;
}

// sum of side sd over the strike keys in ks, minutes [m0, m1]
inline Cnt sumOf(const Flow& F, const std::vector<long long>& ks, int sd, long long m0, long long m1)
{
    Cnt t; if (m1 < m0) return t;
    for (auto it = F.m.lower_bound(m0); it != F.m.end() && it->first <= m1; ++it)
        for (long long k : ks) { auto jt = it->second.find(k); if (jt == it->second.end()) continue; const Cnt& c = jt->second[(size_t)sd]; t.sold += c.sold; t.bought += c.bought; t.unk += c.unk; }
    return t;
}
// "Puts sold 3.0x � Building ?" for side sd (0 calls, 1 puts) over ks since minute m0 (now minute mNow); soldTone = the tone when sold leads
inline Line flowLine(const Flow& F, const std::vector<long long>& ks, int sd, long long m0, long long mNow, int soldTone)
{
    Line L; const char* who = sd == 0 ? "Calls" : "Puts";
    if (ks.empty()) { L.text = std::string(who) + ": no strike"; return L; }
    const Cnt t = sumOf(F, ks, sd, m0, mNow); const double sided = t.sold + t.bought;
    if (sided < MIN_SIDED) { L.text = std::string(who) + ": " + amount(sided + t.unk) + " traded ?"; return L; }
    const bool sold = t.sold >= t.bought; const double lead = sold ? t.sold : t.bought, lag = sold ? t.bought : t.sold;
    const double ratio = lag > 0 ? lead / lag : 1e9;
    std::string word;
    // (1.1.0) the pace on COMPLETED minutes: the last 5 (mNow-5 .. mNow-1) against the 5 before; the word after 10 completed minutes
    if (mNow - m0 >= WORD_MIN_MIN) {
        const Cnt a = sumOf(F, ks, sd, mNow - 5, mNow - 1), b = sumOf(F, ks, sd, mNow - 10, mNow - 6);
        const double la = sold ? a.sold : a.bought, lb = sold ? b.sold : b.bought, sa = a.sold + a.bought;
        const double pace = lb > 0 ? la / lb : (la > 0 ? 99.0 : 0.0);
        if (pace >= BUILD_PACE && sa > 0 && la / sa >= BUILD_SHARE) word = "Building";
        else if (pace < FADE_PACE) word = "Fading";
        else word = "Steady";
    }
    // "3.0x"; nothing on the other side: "all"; over 9.9x: "9.9x+"
    const std::string r = lag <= 0 ? std::string("all") : ratio > 9.9 ? std::string("9.9x+") : fmt1(ratio) + "x";
    L.text = std::string(who) + (sold ? " sold " : " bought ") + r + (word.empty() ? "" : " \xB7 " + word) + " ?";
    L.tone = ratio >= TONE_RATIO ? (sold ? soldTone : -soldTone) : 0;   // (1.1.0) a near split stays grey
    return L;
}

// the IV of strike key kk at minute mi (the out-of-the-money side; its quote missing: the other side, same IV by parity), NaN when missing
inline double ivAt(const Flow& F, long long mi, long long kk, long long expiry, double* vega = nullptr, double* price = nullptr)
{
    auto ft = F.fmid.find(mi); if (ft == F.fmid.end()) return NaN();
    const std::array<double, 2>* q = midAt(F, kk, mi); if (!q) return NaN();
    const double fm = ft->second, K = (double)kk / 10000.0;   // midpoints are in the file's strike units (already scaled)
    const double T = (double)(expiry - mi * 60) / (365.0 * 86400.0); if (!(T > 600.0 / (365.0 * 86400.0))) return NaN();
    const bool call = K >= fm;
    bool side = call; double v = impliedVol(fm, K, T, (*q)[call ? 0 : 1], call);
    if (!fin(v)) { side = !call; v = impliedVol(fm, K, T, (*q)[call ? 1 : 0], !call); }
    if (fin(v) && vega) *vega = (b76(fm, K, T, v + 0.005, side) - b76(fm, K, T, std::max(0.0011, v - 0.005), side)) / (v + 0.005 - std::max(0.0011, v - 0.005));
    if (fin(v) && price) *price = (*q)[side ? 0 : 1];
    return v;
}

// the IV near strike kk at minute mi: kk itself, else the nearest strike up to 2 strike steps away (step = the board's strike step) with a
// usable quote; *used = the strike key used (the IV line then compares that same strike over time)
inline double ivPick(const Flow& F, long long mi, long long kk, long long expiry, double step, long long* used)
{
    const double a = ivAt(F, mi, kk, expiry); if (fin(a)) { if (used) *used = kk; return a; }
    if (!(step > 0)) return NaN();
    const long long lim = std::llround(2.0 * step * 10000.0) + 1;   // (1.1.0) at most 2 strike steps away
    std::vector<long long> order;
    for (auto it = F.mid.lower_bound(kk - lim); it != F.mid.end() && it->first <= kk + lim; ++it) if (it->first != kk) order.push_back(it->first);
    std::sort(order.begin(), order.end(), [kk](long long x, long long y) { const long long dx = x > kk ? x - kk : kk - x, dy = y > kk ? y - kk : kk - y; return dx < dy || (dx == dy && x > y); });
    for (long long k : order) { const double v = ivAt(F, mi, k, expiry); if (fin(v)) { if (used) *used = k; return v; } }
    return NaN();
}
// the board's strike step near the money (the smallest gap between neighbouring strikes); 0 = unknown
inline double strikeStep(const Snap& s)
{
    double st = 0; for (size_t i = 1; i < s.rows.size(); ++i) { const double d = s.rows[i].k - s.rows[i - 1].k; if (d > 0 && (st <= 0 || d < st)) st = d; }
    return st;
}

// keyK = the key strike in the stream's units (PS in an up wave, CR in a down wave; NaN = none); dir +1 / -1; tExt = the wave's extreme
// (ctKey); now = the PC's ctKey; chartSym = the chart's symbol (contract check); nowYear for the series' decade
inline Read makeRead(const Flow& F, const Snap& s, double keyK, int dir, long long tExt, long long now, const std::string& chartSym, int nowYear,
                     bool contractSame)
{
    Read R;
    // (1.1.0) every status text fits the 190 px column in 10 pt bold
    if (!s.ok) { R.status = "No stream - open board"; return R; }
    if (s.series.compare(0, 2, "EC") == 0) { R.status = "Event tab - pick options"; return R; }
    if (now - s.wKey > STALE_W_S) { R.status = "OptStream off - start it"; return R; }
    if (!contractSame) { R.status = "Board " + s.und + " not " + chartSym; return R; }
    if (s.mode != "Open") { R.status = "Market " + (s.mode.empty() ? std::string("closed") : s.mode); return R; }
    if (s.uKey > 0 && now - s.uKey > STALE_U_S) { R.status = "Sheet stopped - reopen it"; return R; }
    R.expiry = seriesExpiry(s.series, s.prod, nowYear, &R.expiryWhy);
    if (R.expiry > 0 && now >= R.expiry) { R.status = "Expired - pick next expiry"; return R; }
    if (dir == 0 || tExt <= 0) { R.status = "Ready - no wave yet"; R.ready = true; return R; }
    R.ready = true; R.status = "Ready \xB7 live 1s";
    const long long m0 = tExt / 60, mNow = now / 60;
    // line 1: IV at the key strike, the last completed minute against the first minute since the extreme (both medians of their minute)
    const long long kk = fin(keyK) ? skey(keyK) : 0;
    if (!kk) R.iv.text = "IV: no key strike";
    else if (R.expiry <= 0) R.iv.text = "IV: expiry unknown";
    else if (R.expiry - now < 600) R.iv.text = "IV: expiring";
    else {
        const double step = strikeStep(s);
        long long used = kk; double ivNow = NaN();
        for (auto it = F.fmid.rbegin(); it != F.fmid.rend() && it->first >= m0; ++it) { if (it->first > mNow) continue; ivNow = ivPick(F, it->first, kk, R.expiry, step, &used); if (fin(ivNow)) break; }
        double ivStart = NaN(), vega = NaN();
        if (fin(ivNow)) for (auto it = F.fmid.lower_bound(m0); it != F.fmid.end() && it->first <= mNow; ++it) { ivStart = ivAt(F, it->first, used, R.expiry, &vega); if (fin(ivStart)) break; }
        R.ivUsed = used;
        if (!fin(ivNow)) R.iv.text = "IV: no quote at the strike";
        else if (!fin(ivStart) || ivStart <= 0) R.iv.text = "IV " + fmt1(100 * ivNow) + "% ?";
        else {
            // (1.1.0) a move counts past 2% of the level AND 2 option ticks of price (tick / vega): quote noise is not "fear"
            const double tk = optTick(s); double floorIv = IV_MOVE * ivStart;
            if (fin(tk) && fin(vega) && vega > 0) floorIv = std::max(floorIv, IV_TICKS * tk / vega);
            R.ivFloor = floorIv;
            const double ch = ivNow - ivStart;
            if (ch <= -floorIv) { R.iv.text = "IV falling " + fmt1(100 * ivStart) + " > " + fmt1(100 * ivNow) + "% ?"; R.iv.tone = 1; }
            else if (ch >= floorIv) { R.iv.text = "IV rising " + fmt1(100 * ivStart) + " > " + fmt1(100 * ivNow) + "% ?"; R.iv.tone = -1; }
            else R.iv.text = "IV flat " + fmt1(100 * ivNow) + "% ?";
        }
    }
    // line 2: the key strike's flow (up wave puts at PS: sold = bullish; down wave calls at CR: sold = bearish)
    std::vector<long long> ks; if (kk) ks.push_back(kk);
    R.key = flowLine(F, ks, dir > 0 ? 1 : 0, m0, mNow, dir > 0 ? 1 : -1);
    // line 3: near the money (up wave: the 3 call strikes at / above the futures, bought = bullish; down wave: the 3 put strikes at / below,
    // bought = bearish)
    std::vector<long long> nk; const double fm = s.fmid();
    if (fin(fm)) {
        if (dir > 0) { for (const SRow& r : s.rows) if (r.k >= fm && (int)nk.size() < NEAR_N) nk.push_back(skey(r.k)); }
        else { for (size_t i = s.rows.size(); i-- > 0;) if (s.rows[i].k <= fm && (int)nk.size() < NEAR_N) nk.push_back(skey(s.rows[i].k)); }
    }
    R.near = flowLine(F, nk, dir > 0 ? 0 : 1, m0, mNow, dir > 0 ? -1 : 1);
    return R;
}

// pick the stream file for the chart: (1.1.0) the one already followed while it is fine, fresh and on the chart's contract; else the freshest
// one on the chart's contract (a stale one only when nothing else)
struct Cand { std::string name; Snap s; };
inline int pick(const std::vector<Cand>& c, const std::function<bool(const std::string&)>& sameContract, long long now, int nowYear, const std::string& current = std::string())
{
    auto freshOf = [&](const Snap& s) { return now - s.wKey <= STALE_W_S && (s.uKey <= 0 || now - s.uKey <= STALE_U_S); };
    auto liveOf = [&](const Snap& s) { const long long ex = seriesExpiry(s.series, s.prod, nowYear); return ex <= 0 || now < ex; };
    if (!current.empty()) for (size_t i = 0; i < c.size(); ++i)
        if (c[i].name == current && c[i].s.ok && sameContract(c[i].s.und) && freshOf(c[i].s) && liveOf(c[i].s)) return (int)i;
    int best = -1; int bestRank = -1; long long bestExp = 0, bestW = 0;
    for (size_t i = 0; i < c.size(); ++i) {
        const Snap& s = c[i].s; if (!s.ok) continue;
        const bool same = sameContract(s.und), fresh = freshOf(s);
        const long long ex = seriesExpiry(s.series, s.prod, nowYear); const bool live = ex <= 0 || now < ex;
        const int rank = (same ? 4 : 0) + (fresh ? 2 : 0) + (live ? 1 : 0);
        // same rank: the nearest expiry still trading, then the newest write
        const bool better = rank > bestRank || (rank == bestRank && ((ex > 0 && (bestExp <= 0 || ex < bestExp)) || (ex == bestExp && s.wKey > bestW)));
        if (better) { best = (int)i; bestRank = rank; bestExp = ex; bestW = s.wKey; }
    }
    return best;
}

// the stream's strike nearest a chart price (the PS / CR row's price, contract offset applied), NaN when none within half a strike step
inline double nearestStrike(const Snap& s, double px)
{
    if (!s.ok || s.rows.size() < 2 || !fin(px)) return NaN();
    size_t a = 0; double best = 1e300;
    for (size_t i = 0; i < s.rows.size(); ++i) { const double d = std::fabs(s.rows[i].k - px); if (d < best) { best = d; a = i; } }
    const double step = a + 1 < s.rows.size() ? s.rows[a + 1].k - s.rows[a].k : s.rows[a].k - s.rows[a - 1].k;
    return best <= 0.5 * step + 1e-9 ? s.rows[a].k : NaN();
}
// no MenthorQ PS / CR: the stream's own key strike inside [lo, hi] - up wave the most put volume at / below the futures, down wave the most
// call volume at / above
inline double keyFallback(const Snap& s, int dir, double lo, double hi)
{
    const double fm = s.fmid(); if (!fin(fm) || dir == 0) return NaN();
    double best = 0, k = NaN();
    for (const SRow& r : s.rows) {
        if (r.k < lo - 1e-9 || r.k > hi + 1e-9) continue;
        if (dir > 0 && r.k <= fm && fin(r.p.vol) && r.p.vol > best) { best = r.p.vol; k = r.k; }
        if (dir < 0 && r.k >= fm && fin(r.c.vol) && r.c.vol > best) { best = r.c.vol; k = r.k; }
    }
    return k;
}

// the market code the stream uses for a chart market (DealerLogic's names)
inline std::string streamProd(const std::string& mkt) { return mkt == "EU" ? "6E" : mkt; }

}  // namespace ofl
