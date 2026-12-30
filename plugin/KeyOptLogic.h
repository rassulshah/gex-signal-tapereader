// PURPOSE (Rassul 2026-12-29 20:30 CT, keep it in mind whenever this is worked on, sharpened or improved): the options profile on the RIGHT finds the MAJOR CR and PS in the book, near levels, that can cause a trend reversal.
// Judge every change by that: does it name the strike big enough, and near enough to a key level, to turn the trend? The local CR / PS of a wave is the left profile's job (OptLeftLogic.h).
// KeyOptLogic.h 1.2.0 (2026-12-22, Limit Profile 2.99.0; 1.1.0 = 2.98.0, 1.0.0 = 2.97.0) - PS / CR on the Key Levels badges: the put interest (support) under a key
// level below price, the call interest (resistance) at a key level above price, from MenthorQ's open interest + today's volume.
// Rassul 2026-12-21 14:23 CT "do you already identify put and call interest at major key levels ?", 14:26 "maybe we can call the badge
// PS-L and CR-L .. show mockup", 14:39 "just keep PS and CR instead of PS-L ... since you will use the levels profile to show the levels
// with high put and call interest", 14:39 "are you also checking around the level in case the call or put interest is not at the level
// exactly ?", his pick "B: on line 2" (mockup key-levels-ps-cr-150px-A-vs-B.png): line 1 = the level badge as before, line 2 =
// "PS 9.6x" (green) / "CR 1.6x" (red) under it; 14:48 "you can also have indications like V>OI, in smaller font and abreviate the amount
// also like 1.1k": then the strike's amount (OI + today, "31k", "1.1k") and "V>OI" (smaller, grey) when today's volume at that strike
// is bigger than its open interest (new positions - e.g. put writing).
// The rule (mockup key-levels-psl-crl-mockup.html, real 12-21 data):
//   side      a level at or below price -> PS (PUT interest), above price -> CR (CALL interest)
//   strikes   every MenthorQ strike within ONE strike step of the level (5 in ES / GC), only strikes below price for PS / above price
//             for CR (a wall at the current price is neither); a strike belongs to ONE level - the nearest (ties: the first level)
//   interest  open interest (OVOP / OVOC, all expiries) + today's volume (puts = OVP, calls = OVH - OVP) of the newest grid
//   ratio     the level's biggest owned strike / the median interest on that side of the strikes NEAR PRICE (within NEAR_STEPS = 8
//             strike steps; 1.1.0, Rassul 2026-12-21 18:01 CT "why are there so many PS and CR ?" -> his pick "Near price": against the
//             whole MenthorQ list the small far strikes made nearly every strike near price 1.8-2.1x, so every level had a badge; near price
//             only a real wall stands out - ES 12-21 2:33 PM: AsiaHI 7400 5.8x, the others 1.0-1.3x); shown at 1.5x or more (the rounded
//             ratio, so a "1.5x" is never hidden)
//   fresh     nothing while MenthorQ is signed out or the grid is over 30 min old in market hours (the Options columns' rule:
//             after 15:15 CT / weekends a grid from 13:00+ of the last trading day is the close, not stale)
// File rows (LRA-Dealer-<MKT>.csv, dealer_irt.py file 2.5 / 2.6): OVK|k,k,..  OVH|sod|date|vol,..  OVP|sod|date|puts,..  (one pair per
// grid, oldest first)  OVOP|sod|date|put OI,..  OVOC|sod|date|call OI,..  (the newest grid). Strikes are MenthorQ's: the caller passes
// level prices and the last price already minus the chart's contract offset.
// 1.2.0 (Rassul 2026-12-22 09:29 CT "there should be 1 put support and 1 cr and then they are mentioned in the read on top"): walls() picks ONE
//   PS (the most put interest at a strike below price) and ONE CR (the most call interest at a strike above price) within NEAR_STEPS strike
//   steps of price, key level there or not, on screen or not. The key level nearest to that strike (within one step) names it. (1.7.0: 1.5x or more, else none; beyond a normal day at half its size.)
//   assign() (one per level) stays for the tests and the old rule.
//   No flicker: the last pick stays until another strike has 10% more, and keeps its side within 0.2 step of price.
// Independent review (REVIEW-297): no flicker - a level keeps its side while price is within 0.2 strike step of it (prevSide), and a
// shown line stays until the ratio is under 1.3x (HIDE_X); the host plans the badges exactly as 2.96.0 and adds line 2 only where it
// keeps every level 2.96.0 showed (chooseTwo: a line 2 that would drop a badge or add an edge row is not drawn). Amounts round half up.
// SDK-free; tests_lqz/t_kol.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "OptVolLogic.h"   // (1.4.1) closedGrid

namespace kol {

static const char* const VERSION = "1.7.0";   // 1.7.0 (Rassul 2026-12-30 10:54 CT on ES 7408, "i dont think you are marketing put support right.. see options levels profile": PS 7384 with 67k puts, 1.1x, was marked and 7359 with 213k, 3.3x, was not - 50 points away, 4 past the 46 it looked): the one PS / CR within a WHOLE normal day (was three quarters); up to one and a half a strike that is twice as big as the biggest within the day, or alone; and never under 1.5x as printed (was: no minimum, "there is always one of each")
// was static const char* const VERSION = "1.6.3";   // 1.6.3 (Rassul 2026-12-29 19:58 CT on gold 3560, "the left was right  because you cannot have ps so close to the top , so it was cr"; 20:01 "so you are using the exsitin g logic on the left"): endSide; 1.6.2 (never installed) is out. 1.6.1 (2026-12-29, Rassul 19:02 CT on his gold chart, 3560: "1 says cr the other says PS , should that also be CR?"): a PS / CR price went through is gone at the FIRST close beyond it (was: the second), as the Options Profile and the level ratios see the strike. 1.6.0 (2026-12-29, Rassul 18:25 CT "add the ratio to the levels also"): Walls.typP / typC - the average strike the PS / CR ratio compares with, for the other levels. 1.5.0 (2026-12-29, the review): holdPs / holdCr - the PS / CR stays while price sweeps it
// was static const char* const VERSION = "1.4.1";   // (1.4.1, 2026-12-23 review) fresh: the last close also after a noon close and over a holiday (ovl::closedGrid). (1.4.0, Rassul 2026-12-23 08:38-08:40 CT "why is ps that , when there is more below , near onl", "yes, make sure you calculate the badges correctly") the one PS / CR within THREE QUARTERS of a normal day (was half); of two about as big (within 10%) the one at a key level; the ratio = against the AVERAGE strike within one normal day of price (the median over 8 strike steps was 1 - 5 contracts in NQ and HG, where most strikes are empty: "464x", "243x"). was "1.3.0" (1.3.0, 2026-12-22 evening) the one PS / CR within HALF A NORMAL DAY'S RANGE of price (the caller's win; 8 strike steps was 0.1 day in NQ and 1.2-1.8 days in HG, NG, EU: a PS price never reaches). was "1.2.0" was "1.1.0" (2.98.0: one per key level), "1.0.0" (2.97.0: the typical strike = the whole list)
static const size_t MAX_K = 200;
static const double SHOW_X = 1.5;              // the rounded ratio that shows the line
static const double HIDE_X = 1.3;              // (review) a shown line stays down to this rounded ratio
static const double SIDE_DEAD = 0.2;           // (review) strike steps: inside this distance a level keeps its previous side
static const long long STALE_S = 1800;         // 30 min (the Options columns' mqStale)
static const int NEAR_STEPS = 8;               // (1.1.0) the typical strike: the strikes within 8 strike steps of price

inline long long daysFromCivil(int y, int m, int d)   // days since 1970-01-01 (Howard Hinnant)
{
    y -= m <= 2 ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

// the newest grid's numbers, in the OVK strike order
struct Grid {
    std::vector<double> k, vol, put, oiP, oiC, gex;   // gex: (2026-12-22, the mG tag) net GEX per strike, OVG row; empty = none in the file
    std::string src;                           // (2026-12-22, "we will use spx conversion" / "do the same thing for ndx to nq too") "SPX" / "NDX": the file's OVSRC row, the
                                               // index chain at the future's prices; empty = the future's own chain
    long long key = 0;                         // CT time key of the newest OVH row (days * 86400 + sec of day, = ovl::ctKey)
    bool ok() const {
        const size_t n = k.size();
        return n > 0 && vol.size() == n && put.size() == n && oiP.size() == n && oiC.size() == n && key > 0;
    }
};

inline bool splitNums(const std::string& s, std::vector<double>& out, size_t cap)
{
    out.clear(); size_t i = 0;
    while (i <= s.size()) {
        const size_t j = std::min(s.find(',', i), s.size());
        const std::string tok = s.substr(i, j - i); if (tok.empty()) return false;
        char* e = nullptr; const double x = std::strtod(tok.c_str(), &e);
        if (!e || *e != 0 || !std::isfinite(x)) return false;
        out.push_back(x); if (out.size() > cap) return false;
        i = j + 1; if (j == s.size()) break;
    }
    return !out.empty();
}

// "<TAG>|sod|date|v,v,.." -> key + values (false = malformed)
inline bool parseRow(const std::string& ln, size_t tagLen, long long& key, std::vector<double>& v)
{
    const size_t a = ln.find('|', tagLen); if (a == std::string::npos || a == tagLen) return false;
    const size_t b = ln.find('|', a + 1); if (b == std::string::npos) return false;
    char* e = nullptr; const std::string sodS = ln.substr(tagLen, a - tagLen); const long long sod = std::strtoll(sodS.c_str(), &e, 10);
    if (!e || *e != 0 || sod < 0 || sod >= 86400) return false;
    int y = 0, mo = 0, d = 0; if (std::sscanf(ln.substr(a + 1, b - a - 1).c_str(), "%d-%d-%d", &y, &mo, &d) != 3 || y < 2000 || mo < 1 || mo > 12 || d < 1 || d > 31) return false;
    if (!splitNums(ln.substr(b + 1), v, MAX_K)) return false;
    key = daysFromCivil(y, mo, d) * 86400LL + sod;
    return true;
}

// feed every line of the dealer file; finish() gives the newest grid (or an empty Grid when a needed row is missing / malformed)
struct Parser {
    std::vector<double> k, lastV, lastP, oiP, oiC; long long lastKey = 0, pKey = -1; bool bad = false; std::string src; std::vector<double> gex; long long gKey = -1;
    void line(const std::string& ln) {
        if (ln.compare(0, 4, "OVK|") == 0) { std::vector<double> x; if (!splitNums(ln.substr(4), x, MAX_K)) { bad = true; return; }
            for (size_t i = 1; i < x.size(); ++i) if (!(x[i] > x[i - 1])) { bad = true; return; }
            k.swap(x); lastV.clear(); lastP.clear(); oiP.clear(); oiC.clear(); gex.clear(); gKey = -1; lastKey = 0; pKey = -1; return; }
        if (ln.compare(0, 6, "OVSRC|") == 0) {   // "OVSRC|SPX|ratio|sod|date|gap": 2 - 6 capital letters or '+' (2026-12-22 17:00: "GC+GLD", both chains added), anything else is ignored
            const size_t e = std::min(ln.find('|', 6), ln.size()); src = ln.substr(6, e - 6); if (src.size() < 2 || src.size() > 6) src.clear();
            for (char c : src) if ((c < 'A' || c > 'Z') && c != '+') { src.clear(); break; }
            return; }
        std::vector<double> v; long long key = 0;
        if (ln.compare(0, 4, "OVH|") == 0) { if (!parseRow(ln, 4, key, v) || v.size() != k.size()) { bad = true; return; }
            if (key >= lastKey) { lastKey = key; lastV.swap(v); lastP.clear(); pKey = -1; } return; }
        if (ln.compare(0, 4, "OVP|") == 0) { if (!parseRow(ln, 4, key, v) || v.size() != k.size()) return;   // a bad OVP row: no puts for it
            if (key == lastKey) { lastP.swap(v); pKey = key; } return; }
        if (ln.compare(0, 4, "OVG|") == 0) { if (parseRow(ln, 4, key, v) && v.size() == k.size()) { gex.swap(v); gKey = key; } return; }   // a bad OVG row: no mG
        const bool p = ln.compare(0, 5, "OVOP|") == 0, c = !p && ln.compare(0, 5, "OVOC|") == 0;
        if (!p && !c) return;
        if (!parseRow(ln, 5, key, v) || v.size() != k.size()) return;
        (p ? oiP : oiC).swap(v);
    }
    Grid finish() const {
        Grid g; if (bad || k.empty() || lastV.size() != k.size() || pKey != lastKey || lastP.size() != k.size() || oiP.size() != k.size() || oiC.size() != k.size()) return g;
        g.k = k; g.vol = lastV; g.put = lastP; g.oiP = oiP; g.oiC = oiC; g.key = lastKey; g.src = src; if (gKey == lastKey) g.gex = gex; return g;
    }
};

// usable now? (the Options columns' rule: signed out = never; stale = over 30 min old unless MenthorQ is closed and the grid is the close)
inline bool fresh(long long gridKey, long long nowKey, bool signedOut)
{
    if (signedOut || gridKey <= 0 || nowKey <= 0) return false;
    const long long ageS = nowKey - gridKey; if (ageS < -300) return false;   // a grid from the future (clock / file mix-up): not used
    if (ageS <= STALE_S) return true;
    return ovl::closedGrid(gridKey, nowKey);   // (1.4.1) also after a noon close and over a holiday
}

struct Chip {
    bool on = false, ps = false; double k = std::nan(""); double interest = 0, oi = 0, vol = 0, typical = 0, ratio = 0;
    bool show() const { return on && std::floor(ratio * 10.0 + 0.5) / 10.0 >= SHOW_X - 1e-9; }
    bool keep(bool wasShown) const { return on && std::floor(ratio * 10.0 + 0.5) / 10.0 >= (wasShown ? HIDE_X : SHOW_X) - 1e-9; }   // (review) hysteresis
};

inline double median(std::vector<double> x)
{
    x.erase(std::remove_if(x.begin(), x.end(), [](double v) { return !(v > 0) || !std::isfinite(v); }), x.end());
    if (x.empty()) return 0;
    std::sort(x.begin(), x.end()); const size_t n = x.size();
    return n % 2 ? x[n / 2] : 0.5 * (x[n / 2 - 1] + x[n / 2]);
}

// (1.4.0) the average of the strikes that have any interest
inline double average(const std::vector<double>& x)
{
    double s = 0; size_t n = 0; for (double v : x) if (std::isfinite(v) && v > 0) { s += v; ++n; }
    return n ? s / (double)n : 0;
}

// levels: each key level's price in MenthorQ's terms (NaN = not a key level / skip); price = the last price in MenthorQ's terms.
// prevSide (optional, one per level): +1 = was PS, -1 = was CR, 0 = none; within SIDE_DEAD strike steps of price a level keeps it.
// Returns one Chip per level (on = a strike was found; show() / keep() = draw the line).
inline std::vector<Chip> assign(const Grid& G, const std::vector<double>& levels, double price, const std::vector<int>* prevSide = nullptr)
{
    std::vector<Chip> out(levels.size());
    if (!G.ok() || !std::isfinite(price) || !(price > 0)) return out;
    const size_t n = G.k.size();
    double step = 0; for (size_t i = 1; i < n; ++i) { const double d = G.k[i] - G.k[i - 1]; if (d > 0 && (step <= 0 || d < step)) step = d; }
    if (!(step > 0)) return out;
    std::vector<double> putI(n), callI(n);
    for (size_t i = 0; i < n; ++i) { putI[i] = std::max(0.0, G.oiP[i]) + std::max(0.0, G.put[i]);
        callI[i] = std::max(0.0, G.oiC[i]) + std::max(0.0, G.vol[i] - G.put[i]); }
    std::vector<double> nP, nC;   // (1.1.0) the typical strike near price (the whole list made every strike near price look big)
    for (size_t i = 0; i < n; ++i) if (std::fabs(G.k[i] - price) <= NEAR_STEPS * step + step * 1e-6) { nP.push_back(putI[i]); nC.push_back(callI[i]); }
    const double typP = median(nP), typC = median(nC);
    const double eps = step * 1e-6;
    std::vector<char> isPs(levels.size(), 0);
    for (size_t L = 0; L < levels.size(); ++L) { if (!std::isfinite(levels[L])) continue;
        const int pv = (prevSide && L < prevSide->size()) ? (*prevSide)[L] : 0;
        isPs[L] = (pv != 0 && std::fabs(price - levels[L]) < SIDE_DEAD * step) ? (pv > 0) : (levels[L] <= price); }
    auto cand = [&](size_t L, size_t i) -> bool {
        const double lv = levels[L]; if (!std::isfinite(lv)) return false;
        if (std::fabs(G.k[i] - lv) > step + eps) return false;
        return isPs[L] ? G.k[i] < price : G.k[i] > price; };
    std::vector<long> owner(n, -1);
    for (size_t i = 0; i < n; ++i) for (size_t L = 0; L < levels.size(); ++L) if (cand(L, i)) {
        if (owner[i] < 0 || std::fabs(G.k[i] - levels[L]) < std::fabs(G.k[i] - levels[(size_t)owner[i]]) - eps) owner[i] = (long)L; }
    for (size_t L = 0; L < levels.size(); ++L) {
        if (!std::isfinite(levels[L])) continue;
        const bool ps = isPs[L] != 0; const std::vector<double>& I = ps ? putI : callI; const double typ = ps ? typP : typC;
        long best = -1; for (size_t i = 0; i < n; ++i) if (owner[i] == (long)L && (best < 0 || I[i] > I[(size_t)best])) best = (long)i;
        if (best < 0 || !(typ > 0) || !(I[(size_t)best] > 0)) continue;
        Chip& c = out[L]; c.on = true; c.ps = ps; c.k = G.k[(size_t)best]; c.interest = I[(size_t)best]; c.typical = typ; c.ratio = c.interest / typ;
        c.oi = ps ? G.oiP[(size_t)best] : G.oiC[(size_t)best]; c.vol = ps ? G.put[(size_t)best] : std::max(0.0, G.vol[(size_t)best] - G.put[(size_t)best]);
    }
    return out;
}

// (1.2.0) the one PS and the one CR (see the header). levels = every key level's price in MenthorQ's terms, on screen or not (NaN = skip);
// prevPs / prevCr = the strikes picked last time (NaN = none). level = the index of the key level that names the wall, -1 = none near it; one
// level never names both.
// (2026-12-22) the usual distance between two strikes (the median): NQ / NDX list every 10 points plus the 25s and 75s, so their SMALLEST distance is 5 and
// "8 strike steps" was only 40 NQ points. ES / SPX, GC, CL: the same number as before.
inline double usualStep(const std::vector<double>& k)
{
    std::vector<double> d; for (size_t i = 1; i < k.size(); ++i) if (k[i] > k[i - 1]) d.push_back(k[i] - k[i - 1]);
    if (d.empty()) return 0;
    std::sort(d.begin(), d.end()); return d[d.size() / 2];
}
// (1.3.0) how far from price a PS / CR may be: win = half a normal day's range (points), at least 2 usual strike steps; no win = 8 steps as before
inline double reachOf(double win, double usual) { return std::isfinite(win) && win > 0 ? std::max(win, 2 * usual) : NEAR_STEPS * usual; }
// (1.5.0) how long a PS / CR stays while price is through it: until a candle closes beyond it (c1 = the last completed candle's close; (1.6.1) 1.5.0 - 1.6.0: two), never with price more
// than HOLD_ATR away - price sweeping it inside a candle does not take it away. Was: gone 0.2 of a strike step past it (1 point on ES) - just when price swept it
static const double HOLD_ATR = 2.0, ON_STEP = 0.25;
inline double holdOf(double k, bool ps, double c1, double atr) { if (!std::isfinite(k) || !std::isfinite(c1) || !(atr > 0) || !std::isfinite(atr)) return 0; const bool gone = ps ? c1 < k : c1 > k; return gone ? 0 : HOLD_ATR * atr; }
// (1.6.3, Rassul 2026-12-29 19:58 CT on gold 3560, "the left was right  because you cannot have ps so close to the top , so it was cr"; 20:01 "so you are using the exsitin g logic on the left") NO PS CLOSE TO THE TOP, NO CR CLOSE TO THE BOTTOM. The left column takes a PS only from the
// part of the up wave under its 38.2% retracement (olp::build); here the day's strikes have no wave: a strike less than END_ATR under the highest price of the last hour (END_BARS candles and the running
// one), and nearer to that high than to the low, is never a PS - it is a CR while price is under it, neither one while price is over it. The mirror at the low. Gold 7:44 PM: 3560 v the 3563.8 high = 0.9 ATR.
// -1 = close to the top, 1 = close to the bottom, 0 = neither
static const double END_ATR = 1.5; static const int END_BARS = 20;
inline int endSide(double x, double atr, double top, double bot) {
    if (!std::isfinite(atr) || !(atr > 0) || !std::isfinite(top) || !std::isfinite(bot) || !(top > bot)) return 0;
    const double u = top - x, d = x - bot, w = END_ATR * atr - 1e-9; return u < d && u < w ? -1 : d < u && d < w ? 1 : 0; }
struct Wall { Chip c; long level = -1; };
struct Walls { Wall ps, cr; double typP = 0, typC = 0; };   // (1.6.0) typP / typC: the average strike's puts / calls near price (0 = not known)
static const double REACH_DAY = 1.0;           // (1.7.0; 1.4.0: 0.75) of a normal day (MenthorQ's expected move): how far from price a PS / CR may be
static const double REACH_FAR = 1.5, FAR_W = 0.5;   // (1.7.0) up to this many times as far a strike counts too, at half its size: it has to be twice as big as the biggest one within the day (or alone)
static const double NEW_X = 1.6;               // (1.7.0, the review) a new PS / CR from 1.6x on, the last one stays down to SHOW_X (1.5x): the average moves with every strike that comes near, so one line would blink
inline double round1(double r) { return std::floor(r * 10.0 + 0.5) / 10.0; }   // as printed
static const double LEVEL_X = 1.1;             // (1.4.0) a strike at a key level counts as if it had 10% more
static const double LEVEL_DAY = 0.05;          // (1.4.0) "at a key level" = within one usual strike step or this part of a normal day, whichever is more
static const double SWITCH_X = 1.1;            // another strike takes over only with this much more interest than the last pick
inline Walls walls(const Grid& G, const std::vector<double>& levels, double price, double prevPs = std::nan(""), double prevCr = std::nan(""), double win = 0, double holdPs = 0, double holdCr = 0, double close1 = std::nan(""), double atr = 0, double top = std::nan(""), double bot = std::nan(""), double leftPs = std::nan(""), double leftCr = std::nan(""))   // (1.6.3) leftPs / leftCr = the Options column's PS / CR (LRA_OPZ_); atr, the last hour's high / low: endSide; (1.5.0) how far price may be past the last PS / CR while it stays one; (1.6.1) close1 = the last completed candle's close: while price stands on a strike it decides its side (as olp::SIDE_STEP)
{
    Walls w;
    if (!G.ok() || !std::isfinite(price) || !(price > 0)) return w;
    const size_t n = G.k.size();
    double step = 0; for (size_t i = 1; i < n; ++i) { const double d = G.k[i] - G.k[i - 1]; if (d > 0 && (step <= 0 || d < step)) step = d; }
    if (!(step > 0)) return w;
    const double eps = step * 1e-6, nst = usualStep(G.k);   // nst: "near price" is counted in usual strike distances
    const double reach = reachOf(win, nst), wide = reach * REACH_FAR;   // (1.3.0)
    const double day = std::isfinite(win) && win > 0 ? win / REACH_DAY : 0, typW = std::max(day, NEAR_STEPS * nst), lvD = std::max(nst, LEVEL_DAY * day);   // (1.4.0)
    auto atLevel = [&](double k) { for (double L : levels) if (std::isfinite(L) && std::fabs(L - k) <= lvD + eps) return true; return false; };
    std::vector<double> nP, nC; std::vector<double> putI(n), callI(n); std::vector<int> side(n, 0);
    for (size_t i = 0; i < n; ++i) { putI[i] = std::max(0.0, G.oiP[i]) + std::max(0.0, G.put[i]); callI[i] = std::max(0.0, G.oiC[i]) + std::max(0.0, G.vol[i] - G.put[i]);
        if (std::fabs(G.k[i] - price) <= typW + eps) { nP.push_back(putI[i]); nC.push_back(callI[i]); } }   // (1.4.0) the strikes the ratio compares with, as the Options Profile
    for (size_t i = 0; i < n; ++i) {
        const double k = G.k[i], d = std::fabs(k - price); const bool wasPs = std::fabs(k - prevPs) <= eps, wasCr = std::fabs(k - prevCr) <= eps;
        if (!(d <= wide + eps) && !((wasPs || wasCr) && d <= wide + nst + eps)) continue;   // the last pick may sit one step further out
        side[i] = k < price - eps ? 1 : k > price + eps ? -1 : 0;
        if (std::isfinite(close1) && close1 > 0 && d <= ON_STEP * nst + eps) side[i] = k <= close1 + eps ? 1 : -1;   // (1.6.1) on the strike: the last close
        else if (wasPs && d < std::max(SIDE_DEAD * step, holdPs)) side[i] = 1; else if (wasCr && d < std::max(SIDE_DEAD * step, holdCr)) side[i] = -1;
        const int es = endSide(k, atr, top, bot); if (es < 0 && side[i] > 0) side[i] = k > price + eps ? -1 : 0; else if (es > 0 && side[i] < 0) side[i] = k < price - eps ? 1 : 0;   // (1.6.3) no PS close to the top, no CR close to the bottom
        if (std::fabs(k - leftCr) <= 0.25 * step) side[i] = -1; else if (std::fabs(k - leftPs) <= 0.25 * step) side[i] = 1; }   // (1.6.3) the Options column's own CR / PS: never the other thing here
    const double typP = average(nP), typC = average(nC); w.typP = typP; w.typC = typC;
    auto pick = [&](int sd, double prev, double typ, Chip& c) {
        const std::vector<double>& I = sd > 0 ? putI : callI; long b = -1, p = -1; std::vector<double> Q(n, 0); for (size_t i = 0; i < n; ++i) if (side[i] == sd && I[i] > 0) { const double k = G.k[i], d = std::fabs(k - price); const bool was = std::fabs(k - prev) <= eps;
            if (typ > 0 && round1(I[i] / typ) < (was ? SHOW_X : NEW_X) - 1e-9) { side[i] = 0; continue; }   // (1.7.0) too small: no PS / CR
            Q[i] = I[i] * (atLevel(k) ? LEVEL_X : 1.0) * (d <= reach + (was ? nst : 0) + eps ? 1.0 : FAR_W); }   // Q = what is compared: +10% at a key level, (1.7.0) half beyond a normal day
        for (size_t i = 0; i < n; ++i) { if (side[i] != sd || !(I[i] > 0)) continue;
            if (std::fabs(G.k[i] - prev) <= eps) p = (long)i;
            if (b < 0 || Q[i] > Q[(size_t)b] || (!(Q[i] < Q[(size_t)b]) && std::fabs(G.k[i] - price) < std::fabs(G.k[(size_t)b] - price))) b = (long)i; }   // equal: the nearer to price
        if (p >= 0 && b >= 0 && b != p && Q[(size_t)b] < SWITCH_X * Q[(size_t)p] && !(atLevel(G.k[(size_t)b]) && !atLevel(G.k[(size_t)p]))) b = p;   // (1.4.0) a strike at a key level takes over at once from one that is at none (back only with 1.1 x 1.1: no flicker)
        if (b < 0 || !(typ > 0)) return;
        const size_t i = (size_t)b; c.on = true; c.ps = sd > 0; c.k = G.k[i]; c.interest = I[i]; c.typical = typ; c.ratio = I[i] / typ;
        c.oi = sd > 0 ? std::max(0.0, G.oiP[i]) : std::max(0.0, G.oiC[i]); c.vol = sd > 0 ? std::max(0.0, G.put[i]) : std::max(0.0, G.vol[i] - G.put[i]); };
    pick(1, prevPs, typP, w.ps.c); pick(-1, prevCr, typC, w.cr.c);
    auto nearLv = [&](const Chip& c, long skip, double& dist) -> long { long b = -1; dist = 0; if (!c.on) return -1;
        for (size_t L = 0; L < levels.size(); ++L) { if ((long)L == skip || !std::isfinite(levels[L])) continue; const double d = std::fabs(levels[L] - c.k);
            if (d <= lvD + eps && (b < 0 || d < dist - eps)) { b = (long)L; dist = d; } }   // (1.4.0) was one smallest step: 5 points in NQ
        return b; };
    double dP = 0, dC = 0; w.ps.level = nearLv(w.ps.c, -1, dP); w.cr.level = nearLv(w.cr.c, -1, dC);
    if (w.ps.level >= 0 && w.ps.level == w.cr.level) { double x = 0; if (dC < dP) w.ps.level = nearLv(w.ps.c, w.cr.level, x); else w.cr.level = nearLv(w.cr.c, w.ps.level, x); }
    return w;
}
inline std::string strikeText(double k)   // "7350", "5.45", "1.075"
{
    if (!std::isfinite(k)) return std::string();
    char b[48]; std::snprintf(b, sizeof b, "%.5f", k); std::string s = b;
    if (s.find('.') != std::string::npos) { while (!s.empty() && s.back() == '0') s.pop_back(); if (!s.empty() && s.back() == '.') s.pop_back(); }
    return s;
}

// (review 1.1) line 2 never costs a level. The badges are first planned exactly as 2.96.0 (one row each); then, the biggest ratio first,
// each candidate becomes a two-line item (block 2 * bh + 2 high, centred half a row lower so line 1 stays on its level; wants kept in price
// order) and the plan is re-run: the line is kept only if the same badges are still shown and no new edge-marker row appears.
// layout(): the wants / heights for a given choice (the host plans with them). lineY must be sorted (top first).
inline void layout(const std::vector<int>& lineY, const std::vector<char>& two, int bh, std::vector<int>& want, std::vector<int>& h)
{
    const size_t n = lineY.size(); want.assign(n, 0); h.assign(n, bh + 1); long long last = -2147483647LL;
    for (size_t i = 0; i < n; ++i) { const bool t = i < two.size() && two[i];
        long long w = (long long)lineY[i] + (t ? (bh + 1) / 2 : 0); if (w < last) w = last; last = w; want[i] = (int)w; h[i] = t ? 2 * bh + 2 : bh + 1; }
}
// plan(want, h, on) runs the host's planner and returns its edge-row signature (e.g. up * 2 + dn); on[i] = badge i shown.
template <class Plan>
std::vector<char> chooseTwo(const std::vector<int>& lineY, const std::vector<char>& cand, const std::vector<double>& prio, int bh, Plan plan)
{
    const size_t n = lineY.size(); std::vector<char> two(n, 0);
    std::vector<int> w, h; std::vector<char> on0, on;
    layout(lineY, two, bh, w, h); const int sig0 = plan(w, h, on0);
    std::vector<size_t> order; for (size_t i = 0; i < n; ++i) if (i < cand.size() && cand[i] && i < on0.size() && on0[i]) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return (a < prio.size() ? prio[a] : 0) > (b < prio.size() ? prio[b] : 0); });
    for (size_t c : order) {
        two[c] = 1; layout(lineY, two, bh, w, h);
        const int sig = plan(w, h, on);
        if (sig != sig0 || on != on0) two[c] = 0;
    }
    return two;
}

inline std::string label(const Chip& c) { return c.ps ? "PS" : "CR"; }
inline bool vOverOi(const Chip& c) { return c.on && c.vol > c.oi; }   // today's volume (that side) bigger than the open interest
inline std::string amountText(double v)   // 980, 1.1k, 31k, 1.2M (rounded, never "1000")
{
    char b[32]; if (!std::isfinite(v) || v < 0) v = 0;
    const double r = std::floor(v + 0.5);   // (review) every step rounds half up ("1.3k" for 1,250, never printf's half-even)
    if (r < 1000) std::snprintf(b, sizeof b, "%.0f", r);
    else if (r < 9950) std::snprintf(b, sizeof b, "%.1fk", std::floor(r / 100.0 + 0.5) / 10.0);
    else if (r < 999500) std::snprintf(b, sizeof b, "%.0fk", std::floor(r / 1000.0 + 0.5));
    else std::snprintf(b, sizeof b, "%.1fM", std::floor(r / 1e5 + 0.5) / 10.0);
    return b;
}
inline std::string ratioText(const Chip& c)
{
    char b[32]; const double r = std::floor(c.ratio * 10.0 + 0.5) / 10.0;
    if (r >= 100) std::snprintf(b, sizeof b, "%.0fx", r); else std::snprintf(b, sizeof b, "%.1fx", r);
    return b;
}

} // namespace kol
