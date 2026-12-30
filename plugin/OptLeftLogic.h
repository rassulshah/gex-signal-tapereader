// OptLeftLogic.h 1.2.0 (2026-12-20, lsOptionsProfile 2.0.0 / 2.1.0) - THE OPTIONS PROFILE ON THE LEFT of the price pane, for Price Wave's newest
// Rly / Cob / BO (or BD / bearish Cob).
// Rassul 2026-12-20 12:34 CT "im thinking of having a seperate options profile on the left side of the chart that will have the CR and PS bades
// and info", 15:38 "the mixed colors bright and dim doesnt' make sense , just use one color t zone needs to be tigher", 15:41 "extend zone",
// 15:54 "just remove we will just keep it simple" (no reads in the header), 15:57 "A. keep as is", 16:05 "switch to Max OI ... just use Vol>OI",
// 16:07 "split the volume green bar by oi number in dark green", 16:10 "mOI and V>Oi", "mG", 16:14 "regarding put support it looks valid position",
// 17:35 "can you build the option profile we have so far ?" (mockup put-support-options.html, View 1).
//   header   "Options" / "since <the wave's extreme candle, h:mm AM>"
//   rows     every strike on the chart (1.5.5; until then only those inside the wave, one strike step past either end): two bars, calls above (dark red = open interest,
//            red = traded today), puts below (dark green = open interest, green = traded today), one scale for the whole profile
//   tags     (1.5.5) as the Levels Profile, (1.11.0) over every strike of the grid, on screen or not: mOI = the most open interest, mV = the most traded today (puts at / below price, calls above); both on one strike = "mV,OI";
//            mG = the biggest |net GEX| (line 2). One strike each. (V>OI until 2026-12-22)
//   badges   PS = the most put interest (OI + today) in the retracement of the move up, at / below price; CR = the most call interest in the
//            retracement of the move down, at / above price (1.4.0: both, in up and down waves; the counter move = extreme .. its far price since)
//   zone     up wave: PS .. PS + 0.5 ATR; down wave: CR - 0.5 ATR .. CR (the host extends it from the extreme candle to the last candle or the
//            first close through it)
// Data: the dealer file's OVK / OVH / OVP rows (ovl::Hist) + its OVOP / OVOC / OVG rows (dealer_irt file rows 2.6: the newest grid's put /
// call open interest and net GEX per strike). SDK-free; tests_optprofile/t_olp.cpp.
#pragma once
#include "OptVolLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace olp {

static const char* const VERSION = "1.14.0";   // (1.14.0, 2026-12-29, Rassul 19:44 CT on his gold chart, 3560: CR here, PS in the Levels panel, "should this be CR") a strike changes sides only when a candle closes through it (his "B" of 12-21, now both ways), as the Levels panel (kol::sideWin): price dipping back through 3560 made it the CR while the last candle had closed over it // was "1.13.2";   // (1.13.2, 2026-12-29, Rassul 13:42 CT on his NQ chart "i dont see ratios for some of the PS and CR") the PS / CR ratio is always there: no room under or over the badge = left of it (NQ strikes 5 points apart hid the 2.4x of PS 27970); (1.13.1, 2026-12-29, the independent review Rassul asked for 13:06 CT) see putSide and layout: no flicker at a strike, the text row by row
// was static const char* const VERSION = "1.13.0";   // (1.13.0, Rassul 2026-12-29 12:19 CT "im thinking of having the put interest ratio for every strike", 12:22 "we should keep it consistednt with today", 12:23 "im more interested in whether it is a big strike that can provide support and resistance", 12:49 "ok", mockup big_strike_selling) the badges' ratio at EVERY strike: puts at / under price, calls over it, against the average strike of that side; gray, from BIG_X in the side's colour; a dot where options are sold (OptWriteLogic)
// was static const char* const VERSION = "1.12.0";   // (1.12.0, Rassul 2026-12-28 08:51 CT "PS needs to be significant , more than 1", his NQ picture: PS 27970 with 151 puts, 1.2x) a PS / CR needs 1.5x the typical strike (KEY_MIN_X). was "1.11.0": (1.11.0, Rassul 2026-12-26 19:23 / 19:29 CT) one mV and one OI: the biggest strike of the whole grid, not of those on screen; mG is in the Net GEX column (OptGexLogic 1.5.0)
// was VERSION = "1.10.0";   // (1.10.0, Rassul 2026-12-25 10:34 CT "i also think the read at the top can be removed", 10:35 "keep it simple") HeadRead.titleOnly: "Options" and its dot over a rule, nothing under it, the strikes start 14 px higher. was "1.9.0": (1.9.0, Rassul 2026-12-25 09:24 CT "yes ,  lets just keep it simple") no mG tag: PS / CR are open interest + volume, gamma found no better strikes (ES + NQ, 61 days: 48% v 47%). was "1.8.0": (1.8.0, Rassul 2026-12-23 21:02 CT "without requirement structure to form") no wave yet: the strikes, their bars and tags without a PS / CR; HeadRead.sub = the grey line. was "1.7.0": (1.7.0, Rassul 2026-12-23 19:06 CT "keep the tags , get rid of the amounts", 19:54 "this will be our base line") bars, tags, badge, strike: no number beside the bars. was "1.6.0": (1.6.0, Rassul 2026-12-23 14:42 CT) a PS / CR needs 1.0x; nothing in this move reaches it: the bigger move before it. (1.5.5, Rassul 2026-12-23 13:19 CT "where are the rest of the strikes ?") every strike on the chart is a row (was: only those inside the wave); mOI / mV / mG and the bar scale over the strikes on screen, as the Levels Profile; the PS / CR rule is unchanged. (1.5.3, 2026-12-23 review) the closing grid also after a noon close and over a holiday (ovl::closedGrid); a candle without a close ends the zone's run. (1.5.2: 1.5.2, Rassul 2026-12-23 10:49 CT "the call resistance zone doesnt extend") the zone runs to the last candle while it holds: a candle that closed through it earlier no longer ends it. (1.5.1, Rassul 2026-12-23 10:24 CT, his ES chart, 7391: a red "62.7k" beside a longer green bar) the number = the LONGER bar, in its colour (a PS / CR badge keeps its own side); the badge ratio goes above the badge where it does not fit below. was "1.5.0"   // (1.5.0, Rassul 2026-12-23 08:40 CT "make sure you calculate the badges correctly") the badge ratio = against the AVERAGE strike within one normal day of price (as KeyOptLogic 1.4.0; the median over 8 strike steps was 1 - 5 contracts in NQ and HG: "207x"). was "1.4.0"   // (1.4.0, 2026-12-22 Rassul 09:52 CT "how can this be PS .. look at the bar", 09:55 "review the code , it
// should be looking for the most put interest int he retracement") the OTHER badge (PS in a down wave, CR in an up wave) was the strike with the most
// contracts ADDED since the extreme, however small (ES 9:52: PS 7355, 3,064 puts, +607). Now both badges follow the one rule: the most TOTAL
// interest (OI + traded today) in the 38.2% - 100% retracement of the move it supports. PS in a down wave = the bounce from the low to its
// high so far (cx): the most puts from the low up to its 38.2% retracement, under price (ES: 7357 -> 7386.75, PS 7375, 6,353 puts); CR in
// an up wave mirrored. None when no strike sits there. The number and the ratio at a badge are the badge's own side.
// was VERSION "1.3.0";   // (1.3.0, 2026-12-21 Rassul 09:41 "go and fix"; 10:14 "it should be at or below the 38%", 10:16 "i would not let it
// go below the rly because it would mean the rly failed", 10:18 "B") PUT SUPPORT for an up wave = the most put interest (OI + traded today) AT OR
// BELOW THE 38.2% RETRACEMENT and AT OR ABOVE THE RLY'S START, at / below price (it steps down as price trades under it); when price is under
// the last such strike but no candle has CLOSED under it yet, that strike stays PS, and goes once one does. Down wave: CR mirrored. The
// strikes shown reach max(0.25 ATR, one strike step) past the wave (a bigger wall just under the start shows as a row, never as PS).
// was VERSION "1.2.0";   // (1.2.0, the independent review of 2.1.0) the read's lines in regular weight with a width limit (Item maxW: the host trims what
// still does not fit), the status in bold within the column; layout's t0min: the column starts under the Event Calendar box when that box sits at the pane's top-left
// was VERSION "1.1.0";   // (1.1.0, 2026-12-20 22:48 / 22:54 CT Rassul "put this read at the top , below the ready line", "put the IV line first") HeadRead: the status line (dot + text) and the read lines (OptFlowLogic) under the title
// was VERSION "1.0.1";   // (1.0.1, 2026-12-20 22:31 CT Rassul "make the put support more transparent") C_ZONE_PUT / C_ZONE_CALL: the zone fill, 30% of the badge colour, drawn translucent
// was VERSION "1.0.0";   // + the independent review fixes (HOD / LOD keep-out of the whole column, short ground without data, dense rows, all-zero OI)
static const double PAD_ATR = 0.25;            // a strike up to 0.25 ATR past the wave's ends is in the profile
static const double ZONE_ATR = 0.5;            // the zone's height
static const double FIB = 0.382;               // (1.3.0) the key level sits at or beyond the 38.2% retracement (his pullback rule)
static const double FIB_TOL_ATR = 0.1;         // (1.3.0) ... within 0.1 ATR of it
#ifndef OLP_KEY_MIN_X
#define OLP_KEY_MIN_X 1.5      // t_olp.cpp sets 1.0: its older cases were built on that minimum
#endif
static const double KEY_MIN_X = OLP_KEY_MIN_X;           // (1.12.0, Rassul 2026-12-28 08:51 CT "PS needs to be significant , more than 1") = kol::SHOW_X, the Levels Profile's line; no market had better odds at 1.0 - 1.5x (123 strikes at a turn, 46% held, 47% expected). was 1.0: (1.6.0, Rassul 2026-12-23 14:42 CT "I agree that ps and cr need at least 1") the smallest ratio, as shown, that makes a PS / CR (1.3.0 - 1.5.5: none, his call then)
static const size_t MAX_MOVES = 3;              // (1.6.0) this move, the bigger one before it, the one before that
// (1.3.0, Rassul 2026-12-21 12:49 "when price was going to this level , it was tagging CR and i think there was call writing there", 12:55
// "yes") the CR test (up wave) / PS test (down wave): the strike with the most call (put) interest within 1 ATR of the wave's extreme -
// the level price is testing at the top (bottom); the flow read of its options is OptFlowLogic's test line
static const double TEST_REACH_ATR = 1.0;
static const double TEST_OVER_ATR = 0.25;       // ... a strike price went past by more than this is broken, not tested (ES 12-21 9:59: 7425 under a
                                                // 7430.9 high was not the level tested)
static const long long SNAP_MAX_LAG_S = 15 * 60;   // the OI / GEX snapshot may lag the newest volume row by up to 15 min

static const int NEAR_STEPS = 8;                // (2026-12-22) = kol::NEAR_STEPS (KeyOptLogic.h)
// "OVSRC|SPX|1.009273|52860|2026-12-22|67.80" -> "SPX" (2 - 6 capital letters or '+': "GC+GLD" = both chains added, 2026-12-22 17:00), else empty
inline std::string sourceName(const std::string& ln)
{
    if (ln.compare(0, 6, "OVSRC|") != 0) return std::string();
    const size_t e = std::min(ln.find('|', 6), ln.size()); const std::string s = ln.substr(6, e - 6);
    if (s.size() < 2 || s.size() > 6) return std::string();
    for (char c : s) if ((c < 'A' || c > 'Z') && c != '+') return std::string();
    return s;
}
// (2026-12-22, Rassul 15:46: the column went blank 30 minutes after the close) usable now? Under 30 minutes old, or MenthorQ is closed and the grid is
// the last day's close (13:00 CT or later) - the Levels Profile's rule (kol::fresh). Keys = ovl::ctKey (Central)
inline bool usable(long long gridKey, long long nowKey)
{
    if (gridKey <= 0 || nowKey <= 0) return false;
    if (nowKey - gridKey < 1800) return true;                                   // (a grid a little ahead of the PC's clock counts as new)
    return ovl::closedGrid(gridKey, nowKey);
}
struct Snap { bool ok = false; long long t = 0; std::vector<double> putOI, callOI, gex; };

// one OVOP / OVOC / OVG line into N (aligned with H.k); returns false when the line is one of them but unusable (N keeps what it had)
inline bool parseSnapLine(Snap& N, const ovl::Hist& H, const std::string& ln)
{
    int which = -1;
    if (ln.compare(0, 5, "OVOP|") == 0) which = 0; else if (ln.compare(0, 5, "OVOC|") == 0) which = 1; else if (ln.compare(0, 4, "OVG|") == 0) which = 2;
    if (which < 0) return true;
    const size_t s0 = which == 2 ? 4 : 5;
    const size_t a = ln.find('|', s0); if (a == std::string::npos) return false;
    const size_t b = ln.find('|', a + 1); if (b == std::string::npos) return false;
    char* e = nullptr; const std::string sodS = ln.substr(s0, a - s0); const long long sod = std::strtoll(sodS.c_str(), &e, 10);
    if (sodS.empty() || !e || *e || sod < 0 || sod >= 86400) return false;
    int y = 0, mo = 0, d = 0; if (std::sscanf(ln.substr(a + 1, b - a - 1).c_str(), "%d-%d-%d", &y, &mo, &d) != 3 || y < 2000 || mo < 1 || mo > 12 || d < 1 || d > 31) return false;
    std::vector<double> v; if (!ovl::splitNums(ln.substr(b + 1), v, ovl::MAX_K) || H.k.empty() || v.size() != H.k.size()) return false;
    if (which < 2) for (double x : v) if (x < 0) return false;
    const long long key = ovl::ctKey(y, mo, d, sod);
    if (key != N.t) { N = Snap(); N.t = key; }
    (which == 0 ? N.putOI : which == 1 ? N.callOI : N.gex).swap(v);
    N.ok = N.putOI.size() == H.k.size() && N.callOI.size() == H.k.size();
    return true;
}

struct Row {
    double k = 0, px = 0;                       // strike (MenthorQ) and its chart price (contract offset applied)
    double putOI = 0, callOI = 0, putVol = 0, callVol = 0, gex = 0, putAdd = 0, callAdd = 0;
    bool mOI = false, vOI = false, mG = false, mV = false;
};
// (1.6.0) a move: its start, its extreme and the counter move's far price since that extreme (NaN: none yet), chart prices
struct Move { double org = std::nan(""), ext = std::nan(""), cx = std::nan(""); };
struct Out {
    bool ok = false; std::string why = "not built";
    int dir = 0; long long tExt = 0; bool oiOk = false, baseOk = false;   // baseOk: (2026-12-22) a grid at / before the extreme exists (the "added" numbers are real)
    std::vector<Row> rows;                      // price order (low to high)
    int ps = -1, cr = -1, oiMax = -1, gMax = -1, vMax = -1;
    int strikeW = 0;                            // (1.5.0) the widest strike text of the whole grid, about (10 pt: a digit 7 px, a dot 4)
    int test = -1;                              // (1.3.0) the CR test (up wave) / PS test (down wave) strike's row (-1: none, or not a row)
    double testPx = std::nan(""); bool testBadge = false;   // (REVIEW-233 M3) its chart price; true = it is the CR (up) / PS (down) badge
    bool zone = false; double zLo = 0, zHi = 0;
    double fibC = std::nan("");                 // (1.4.0) the counter move's 38.2% level (NaN: no counter move yet)
    double fib = 0; bool kept = false;          // (1.3.0) the 38.2% level; the key level kept (price past it, no close past it yet)
    std::string src;                            // (2026-12-22, Rassul 14:43 "we will use spx conversion", 14:55 "do the same thing for ndx to nq too") the
                                                // index chain the numbers are ("SPX" / "NDX", the file's OVSRC row); empty = the future's own chain
    double typP = 0, typC = 0;                  // (1.3.0, Rassul 10:28 "add the ratio in the PS badge") the typical strike's put / call interest
                                                // (2026-12-22: the median over the strikes within NEAR_STEPS steps of price - the Levels Profile's rule, so the
                                                // same strike shows the same ratio on both; was every strike in the file: SPX 7300 read 9.6x here and 3.4x there)
    double mx = 0;                              // the bar scale: the biggest put or call interest within reach (the drawing takes the strikes on screen)
    int psMv = -1, crMv = -1;                   // (1.6.0) the move the PS / CR was found in: 0 = this one, 1.. = a bigger one before it (moves), -1 = none
    std::vector<Move> mv;                       // (1.6.0) those moves, [0] = this one
    double close1 = std::nan(""), step = 0, atr = 0;     // (1.14.0) atr = the 3-minute ATR; (1.13.1) the last completed candle's close (the host fills it), the usual strike step
    double price = std::nan(""); int inWave = 0;  // (1.5.5) the last price; how many rows lie inside the wave (one strike step past either end)
};
inline double putInt(const Row& r) { return r.putOI + r.putVol; }
inline double callInt(const Row& r) { return r.callOI + r.callVol; }
// (1.3.0) the key badge's ratio to the typical strike: "1.5x", "12x"; empty when there is no typical strike
static const double CLOSE_ATR = 2.0;            // (1.14.0) = kol::CLOSE_ATR: within this of price a strike's side is the last completed candle's close's; farther, price's own
inline double sideRef(double x, double price, double close1, double step, double atr);
static const double SIDE_STEP = 0.25;           // (1.13.1, the review: 7451 went 1.0x calls / 2.5x puts with every tick across it) price within a quarter of a strike step of a strike: its side by the last completed candle's close
static const double BIG_X = 2.0;                // (1.13.0) a strike's ratio in bold colour (Gemini, ChatGPT: 1.5x marks too many)
// (1.13.0) a strike's size as the badges count it: its puts (put = true) or calls against the average strike of that side; 0 = not known. As printed
inline double sizeOf(const Out& o, int i, bool put) { if (i < 0 || (size_t)i >= o.rows.size()) return 0; const double t = put ? o.typP : o.typC, x = put ? putInt(o.rows[(size_t)i]) : callInt(o.rows[(size_t)i]); return t > 0 && std::isfinite(x) && x >= 0 ? x / t : 0; }
inline double sideRef(double x, double price, double close1, double step, double atr) {   // the price a strike's side is judged by
    const double w = std::max(SIDE_STEP * step, std::isfinite(atr) && atr > 0 ? CLOSE_ATR * atr : 0.0); return std::fabs(x - price) <= w + 1e-9 && std::isfinite(close1) && close1 > 0 ? close1 : price; }
inline bool putSide(const Out& o, int i) {
    if (i < 0 || (size_t)i >= o.rows.size()) return false; if (i == o.ps || i == o.cr) return i == o.ps; if (!std::isfinite(o.price)) return o.dir > 0;
    const double x = o.rows[(size_t)i].px; return x <= sideRef(x, o.price, o.close1, o.step, o.atr) + 1e-9; }   // a badge by its own side, any other strike as marksOf: puts at / under price, calls over it
inline std::string sizeText(double r);
inline std::string keyRatioText(const Out& o, int i)
{
    if (i < 0 || (size_t)i >= o.rows.size() || (i != o.ps && i != o.cr)) return std::string();   // (1.4.0) either badge (was the key badge only)
    const bool ps = i == o.ps; const double t = ps ? o.typP : o.typC, x = ps ? putInt(o.rows[(size_t)i]) : callInt(o.rows[(size_t)i]);
    if (!(t > 0)) return std::string(); return sizeText(x / t);
}
inline std::string sizeText(double r)
{
    char b[16]; if (r >= 9.95) std::snprintf(b, sizeof b, "%.0fx", r); else std::snprintf(b, sizeof b, "%.1fx", std::floor(r * 10 + 0.5 + 1e-9) / 10); return b;   // (1.6.0) rounded as the 1.0x rule rounds: 0.95 = 1.0x
}
// (1.5.5, Rassul 2026-12-23 13:19 CT "where are the rest of the strikes ?") the marks over a set of rows, the Levels Profile's rule: puts at / below price, calls above it
// (no price: the wave's support side); mG = the biggest |net GEX|, either side. moi* / mv* / mg = row numbers, -1 none
struct Marks { int moiP = -1, moiC = -1, mvP = -1, mvC = -1, mg = -1; double mx = 0; bool oi(int i) const { return i >= 0 && (i == moiP || i == moiC); } bool v(int i) const { return i >= 0 && (i == mvP || i == mvC); } bool g(int i) const { return i >= 0 && i == mg; } };
inline Marks marksOf(const Out& o, const std::vector<int>& idx)
{
    Marks m; double op = 0, oc = 0, vp = 0, vc = 0, bg = 0;
    for (int i : idx) { if (i < 0 || (size_t)i >= o.rows.size()) continue; const Row& r = o.rows[(size_t)i]; m.mx = std::max(m.mx, std::max(putInt(r), callInt(r)));
        const bool put = std::isfinite(o.price) ? r.px <= o.price + 1e-9 : o.dir > 0;
        if (put) { if (r.putOI > op) { op = r.putOI; m.moiP = i; } if (r.putVol > vp) { vp = r.putVol; m.mvP = i; } }
        else { if (r.callOI > oc) { oc = r.callOI; m.moiC = i; } if (r.callVol > vc) { vc = r.callVol; m.mvC = i; } }
        const double g = std::fabs(r.gex); if (std::isfinite(g) && g > bg) { bg = g; m.mg = i; } }
    return m;
}
inline std::string strikeText(double k) { char b[24]; if (std::fabs(k - std::round(k)) < 1e-6) std::snprintf(b, sizeof b, "%.0f", k); else { std::snprintf(b, sizeof b, "%.4f", k); std::string s = b; while (!s.empty() && s.back() == '0') s.pop_back(); if (!s.empty() && s.back() == '.') s.pop_back(); return s; } return b; }

// H = the volume rows; N = the newest OI / GEX snapshot; tExt = the wave's extreme candle (ovl::ctKey, Central); off = chart - MenthorQ;
// dir +1 up / -1 down; org / ext = the wave's origin / extreme (chart prices); atr = ATR(13) of the chart; price = the last price
inline Out build(const ovl::Hist& H, const Snap& N, long long tExt, double off, int dir, double org, double ext, double atr, double price,
                 double xClose = std::nan(""),   // (1.3.0) up wave: the lowest close of a completed candle after the extreme; down wave: the highest
                 double cx = std::nan(""),       // (1.4.0) up wave: the lowest price since the extreme; down wave: the highest (the counter move's end)
                 double em = 0,                  // (1.5.0) a normal day (MenthorQ's expected move), 0 = unknown: 8 strike steps
                 const std::vector<Move>& more = std::vector<Move>(),
                 double close1 = std::nan(""))   // (1.14.0) the last completed candle's close: sideRef   // (1.6.0) the bigger moves before this one, newest first (Price Wave, LRA_PBM_): looked at when nothing inside this one reaches KEY_MIN_X
{
    Out o;
    if (!H.ok()) { o.why = "no options volume in the dealer file"; return o; }
    for (double k : H.k) { int w = 0; for (char c : strikeText(k)) w += c == '.' ? 4 : 7; o.strikeW = std::max(o.strikeW, w); }   // (1.5.0) of all strikes: the width never changes with the wave
    if (!std::isfinite(price) || !(price > 0)) { o.why = "no price"; return o; }
    const bool wave = dir != 0 && tExt > 0 && std::isfinite(org) && std::isfinite(ext) && org > 0 && ext > 0; if (!wave) { dir = 0; tExt = 0; org = ext = price; }   // (1.8.0) no wave: the rows alone
    else if (!std::isfinite(atr) || !(atr > 0)) { o.why = "no ATR"; return o; }
    const size_t n = H.v.size() - 1;
    if (H.p.size() != H.v.size() || H.p[n].size() != H.k.size()) { o.why = "the dealer file has no puts split (OVP rows)"; return o; }
    int b = -1; if (wave) for (int i = (int)H.t.size() - 1; i >= 0; --i) if (H.t[(size_t)i] <= tExt) { b = i; break; }
    const bool baseOk = b >= 0 && H.p[(size_t)b].size() == H.k.size();
    o.dir = dir; o.tExt = tExt; o.baseOk = baseOk;
    o.oiOk = N.ok && N.putOI.size() == H.k.size() && std::llabs(N.t - H.t[n]) <= SNAP_MAX_LAG_S;
    if (o.oiOk) { double sum = 0; for (size_t i = 0; i < N.putOI.size(); ++i) sum += N.putOI[i] + N.callOI[i]; if (!(sum > 0)) o.oiOk = false; }   // (review) an all-zero snapshot = no OI
    double step = 0; for (size_t i = 1; i < H.k.size(); ++i) { const double d = H.k[i] - H.k[i - 1]; if (d > 1e-9 && (step <= 0 || d < step)) step = d; }
    const double pad = std::max(wave ? PAD_ATR * atr : 0.0, step), lo = std::min(org, ext) - pad, hi = std::max(org, ext) + pad;   // (1.3.0) at least one strike step
    o.price = price; o.atr = std::isfinite(atr) && atr > 0 ? atr : 0; if (std::isfinite(close1) && close1 > 0) o.close1 = close1;   // (1.14.0)
    for (size_t i = 0; i < H.k.size(); ++i) {
        const double px = H.k[i] + off; if (wave && px >= lo - 1e-9 && px <= hi + 1e-9) ++o.inWave;   // (1.5.5) every strike is a row (was: only these); the PS / CR ranges below are the same
        Row r; r.k = H.k[i]; r.px = px;
        r.putVol = std::max(0.0, H.p[n][i]); r.callVol = std::max(0.0, H.v[n][i] - H.p[n][i]);
        if (baseOk) { r.putAdd = std::max(0.0, r.putVol - std::max(0.0, H.p[(size_t)b][i])); r.callAdd = std::max(0.0, r.callVol - std::max(0.0, H.v[(size_t)b][i] - H.p[(size_t)b][i])); }
        if (o.oiOk) { r.putOI = N.putOI[i]; r.callOI = N.callOI[i]; if (N.gex.size() == H.k.size() && std::isfinite(N.gex[i])) r.gex = N.gex[i]; }
        o.rows.push_back(r);
    }
    if (o.rows.empty()) { o.why = "no strikes in the dealer file"; return o; }
    std::vector<int> reach;   // reach: the rows within a normal day of price (the status line's marks)
    {   // (1.3.0) the typical strike: (1.5.0) the average interest over the strikes within a normal day of price (empty strikes left out) - as kol::walls / kol::average
        std::vector<double> vp, vc, sd; const double pm = price - off;
        for (size_t i = 1; i < H.k.size(); ++i) if (H.k[i] > H.k[i - 1]) sd.push_back(H.k[i] - H.k[i - 1]);
        std::sort(sd.begin(), sd.end()); const double nst = sd.empty() ? step : sd[sd.size() / 2]; o.step = nst;   // = kol::usualStep (NQ / NDX: 10, not the 5 between 27420 and 27425)
        for (size_t i = 0; i < H.k.size(); ++i) {
            if (std::fabs(H.k[i] - pm) > std::max(std::isfinite(em) && em > 0 ? em : 0.0, NEAR_STEPS * nst) + step * 1e-6) continue;
            reach.push_back((int)i);   // rows = the file's strikes, in order
            const double pv = std::max(0.0, H.p[n][i]), cv = std::max(0.0, H.v[n][i] - H.p[n][i]);
            const double pi = pv + (o.oiOk ? N.putOI[i] : 0), ci = cv + (o.oiOk ? N.callOI[i] : 0);
            if (pi > 0) vp.push_back(pi);
            if (ci > 0) vc.push_back(ci); }
        auto avg = [](const std::vector<double>& v) { double s = 0; for (double q : v) s += q; return v.empty() ? 0.0 : s / (double)v.size(); };   // (1.5.0) = kol::average
        o.typP = avg(vp); o.typC = avg(vc); }
    if (!wave) { const Marks nm = marksOf(o, reach); o.mx = nm.mx; o.gMax = nm.mg; o.ok = true; o.why.clear(); return o; }
    auto big = [&](double x, bool put) { const double t = put ? o.typP : o.typC; return x > 0 && (KEY_MIN_X <= 0 || (t > 0 && std::floor(x / t * 10 + 0.5 + 1e-9) / 10 >= KEY_MIN_X - 1e-9)); };   // (1.6.0) as shown: 0.95 reads "1.0x"
    // (1.3.0) the key level (PS in an up wave, CR in a down wave): the most interest of its side at / under price (over it) between the 38.2% retracement and the start of the move; price past
    // the last strike of that range with no candle closed past it yet: that strike stays (Rassul 10:18 "B").  (1.4.0) the other badge: between 38.2% of the counter move and the extreme, beyond price.
    // (1.6.0, Rassul 14:42 CT "your recommendation .go") each looked for in this move first, then in the bigger moves before it, one after the other (crude 12-23 2:24 PM: a small BO held only
    // 81.25 at 0.2x; the move before it, 80.72 - 81.52, holds 81 at 1.5x)
    o.fib = ext - dir * FIB * std::fabs(ext - org); const double tol = FIB_TOL_ATR * atr;   // a strike a hair past the 38.2% (GC 12-21: 3660 v 3659.999) still counts
    if (std::isfinite(cx) && dir * (ext - cx) > 0) o.fibC = cx + dir * FIB * std::fabs(ext - cx);
    const auto ref = [&](double x) { return sideRef(x, price, close1, o.step, atr); };   // (1.14.0)
    std::vector<Move>& mv = o.mv; mv.assign(1, Move()); mv[0].org = org; mv[0].ext = ext; mv[0].cx = cx;
    for (const Move& m : more) { if (mv.size() >= MAX_MOVES) break; if (std::isfinite(m.org) && std::isfinite(m.ext) && dir * (mv.back().org - m.org) > 0 && dir * (m.ext - m.org) > 0) mv.push_back(m); }
    std::vector<char> nr(o.rows.size(), 0); for (int i : reach) if (i >= 0 && (size_t)i < nr.size()) nr[(size_t)i] = 1;   // a bigger move's badge: only a strike within a normal day of price, the ones its ratio is measured against
    int &kI = dir > 0 ? o.ps : o.cr, &kM = dir > 0 ? o.psMv : o.crMv, &fI = dir > 0 ? o.cr : o.ps, &fM = dir > 0 ? o.crMv : o.psMv;
    for (size_t m = 0; m < mv.size() && (kI < 0 || fI < 0); ++m) { const Move& q = mv[m];
        if (kI < 0) { const double fb = q.ext - dir * FIB * std::fabs(q.ext - q.org); int last = -1; double best = 0;   // last: the strike of the range nearest to the start
            for (size_t i = 0; i < o.rows.size(); ++i) { const Row& r = o.rows[i]; const double x = dir > 0 ? putInt(r) : callInt(r); if ((m > 0 && !nr[i]) || dir * (r.px - q.org) < -1e-9 || dir * (r.px - fb) > tol + 1e-9 || !big(x, dir > 0)) continue;
                if (last < 0 || dir * (r.px - o.rows[(size_t)last].px) < 0) last = (int)i;
                if (dir * (r.px - ref(r.px)) <= 1e-9 && x > best) { best = x; kI = (int)i; } }
            if (kI < 0 && last >= 0 && last != fI && dir * (ext - o.rows[(size_t)last].px) >= -1e-9 && !(std::isfinite(xClose) && dir * (xClose - o.rows[(size_t)last].px) < -1e-9) && !(std::isfinite(close1) && close1 > 0 && dir * (ref(o.rows[(size_t)last].px) - o.rows[(size_t)last].px) < -1e-9)) { kI = last; o.kept = true; }   // kept: price was beyond that strike in the newest move and no candle has closed past it (review: never a strike the newest move did not reach)
            if (kI >= 0) kM = (int)m; }
        if (fI < 0 && std::isfinite(q.cx) && dir * (q.ext - q.cx) > 0) { const double fb = q.cx + dir * FIB * std::fabs(q.ext - q.cx); double best = 0;
            for (size_t i = 0; i < o.rows.size(); ++i) { const Row& r = o.rows[i]; const double x = dir > 0 ? callInt(r) : putInt(r); if ((int)i == kI || (m > 0 && !nr[i]) || dir * (r.px - fb) < -tol - 1e-9 || dir * (r.px - q.ext) > 1e-9 || dir * (r.px - ref(r.px)) <= 1e-9 || !big(x, dir < 0)) continue;
                if (x > best) { best = x; fI = (int)i; } }
            if (fI >= 0) fM = (int)m; } }
    const Marks nm = marksOf(o, reach); o.mx = nm.mx; o.oiMax = dir > 0 ? nm.moiP : nm.moiC; o.vMax = dir > 0 ? nm.mvP : nm.mvC; o.gMax = nm.mg;   // (1.5.5) the support side's, for the status line
    // (1.3.0, REVIEW-233 M3) the CR / PS test strike, in [high - 0.25 ATR, high + 1 ATR] (up wave) / [low - 1 ATR, low + 0.25 ATR] (down): the CR
    // (up) / PS (down) badge when it lies there - the line then names the badge he sees; else the most call (up) / put (down) interest there
    // over EVERY strike of the dealer file, and the line says "Top" / "Low" instead of "CR" / "PS"
    if (atr > 0 && std::isfinite(ext)) {
        const double lo = dir > 0 ? ext - TEST_OVER_ATR * atr : ext - TEST_REACH_ATR * atr, hi = dir > 0 ? ext + TEST_REACH_ATR * atr : ext + TEST_OVER_ATR * atr;
        const int badge = dir > 0 ? o.cr : o.ps;
        if (badge >= 0 && o.rows[(size_t)badge].px >= lo - 1e-9 && o.rows[(size_t)badge].px <= hi + 1e-9) { o.test = badge; o.testPx = o.rows[(size_t)badge].px; o.testBadge = true; }
        else { double bt = 0;
            for (size_t i = 0; i < H.k.size(); ++i) { const double px = H.k[i] + off; if (px < lo - 1e-9 || px > hi + 1e-9) continue;
                const double pv = std::max(0.0, H.p[n][i]), cv = std::max(0.0, H.v[n][i] - H.p[n][i]);
                const double x = dir > 0 ? cv + (o.oiOk ? N.callOI[i] : 0) : pv + (o.oiOk ? N.putOI[i] : 0);
                if (x > bt && big(x, dir < 0)) { bt = x; o.testPx = px; } }
            if (std::isfinite(o.testPx)) for (size_t i = 0; i < o.rows.size(); ++i) if (std::fabs(o.rows[i].px - o.testPx) < 1e-9) o.test = (int)i; }
    }
    for (size_t i = 0; i < o.rows.size(); ++i) {
        Row& r = o.rows[i];
        r.mOI = nm.oi((int)i) && o.oiOk;
        const bool putSide = (int)i == o.ps || (dir > 0 && (int)i != o.cr);   // (1.4.0) a badge row by its own side
        r.vOI = o.oiOk && (putSide ? r.putVol > r.putOI : r.callVol > r.callOI);
        r.mG = nm.g((int)i) && o.oiOk; r.mV = nm.v((int)i);
    }
    const int key = dir > 0 ? o.ps : o.cr;
    if (key >= 0) { const double k = o.rows[(size_t)key].px; o.zone = true; o.zLo = dir > 0 ? k : k - ZONE_ATR * atr; o.zHi = dir > 0 ? k + ZONE_ATR * atr : k; }
    o.ok = true; o.why.clear();
    return o;
}

// (OptionsProfile 3.19.0) LRA_OPZ_ for Price Wave's Buy / Sell: "<ms>|<CR>|<PS>|<ATR>", the two badges' prices (each 1.5x or more, KEY_MIN_X; 0 = none); "" = nothing to say
inline std::string encOpz(long long ms, const Out& o, double atr) {
    if (!o.ok || !(atr > 0) || !std::isfinite(atr)) return std::string(); const auto px = [&](int k) { return k >= 0 && (size_t)k < o.rows.size() && std::isfinite(o.rows[(size_t)k].px) && o.rows[(size_t)k].px > 0 ? o.rows[(size_t)k].px : 0.0; };
    const double c = px(o.cr), p = px(o.ps); if (!(c > 0) && !(p > 0)) return std::string(); char b[128]; std::snprintf(b, sizeof b, "%lld|%.10g|%.10g|%.10g", ms, c, p, atr); return b; }
// the zone's end: -1 = to the last candle. (1.5.2) It ends only while price IS through it (up wave: under zLo; down wave: over zHi): the last two closes (the last closed candle's
// and the running one's) are beyond, and then at the first candle of that run. Was: the first close through it since the extreme - his ES chart 12-23: the CR moved to 7396
// at 10:4x, the 9:48 candle had closed at 7396.50, so the live zone stopped an hour back.
// closes may start at the extreme (iExt = 0) - the host passes only the candles from the extreme on
inline int zoneEnd(const std::vector<double>& closes, int iExt, const Out& o)
{
    if (!o.zone || iExt < 0) return -1;
    auto past = [&](double c) { return o.dir > 0 ? c < o.zLo - 1e-9 : c > o.zHi + 1e-9; };
    int first = -1, run = 0;
    for (int i = (int)closes.size() - 1; i > iExt; --i) { const double c = closes[(size_t)i]; if (!std::isfinite(c) || !past(c)) break; first = i; ++run; }
    return run >= 2 ? first : -1;
}

inline std::string clock12(long long key) { const long long s = ((key % 86400) + 86400) % 86400; int h = (int)(s / 3600), m = (int)(s % 3600 / 60);
    const char* ap = h >= 12 ? "PM" : "AM"; h %= 12; if (h == 0) h = 12; char b[16]; std::snprintf(b, sizeof b, "%d:%02d %s", h, m, ap); return b; }
inline std::string priceText(double v, int dec) { char b[32]; std::snprintf(b, sizeof b, "%.*f", dec < 0 ? 2 : dec, v); return b; }
inline std::string tags(const Row& r) { std::string s; int n = 0; auto add = [&](const char* t) { if (n >= 2) return; s += (s.empty() ? "" : "\n"); s += t; ++n; };
    // (2026-12-22, Rassul 16:02 "for the pullback lets use mG, mV and mOI ... maybe ... a combined approach like mV,OI") volume + open interest share line 1
    if (r.mV || r.mOI) add(r.mV && r.mOI ? "mV,OI" : r.mV ? "mV" : "OI");
    // (2026-12-22, Rassul 15:58 "V>OI seems to be on alot of levels which is not helpfull ... we considered mG") no V>OI on the rows (0DTE volume beats the
    // open interest nearly everywhere, and it pushed mG off the PS row); the read says it for the PS / CR: "1.5x OI"
    // (1.9.0) no mG tag; r.mG stays in the status file
    return s; }

// ---- the column's drawing (SDK-free) ------------------------------------------------------------------------------------------------
static const int COL_W = 190, TITLE_H = 22, BAR_W = 44, BAR_H = 6, RATIO_W = 28, DOT_R = 4;   // (1.13.0) RATIO_W: "5.6x" in bold 10 pt; DOT_R: the dot, 9 px wide
static const unsigned C_ZONE_PUT = 0x000A3B1C, C_ZONE_CALL = 0x00481414;   // (1.0.1) the zone fill (translucent): 30% of C_PUT / C_CALL, so the candles show through
static const unsigned C_PUT_OI = 0x00166534, C_PUT = 0x0022C55E, C_CALL_OI = 0x007F1D1D, C_CALL = 0x00EF4444, C_TXT = 0x00E6E8EB, C_MUT = 0x009AA3AD,
                      C_SEP = 0x003A4350, C_BADGE_TXT_G = 0x00101A10, C_BADGE_TXT_R = 0x001A0B0B;
// colours as 0x00RRGGBB (the host converts to IRT's COLOR)
// (1.1.0) the read under the title: a status line with a dot, then up to 3 lines (text, colour)
// (1.3.0, Rassul 2026-12-21 11:31 "remove the first line and move the rest up and put the ready dot next to the header") the dot sits left
// of the "Options" title; the status text is drawn only when it is not ready (showStatus: what to fix), the lines move up
// (1.3.0, Rassul 11:56 "move PS writing likely under PS Reinforced and put a slight gray seperator below between it and IV line") sepAfter = a
// thin grey rule after that line (the verdict block above, the three measures below)
struct HeadRead { bool on = false, showStatus = true, titleOnly = false; unsigned dot = 0, statusCol = 0; std::string status, sub; std::vector<std::pair<std::string, unsigned> > lines; int sepAfter = -1; };
static const int SEP_H = 7;                     // (1.3.0) the separator's extra height
static const int READ_LH = 18;                  // (1.1.0) one read line
static const int HEAD_ALL = 36, HEAD_TITLE = 22;   // the header: the title and the line under it; (1.10.0) the title alone, as high as the Day column's
// (1.3.0, Rassul 11:45-11:56: put writing = puts SOLD with today's volume above the open interest at the strike) the line under the verdict:
// up wave "PS writing likely \xB7 vol 1.6x OI ?" (green) when the key strike's put volume today is over its open interest and the puts line
// (lineTone) is green, else "PS vol 0.1x OI \xB7 no writing ?" (grey); down wave "CR ..." with the calls (writing likely = red). Empty: no key strike.
// (2026-12-22, Rassul 15:48 CT "dont forget to update the reads at the top also") the read under the title from the same MenthorQ rows (SPX / NDX or the
// future's own chain), without the Rithmic stream:
//   1  ES / NQ only (measured there; "?"): "PS Reinforced ?" = the puts at PS grew 2%+ of its interest since the high AND today's puts are over its open
//      interest (held 60% of 38%+ pullbacks, 50% expected; Sep 28 - Dec 18, the futures' own chains), else "PS Not Reinforced ?". Down wave: CR, calls.
//   2  "PS 7367 3.5x \xB7 22.3 pts" and the CR line, as the Levels Profile's read
//   3  "Puts at PS +34% \xB7 1.5x OI": what grew since the extreme (of the strike's interest then), today's volume v its open interest
struct TopRead { std::string verdict, ps, cr, grow; int tone = 0; double grew = 0, voi = 0; };   // tone: +1 green, -1 red, 0 grey
inline TopRead topRead(const Out& o, bool measured, double price, int dec)
{
    TopRead t; if (!o.ok || o.dir == 0) return t;
    auto wall = [&](int i, const char* nm) -> std::string { if (i < 0 || (size_t)i >= o.rows.size()) return std::string(nm) + " none in this move";
        const Row& r = o.rows[(size_t)i]; const std::string rt = keyRatioText(o, i); std::string s = std::string(nm) + " " + strikeText(r.k) + (rt.empty() ? std::string() : " " + rt);
        if (std::isfinite(price)) s += " \xB7 " + priceText(std::fabs(r.px - price), std::max(0, std::min(5, dec))) + " pts";
        return s; };
    t.ps = wall(o.ps, "PS"); t.cr = wall(o.cr, "CR");
    const bool up = o.dir > 0; const int k = up ? o.ps : o.cr; if (k < 0 || (size_t)k >= o.rows.size() || !o.oiOk || !o.baseOk) return t;
    const Row& r = o.rows[(size_t)k]; const double vol = up ? r.putVol : r.callVol, oi = up ? r.putOI : r.callOI, add = up ? r.putAdd : r.callAdd, was = oi + vol - add;
    if (!(was > 0)) return t;
    t.grew = 100.0 * add / was; t.voi = oi > 0 ? vol / oi : 0;
    char b[96]; if (oi > 0) std::snprintf(b, sizeof b, "%s at %s +%.0f%% \xB7 %.1fx OI", up ? "Puts" : "Calls", up ? "PS" : "CR", t.grew, t.voi);
    else std::snprintf(b, sizeof b, "%s at %s +%.0f%% \xB7 all new", up ? "Puts" : "Calls", up ? "PS" : "CR", t.grew);
    t.grow = b;
    if (measured) { const bool re = t.grew >= 2.0 && vol > oi; t.verdict = std::string(up ? "PS" : "CR") + (re ? " Reinforced ?" : " Not Reinforced ?"); t.tone = re ? (up ? 1 : -1) : 0; }
    return t;
}
inline std::pair<std::string, int> writingText(const Out& o, int lineTone)
{
    if (!o.ok || o.dir == 0 || !o.oiOk) return std::make_pair(std::string(), 0);   // (REVIEW-233 M4) no OI snapshot: no "vol new" claim
    const int ki = o.dir > 0 ? o.ps : o.cr; if (ki < 0 || (size_t)ki >= o.rows.size()) return std::make_pair(std::string(), 0);
    const Row& r = o.rows[(size_t)ki]; const double vol = o.dir > 0 ? r.putVol : r.callVol, oi = o.dir > 0 ? r.putOI : r.callOI;
    const std::string who = o.dir > 0 ? "PS" : "CR"; const int want = o.dir > 0 ? 1 : -1;
    char b[24]; if (oi > 0) std::snprintf(b, sizeof b, "%.1fx", vol / oi); else std::snprintf(b, sizeof b, "new");
    const bool over = vol > oi && vol > 0;
    if (over && lineTone == want) return std::make_pair(who + " writing likely \xB7 vol " + b + (oi > 0 ? " OI ?" : " ?"), want);
    return std::make_pair(who + " vol " + b + (oi > 0 ? " OI" : "") + (over ? " \xB7 not sold ?" : " \xB7 no writing ?"), 0);
}
inline int readH(const HeadRead* hr) { return hr && hr->on && (hr->showStatus || !hr->lines.empty()) ? READ_LH * ((hr->showStatus ? 1 : 0) + (int)hr->lines.size()) + 8
                                                + (hr->sepAfter >= 0 && hr->sepAfter + 1 < (int)hr->lines.size() ? SEP_H : 0) : 0; }
static const int TITLE_HALF_W = 30;             // (1.3.0) about half the width of "Options" (11 pt bold): the dot goes just left of it
static const unsigned C_AMBER = 0x00EAB308;
struct Item { int k = 0; int l = 0, t = 0, r = 0, b = 0; std::string s; unsigned col = 0, fill = 0; bool bold = false; int fs = 10; int align = 0; int maxW = 0; };   // (1.2.0) maxW > 0: the host trims a text wider than this (px)   // k 0 rect, 1 text (align 0 left, 1 right, 2 centre), 2 line, 3 (1.13.0) a filled circle in l, t, r, b
struct Draw { bool ok = false, mg = false, total = false; int l = 0, r = 0, shown = 0, hidden = 0, dots = 0; std::vector<Item> items; std::string why; };
// L = the column's left edge (the pane's left + 1); top / bot = the pane; yOf(price) = the chart's y; keep(l, t, r, b) = false when that
// rectangle would sit on something that must stay visible (the HOD / LOD table: rows and header are skipped there); bgParts(l, t, r, b)
// = the pieces of a fill that may be painted (the host cuts the table out; default: the whole rectangle)
// (1.5.0) the column's width: 190, wider when a strike's text is longer than 4 digits ("27781", "1.075")
inline int colW(const Out& o) { return COL_W + std::max(0, std::min(24, o.strikeW > 28 ? o.strikeW - 27 : 0)); }
inline Draw layout(const Out& o, const std::function<int(double)>& yOf, const std::function<bool(int, int, int, int)>& keep, int L, int top, int bot, unsigned bg,
                   const std::string& noData, int fs = 10,
                   const std::function<std::vector<std::vector<int> >(int, int, int, int)>& bgParts = std::function<std::vector<std::vector<int> >(int, int, int, int)>(),
                   const HeadRead* hr = nullptr, int t0min = 0, const std::vector<int>* dots = nullptr)   // (1.13.0) dots, one per row: +1 puts sold (green), -1 calls sold (red), 0 none
{
    const int W = colW(o);          // (1.5.0) a little wider for 5-digit strikes
    Draw d; d.l = L; d.r = L + W;
    const int t0 = std::max(top + TITLE_H, t0min);   // the IRT title row stays clear; (1.2.0) t0min: under the Event Calendar box
    const int rh = readH(hr);       // (1.1.0) the read block's height (0 = none)
    if (bot - t0 < 80 + rh) { d.why = "pane too short"; return d; }
    const bool full = o.ok && noData.empty();   // (review) no data / nothing built: only the header's ground, never a tall empty panel
    const bool only = full && hr && hr->on && hr->titleOnly; const int hh = only ? HEAD_TITLE : HEAD_ALL;   // (1.10.0) without data the line still says why
    const int gb = full ? bot : t0 + hh + rh;
    {   std::vector<std::vector<int> > P; if (bgParts) P = bgParts(L, t0, L + W, gb); else P.push_back(std::vector<int>{ L, t0, L + W, gb });
        for (const std::vector<int>& q : P) { if (q.size() != 4 || q[2] <= q[0] || q[3] <= q[1]) continue; Item bgI; bgI.k = 0; bgI.l = q[0]; bgI.t = q[1]; bgI.r = q[2]; bgI.b = q[3]; bgI.col = bg; bgI.fill = bg; d.items.push_back(bgI); }
        if (full) { std::vector<std::vector<int> > S2; if (bgParts) S2 = bgParts(L + W, t0, L + W + 1, bot); else S2.push_back(std::vector<int>{ L + W, t0, L + W + 1, bot });
            for (const std::vector<int>& q : S2) { if (q.size() != 4 || q[3] <= q[1]) continue; Item sep; sep.k = 2; sep.l = L + W; sep.t = q[1]; sep.r = L + W; sep.b = q[3] - 1; sep.col = C_SEP; d.items.push_back(sep); } } }
    auto text = [&](int x, int y, const std::string& s, unsigned c, bool bold, int al, int f, int mw = 0) { Item it; it.k = 1; it.l = x; it.t = y; it.s = s; it.col = c; it.bold = bold; it.align = al; it.fs = f; it.maxW = mw; d.items.push_back(it); };
    auto rect = [&](int l, int t, int r, int b, unsigned c) { if (r <= l || b <= t) return; Item it; it.k = 0; it.l = l; it.t = t; it.r = r; it.b = b; it.col = c; it.fill = c; d.items.push_back(it); };
    const int cx = L + W / 2;
    const bool hdr = keep(L, t0, L + W, t0 + hh + rh);   // (review) the header (and the read) never paint on the HOD / LOD table
    if (hdr) text(cx, t0 + 9, "Options", C_TXT, true, 2, fs + 1);
    if (hdr && hr && hr->on) rect(cx - TITLE_HALF_W - 13, t0 + 5, cx - TITLE_HALF_W - 5, t0 + 13, hr->dot);   // (1.3.0) the ready dot next to the title
    // (1.1.0) the read: the status line (a dot + text) and the lines, under "since ..."; a thin rule under them
    auto readBlock = [&]() {
        if (!hdr || rh == 0) return;
        int y = t0 + hh + READ_LH / 2 - READ_LH;
        if (hr->showStatus) { y += READ_LH; text(L + 6, y, hr->status, hr->statusCol, true, 0, fs, W - 8); }   // (1.3.0) only what to fix
        for (size_t i = 0; i < hr->lines.size(); ++i) { y += READ_LH; text(L + 6, y, hr->lines[i].first, hr->lines[i].second, false, 0, fs, W - 8);
            if ((int)i == hr->sepAfter && i + 1 < hr->lines.size()) {   // (1.3.0) the thin grey rule between the verdict block and the measures
                Item sp; sp.k = 2; sp.l = L + 6; sp.r = L + W - 8; sp.t = sp.b = y + READ_LH / 2 + SEP_H / 2; sp.col = C_SEP; d.items.push_back(sp); y += SEP_H; } }   // (1.2.0) regular weight: "Calls bought 9.9x+ · Building ?" fits
        Item rule; rule.k = 2; rule.l = L; rule.t = t0 + hh + rh - 3; rule.r = L + W - 1; rule.b = rule.t; rule.col = C_SEP; d.items.push_back(rule); };
    if (!full) { if (hdr) text(cx, t0 + 26, noData.empty() ? o.why : noData, C_MUT, false, 2, fs); readBlock(); d.ok = true; return d; }
    if (hdr && only) { Item r1; r1.k = 2; r1.l = L; r1.r = L + W - 1; r1.t = r1.b = t0 + HEAD_TITLE - 1; r1.col = C_SEP; d.items.push_back(r1); }
    else if (hdr) text(cx, t0 + 26, hr && !hr->sub.empty() ? hr->sub : (o.src.empty() ? std::string() : o.src + " ") + (o.dir == 0 ? std::string("no wave yet") : "since " + clock12(o.tExt)), C_MUT, false, 2, fs);   // "SPX since 10:24 AM"
    readBlock();
    const int rowTop = t0 + hh + 8 + rh, rowBot = bot - 6;
    // the visible rows and their spacing
    std::vector<std::pair<int, int> > vis;
    for (size_t i = 0; i < o.rows.size(); ++i) { const int y = yOf(o.rows[i].px); if (y < rowTop || y > rowBot) { ++d.hidden; continue; }
        if (!keep(L, y - 14, L + W, y + 14)) { ++d.hidden; continue; } vis.push_back(std::make_pair(y, (int)i)); }   // (review) +-14: two-line tags and the badge
    int gap = 1000; for (size_t i = 1; i < vis.size(); ++i) gap = std::min(gap, std::abs(vis[i].first - vis[i - 1].first));
    std::vector<int> seen; for (const auto& v : vis) seen.push_back(v.second); Marks mk = marksOf(o, seen);   // (1.5.5) the bar scale over the strikes on screen, as the Levels Profile
    mk.moiP = mk.moiC = mk.mvP = mk.mvC = -1; { double bo = 0, bv = 0; for (size_t i = 0; i < o.rows.size(); ++i) { const Row& r = o.rows[i]; if (r.putOI + r.callOI > bo) { bo = r.putOI + r.callOI; mk.moiP = (int)i; } if (r.putVol + r.callVol > bv) { bv = r.putVol + r.callVol; mk.mvP = (int)i; } } }   // (1.11.0, Rassul 2026-12-26 19:23 CT "why do multiple levels have the smae tags lik mV OI ?", 19:29 "only have two indication , for mv and oi and move the mg to the gamma profile instead") ONE mV and ONE OI: the strike of the whole grid with the most volume / open interest (calls + puts), tagged when it is on the screen. was: the biggest of the strikes on screen, a side each
    const int h = std::max(2, std::min(BAR_H, gap / 2 - 1));
    const int bx = L + 6, badgeL = L + COL_W - 60, badgeR = L + COL_W - 38, strikeR = L + W - 4;   // (1.5.0, Rassul 08:57 his NQ chart: "27781" ran into the PS badge, "1,207" into "mV,OI") the strikes get W, the rest stays put
    // (review) close rows: under 26 px apart one tag at most; under 14 px text only on the PS / CR / mOI / mG rows
    const bool oneTag = gap < 26, keyOnly = gap < 14;
    // (1.13.1, the review) row by row: with one pair of strikes close together (NQ: 5 points apart every 25) every other row lost its text. The key rows first, then a row with a dot, then any row 14 px clear of all of these
    std::vector<char> T(o.rows.size(), 1), one(o.rows.size(), 1);   // T: the row has its text; one: no other row's text within 14 px (its ratio and dot have room)
    if (keyOnly) { std::vector<int> ty; const auto room = [&](int y) { for (int q : ty) if (std::abs(q - y) < 14) return false; return true; }; const auto key = [&](int i) { return i == o.ps || i == o.cr || (o.oiOk && mk.oi(i)) || mk.v(i); };
        for (const auto& v : vis) { T[(size_t)v.second] = key(v.second); if (key(v.second)) ty.push_back(v.first); }
        for (int pass = 0; pass < 2; ++pass) for (const auto& v : vis) if (!T[(size_t)v.second] && (pass || (dots && dots->size() == o.rows.size() && (*dots)[(size_t)v.second])) && room(v.first)) { T[(size_t)v.second] = 1; ty.push_back(v.first); }
        for (const auto& v : vis) { int n = 0; for (int q : ty) n += std::abs(q - v.first) < 14; one[(size_t)v.second] = n < 2; } }
    // (1.13.0) where the badges and the ratio under them stand: no other strike's ratio on them (first, so the rows know)
    int kry[2] = { -1, -1 }, kby[2] = { -1000, -1000 }; bool ksd[2] = { false, false };   // (1.13.2) ksd: the ratio stands left of the badge
    for (const auto& v : vis) if (v.second == o.ps || v.second == o.cr) { const int q = v.second == o.ps ? 0 : 1, y = v.first; kby[q] = y; int nb = 1000; for (const auto& w : vis) if (w.second != v.second) nb = std::min(nb, std::abs(w.first - y));   // (1.13.1) its own neighbours (was: the closest two strikes of the whole screen)
        int ry = y + 16; if (y + 24 > bot || !keep(badgeL - 4, y + 8, badgeR + 4, y + 25)) ry = gap >= 46 || o.ps < 0 || o.cr < 0 || std::abs(o.ps - o.cr) != 1 ? y - 16 : -1;   // (1.5.1) his ES chart: the HOD / LOD table cut the "1.8x" under PS
        if (!keyRatioText(o, v.second).empty()) { if (nb >= 26 && ry > 0) kry[q] = ry; else ksd[q] = true; } }
    int kup[2] = { 0, 0 }; if (ksd[0] && ksd[1] && std::abs(kby[0] - kby[1]) < 13) { const int d2 = (13 - std::abs(kby[0] - kby[1])) / 2 + 1; kup[0] = kby[0] < kby[1] ? -d2 : d2; kup[1] = -kup[0]; }   // the PS and the CR on neighbours under 13 px apart: their two ratios a little apart
    for (const auto& v : vis) {
        const int y = v.first, i = v.second; Row r = o.rows[(size_t)i]; r.mOI = o.oiOk && mk.oi(i); r.mG = false; r.mV = mk.v(i);
        const bool keyRow = i == o.ps || i == o.cr || r.mOI || r.mV, txt = T[(size_t)i] != 0;
        const double mx = mk.mx > 0 ? mk.mx : 1;
        const int wcO = (int)std::lround(BAR_W * r.callOI / mx), wcV = (int)std::lround(BAR_W * r.callVol / mx), wpO = (int)std::lround(BAR_W * r.putOI / mx), wpV = (int)std::lround(BAR_W * r.putVol / mx);
        rect(bx, y - h - 1, bx + wcO, y - 1, C_CALL_OI); rect(bx + wcO, y - h - 1, bx + wcO + wcV, y - 1, C_CALL);
        rect(bx, y + 1, bx + wpO, y + h + 1, C_PUT_OI); rect(bx + wpO, y + 1, bx + wpO + wpV, y + h + 1, C_PUT);
        std::string tg = txt ? tags(r) : std::string();
        if (oneTag) { const size_t nl0 = tg.find('\n'); if (nl0 != std::string::npos) tg.erase(nl0); }
        const bool bdg = i == o.ps || i == o.cr, pside = putSide(o, i); const double sz = bdg || !txt || !one[(size_t)i] ? 0 : sizeOf(o, i, pside); bool szOn = sz > 0; for (int q = 0; q < 2; ++q) if ((kry[q] >= 0 && std::abs(y - kry[q]) < 14) || std::abs(y - kby[q]) < 14) szOn = szOn && bdg;   // (1.13.2) was 15: the strike 14 px off a badge kept no ratio
        const std::string szT = szOn ? sizeText(sz) : std::string(); const bool szBig = szOn && std::floor(sz * 10 + 0.5 + 1e-9) / 10 >= BIG_X - 1e-9; if (szOn) text(badgeR, y, szT, szBig ? (pside ? C_PUT : C_CALL) : C_MUT, szBig, 1, fs);   // (1.13.0)
        const int dot = dots && dots->size() == o.rows.size() && txt && one[(size_t)i] ? (*dots)[(size_t)i] : 0, side = bdg && ksd[i == o.ps ? 0 : 1] ? RATIO_W + 3 : 0, dx = bdg ? badgeL - 9 - side : badgeR - RATIO_W - 7; if (dot) { Item c; c.k = 3; c.l = dx - DOT_R; c.r = dx + DOT_R + 1; c.t = y - DOT_R; c.b = y + DOT_R + 1; c.col = c.fill = dot > 0 ? C_PUT : C_CALL; d.items.push_back(c); ++d.dots; }
        bool byK = side > 0; for (int q = 0; q < 2; ++q) byK = byK || (ksd[q] && std::abs(y - kby[q] - kup[q]) < 14);   // a PS / CR ratio stands left of its badge on this row or the next one
        int tagR = dot ? dx - DOT_R - 4 : szOn ? badgeR - RATIO_W - 3 : badgeL - 1; if (byK) tagR = std::min(tagR, badgeL - RATIO_W - 4);   // the tags stand left of them
        if (byK && !tg.empty() && tagR - 7 * (int)tg.size() < bx + std::max(wcO + wcV, wpO + wpV) + 2) tg.clear();   // (1.13.2) the ratio needs the room: the tag gives way to it, never onto the bars
        if (!tg.empty()) { const size_t nl = tg.find('\n');
            int ty2 = y; if (mk.moiP >= 0 && mk.mvP >= 0 && mk.moiP != mk.mvP) { const int oy = yOf(o.rows[(size_t)(i == mk.moiP ? mk.mvP : mk.moiP)].px), dd = std::abs(oy - y); if (dd < 13) ty2 += (y < oy ? -1 : 1) * ((13 - dd) / 2 + 1); }   // (1.11.0 review) mV and OI on neighbours of a tight grid: a little apart
            if (nl == std::string::npos) text(tagR, ty2, tg, C_TXT, false, 1, fs);
            else { text(tagR, y - 6, tg.substr(0, nl), C_TXT, false, 1, fs); text(tagR, y + 7, tg.substr(nl + 1), C_TXT, false, 1, fs); } }
        if (i == o.ps || i == o.cr) { const bool ps = i == o.ps; Item bx2; bx2.k = 0; bx2.l = badgeL; bx2.t = y - 8; bx2.r = badgeR; bx2.b = y + 7; bx2.col = ps ? C_PUT : C_CALL; bx2.fill = bx2.col; d.items.push_back(bx2);
            text((badgeL + badgeR) / 2, y, ps ? "PS" : "CR", ps ? C_BADGE_TXT_G : C_BADGE_TXT_R, true, 2, fs);
            // (1.3.0, Rassul 10:31 "put the ratio below the PS badge") the key badge's ratio to the typical strike, under it in its colour
            // (only when the rows are 26+ px apart, so it never sits on the next row)
            const std::string rt = keyRatioText(o, i); const int ry = kry[ps ? 0 : 1];
            if (!rt.empty() && ry > 0) text((badgeL + badgeR) / 2, ry, rt, ps ? C_PUT : C_CALL, true, 2, fs); else if (!rt.empty() && ksd[ps ? 0 : 1]) text(badgeL - 3, y + kup[ps ? 0 : 1], rt, ps ? C_PUT : C_CALL, true, 1, fs); }
        if (txt) text(strikeR, y, strikeText(r.k), C_MUT, false, 1, fs);
        ++d.shown;
    }
    d.ok = true; return d;
}

// the status line
inline std::string statusText(const Out& o, int dec)
{
    if (!o.ok) return "not built: " + o.why;
    std::string s = (o.dir == 0 ? std::string("no wave") : std::string(o.dir > 0 ? "up" : "down") + " wave, since " + clock12(o.tExt)) + ", strikes " + std::to_string(o.rows.size()) + " (" + std::to_string(o.inWave) + " in the wave)" + (o.oiOk ? "" : " (no OI snapshot: bars = traded today only)");
    auto one = [&](const char* nm, int i, bool interest) { if (i < 0) { s += std::string(", ") + nm + " none"; return; } const Row& r = o.rows[(size_t)i];
        char b[96]; std::snprintf(b, sizeof b, ", %s %s (%s %.0f", nm, strikeText(r.k).c_str(), interest ? "interest" : "added", interest ? (nm[0] == 'P' ? putInt(r) : callInt(r)) : (nm[0] == 'P' ? r.putAdd : r.callAdd)); s += b;
        const std::string rt = keyRatioText(o, i); s += (rt.empty() ? std::string() : ", " + rt) + ")"; };
    one("PS", o.ps, true); one("CR", o.cr, true);   // (1.4.0) both by total interest
    if (std::isfinite(o.fibC)) { char b[48]; std::snprintf(b, sizeof b, ", counter move 38.2%% %.2f", o.fibC); s += b; }
    if (o.psMv > 0) s += ", PS from bigger move " + std::to_string(o.psMv); if (o.crMv > 0) s += ", CR from bigger move " + std::to_string(o.crMv);
    { char b[64]; std::snprintf(b, sizeof b, ", 38.2%% %.2f%s", o.fib, o.kept ? ", kept (price past it, no close past it yet)" : ""); s += b; }
    if (o.oiMax >= 0) s += ", mOI " + strikeText(o.rows[(size_t)o.oiMax].k);
    if (o.vMax >= 0) s += ", mV " + strikeText(o.rows[(size_t)o.vMax].k);
    if (o.gMax >= 0) s += ", mG " + strikeText(o.rows[(size_t)o.gMax].k);
    if (o.zone) s += ", zone " + priceText(o.zLo, dec) + " - " + priceText(o.zHi, dec);
    return s;
}

}  // namespace olp
