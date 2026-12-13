#ifndef LS_STOPSPIKE_LOGIC_H
#define LS_STOPSPIKE_LOGIC_H
// StopSpikeLogic.h (1.0.0, 2026-12-06) -- SDK-free rules of lsStopSpike, the "Stop Spike" pane (and lsStopSpikeMarks, its price-chart half).
// Rassul 2026-12-06 (design talked through 14:55 - 17:45 CT on the mockups claude.ai/artifact/KcLLnpK6VwWsK63Gq3R442 (read box) and
// claude.ai/artifact/VtMCJriBdXkAKeLguqF5mN (62 key-level highs / lows, 7 markets)); 17:48 "lets build this .. i think we have enough".
//
// FOUR DATA POINTS per candle, from the order feed (the attacking side: buyers at a high, sellers at a low)
//   Speed       the most ticks price covered inside any one second of the candle (both sides)
//   Burst       the most lots the side traded aggressively inside any one second
//   Stops       stop sweeps: the side's aggressive orders chained while each comes within gapMs of the one before; a chain that moved
//               chainT (2)+ ticks is a sweep. Stops = its lots, nst = how many sweeps
//   Tiny stops  1-2 lot orders inside cascades (5+ same-side orders, each within cascMs (5 ms) of the last, price never stepping back,
//               1+ tick moved)
// A data point SPIKES on a candle that made a higher high (lower low) than the candle before, is >= 10% of the largest value of the
// last 15 candles, and either jumped needX over the candle before (2.0x; Speed 1.33x) or is the biggest in 10+ candles.
// THE STOP RUN (SR): price takes out a key level (PDH / PFH / ONH / LonHI / AHI / AsiaHI or the 3-hour R1 / R2 - lows mirrored) or,
// once a level was taken earlier, the session's earlier reach; the extreme is a new RTH high (low) 1+ tick past every earlier price of the
// session (a price already traded cannot be stop-run again). The SR candle = among the extreme and the 3 candles before it, at / past the
// level sweep, a new high (low) beyond the last 20 candles, with a spike - the strongest spike wins (biggest in N, big lots = 50), then the
// level-sweep candle, then Stops + Burst, then the later candle.
// CONFIRMATION (Rassul 16:49 - 17:05): at a high the SR candle or the next is red or a doji, or the 2nd after it is red (a low: green).
// Only a CONFIRMED stop run is shown ("you only display the SR badge after confirmation"; "in the indicator, dont show it untill
// confirmation"): SRc = the SR candle confirmed itself, else SR + a c on the confirming candle. No exclusions (opening / closing runs,
// small turns are marked when they fit the rules - 17:05 "then mark it").
// KINDS (top two, in this order): Big Lots (size per stop >= 4x its 20-candle normal), Big Sweep (the largest sweep: 1-3 orders, 4+
// ticks), Absorbed Burst (Burst spiked, Speed did not), Crowded Tiny Stops, Stop Cascade (Stops spiked), Fast Push (Speed spiked).
// Everything is decided once on closed candles and journalled (lsFlexLevels\StopSpike\<MKT>-<spb>-<session>.csv): never repainted.
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace sspk {
static const char* const VERSION = "1.7.2";   // 1.7.2 (2026-12-13 Rassul 13:15-14:06 CT "what is the order of showing levels?", "update and build"): the stop run's level name follows our order - overnight, London, Asia, the prior hour(s), then daily, then weekly (the prior hours were after weekly)
// was static const char* const VERSION = "1.7.1";   // 1.7.1 (Rassul 2026-12-11 12:31 CT "lets update SR to have BV of 50 or more"): SR_BV_MIN 20 -> 50
// was static const char* const VERSION = "1.7.0";   // 1.7.0 + (Rassul 2026-12-11 10:35 CT "update the stop run defintiion so it requires a BV of at least 20", 10:49 "go") a stop run's candle needs BV >= 20 (SR_BV_MIN: its volume bigger than each of the 20 candles before it - the BV of the Volume Read); a candle under it is never called, the run is logged as an L line for the nightly; (Rassul 2026-12-11 09:00-09:35 CT "regarding the A spike that is in the indicator lets take that away and use something else", "what is the better for understanding why the bar is green or red and explains its size also ?", "yes but you need to keep the stoprun spike there also", "you can have a stop run strip at the bottom of the pane indicating why its a stop run , it can take up two lines and have the letters for the indications", "Build"; mockup claude.ai/artifact/S79qNcrU9Ts8i8QM7qRJRm): THE WHY BAR on every candle (whyOf / whyRatio: market orders hit + the limit-order book near price, from the order feed the pane already decides per candle), each shown stop run = a DOT under its candle (Rassul 09:59 "instead of having those stop run spikes just have a dot sot it doesnt take up so much vertical space") with its two lines of letters next to it (stripOf: line 1 what spiked S B T Y V, line 2 the type L W A C K F); the refill A is no longer drawn or decided (its code below stays only for old journals / its tests)
// was static const char* const VERSION = "1.6.5";   // 1.6.5 (host only) (2026-12-10, the exchange replay: on a FILL, IRT's buySell is the AGGRESSOR's side - 100% of 821,726 Dec 8 fills: buySell 1 printed at the ask against a resting offer)
// was static const char* const VERSION = "1.6.4";   // 1.6.4 (2026-12-09 22:55 CT, the remaining low review items): an SR and an A on the same candle share its slot (no overlap), ratio labels never overprint, the A remembers the threshold it fired at, a stop-run candidate whose pivot window has already passed is not picked
// was static const char* const VERSION = "1.6.3";   // 1.6.3 (2026-12-09 22:20 CT, the independent review): (1) a new / changed Price Wave wave rebuilds the absorption baseline from the candles already fed (replay, no A drawn in the past) and a wave whose pullback is over (active 0: price beyond the extreme or a close beyond the origin) is not judged; (2) one stop run per pivot never removes one already drawn: the first to become visible (its confirmation and its pivot decision) stays - P lines carry the decision candle
// was static const char* const VERSION = "1.6.2";   // 1.6.2 (2026-12-09 21:46 CT, Rassul "so conf has to be confirmed in how many candles ?" -> "so then the pivot that the stop run should be the same"): the pivot window = the confirmation window - the high / low on the stop-run candle or within 2 candles after it (PIVOT_BARS 3 -> 2), fixed for every market (no longer tuned by the nightly)
// was static const char* const VERSION = "1.6.1";   // 1.6.1 (2026-12-09 20:40 CT, Rassul "add it to the overnight process for sharpening and refinmeent ... always seeking to recalibrate", "go"): the absorption ratio / zone boxes / held rule per market from lsFlexLevels\LRA-Absorb-<MKT>.csv (the nightly lra.liqabs_score judge; defaults 1.9 / 8 / held)
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (2026-12-09 20:06 CT, Rassul "reuse the stop run indicator to include this so now it will detect stopruns and absorbtion", "it should take it form the signal", "only show bars that have an A that meet the treshold and lower the threshold to 1.9", "put the A in the bar and the ratio on top of th ebar", "go"): refill absorption in the Rly / Cob pullback - RefillTracker + AbsDecider + A journal lines; the stop-run detection is unchanged
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (2026-12-09 15:28 CT, Rassul "go": the nightly Stop Spike review, lra.stopspike_score): PIVOT_BARS per market from lsFlexLevels\LRA-StopSpike-<MKT>.csv (1 .. 6, else 3) - the value the nightly judge keeps in force
// was VERSION = "1.4.0";   // 1.4.0 (2026-12-09 14:52-14:56 CT, Rassul "since there is 1 badge there should be 1 inidcation in the pane also to match", "a pivot needs to occur withing 3 bars of the stop run because if it keeps going it could be something else like a breakout", "a high or low needs to be on the stoprun or within 3 bars of it", "build"): a confirmed stop run is SHOWN (pane bar, price-chart SR / SRc / c, Price Wave badge, the SR column) only when the high (low) of its push is on the stop-run candle or within PIVOT_BARS (3) candles after it and turns into a 3-bar High / Low ZigZag pivot; one stop run per pivot (the one nearest it). Detection, the five data points and the R / X lines are unchanged; the outcome is journalled as P lines (ok 0 = it kept going: a possible breakout, for the nightly).
// was static const char* const VERSION = "1.3.4";   // 1.3.4 (2026-12-08 10:31 CT, Rassul "update to include weekly price levels also"): the prior week's high / low (PWH / PWL) are stop-run levels too (finished levels: they count in Asia and London as well).
// was static const char* const VERSION = "1.3.3";   // 1.3.3 (2026-12-08 08:36 CT, Rassul "you should be mentioning key levels in this order overnight, lon, asia, day, week"): the named level ranks ON > London > Asia > day (PD / PF) > week, then the prior hours.
// was static const char* const VERSION = "1.3.2";   // 1.3.2 (2026-12-08 08:05 CT, Rassul "how is this a stop run of asia low ?", "even the conf c is wrong", "go"): no call unless the decider holds the session whole (from its first candle, no hole over 30 min) - 6E 5:30 / 5:35 / 6:15 were decided on a chart history with 01:00 - 05:05 missing (IRT reopened before the backfill), so AsiaLO (taken 2:10) and PDL (2:50) looked untouched; the host re-feeds once the chart's history fills in.
// was static const char* const VERSION = "1.3.1";   // 1.3.1 (2026-12-07 review): the host's board post is throttled again (no logic change). 1.3.0 (2026-12-07 11:49-11:56 CT): RTH runs also through the high / low of the last 1-4 clock hours (1HH .. 4HH / 1HL .. 4HL, crossed after those hours); a run past the session's earlier reach with no level = HOD / LOD (was "<nearest level>-reach", read as if price were at that level)
static const int PIVOT_BARS = 2;   // (1.6.2) the turn must be on the stop-run candle or within 2 candles after it = the confirmation window (was 3)
static const int ZZ_BARS = 3;      // (1.4.0) his 3-bar High / Low ZigZag (zzd::COMBO_REV_BARS): the turn = a candle beyond the other side of the 3 candles before it
static const int HOUR_N = 4;   // (1.3.0) the hour levels: the last 1 .. 4 completed clock hours
// was VERSION = "1.2.1";   // = STOPSPIKE_VERSION = the setVersion literals of lsStopSpike / lsStopSpikeMarks
// 1.1.0 (2026-12-06 evening, Rassul "fix": the SR column of lsSweepCobZig should show these stop runs) the pane posts its market's latest
//       CONFIRMED stop run to the shared board (LRA_SSP_<MKT>, boardLine below, the StopRunHL line + a 15th field: 1 = SR, 2 = SRc).
// 1.2.0 (2026-12-07 08:27-08:28 CT, Rassul on the CL 2:30 AM high "examine if there was a stop run", "i need you to judge this also"): the
//       stop run is judged in the OVERNIGHT too - each part of the session on its own: Asia (17:00 to 2:00 CT), London (2:00 to the RTH open),
//       RTH (unchanged); the extreme = the part's high (low) so far, still 1+ tick past every earlier price of the session. Levels still
//       forming are not used: in Asia no ONH / LonHI / AHI / AsiaHI (lows mirrored), in London no ONH / LonHI (the Asia high is). After the RTH
//       close nothing is judged.
//       VOLUME (Rassul 08:29 "a 99+ bvmax can also be considered a stop run metric", 08:53 "ok"): a 5th data point, V - the candle's
//       volume is the biggest in 99+ candles (BVMax: of all candles, or of the same-colour candles) and it made a new high (low). V alone
//       can make a stop-run candle (an alternative to the four spikes) and counts as the strongest spike (50); overnight a run needs a Stops
//       spike or V (a speed / burst-only overnight run is not a stop run).
// was VERSION = "1.0.0"

enum { P_SPEED = 0, P_BURST = 1, P_STOPS = 2, P_TINY = 3, NPANE = 4 };
static const char* const PANE_NAME[NPANE] = { "Speed", "Burst", "Stops", "Tiny" };
static const char PANE_LETTER[NPANE] = { 'S', 'B', 'T', 'Y' };   // (1.7.0) the strip's line 1: S speed, B burst, T stops swept, Y tiny stops (+ V volume 99+); was P B S T inside the bar
enum { K_BIGLOTS = 0, K_BIGSWEEP = 1, K_ABSORBED = 2, K_TINY = 3, K_CASCADE = 4, K_FAST = 5, NKIND = 6 };
static const char* const KIND_NAME[NKIND] = { "Big Lots", "Big Sweep", "Absorbed Burst", "Crowded Tiny Stops", "Stop Cascade", "Fast Push" };
static const char KIND_LETTER[NKIND] = { 'L', 'W', 'A', 'C', 'K', 'F' };   // (1.7.0) the strip's line 2 (the top two kinds)

// per market: the big-lot stop size (lots on one candle), the RTH window (minutes of the CT day) - the study's values
struct Mkt { const char* name; long long msz; int rthOpen, rthClose; };
inline const Mkt& market(const std::string& m) {
    static const Mkt T[] = { { "ES", 800, 510, 900 }, { "NQ", 830, 510, 900 }, { "CL", 190, 480, 810 }, { "GC", 108, 440, 750 },
                             { "HG", 113, 430, 720 }, { "NG", 290, 480, 810 }, { "EU", 890, 440, 840 }, { "", 0, 510, 900 } };
    for (int i = 0; i < 7; ++i) if (m == T[i].name) return T[i];
    return T[7];
}
inline long long floorDiv(long long a, long long b) { long long q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }

// ---- the order-feed part ---------------------------------------------------------------------------------------------------------
struct Flow {                       // index 0 = buyers (aggressive buys), 1 = sellers
    bool ok = false;                // the feed covered the whole candle
    long long ps = 0, bu[2] = { 0, 0 }, s[2] = { 0, 0 }, n[2] = { 0, 0 }, ct[2] = { 0, 0 }, gl[2] = { 0, 0 }, gn[2] = { 0, 0 }, gt[2] = { 0, 0 };
};
inline long long paneValue(const Flow& f, int k, int sd) { return k == P_SPEED ? f.ps : k == P_BURST ? f.bu[sd] : k == P_STOPS ? f.s[sd] : f.ct[sd]; }

class FlowEngine {
public:
    int spb = 180, gapMs = 1, cascMs = 5, cascN = 5, chainT = 2, tinyMax = 2; long long graceMs = 2000;
    std::vector<std::pair<long long, Flow>> ready;    // completed candles (end, flow), oldest first; the host takes them
    long long firstMs() const { return first_; }
    long long nowMs() const { return now_; }
    size_t openCandles() const { return open_.size(); }
    // one aggressive fill: tMs = feed time (ms, CT-as-epoch), px in ticks, ag +1 buyer / -1 seller, id = the aggressor order
    void onFill(long long tMs, long long px, long long sz, int ag, unsigned long long id) {
        if (sz <= 0 || ag == 0) return;
        advance(tMs);
        if (first_ < 0) first_ = tMs;
        const int s = ag > 0 ? 0 : 1; const long long sec = floorDiv(tMs, 1000);
        if (sec_ != sec) { closeSec(); sec_ = sec; sHi_ = sLo_ = px; sLots_[0] = sLots_[1] = 0; }
        if (px > sHi_) sHi_ = px;
        if (px < sLo_) sLo_ = px;
        sLots_[s] += sz;
        if (o_.on && (id != o_.id || s != o_.side)) endOrder();
        if (!o_.on) { o_ = Ord(); o_.on = true; o_.side = s; o_.id = id; o_.t0 = tMs; o_.p0 = px; }
        o_.p1 = px; o_.tl = tMs; o_.sz += sz;
    }
    // time passes (every fill, and from the host once a second): orders, sweeps and cascades end, seconds close, candles complete
    void advance(long long tMs) {
        if (tMs <= now_) return;
        now_ = tMs;
        if (o_.on && tMs - o_.tl > gapMs) endOrder();
        if (g_.on && !o_.on && tMs - g_.tl > gapMs) endGroup();          // an open order still decides whether it joins (endOrder)
        if (c_.on && !o_.on && tMs - c_.tl > cascMs) endCasc();
        if (sec_ != LLONG_MIN_ && floorDiv(tMs, 1000) != sec_) { closeSec(); sec_ = LLONG_MIN_; }
        complete();
    }
    // the feed ran over the whole candle that ends at endSec and that candle is past its grace: no flow entry = a quiet candle
    bool covered(long long endSec) const { return first_ >= 0 && first_ <= (endSec - spb) * 1000 && now_ >= endSec * 1000 + graceMs; }
private:
    static const long long LLONG_MIN_ = -9223372036854775807LL - 1;
    struct Ord { bool on = false; int side = 0; unsigned long long id = 0; long long t0 = 0, tl = 0, p0 = 0, p1 = 0, sz = 0; };
    struct Grp { bool on = false; int side = 0, n = 0; long long t0 = 0, tl = 0, p0 = 0, p1 = 0, lots = 0; };
    struct Cas { bool on = false; int side = 0, n = 0, tiny = 0; long long t0 = 0, tl = 0, ext = 0, lo = 0, hi = 0; };
    Ord o_; Grp g_; Cas c_;
    std::map<long long, Flow> open_;  // candle end -> what it collected so far
    long long first_ = -1, now_ = LLONG_MIN_, sec_ = LLONG_MIN_, sHi_ = 0, sLo_ = 0, sLots_[2] = { 0, 0 };
    long long endOf(long long tMs) const { return (floorDiv(floorDiv(tMs, 1000), spb) + 1) * spb; }
    Flow& at(long long tMs) { return open_[endOf(tMs)]; }
    void closeSec() {
        if (sec_ == LLONG_MIN_) return;
        Flow& f = at(sec_ * 1000);
        if (sHi_ - sLo_ > f.ps) f.ps = sHi_ - sLo_;
        for (int s = 0; s < 2; ++s) if (sLots_[s] > f.bu[s]) f.bu[s] = sLots_[s];
    }
    void endOrder() {
        const Ord o = o_; o_.on = false; if (!o.on) return;
        // the 1 ms chain (stop sweeps; the largest group of the candle)
        if (g_.on && (o.side != g_.side || o.t0 - g_.tl > gapMs)) endGroup();
        if (!g_.on) { g_ = Grp(); g_.on = true; g_.side = o.side; g_.t0 = o.t0; g_.p0 = o.p0; }
        ++g_.n; g_.lots += o.sz; g_.p1 = o.p1; g_.tl = o.t0;
        // the 5 ms cascade (tiny stops): same side, each within cascMs, price never stepping back
        if (c_.on && (o.side != c_.side || o.t0 - c_.tl > cascMs || (o.side == 0 ? o.p0 < c_.ext : o.p0 > c_.ext))) endCasc();
        if (!c_.on) { c_ = Cas(); c_.on = true; c_.side = o.side; c_.t0 = o.t0; c_.ext = o.p1; c_.lo = std::min(o.p0, o.p1); c_.hi = std::max(o.p0, o.p1); }
        else c_.ext = o.side == 0 ? std::max(c_.ext, o.p1) : std::min(c_.ext, o.p1);
        ++c_.n; if (o.sz <= tinyMax) ++c_.tiny;
        c_.lo = std::min(c_.lo, std::min(o.p0, o.p1)); c_.hi = std::max(c_.hi, std::max(o.p0, o.p1)); c_.tl = o.t0;
    }
    void endGroup() {
        const Grp g = g_; g_.on = false; if (!g.on) return;
        Flow& f = at(g.t0); const long long tk = g.p1 > g.p0 ? g.p1 - g.p0 : g.p0 - g.p1; const int s = g.side;
        if (tk >= chainT) { f.s[s] += g.lots; ++f.n[s]; }
        if (g.lots >= f.gl[s]) { f.gl[s] = g.lots; f.gn[s] = g.n; f.gt[s] = tk; }
    }
    void endCasc() {
        const Cas c = c_; c_.on = false; if (!c.on) return;
        if (c.n >= cascN && c.hi - c.lo >= 1) at(c.t0).ct[c.side] += c.tiny;
    }
    void complete() {
        while (!open_.empty()) {
            std::map<long long, Flow>::iterator it = open_.begin(); const long long end = it->first;
            if (now_ < end * 1000 + graceMs) break;
            if ((o_.on && o_.t0 < end * 1000) || (g_.on && g_.t0 < end * 1000) || (c_.on && c_.t0 < end * 1000) || (sec_ != LLONG_MIN_ && sec_ < end)) break;
            Flow f = it->second; f.ok = first_ >= 0 && first_ <= (end - spb) * 1000;
            ready.push_back(std::make_pair(end, f)); open_.erase(it);
        }
    }
};

// ---- the candles and the decision --------------------------------------------------------------------------------------------------
struct Candle { long long end = 0, o = 0, h = 0, l = 0, c = 0, vol = -1; bool rth = false, hasFlow = false; Flow f; double r1 = NAN, r2 = NAN, s1 = NAN, s2 = NAN;
                int bv = -1; };   // (1.7.0) BV over the chart's bars (the host counts across sessions, as the Volume Read); -1 = count over this session's candles
// (1.7.0, Rassul 2026-12-11 10:35 CT "update the stop run defintiion so it requires a BV of at least 20") the stop-run candle's BV: its volume is bigger than
// each of the SR_BV_MIN candles before it (the count stops at the first candle as big or bigger, any colour - the BV of lsVolRead). Measured Dec 7-11
// (56 shown runs, 5 markets): BV >= 20 kept 23, their turn went 1 ATR 65% / 2 ATR 52% of the time against 48% / 39% for the 33 under it (0.5 ATR: 78% / 79%).
// (1.7.1, Rassul 2026-12-11 12:31 CT "lets update SR to have BV of 50 or more"): 50. Dec 7-11 at 50: 15 of 56 runs kept; their turn went 2 ATR 60% (9/15) vs 38% for the rest,
// 1 ATR 60% vs 54%, but the small 0.5 ATR bounce 67% vs 83% (copper kept none that week)
static const int SR_BV_MIN = 50;
struct BvDrop { int side = 0; long long srEnd = 0; int bv = 0; std::string lvl; };   // (1.7.0) a stop-run candle the BV rule turned away (an L line)
struct Level { std::string name; long long px = 0; int side = 0; };   // px in ticks; side +1 = a high (PDH ...), -1 = a low
// the side of a key level from its name ("ONH/AsiaHI" = a high); 0 = not one of the stop-run levels
inline int levelSide(const std::string& name) {
    static const char* const HI[] = { "PDH", "PFH", "ONH", "LonHI", "AHI", "AsiaHI", "PWH" };   // (1.3.4) + the prior week
    static const char* const LO[] = { "PDL", "PFL", "ONL", "LonLO", "ALO", "AsiaLO", "PWL" };
    size_t a = 0;
    while (a <= name.size()) {
        size_t b = name.find_first_of("/+ ", a); if (b == std::string::npos) b = name.size();
        const std::string t = name.substr(a, b - a);
        for (int i = 0; i < 7; ++i) { if (t == HI[i]) return 1; if (t == LO[i]) return -1; }
        a = b + 1;
    }
    return 0;
}
inline int colourOf(const Candle& c) { const long long b = c.c - c.o, r = c.h - c.l; if (r == 0 || 10 * (b < 0 ? -b : b) <= r) return 0; return b > 0 ? 1 : -1; }   // 0 = doji (body <= 10% of the range)

struct PaneRead { long long v = 0, prev = 0; double r = 0; bool isNew = false, on = false; int nb = 0; bool big = false; };   // big = the word "Big spike"
inline const char* wordOf(const PaneRead& p) { return !p.on ? "no spike" : p.big ? "Big spike" : "Spike"; }

struct Call {                       // one confirmed stop run (or a failed one: conf < 0)
    int side = 0;                   // +1 = buy stops at a high, -1 = sell stops at a low
    long long srEnd = 0, confEnd = 0; int tb = -1; std::string lvl; int strength = 0;
    PaneRead p[NPANE]; int kind[2] = { -1, -1 }; long long gl = 0, gt = 0; double ab = 0;
    long long nst = 0; double nstR = 0; long long lots = 0; double szR = -1;   // szR < 0 = no normal to compare with
    long long vol = -1; int vnb = 0;   // (1.2.0) the candle's volume and its BVMax (biggest in N, 99 = 99+); -1 = unknown
    int bv = -1;                       // (1.7.0) its BV (any colour, 99 = 99+); -1 = an older journal
};

static const double NEED[NPANE] = { 1.33, 2.0, 2.0, 2.0 };

// (1.4.0) the pivot of a stop run (side d, its candle srEnd) over the session's closed candles C (oldest first): the push's high (low) from the
// stop-run candle on (a strictly higher high / lower low moves it) must stay within PIVOT_BARS candles of it and turn - a later candle whose low is
// under the lows of the ZZ_BARS candles before it (at a high; at a low: its high over their highs), the 3-bar High / Low ZigZag turn. Returns
// 1 = it turned (pe = the pivot candle's end), 0 = it kept going (a new high / low more than PIVOT_BARS candles on; pe = that candle's end),
// -1 = not decided yet (or the candle is not in C). Closed candles only: the answer never changes once decided.
struct PivotRec { int side = 0; long long srEnd = 0, pivEnd = 0; int ok = -1; long long decEnd = 0; };   // (1.6.3) decEnd = the candle the pivot was decided on (0 = an older journal)
inline int pivotOf(const std::vector<Candle>& C, int d, long long srEnd, long long& pe, int pb = PIVOT_BARS) {   // (1.5.0) pb = the market's tuned PIVOT_BARS
    size_t a = 0, b = C.size(); while (a < b) { const size_t m = (a + b) / 2; if (C[m].end < srEnd) a = m + 1; else b = m; }
    if (a >= C.size() || C[a].end != srEnd || (d != 1 && d != -1)) return -1;
    const size_t s = a; size_t ext = s;
    auto F = [&](size_t j) { return d > 0 ? C[j].h : -C[j].l; };   // further in the push
    auto G = [&](size_t j) { return d > 0 ? -C[j].l : C[j].h; };   // further the other way
    for (size_t j = s + 1; j < C.size(); ++j) {
        if (F(j) > F(ext)) { ext = j; if (ext > s + (size_t)(pb >= 1 && pb <= 6 ? pb : PIVOT_BARS)) { pe = C[ext].end; return 0; } continue; }
        const size_t j0 = j >= (size_t)ZZ_BARS ? j - (size_t)ZZ_BARS : 0; long long m = G(j0);
        for (size_t q = j0 + 1; q < j; ++q) m = std::max(m, G(q));
        if (G(j) > m) { pe = C[ext].end; return 1; }
    }
    return -1;
}

class Decider {
public:
    std::string mkt; int spb = 180; Mkt M = market("");
    std::vector<Candle> C;                                   // the session's closed candles (17:00 CT on), oldest first
    std::vector<Level> levels;
    std::vector<Call> calls;                                 // decided this run (the host journals them, then clears)
    // (1.3.2) the session's start (17:00 CT, = the first candle's end - spb); LLONG_MIN = unknown (tests). The decider calls nothing while
    // it does not hold the session whole: its first candle later than sessStart + 2 candles, or a HOLE (two candles more than HOLE_SEC
    // apart - IRT closed overnight and reopened before the chart's history filled in: 6E 2026-12-08 had 01:00 - 05:05 missing, so AsiaLO
    // (taken 2:10) and PDL (2:50) looked untouched and 5:30 / 5:35 / 6:15 were called). partialSkips counts the skipped decisions.
    static const long long HOLE_SEC = 30 * 60;
    long long sessStart = LLONG_MIN; long long partialSkips = 0; int holes = 0;
    void restart() { C.clear(); holes = 0; }   // (1.4.0) the stop runs waiting for their pivot stay
    int pivotBars = PIVOT_BARS;                              // (1.5.0) the market's tuned value (LRA-StopSpike-<MKT>.csv)
    std::vector<PivotRec> pivots;                            // (1.4.0) pivots decided this run (the host journals them as P lines, then clears)
    std::vector<BvDrop> bvDrops;                             // (1.7.0) stop-run candles turned away by SR_BV_MIN this run (the host journals L lines, then clears)
    long long bvDropped = 0;                                 // (1.7.0) all of them since the decider started
    // (1.7.0) the BV of candle i: the host's count over the chart (C[i].bv), else over this session's candles; -1 when the volume is unknown
    // (the rule cannot be checked then and does not block: IRT always gives the volume, a missing one must not silence every stop run)
    int bvAt(size_t i) const {
        if (i >= C.size()) return -1;
        if (C[i].bv >= 0) return std::min(99, C[i].bv);
        if (C[i].vol < 0) return -1;
        int n = 0; for (size_t j = i; j-- > 0;) { if (C[j].vol < 0 || C[j].vol >= C[i].vol || n >= 99) break; ++n; } return n; }
    void watchPivot(int side, long long srEnd) { pend_.insert(std::make_pair(side, srEnd)); }
    size_t waitingPivots() const { return pend_.size(); }   // (1.3.2) the host re-feeds the session (levels and the journalled calls stay)
    bool covered() const { return holes == 0 && (sessStart == LLONG_MIN || (!C.empty() && C[0].end <= sessStart + 2LL * spb)); }
    void setMarket(const std::string& m) { mkt = m; M = market(m); }
    void markDone(int side, long long srEnd) { done_.insert(std::make_pair(side, srEnd)); }
    void markDropped(int side, long long srEnd) { bvSeen_.insert(std::make_pair(side, srEnd)); }   // (review) the journal's L lines after a restart
    bool isDone(int side, long long srEnd) const { return done_.count(std::make_pair(side, srEnd)) > 0; }
    long long lastDone(int side) const { long long m = LLONG_MIN; for (std::set<std::pair<int, long long> >::const_iterator it = done_.begin(); it != done_.end(); ++it) if (it->first == side) m = std::max(m, it->second); return m; }
    bool rthOf(long long endSec) const { const long long st = ((endSec - spb) % 86400 + 86400) % 86400 / 60; return st >= M.rthOpen && st < M.rthClose; }
    // (1.2.0) the part of the session a candle (its end) belongs to: 3 RTH, 2 London (2:00 CT to the RTH open), 1 Asia (17:00 to 2:00), 0 after the RTH close
    bool overnight = true;
    int segOf(long long endSec) const { const long long st = ((endSec - spb) % 86400 + 86400) % 86400 / 60;
        if (st >= M.rthOpen && st < M.rthClose) return 3;
        if (!overnight) return 0;
        if (st >= 17 * 60 || st < 120) return 1;
        return st < M.rthOpen ? 2 : 0; }
    // (1.2.0) a level still being made in this part of the session is not a level yet (Asia: the ON / London / Asia highs and lows; London: ON / London)
    static bool isAsia(const std::string& name) { return name.find("AHI") != std::string::npos || name.find("ALO") != std::string::npos || name.find("Asia") != std::string::npos; }
    static bool forming(const std::string& name, int seg) {
        if (seg == 3) return false;
        bool stable = false, form = false; size_t a = 0;
        while (a <= name.size()) { size_t b = name.find_first_of("/+ ", a); if (b == std::string::npos) b = name.size(); const std::string t = name.substr(a, b - a);
            const bool on = t == "ONH" || t == "ONL" || t == "LonHI" || t == "LonLO", as = t == "AHI" || t == "ALO" || t == "AsiaHI" || t == "AsiaLO";
            if (on || (seg == 1 && as)) form = true; else if (as || t == "PDH" || t == "PDL" || t == "PFH" || t == "PFL" || t == "PWH" || t == "PWL") stable = true; a = b + 1; }   // (1.3.4) PWH / PWL: the prior week is a finished level
        return form && !stable; }
    // a closed candle (in order); returns the number of new calls
    size_t add(const Candle& c) {
        if (!C.empty() && c.end <= C.back().end) return 0;     // never backwards, never twice
        if (!C.empty() && c.end - C.back().end > HOLE_SEC) ++holes;   // (1.3.2) a hole in the history
        C.push_back(c);
        const size_t before = calls.size();
        evaluate(+1); evaluate(-1);
        checkPivots();   // (1.4.0)
        return calls.size() - before;
    }
    // the pane read of candle i for side d (+1 = buyers at a high), from the candles before it (no look-ahead: window up to i)
    PaneRead pane(size_t i, int d, int k) const {
        PaneRead p; if (i >= C.size()) return p;
        const int sd = d > 0 ? 0 : 1; const Candle& c = C[i];
        p.v = c.hasFlow ? paneValue(c.f, k, sd) : 0;
        if (i == 0 || !c.hasFlow || !C[i - 1].hasFlow) return p;
        p.prev = paneValue(C[i - 1].f, k, sd); p.r = (double)p.v / (double)std::max(1LL, p.prev); p.isNew = p.prev == 0 && p.v > 0;
        for (size_t j = i; j-- > 0;) { if (!C[j].hasFlow || paneValue(C[j].f, k, sd) >= p.v) break; if (++p.nb >= 50) break; }
        const bool mv = d > 0 ? c.h > C[i - 1].h : c.l < C[i - 1].l;
        long long mx = 1; for (size_t j = i >= 15 ? i - 15 : 0; j <= i; ++j) if (C[j].hasFlow) mx = std::max(mx, paneValue(C[j].f, k, sd));
        if (!mv || (double)p.v < 0.1 * (double)mx || p.v <= 0) return p;
        const bool bigN = p.nb >= 10;
        p.on = p.r >= NEED[k] || bigN;
        p.big = p.on && (p.nb >= 50 || p.r >= 4.0);
        return p;
    }
    // the strength of a candle's spikes: biggest in N (10+, cap 50); big stop lots (>= the market size and 2x the candle before) = 50
    int strength(size_t i, int d) const {
        int s = 0; const int sd = d > 0 ? 0 : 1;
        for (int k = 0; k < NPANE; ++k) { const PaneRead p = pane(i, d, k); if (p.on && p.nb >= 10) s = std::max(s, std::min(p.nb, 50)); }
        if (volOn(i, d)) s = 50;   // (1.2.0)
        if (i > 0 && C[i].hasFlow && C[i - 1].hasFlow && M.msz > 0 && C[i].f.s[sd] >= M.msz && (double)C[i].f.s[sd] >= 2.0 * (double)std::max(1LL, C[i - 1].f.s[sd])) s = 50;
        return s;
    }
    bool anyOn(size_t i, int d) const { for (int k = 0; k < NPANE; ++k) if (pane(i, d, k).on) return true; return false; }
    // (1.2.0) BVMax of candle i: biggest in N candles (all, or the same colour), 99 = 99+; 0 when the volume is unknown
    int bvmax(size_t i) const {
        if (i >= C.size() || C[i].vol < 0) return 0;
        const long long v = C[i].vol; const bool g = C[i].c >= C[i].o; int a = 0, b = 0; bool sa = false, sb = false;
        for (size_t j = i; j-- > 0 && !(sa && sb);) { if (C[j].vol < 0) break;
            if (!sa) { if (C[j].vol >= v || a >= 99) sa = true; else ++a; }
            if (!sb && (C[j].c >= C[j].o) == g) { if (C[j].vol >= v || b >= 99) sb = true; else ++b; } }
        return std::min(99, std::max(a, b)); }
    // (1.2.0) V: the volume is the biggest in 99+ and the candle made a new high (low) over the one before
    bool volOn(size_t i, int d) const { return i > 0 && i < C.size() && bvmax(i) >= 99 && (d > 0 ? C[i].h > C[i - 1].h : C[i].l < C[i - 1].l); }
    // the read of one candle for the info box: which side attacked (the new extreme), its four panes
    int infoSide(size_t i) const {
        if (i == 0 || i >= C.size()) return +1;
        const bool up = C[i].h > C[i - 1].h, dn = C[i].l < C[i - 1].l;
        if (up && !dn) return +1;
        if (dn && !up) return -1;
        return C[i].f.s[1] > C[i].f.s[0] ? -1 : +1;
    }
private:
    std::set<std::pair<int, long long>> done_;
    std::set<std::pair<int, long long>> pend_;   // (1.4.0) confirmed stop runs waiting for their pivot
    std::set<std::pair<int, long long>> bvSeen_; // (1.7.0) turned-away candles already logged
    void checkPivots() {
        for (std::set<std::pair<int, long long> >::iterator it = pend_.begin(); it != pend_.end();) {
            long long pe = 0; const int r = pivotOf(C, it->first, it->second, pe, pivotBars);
            if (r < 0) { ++it; continue; }
            PivotRec p; p.side = it->first; p.srEnd = it->second; p.pivEnd = pe; p.ok = r; p.decEnd = C.empty() ? 0 : C.back().end; pivots.push_back(p);
            it = pend_.erase(it);
        }
    }
    long long H(size_t j, int d) const { return d > 0 ? C[j].h : -C[j].l; }   // "further" = higher at a high, lower at a low
    bool newx(size_t j, int d) const { if (j == 0) return true; long long m = H(j - 1, d); for (size_t q = j >= 20 ? j - 20 : 0; q < j; ++q) m = std::max(m, H(q, d)); return H(j, d) > m; }
    void evaluate(int d) {
        if (!covered()) { ++partialSkips; return; }   // (1.3.2) part of the session is missing: a taken level would look fresh
        const size_t i = C.size() - 1;
        // the extreme so far of this part of the session (the first candle at it): RTH, or (1.2.0) London / Asia
        int sg = segOf(C[i].end); if (sg == 0) sg = 3;   // after the RTH close: the RTH run can still confirm on the candles after (as 1.1.0)
        long long best = 0; bool have = false; size_t e = 0;
        for (size_t j = 0; j <= i; ++j) if (segOf(C[j].end) == sg && (!have || H(j, d) > best)) { best = H(j, d); e = j; have = true; }
        if (!have || e + 2 < i) return;                       // the confirmation window of an SR at / before e is over
        for (size_t j = 0; j < e; ++j) if ((sg == 3 || segOf(C[j].end) == sg) && H(j, d) + 1 > H(e, d)) return;   // 1+ tick past every earlier price of the session; (1.2.0) overnight: of this part (Asia / London)
        const size_t kw = e >= 15 ? e - 15 : 0;
        size_t s0 = 0; if (sg != 3) { s0 = e; while (s0 > 0 && segOf(C[s0 - 1].end) == sg) --s0; }   // (1.2.0) the first candle of this part (Asia / London)
        // the levels this push took out: key levels of its side + the 3-hour R1 / R2 (S1 / S2) in force over the window
        struct Cand { std::string name; long long P; size_t from = 0; };   // (1.3.0) from = the first candle whose crossing counts
        std::vector<Cand> cand;
        if (sg == 3) {   // (1.3.0, Rassul 2026-12-07 11:54-11:56 CT "it broke the prior hour low, that counts", "since its a stop run we need to use price
            // highs and lows, so use prior hour low like 1hl", "there are times you can use 3hl or 4hl etc. as long as its a price based level"): the high / low of
            // the last N completed clock hours before the extreme's hour (N = 4, 3, 2, 1: 4HH .. 1HH / 4HL .. 1HL; candles ENDING in (H-N:00, H:00]); it counts
            // when crossed AFTER those hours; the same price for several N = the biggest N only. First in the list = the name shown.
            const long long h1 = floorDiv(C[e].end - 1, 3600) * 3600; size_t from = e + 1, lb = e;
            while (lb > 0 && C[lb - 1].end > h1 - 3600LL * HOUR_N) --lb;   // only the candles of the last HOUR_N + 1 hours are looked at
            for (size_t j = lb; j <= e; ++j) if (C[j].end > h1) { from = j; break; }
            long long last = 0; bool hasLast = false;
            for (int nh = HOUR_N; nh >= 1 && from <= e; --nh) {
                const long long h0 = h1 - 3600LL * nh; long long ex = 0; bool hv = false;
                for (size_t j = lb; j <= e; ++j) if (C[j].end > h0 && C[j].end <= h1) { if (!hv || H(j, d) > ex) ex = H(j, d); hv = true; }
                if (!hv || (hasLast && ex == last)) continue;
                last = ex; hasLast = true; cand.push_back(Cand{ std::to_string(nh) + (d > 0 ? "HH" : "HL"), ex, from });
            }
        }
        for (size_t q = 0; q < levels.size(); ++q) if (levels[q].side == d && !forming(levels[q].name, sg)) cand.push_back(Cand{ levels[q].name, d > 0 ? levels[q].px : -levels[q].px, 0 });
        for (size_t j = kw; j <= e; ++j) {
            const double a = d > 0 ? C[j].r1 : C[j].s1, b = d > 0 ? C[j].r2 : C[j].s2; const char* na = d > 0 ? "R1" : "S1"; const char* nb = d > 0 ? "R2" : "S2";
            for (int z = 0; z < 2; ++z) { const double v = z == 0 ? a : b; if (!(v == v)) continue; const long long P = d > 0 ? (long long)std::llround(v) : -(long long)std::llround(v);
                bool dup = false; for (size_t u = 0; u < cand.size(); ++u) if (cand[u].P == P && cand[u].name == (z == 0 ? na : nb)) dup = true;
                if (!dup) cand.push_back(Cand{ z == 0 ? na : nb, P, 0 }); }
        }
        std::string lvl; long long kc = -1; std::set<size_t> sweep; bool used = false;
        for (size_t u = 0; u < cand.size(); ++u) {
            if (H(e, d) < cand[u].P + 1) continue;
            size_t kf = sg == 2 && isAsia(cand[u].name) ? s0 : cand[u].from; while (kf <= e && H(kf, d) < cand[u].P + 1) ++kf;   // (1.3.0) NHH / NHL from the hour after   // (1.2.0) London: the Asia high / low counts from the London start (made by Asia, not crossed in it)
            if (kf >= kw) { if (!lvl.empty()) lvl += " / "; lvl += cand[u].name; if (kc < 0 || (long long)kf < kc) kc = (long long)kf; sweep.insert(kf); }
            else used = true;
        }
        if (kc < 0) {                                         // no fresh level: past the session's earlier reach after a level was taken
            if (!used || kw == 0 || sg != 3) return;          // (1.2.0) overnight: a fresh key level only (no "reach" run)
            long long reach = H(0, d); for (size_t j = 1; j < kw; ++j) reach = std::max(reach, H(j, d));
            if (H(e, d) < reach + 1) return;
            size_t kr = kw; while (kr <= e && H(kr, d) < reach + 1) ++kr;
            kc = (long long)kr; sweep.insert(kr);
            lvl = d > 0 ? "HOD" : "LOD";   // (1.3.0, Rassul 11:49 "why does it say ONL when onl is far up") a new high / low of the day past the earlier reach (was "<nearest level>-reach")
        }
        // the SR candle
        long long bestKey[4] = { -1, -1, -1, -1 }; long long sr = -1; long long lowKey[4] = { -1, -1, -1, -1 }; long long lowBv = -1; bool anyDone = false;
        for (size_t j = e >= (size_t)std::min(3, PIVOT_BARS) ? e - (size_t)std::min(3, PIVOT_BARS) : 0; j <= e; ++j) {   // (1.6.4) a candle more than PIVOT_BARS before the extreme can never be shown: not picked
            if (isDone(d, C[j].end)) anyDone = true;   // (review) this push was already called: no L line for it
            if (bvSeen_.count(std::make_pair(d, C[j].end))) continue;   // (review) a candle the BV rule turned away stays turned away (a restart / a new BV never calls it: no repaint)
            if (j < 1 || (long long)j < kc || isDone(d, C[j].end) || !newx(j, d) || !(anyOn(j, d) || volOn(j, d))) continue;   // (1.2.0) or V
            if (sg != 3 && !pane(j, d, P_STOPS).on && !volOn(j, d)) continue;   // (1.2.0) overnight: a Stops spike or V
            if (sg != 3 && lastDone(d) >= C[j].end) continue;   // (1.2.0) overnight: never a candle before one already decided   // a candle already decided is not picked again
            const long long key[4] = { strength(j, d), sweep.count(j) ? 1 : 0, (long long)(pane(j, d, P_STOPS).on ? 1 : 0) + (pane(j, d, P_BURST).on ? 1 : 0), (long long)j };
            if (bvAt(j) >= 0 && bvAt(j) < SR_BV_MIN) {   // (1.7.0) the BV rule: remembered (the strongest turned-away candle), never called
                if (lowBv < 0 || std::lexicographical_compare(lowKey, lowKey + 4, key, key + 4)) { for (int z = 0; z < 4; ++z) lowKey[z] = key[z]; lowBv = (long long)j; }
                continue; }
            if (sr < 0 || std::lexicographical_compare(bestKey, bestKey + 4, key, key + 4)) { for (int z = 0; z < 4; ++z) bestKey[z] = key[z]; sr = (long long)j; }
        }
        if (sr < 0) {   // (1.7.0) the window's last candle with only turned-away candidates: logged once (the nightly scores them against the kept ones)
            if (lowBv >= 0 && e + 2 == i && !anyDone && !bvSeen_.count(std::make_pair(d, C[(size_t)lowBv].end))) {
                bvSeen_.insert(std::make_pair(d, C[(size_t)lowBv].end)); BvDrop x; x.side = d; x.srEnd = C[(size_t)lowBv].end; x.bv = bvAt((size_t)lowBv); x.lvl = lvl;
                bvDrops.push_back(x); ++bvDropped; }
            return; }
        const size_t s = (size_t)sr; const int want = d > 0 ? -1 : 1;
        int tb = -1;
        if (colourOf(C[s]) == want || colourOf(C[s]) == 0) tb = 0;
        else if (s + 1 <= i && (colourOf(C[s + 1]) == want || colourOf(C[s + 1]) == 0)) tb = 1;
        else if (s + 2 <= i && colourOf(C[s + 2]) == want) tb = 2;
        else if (s + 2 > i) return;                           // still waiting for its candles
        Call k = read(s, d); k.lvl = lvl; k.tb = tb; k.confEnd = tb >= 0 ? C[s + (size_t)tb].end : 0;
        markDone(d, C[s].end); calls.push_back(k);
        if (tb >= 0) pend_.insert(std::make_pair(d, C[s].end));   // (1.4.0) shown only once its pivot comes
    }
public:
    // every number of the read for SR candle s (side d)
    Call read(size_t s, int d) const {
        Call k; k.side = d; k.srEnd = C[s].end; k.strength = strength(s, d); const int sd = d > 0 ? 0 : 1; const Flow& f = C[s].f;
        for (int q = 0; q < NPANE; ++q) k.p[q] = pane(s, d, q);
        k.nst = f.n[sd]; k.lots = f.s[sd]; k.gl = f.gl[sd]; k.gt = f.gt[sd]; k.vol = C[s].vol; k.vnb = bvmax(s); k.bv = bvAt(s);
        double sumN = 0; int cnt = 0; double sumSz = 0; int cntSz = 0; std::vector<double> lpt;
        for (size_t j = s >= 20 ? s - 20 : 0; j < s; ++j) { if (!C[j].hasFlow) continue; sumN += (double)C[j].f.n[sd]; ++cnt;
            if (C[j].f.n[sd] > 0) { sumSz += (double)C[j].f.s[sd] / (double)C[j].f.n[sd]; ++cntSz; }
            if (C[j].f.ps > 0) lpt.push_back((double)C[j].f.bu[sd] / (double)C[j].f.ps); }
        k.nstR = (double)k.nst / std::max(1.0, cnt > 0 ? sumN / cnt : 0.0);            // floor: at least 1 stop per candle (17:45)
        const double sz = k.nst > 0 ? (double)k.lots / (double)k.nst : 0, szA = cntSz > 0 ? sumSz / cntSz : 0;
        k.szR = szA > 0 && k.nst > 0 ? sz / szA : -1;
        if (!lpt.empty()) { std::sort(lpt.begin(), lpt.end()); const double med = lpt[lpt.size() / 2]; if (med > 0 && f.ps > 0) k.ab = ((double)f.bu[sd] / (double)f.ps) / med; }
        bool on[NKIND] = { false, false, false, false, false, false };
        on[K_BIGLOTS] = k.nst > 0 && (szA > 0 ? sz >= 4.0 * szA : (M.msz > 0 && k.lots >= M.msz));
        on[K_BIGSWEEP] = k.gl > 0 && f.gn[sd] >= 1 && f.gn[sd] <= 3 && k.gt >= 4;
        on[K_ABSORBED] = k.p[P_BURST].on && !k.p[P_SPEED].on;
        on[K_TINY] = k.p[P_TINY].on; on[K_CASCADE] = k.p[P_STOPS].on; on[K_FAST] = k.p[P_SPEED].on;
        int n = 0; for (int q = 0; q < NKIND && n < 2; ++q) if (on[q]) k.kind[n++] = q;
        return k;
    }
};

// ---- text (the read box, the info box) -------------------------------------------------------------------------------------------
inline std::string fmtRatio(double r) { char b[24]; if (r >= 10) std::snprintf(b, sizeof b, "10x+"); else std::snprintf(b, sizeof b, "%.1fx", r); return b; }
inline std::string paneRatio(const PaneRead& p) { if (p.isNew) return "new"; char b[24]; std::snprintf(b, sizeof b, "%.1fx", p.r); return b; }
inline const char* magWord(double r) { return r >= 4 ? "Big" : r >= 2 ? "Moderate" : "Light"; }
inline std::string commas(long long v) { char b[32]; std::snprintf(b, sizeof b, "%lld", v < 0 ? -v : v); std::string s = b, o; int c = 0; for (size_t i = s.size(); i-- > 0;) { o.insert(o.begin(), s[i]); if (++c % 3 == 0 && i > 0) o.insert(o.begin(), ','); } return v < 0 ? "-" + o : o; }
// one line of the read box: text pieces with a style (0 plain, 1 bold, 2 the side colour bold, 3 grey)
struct Piece { std::string t; int style = 0; };
typedef std::vector<Piece> Line;
inline std::string kindsText(const Call& k) {
    std::string t; for (int i = 0; i < 2; ++i) if (k.kind[i] >= 0) { if (!t.empty()) t += " \xB7 "; t += KIND_NAME[k.kind[i]]; }
    return t.empty() ? std::string("Stops") : t;
}
inline std::string kindDetail(const Call& k) {
    char b[64]; b[0] = 0;
    if ((k.kind[0] == K_BIGLOTS || k.kind[0] == K_BIGSWEEP) && k.gt > 0) std::snprintf(b, sizeof b, " \x97 %s lots, %lld ticks", commas(k.gl).c_str(), k.gt);
    else if (k.kind[0] == K_ABSORBED && k.ab > 0) std::snprintf(b, sizeof b, " \x97 %.1fx the normal lots per tick", k.ab);
    return b;
}
inline std::vector<Line> readLines(const Call& k) {
    std::vector<Line> L; Line a;
    a.push_back(Piece{ k.tb == 0 ? "SRc" : "SR", 2 }); a.push_back(Piece{ " \xB7 ", 0 }); a.push_back(Piece{ kindsText(k), 1 }); a.push_back(Piece{ kindDetail(k), 0 });
    L.push_back(a);
    { Line b; b.push_back(Piece{ "Stops: ", 0 }); b.push_back(Piece{ magWord(k.nstR), 1 }); b.push_back(Piece{ " " + fmtRatio(k.nstR) + " \xB7 ", 0 }); b.push_back(Piece{ commas(k.nst), 1 }); b.push_back(Piece{ " stops", 0 }); L.push_back(b); }
    { Line b; b.push_back(Piece{ "Size: ", 0 });
      if (k.szR >= 0) { b.push_back(Piece{ magWord(k.szR), 1 }); b.push_back(Piece{ " " + fmtRatio(k.szR) + " \xB7 ", 0 }); }
      char t[32]; std::snprintf(t, sizeof t, "%.0f", k.nst > 0 ? (double)k.lots / (double)k.nst : 0.0);
      b.push_back(Piece{ t, 1 }); b.push_back(Piece{ " lots each \xB7 " + commas(k.lots) + " total", 0 }); L.push_back(b); }
    for (int r = 0; r < 2; ++r) { Line b;
        for (int z = 0; z < 2; ++z) { const int q = r * 2 + z; if (z) b.push_back(Piece{ "    ", 0 });
            b.push_back(Piece{ std::string(PANE_NAME[q]) + ": ", 0 }); b.push_back(Piece{ wordOf(k.p[q]), k.p[q].on ? 1 : 3 }); b.push_back(Piece{ " " + paneRatio(k.p[q]), 1 }); }
        L.push_back(b); }
    if (k.vnb >= 99) { Line b; b.push_back(Piece{ "Volume: ", 0 }); b.push_back(Piece{ "Big spike", 1 }); b.push_back(Piece{ " 99+", 1 }); L.push_back(b); }   // (1.2.0) V
    return L;
}

// ---- (1.7.0) the WHY bar and the stop-run strip ----------------------------------------------------------------------------------
// WHY = what moved the candle, from the order feed near price (the pane's own per-candle record, OrderFlowFeed.h Rec): the MARKET part =
// lots buyers hit (resting offers filled) minus lots sellers hit (resting bids filled); the LIMIT part = the book's shift = (bids added -
// bids pulled) - (offers added - offers pulled). Green bar = the buyers' side (market + limit parts that are positive), red = the sellers'
// (the negative ones), each split into its market and limit part; the taller bar wins. Research (2026-12-11, Sep 10 - Dec 10 day sessions,
// 7,000-8,300 candles a market): the combined side matches the candle's colour 92-97% (market orders alone 61-78%).
// RATIO = |net| / the median |net| of the last WHY_N decided candles before it IN THE SAME PART of the session (whyPart: Asia, London, the
// day session - a day-open candle is not measured against the overnight; the first WHY_MIN candles of a part have none), median > 0;
// shown from WHY_SHOW, with its size in words (Big 4x+, Moderate 2x+, Light).
static const int WHY_N = 20, WHY_MIN = 5; static const double WHY_SHOW = 3.0;
struct Why {
    bool ok = false;
    long long mBuy = 0, mSell = 0, lUp = 0, lDn = 0;   // the market part (buyers / sellers, one is 0), the limit part (book up / down, one is 0)
    long long bidNet = 0, askNet = 0;                   // the book per side: bids added - pulled, offers added - pulled (+ = stacked, - = pulled)
    long long green() const { return mBuy + lUp; }
    long long red() const { return mSell + lDn; }
    long long net() const { return green() - red(); }
};
inline Why whyOf(long long hitBid, long long hitAsk, long long addBid, long long pullBid, long long addAsk, long long pullAsk) {
    Why w; w.ok = true;
    const long long dm = hitAsk - hitBid, dl = (addBid - pullBid) - (addAsk - pullAsk);
    if (dm > 0) w.mBuy = dm; else w.mSell = -dm;
    if (dl > 0) w.lUp = dl; else w.lDn = -dl;
    w.bidNet = addBid - pullBid; w.askNet = addAsk - pullAsk;
    return w;
}
// (1.7.0) the part of the session a candle belongs to (its END in local seconds): session number x 4 + 1 Asia (17:00 - 2:00 CT), 2 London
// (2:00 to the market's day open), 3 the day session, 0 after the day close
inline long long whyPart(long long endLocal, int spb, const Mkt& M) {
    const long long t0 = endLocal - spb, st = (t0 % 86400 + 86400) % 86400 / 60, sess = floorDiv(t0 - 17 * 3600, 86400);
    const int part = st >= M.rthOpen && st < M.rthClose ? 3 : (st >= 17 * 60 || st < 120) ? 1 : st < M.rthOpen ? 2 : 0;
    return sess * 4 + part;
}
// prevAbs = |net| of the earlier candles (any order, the newest WHY_N); -1 = not enough of them or a zero median
inline double whyRatio(long long net, std::vector<long long> prevAbs) {
    if ((int)prevAbs.size() < WHY_MIN) return -1;
    std::sort(prevAbs.begin(), prevAbs.end());
    const size_t n = prevAbs.size();
    const double med = n % 2 ? (double)prevAbs[n / 2] : ((double)prevAbs[n / 2 - 1] + (double)prevAbs[n / 2]) / 2.0;
    if (!(med > 0)) return -1;
    return (double)(net < 0 ? -net : net) / med;
}
// (1.7.0, Rassul 10:15 "i need to see ratios to help normalize and to judge if it is above average") every number of the read as a ratio
// against the same earlier candles as the push: |value| / the median |value| of the last WHY_N candles of the same part (-1 = n/a)
struct WhyX { double net = -1, mkt = -1, book = -1, bid = -1, ask = -1; };
inline WhyX whyRatios(const Why& w, const std::vector<Why>& prev) {   // prev = the earlier candles (newest first or any order)
    WhyX x; if (!w.ok) return x;
    std::vector<long long> n, m, k, b, a; n.reserve(prev.size()); m.reserve(prev.size()); k.reserve(prev.size()); b.reserve(prev.size()); a.reserve(prev.size());
    auto ab = [](long long v) { return v < 0 ? -v : v; };
    for (const Why& q : prev) { if (!q.ok) continue; n.push_back(ab(q.net())); m.push_back(ab(q.mBuy - q.mSell)); k.push_back(ab(q.lUp - q.lDn)); b.push_back(ab(q.bidNet)); a.push_back(ab(q.askNet)); }
    x.net = whyRatio(w.net(), n); x.mkt = whyRatio(w.mBuy - w.mSell, m); x.book = whyRatio(w.lUp - w.lDn, k); x.bid = whyRatio(w.bidNet, b); x.ask = whyRatio(w.askNet, a);
    return x;
}
// the box lines of a candle's why bar (style 4 = green bold, 5 = red bold)
inline std::vector<Line> whyLines(const Why& w, double ratio) {
    std::vector<Line> L; if (!w.ok) return L;
    const long long net = w.net();
    { Line a; a.push_back(Piece{ "Why: ", 0 });
      if (net == 0) a.push_back(Piece{ "even", 1 });
      else { a.push_back(Piece{ (ratio >= 0 ? std::string(magWord(ratio)) + (net > 0 ? " buyers " : " sellers ") + fmtRatio(ratio) : std::string(net > 0 ? "Buyers" : "Sellers")), net > 0 ? 4 : 5 });
             if (ratio >= 0) a.push_back(Piece{ " (" + fmtRatio(WHY_SHOW) + ")", 0 }); }
      L.push_back(a); }
    { Line b; b.push_back(Piece{ "Hits: ", 0 });
      if (w.mBuy > 0) b.push_back(Piece{ "buyers +" + commas(w.mBuy), 4 }); else if (w.mSell > 0) b.push_back(Piece{ "sellers +" + commas(w.mSell), 5 }); else b.push_back(Piece{ "even", 3 });
      b.push_back(Piece{ " \xB7 Book: ", 0 });
      if (w.lUp > 0) b.push_back(Piece{ "up +" + commas(w.lUp), 4 }); else if (w.lDn > 0) b.push_back(Piece{ "down +" + commas(w.lDn), 5 }); else b.push_back(Piece{ "even", 3 });
      L.push_back(b); }
    return L;
}
// the letters next to a shown stop run's dot: line 1 = what spiked (S B T Y, V = volume biggest in 99+), line 2 = its type (the top two kinds)
inline void stripOf(const Call& k, std::string& l1, std::string& l2) {
    l1.clear(); l2.clear();
    for (int q = 0; q < NPANE; ++q) if (k.p[q].on) l1 += PANE_LETTER[q];
    if (k.vnb >= 99) l1 += 'V';
    for (int i = 0; i < 2; ++i) if (k.kind[i] >= 0 && k.kind[i] < NKIND) l2 += KIND_LETTER[k.kind[i]];
}

// ---- the journal ---------------------------------------------------------------------------------------------------------------
inline std::vector<std::string> split(const std::string& s, char c = '|') { std::vector<std::string> v; size_t a = 0; for (;;) { const size_t b = s.find(c, a); v.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos) break; a = b + 1; } return v; }
inline bool num(const std::string& s, long long& v) { if (s.empty() || s.size() > 20) return false; char* e = nullptr; const long long x = std::strtoll(s.c_str(), &e, 10); if (!e || *e) return false; v = x; return true; }
inline bool dnum(const std::string& s, double& v) { if (s.empty() || s.size() > 24) return false; char* e = nullptr; const double x = std::strtod(s.c_str(), &e); if (!e || *e || !(x == x) || x > 1e15 || x < -1e15) return false; v = x; return true; }
inline std::string flowLine(long long end, const Flow& f) {
    char b[400]; std::snprintf(b, sizeof b, "F|%lld|%d|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld|%lld", end, f.ok ? 1 : 0, f.ps,
        f.bu[0], f.s[0], f.n[0], f.ct[0], f.gl[0], f.gn[0], f.gt[0], f.bu[1], f.s[1], f.n[1], f.ct[1], f.gl[1], f.gn[1], f.gt[1]);
    return b;
}
inline std::string callLine(const Call& k) {
    std::string lv = k.lvl; for (size_t i = 0; i < lv.size(); ++i) if (lv[i] == '|' || lv[i] == '\n' || lv[i] == '\r') lv[i] = ' ';
    char b[700]; int n = std::snprintf(b, sizeof b, "%c|%d|%lld|%lld|%d|%s|%d|%d|%d|%lld|%lld|%.3f|%lld|%.3f|%lld|%.3f", k.tb >= 0 ? 'R' : 'X', k.side, k.srEnd, k.confEnd, k.tb, lv.c_str(), k.strength,
        k.kind[0], k.kind[1], k.gl, k.gt, k.ab, k.nst, k.nstR, k.lots, k.szR);
    for (int q = 0; q < NPANE && n > 0 && n < (int)sizeof b; ++q) n += std::snprintf(b + n, sizeof b - (size_t)n, "|%lld|%lld|%.3f|%d|%d|%d|%d", k.p[q].v, k.p[q].prev, k.p[q].r, k.p[q].isNew ? 1 : 0, k.p[q].on ? 1 : 0, k.p[q].nb, k.p[q].big ? 1 : 0);
    if (n > 0 && n < (int)sizeof b) std::snprintf(b + n, sizeof b - (size_t)n, "|%lld|%d|%d", k.vol, k.vnb, k.bv);   // (1.2.0) the volume and its BVMax; (1.7.0) + its BV (3 more fields)
    return b;
}

// ---- (1.6.0) refill absorption in the pullback of Price Wave's latest Rly / Cob ---------------------------------------------------
// Tested 2026-12-09 on 36 pullbacks (6 markets): the best of 9 versions. A refill = a resting order on the DEFENDING side (bids in a Rly
// pullback, offers in a Cob pullback) traded, and a new order on the same side at the same price arrived within 1 s (an iceberg / a
// defender re-posting); counted once per price per second. Zone = the Rly origin up to 8 / 12 of the wave (the 38.2% box). A candle is
// an A when its zone refills are ABS_RATIO (1.9x) or more of the average of the earlier pullback candles with refills (2+ needed), the
// candle reached the zone (low at or under the zone top + one box; mirrored for a Cob) and held (closed in its upper half; lower half for a
// Cob). The pullback ends when a candle closes beyond the origin. Measured: 7 / 22 turns caught, 9 false, 44% right when it fires (chance 30%).
static const double ABS_RATIO = 1.9;
static const long long REFILL_MS = 1000;
static const int ABS_BOXES = 12, ABS_ZONE = 8, ABS_MIN_PRIOR = 2;
struct AbsWave { int dir = 0; long long org = 0, ext = 0, extEnd = 0; bool active = true; };   // (1.6.3) active = Price Wave's 5th field (the pullback still runs)   // ticks; dir +1 Rly (bids defend) / -1 Cob (offers); extEnd = the extreme candle's end
inline bool sameWave(const AbsWave& a, const AbsWave& b) { return a.dir == b.dir && a.org == b.org && a.ext == b.ext && a.extEnd == b.extEnd; }
// the zone in ticks [lo, hi] (the defending side's prices)
inline void absZone(const AbsWave& w, long long& lo, long long& hi, int zone = ABS_ZONE) {
    const double bw = (double)(w.ext > w.org ? w.ext - w.org : w.org - w.ext) / ABS_BOXES;
    if (w.dir > 0) { lo = w.org; hi = w.org + (long long)std::floor(zone * bw + 1e-9); }
    else { hi = w.org; lo = w.org - (long long)std::floor(zone * bw + 1e-9); }
}
// (1.6.1) the nightly's tuned absorption setting for a market (lsFlexLevels\LRA-Absorb-<MKT>.csv: VERSION|1, MARKET, ABS_RATIO 1.0 .. 5.0,
// ZONE_BOXES 4 .. 12, HELD 0 / 1); false = keep the defaults (a missing / wrong-market / garbled file)
struct AbsParams { double ratio = ABS_RATIO; int zone = ABS_ZONE; bool held = true; };
inline bool tunedAbs(const std::string& text, const std::string& m, AbsParams& out) {
    AbsParams p; bool mk = false, ver = false; size_t a = 0;
    while (a < text.size()) { size_t b = text.find('\n', a); if (b == std::string::npos) b = text.size();
        std::string l = text.substr(a, b - a); if (!l.empty() && l[l.size() - 1] == '\r') l.erase(l.size() - 1); a = b + 1;
        const size_t bar = l.find('|'); if (bar == std::string::npos) continue;
        const std::string k = l.substr(0, bar), v = l.substr(bar + 1); char* e = nullptr;
        if (k == "VERSION") ver = v == "1";
        else if (k == "MARKET") mk = v == m;
        else if (k == "ABS_RATIO") { const double x = std::strtod(v.c_str(), &e); if (e && e != v.c_str() && !*e && x >= 1.0 && x <= 5.0) p.ratio = x; }
        else if (k == "ZONE_BOXES") { const long x = std::strtol(v.c_str(), &e, 10); if (e && e != v.c_str() && !*e && x >= 4 && x <= 12) p.zone = (int)x; }
        else if (k == "HELD") { if (v == "0") p.held = false; else if (v == "1") p.held = true; } }
    if (!ver || !mk) return false;
    out = p; return true;
}
class RefillTracker {
public:
    int spb = 180;
    long long firstMs() const { return first_; }
    // the feed ran over the whole candle that ends at endSec
    bool covers(long long endSec) const { return first_ >= 0 && first_ <= (endSec - spb) * 1000 && now_ >= endSec * 1000; }
    // a fill on a resting order (side 0 = bid, 1 = offer)
    void onFill(long long tMs, int side, long long px) { if (side < 0 || side > 1 || px <= 0) return; tick(tMs); last_[side][px] = tMs; if (last_[side].size() > 4096) prune(tMs); }
    // a new resting order: a refill when the same side traded at the same price within REFILL_MS
    void onNew(long long tMs, int side, long long px) {
        if (side < 0 || side > 1 || px <= 0) return;
        tick(tMs);
        const std::map<long long, long long>::const_iterator it = last_[side].find(px);
        if (it == last_[side].end() || tMs < it->second || tMs - it->second > REFILL_MS) return;
        const long long sec = floorDiv(tMs, 1000);
        if (sec != sec_) { sec_ = sec; seen_.clear(); }
        if (!seen_.insert(px * 2 + side).second) return;
        const long long end = (floorDiv(sec, spb) + 1) * spb;
        ++cnt_[end].n[side][px];
        if (cnt_.size() > 400) cnt_.erase(cnt_.begin());
    }
    void advance(long long tMs) { tick(tMs); }
    // the refills of the candle ending at end on one side inside [lo, hi] (ticks)
    long long count(long long end, int side, long long lo, long long hi) const {
        const std::map<long long, C>::const_iterator c = cnt_.find(end); if (c == cnt_.end() || side < 0 || side > 1) return 0;
        long long s = 0; for (std::map<long long, long long>::const_iterator it = c->second.n[side].lower_bound(lo); it != c->second.n[side].end() && it->first <= hi; ++it) s += it->second;
        return s;
    }
    size_t candles() const { return cnt_.size(); }
private:
    struct C { std::map<long long, long long> n[2]; };
    std::map<long long, long long> last_[2]; std::map<long long, C> cnt_; std::set<long long> seen_;
    long long first_ = -1, now_ = -1, sec_ = -1;
    void tick(long long tMs) { if (first_ < 0) first_ = tMs; if (tMs > now_) now_ = tMs; }
    void prune(long long tMs) { for (int s = 0; s < 2; ++s) for (std::map<long long, long long>::iterator it = last_[s].begin(); it != last_[s].end();) { if (tMs - it->second > REFILL_MS) last_[s].erase(it++); else ++it; } }
};
struct AbsRec { long long end = 0; int dir = 0; double ratio = 0; long long n = 0; long long org = 0, ext = 0; double thr = 0; };   // (1.6.4) thr = the threshold it fired at
class AbsDecider {
public:
    long long decided = 0, uncovered = 0;
    AbsParams prm;                                                        // (1.6.1) the nightly's setting (defaults 1.9x / 8 boxes / held)
    const AbsWave& wave() const { return w_; }
    bool ended() const { return dead_; }
    // the wave in force (Price Wave's latest Rly / Cob); a different one starts a new pullback history
    // returns true when it is a different wave (the host then replays the candles already fed with emit = false)
    bool setWave(const AbsWave& w) { if (sameWave(w, w_)) { if (!w.active) dead_ = true; return false; } w_ = w; hist_.clear(); dead_ = !w.active; last_ = LLONG_MIN; return true; }
    // one closed candle (ticks); covered = the order feed ran over all of it; n = its zone refills on the defending side. true = an A.
    bool add(long long end, long long h, long long l, long long c, bool covered, long long n, AbsRec& out, bool emit = true) {
        if (!w_.dir || dead_ || end <= w_.extEnd || end <= last_) return false;
        last_ = end;
        long long lo = 0, hi = 0; absZone(w_, lo, hi, prm.zone);
        const double bw = (double)(w_.ext > w_.org ? w_.ext - w_.org : w_.org - w_.ext) / ABS_BOXES;
        const bool inZone = w_.dir > 0 ? (double)l <= (double)hi + bw : (double)h >= (double)lo - bw;
        const bool held = !prm.held || (w_.dir > 0 ? 2 * c >= h + l : 2 * c <= h + l);
        bool isA = false;
        if (covered) {
            double s = 0; int k = 0; for (size_t i = 0; i < hist_.size(); ++i) if (hist_[i] > 0) { s += (double)hist_[i]; ++k; }
            const double r = k >= ABS_MIN_PRIOR && s > 0 ? (double)n / (s / k) : 0.0;
            if (emit) ++decided;
            if (emit && n > 0 && r >= prm.ratio && inZone && held) { isA = true; out = AbsRec(); out.end = end; out.dir = w_.dir; out.ratio = r; out.n = n; out.org = w_.org; out.ext = w_.ext; out.thr = prm.ratio; }
            hist_.push_back(n);
        } else if (emit) ++uncovered;
        if (w_.dir > 0 ? c < w_.org : c > w_.org) dead_ = true;
        if (w_.dir > 0 ? h > w_.ext : l < w_.ext) dead_ = true;         // (1.6.3) traded beyond the extreme: the pullback is over            // closed beyond the origin: the pullback is over
        return isA;
    }
private:
    AbsWave w_; std::vector<long long> hist_; bool dead_ = false; long long last_ = LLONG_MIN;
};
inline std::string absLine(const AbsRec& a) { char b[160]; std::snprintf(b, sizeof b, "A|%lld|%d|%.2f|%lld|%lld|%lld|%.2f", a.end, a.dir, a.ratio, a.n, a.org, a.ext, a.thr); return b; }   // (1.6.4) + the threshold
// Price Wave's LRA_PBA_ value ("<ms>|dir,origin,extreme,extremeChartTime,active[,...]") -> the wave in ticks; false = none / malformed
inline bool parseWave(const std::string& v, double tick, long long offS, long long& stampMs, AbsWave& w) {
    if (!(tick > 0) || v.size() >= 400) return false;
    const size_t bar = v.find('|'); if (bar == std::string::npos) return false;
    const std::string st = v.substr(0, bar); if (st.empty() || st.size() > 19) return false;
    for (size_t i = 0; i < st.size(); ++i) if (st[i] < '0' || st[i] > '9') return false;
    stampMs = std::strtoll(st.c_str(), nullptr, 10);
    std::vector<std::string> f; { size_t a = bar + 1; for (;;) { const size_t c = v.find(',', a); f.push_back(v.substr(a, c == std::string::npos ? std::string::npos : c - a)); if (c == std::string::npos || f.size() >= 8) break; a = c + 1; } }
    if (f.size() < 5) return false;
    char* e = nullptr; const long d = std::strtol(f[0].c_str(), &e, 10); if (!e || *e || (d != 1 && d != -1)) return false;
    e = nullptr; const double org = std::strtod(f[1].c_str(), &e); if (!e || *e || !std::isfinite(org) || !(org > 0)) return false;
    e = nullptr; const double ext = std::strtod(f[2].c_str(), &e); if (!e || *e || !std::isfinite(ext) || !(ext > 0)) return false;
    e = nullptr; const long long t = std::strtoll(f[3].c_str(), &e, 10); if (!e || *e || t <= 0) return false;
    if (d > 0 ? !(ext > org) : !(ext < org)) return false;
    w = AbsWave(); w.dir = (int)d; w.org = (long long)std::llround(org / tick); w.ext = (long long)std::llround(ext / tick); w.extEnd = t + offS;
    w.active = !(f.size() > 4 && f[4] == "0");
    return w.org > 0 && w.ext > 0 && w.ext != w.org;
}
struct Journal {
    double tick = 0; std::string version; long long lines = 0, bad = 0;
    std::map<long long, Flow> flows;                 // candle end -> flow
    std::map<std::pair<int, long long>, Call> calls; // (side, SR candle end) -> call (R = confirmed, X = failed)
    std::map<long long, AbsRec> abs;                 // (1.6.0) candle end -> its refill absorption A (A lines)
    std::map<std::pair<int, long long>, PivotRec> piv; // (1.4.0) (side, SR candle end) -> its pivot (P lines; the first decision stands)
    std::map<std::pair<int, long long>, BvDrop> drops; // (1.7.0) the stop-run candles the BV rule turned away (L lines)
    // (1.4.0) a journal written by 1.4.0+ (its header, or any P line): its stop runs show only with a pivot; an older journal shows them all
    bool pivotRule() const { if (!piv.empty()) return true; int ma = 0, mi = 0; return std::sscanf(version.c_str(), "%d.%d", &ma, &mi) == 2 && (ma > 1 || (ma == 1 && mi >= 4)); }
    void add(const std::string& raw) {
        std::string l = raw; if (!l.empty() && l[l.size() - 1] == '\r') l.erase(l.size() - 1);
        if (l.empty()) return;
        ++lines; const std::vector<std::string> f = split(l);
        if (f[0] == "H" && f.size() >= 3) { double t = 0; if (dnum(f[1], t) && t > 0) tick = t; version = f[2]; return; }
        if (f[0] == "F" && f.size() == 18) {
            long long v[17]; for (int i = 0; i < 17; ++i) if (!num(f[(size_t)i + 1], v[i])) { ++bad; return; }
            Flow x; x.ok = v[1] != 0; x.ps = v[2];
            for (int s = 0; s < 2; ++s) { const int o = 3 + s * 7; x.bu[s] = v[o]; x.s[s] = v[o + 1]; x.n[s] = v[o + 2]; x.ct[s] = v[o + 3]; x.gl[s] = v[o + 4]; x.gn[s] = v[o + 5]; x.gt[s] = v[o + 6]; }
            flows[v[0]] = x; return;
        }
        if (f[0] == "A" && (f.size() == 7 || f.size() == 8)) {   // (1.6.4) 8 = with the threshold   // (1.6.0) A|end|dir|ratio|refills|origin|extreme (ticks)
            AbsRec r; long long d = 0; double x = 0;
            if (!num(f[1], r.end) || !num(f[2], d) || !dnum(f[3], x) || !num(f[4], r.n) || !num(f[5], r.org) || !num(f[6], r.ext) || (d != 1 && d != -1) || !(x > 0) || x > 1e6) { ++bad; return; }
            if (f.size() == 8) { double t = 0; if (dnum(f[7], t) && t > 0 && t < 100) r.thr = t; }
            r.dir = (int)d; r.ratio = x; if (abs.find(r.end) == abs.end()) abs[r.end] = r; return;
        }
        if (f[0] == "P" && (f.size() == 5 || f.size() == 6)) {   // (1.4.0) P|side|srEnd|pivotEnd|ok (1.6.3: |decidedEnd)
            long long a = 0, b2 = 0, c = 0, o = 0, de = 0;
            if (!num(f[1], a) || !num(f[2], b2) || !num(f[3], c) || !num(f[4], o) || (a != 1 && a != -1) || (o != 0 && o != 1) || (f.size() == 6 && (!num(f[5], de) || de < 0))) { ++bad; return; }
            PivotRec p; p.side = (int)a; p.srEnd = b2; p.pivEnd = c; p.ok = (int)o; p.decEnd = de;
            if (piv.find(std::make_pair(p.side, p.srEnd)) == piv.end()) piv[std::make_pair(p.side, p.srEnd)] = p;
            return;
        }
        if (f[0] == "L" && f.size() == 5) {   // (1.7.0) L|side|srEnd|bv|level: a stop-run candle the BV rule turned away
            BvDrop x; long long a = 0, b2 = 0, v = 0;
            if (!num(f[1], a) || !num(f[2], b2) || !num(f[3], v) || (a != 1 && a != -1) || v < 0 || v > 99) { ++bad; return; }
            x.side = (int)a; x.srEnd = b2; x.bv = (int)v; x.lvl = f[4]; if (drops.find(std::make_pair(x.side, x.srEnd)) == drops.end()) drops[std::make_pair(x.side, x.srEnd)] = x; return;
        }
        if ((f[0] == "R" || f[0] == "X") && (f.size() == 16 + 7 * NPANE || f.size() == 18 + 7 * NPANE || f.size() == 19 + 7 * NPANE)) {   // (1.2.0) + vol, BVMax; (1.7.0) + BV
            Call k; long long a = 0, b2 = 0, c = 0, t = 0;
            if (!num(f[1], a) || !num(f[2], b2) || !num(f[3], c) || !num(f[4], t)) { ++bad; return; }
            k.side = (int)a; k.srEnd = b2; k.confEnd = c; k.tb = (int)t; k.lvl = f[5];
            long long x = 0; double y = 0;
            if (num(f[6], x)) k.strength = (int)x;
            if (num(f[7], x)) k.kind[0] = (int)x;
            if (num(f[8], x)) k.kind[1] = (int)x;
            if (num(f[9], x)) k.gl = x;
            if (num(f[10], x)) k.gt = x;
            if (dnum(f[11], y)) k.ab = y;
            if (num(f[12], x)) k.nst = x;
            if (dnum(f[13], y)) k.nstR = y;
            if (num(f[14], x)) k.lots = x;
            if (dnum(f[15], y)) k.szR = y;
            for (int q = 0; q < NPANE; ++q) { const size_t o = 16 + (size_t)q * 7; PaneRead& p = k.p[q];
                if (num(f[o], x)) p.v = x;
                if (num(f[o + 1], x)) p.prev = x;
                if (dnum(f[o + 2], y)) p.r = y;
                if (num(f[o + 3], x)) p.isNew = x != 0;
                if (num(f[o + 4], x)) p.on = x != 0;
                if (num(f[o + 5], x)) p.nb = (int)x;
                if (num(f[o + 6], x)) p.big = x != 0; }
            if (f.size() >= 18 + 7 * NPANE) { if (num(f[16 + 7 * NPANE], x)) k.vol = x; if (num(f[17 + 7 * NPANE], x) && x >= 0 && x <= 99) k.vnb = (int)x; }
            if (f.size() == 19 + 7 * NPANE && num(f[18 + 7 * NPANE], x) && x >= 0 && x <= 99) k.bv = (int)x;
            if ((k.side != 1 && k.side != -1) || k.kind[0] < -1 || k.kind[0] >= NKIND || k.kind[1] < -1 || k.kind[1] >= NKIND || k.tb < -1 || k.tb > 2) { ++bad; return; }
            if (calls.find(std::make_pair(k.side, k.srEnd)) == calls.end()) calls[std::make_pair(k.side, k.srEnd)] = k;   // the first decision stands
            return;
        }
        ++bad;
    }
};
// the drawn score of an SR bar (0..50): the strongest pane, biggest in N or 12.5 x its ratio
inline double barScore(const Call& k) { double s = 0; for (int q = 0; q < NPANE; ++q) if (k.p[q].on) s = std::max(s, std::max((double)std::min(k.p[q].nb, 50), std::min(50.0, 12.5 * (k.p[q].isNew ? 4.0 : k.p[q].r)))); if (k.vnb >= 99) s = 50; return std::max(10.0, s); }   // (1.2.0) V = the tallest bar
// (1.1.0) the market's latest CONFIRMED stop run as the SR column's shared line (StopRunHL 1.5.0 reads it):
// "ms|sess|dir|name|t|x|adrD|lv|back|isExt|hb|abs|mbo|mboX|src" - dir +1 = sell stops under a low (green), -1 = buy stops over a high;
// name = the first level ("PDL" of "PDL / ONL", "LonLO" of "LonLO-reach"), t = the SR candle (its end), x = mboX = the stop count vs
// normal, mbo 3 / 2 / 1 = Big / Moderate / Light (magWord), src 2 = SRc (it confirmed itself) else 1. No confirmed run = dir 0 (14 fields).
inline long long boardSession(long long t) { const long long d = (t >= 0 ? t : t - 86399) / 86400, mod = t - d * 86400; return mod >= 17 * 3600 ? d + 1 : d; }
// (1.2.1, Rassul 2026-12-07 09:36 "you only need to mention 1 level, starting with the overnight, then session, then phr, then dly, then weekly")
// the one level a tile names: the first token by rank ON > Asia / London > prior hour > daily (PD / PF) > weekly; anything else (R1, S1 ...) ranks last
inline int levelRank(const std::string& t) {   // (1.3.3) ON > London > Asia > ...; (1.7.2, Rassul 2026-12-01 "overnight first, lon, asia, phr, then daily and weekly") the prior hours before daily
    if (t == "ONH" || t == "ONL") return 0;
    if (t == "LonHI" || t == "LonLO") return 1;
    if (t == "AsiaHI" || t == "AsiaLO" || t == "AHI" || t == "ALO") return 2;
    if (t == "PhrH" || t == "PhrL" || t == "PHH" || t == "PHL") return 3;   // the prior hour (the hour before the RTH open): a session level
    if (t == "PDH" || t == "PDL" || t == "PFH" || t == "PFL") return 4;
    if (t == "PWH" || t == "PWL" || t == "CWH" || t == "CWL") return 5;
    if (t.size() == 3 && t[0] >= '1' && t[0] <= '9' && t[1] == 'H' && (t[2] == 'H' || t[2] == 'L')) return 6;   // (1.3.0) 1HH .. 4HL: the rolling prior hours, after the key levels (1.3.3)
    return 7; }
inline std::string boardName(const std::string& lvl, int& n) {
    n = lvl.empty() ? 0 : 1; for (size_t i = lvl.find(" / "); i != std::string::npos; i = lvl.find(" / ", i + 3)) ++n;
    std::string f, best; int br = 99; size_t a = 0;
    while (a <= lvl.size()) { size_t b = lvl.find_first_of("/+ ", a); if (b == std::string::npos) b = lvl.size();
        std::string t = lvl.substr(a, b - a); const size_t rr = t.find("-reach"); if (rr != std::string::npos && rr > 0) t = t.substr(0, rr);
        if (!t.empty()) { const int k = levelRank(t); if (k < br) { br = k; best = t; } }
        a = b + 1; }
    f = best;
    std::string o; for (char c : f) { if (o.size() >= 12) break; if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c; } return o;
}
// (1.5.0) the nightly's tuned PIVOT_BARS for market m from LRA-StopSpike-<MKT>.csv ("VERSION|1", "MARKET|ES", "PIVOT_BARS|3", ...): 1 .. 6, -1 = none / garbled / another market
inline int tunedPivotBars(const std::string& text, const std::string& m) {
    int pb = -1; bool mk = false, ver = false; size_t a = 0;
    while (a < text.size()) { size_t b = text.find('\n', a); if (b == std::string::npos) b = text.size();
        std::string l = text.substr(a, b - a); if (!l.empty() && l[l.size() - 1] == '\r') l.erase(l.size() - 1); a = b + 1;
        const std::vector<std::string> f = split(l); if (f.size() != 2) continue; long long v = 0;
        if (f[0] == "VERSION") ver = f[1] == "1"; else if (f[0] == "MARKET") mk = f[1] == m; else if (f[0] == "PIVOT_BARS" && num(f[1], v) && v >= 1 && v <= 6) pb = (int)v; }
    return ver && mk ? pb : -1;
}
inline std::string dropLine(const BvDrop& x) { std::string lv = x.lvl; for (size_t i = 0; i < lv.size(); ++i) if (lv[i] == '|' || lv[i] == '\n' || lv[i] == '\r') lv[i] = ' ';
    char b[300]; std::snprintf(b, sizeof b, "L|%d|%lld|%d|%s", x.side, x.srEnd, std::max(0, std::min(99, x.bv)), lv.c_str()); return b; }   // (1.7.0)
inline std::string pivotLine(const PivotRec& p) { char b[120]; std::snprintf(b, sizeof b, "P|%d|%lld|%lld|%d|%lld", p.side, p.srEnd, p.pivEnd, p.ok, p.decEnd); return b; }
// (1.4.0) is this stop run drawn (pane bar, SR / SRc / c, Price Wave badge, SR column)? confirmed, and (a 1.4.0+ journal) its high / low turned into a
// pivot on its candle or within PIVOT_BARS after it, and no later confirmed stop run of the same side is at the same pivot (one per pivot: the nearest)
inline bool shown(const Journal& J, const Call& k) {
    if (k.tb < 0) return false;
    if (!J.pivotRule()) return true;
    const std::map<std::pair<int, long long>, PivotRec>::const_iterator it = J.piv.find(std::make_pair(k.side, k.srEnd));
    if (it == J.piv.end() || it->second.ok != 1) return false;
    // (1.6.3) one per pivot, never removing one already drawn: the run that became visible first (max of its confirmation and its pivot
    // decision) stays, a tie goes to the nearest (the later SR candle); journals without the decision candle keep the 1.4.0 rule (the nearest)
    const long long kVis = std::max(k.confEnd, it->second.decEnd);
    for (std::map<std::pair<int, long long>, PivotRec>::const_iterator q = J.piv.begin(); q != J.piv.end(); ++q) {
        if (q->second.ok != 1 || q->first.first != k.side || q->second.pivEnd != it->second.pivEnd || q->first.second == k.srEnd) continue;
        const std::map<std::pair<int, long long>, Call>::const_iterator c = J.calls.find(q->first); if (c == J.calls.end() || c->second.tb < 0) continue;
        if (it->second.decEnd <= 0 || q->second.decEnd <= 0) { if (q->first.second > k.srEnd) return false; continue; }
        const long long qVis = std::max(c->second.confEnd, q->second.decEnd);
        if (qVis < kVis || (qVis == kVis && q->first.second > k.srEnd)) return false;
    }
    return true;
}
inline const Call* latestConfirmed(const Journal& J) {
    const Call* b = nullptr;
    for (std::map<std::pair<int, long long>, Call>::const_iterator it = J.calls.begin(); it != J.calls.end(); ++it) { const Call& k = it->second; if (!shown(J, k)) continue;   // (1.4.0) was tb < 0
        if (!b || k.srEnd > b->srEnd || (k.srEnd == b->srEnd && k.confEnd > b->confEnd)) b = &k; }
    return b;
}
// (1.3.0, Rassul 11:59 CT "you can use BVMax and VolTH value on that line instead") VolTH of the candle ending at end = its volume / the average
// volume of the 14 candles before it (= lsVolRead's VolTH; candles with no volume skipped); -1 = unknown
inline double volThAt(const std::vector<Candle>& C, long long end) {
    for (size_t i = C.size(); i-- > 0;) { if (C[i].end != end) continue; if (C[i].vol < 0) return -1;
        double s = 0; int n = 0; for (size_t j = i; j-- > 0 && n < 14;) { if (C[j].vol <= 0) continue; s += (double)C[j].vol; ++n; }
        return n == 14 && s > 0 ? (double)C[i].vol / (s / 14.0) : -1; }
    return -1;
}
inline std::string boardLine(long long ms, long long lastEnd, const Journal& J, const std::vector<Candle>* C = nullptr) {
    char b[260]; const Call* k = latestConfirmed(J);
    if (!k) { std::snprintf(b, sizeof b, "%lld|%lld|0||0|-1|-1|0|0|0|-1|0|-1|-1", ms, boardSession(lastEnd)); return b; }
    int n = 0; const std::string nm = boardName(k->lvl, n); const double x = std::max(0.0, std::min(999.0, k->nstR));
    const int g = x >= 4 ? 3 : x >= 2 ? 2 : 1;   // = magWord
    const double vt = C ? volThAt(*C, k->srEnd) : -1.0;
    std::snprintf(b, sizeof b, "%lld|%lld|%d|%s|%lld|%.2f|-1.000|%d|1|0|-1.00|0|%d|%.2f|%d|%d|%.2f", ms, boardSession(k->srEnd), k->side > 0 ? -1 : 1, nm.c_str(), k->srEnd, x,
                  std::min(n, 50), g, x, k->tb == 0 ? 2 : 1, k->vol >= 0 ? std::max(0, std::min(99, k->vnb)) : -1, vt >= 0 ? std::min(vt, 999.0) : -1.0);   // (1.3.0) 16th field = the SR candle's BVMax, 17th = its VolTH (-1 = unknown) for the SR tile
    return b;
}

// ---- (1.7.0) THE READ: why and how the candle happened (Rassul 10:04 "the price bar is what happened and the indicator explains why and
// how it happened"). The box over a candle: 1 what (time, up / down ticks, the push's size in words + ratio), 2 why (who hit, which way
// the book moved), 3 the book per side (bids / offers stacked or pulled), 4 how (one sentence: market-led, book-led or absorbed), 5 the stop run
// when the candle is one, 6 under it its pace (the four data points; the ones that spiked in bold). Style 4 = green, 5 = red, 2 = the box side.
inline std::string bookPhrase(const Why& w, bool up) {
    if (up) return std::string(w.askNet < 0 && w.bidNet > 0 ? "bids stacked and offers were pulled" : w.askNet < 0 ? "offers were pulled" : "bids stacked more than offers") + " - the book lifted price";
    return std::string(w.bidNet < 0 && w.askNet > 0 ? "offers stacked and bids were pulled" : w.bidNet < 0 ? "bids were pulled" : "offers stacked more than bids") + " - the book dropped price";
}
// one sentence: which part led (the bigger of the market and the book part), and whether the other part fought it - only when it was at
// least half as big does it count (absorption: the hits went one way, the book took them and price went the other)
inline std::string howText(const Why& w, long long moveTicks = 0) {
    if (!w.ok) return std::string();
    const long long net = w.net();
    if (net == 0) return "even - neither side pushed";
    const bool up = net > 0;
    const long long dm = w.mBuy - w.mSell, dl = w.lUp - w.lDn, A = dm < 0 ? -dm : dm, K = dl < 0 ? -dl : dl;
    const bool mk = up ? dm > 0 : dm < 0, bk = up ? dl > 0 : dl < 0;
    std::string t;
    if (mk && bk) t = A >= K ? (up ? "buyers lifted the offers, the book followed" : "sellers hit the bids, the book followed")
                             : bookPhrase(w, up) + (A > 0 ? (up ? ", buyers helped" : ", sellers helped") : "");
    // (review) the side of the book named from its own numbers: stacking against them = the other side ADDED; else it was their side pulling
    else if (mk) t = 2 * K >= A ? (up ? (w.askNet > 0 ? "buyers lifted through offers stacking against them" : "buyers lifted the offers while bids pulled under them")
                                      : (w.bidNet > 0 ? "sellers hit through bids stacking under them" : "sellers hit the bids while offers pulled above them"))
                                : (up ? "buyers lifted the offers" : "sellers hit the bids");
    // absorption only when the absorbing side really ADDED (bids up / offers down); a book that moved because the other side pulled is not absorption
    else if (bk) t = 2 * A >= K ? (up ? (w.bidNet > 0 ? "sellers hit, but bids absorbed them and the book moved up - absorption" : "sellers hit, but offers pulled above and the book moved up")
                                      : (w.askNet > 0 ? "buyers hit, but offers absorbed them and the book moved down - absorption" : "buyers hit, but bids pulled below and the book moved down"))
                                : bookPhrase(w, up);
    if ((moveTicks > 0 && !up) || (moveTicks < 0 && up)) t += " (the candle closed the other way)";
    return t;
}
// a value as its ratio (the raw lots while it has none yet - the first WHY_MIN candles of a part)
inline std::string asRatio(long long v, double r, bool sign = true) { return r >= 0 ? fmtRatio(r) : (sign && v > 0 ? "+" : "") + commas(v < 0 ? -v : v); }
inline std::string sideWord(long long v, double r, const char* plus, const char* minus) { if (v == 0) return "even"; return std::string(v > 0 ? plus : minus) + " " + asRatio(v, r, false); }
inline void srLines(std::vector<Line>& L, const Call* sr, const PaneRead* pr);
inline std::vector<Line> whyRead(const std::string& when, long long moveTicks, const Why& w, const WhyX& X, const PaneRead* pr, const Call* sr) {
    const double ratio = X.net;
    std::vector<Line> L; if (!w.ok) return L;
    const long long net = w.net(); const int ns = net > 0 ? 4 : net < 0 ? 5 : 1;
    { Line a; char b[48]; if (moveTicks > 0) std::snprintf(b, sizeof b, " \xB7 up %lld tick%s \xB7 ", moveTicks, moveTicks == 1 ? "" : "s"); else if (moveTicks < 0) std::snprintf(b, sizeof b, " \xB7 down %lld tick%s \xB7 ", -moveTicks, moveTicks == -1 ? "" : "s"); else std::snprintf(b, sizeof b, " \xB7 flat \xB7 ");
      a.push_back(Piece{ when, 1 }); a.push_back(Piece{ b, 0 });
      if (net == 0) a.push_back(Piece{ "even", 1 });
      else if (ratio >= 0 && std::round(ratio * 10.0) < 5.0) a.push_back(Piece{ "Balanced " + fmtRatio(ratio), 1 });   // (review) on the value shown (0.49 -> "0.5x" is not Balanced)   // a push under half the normal: neither side pushed
      else a.push_back(Piece{ ratio >= 0 ? std::string(magWord(ratio)) + (net > 0 ? " buyers " : " sellers ") + fmtRatio(ratio) : std::string(net > 0 ? "Buyers" : "Sellers"), ns });
      L.push_back(a); }
    { Line a; a.push_back(Piece{ "Why: ", 0 });
      if (w.mBuy > 0) a.push_back(Piece{ "buyers hit " + asRatio(w.mBuy, X.mkt), 4 }); else if (w.mSell > 0) a.push_back(Piece{ "sellers hit " + asRatio(w.mSell, X.mkt), 5 }); else a.push_back(Piece{ "hits even", 3 });
      a.push_back(Piece{ " \xB7 ", 0 });
      if (w.lUp > 0) a.push_back(Piece{ "book up " + asRatio(w.lUp, X.book), 4 }); else if (w.lDn > 0) a.push_back(Piece{ "book down " + asRatio(w.lDn, X.book), 5 }); else a.push_back(Piece{ "book even", 3 });
      L.push_back(a); }
    { Line a; a.push_back(Piece{ "Book: ", 0 });   // (Rassul 10:12 "put net right after Book before bids")
      if (w.lUp > 0) a.push_back(Piece{ "net up " + asRatio(w.lUp, X.book), 4 }); else if (w.lDn > 0) a.push_back(Piece{ "net down " + asRatio(w.lDn, X.book), 5 }); else a.push_back(Piece{ "net even", 3 });
      a.push_back(Piece{ " \xB7 bids ", 0 }); a.push_back(Piece{ sideWord(w.bidNet, X.bid, "stacked", "pulled"), w.bidNet > 0 ? 4 : w.bidNet < 0 ? 5 : 3 });
      a.push_back(Piece{ " \xB7 offers ", 0 }); a.push_back(Piece{ sideWord(w.askNet, X.ask, "stacked", "pulled"), w.askNet > 0 ? 5 : w.askNet < 0 ? 4 : 3 });
      L.push_back(a); }
    { const std::string h = howText(w, moveTicks); if (!h.empty()) { Line a; a.push_back(Piece{ "How: ", 0 }); a.push_back(Piece{ h, 1 }); L.push_back(a); } }
    srLines(L, sr, pr);
    return L;
}
// (review) the stop run's line and its pace under it - also for a candle with no order record (its read still names the stop run)
inline void srLines(std::vector<Line>& L, const Call* sr, const PaneRead* pr) {
    if (sr) { Line a; int n = 0; const std::string lv = boardName(sr->lvl, n);
      a.push_back(Piece{ std::string(sr->tb == 0 ? "SRc" : "SR") + (sr->side > 0 ? " \xB7 buy stops over " : " \xB7 sell stops under ") + (lv.empty() ? std::string("the extreme") : lv), 2 });
      a.push_back(Piece{ " \xB7 " + kindsText(*sr), 1 });
      a.push_back(Piece{ " \xB7 stops " + std::string(magWord(sr->nstR)) + " " + fmtRatio(sr->nstR), 0 });
      if (sr->bv >= 0) a.push_back(Piece{ " \xB7 BV " + (sr->bv >= 99 ? std::string("99+") : std::to_string(sr->bv)), 0 });   // (1.7.0) the rule it passed
      L.push_back(a);
      // (Rassul 10:10 "since pace is for stop runs put it below src") the four data points: on a stop run only, under its line
      if (pr) { Line c; c.push_back(Piece{ "Pace: ", 0 });
        for (int q = 0; q < NPANE; ++q) { if (q) c.push_back(Piece{ " \xB7 ", 0 }); c.push_back(Piece{ std::string(PANE_NAME[q]) + " " + paneRatio(pr[q]), pr[q].on ? 1 : 3 }); }
        L.push_back(c); } }
}
} // namespace sspk
#endif
