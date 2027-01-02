// RangeRLogic.h 1.10.0 (2026-12-29 10:15 CT: + within 3 candles of the pivot; 1.9.0 2026-12-27 21:32 CT: + the close past the middle of the candle; 1.8.0 2026-12-26 11:19 CT: no colour without the POC on a 3-minute chart; 1.7.0 11:00 CT: + the 1 ATR from the pivot; 1.6.0 10:00 CT: THE TRIGGER = DEMAND / SUPPLY ON A PULLBACK, see right below; 1.5.0 2026-12-24 19:32 CT: the close past the candle's own POC is required again; 1.4.0 2026-12-21 04:42 CT: THE UNIVERSAL TRIGGER = a green candle closing above the prior candle's high, at the pivot - no expansion, no POC; 1.3.0 2026-12-18 18:42 CT: contraction no longer required; 1.2.0 11:39 CT: 6 CLOSE PAST THE CANDLE POC; 1.1.0 the universal trigger - contraction may be a smaller candle; 1.0.0 2026-12-12) - THE RANGE READ R, one copy shared by lsRangeRead / lsVolRead (VolRangeLogic 1.27.3+) and Price Wave
// (SweepCobLogic 1.92.0+). SDK-free. Tests: tests_volrange/t_vr1270.cpp (the Range pane) and tests_sweepcob/t_rr192.cpp (Price Wave).
//
// (1.6.0, Rassul 2026-12-26 10:00 CT "instead of coloring a bar with an R , we will color a range bar green when it has a badge on price and volume and
// its low is below a dnpivot high and close above its poc or red when its vice versa", 10:02 "the bar indicates demand (or supply )coming from a
// pullback", 10:03 "also only 1 green bar per pivot", 10:04 "the green bar is the buy trigger and the red bar is the sell trigger"). THE TRIGGER NOW:
//   GREEN / BUY: both strips have their box - the candle's volume at least 1.2 x the candle before's and its range at least 1.2 x ATR 8 (as it stood on the
//                candle before), each as printed with one decimal; a green candle; its low under the high of the latest DOWN pivot candle; its close at least
//                one tick above its own volume POC (not loaded = that check is skipped); the first such candle of that pivot.
//                (1.7.0, Rassul 11:00 CT "add another rule that the low has to be below 1 atr from the dnpivot low and vice versa") + its low less than 1 x ATR 8 above
//                that pivot's low (the ATR 8 of the Range strip: as it stood on the candle before). RED: its high less than 1 x ATR 8 under the up pivot's high.
//                (1.8.0, Rassul 11:19 CT "Only color the bar in the range if it closes above for green bars and vice versa", 11:20 "No closing above its poc") State::pocMust (the
//                Range pane, Price Wave's 3-minute price chart): a candle whose POC is not loaded is NOT the trigger any more (it was let through); it is asked for again
//                (rePoc) while its volume at price may still arrive, and becomes the trigger then unless its pivot already has one.
//                (1.9.0, Rassul 2026-12-27 21:32 CT "then lets add above a mid range close", on gold's green dot of 8:45 PM that closed in the bottom third) + its close above the
//                middle of its range (exactly the middle = no). RED: its close below the middle.
//                (1.10.0, Rassul 2026-12-29 10:15 CT "add another requirement that the buy or sell needs to be within 3 bars of the pivot") + the pivot candle itself or one of the 3 after it.
//                (1.11.0, Rassul 2027-01-01 19:18 CT "remove the rule about the poc") the close past the candle's own POC is gone (DS_POC): no POC is asked for, none is waited for.
//                (1.12.0, Rassul 2027-01-01 20:07 CT "if the range isnt 1.2 but it increases , we can show a smaller circle") THE SMALL TRIGGER: the range under 1.2 but the candle bigger than the one before.
//   RED / SELL:  the mirror (red, high over the low of the latest UP pivot candle).
//   Gone with it: the close past the prior candle (and until 1.10.0 the 4 candles from the pivot). Decided at the candle's close, never repainted. Used by the Range
//   pane's colours and Price Wave's Buy / Sell (State::rv); lsBreakout's and lsCobSignal's recorded Revs keep the 1.5.0 checks (they do not read rv).
//   State::ds = false (tests) keeps the 1.5.0 rule described below.
//
// Rassul 2026-12-12 17:18 CT "require Price Waves R to have Range reads R" (17:2x: the blue dot with it, 3-minute charts only): Price Wave works
// out the Range Read R itself with this code, so its R / blue dot needs a Range Read R on the same candle, same colour, even with no Range pane.
// 17:24 CT "for green, require a close above prior bar high and vice versa for red".
//
// (1.1.0, Rassul 2026-12-18 09:55-10:01 CT) "we will call condtion 1 expansion and condition 2 contraction. condition 3 is color . condition 4
// is pivot", "call 5 strong close. so basically the trigger looks for expansion after contraction from a pivot and confirms with a strong close",
// "we will use this as a universal trigger": Price Wave's R after its pullback tests is this R too (SweepCobLogic 2.8.0 markRev).
// (1.4.0, Rassul 2026-12-21 04:42 CT "update universal trigger to green bar , close above high and vice versa"): the trigger is now
//   3 COLOUR + 5 STRONG CLOSE at the 4 PIVOT - a green candle that closes above the prior candle's high (red: closes below the prior candle's
//   low), within 4 candles of the pivot, its low back under the pivot candle's high and within 1 x ATR 8 of the pivot low (as before - without
//   the pivot every green candle closing above the prior high would fire). 1 EXPANSION is switched off (EXPANSION_ON below) in every use; the text
//   below describes its old rule. (6 CLOSE PAST THE CANDLE POC was off too, 1.4.0 only.)
// (1.5.0, Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for bullish and vice
// versa."): 6 CLOSE PAST THE CANDLE POC is on again (POC_ON below) in every use: Price Wave's R / Buy / Sell after its tests, the Range pane R,
//   lsBreakout's PB Rev, lsCobSignal's Mub / Mdb / Rev. The trigger = 3 COLOUR + 5 STRONG CLOSE + 6 CLOSE PAST THE CANDLE POC at the 4 PIVOT.
// THE RULE (decided at the candle's close, never repainted):
//   ATR 3 / ATR 8 = the exponential average of the true range (alpha 2 / (n + 1), seeded with the first true range), in whole ticks;
//   1 EXPANSION:   the candle's range (whole ticks) bigger than the candle before's and above ATR 3, ATR 3 above ATR 8;
//   2 CONTRACTION: removed in 1.3.0 (was: on the candle before ATR 3 below ATR 8, or (1.1.0) that candle smaller than the one before it);
//   3 COLOUR, 4 PIVOT, 5 STRONG CLOSE: below;
//   R green:    a green candle (close > open) passing the range test whose low is under the high of the latest DOWN pivot candle, the pivot
//               candle or one of the 3 after it (4 candles counting the pivot), its low at most 1 x ATR 8 (on the R candle) above the pivot low,
//               and it CLOSES ABOVE THE PRIOR CANDLE'S HIGH;
//   R red:      the mirror (red candle, high over the low of the latest UP pivot candle, at most 1 x ATR 8 under the pivot high, closes below
//               the prior candle's low);
//   PIVOTS:     Price Wave's 3-bar High / Low ZigZag (swc::Engine::addBar) over the live bars, as it stands at the close: in an up-leg the latest
//               down pivot is the leg's confirmed low, the latest up pivot the leg's highest candle so far (the down-leg mirror);
//   6 CLOSE PAST THE CANDLE POC (1.2.0, Rassul 2026-12-18 11:39 CT "i want to add 1 more thing about the universal trigger .. for bullish , price
//               needs to close above the poc of the candle and vice versa for bearish"; 12:1x "Skip the POC check" when it is not known): green = the
//               close at least one tick above the candle's own volume POC (IRT's volume at price), red = at least one tick below it; a candle whose
//               volume at price is not loaded (Acc::poc(i) NAN / missing) skips this check;
//   at most one R per pivot (the first); a candle failing the checks does not use the pivot's R up.
// The host stores the candle first, then calls add(); Acc gives size(), v(i) (range in whole ticks, 0 = none), h / l / o / c (i), dead(i), and
// optionally (1.2.0) poc(i) = the candle's volume POC price (NAN = not known; asked only for a candle that passed 1 - 5).
#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

namespace rgr {

static const char* const VERSION = "1.12.0";   // 1.12.0 (Rassul 2027-01-01 20:07 CT "if the range isnt 1.2 but it increases , we can show a smaller circle"): State::sm, the small trigger - every rule of the trigger, but the range strip under BOX_X and the candle bigger than the one before it; the first of its pivot, none after the pivot's trigger; it never takes the trigger's place. The Range pane does not colour it
// was static const char* const VERSION = "1.11.0";   // 1.11.0 (Rassul 2027-01-01 19:18 CT "remove the rule about the poc", on crude's Dec 30 8:03 PM candle that closed exactly at its own POC): DS_POC - the trigger does not look at the candle's own POC any more
// was static const char* const VERSION = "1.10.0";   // 1.10.0 (Rassul 2026-12-29 10:15 CT "add another requirement that the buy or sell needs to be within 3 bars of the pivot"): DS_BARS
// was static const char* const VERSION = "1.9.0";   // 1.9.0 (Rassul 2026-12-27 21:32 CT "then lets add above a mid range close"): demand / supply - the close past the middle of the candle's range
// was static const char* const VERSION = "1.8.1";   // 1.8.1 (2026-12-26, the review Rassul asked for at 16:23 CT): a candle waits while an earlier candle of the same pivot still waits for its POC (both hosts then pick the same one, whatever order the POCs load in); rePoc stops at a time limit
// was static const char* const VERSION = "1.8.0";   // 1.8.0 (Rassul 2026-12-26 11:19 CT "Only color the bar in the range if it closes above for green bars and vice versa", 11:20 "No closing above its poc"): pocMust - no POC, no trigger
// was static const char* const VERSION = "1.7.0";   // 1.7.0 (Rassul 2026-12-26 11:00 CT "add another rule that the low has to be below 1 atr from the dnpivot low and vice versa"): the trigger's low less than 1 x ATR 8 above the down pivot's low (red: its high less than 1 x ATR 8 under the up pivot's high)
#ifndef RGR_DS_BARS
#define RGR_DS_BARS 3
#endif
#ifndef RGR_DS_POC
#define RGR_DS_POC false
#endif
static const bool DS_POC = RGR_DS_POC;    // (1.11.0) true = the 1.6.0 - 1.10.0 rule: the trigger closes past its own volume POC (lsBreakout's and lsCobSignal's recorded Revs keep theirs: POC_ON)
static const int DS_BARS = RGR_DS_BARS;   // (1.10.0) the trigger at most this many candles after its pivot candle (0 = the pivot candle itself)
#ifndef RGR_SMALL
#define RGR_SMALL true
#endif
static const bool SMALL_ON = RGR_SMALL;   // (1.12.0)
static const double DS_ATR = 1.0;         // (1.7.0) in ATR 8 as it stood on the candle before (the Range strip's); 0 = no limit
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (Rassul 2026-12-26 10:00 - 10:04 CT, range_bar_new_color_fit.html): the trigger = demand / supply on a pullback (the head of this file)
#ifndef RGR_DS
#define RGR_DS true
#endif
static const bool DS_ON = RGR_DS;         // (1.6.0) the new trigger; -DRGR_DS=false (tests of the 1.5.0 rule only)
static const double BOX_X = 1.2;          // (1.6.0) a strip's box from here up, on the number as printed (one decimal)
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (Rassul 2026-12-24 19:32 CT "update R on the range to also include the condition of a close above the bars poc for bullish and vice versa."): the CANDLE-POC close is on again (POC_ON = true) - green closes at least one tick above the candle's own volume POC, red at least one tick below; not known = skipped; EXPANSION stays off
static const bool EXPANSION_ON = false;   // (1.4.0) condition 1: the candle bigger than the one before and than ATR 3, ATR 3 over ATR 8 - off
static const bool POC_ON = true;          // (1.5.0) condition 6: the close past the candle's own volume POC - on (asked only for a candle that passed the others)   // was false (1.4.0)
// was static const char* const VERSION = "1.4.0";   // 1.4.0 (Rassul 2026-12-21 04:42 CT "update universal trigger to green bar , close above high and vice versa"): the trigger = colour + close past the prior candle's high / low at the pivot; EXPANSION and the CANDLE-POC close are off (EXPANSION_ON / POC_ON = false)
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (Rassul 2026-12-18 18:33 CT "remove the condition that the bar before the buy bar is smaller than the bar before it.. do you understand"): 18:42 "no , i am saying that contraction is not required"): CONTRACTION (condition 2) is removed - no ATR 3 / ATR 8 test on the candle before and no smaller-candle test (1.1.0); the trigger = expansion, colour, pivot, strong close, close past the candle POC - in every use of the universal trigger (Price Wave Buy / Sell, Range pane R, lsBreakout PB Rev, Cob Signal Mub / Mdb / Rev)
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (Rassul 2026-12-18 11:39 CT, 12:1x answers): 6 CLOSE PAST THE CANDLE POC (green above it, red below it, by a tick or more; not known = skipped)
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (Rassul 2026-12-18 09:55-10:01 CT, range-r-contraction mockup): CONTRACTION may also be the candle before being smaller than the one before it; "we will use this as a universal trigger"
// was static const char* const VERSION = "1.0.0";
static const int EA_FAST = 3, EA_SLOW = 8, ZZ_REV = 3;   // the ATR lengths; the ZigZag's 3 bars (swc REV_BARS)
static const int R_MAX_BARS = 3; static const double R_MAX_ATR = 1.0;   // an R within 4 candles counting the pivot, within 1 x ATR 8 of the pivot low / high

static const int PEND_TRIES = 60;   // (1.8.0) how often a missing POC is asked for again (the hosts: every 5 s = 5 minutes)
struct State {
    bool ds = DS_ON;   // (1.6.0) kept across resetR; false (tests only) = the 1.5.0 rule
    bool pocMust = false;   // (1.8.0) kept across resetR: a candle whose POC is not known is not the trigger (the host sets it where it reads the POC of every candle that can be shown)
    struct Pend { int i, d, p, t = 0; Pend(int i_ = 0, int d_ = 0, int p_ = 0) : i(i_), d(d_), p(p_) {} }; std::vector<Pend> pend;   // (1.8.0) the candles that pass everything but have no POC yet
    std::vector<double> A3, A8; int eaN = 0, eaFirst = -1;    // per candle; a dead candle keeps the value before; eaN = live candles fed, eaFirst = the first one
    std::vector<int> pUp, pDn; std::vector<signed char> rv, sm;   // (1.12.0) sm = the small trigger (+1 / -1 / 0)   // per candle at its close: the latest down / up pivot (index, -1 none); the R (+1 / -1 / 0)
    std::vector<int> zx; int zd = 0, zStart = 0, zExt = 0, rUp = -1, rDn = -1, mUp = -1, mDn = -1;   // the ZigZag over the live candles (zx = their indexes); the pivot of the last green / red R
    void resetR() { A3.clear(); A8.clear(); eaN = 0; eaFirst = -1; pUp.clear(); pDn.clear(); rv.clear(); sm.clear(); mUp = -1; mDn = -1; zx.clear(); zd = 0; zStart = 0; zExt = 0; rUp = -1; rDn = -1; pend.clear(); }
    int rAt(int i) const { return i >= 0 && i < (int)rv.size() ? rv[(size_t)i] : 0; }
    int sAt(int i) const { return i >= 0 && i < (int)sm.size() ? sm[(size_t)i] : 0; }   // (1.12.0)
};

// the true range of a candle against the last real close (prevC is updated); 0 for a dead candle
inline double trueRange(double& prevC, double h, double l, double c, bool dead) {
    const double r = std::isfinite(h - l) && h > l ? h - l : 0.0;
    const double tr = dead ? 0.0 : std::isfinite(prevC) ? std::max(r, std::max(std::fabs(h - prevC), std::fabs(l - prevC))) : r;
    if (!dead && std::isfinite(c)) prevC = c;
    return tr;
}
// a candle's range in whole ticks (equal ranges compare equal), 0 = none
inline double ticksOf(double h, double l, double tick) { const double r = h - l; if (!std::isfinite(r) || r <= 0) return 0.0; return tick > 0 ? (double)std::llround(r / tick) : r; }

// (1.2.0) 6: the candle's volume POC (Acc::poc when the host gives one, else NAN = not known) and the close past it by a whole tick
template <class Acc> auto accPoc(const Acc& a, int i, int) -> decltype(a.poc(i)) { return a.poc(i); }
template <class Acc> double accPoc(const Acc&, int, long) { return NAN; }
inline bool closePastPoc(double c, double poc, int d, double tick) {
    if (!POC_ON) return true;   // (1.4.0) the switch: on again since 1.5.0
    if (!std::isfinite(poc) || !(poc > 0) || !std::isfinite(c)) return true;   // not known: skipped (Rassul 12:1x "Skip the POC check")
    if (!(tick > 0)) return d > 0 ? c > poc : c < poc;
    const long long ct = std::llround(c / tick), pt = std::llround(poc / tick);   // whole ticks (IRT's POC is a float: 4143.4 = 4143.3999...)
    return d > 0 ? ct > pt : ct < pt;
}
template <class Acc> bool pocOk(const Acc& a, int i, int d, double tick) { return !POC_ON || closePastPoc(a.c(i), accPoc(a, i, 0), d, tick); }   // (1.4.0) switched off the POC is not even asked
// (1.9.0) green: the close above the middle of the candle's high and low, red: below it (whole ticks; exactly the middle = no)
inline bool pastMid(double h, double l, double c, int d, double tick) {
    if (!std::isfinite(h) || !std::isfinite(l) || !std::isfinite(c)) return false;
    if (!(tick > 0)) return d > 0 ? 2 * c > h + l : 2 * c < h + l;
    const long long c2 = 2 * std::llround(c / tick), m2 = std::llround(h / tick) + std::llround(l / tick); return d > 0 ? c2 > m2 : c2 < m2;
}
// (1.6.0) the two strips' numbers of candle i: its volume / the volume of the candle before; its range / ATR 8 as it stood on the candle before. NAN = none
inline double printed(double r) { return r < 9.95 ? std::floor(r * 10 + 0.5) / 10 : std::min(99.0, std::floor(r + 0.5)); }
inline bool boxed(double r) { return std::isfinite(r) && printed(r) >= BOX_X - 1e-9; }
template <class Acc> auto accVol(const Acc& a, int i, int) -> decltype(a.vol(i)) { return a.vol(i); }
template <class Acc> double accVol(const Acc&, int, long) { return NAN; }   // a host without volume: no trigger
template <class Acc> double volRatio(const Acc& a, int i) {
    if (i < 1 || i >= a.size() || a.dead(i) || a.dead(i - 1)) return NAN;
    const double v = accVol(a, i, 0), b = accVol(a, i - 1, 0); return std::isfinite(v) && std::isfinite(b) && v >= 0 && b > 0 ? v / b : NAN;
}
template <class Acc> double rangeRatio(const State& s, const Acc& a, int i) {
    const int k = i - 1; if (i < 1 || i >= a.size() || a.dead(i) || a.dead(k) || s.eaN <= 0 || s.eaFirst < 0 || k - s.eaFirst < EA_SLOW - 1 || k >= (int)s.A8.size()) return NAN;
    const double v = a.v(i), b = s.A8[(size_t)k]; return std::isfinite(v) && std::isfinite(b) && v >= 0 && b > 0 ? v / b : NAN;   // both in whole ticks
}
template <class Acc> bool rangeTest(const State& s, const Acc& a, int i) {
    if (i < 1 || i >= a.size() || i >= (int)s.A3.size() || i >= (int)s.A8.size() || a.dead(i) || a.dead(i - 1)) return false;
    const size_t k = (size_t)i;
    // EXPANSION: bigger than the candle before and than ATR 3, ATR 3 above ATR 8.
    // (1.3.0, Rassul 2026-12-18 18:33-18:42 CT "remove the condition that the bar before the buy bar is smaller than the bar before it",
    // "no , i am saying that contraction is not required") CONTRACTION is no longer a condition (neither ATR 3 under ATR 8 on the candle
    // before nor that candle smaller than the one before it)
    if (!EXPANSION_ON) return true;   // (1.4.0) off: only the bounds / live-candle checks above
    return a.v(i) > a.v(i - 1) && a.v(i) > s.A3[k] + 1e-9 && s.A3[k] > s.A8[k] + 1e-12;
}

// (1.7.0) candle i's low is less than DS_ATR x ATR 8 above the low of the down pivot p (d = 1); its high less than that under the high of the up pivot p (d = -1); ATR 8 of the candle before
template <class Acc> bool nearPivot(const State& s, const Acc& a, int i, int p, int d, double tick) {
    if (i - p > DS_BARS) return false;   // (1.10.0)
    if (!(DS_ATR > 0)) return true;
    if (i < 1 || p < 0 || i - 1 >= (int)s.A8.size()) return false;
    const double x = d > 0 ? a.l(i) - a.l(p) : a.h(p) - a.h(i); return (tick > 0 ? (double)std::llround(x / tick) : x) < DS_ATR * s.A8[(size_t)i - 1] - 1e-9;   // both in whole ticks
}

// at the close of candle i = a.size() - 1 (already stored by the host): tr = its true range in price (0 when dead)
template <class Acc> void add(State& s, const Acc& a, double tick, bool dead, double tr) {
    const int i = a.size() - 1; if (i < 0) return;
    if (dead) { s.A3.push_back(s.A3.empty() ? 0.0 : s.A3.back()); s.A8.push_back(s.A8.empty() ? 0.0 : s.A8.back());   // a dead candle keeps the pivots before it
        s.pUp.push_back(s.pUp.empty() ? -1 : s.pUp.back()); s.pDn.push_back(s.pDn.empty() ? -1 : s.pDn.back()); s.rv.push_back(0); s.sm.push_back(0); return; }
    const double t = tick > 0 ? tr / tick : tr;
    if (s.eaN == 0) { s.A3.push_back(t); s.A8.push_back(t); s.eaFirst = i; }
    else { s.A3.push_back(s.A3.back() + 2.0 / (EA_FAST + 1) * (t - s.A3.back())); s.A8.push_back(s.A8.back() + 2.0 / (EA_SLOW + 1) * (t - s.A8.back())); }
    ++s.eaN;
    s.zx.push_back(i); const int j = (int)s.zx.size() - 1;   // Price Wave's ZigZag (swc::Engine::addBar), over the live candles
    auto H = [&](int k) { return a.h(s.zx[(size_t)k]); }; auto L = [&](int k) { return a.l(s.zx[(size_t)k]); };
    if (j == 1) { s.zd = H(1) >= H(0) ? 1 : -1; s.zExt = 0; s.zStart = 0; }
    if (j >= 1) {
        if (s.zd > 0) { if (H(j) > H(s.zExt)) s.zExt = j;
            else if (j >= ZZ_REV && j != s.zExt) { double m = L(j - 1); for (int q = 2; q <= ZZ_REV; ++q) m = std::min(m, L(j - q)); if (L(j) < m) { s.zStart = s.zExt; s.zExt = j; s.zd = -1; } } }
        else { if (L(j) < L(s.zExt)) s.zExt = j;
            else if (j >= ZZ_REV && j != s.zExt) { double m = H(j - 1); for (int q = 2; q <= ZZ_REV; ++q) m = std::max(m, H(j - q)); if (H(j) > m) { s.zStart = s.zExt; s.zExt = j; s.zd = 1; } } }
    }
    int pu = -1, pd = -1; if (s.zd != 0) { pu = s.zx[(size_t)(s.zd > 0 ? s.zStart : s.zExt)]; pd = s.zx[(size_t)(s.zd < 0 ? s.zStart : s.zExt)]; }
    s.pUp.push_back(pu); s.pDn.push_back(pd);
    int r = 0, sm = 0;
    if (s.ds) {   // (1.6.0) demand / supply on a pullback
        const int d = a.c(i) > a.o(i) ? 1 : a.c(i) < a.o(i) ? -1 : 0, p = d > 0 ? pu : pd; int& used = d > 0 ? s.rUp : s.rDn;
        const double rg = rangeRatio(s, a, i); const bool big = boxed(rg), grew = !big && SMALL_ON && !(POC_ON && DS_POC) && std::isfinite(rg) && i > 0 && !a.dead(i - 1) && a.v(i) > a.v(i - 1) + 1e-9;   // (1.12.0) both in whole ticks
        if (d && p >= 0 && p != used && (d > 0 ? a.l(i) < a.h(p) : a.h(i) > a.l(p)) && (big || grew) && boxed(volRatio(a, i)) && nearPivot(s, a, i, p, d, tick) && pastMid(a.h(i), a.l(i), a.c(i), d, tick)) {
            if (!big) { int& m = d > 0 ? s.mUp : s.mDn; if (p != m) { m = p; sm = d; } } else {   // (1.9.0) pastMid
            const bool pc = POC_ON && DS_POC; const double q = pc ? accPoc(a, i, 0) : NAN;   // (1.8.0) asked once, last; (1.11.0) not at all
            bool w8 = false; for (const State::Pend& z : s.pend) if (z.p == p && z.d == d) w8 = true;   // (1.8.1) an earlier candle of this pivot still waits: this one after it
            if (pc && s.pocMust && (w8 || !(std::isfinite(q) && q > 0))) s.pend.push_back(State::Pend(i, d, p));
            else if (!pc || closePastPoc(a.c(i), q, d, tick)) { r = d; used = p; } } }
        s.rv.push_back((signed char)r); s.sm.push_back((signed char)sm); return; }
    if (rangeTest(s, a, i)) { const size_t k = (size_t)i;
        const double a8 = R_MAX_ATR * (tick > 0 ? s.A8[k] * tick : s.A8[k]) + 1e-9;   // 1 x ATR 8 on this candle, in price
        if (a.c(i) > a.o(i) && pu >= 0 && pu != s.rUp && a.l(i) < a.h(pu) && i - pu <= R_MAX_BARS && a.l(i) - a.l(pu) <= a8 && a.c(i) > a.h(i - 1) && pocOk(a, i, 1, tick)) { r = 1; s.rUp = pu; }
        else if (a.c(i) < a.o(i) && pd >= 0 && pd != s.rDn && a.h(i) > a.l(pd) && i - pd <= R_MAX_BARS && a.h(pd) - a.h(i) <= a8 && a.c(i) < a.l(i - 1) && pocOk(a, i, -1, tick)) { r = -1; s.rDn = pd; } }
    s.rv.push_back((signed char)r); s.sm.push_back(0);
}

// (1.8.0) asks again for the POC of the candles that had none; one that is known now and right becomes the trigger of its pivot, unless a later candle of that pivot already is (a decided
// candle never changes). Candles before index lo are given up. Returns true when a candle was added
template <class Acc> bool rePoc(State& s, const Acc& a, double tick, int lo, int maxMs = 30) {   // (1.8.1) maxMs: the rest on the next pass
    const auto t0 = std::chrono::steady_clock::now();
    bool any = false; size_t w = 0, next = (size_t)-1;
    for (size_t k = 0; k < s.pend.size(); ++k) { State::Pend e = s.pend[k]; if (e.i < lo || e.i >= a.size() || e.i >= (int)s.rv.size()) continue;
        {   bool w8 = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count() >= maxMs; if (w8 && next == (size_t)-1) next = w; for (size_t j = 0; j < s.pend.size() && !w8; ++j) if (j < w || j > k) w8 = s.pend[j].p == e.p && s.pend[j].d == e.d && s.pend[j].i < e.i; if (w8) { s.pend[w++] = e; continue; } }   // (1.8.1) after the earlier ones of its pivot
        const double q = accPoc(a, e.i, 0); if (!(std::isfinite(q) && q > 0)) { if (++e.t < PEND_TRIES) s.pend[w++] = e; continue; }   // (review) given up after PEND_TRIES
        if (!closePastPoc(a.c(e.i), q, e.d, tick)) continue;
        const std::vector<int>& pv = e.d > 0 ? s.pUp : s.pDn; bool taken = false; const int n = (int)std::min(s.rv.size(), pv.size());
        for (int j = e.i; j >= 0 && pv[(size_t)j] == e.p && !taken; --j) taken = s.rv[(size_t)j] == e.d;
        for (int j = e.i + 1; j < n && pv[(size_t)j] == e.p && !taken; ++j) taken = s.rv[(size_t)j] == e.d;
        if (taken) continue;
        s.rv[(size_t)e.i] = (signed char)e.d; if (!pv.empty() && pv.back() == e.p) (e.d > 0 ? s.rUp : s.rDn) = e.p; any = true; }
    s.pend.resize(w); if (next != (size_t)-1 && next < w) std::rotate(s.pend.begin(), s.pend.begin() + (long)next, s.pend.end()); return any;
}

}  // namespace rgr
