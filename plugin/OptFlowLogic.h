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
//   test     (1.4.0, Rassul 12-21 12:49 / 12:55) the last line: the CR test (up wave) / PS test (down wave) - the options at the strike price is
//            testing at the wave's top / bottom while the futures are within 1 ATR of it: "CR 3650 sold 40 \xB7 Heavy 3.2x ?" (red: a cap) (testLine)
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

static const char* const VERSION = "1.4.1";   // (1.4.1, 2026-12-21 23:20 CT: the crude / natural gas TUESDAY weeklies in the expiry table - NL<n> /
                                               // IN<n>, read off Rassul's boards 22:37 "NL4 - Crude Oil Tuesday Weekly", "IN4 - NATURAL GAS TUE WEEKLY")
// (1.4.0, 2026-12-21 Rassul 10:43 "how do other platforms do it to guage fear? what to practitioners
// recommend?", 10:46 "thats fine", 10:57 "ok") LINE 1 = FEAR the way the VIX / GVZ measure it: the IV LEVEL (average of the 7 strikes nearest
// the futures, each on its out-of-the-money side - a strip that moves with price) and the SKEW (IV at the futures - 0.5% minus IV at + 0.5%:
// downside fear), the wave's extreme against now. (as first built: green when both flat or falling, red when both rise, grey mixed; down wave
// mirrored. A one-minute drop counts (no jump / release greying); a strike's quote unchanged for 30 minutes is not used; the last 45 minutes
// before the expiry read "IV: expiring". 12:07 "dont we need declining iv ?": green only when the level FALLS past its band (skew not rising),
// red when it rises past it (skew not falling), flat = grey, for both waves. AFTER THE INDEPENDENT REVIEW (REVIEW-232): the strikes nearest the futures AT THE EXTREME are read again
// now (fixed strikes - the moving strip mostly measured price sliding along the skew), each strike's IV = its call's and put's averaged, quotes
// out of price order dropped, the colour against each measure's own noise (max(0.3 points, 2.5 x its median one-minute change)). 64 pullbacks
// on 12-21: backs the trade 19 of 37 held, the rest 7 of 14 (z 0.09) - no edge yet; the "?" stays. Line 0 = the verdict ("PS Not Reinforced").
// was VERSION "1.3.0";   // (1.3.0, 2026-12-21 Rassul 09:41 "go and fix", 10:00 "check online and see if you are doing things correctly and once
// confirmed build and finish this"; the data review REVIEW-DATA.md) IV AT THE MONEY (VIX-style, the two strikes around the futures) with a grey "data h:mm" /
// "jump h:mm" when a scheduled release or a one-minute step on every near strike made the move; the flow lines read BANDS (up wave: puts from
// PS down one expected move, out-of-the-money calls up one expected move; mirror for a down wave) with the FUTURES the dealers trade to hedge
// them (Black-76 delta at the print's minute - SpotGamma HIRO's idea); line 4 the net and its share of the futures traded; "0DTE" on Ready.
// was VERSION "1.2.0";   // (1.2.0, 2026-12-21 07:57 CT Rassul "fix the numbers and show updated mockup") the lines show the
// contracts ("Puts sold 12 v 0"), a verdict needs 3+ separate prints on the leading side, "est." on the Ready line (bought / sold is worked
// out from the quotes); IV: a move must also beat the strike's own minute-to-minute noise, and "IV: quotes lagging" (grey) when the option's
// midpoint moved under 60% of what a reprice at the starting IV says (stale quotes make IV look like it fell / rose); the reader 1.4.0 marks
// packages, wide markets and odd prints unknown. After the independent review (REVIEW-220): the full reprice (delta x move false-fired in
// big 0DTE waves), the smaller of the start / now vega for the tick floor (a put of a few ticks read as "IV rising"), the noise over the
// last 60 minutes at 2.5x, ties read "even", one print over 2/3 of the leading side reads "block" (grey), lines of at most 32 characters.
// was VERSION "1.1.0";   // was "1.0.0" (the plugin counted sold / bought from its own snapshot reads)
static const double MIN_SIDED = 10;            // sided contracts (sold + bought) before a verdict
static const double MIN_PRINTS = 3;            // (1.2.0) separate prints on the leading side before a verdict (one block is not a crowd)
static const size_t MAX_LINE = 32;             // (1.2.0) longer: the pace / prints word goes and the counts stay (the host still measures the pixels
                                               // and drops the " \xB7 word" part, never joining "340 1 print")
static const double BLOCK_SHARE = 2.0 / 3.0;  // (1.2.0) one print over 2/3 of the leading side = one block: grey
static const int NEAR_N = 3;                   // strikes near the money in line 3
static const int STRIP_N = 7;                  // (1.4.0) fear level: the 7 strikes nearest the futures with a usable IV ...
static const int STRIP_MIN = 5;                // ... at least 5 of them
static const double SKEW_X = 0.005;            // (1.4.0) skew: IV at the futures - 0.5% minus IV at + 0.5% (GC ~18 pts, ES ~37)
static const int SKEW_REACH = 8;               // ... each side interpolated between the nearest strikes with an IV, at most 8 strikes out
static const double FEAR_FLAT = 0.003;         // (1.4.0) a change of 0.3 vol points or less = flat (the 12-21 test setting) - the floor of the band:
static const double FEAR_NOISE_K = 2.5;        // (1.4.0, REVIEW-232) ... the band = max(0.3 points, 2.5 x the median one-minute change of the measure
static const long long FEAR_NOISE_WIN = 30;    // ... over the last 30 minutes of the window) - 0.3 sat inside the one-minute noise on CL / NG / GC / HG
static const long long MID_STALE_MIN = 30;     // (1.4.0) a strike whose midpoints have not changed for 30 minutes is not used
static const double FEAR_MIN_TICKS = 5;        // (1.4.0) ... nor one whose option is worth under 5 option ticks over its intrinsic value (half a
                                               // tick of rounding = 10%+ of the price: its IV is noise - the far 0DTE strikes, most of 6E's)
static const long long EXT_WIN_MIN = 3;        // (1.4.0) the fear start = the minute of the futures' high (up wave) / low in the extreme bar's
                                               // last 3 minutes (the bar time is its END; a 3-minute bar = those minutes)
static const long long IV_EXPIRING_S = 45 * 60;   // (1.4.0) the last 45 minutes before the expiry: 0DTE IV is not readable
static const long long PACE_BASE_MIN = 60;     // (1.4.0, Rassul 11:50 "go to the ratio (eg heavy 3.2x)") the size: the leading side's contracts per minute
static const double PACE_BASE_CNT = 10;        // since the extreme against the 60 minutes before it on the same band (10+ contracts there, else no size)
static const long long FEAR_SQRT_CAP = 16;      // (1.4.0, REVIEW-233 M2) the band grows with the window: x sqrt(minutes), at most x 4 (16 minutes)
static const long long PACE_MIN_MIN = 3;        // (1.4.0, REVIEW-233 m3) no size word in the first 3 minutes (10 contracts in minute 1 read 60x)
static const double LEAD_MIN = 10;              // (1.4.0, REVIEW-233 M5) a line is coloured only when its leading side has 10+ contracts (GC 9 bought
                                                // turned the verdict)
static const long long TEST_REF_MIN = 180;      // (1.4.0, REVIEW-233 S1) the CR / PS test's size: against the pace of ANY strike while the futures were
static const double TEST_REF_SLOTS = 30;        // within reach of it over the 3 hours before (30+ strike-minutes, 10+ contracts) - a strike always trades
                                                // 3-5x more when price sits on it, so the hour-before pace of the same strike read "Heavy" on a plain arrival
static const long long TEST_FROM_MIN = 60;      // (1.4.0, Rassul 12:49 / 12:55) the CR / PS test looks back this far before the extreme for the
                                                // first minute the futures came within reach of the test strike
// (1.4.0, review S1 / F9) NET_TONE_SHARE (2%) removed: the net line stays grey until the nightly study calibrates a share per market
static const double EM_STEPS = 10;             // (1.3.0) no expected move from MenthorQ: the bands reach 10 strike steps
static const int WORD_MIN_MIN = 10;            // minutes since the extreme before Building / Steady / Fading
static const double BUILD_PACE = 1.2, FADE_PACE = 0.8, BUILD_SHARE = 0.6;
static const double TONE_RATIO = 1.5;          // (1.1.0) under 1.5x (the leading side under 60%) the line is grey
static const long long FRESH_FILE_S = 60;      // (1.1.0) a stream file not written for this long is not even opened (unless none is fresh)
static const size_t MAX_FRESH = 6;             // (1.1.0) fresh stream files parsed per pass
static const size_t FLOW_CHUNK = 512u << 10;   // (1.2.0 review) bytes of the flow file read per pass: a whole day (~2-3 MB) in 4-6 passes, never 50-70 ms at once on IRT's thread (was 4 MB)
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
    else if (prod == "CL") { sod = 13 * 3600 + 30 * 60; (void)(pat("ML", "", 1) || pat("NL", "", 2) || pat("WL", "", 3) || pat("LO", "", 5)); }   // (1.4.1) NL = Tuesday
    else if (prod == "NG") { sod = 13 * 3600 + 30 * 60; (void)(pat("HN", "", 1) || pat("IN", "", 2) || pat("JN", "", 3) || pat("LN", "", 5)); }   // (1.4.1) IN = Tuesday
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
struct Cnt { double sold = 0, bought = 0, unk = 0, nS = 0, nB = 0, maxS = 0, maxB = 0; };   // (1.2.0) nS / nB = the number of prints (T lines), maxS / maxB = the biggest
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
    size_t tLines = 0, fLines = 0, mLines = 0, vLines = 0, bad = 0; double sold = 0, bought = 0, unk = 0;
    // (1.3.0) IV caches for completed minutes (the read runs every second): (minute, strike) -> [IV, vega]; minute -> the at-the-money [IV, vega]
    mutable long long cacheExp = 0; mutable std::map<std::pair<long long, long long>, std::array<double, 3> > ivC; mutable std::map<long long, std::array<double, 2> > atmC;
    mutable std::map<std::pair<long long, long long>, double> ivF;   // (1.4.0) (minute, strike) -> the fear IV (call / put averaged, checked)
    mutable double ivFTick = -1;                                       // (1.4.0, REVIEW-232) the option tick ivF was made with (another tick: made again)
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
            if (f[5] == "S") { c.sold += n; c.nS += 1; c.maxS = std::max(c.maxS, n); F.sold += n; } else if (f[5] == "B") { c.bought += n; c.nB += 1; c.maxB = std::max(c.maxB, n); F.bought += n; } else { c.unk += n; F.unk += n; }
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
        if (f[0] == "V") { ++F.vLines; continue; }   // (1.4.0) Rithmic's own IV / call delta (reader 1.4.0): recorded for checking, not read yet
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
struct Read { bool ready = false; std::string status; Line verdict, iv, key, near, net; long long expiry = 0; std::string expiryWhy;
              int dte = -1; double netFut = NaN(), netShare = NaN();
              double lvlS = NaN(), lvlN = NaN(), skS = NaN(), skN = NaN(), bandL = NaN(), bandS = NaN(), keyFut = NaN(), nearFut = NaN(), keyPace = NaN(), nearPace = NaN(); int fearK = 0; long long fearS = 0, fearN = 0, relAt = 0;
              Line test; double testK = NaN(), testPace = NaN(); long long testFrom = 0; int testMin = 0; };   // (1.4.0) the CR / PS test (testLine)   // relAt: a release inside the IV window (status only)   // (1.4.0) line 1's numbers and minutes   // (1.3.0) net = line 4, the dealers' futures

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
        for (long long k : ks) { auto jt = it->second.find(k); if (jt == it->second.end()) continue; const Cnt& c = jt->second[(size_t)sd]; t.sold += c.sold; t.bought += c.bought; t.unk += c.unk; t.nS += c.nS; t.nB += c.nB; t.maxS = std::max(t.maxS, c.maxS); t.maxB = std::max(t.maxB, c.maxB); }
    return t;
}
// "Puts sold 3.0x � Building ?" for side sd (0 calls, 1 puts) over ks since minute m0 (now minute mNow); soldTone = the tone when sold leads
inline Line flowLine(const Flow& F, const std::vector<long long>& ks, int sd, long long m0, long long mNow, int soldTone)
{
    Line L; const char* who = sd == 0 ? "Calls" : "Puts";
    if (ks.empty()) { L.text = std::string(who) + ": no strike"; return L; }
    const Cnt t = sumOf(F, ks, sd, m0, mNow); const double sided = t.sold + t.bought;
    if (sided < MIN_SIDED) { L.text = std::string(who) + ": " + amount(sided + t.unk) + " traded ?"; return L; }
    if (t.sold == t.bought) {   // (1.2.0) a tie is not "sold": "Puts even 7 v 7 ?" grey
        L.text = std::string(who) + " even " + amount(t.sold) + " v " + amount(t.bought) + " ?"; return L; }
    const bool sold = t.sold > t.bought; const double lead = sold ? t.sold : t.bought, lag = sold ? t.bought : t.sold;
    const double ratio = lag > 0 ? lead / lag : 1e9, prints = sold ? t.nS : t.nB, biggest = sold ? t.maxS : t.maxB;
    const std::string base = std::string(who) + (sold ? " sold " : " bought ") + amount(lead) + " v " + amount(lag);   // (1.2.0) the contracts
    if (prints < MIN_PRINTS) {   // (1.2.0) one or two blocks are not a crowd: grey, with how many prints
        char b[32]; std::snprintf(b, sizeof b, " \xB7 %d print%s ?", (int)prints, prints == 1 ? "" : "s"); L.text = base + b;
        if (L.text.size() > MAX_LINE) L.text = base + " ?";
        return L; }
    if (biggest > BLOCK_SHARE * lead) {   // (1.2.0) one block plus a few 1-lots is still one trader: grey
        L.text = base + " \xB7 block ?"; if (L.text.size() > MAX_LINE) L.text = base + " ?"; return L; }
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
    L.text = base + (word.empty() ? "" : " \xB7 " + word) + " ?";   // (1.2.0) "Puts sold 12 v 3 \xB7 Building ?" (was "Puts sold 4.0x ...")
    if (L.text.size() > MAX_LINE) L.text = base + " ?";   // (1.2.0) big counts: the pace word goes first, the counts stay
    L.tone = ratio >= TONE_RATIO && lead >= LEAD_MIN ? (sold ? soldTone : -soldTone) : 0;   // (REVIEW-233 M5) 10+ on the leading side   // (1.1.0) a near split stays grey
    return L;
}

// the IV of strike key kk at minute mi (the out-of-the-money side; its quote missing: the other side, same IV by parity), NaN when missing
inline double ivAt(const Flow& F, long long mi, long long kk, long long expiry, double* vega = nullptr, double* price = nullptr, double* tval = nullptr)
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
    if (fin(v) && tval) *tval = (*q)[side ? 0 : 1] - std::max(0.0, side ? fm - K : K - fm);   // (1.4.0) the price over the intrinsic value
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
// ---- (1.3.0) the read's measures: IV at the money, the dealers' futures per print band -----------------------------------------------
// the IV of strike kk at minute m, cached for minutes before the newest futures minute (their lines are complete; the newest may still be
// arriving in the next chunk)
inline double ivCached(const Flow& F, long long m, long long kk, long long expiry, long long lastF, double* vega = nullptr, double* tval = nullptr)
{
    if (F.cacheExp != expiry) { F.ivC.clear(); F.atmC.clear(); F.ivF.clear(); F.cacheExp = expiry; }
    const std::pair<long long, long long> key(m, kk);
    if (m < lastF) { auto it = F.ivC.find(key); if (it != F.ivC.end()) { if (vega) *vega = it->second[1]; if (tval) *tval = it->second[2]; return it->second[0]; } }
    double vg = NaN(), tv = NaN(); const double v = ivAt(F, m, kk, expiry, &vg, nullptr, &tv);
    if (m < lastF) { while (F.ivC.size() >= 30000) F.ivC.erase(F.ivC.begin()); F.ivC[key] = { { v, vg, tv } }; }   // (review M2) ~30k, the oldest minutes go
    if (vega) *vega = vg;
    if (tval) *tval = tv;
    return v;
}
// the strikes with a midpoint at minute m nearest the futures fm: up to n at / below and n above (price order)
inline std::vector<long long> nearStrikes(const Flow& F, long long m, double fm, int n)
{
    std::vector<long long> lo, hi; const long long fk = skey(fm);
    auto it = F.mid.upper_bound(fk);
    for (auto jt = it; jt != F.mid.begin() && (int)lo.size() < n;) { --jt; if (midAt(F, jt->first, m)) lo.push_back(jt->first); }
    for (auto jt = it; jt != F.mid.end() && (int)hi.size() < n; ++jt) if (midAt(F, jt->first, m)) hi.push_back(jt->first);
    std::vector<long long> out(lo.rbegin(), lo.rend()); out.insert(out.end(), hi.begin(), hi.end()); return out;
}
// at-the-money IV at minute m: the two strikes around the futures, weighted by distance (each on its out-of-the-money side) - the VIX-style
// "fear" level that moves with the futures (a single strike's IV also slides along the skew as price comes to it)
inline double atmIv(const Flow& F, long long m, long long expiry, long long lastF, double* vega = nullptr)
{
    auto ft = F.fmid.find(m); if (ft == F.fmid.end()) return NaN();
    if (F.cacheExp != expiry) { F.ivC.clear(); F.atmC.clear(); F.ivF.clear(); F.cacheExp = expiry; }
    if (m < lastF) { auto it = F.atmC.find(m); if (it != F.atmC.end()) { if (vega) *vega = it->second[1]; return it->second[0]; } }
    const double fm = ft->second; const std::vector<long long> ks = nearStrikes(F, m, fm, 1);
    double v = NaN(), vg = NaN();
    if (ks.size() == 2) {
        double g1 = NaN(), g2 = NaN(); const double v1 = ivCached(F, m, ks[0], expiry, lastF, &g1), v2 = ivCached(F, m, ks[1], expiry, lastF, &g2);
        const double k1 = (double)ks[0] / 10000.0, k2 = (double)ks[1] / 10000.0, w = k2 > k1 ? std::min(1.0, std::max(0.0, (fm - k1) / (k2 - k1))) : 0.5;
        if (fin(v1) && fin(v2)) { v = v1 * (1 - w) + v2 * w; vg = fin(g1) && fin(g2) ? g1 * (1 - w) + g2 * w : (fin(g1) ? g1 : g2); }
        else if (fin(v1)) { v = v1; vg = g1; } else if (fin(v2)) { v = v2; vg = g2; }
    } else if (ks.size() == 1) v = ivCached(F, m, ks[0], expiry, lastF, &vg);
    if (m < lastF && F.atmC.size() < 5000) F.atmC[m] = { { v, vg } };
    if (vega) *vega = vg;
    return v;
}
// ---- (1.4.0) fear: the IV level and the skew at minute m -------------------------------------------------------------------------
// the minute strike kk's midpoints last changed at or before minute mi (-1 = none)
inline long long midMinute(const Flow& F, long long kk, long long mi)
{
    auto it = F.mid.find(kk); if (it == F.mid.end()) return -1;
    auto jt = it->second.upper_bound(mi); if (jt == it->second.begin()) return -1; --jt; return jt->first;
}
// (1.4.0, REVIEW-232 S2 / S3) FEAR ON FIXED STRIKES: the strikes nearest the futures at the start are read again now - a strip that follows
// the futures mostly measured price sliding along the skew (NQ -5 points per 1% move), not repricing; each strike's IV = the call's and the
// put's averaged when both are usable (they differed by 5 points on NG, 1.2 on CL: one side alone jumped the level when the futures crossed
// the strike); a side is usable when its quote changed in the last MID_STALE_MIN minutes, it is worth FEAR_MIN_TICKS+ option ticks over its
// intrinsic value and it is in price order with its neighbours (a call no dearer than the call one strike lower, no cheaper than the one
// higher; puts mirrored - CL 00:37: a call above the lower strike's read IV 58.7).
inline double sideIv(const Flow& F, long long m, long long kk, bool call, double fm, double T, double tick)
{
    const std::array<double, 2>* q = midAt(F, kk, m); if (!q) return NaN();
    const int sd = call ? 0 : 1; const double px = (*q)[(size_t)sd], K = (double)kk / 10000.0;
    if (!fin(px) || !(px > 0)) return NaN();
    if (fin(tick) && tick > 0 && !(px - std::max(0.0, call ? fm - K : K - fm) >= FEAR_MIN_TICKS * tick - 1e-12)) return NaN();
    auto it = F.mid.find(kk); if (it == F.mid.end()) return NaN();
    auto nb = [&](std::map<long long, std::map<long long, std::array<double, 2> > >::const_iterator j, double* v) {
        const std::array<double, 2>* a = midAt(F, j->first, m); const long long t = midMinute(F, j->first, m);
        if (!a || t < 0 || m - t > MID_STALE_MIN || !fin((*a)[(size_t)sd])) return false;
        *v = (*a)[(size_t)sd]; return true; };
    double v = 0;
    if (it != F.mid.begin() && nb(std::prev(it), &v) && (call ? px > v + 1e-12 : px < v - 1e-12)) return NaN();   // the strike below
    auto hi = std::next(it); if (hi != F.mid.end() && nb(hi, &v) && (call ? px < v - 1e-12 : px > v + 1e-12)) return NaN();   // the strike above
    return impliedVol(fm, K, T, px, call);
}
inline double ivFear(const Flow& F, long long m, long long kk, long long expiry, long long lastF, double tick)
{
    if (F.cacheExp != expiry) { F.ivC.clear(); F.atmC.clear(); F.ivF.clear(); F.cacheExp = expiry; }
    if (!(F.ivFTick == tick) && !(std::isnan(F.ivFTick) && std::isnan(tick))) { F.ivF.clear(); F.ivFTick = tick; }
    const std::pair<long long, long long> key(m, kk);
    if (m < lastF) { auto it = F.ivF.find(key); if (it != F.ivF.end()) return it->second; }
    double v = NaN(); const long long t = midMinute(F, kk, m); auto ft = F.fmid.find(m);
    if (t >= 0 && m - t <= MID_STALE_MIN && ft != F.fmid.end()) {
        const double T = (double)(expiry - m * 60) / (365.0 * 86400.0);
        if (T > 600.0 / (365.0 * 86400.0)) { const double a = sideIv(F, m, kk, true, ft->second, T, tick), b = sideIv(F, m, kk, false, ft->second, T, tick);
            v = fin(a) && fin(b) ? 0.5 * (a + b) : (fin(a) ? a : b); } }
    if (m < lastF) { while (F.ivF.size() >= 30000) F.ivF.erase(F.ivF.begin()); F.ivF[key] = v; }   // (review M2) bounded, the oldest go
    return v;
}
// the fear IV at price x: straight line between the nearest strikes with one (at most SKEW_REACH strikes each side)
inline double ivFearAt(const Flow& F, long long m, double x, long long expiry, long long lastF, double tick)
{
    const long long xk = skey(x); long long ka = 0, kb = 0; double va = NaN(), vb = NaN(); int n = 0;
    auto it = F.mid.upper_bound(xk);
    for (auto jt = it; jt != F.mid.begin() && n < SKEW_REACH;) { --jt; ++n; const double v = ivFear(F, m, jt->first, expiry, lastF, tick); if (fin(v)) { ka = jt->first; va = v; break; } }
    if (!fin(va)) return NaN();
    if (ka == xk) return va;
    n = 0;
    for (auto jt = it; jt != F.mid.end() && n < SKEW_REACH; ++jt) { ++n; const double v = ivFear(F, m, jt->first, expiry, lastF, tick); if (fin(v)) { kb = jt->first; vb = v; break; } }
    if (!fin(vb) || kb <= ka) return NaN();
    return va + (vb - va) * (double)(xk - ka) / (double)(kb - ka);
}
inline double median(std::vector<double> v)
{
    if (v.empty()) return NaN();
    const size_t h = v.size() / 2; std::nth_element(v.begin(), v.begin() + (long)h, v.end());
    if (v.size() % 2) return v[h];
    const double a = v[h]; return 0.5 * (a + *std::max_element(v.begin(), v.begin() + (long)h));
}
// the start's strikes: the STRIP_N nearest the futures at minute ms with a fear IV (empty under STRIP_MIN)
inline std::vector<long long> fearStrikes(const Flow& F, long long ms, long long expiry, long long lastF, double tick)
{
    std::vector<long long> out; auto ft = F.fmid.find(ms); if (ft == F.fmid.end()) return out;
    std::vector<std::pair<double, long long> > got;
    for (long long k : nearStrikes(F, ms, ft->second, STRIP_N)) if (fin(ivFear(F, ms, k, expiry, lastF, tick))) got.push_back(std::make_pair(std::fabs((double)k / 10000.0 - ft->second), k));
    std::sort(got.begin(), got.end());
    if ((int)got.size() < STRIP_MIN) return out;
    for (size_t i = 0; i < got.size() && (int)i < STRIP_N; ++i) out.push_back(got[i].second);
    return out;
}
// minute m against the start ms on the start's strikes: *lS / *lM = the median IV then / now (strikes with an IV at both, STRIP_MIN+);
// *dl = the median of the strikes' own changes; the skew at the start's fixed prices (futures then -/+ SKEW_X): *sS, *dsk
inline bool fearChange(const Flow& F, const std::vector<long long>& ks, long long ms, long long m, long long expiry, long long lastF, double tick,
                       double* lS, double* lM, double* dl, double* sS, double* dsk)
{
    *lS = *lM = *dl = *sS = *dsk = NaN();
    auto ft = F.fmid.find(ms); if (ft == F.fmid.end() || F.fmid.find(m) == F.fmid.end()) return false;
    std::vector<double> a, b, d;
    for (long long k : ks) { const double x = ivFear(F, ms, k, expiry, lastF, tick), y = ivFear(F, m, k, expiry, lastF, tick); if (fin(x) && fin(y)) { a.push_back(x); b.push_back(y); d.push_back(y - x); } }
    if ((int)d.size() < STRIP_MIN) return false;
    *lS = median(a); *lM = median(b); *dl = median(d);
    const double xl = ft->second * (1 - SKEW_X), xh = ft->second * (1 + SKEW_X);
    const double s0 = ivFearAt(F, ms, xl, expiry, lastF, tick) - ivFearAt(F, ms, xh, expiry, lastF, tick), s1 = ivFearAt(F, m, xl, expiry, lastF, tick) - ivFearAt(F, m, xh, expiry, lastF, tick);
    if (fin(s0) && fin(s1)) { *sS = s0; *dsk = s1 - s0; }
    return true;
}
// "28.9" (a level of 100 or more: "134")
inline std::string fmtIv(double pts) { char b[32]; std::snprintf(b, sizeof b, std::fabs(pts) >= 99.95 ? "%.0f" : "%.1f", pts); return b; }
// line 1: dir +1 up wave / -1 down wave; lS = the level at the start, dl its change, sS / dsk the skew and its change (vol: 0.289 = 28.9
// points); bL / bS = the flat bands (FEAR_FLAT, or the measure's own noise when bigger)
inline Line fearLine(int dir, double lS, double dl, double sS, double dsk, double bL = FEAR_FLAT, double bS = FEAR_FLAT)
{
    Line L;
    const bool skOk = fin(sS) && fin(dsk);
    const std::string sk = skOk ? fmtIv(100 * sS) + ">" + fmtIv(100 * (sS + dsk)) : std::string("-");
    L.text = "IV " + fmtIv(100 * lS) + ">" + fmtIv(100 * (lS + dl)) + " \xB7 skew " + sk + " ?";
    if (L.text.size() > MAX_LINE) L.text = "IV " + fmtIv(100 * lS) + ">" + fmtIv(100 * (lS + dl)) + " \xB7 sk " + sk + " ?";
    if (!skOk || !fin(dl)) return L;   // both measures needed for a colour
    if (!(bL >= FEAR_FLAT)) bL = FEAR_FLAT;
    if (!(bS >= FEAR_FLAT)) bS = FEAR_FLAT;
    // (1.4.0, Rassul 12:07 "dont we need declining iv ?") green = fear DECLINING: the level falls past its band and the skew does not rise past
    // its band; red = fear rising: the level rises past its band and the skew does not fall past its; flat or mixed = grey. The colour is the
    // market's (green bullish, red bearish) for either wave: the verdict counts green for a buy, red for a sell.
    (void)dir;
    if (dl < -bL && dsk <= bS) L.tone = 1; else if (dl > bL && dsk >= -bS) L.tone = -1;
    return L;
}
// Black-76 delta (call 0..1, put -1..0)
inline double b76delta(double Fp, double K, double T, double s, bool call)
{
    if (!(Fp > 0) || !(K > 0) || !(T > 0) || !(s > 0)) return NaN();
    const double d1 = (std::log(Fp / K) + 0.5 * s * s * T) / (s * std::sqrt(T)); return call ? ncdf(d1) : ncdf(d1) - 1.0;
}
// one band of prints since the extreme: the counts and the dealers' futures (customers buy calls / sell puts -> dealers buy futures)
struct Band { Cnt c; double fut = 0; bool futOk = false; };
// inBand(minute futures, strike key) decides the membership at the print's minute (sd 0 calls, 1 puts)
inline Band bandOf(const Flow& F, int sd, long long m0, long long mNow, long long expiry, long long lastF,
                   const std::function<bool(double, long long)>& inBand, double fmNow = NaN())
{
    Band b; int priced = 0, unpriced = 0;
    for (auto it = F.m.lower_bound(m0); it != F.m.end() && it->first <= mNow; ++it) {
        auto ft = F.fmid.upper_bound(it->first); double fm = NaN(); long long fmMin = 0;
        if (ft != F.fmid.begin()) { --ft; fm = ft->second; fmMin = ft->first; }   // the futures of the print's minute (or the last before it)
        if (!fin(fm)) fm = fmNow;                                                   // no futures line yet: the board's futures now (counted, not priced)
        if (!fin(fm)) continue;
        for (const auto& kv : it->second) {
            const Cnt& c = kv.second[(size_t)sd]; if (c.sold + c.bought + c.unk <= 0 || !inBand(fm, kv.first)) continue;
            b.c.sold += c.sold; b.c.bought += c.bought; b.c.unk += c.unk; b.c.nS += c.nS; b.c.nB += c.nB;
            b.c.maxS = std::max(b.c.maxS, c.maxS); b.c.maxB = std::max(b.c.maxB, c.maxB);
            if (c.sold + c.bought <= 0) continue;
            const double T = (double)(expiry - it->first * 60) / (365.0 * 86400.0), s = fmMin > 0 ? atmIv(F, fmMin, expiry, lastF) : NaN();
            const double d = b76delta(fm, (double)kv.first / 10000.0, T, s, sd == 0);
            if (!fin(d)) { ++unpriced; continue; }
            b.fut += (sd == 0 ? 1.0 : -1.0) * (c.bought - c.sold) * std::fabs(d); ++priced;
        }
    }
    b.futOk = priced > 0 && unpriced <= priced;
    return b;
}
inline std::string signedNum(double x) { char b[24]; const long long r = std::llround(x); std::snprintf(b, sizeof b, "%s%lld", r > 0 ? "+" : "", r); return b; }
// "Puts sold 158 v 2 \xB7 +22 fut ?" from a band (sd 0 calls, 1 puts; soldTone = the tone when sold leads)
// (1.4.0, Rassul 11:50 "go to the ratio (eg heavy 3.2x)") the size word of a pace ratio: Light under 1.5x, Mod 1.5-3x, Heavy 3-4x, V.Heavy 4x+
inline std::string sizeWord(double x) { return x < 1.5 ? "Light" : x < 3 ? "Mod" : x < 4 ? "Heavy" : "V.Heavy"; }
inline std::string ratioText(double x) { char b[24]; std::snprintf(b, sizeof b, x >= 9.95 ? "%.0fx" : "%.1fx", x); return b; }
// "Puts sold 157 \xB7 V.Heavy 27x ?" from a band (sd 0 calls, 1 puts; soldTone = the tone when sold leads); pace = the leading side's pace against
// the hour before the extreme (NaN: "Puts sold 157 v 15 ?"); the dealers' futures go to the status file (the line fits 190 px without them)
inline Line bandLine(const Band& B, int sd, int soldTone, double paceSold = NaN(), double paceBought = NaN())
{
    Line L; const char* who = sd == 0 ? "Calls" : "Puts"; const Cnt& t = B.c; const double sided = t.sold + t.bought;
    if (sided < MIN_SIDED) { L.text = std::string(who) + ": " + amount(sided + t.unk) + " traded ?"; return L; }
    if (t.sold == t.bought) { L.text = std::string(who) + " even " + amount(t.sold) + " v " + amount(t.bought) + " ?"; return L; }
    const bool sold = t.sold > t.bought; const double lead = sold ? t.sold : t.bought, lag = sold ? t.bought : t.sold;
    const double ratio = lag > 0 ? lead / lag : 1e9, prints = sold ? t.nS : t.nB, biggest = sold ? t.maxS : t.maxB;
    const std::string head = std::string(who) + (sold ? " sold " : " bought ") + amount(lead), base = head + " v " + amount(lag);
    auto fit = [&](const std::string& tail) { std::string s = base + tail + " ?"; if (s.size() > MAX_LINE) s = head + tail + " ?"; if (s.size() > MAX_LINE) s = base + " ?"; return s; };
    if (prints < MIN_PRINTS) { char b[32]; std::snprintf(b, sizeof b, " \xB7 %d print%s", (int)prints, prints == 1 ? "" : "s"); L.text = fit(b); return L; }
    if (biggest > BLOCK_SHARE * lead) { L.text = fit(" \xB7 block"); return L; }
    const double pace = sold ? paceSold : paceBought;
    if (fin(pace) && pace > 0) { L.text = head + " \xB7 " + sizeWord(pace) + " " + ratioText(pace) + " ?"; if (L.text.size() > MAX_LINE) L.text = head + " \xB7 " + ratioText(pace) + " ?"; }
    else L.text = base + " ?";
    L.tone = ratio >= TONE_RATIO && lead >= LEAD_MIN ? (sold ? soldTone : -soldTone) : 0;   // (REVIEW-233 M5) 10+ on the leading side
    // (1.4.0, review F1) the count and the dealers' futures must agree: far out-of-the-money prints can lead the count while near-money ones
    // lead the delta ("Calls bought 15 v 8 \xB7 -1 fut" was green) - then grey
    if (L.tone != 0 && B.futOk) { const long long f = std::llround(B.fut); if ((L.tone > 0 && f < 0) || (L.tone < 0 && f > 0)) L.tone = 0; }
    return L;
}
// (1.4.0, Rassul 2026-12-21 12:49 "when price was going to this level , it was tagging CR and i think there was call writing there at the
// time", 12:55 "yes") the CR test (up wave) / PS test (down wave): the options AT the level price is testing at the top (bottom) of the wave,
// counted only in the minutes the futures were within reach of it. Up wave, calls at the CR strike: sold at / below the bid = writers
// capping it (red - the rally may stop there: take profit); bought at / above the ask = it may break (green). Down wave, puts at the PS
// strike: sold = the floor holds (green), bought = it may break (red). "CR 3650 sold 40 \xB7 Heavy 3.2x ?"; the size = the strike's sided
// contracts per in-reach minute against ANY strike's per in-reach minute over the 3 hours before (REVIEW-233 S1). No minute within
// reach: no line. K = the board's strike (OptLeftLogic Out::test via nearestStrike), reach = TEST_REACH_ATR x ATR in the board's prices.
inline std::string kText(double k) { char b[24]; std::snprintf(b, sizeof b, "%.4f", k); std::string t = b; while (!t.empty() && t.back() == '0') t.pop_back(); if (!t.empty() && t.back() == '.') t.pop_back(); return t; }
inline Line testLine(const Flow& F, int dir, double K, double reach, long long mFrom, long long mNow, long long expiry, long long lastF,
                     double fmNow, long long* firstIn = nullptr, int* inMin = nullptr, double* paceOut = nullptr,
                     const std::vector<long long>* strikes = nullptr, bool isBadge = true)
{
    Line L; if (firstIn) *firstIn = 0; if (inMin) *inMin = 0; if (paceOut) *paceOut = NaN();
    if (dir == 0 || !fin(K) || !(K > 0) || !fin(reach) || !(reach > 0) || mNow < mFrom) return L;
    const long long kk = skey(K); long long m1 = 0; int n = 0;
    for (auto it = F.fmid.lower_bound(mFrom); it != F.fmid.end() && it->first <= mNow; ++it)
        if (std::fabs(it->second - K) <= reach + 1e-9) { if (!m1) m1 = it->first; ++n; }
    if (!m1) return L;
    if (firstIn) *firstIn = m1;
    if (inMin) *inMin = n;
    const int sd = dir > 0 ? 0 : 1;
    const Band b = bandOf(F, sd, m1, mNow, expiry, lastF, [&](double fm, long long k) { return k == kk && std::fabs(fm - K) <= reach + 1e-9; }, fmNow);
    // (REVIEW-233 S1) the reference: ANY board strike while the futures were within reach of it, minute by minute, over the TEST_REF_MIN
    // minutes before m1 - contracts per strike-minute in reach. A plain arrival then reads about 1x (the hour-before pace of the same strike,
    // mostly out of reach, read ES "Heavy 3.4x" at the median arrival)
    double slots = 0;
    if (strikes) for (auto it = F.fmid.lower_bound(m1 - TEST_REF_MIN); it != F.fmid.end() && it->first < m1; ++it)
        for (long long k : *strikes) if (std::fabs((double)k / 10000.0 - it->second) <= reach + 1e-9) slots += 1;
    const Band z = bandOf(F, sd, m1 - TEST_REF_MIN, m1 - 1, expiry, lastF, [&](double fm, long long k) { return std::fabs((double)k / 10000.0 - fm) <= reach + 1e-9; }, fmNow);
    auto pace = [&](double now, double ref) { return ref >= PACE_BASE_CNT && slots >= TEST_REF_SLOTS && n >= PACE_MIN_MIN ? (now / (double)n) / (ref / slots) : NaN(); };
    // the size = the strike's whole sided activity (sold + bought) against the reference's: taking the leading side against its own reference
    // picked the bigger of two noisy ratios (ES null median 2.3x); total activity: ES 1.4x, GC 1.2x on the 12-21 arrivals (REVIEW-233 S1 probe)
    const double pT = pace(b.c.sold + b.c.bought, z.c.sold + z.c.bought), pS = pT, pB = pT;
    if (paceOut) *paceOut = pT;
    L = bandLine(b, sd, dir > 0 ? -1 : 1, pS, pB);
    // "Calls sold 40 \xB7 Heavy 3.2x ?" -> "CR 3650 sold 40 \xB7 Heavy 3.2x ?" ("Calls: 6 traded ?" -> "CR 3650 6 traded ?" reads badly:
    // "CR 3650: 6 traded ?")
    const std::string who = sd == 0 ? "Calls" : "Puts", tag = std::string(isBadge ? (dir > 0 ? "CR " : "PS ") : (dir > 0 ? "Top " : "Low ")) + kText(K) + " ";   // (REVIEW-233 M3)
    std::string t = L.text;
    if (t.compare(0, who.size() + 2, who + ": ") == 0) t = tag.substr(0, tag.size() - 1) + ": " + t.substr(who.size() + 2);
    else if (t.compare(0, who.size() + 1, who + " ") == 0) t = tag + t.substr(who.size() + 1);
    if (t.size() > MAX_LINE) {   // too long: the size word goes ("CR 28150 bought 1.2k \xB7 3.2x ?"), then the pace
        for (const char* w : { "V.Heavy ", "Heavy ", "Mod ", "Light " }) { const size_t q = t.find(w); if (q != std::string::npos) { t.erase(q, std::strlen(w)); break; } }
        if (t.size() > MAX_LINE) { const size_t q = t.rfind(" \xB7 "); if (q != std::string::npos && q > tag.size()) t = t.substr(0, q) + " ?"; } }
    L.text = t;
    return L;
}
// the scheduled releases of the market (CT keys) from lsFlexLevels\LRA-Calendar-ALL.csv: "EV,<YYYY-MM-DD>,<HH:MM>,<name>,<H|M>,<MKT>"
inline std::vector<long long> calendarEvents(const std::string& text, const std::string& mkt)
{
    std::vector<long long> out; size_t i = 0;
    while (i < text.size() && out.size() < 2000) {
        size_t j = text.find('\n', i); if (j == std::string::npos) j = text.size();
        std::string ln = text.substr(i, j - i); if (!ln.empty() && ln.back() == '\r') ln.pop_back(); i = j + 1;
        const std::vector<std::string> f = split(ln, ',');
        if (f.size() < 6 || f[0] != "EV" || f[5] != mkt) continue;
        const long long k = timeKey(f[1] + " " + f[2] + ":00"); if (k > 0) out.push_back(k);
    }
    std::sort(out.begin(), out.end()); return out;
}
// (1.4.0, Rassul 2026-12-21 11:24 "where is the verdict", 11:38 "update to PS Not Reinforced") the verdict over lines 1-3: up wave "PS
// Reinforced 3/3 ?" (green) when fear, the puts and the calls all back the buy, "PS Not Reinforced ?" (red) when any line is against it,
// "PS Partly n/3 ?" (grey) otherwise; down wave "CR ..." mirrored (reinforced = red: the sell is backed; not reinforced = green)
inline Line verdictLine(int dir, const Line& a, const Line& b, const Line& c)
{
    Line V; const int want = dir > 0 ? 1 : -1; const std::string who = dir > 0 ? "PS" : "CR";
    int with = 0; bool against = false;
    for (const Line* l : { &a, &b, &c }) { if (l->tone == want) ++with; else if (l->tone == -want) against = true; }
    if (against) { V.text = who + " Not Reinforced ?"; V.tone = -want; }
    else if (with == 3) { V.text = who + " Reinforced 3/3 ?"; V.tone = want; }
    else V.text = who + " Partly " + std::to_string(with) + "/3 ?";
    return V;
}
inline std::string hm12(long long key) { const long long s = ((key % 86400) + 86400) % 86400; int h = (int)(s / 3600), m = (int)(s % 3600 / 60); h %= 12; if (h == 0) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d", h, m); return b; }

inline Read makeRead(const Flow& F, const Snap& s, double keyK, int dir, long long tExt, long long now, const std::string& chartSym, int nowYear,
                     bool contractSame, double em = 0, double futVol = -1, const std::vector<long long>* events = nullptr,
                     double testK = NaN(), double testReach = 0, bool testBadge = true)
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
    R.ready = true;
    // (1.3.0) the board's days to expiry on the Ready line: "0DTE" = the flow is the expiring options' (most of the support's open interest
    // sits in later expiries); "est." = bought / sold worked out from the quotes
    {   const long long dte = R.expiry > 0 && R.expiry >= now ? R.expiry / 86400 - now / 86400 : -1; R.dte = (int)dte;
        R.status = dte >= 0 && dte < 10 ? "Ready \xB7 " + std::to_string(dte) + "DTE \xB7 est." : std::string("Ready \xB7 live 1s \xB7 est."); }
    const long long m0 = tExt / 60, mNow = now / 60, lastF = F.fmid.empty() ? 0 : F.fmid.rbegin()->first;
    // line 1 (1.4.0): FEAR - the IV level and the skew on the strikes nearest the futures at the wave's extreme, read again at the newest
    // minute (fixed strikes: REVIEW-232 S2); the colour against each measure's own noise; no jump / release greying (Rassul 10:43-10:46)
    if (R.expiry <= 0) R.iv.text = "IV: expiry unknown";
    else if (R.expiry - now < IV_EXPIRING_S) R.iv.text = "IV: expiring";
    else {
        long long ms = 0, mn = 0; const double tk = optTick(s); std::vector<long long> ks;
        // the start: the minute of the wave's extreme futures price in the extreme bar (the bar time is its END: minutes m0-3 .. m0-1; the
        // first on a tie) with STRIP_MIN+ strikes; none there: the first such minute since the extreme (bounded: 30 futures minutes)
        double best = NaN();
        for (auto it = F.fmid.lower_bound(m0 - EXT_WIN_MIN); it != F.fmid.end() && it->first < m0 && it->first <= mNow; ++it) {
            if (fin(best) && !(dir > 0 ? it->second > best : it->second < best)) continue;
            std::vector<long long> k = fearStrikes(F, it->first, R.expiry, lastF, tk); if (!k.empty()) { ms = it->first; ks = k; best = it->second; } }
        int scan = 0;
        if (ks.empty()) for (auto it = F.fmid.lower_bound(m0); it != F.fmid.end() && it->first <= mNow && scan < 30; ++it, ++scan) {
            std::vector<long long> k = fearStrikes(F, it->first, R.expiry, lastF, tk); if (!k.empty()) { ms = it->first; ks = k; break; } }
        double lS = NaN(), lN = NaN(), dl = NaN(), sS = NaN(), ds = NaN();
        scan = 0;   // the newest minute with the start's strikes still readable (30 back at most)
        if (!ks.empty()) for (auto it = F.fmid.upper_bound(mNow); it != F.fmid.begin() && scan < 30; ++scan) {
            --it; if (it->first <= ms) break;
            if (fearChange(F, ks, ms, it->first, R.expiry, lastF, tk, &lS, &lN, &dl, &sS, &ds)) { mn = it->first; break; } }
        R.fearK = (int)ks.size(); R.fearS = ms; R.fearN = mn;
        if (ks.empty()) R.iv.text = "IV: too few strikes ?";
        else if (!mn) { double a = NaN(), b = NaN(), c = NaN(), d = NaN(), e = NaN(); fearChange(F, ks, ms, ms, R.expiry, lastF, tk, &a, &b, &c, &d, &e);
            R.lvlS = a; R.skS = d; R.iv.text = "IV " + fmtIv(100 * a) + " \xB7 skew " + (fin(d) ? fmtIv(100 * d) : std::string("-")) + " ?"; }
        else {
            // the noise: the median one-minute change of each measure over the last FEAR_NOISE_WIN minutes of the window
            std::vector<double> nl, ns; double pl = NaN(), ps = NaN(); long long pm = 0;
            // (REVIEW-233 M2) the 30 minutes before the newest minute whatever the start (fearChange works before the start too): a band from minute 1
            for (auto it = F.fmid.lower_bound(mn - FEAR_NOISE_WIN); it != F.fmid.end() && it->first <= mn; ++it) {
                double a = NaN(), b = NaN(), c = NaN(), d = NaN(), e = NaN();
                if (!fearChange(F, ks, ms, it->first, R.expiry, lastF, tk, &a, &b, &c, &d, &e)) { pm = 0; continue; }
                if (pm && it->first - pm <= 2) { if (fin(pl)) nl.push_back(std::fabs(c - pl)); if (fin(ps) && fin(e)) ns.push_back(std::fabs(e - ps)); }
                pl = c; ps = e; pm = it->first; }
            // (REVIEW-233 M2) a measure drifting at random moves about sqrt(k) x its one-minute noise over k minutes: the band grows the same way
            const double grow = std::sqrt((double)std::min(std::max(mn - ms, 1LL), FEAR_SQRT_CAP));
            R.bandL = std::max(FEAR_FLAT, nl.size() >= 5 ? FEAR_NOISE_K * median(nl) * grow : 0.0); R.bandS = std::max(FEAR_FLAT, ns.size() >= 5 ? FEAR_NOISE_K * median(ns) * grow : 0.0);
            R.lvlS = lS; R.lvlN = lS + dl; R.skS = sS; R.skN = fin(sS) && fin(ds) ? sS + ds : NaN();
            R.iv = fearLine(dir, lS, dl, sS, ds, R.bandL, R.bandS);
        }
        if (events && mn > ms) for (long long e : *events) if (e > ms * 60 && e <= mn * 60 + 59) R.relAt = e;   // shown in the status file only
    }
    // lines 2 / 3 (1.3.0): the prints since the extreme in two bands, with the futures the dealers trade to hedge them (delta at the print's
    // minute, the at-the-money IV of that minute). Up wave: puts from the PS strike down one expected move (sold = bullish: cashing in or
    // writing - dealers buy futures) and out-of-the-money calls from the money up one expected move (bought = bullish: speculators - dealers
    // buy futures). Down wave: calls from the CR strike up, out-of-the-money puts down (mirror).
    const long long kk = fin(keyK) ? skey(keyK) : 0;
    const double step = strikeStep(s), emU = em > 0 ? em : (step > 0 ? EM_STEPS * step : 0); const long long emK = skey(emU);
    std::function<bool(double, long long)> keyIn, nearIn;
    if (dir > 0) {
        keyIn = [&](double fm, long long k) { const long long top = kk ? kk : skey(fm); return k <= top && k >= top - emK; };
        nearIn = [&](double fm, long long k) { const long long f = skey(fm); return k >= f && k <= f + emK; };
    } else {
        keyIn = [&](double fm, long long k) { const long long bot = kk ? kk : skey(fm); return k >= bot && k <= bot + emK; };
        nearIn = [&](double fm, long long k) { const long long f = skey(fm); return k <= f && k >= f - emK; };
    }
    if (R.expiry > 0) {
        const double fmNow = s.fmid();
        const Band bk = bandOf(F, dir > 0 ? 1 : 0, m0, mNow, R.expiry, lastF, keyIn, fmNow), bn = bandOf(F, dir > 0 ? 0 : 1, m0, mNow, R.expiry, lastF, nearIn, fmNow);
        // (1.4.0) the size: each side's contracts per minute since the extreme against the PACE_BASE_MIN minutes before it, same band
        const Band zk = bandOf(F, dir > 0 ? 1 : 0, m0 - PACE_BASE_MIN, m0 - 1, R.expiry, lastF, keyIn, fmNow), zn = bandOf(F, dir > 0 ? 0 : 1, m0 - PACE_BASE_MIN, m0 - 1, R.expiry, lastF, nearIn, fmNow);
        const double mins = (double)std::max(1LL, mNow - m0 + 1);
        auto pace = [&](double now, double before) { return before >= PACE_BASE_CNT && mNow - m0 + 1 >= PACE_MIN_MIN ? (now / mins) / (before / (double)PACE_BASE_MIN) : NaN(); };
        R.key = bandLine(bk, dir > 0 ? 1 : 0, dir > 0 ? 1 : -1, pace(bk.c.sold, zk.c.sold), pace(bk.c.bought, zk.c.bought));
        R.near = bandLine(bn, dir > 0 ? 0 : 1, dir > 0 ? -1 : 1, pace(bn.c.sold, zn.c.sold), pace(bn.c.bought, zn.c.bought));
        R.keyFut = bk.futOk ? bk.fut : NaN(); R.nearFut = bn.futOk ? bn.fut : NaN();
        R.keyPace = bk.c.sold >= bk.c.bought ? pace(bk.c.sold, zk.c.sold) : pace(bk.c.bought, zk.c.bought);
        R.nearPace = bn.c.sold >= bn.c.bought ? pace(bn.c.sold, zn.c.sold) : pace(bn.c.bought, zn.c.bought);
        // line 4: the net - the futures the dealers trade for both bands, and its share of the futures traded since the extreme
        if (bk.futOk || bn.futOk) {
            const double net = (bk.futOk ? bk.fut : 0) + (bn.futOk ? bn.fut : 0); R.netFut = net;
            const std::string t = "Net: dealers " + signedNum(net) + " fut"; std::string sh;
            if (futVol > 0) { const double x = std::fabs(net) / futVol; R.netShare = x; char b[24]; std::snprintf(b, sizeof b, x < 0.095 ? " (%.1f%%)" : " (%.0f%%)", 100 * x); sh = b; }
            // (1.4.0, review S1 / F9) grey until the nightly study calibrates a share per market: one print or block colored it, and the
            // 2% was a guess (12-21 overnight: GC's biggest |net| 19 contracts, ~0.1% of RTH futures volume)
            R.net.text = t + sh + " ?"; if (R.net.text.size() > MAX_LINE) R.net.text = t + " ?";   // (review M1) at most 32 characters
        } else R.net.text = "Net: no priced prints ?";
    } else { R.key.text = "Flow: expiry unknown"; R.near.text.clear(); }
    R.verdict = verdictLine(dir, R.iv, R.key, R.near);
    // (1.4.0, Rassul 12:49 / 12:55) the CR / PS test at the level price tested at the wave's extreme (not part of the verdict: the verdict is
    // the pullback's; the test is the top's / bottom's)
    if (R.expiry > 0 && fin(testK)) { R.testK = testK;
        std::vector<long long> ks; ks.reserve(s.rows.size()); for (const SRow& r : s.rows) ks.push_back(skey(r.k));
        R.test = testLine(F, dir, testK, testReach, m0 - TEST_FROM_MIN, mNow, R.expiry, lastF, s.fmid(), &R.testFrom, &R.testMin, &R.testPace, &ks, testBadge); }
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
