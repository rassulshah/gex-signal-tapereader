// LiqProfileLogic.h 1.0.0 (2026-12-09 18:40 CT) -- lsLiqProfile, the Rly LIQUIDITY PROFILE. Everything except the SDK calls.
// Rassul 2026-12-09: "create a mockup of a liquidity profile that profiles the Rly, the idea is to use it to confirm if liquidity is still
// there. meaning block profile shows where the volume was and the liquidity will show if the buyers are still there and will have a Lpoc";
// "use the biggest bid" (big resting orders, not all liquidity); "i want a similr look to the block profile in terms of a ratio"; "now the
// other rules like 38% retracement"; "remove the liquidity above 38% retracement"; "move the proviel unter the rly high"; "remove the
// liquidity less than 1.5"; "draw a slight gray line from the rly(cob) to its origin" ... "directly under the rly high pivot"; "the purple can
// be transparent"; "connect it to the line"; "get rid of the lpoc line"; 18:40 "build"; 19:04 "double thcek ... independent review .. then
// build". Mockup: liq-markets.html v10 (18 examples). Independent review 19:10 CT: 14 findings, all fixed before the first install (below).
//
// WHAT it shows, for every Block Profile drawing on the chart (lsBlockProfile's file lsFlexLevels\BlockProfile\<MKT>-<spb>.txt, point 1 =
// the origin, point 2 = the Rly high / Cob low):
//   - the SAME 12 boxes as the Block Profile (point 1 -> point 2), only those from the origin up to the box holding the 38.2% retracement
//     (boxes 0..7);
//   - per box: the BIG RESTING orders on the defending side (a Rly = bids, a Cob down = offers) during the pullback, from the later of the two
//     points' candle ENDs to now (frozen once a later candle trades through the origin): lots x seconds of every big order, counted from the
//     moment it had rested >= 30 s at its price (a fill or a size change never restarts that clock - review #1: the bid being hit is the one
//     that defends), divided by the zone's average box = the RATIO (2.7x);
//   - only boxes at >= 1.5x are drawn (faded violet, behind the candles, hanging right off a grey line under point 2's candle);
//   - LPoc = the first box at >= 1.5x counting from the origin: a gold outline (no line).
// BIG = one order of >= BIG_LOTS lots (per market, from the MBO size percentiles of 2026-12-07: ES 25, NQ 5, CL 10, GC 10, HG 5, 6E 20,
// NG 10), overridable by the nightly in lsFlexLevels\LRA-LiqProfile-<MKT>.csv. Only an ORDER-BY-ORDER feed can tell one 25-lot order from
// 25 one-lots, time each order and see it filled or pulled - so the data exists only from the moment the indicator is on a chart; every big
// order is recorded to lsFlexLevels\LiqProfile\<root>-<contract>-<spb>-<yyyymmdd>.csv so a restart keeps it (open orders included, review #2).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <vector>

namespace lqp {

static const char* const VERSION = "1.19.0";   // 1.19.0: host only (LiquidityColumn 1.22.0). 1.18.0 (Rassul 2026-12-29 13:12-13:16 CT "review why there were waves that had a vpoc but no lpoc and also see how to analyze lpoc better", "you can also check if the lpoc is growing or lessenting"; the LPoc study of that day):
//   1) THE LADDER CHECK (ladderCheck): IRT's order feed loses events when the market is fast (Nasdaq Dec 24: 4 of 10 orders were taken as resting long after they had been cancelled or moved, 42% of the big orders shown near price were
//   really there). Every 15 s near price, once a minute everywhere, the lots counted at a price are held against the ladder: under 0.8x in two looks in a row = the orders that cannot be there end (first the ones bigger than all the ladder
//   shows there, then the oldest), at the time of the first of the two looks. Record "L|t|side|price|lots|since": not a cancel, not a fill. Never on a ladder that is old, short, frozen, off the market or without the newest orders.
//   2) A WALKING ORDER - re-priced 3 times or more in the last 30 minutes (gold Dec 29: one 11-lot offer, 158 prices in 4 hours) - counts for no LPoc / T1 / T2; it stays in the boxes and every total. Record "W|since|side|price|until"
// was static const char* const VERSION = "1.17.0";   // 1.17.0 (Rassul 2026-12-27 19:28 CT "sharpen and calibrate"): Tracker::lpMin, the fewest lots an LPoc needs
// was static const char* const VERSION = "1.16.0";   // 1.16.0 (Rassul 2026-12-27 18:01-18:05 CT "a lot of these charts will show the poc on the 3m but not the lpoc", "yes read it") THE OPENING BOOK: IRT names an order only when it is placed,
//   changed or cancelled, so what rested before IRT opened was never seen. lsIRTReader 0.9.0 hands over the first whole ladder (the lots at every price): 1) an order saved at the unload and not heard of yet is CONFIRMED when the ladder still
//   holds its lots there (gone when it does not), 2) what is left at a price - at least a big order and bookRule's x times the side's typical price (per market) - is kept as one STACK resting there. Cancels / fills / moves of orders never seen by name take their
//   lots off it; it ends under 3/4 of its rule, or traded through
// was static const char* const VERSION = "1.15.0";   // 1.15.0 (Rassul 2026-12-17 05:41-06:04 CT, Price Wave 2.3.0's Tor "a low is allowed but not a close"): the pullback window and the targets end at a CLOSE past the origin (windowEnd, buildTargets; was: a candle trading through it)
// was static const char* const VERSION = "1.14.0";   // 1.14.0 (2026-12-17 05:16 CT): no logic change here - the column's LRA_LQB_ post adds the level rows' ratio / pulled / filled (host + LevelLiqLogic.h 1.3.0)
// was static const char* const VERSION = "1.13.0";   // 1.13.0 (2026-12-16 21:47 CT): no logic change here - the 3-minute column posts its resting big orders per box (LRA_LQB_, host)
// was static const char* const VERSION = "1.12.0";   // 1.12.0 (2026-12-16 20:15 CT): no logic change here - the 3-minute column follows BO / BD waves too (LRA_PBX_) and drops its regular / 3-hour rows (host)
// was static const char* const VERSION = "1.11.1";   // 1.11.1 (2026-12-15 14:21 CT): no logic change here - the host colours the regular rows by side
// was static const char* const VERSION = "1.11.0";   // 1.11.0 (2026-12-15 08:59 CT): no logic change here - the column's regular / 3-hour layers (LiqColumnNodes.h 1.3.0, LiqProfile.cpp); kept equal to LQP_VERSION
// was static const char* const VERSION = "1.10.0";   // 1.10.0 (Rassul 2026-12-15 06:06 CT "build , but first show mockup", 07:10 "Full build"): the 3-hour history - clipSeg / HTF_BOX_S (a 3-hour+ chart also reads the nightly's full order data and the 3-minute recording for the minutes its own files miss; a box counts an order after 5 min)
// was VERSION = "1.9.1";   // 1.9.1 (Rassul 2026-12-13 21:12 CT "explain the nodes": ES "P 3.2x" lettered by price crossing the box at 8:21 PM,
//   26 minutes before the 20-lot offer that made the box existed): a box's test counts only from when the box first held enough to be shown
//   (Profile::first / Targets::first = when its count first reached min(its peak, 1.5x the divisor); the host judges from max(window start, first)).
//   21:20 HG / NQ / EU "N gone 8:59 PM" after his restart: an order taken back after a restart (or a dark feed) that ends before resting again,
//   or is never heard of again, is marked (Gone: "G|t|side|price|lots|0" recorded for heard-of ends; unseen ones rebuilt at each load from the
//   O lines) so the row says when / how it really left or "unseen since <its last known time>". PULL_CAP 20000 -> 100000 (review).
// was static const char* const VERSION = "1.9.0";   // 1.9.0 (Rassul 2026-12-13 19:22 CT "no pullback liquidity is being identified", 19:36 "wasn't it 30 seconds ?", 19:39 "go",
//   19:42 "how can this be 3.4 x", 19:45 "shouldn't it just be lots , why do you multiply it by seconds ?" -> his pick "Peak lots"):
//   - a box's size = its PEAK LOTS: the most lots of big orders resting in it at one time, an order counting once it rested MIN_BOX_S (30 s) at its
//     price - no longer lots x seconds and no 2-minute minimum (ES Dec 13 7:17 PM: bids of 15 lots x 107 s and 20 lots x 82 s showed nothing);
//     pullback boxes, target boxes, each box's busiest price (the LPoc) and the TgPoc's price; a box needs one big order (boxMinOver)
//   - the ratio = the box / the BIGGER of the zone's average box and the NORMAL box of that market and session (Tracker::normPb / normTg, the
//     nightly's NORM_PB* / NORM_TG* in LRA-LiqColumn-<MKT>.csv; 0 = none yet: the zone average alone, as before) - NQ Dec 13: one 3-lot bid
//     read "3.4x" of a near-empty overnight zone
//   - the nightly may set the rest per market and session: MIN_BOX_S / MIN_BOX_S_ASIA / MIN_BOX_S_LON in LRA-LiqColumn-<MKT>.csv (lra.liqcol_score,
//     5..600 s, never under MIN_REST_S; the column host sets Tracker::boxS*)
//   - THE BIGGEST BOX IS ALWAYS SHOWN (19:42-19:45 "ok" on "boxes under 1.5x stay hidden, unless they're the biggest in the zone"): Profile::big /
//     Targets::big = the box with the most peak lots (one big order at least; a tie = nearer the origin / the extreme), drawn and latched even
//     under 1.5x, with its own ratio
// was static const char* const VERSION = "1.8.0";   // 1.8.0 (Rassul 2026-12-12 17:48 CT "like the Tlpoc, i want to identify target poc too", 17:58 "TgPoc", 18:13 "it looks correct", 18:14 "yes"): tgPocAt - the TgPoc (target POC) of the target boxes, see tgPocAt
// was static const char* const VERSION = "1.7.0";   // 1.7.0 (2026-12-11 21:32 CT Rassul "Letters on target and level nodes"): LatchIn::keepTgtBreaks - lsLiquidityColumn keeps a target the run went through (B / P / ?) as its trace; lsLiqProfile unchanged
// was static const char* const VERSION = "1.6.1";   // 1.6.1 (2026-12-11 20:41 CT): no logic change - the engine also builds lsLiquidityColumn (LiqProfile.cpp LQP_COLUMN)
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (Rassul 2026-12-11 19:08 CT "go" on the Liquidity Profile column, lsLiquidityColumn): build() also keeps each zone box's busiest single price at / below the 50% retracement (bestPx / bestLs) for the column's LPoc (the volume-P rules); nothing else changes
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (Rassul 2026-12-11 09:11-09:12 CT "the only thing that should have changed is the overnight values for the boxes", "because of the session differences", "fix !"): THE BIG-ORDER SIZE BY SESSION - BIG_LOTS stays the day-session size; the params file may add BIG_LOTS_ASIA (17:00-02:00 CT) and BIG_LOTS_LON (02:00 to the market's day open); each order event is judged with the size of its own session (Tracker::bigAt); the box minimum uses the smallest of the sizes
// was VERSION = "1.4.0";   // 1.4.0 (2026-12-10 independent review, Rassul 10:56 "check the indicators to ensure there are no bugs like these ... i need to know when liquidity was taken, when stops were taken"): traded-through only past the order's own baseline (no fake fills from the candle's earlier range), never while the drain is capped, stamped inside its candle; reloaded orders unconfirmed until heard of (never counted filled, dropped after 10 min); an order that was big is followed to its end (all its fills / pulls); no 8-hour drop of quiet orders; a re-sent NEW keeps its rest clock; pullback / target boxes need real size (1 big order x 2 min) to get a ratio
// was static const char* const VERSION = "1.3.5";   // 1.3.5 (10:54 Rassul "why does it say pulled .. didn't it break ? didnt they take the liquidity"): a big order price traded through with no FILL / DEL heard counts as FILLED there (it cannot have rested through the trade); the host's held -> broken re-check counts the lots taken during the break
// was static const char* const VERSION = "1.3.4";   // 1.3.4: the host draws the boxes see-through
// was static const char* const VERSION = "1.3.3";   // 1.3.3: a fill on the line between two boxes counts once (half-open boxes, as boxOf)
// was static const char* const VERSION = "1.3.2";   // 1.3.2: host latch fixes (re-check review)
// was static const char* const VERSION = "1.3.1";   // 1.3.1: trace label "A 2.6x 410 F"
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (2026-12-10 09:2x Rassul "when price goes throught liquidity it just disappears , there should be some trace ... use a letter", "keep it faded , transparent", "not take up space to the right ... going left", "mention how many contracts"): judge() - the trace letter A / H / B / P and the lots filled at the touch
// was static const char* const VERSION = "1.2.3";   // 1.2.3: one key level per target box (bestKey)
// was static const char* const VERSION = "1.2.2";   // 1.2.2: the host shares the current wave (LRA_PFP_)
// was static const char* const VERSION = "1.2.1";   // 1.2.1 (2026-12-10 Rassul "there is no pullback , target or levels liquidity .. fix it"): the host also profiles Price Wave's latest Rly / Cob
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (2026-12-10): the Tracker also keeps the recent PULLS of big orders (memory only) for the level strip (LevelLiqLogic.h)
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-09 22:31-22:37 CT, Rassul "draw the purple boxes above the rly or cob for targetting upto 1.68 extention", "not dashes and extra lines", "keep the extention amount and any key level sweep in the purple node", "build"): TARGET boxes beyond point 2 - the big resting orders on the TARGET side (offers above a Rly high, bids below a Cob low) out to the 1.68 extension, ratio vs the average target box, 1.5x+ shown, the biggest outlined gold, inside: the box's extension (1.21) and any key level in it
// was static const char* const VERSION = "1.0.0";
enum Act { NEW = 0, MOD = 1, DEL = 2, FILL = 3 };
static const int BOXES = 12;
static const int ZONE_TOP = 7;              // the box holding the 38.2% retracement: floor(0.618 x 12)
static const double SHOW_X = 1.5;           // boxes drawn at >= 1.5x the zone's average box; the LPoc = the first from the origin
static const long long MIN_REST_S = 30;     // a big order counts once it rested this long at its price
static const long long MAX_AGE_S = 8 * 3600;   // (review #3) an order not heard of for 8 h is dropped (a missed DEL) - (1.4.0) only an unconfirmed reloaded one now (UNCONF_S)
static const long long JUDGE_GRACE_S = 10;    // (1.4.0, review H3) fills stamped up to 10 s after the deciding candle's close belong to it (a traded-through order seen on the next drain)
static const long long READ_GRACE_S = 5;      // (1.4.0, review H3) a letter is decided only once the feed has been read 5 s past the deciding candle with no backlog
static const long long MIN_BOX_S = 30;        // (1.9.0) an order counts in a box (its peak lots) once it rested this long at its price; the nightly may set it per session (1.4.0-1.8.0: MIN_BOX_S = 120 = a box needed 1 big order x 2 min of lots x seconds)
static const long long THRU_GRACE_S = 5;    // (1.4.0) the bars (trades feed) can lead the order feed: a traded-through order waits 5 s for its own FILL / DEL
static const long long PULL_PRE_S = 120;     // (1.4.0) pulls count from 2 min before the touch candle (pulled as price came)
static const long long ENDED_S = 120;         // (1.4.0 review M1) a traded-through order's own late events counted for 2 min
static const size_t ENDED_CAP = 4096;
static const long long GAP_S = 180;          // (1.4.0) no order event for 3 min on the exchange clock = the feed was dark
static const long long UNCONF_S = 600;        // (1.4.0) an order reloaded after a restart and not heard of in 10 min is dropped (cancelled while IRT was closed)
static const size_t LIVE_CAP = 20000;       // big orders tracked at once (the oldest evicted past it - review #10)
static const size_t SEG_CAP = 200000;       // closed big-order pieces kept (about a week of big orders)
static const size_t PULL_CAP = 100000;     // (1.9.1 review: was 20000 - a 2-day load could evict the pull a row's "30 pulled" text needs)
// (1.2.0) recent pulls kept (the level strip looks back 10 min)
static const size_t GONE_CAP = 20000;      // (1.9.1) reloaded orders' ends kept
static const long long REOPEN_S = 1800;     // (review #2) open orders saved at an unload are taken back only if saved <= 30 min ago

inline long long bigLotsFor(const std::string& mkt) {
    if (mkt == "ES") return 25;
    if (mkt == "NQ") return 5;
    if (mkt == "CL") return 10;
    if (mkt == "GC") return 10;
    if (mkt == "HG") return 5;
    if (mkt == "EU") return 20;
    if (mkt == "NG") return 10;
    return 10;
}

struct Ev { int action = -1; int side = -1; double px = 0; long long size = 0; long long id = 0; long long t = 0; double from = 0; };   // (1.16.0) from = a moved order's old price (0 = not given)
struct BookLv { int side = -1; double px = 0; long long lots = 0; };   // (1.16.0) one price of the opening ladder
// (1.16.0) a price of the ladder counts as a stack at x times the side's typical (middle) price and `bigs` big orders. Per market, from the exchange's own orders
// (7 sessions Dec 15-24 at 7 times a day, 252-294 zones of 25 ticks a market): the share of stacks that sit exactly on the zone's true LPoc - ES 3.0x 92%, euro 3.0x
// 96%, crude 4.5x 88%, copper 4.0x 92%, gold 8.0x 91%, Nasdaq 10x 83% (few); at one rule for all (4.0x) gold was right 49% and Nasdaq 46% of the time
struct BookRule { double x = 5.0, bigs = 1.0; };
inline BookRule bookRule(const std::string& m) {
    BookRule r; if (m == "ES" || m == "EU") r.x = 3.0; else if (m == "CL") r.x = 4.5; else if (m == "HG") r.x = 4.0; else if (m == "GC") { r.x = 8.0; r.bigs = 1.5; } else if (m == "NQ") { r.x = 10.0; r.bigs = 1.5; }
    return r; }
static const double BOOK_KEEP = 0.75;   // it ends when it is under this share of its rule
//   // side 1 bid, 0 offer; t local sec
// a piece of a big order's life at ONE price and ONE size: t0..t1, the order resting at that price since `since` (counts from since + 30 s)
struct Seg { long long t0 = 0, t1 = 0, since = 0; int side = 0; double px = 0; long long size = 0; long long walk = 0; bool stack = false; };   // stack = the lots of a price from the opening book, not one order (in memory only; LiqColumnNodes 1.12.0)   // (1.18.0) walk = until when it counts as a walking order (0 = it is none)
static const long long WALK_S = 1800; static const int WALK_N = 3;   // (1.18.0) re-priced this often in so many seconds = it walks along with price
// (1.18.0) the ladder check's numbers
static const long long LAD_NEAR_S = 15, LAD_ALL_S = 60, LAD_OLD_S = 10; static const double LAD_NEED = 0.8, LAD_NEAR = 0.0025; static const size_t LAD_KEEP = 4096;
#ifndef LQP_LAD_MIN
#define LQP_LAD_MIN 150   // prices a side a ladder needs (IRT gives 192; NQ 2026-10-11 5:05 PM: 79 / 90 = still being built up); the tests build with 20
#endif
static const size_t LAD_MIN = LQP_LAD_MIN;
struct LadStat {   // what it did (the status line)
    long long looks = 0, refused = 0, ended = 0, lots = 0, wrong = 0, back = 0, stacksCut = 0, lastT = 0; size_t prices = 0; int seen = 0, there = 0; long long sumSeen = 0, sumThere = 0; bool off = false; std::string why; };
struct Fill { long long t = 0; int side = 0; double px = 0; long long lots = 0; double to = NAN; };
// (1.10.0, Rassul 2026-12-15 06:06-07:10 CT "build" the Liquidity Profile for the 3-hour chart; mockup htf-liquidity-mockup.html) THE 3-HOUR
// HISTORY: a 3-hour wave spans days, and IRT records the order feed only while a chart is open. On a 3-hour+ chart the engine also reads, for the
// minutes its own day files do not cover (their H lines), the nightly's full order data (lsFlexLevels\LiqProfile\<root>-<contract>-mbo-<yyyymmdd>.csv,
// lra.liq_history) and then the 3-minute chart's recording (<root>-<contract>-180-<yyyymmdd>.csv), each piece cut to the minutes still missing.
// An order counts in a 3-hour box once it rested HTF_BOX_S at its price (the mockup's "peak lots, 5 min rest").
static const int HTF_SPB = 10800;
static const long long HTF_BOX_S = 300;
static const int HTF_DAYS = 7;
inline long long minuteOf(long long t) { return t >= 0 ? t / 60 : -((-t + 59) / 60); }
// a piece cut to the minutes NOT in `cov` (each run of uncovered minutes = one piece, `since` kept); cov empty = the piece whole
inline void clipSeg(const Seg& s, const std::set<long long>& cov, std::vector<Seg>& out) {
    if (s.t1 <= s.t0) return;
    if (cov.empty()) { out.push_back(s); return; }
    long long a = s.t0;
    while (a < s.t1) {
        long long m = minuteOf(a);
        if (cov.count(m)) { a = (m + 1) * 60; continue; }   // a covered minute: its own file has it
        long long b = s.t1;
        while ((m + 1) * 60 < s.t1) { if (cov.count(m + 1)) { b = (m + 1) * 60; break; } ++m; }
        Seg x = s; x.t0 = a; x.t1 = b; if (x.t1 > x.t0) out.push_back(x);
        a = b;
    }
}
// (1.9.1, Rassul 2026-12-13 21:12-21:20 "explain the nodes", HG / NQ / EU "N gone 8:59 PM" after his IRT restart): an order taken back after a
// restart (or a dark feed) makes no piece until it rests again, so how and when it really left was lost - the row read the unload time. A
// Gone marks it: t = when it ended (its FILL / DEL / move, or the candle that traded through it); unseen = never heard of again (t = the last
// time it was known to be there). Recorded ("G|t|side|price|lots|0") for heard-of ends only; unseen ones are rebuilt at each load.
struct Gone { long long t = 0; int side = 0; double px = 0; long long size = 0; bool unseen = false; };   // (1.4.0) pulls: `to` = the price it moved to (NAN = cancelled / cut)
struct Open { int side = 0; double px = 0; long long size = 0; long long since = 0, t0 = 0;   // since = at this price; t0 = this size
              bool conf = true; long long rT = 0;                          // (1.4.0) conf = heard of since a reload (rT = reloaded at)
              long long seenT = 0;                                         // (1.9.1) reloaded / feed dark: the last time it was known to be there
              bool remnant = false;                                          // (1.4.0) it WAS big and is now under big: followed for its fills / pulls only
              long long bT = 0; double bLo = 0, bHi = 0;                   // (1.4.0) the traded-through baseline: the candle (end) and its range when first checked
              bool stack = false; long long cut = 0, cutF = 0, cutQ = 0;               // (1.16.0) the lots of a price from the opening book, not one order; cut / cutF / cutQ = the lots gone / filled / followed by name from now on, since its last piece
              long long thruT = 0;                                         // (1.4.0) first seen traded through (ended THRU_GRACE_S later if no FILL / DEL came)
              long long mv[WALK_N] = { 0, 0, 0 }; long long walkRec = 0;   // (1.18.0) its last three re-prices (the newest last); walkRec = the `since` its W line was written for
              void moved(long long t) { for (int i = 1; i < WALK_N; ++i) mv[i - 1] = mv[i]; mv[WALK_N - 1] = t; }
              long long walk() const { return mv[0] > 0 && mv[WALK_N - 1] - mv[0] < WALK_S ? mv[0] + WALK_S : 0; } };   // until when it counts as walking

// ---- the big-order tracker ------------------------------------------------------------------------------------------------------------
// Only orders of >= big lots are kept. A NEW / MOD to >= big opens one; a size change or a FILL closes the current PIECE (the lots x time
// at the old size) and goes on with the new size, keeping `since` (the time at this price); a new price restarts `since`; a DEL, or a size
// under big, ends it. Pieces that cannot count (the order never reached MIN_REST_S at that price) are not kept. Records for the day file are
// queued in `out`.
// (1.5.0) the day session's open (CT minutes) - London runs 02:00 to it, Asia 17:00-02:00 (as session_liq / profiles_calib RTH)
inline int rthOpenMin(const std::string& m) {
    if (m == "ES" || m == "NQ") return 510;
    if (m == "CL" || m == "NG") return 480;
    if (m == "HG") return 430;   // (2026-12-27, Rassul 16:39 CT "its 7:10 to 12:00 pm") copper: was 7:20
    if (m == "GC") return 440;
    if (m == "EU") return 420;
    return 510;
}
class Tracker {
public:
    long long big = 10, minRest = MIN_REST_S;
    bool restAllBox = false;   // (1.10.0 review) the 3-hour chart: an order counts as resting (rows' "resting now") only after the box rest (restFor), as in its boxes
    long long bigDay = 0, bigAsia = 0, bigLon = 0; int openMin = 510;   // (1.5.0) session sizes; 0 = not set (then `big` alone, as before)
    bool bySession() const { return bigDay > 0 && (bigAsia > 0 || bigLon > 0); }
    long long bigAt(long long t) const {   // the size for an event at local time t (CT clock as epoch seconds)
        if (!bySession()) return big;
        const long long mn = (((t % 86400) + 86400) % 86400) / 60;
        if (mn >= 17 * 60 || mn < 2 * 60) return bigAsia > 0 ? bigAsia : bigDay;
        if (mn < openMin) return bigLon > 0 ? bigLon : bigDay;
        return bigDay;
    }
    long long bigMin() const {   // the smallest size in force
        if (!bySession()) return big;
        long long m = bigDay; if (bigAsia > 0) m = std::min(m, bigAsia); if (bigLon > 0) m = std::min(m, bigLon); return m;
    }
    long long lpMin = 0;   // (1.17.0) the fewest lots at one price an LPoc needs (LPOC_MIN of the nightly; 0 = every big order)
    long long boxS = MIN_BOX_S, boxSAsia = 0, boxSLon = 0;   // (1.9.0) the rest an order needs to count in a box, by session; 0 = boxS
    long long boxSAt(long long t) const {   // (review H3) a session without its own key = the default, never the day session's value
        const long long mn = (((t % 86400) + 86400) % 86400) / 60;
        if (mn >= 17 * 60 || mn < 2 * 60) return boxSAsia > 0 ? boxSAsia : MIN_BOX_S;
        if (mn < openMin) return boxSLon > 0 ? boxSLon : MIN_BOX_S;
        return boxS > 0 ? boxS : MIN_BOX_S;
    }
    long long restFor(long long since) const { const long long b = boxSAt(since); return b > minRest ? b : minRest; }   // (1.9.0) an order counts in a box once it rested this long at its price
    // (1.9.0) the peak lots a box needs for a ratio over the window a..b: one big order (the smallest big size of the sessions it spans)
    double boxMinOver(long long a, long long b) const { return (double)bigMinOver(a, b); }
    // (1.9.0) the NORMAL box (peak lots) of the market and session, the nightly's (NORM_PB* / NORM_TG*); 0 = none
    double normPb = 0, normPbAsia = 0, normPbLon = 0, normTg = 0, normTgAsia = 0, normTgLon = 0;
    double normAt(long long t, bool target) const {   // (review H3) a session without its own normal = none (the zone average), never the day session's
        const long long mn = (((t % 86400) + 86400) % 86400) / 60;
        const double d = target ? normTg : normPb, a = target ? normTgAsia : normPbAsia, l = target ? normTgLon : normPbLon;
        if (mn >= 17 * 60 || mn < 2 * 60) return a > 0 ? a : 0;
        if (mn < openMin) return l > 0 ? l : 0;
        return d > 0 ? d : 0;
    }
    long long bigMinOver(long long a, long long b) const {   // (review) the box minimum for a window a..b: the smallest size of the sessions it spans
        if (!bySession() || b <= a) return bySession() ? bigAt(a) : big;
        if (b - a >= 6 * 3600) return bigMin();
        long long m = std::min(bigAt(a), bigAt(b)); for (long long t = a + 1800; t < b; t += 1800) m = std::min(m, bigAt(t)); return m;
    }
    std::unordered_map<long long, Open> live;
    std::vector<Gone> gones;   // (1.9.1) how / when each reloaded order ended (GONE_CAP, oldest quarter dropped)
    std::vector<Seg> segs; std::vector<Fill> fills, pulls; std::vector<std::string> out;   // (1.2.0) pulls = big orders cancelled / moved away / cut under big (lots, at the old price; memory only, not in the day file)
    long long events = 0, bad = 0, opened = 0, dropShort = 0, evicted = 0, stale = 0, through = 0, throughLots = 0, unconfThrough = 0, suspends = 0;
    bool sorted = true;
    void onEvent(const Ev& e) {
        ++events;
        if (e.action < NEW || e.action > FILL || e.size < 0 || e.size > 10000000 || !std::isfinite(e.px) || e.t <= 0) { ++bad; return; }
        if (bySession()) {   // (1.5.0) this event's session size; (review) at a session change to a BIGGER size, orders under it stop counting now
            const long long nb = bigAt(e.t);
            if (nb > big) for (auto& kv : live) { Open& o = kv.second; if (!o.remnant && o.size < nb) { piece(o, e.t); o.remnant = true; } }
            big = nb; }
        auto it = live.find(e.id);
        if (it == live.end() && !ladEnded.empty() && ladHeard(e)) return;   // (1.18.0) an order the ladder check ended speaks after all
        if (it == live.end() && !ended.empty()) { auto en = ended.find(e.id); if (en != ended.end() && onEnded(e, en)) return; }   // (1.4.0 review M1) a late FILL / DEL / MOD
        if (it == live.end() && !stackAt.empty() && !stackLate(e) && e.action != NEW) stackEvent(e);   // (1.16.0) an order never seen by name: its lots leave the opening book's stack
        if (it != live.end() && !it->second.conf) { it->second.conf = true; it->second.t0 = std::max(it->second.t0, e.t); if (!stackAt.empty()) stackTake(it->second.side, it->second.px, it->second.size, e.t, 0); it = live.find(e.id); }   // (1.4.0) a reloaded order heard of again
        switch (e.action) {
        case NEW:
            if (it != live.end()) {   // (1.4.0) a re-sent NEW of the same order at the same price keeps its rest clock
                Open& o = it->second;
                if (o.side == e.side && o.px == e.px && e.size >= big) { if (!o.remnant) piece(o, e.t); o.size = e.size; o.t0 = std::max(o.t0, e.t); o.remnant = false; break; }   // (1.9.0 review M8) an old stamp never re-opens time already in a piece
                endMark(o, e.t, !o.remnant && pieceR(o, e.t));
                live.erase(it); }
            if (e.size >= big && (e.side == 0 || e.side == 1)) start(e.id, e.side, e.px, e.size, e.t, e.t);
            break;
        case MOD:
            if (it != live.end()) {
                Open& o = it->second; if (e.px == o.px && e.size == o.size) break;
                const bool made = !o.remnant && pieceR(o, e.t);
                if (e.px != o.px || e.size < big) { endMark(o, e.t, made); o.rT = 0; }   // (1.9.1) it left this price / stopped counting
                if (e.px != o.px) {   // a new price: the old price's lots are pulled from there (a re-price inside its own box is not a pull - 1.2.0 review)
                    if (!o.remnant && e.t - o.since >= minRest && (!(pullBox > 0) || std::floor(e.px / pullBox + 1e-9) != std::floor(o.px / pullBox + 1e-9))) addPull(e.t, o.side, o.px, o.size, e.px);   // (1.4.0 review H1) only an order that rested there
                    o.since = e.t; o.thruT = 0; o.bT = 0; o.moved(e.t); }
                else if (e.size < o.size && !o.remnant && e.t - o.since >= minRest) addPull(e.t, o.side, o.px, o.size - e.size);   // (1.4.0) cut at the same price: the lots taken off
                if (e.size < big) {   // (1.4.0) under big: followed (not counted as resting) until it ends
                    if (e.px != o.px || e.size == 0) { live.erase(it); break; }
                    o.size = e.size; o.t0 = e.t; o.remnant = true; break; }
                o.px = e.px; o.size = e.size; o.t0 = e.t; o.remnant = false;   // same price, new size: the clock keeps running (iceberg / refill)
            } else if (e.size >= big && (e.side == 0 || e.side == 1)) start(e.id, e.side, e.px, e.size, e.t, e.t);
            break;
        case DEL: if (it != live.end()) { if (!it->second.remnant) { endMark(it->second, e.t, pieceR(it->second, e.t)); if (e.t - it->second.since >= minRest) addPull(e.t, it->second.side, it->second.px, it->second.size); } live.erase(it); } break;
        case FILL:
            if (it != live.end()) {
                Open& o = it->second; const long long lots = std::min(o.size, e.size);
                if (lots > 0) { Fill f; f.t = e.t; f.side = o.side; f.px = o.px; f.lots = lots; addFill(f, true); }   // (1.4.0) a followed remainder's fills count too
                const bool made = !o.remnant && pieceR(o, e.t);
                if (o.size - lots <= 0 || o.size - lots < big) { endMark(o, e.t, made); o.rT = 0; }   // (1.9.1) filled out / under big
                if (o.size - lots <= 0) { live.erase(it); break; }
                o.size -= lots; o.t0 = e.t; if (o.size < big) o.remnant = true;   // the rest keeps its rest clock; under big it is followed for its fills
            }
            break;
        }
    }
    // (1.16.0) THE OPENING BOOK (see VERSION): once per feed, the first whole ladder. Returns the stacks started
    long long bookRef = 0, bookT = 0, bookConf = 0, bookGone = 0, bookStacks = 0, stackEnds = 0; size_t bookLevels = 0; double bookTick = 0, bookTyp[2] = { 0, 0 }; long long stackMin[2] = { 0, 0 };
    std::map<std::pair<int, long long>, long long> stackAt;   // (side, price in ticks) -> its id in `live`
    static long long stackId(int side, long long k) { return -(1LL << 40) - (k * 2 + side); }   // outside IRT's 32-bit order ids
    long long openingBook(long long t, const std::vector<BookLv>& L, double tick, const BookRule& rule = BookRule()) {
        if (bookT > 0 || t <= 0 || !(tick > 0) || L.empty()) return 0;
        std::map<std::pair<int, long long>, long long> R; std::vector<long long> z[2]; long long lo[2] = { 0, 0 }, hi[2] = { 0, 0 };
        for (const BookLv& b : L) {
            if ((b.side != 0 && b.side != 1) || !std::isfinite(b.px) || !(b.px > 0) || b.lots <= 0 || b.lots > 10000000) continue;
            const long long k = std::llround(b.px / tick); const int s = b.side;
            if (z[s].empty()) lo[s] = hi[s] = k; else { lo[s] = std::min(lo[s], k); hi[s] = std::max(hi[s], k); }
            z[s].push_back(b.lots); R[std::make_pair(s, k)] += b.lots; }
        if (z[0].size() < 10 || z[1].size() < 10) return 0;   // not a whole ladder yet
        // the ladder must hold the big orders already known by name, else it is not this moment's book: not used, the next one is tried
        {   std::map<std::pair<int, long long>, long long> K; int n = 0, no = 0;
            for (const auto& kv : live) { const Open& o = kv.second; if (o.conf && !o.stack && !o.remnant && o.since >= t - 90) K[std::make_pair(o.side, std::llround(o.px / tick))] += o.size; }   // (1.18.0) only the ones just heard of: an older one may be gone without a word (Nasdaq)
            for (const auto& q : K) { const int s = q.first.first; if ((s != 0 && s != 1) || q.first.second <= lo[s] || q.first.second >= hi[s]) continue; ++n; auto r = R.find(q.first); if (r == R.end() || r->second < q.second) ++no; }
            if (n >= 3 && no * 10 > n * 3) { ++bookRef; return 0; } }
        bookConf = bookGone = bookStacks = stackEnds = bookRef = 0;
        bookT = t; bookTick = tick; bookLevels = z[0].size() + z[1].size(); if (bySession()) big = bigAt(t);
        for (int s = 0; s < 2; ++s) { std::nth_element(z[s].begin(), z[s].begin() + (std::ptrdiff_t)(z[s].size() / 2), z[s].end()); bookTyp[s] = (double)z[s][z[s].size() / 2];
            stackMin[s] = std::max(big, (long long)std::ceil(BOOK_KEEP * std::max(rule.x * bookTyp[s], rule.bigs * (double)big))); }
        std::vector<std::pair<long long, long long> > un;
        for (auto& kv : live) { Open& o = kv.second; if (!o.conf) { un.push_back(std::make_pair(o.size, kv.first)); continue; }
            auto r = R.find(std::make_pair(o.side, std::llround(o.px / tick))); if (r != R.end()) r->second -= o.size; }   // seen by name already: not part of a stack
        std::sort(un.begin(), un.end(), [](const std::pair<long long, long long>& a, const std::pair<long long, long long>& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
        for (const auto& u : un) { auto it = live.find(u.second); if (it == live.end()) continue; Open& o = it->second; const long long k = std::llround(o.px / tick);
            if (k < lo[o.side] || k > hi[o.side]) continue;       // outside the ladder's prices: still unknown, dropped later if never heard of
            auto r = R.find(std::make_pair(o.side, k)); if (r == R.end()) continue;   // (review 8) a price the ladder does not give: unknown
            if (r->second < o.size) { unseenMark(o); live.erase(it); ++bookGone; continue; }
            if ((double)o.size < 3 * bookTyp[o.side] && (double)r->second < (double)o.size + bookTyp[o.side]) continue;   // (review 3) as many lots as others usually have there: not proof
            r->second -= o.size; o.conf = true; o.t0 = std::max(o.t0, t); ++bookConf; }
        for (const auto& r : R) { const int s = r.first.first; if (r.second < big || (double)r.second < rule.x * bookTyp[s] || (double)r.second < rule.bigs * (double)big) continue;
            const long long id = stackId(s, r.first.second); if (live.size() >= LIVE_CAP) break;
            start(id, s, (double)r.first.second * tick, r.second, t, t); live[id].stack = true; stackAt[r.first] = id; ++bookStacks; }
        return bookStacks;
    }
    // a small order placed on / moved to a stack's price AFTER the opening book is not part of it: its cancel or fill takes nothing off the stack
    std::unordered_set<long long> late; static constexpr size_t LATE_CAP = 20000;
    bool stackLate(const Ev& e) {
        const auto at = [&](double px) { return px > 0 && bookTick > 0 && stackAt.count(std::make_pair(e.side, std::llround(px / bookTick))) > 0; };
        const auto l = late.find(e.id); const bool was = l != late.end(), in = (e.action == NEW || (e.action == MOD && e.from > 0 && e.from != e.px)) && at(e.px);
        if (was) { if (e.action == DEL || (e.action == MOD && (e.size >= big || !at(e.px)))) late.erase(l); return true; }
        if (in) { if (e.size < big) { if (late.size() >= LATE_CAP) late.clear(); late.insert(e.id); } return e.action == NEW || !at(e.from); }   // a big one is followed by name (review 6)
        return false; }
    std::unordered_map<long long, long long> filled;   // (review 1) an order never seen by name: its last fill. IRT sends FILL and then DEL with the same lots for an order filled whole
    void stackEvent(const Ev& e) {
        if (e.action == DEL || e.action == MOD) { auto f = filled.find(e.id); if (f != filled.end()) { const bool same = e.action == DEL && f->second == e.size; filled.erase(f); if (same) return; } }
        const bool named = e.action == MOD && !(e.from > 0 && e.from != e.px);   // changed in place: from now on followed by name when it is big
        const double px = e.action != MOD ? e.px : !named ? e.from : e.size >= big ? e.px : 0;
        if (!(px > 0) || !(bookTick > 0) || e.size <= 0) return;
        if (e.action == FILL && stackAt.count(std::make_pair(e.side, std::llround(px / bookTick)))) { if (filled.size() >= LATE_CAP) filled.clear(); filled[e.id] = e.size; }
        stackTake(e.side, px, e.size, e.t, named ? 0 : e.action == FILL ? 2 : 1);
    }
    // `size` lots leave the stack at this price: how 0 = followed by name from now on (neither pulled nor filled), 1 = cancelled / moved, 2 = filled
    void stackTake(int side, double px, long long size, long long t, int how) {
        if (!(bookTick > 0) || size <= 0) return;
        auto a = stackAt.find(std::make_pair(side, std::llround(px / bookTick))); if (a == stackAt.end()) return;
        auto it = live.find(a->second); if (it == live.end()) { stackAt.erase(a); return; }   // traded through meanwhile
        Open& o = it->second; if (!o.conf || o.remnant) return;
        const long long lots = std::min(o.size - o.cut, size); if (lots <= 0) return;
        o.cut += lots; if (how == 2) o.cutF += lots; else if (how == 0) o.cutQ += lots;
        const long long rest = o.size - o.cut; const bool end = rest < stackMin[o.side];
        if (!end && o.cut * 10 < o.size) return;                   // small cancels are booked together, a tenth at a time
        pieceR(o, t);
        if (o.cutF > 0) { Fill f; f.t = t; f.side = o.side; f.px = o.px; f.lots = o.cutF; addFill(f, true); }
        if (o.cut > o.cutF + o.cutQ && t - o.since >= minRest) addPull(t, o.side, o.px, o.cut - o.cutF - o.cutQ);
        if (end) { stackAt.erase(a); live.erase(it); ++stackEnds; return; }
        o.size = rest; o.t0 = t; o.cut = o.cutF = o.cutQ = 0;
    }
    // (1.18.0) THE LADDER CHECK. L = the ladder at local time t (IRT's market depth), `gone` = its prices whose lots are not known (null = the poster does not say: then a price that is
    // missing says nothing), last = the last traded price, close = only the prices within LAD_NEAR of it. Everything read from the feed up to t must be in already. Returns the orders ended, -1 = this ladder was not used (lad.why)
    struct LadLow { long long t = 0, last = 0; int n = 0; }; std::map<std::pair<int, long long>, LadLow> ladLow; LadStat lad; std::map<long long, std::pair<Open, long long> > ladEnded;
    std::set<std::pair<int, long long> > ladSeen; unsigned long long ladHash = 0; long long ladHashEv = 0;
    int ladderCheck(long long t, const std::vector<BookLv>& L, const std::set<std::pair<int, long long> >* gone, double tick, double last, bool close) {
        const auto no = [&](const char* w) { ++lad.refused; lad.why = w; return -1; };
        if (lad.off) return -1;
        if (!(tick > 0) || t <= 0 || !(last > 0) || t <= lad.lastT) return no("no new ladder");
        std::map<std::pair<int, long long>, long long> R; size_t n[2] = { 0, 0 }; long long lo[2] = { 0, 0 }, hi[2] = { 0, 0 }; unsigned long long h = 1469598103934665603ULL;
        for (const BookLv& b : L) { if ((b.side != 0 && b.side != 1) || !std::isfinite(b.px) || !(b.px > 0) || b.lots <= 0) continue; const long long k = std::llround(b.px / tick); const int s = b.side;
            if (!n[s]) lo[s] = hi[s] = k; else { lo[s] = std::min(lo[s], k); hi[s] = std::max(hi[s], k); } ++n[s]; R[std::make_pair(s, k)] += b.lots;
            for (const unsigned long long x : { (unsigned long long)k * 2 + (unsigned long long)s, (unsigned long long)b.lots }) { h ^= x; h *= 1099511628211ULL; } }
        if (n[0] < LAD_MIN || n[1] < LAD_MIN) return no("a short ladder");
        const long long q = std::llround(last / tick), tol = std::max(8LL, (long long)(0.0005 * (double)q));
        if (hi[1] >= lo[0] || q > lo[0] + tol || q < hi[1] - tol) return no("not at the market");
        if (h == ladHash && events - ladHashEv >= 50) return no("it does not move");
        if (h != ladHash) { ladHash = h; ladHashEv = events; }
        if (ladSeen.size() > 20000) ladSeen.clear(); for (const auto& r : R) ladSeen.insert(r.first);
        const auto shown = [&](int s, long long k, bool& known) -> long long { auto r = R.find(std::make_pair(s, k)); known = true; if (r != R.end()) return r->second;
            if (!gone || gone->count(std::make_pair(s, k)) || !ladSeen.count(std::make_pair(s, k))) known = false;
            return 0; };
        const auto inside = [&](int s, long long k) { return s == 0 ? k < hi[0] : k > lo[1]; };   // the ladder's last price may be cut
        // the newest orders must be in it (they were just heard of): else it is not this moment's book
        {   int a = 0, in = 0; for (const auto& kv : live) { const Open& o = kv.second; if (!o.conf || o.stack || o.remnant || o.since > t - 3 || o.since < t - 90) continue; const long long k = std::llround(o.px / tick); if (!inside(o.side, k)) continue;
                bool kn; const long long z = shown(o.side, k, kn); if (!kn) continue; ++a; in += z >= o.size; }
            if (a >= 3 && in * 2 < a) return no("the newest orders are not in it"); }
        struct Sum { long long lots = 0, young = 0; }; std::map<std::pair<int, long long>, Sum> C;
        for (const auto& kv : live) { const Open& o = kv.second; if (!o.conf || o.remnant || o.size <= 0) continue; const long long k = std::llround(o.px / tick); if (!inside(o.side, k)) continue;
            if (close && std::fabs((double)(k - q)) > LAD_NEAR * (double)q) continue;
            Sum& c = C[std::make_pair(o.side, k)]; c.lots += o.size - o.cut; if (o.t0 > t - 2) ++c.young; }
        ++lad.looks; lad.lastT = t; lad.prices = n[0] + n[1]; lad.seen = lad.there = 0; int done = 0; std::set<std::pair<int, long long> > low;
        for (const auto& c : C) { if (c.second.young) { low.insert(c.first); continue; }           // just changed: next time
            bool kn; const long long z = shown(c.first.first, c.first.second, kn); if (!kn) { low.insert(c.first); continue; }
            ++lad.seen; const bool fits = (double)z >= LAD_NEED * (double)c.second.lots; lad.there += fits; if (fits) { ladLow.erase(c.first); continue; }
            LadLow& w = ladLow[c.first]; low.insert(c.first); if (w.n && t - w.last > 5 * LAD_ALL_S) w.n = 0; if (!w.n) { w.t = w.last = t; w.n = 1; continue; }
            if (t - w.last < 10) continue;
            w.last = t; if (++w.n < 2) continue;
            done += ladEnd(c.first.first, (double)c.first.second * tick, c.first.second, tick, z, w.t, t); ladLow.erase(c.first); }
        for (auto it = ladLow.begin(); it != ladLow.end();) { if (!C.count(it->first) && (!close || t - it->second.last > 2 * LAD_ALL_S)) it = ladLow.erase(it); else ++it; }   // nothing counted there any more
        lad.sumSeen += lad.seen; lad.sumThere += lad.there; lad.why = "used"; return done; }
    // the orders that cannot be at this price any more, `z` = the lots the ladder shows there, t0 = the first look that missed them
    int ladEnd(int side, double px, long long k, double tick, long long z, long long t0, long long t) {
        std::vector<std::pair<long long, long long> > V; long long sum = 0;                                   // (since, id)
        for (const auto& kv : live) { const Open& o = kv.second; if (o.side != side || !o.conf || o.remnant || std::llround(o.px / tick) != k) continue; sum += o.size - o.cut; V.push_back(std::make_pair(o.since, kv.first)); }
        std::sort(V.begin(), V.end()); int n = 0;
        for (int pass = 0; pass < 2; ++pass) for (const auto& v : V) {
            if ((double)z >= LAD_NEED * (double)sum) return n;
            auto it = live.find(v.second); if (it == live.end()) continue; Open& o = it->second; const long long lots = o.size - o.cut; if (!o.stack && o.t0 > t0) continue; if (pass == 0 && lots <= z) continue;   // first the ones bigger than all that is there
            if (o.stack) { ++lad.stacksCut; if (lots > z) { sum -= lots; const long long id = it->first; stackTake(side, px, lots - std::max(0LL, z), t0 > o.t0 ? t0 : t, 0); auto i2 = live.find(id); if (i2 != live.end()) sum += i2->second.size - i2->second.cut; else ++n; } continue; }
            const long long te = std::max(t0, o.t0); endMark(o, te, pieceR(o, te)); out.push_back(ladLine(o, te)); sum -= lots; ++n; ++lad.ended; lad.lots += lots;
            if (ladEnded.size() >= LAD_KEEP) { auto old = ladEnded.begin(); for (auto j = ladEnded.begin(); j != ladEnded.end(); ++j) if (j->second.second < old->second.second) old = j; ladEnded.erase(old); }
            ladEnded[it->first] = std::make_pair(o, t); live.erase(it); }
        return n; }
    // an event of an order the check ended: at the same price = it was there after all (counted as wrong; it goes on, its fill / cancel is booked). Moved from elsewhere = the check was right. More than 1 in 10 wrong: the check stops for this run
    bool ladHeard(const Ev& e) {
        auto x = ladEnded.find(e.id); if (x == ladEnded.end()) return false; Open o = x->second.first; const long long te = x->second.second; ladEnded.erase(x);
        if (e.action == NEW || e.t - te > 6 * 3600 || (e.side >= 0 && e.side <= 1 && e.side != o.side)) return false;   // the number used again
        const double from = e.action == MOD && e.from > 0 ? e.from : e.px; ++lad.back; if (from != o.px) return false;
        if (e.action == DEL && e.size > 0 && (double)e.size < LAD_NEED * (double)o.size) { if (e.t - o.since >= minRest) addPull(e.t, o.side, o.px, e.size); return true; }   // far smaller than we took it for: the check was right
        ++lad.wrong; if (lad.wrong >= 10 && lad.wrong * 4 > lad.ended) { lad.off = true; lad.why = "switched off: more than 1 in 4 were wrong"; }
        if (e.action == FILL) { const long long lots = std::min(o.size, e.size); if (lots > 0) { Fill f; f.t = e.t; f.side = o.side; f.px = o.px; f.lots = lots; addFill(f, true); }
            if (o.size - lots >= big && live.size() < LIVE_CAP) { o.size -= lots; o.t0 = e.t; live[e.id] = o; } return true; }
        if (e.action == DEL) { if (e.t - o.since >= minRest) addPull(e.t, o.side, o.px, o.size); return true; }
        if (e.px != o.px) { if (e.t - o.since >= minRest) addPull(e.t, o.side, o.px, o.size, e.px); return false; }   // it moves away now: followed from its new price
        if (e.size >= big && live.size() < LIVE_CAP) { o.size = e.size; o.t0 = e.t; o.thruT = o.bT = 0; live[e.id] = o; } return true; }
    size_t walkers(long long t) const { size_t n = 0; for (const auto& kv : live) if (kv.second.conf && !kv.second.remnant && kv.second.walk() > t) ++n; return n; }
    size_t stacksNow() const { size_t n = 0; for (const auto& a : stackAt) if (live.count(a.second)) ++n; return n; }
    // (review #3) a bid price traded below (an offer above) cannot still be resting: its DEL / FILL was missed - END it there, booking NOTHING.
    // (1.4.0, the Dec 8 exchange replay: booking these as fills (1.3.5) invented 2.4x the real fill lots and turned real P's into B's; IRT
    // delivers 99.5% of the big fills while it is connected, so a missing one is unknown, never "taken".) Only what the candle did after the
    // order was there counts: an order resting since before the candle started is checked against the whole candle; one placed inside it gets a
    // baseline (the candle's range when first seen) and counts only a NEW low / high past it. Never while the drain is capped.
    void tradedThrough(long long barEnd, long long barStart, double lo, double hi, long long t, bool capped = false) {
        if (capped) return;
        const long long ft = barEnd > 0 ? std::min(t, barEnd) : t;
        for (auto it = live.begin(); it != live.end();) { Open& o = it->second;
            bool thru = (o.side == 1 && lo < o.px) || (o.side == 0 && hi > o.px);
            if (o.since > barStart) {   // placed / moved inside this candle: only past its baseline (review L3: a partial fill does not reset it)
                if (o.bT != barEnd) { o.bT = barEnd; o.bLo = lo; o.bHi = hi; thru = false; }
                else if (thru) thru = o.side == 1 ? lo < o.bLo : hi > o.bHi;
            }
            if (!thru && !o.thruT) { ++it; continue; }
            if (!o.thruT) { o.thruT = ft; ++it; continue; }                // its own FILL / DEL may still be on the way
            if (t < o.thruT + THRU_GRACE_S) { ++it; continue; }
            if (!o.conf) ++unconfThrough;
            endMark(o, o.thruT, pieceR(o, o.thruT)); ++through; throughLots += o.size;   // ended there, NOT counted as filled (a FILL is the only fill)
            keepEnded(it->first, o);
            it = live.erase(it); }
    }
    // (review #3) the feed went silent (reconnect) or an order was not heard of for MAX_AGE_S: end what is open at `t`
    // (1.4.0 review M1) an order ended as traded through is remembered ENDED_S: its own FILL / DEL / MOD read late still counts
    std::map<long long, std::pair<Open, long long> > ended; long long lateFills = 0, lateDels = 0;
    void keepEnded(long long id, const Open& o) {
        if (ended.size() >= ENDED_CAP) { for (auto j = ended.begin(); j != ended.end();) { if (o.thruT - j->second.second > ENDED_S) j = ended.erase(j); else ++j; }
                                         if (ended.size() >= ENDED_CAP) ended.erase(ended.begin()); }
        ended[id] = std::make_pair(o, o.thruT); }
    bool onEnded(const Ev& e, std::map<long long, std::pair<Open, long long> >::iterator en) {
        Open& o = en->second.first; const long long endT = en->second.second;
        if (e.t - endT > ENDED_S) { ended.erase(en); return false; }
        if (e.action == FILL) { const long long lots = std::min(o.size, e.size);
            if (lots > 0) { Fill f; f.t = e.t; f.side = o.side; f.px = o.px; f.lots = lots; addFill(f, true); ++lateFills; }
            o.size -= lots; if (o.size <= 0) ended.erase(en); return true; }
        if (e.action == DEL) { if (!o.remnant && e.t - o.since >= minRest) addPull(e.t, o.side, o.px, o.size); ++lateDels; ended.erase(en); return true; }   // it was pulled, not taken
        if (e.action == MOD && e.px != o.px) {   // it moved away (was not traded through): a pull from there; tracked again at its new price
            if (!o.remnant && e.t - o.since >= minRest) addPull(e.t, o.side, o.px, o.size, e.px);
            ended.erase(en); return false; }
        if (e.action == MOD) {                   // still resting at its price after all: tracked again from this event (the gap is not counted)
            Open x = o; ended.erase(en); if (e.size < big || live.size() >= LIVE_CAP) return true;
            x.size = e.size; x.t0 = e.t; x.thruT = 0; x.bT = 0; x.remnant = false; x.conf = true; live[e.id] = x; return true; }
        ended.erase(en); return false; }   // NEW (the id re-used) / anything else: the normal path
    void endAll(long long t) { for (const auto& kv : live) if (!kv.second.remnant && kv.second.conf) piece(kv.second, t); live.clear(); }
    // (1.4.0, review M3) the feed went dark (no event for GAP_S on the exchange clock): what rested is ended where we last heard of it and kept
    // UNCONFIRMED - an order the exchange speaks of again goes on from that event; one never heard of in UNCONF_S is dropped (its DEL was lost)
    void suspendAll(long long t, long long now) {
        for (auto it = live.begin(); it != live.end();) { if (it->second.stack) { if (!it->second.remnant && it->second.conf) piece(it->second, t); it = live.erase(it); } else ++it; }   // (1.16.0, review 4) the stacks end with it: the next ladder is an opening book again
        stackAt.clear(); late.clear(); filled.clear(); bookT = 0; ladLow.clear(); ladSeen.clear();
        for (auto& kv : live) { Open& o = kv.second; if (!o.remnant && o.conf) piece(o, t); if (o.conf) o.seenT = t; o.conf = false; o.rT = now; o.t0 = std::max(o.t0, t); } ++suspends; }
    // (1.4.0) a quiet big order is NOT dropped any more (a bid resting untouched since Asia is real); only a reloaded order never heard of again
    void dropStale(long long now) {
        for (auto it = live.begin(); it != live.end();) { if (!it->second.conf && now - it->second.rT > UNCONF_S) { unseenMark(it->second); it = live.erase(it); ++stale; } else ++it; }   // (1.9.1) marked unseen
    }
    // (review #2) the open orders as records (written at an unload, taken back on the next load)
    void openLines(long long now, std::vector<std::string>& o) const {
        for (const auto& kv : live) { const Open& x = kv.second; if (x.remnant || !x.conf || x.stack) continue; char b[200];   // (1.16.0) a stack is not an order: the next opening book finds it again
              // (review L1) an order never heard of again is not carried to the next load
            if (x.walk() > now) o.push_back(walkLine(x));   // (1.18.0)
            std::snprintf(b, sizeof b, "O|%lld|%lld|%lld|%lld|%d|%.10g|%lld", kv.first, now, x.since, x.t0, x.side, x.px, x.size); o.push_back(b); }
    }
    // the pieces of the open orders up to `now` (an unload): recorded so the time they rested is kept
    void closeOpenPieces(long long now) { for (auto& kv : live) { if (!kv.second.remnant && kv.second.conf) piece(kv.second, now); kv.second.t0 = now; } }
    // (1.4.0) an order saved at an unload is taken back UNCONFIRMED: its resting time counts only from the event that confirms it (it may have
    // been cancelled while IRT was closed - its DEL was never heard), it is never counted as filled, and it is dropped if not heard of in 10 min
    void reopen(long long id, const Open& o, long long now = 0, long long saved = 0) { if (live.size() >= LIVE_CAP) return; Open x = o; x.conf = false; x.rT = now > 0 ? now : o.t0; x.remnant = false;
        x.seenT = saved > 0 ? saved : o.t0; live[id] = x; }   // (1.9.1) saved = the unload that wrote it (its last known time)
    // (1.9.1) a reloaded order that ends before resting again (no new piece): its end is marked so the row says how / when it left
    void endMark(const Open& o, long long t, bool made) {
        if (made || o.rT <= 0 || o.remnant || t <= 0) return;
        Gone g; g.t = t; g.side = o.side; g.px = o.px; g.size = o.size; addGone(g, true); }
    void unseenMark(const Open& o) {
        if (o.remnant) return;
        Gone g; g.t = o.seenT > 0 ? o.seenT : o.rT; g.side = o.side; g.px = o.px; g.size = o.size; g.unseen = true; addGone(g, false); }
    void addGone(const Gone& g, bool rec) {
        if (gones.size() >= GONE_CAP) gones.erase(gones.begin(), gones.begin() + (std::ptrdiff_t)(GONE_CAP / 4));
        gones.push_back(g); if (rec) out.push_back(goneLine(g)); }
    static std::string goneLine(const Gone& g) { char b[128]; std::snprintf(b, sizeof b, "G|%lld|%d|%.10g|%lld|0", g.t, g.side, g.px, g.size); return b; }
    void addSeg(const Seg& s, bool rec) {
        if (segs.size() >= SEG_CAP) segs.erase(segs.begin(), segs.begin() + (std::ptrdiff_t)(SEG_CAP / 4));
        if (!segs.empty() && s.t1 < segs.back().t1) sorted = false;
        segs.push_back(s); if (rec) out.push_back(segLine(s)); }
    void addFill(const Fill& f, bool rec) { if (fills.size() >= SEG_CAP) fills.erase(fills.begin(), fills.begin() + (std::ptrdiff_t)(SEG_CAP / 4)); fills.push_back(f); if (rec) out.push_back(fillLine(f)); }
    double pullBox = 0;   // (1.2.0 review) the level strip's box size (price); 0 = every re-price counts
    void addPull(long long t, int side, double px, long long lots, double to = NAN, bool rec = true) { if (pulls.size() >= PULL_CAP) pulls.erase(pulls.begin(), pulls.begin() + (std::ptrdiff_t)(PULL_CAP / 4)); Fill f; f.t = t; f.side = side; f.px = px; f.lots = lots; f.to = to; pulls.push_back(f); if (rec) out.push_back(pullLine(f)); }   // (1.4.0) in the day file too (Q|)
    void sortSegs() { if (!sorted) { std::stable_sort(segs.begin(), segs.end(), [](const Seg& a, const Seg& b) { return a.t1 < b.t1; }); sorted = true; } }
    static std::string walkLine(const Open& o) { char b[128]; std::snprintf(b, sizeof b, "W|%lld|%d|%.10g|%lld", o.since, o.side, o.px, o.walk()); return b; }   // (1.18.0) before the first piece / the saved order it belongs to; an older version skips it
    static std::string ladLine(const Open& o, long long t) { char b[160]; std::snprintf(b, sizeof b, "L|%lld|%d|%.10g|%lld|%lld", t, o.side, o.px, o.size, o.since); return b; }
    static std::string segLine(const Seg& s) { char b[180]; std::snprintf(b, sizeof b, "S|%lld|%lld|%d|%.10g|%lld|%lld", s.t0, s.t1, s.side, s.px, s.size, s.since); return b; }
    static std::string fillLine(const Fill& f) { char b[128]; std::snprintf(b, sizeof b, "F|%lld|%d|%.10g|%lld", f.t, f.side, f.px, f.lots); return b; }
    static std::string pullLine(const Fill& f) { char b[160]; if (std::isfinite(f.to)) std::snprintf(b, sizeof b, "Q|%lld|%d|%.10g|%lld|%.10g", f.t, f.side, f.px, f.lots, f.to); else std::snprintf(b, sizeof b, "Q|%lld|%d|%.10g|%lld|-", f.t, f.side, f.px, f.lots); return b; }
private:
    void start(long long id, int side, double px, long long size, long long since, long long t0) {
        if (live.size() >= LIVE_CAP) {   // (review #10) evict the oldest, never everything
            auto old = live.begin(); for (auto it = live.begin(); it != live.end(); ++it) if (it->second.t0 < old->second.t0) old = it;
            piece(old->second, t0); live.erase(old); ++evicted; }
        Open o; o.side = side; o.px = px; o.size = size; o.since = since; o.t0 = t0; live[id] = o; ++opened;
    }
    // (1.9.1 re-check) a piece made = it rested again: from then on it is a normal order (no Gone marks for it)
    bool pieceR(Open& o, long long t) { const bool m = piece(o, t); if (m) { o.rT = 0; o.seenT = 0; if (o.walk() > o.t0) o.walkRec = o.since; } return m; }
    bool piece(const Open& o, long long t) {   // (1.9.1) true = a piece was made
        if (!o.conf || o.remnant) return false;                             // (1.4.0) a reloaded order not heard of again / a followed remainder
        if (t <= o.t0 || t - o.since < minRest) { ++dropShort; return false; }   // never reached the rest time at this price by t: nothing counts
        Seg s; s.t0 = o.t0; s.t1 = t; s.since = o.since; s.side = o.side; s.px = o.px; s.size = o.size; s.walk = o.walk() > o.t0 ? o.walk() : 0; s.stack = o.stack;   // (1.18.0)
        if (s.walk && o.walkRec != o.since) { out.push_back(walkLine(o)); }
        addSeg(s, true); return true;
    }
};

// ---- the day file ---------------------------------------------------------------------------------------------------------------------
// "S|t0|t1|side|price|lots|since" a piece of a big order; "F|t|side|price|lots" lots filled from a big order; "H|t" the feed was alive in that
// minute (coverage); "O|id|saved|since|t0|side|price|lots" an order still resting when the indicator unloaded. Strict: a bad line is skipped.
// (1.16.0) the opening book on the board (LRA_BK1_<MKT>, lsIRTReader 0.9.0+): "1|<IRT time>|<tick>|<contract>|<price>:<lots>,...|<price>:<lots>,..." (bids | offers). Strict: anything else = false
inline bool parseBook(const std::string& v, long long& raw, double& tick, std::string& sym, std::vector<BookLv>& L) {
    L.clear(); raw = 0; tick = 0; sym.clear(); std::vector<std::string> f; size_t a = 0;
    for (;;) { const size_t c = v.find('|', a); f.push_back(v.substr(a, c == std::string::npos ? std::string::npos : c - a)); if (c == std::string::npos) break; a = c + 1; }
    if (f.size() != 6 || f[0] != "1" || f[3].empty()) return false;
    char* e = nullptr; raw = std::strtoll(f[1].c_str(), &e, 10); if (f[1].empty() || *e || raw <= 0) return false;
    tick = std::strtod(f[2].c_str(), &e); if (f[2].empty() || *e || !std::isfinite(tick) || !(tick > 0)) return false;
    sym = f[3];
    for (int s = 0; s < 2; ++s) { const char* p = f[(size_t)(4 + s)].c_str();
        while (*p) { BookLv b; b.side = s == 0 ? 1 : 0; char* q = nullptr; b.px = std::strtod(p, &q); if (q == p || *q != ':') return false; p = q + 1;
            b.lots = std::strtoll(p, &q, 10); if (q == p || (*q != ',' && *q != 0) || !std::isfinite(b.px) || !(b.px > 0) || b.lots <= 0) return false;
            L.push_back(b); if (L.size() > 1000) return false; p = *q ? q + 1 : q; } }
    return !L.empty();
}
// (1.18.0) the prices of that ladder whose lots are not known (LRA_BK2_<MKT>, lsIRTReader 0.9.1+): "<IRT time>|b<price>,a<price>,..."; false = not this ladder's / unreadable
inline bool parseGone(const std::string& v, long long raw, double tick, std::set<std::pair<int, long long> >& out) {
    out.clear(); char* e = nullptr; if (v.empty() || !(tick > 0) || std::strtoll(v.c_str(), &e, 10) != raw || !e || *e != '|') return false;
    const char* p = e + 1; while (*p) { const int s = *p == 'b' ? 1 : *p == 'a' ? 0 : -1; if (s < 0) return false; char* q = nullptr; const double x = std::strtod(p + 1, &q); if (q == p + 1 || (*q != ',' && *q != 0) || !std::isfinite(x) || !(x > 0)) return false;
        out.insert(std::make_pair(s, std::llround(x / tick))); if (out.size() > 1000) return false; p = *q ? q + 1 : q; }
    return true; }
inline bool parseLine(const std::string& l, Seg& s, Fill& f, long long& h, int& kind, long long* oid = nullptr, Open* op = nullptr, long long* saved = nullptr,
                      Gone* gn = nullptr) {
    kind = 0; if (l.size() < 3 || l[1] != '|') return false;
    if (l[0] == 'L') { kind = 9; return true; }   // (1.18.0) an order the ladder check ended: its piece is in the S line before it
    if (l[0] == 'V') { kind = 6; return true; }   // (1.4.0) "V|<version>|<t>": the version that wrote the lines after it
    const char* p = l.c_str() + 2; char* q = nullptr;
    auto num = [&](long long& v, bool last) { v = std::strtoll(p, &q, 10); if (q == p || (last ? *q != 0 : *q != '|')) return false; p = q + 1; return true; };
    auto dbl = [&](double& v, bool last) { v = std::strtod(p, &q); if (q == p || (last ? *q != 0 : *q != '|')) return false; p = q + 1; return true; };
    if (l[0] == 'W') {   // (1.18.0) "W|since|side|price|until": the order at this price since then walks along with price
        long long side = 0; if (!num(s.since, false) || !num(side, false) || !dbl(s.px, false) || !num(s.walk, true)) return false;
        s.side = (int)side; if (s.since <= 0 || (s.side != 0 && s.side != 1) || !std::isfinite(s.px) || !(s.px > 0) || s.walk <= s.since - WALK_S || s.walk > s.since + WALK_S) return false;
        kind = 8; return true;
    }
    if (l[0] == 'S') {
        long long side = 0;
        if (!num(s.t0, false) || !num(s.t1, false) || !num(side, false) || !dbl(s.px, false)) return false;
        s.size = std::strtoll(p, &q, 10); if (q == p) return false;
        if (*q == '|') { p = q + 1; if (!num(s.since, true)) return false; } else if (*q) return false; else s.since = s.t0 - MIN_REST_S;   // an old line: counted whole
        s.side = (int)side;
        if (s.t0 <= 0 || s.t1 < s.t0 || (s.side != 0 && s.side != 1) || !std::isfinite(s.px) || !(s.px > 0) || s.size <= 0) return false;
        kind = 1; return true;
    }
    if (l[0] == 'F') {
        long long side = 0;
        if (!num(f.t, false) || !num(side, false) || !dbl(f.px, false) || !num(f.lots, true)) return false;
        f.side = (int)side;
        if (f.t <= 0 || (f.side != 0 && f.side != 1) || !std::isfinite(f.px) || !(f.px > 0) || f.lots <= 0) return false;
        kind = 2; return true;
    }
    if (l[0] == 'H') { if (!num(h, true) || h <= 0) return false; kind = 3; return true; }
    if (l[0] == 'Q') {   // (1.4.0) a big order pulled: "Q|t|side|price|lots|to" (to = the price it moved to, "-" = cancelled / cut)
        long long side = 0;
        if (!num(f.t, false) || !num(side, false) || !dbl(f.px, false) || !num(f.lots, false)) return false;
        if (*p == '-' && p[1] == 0) f.to = NAN; else { const double v = std::strtod(p, &q); if (q == p || *q != 0 || !std::isfinite(v)) return false; f.to = v; }
        f.side = (int)side;
        if (f.t <= 0 || (f.side != 0 && f.side != 1) || !std::isfinite(f.px) || !(f.px > 0) || f.lots <= 0) return false;
        kind = 5; return true;
    }
    if (l[0] == 'G') {   // (1.9.1) a reloaded order's end: "G|t|side|price|lots|0"
        long long side = 0, u = 0; Gone g;
        if (!num(g.t, false) || !num(side, false) || !dbl(g.px, false) || !num(g.size, false) || !num(u, true)) return false;
        g.side = (int)side; g.unseen = u != 0;
        if (g.t <= 0 || (g.side != 0 && g.side != 1) || !std::isfinite(g.px) || !(g.px > 0) || g.size <= 0) return false;
        if (gn) *gn = g;
        kind = 7; return true;
    }
    if (l[0] == 'O') {
        long long id = 0, sv = 0, side = 0; Open o;
        if (!num(id, false) || !num(sv, false) || !num(o.since, false) || !num(o.t0, false) || !num(side, false) || !dbl(o.px, false) || !num(o.size, true)) return false;
        o.side = (int)side;
        if (sv <= 0 || o.since <= 0 || o.t0 < o.since || (o.side != 0 && o.side != 1) || !std::isfinite(o.px) || !(o.px > 0) || o.size <= 0) return false;
        if (oid) *oid = id;
        if (op) *op = o;
        if (saved) *saved = sv;
        kind = 4; return true;
    }
    return false;
}

// (review #9) the market is shut: the 16:00-17:00 CT daily halt, Friday 16:00 to Sunday 17:00 (local seconds on the chart's CT clock)
inline bool marketShut(long long minute) {
    const long long day = minute >= 0 ? minute / 1440 : (minute - 1439) / 1440; const int mod = (int)(minute - day * 1440);
    const int wd = (int)(((day % 7) + 7 + 4) % 7);   // 1970-01-01 = Thursday (4); 0 = Sunday
    if (mod >= 960 && mod < 1020) return true;
    if (wd == 6) return true;                         // Saturday
    if (wd == 5 && mod >= 960) return true;           // Friday after 16:00
    if (wd == 0 && mod < 1020) return true;           // Sunday before 17:00
    return false;
}

// (1.9.0) PEAK LOTS: the most lots resting at one time. Each interval [a, b) adds its lots from a to b; an end at the same second as a start
// is taken first, so one order's size change (a piece ending where the next begins) is never counted twice.
struct PeakAcc {
    std::vector<std::pair<long long, long long> > ev;
    void add(long long a, long long b, long long n) { if (b > a && n > 0) { ev.push_back(std::make_pair(a, n)); ev.push_back(std::make_pair(b, -n)); } }
    long long peak() {
        std::sort(ev.begin(), ev.end(), [](const std::pair<long long, long long>& x, const std::pair<long long, long long>& y) { return x.first < y.first || (x.first == y.first && x.second < y.second); });
        long long c = 0, m = 0; for (const auto& e : ev) { c += e.second; if (c > m) m = c; } return m; }
    // (1.9.1 review) when the count first reached `thr` (0 = never); call after peak() (it sorts the events)
    long long reachAt(double thr) const { long long c = 0; for (const auto& e : ev) { c += e.second; if ((double)c >= thr - 1e-9) return e.first; } return 0; }
};

// ---- the profile of one drawing ------------------------------------------------------------------------------------------------------
struct Bar { long long t = 0; double h = 0, l = 0, c = 0; };   // END local seconds; (1.3.0) c = close
struct Profile {
    bool ok = false; int dir = 0;                        // +1 Rly (bids), -1 Cob down (offers)
    double org = 0, ext = 0, bs = 0;
    long long w0 = 0, w1 = 0; bool frozen = false;       // the pullback window; frozen = a candle traded through the origin
    double lots[BOXES] = {0}; double ratio[BOXES] = {0}; long long filled[BOXES] = {0};   // (1.9.0) lots = PEAK lots (was lots x seconds)
    double bestPx[BOXES] = {0}, bestLots[BOXES] = {0};   // (1.6.0) the busiest single price of each zone box at / below the 50% (0 = none); (1.9.0) its peak lots
    double norm = 0, denom = 0;                          // (1.9.0) the normal box in force, and the ratio's divisor = max(zone average, norm)
    long long first[BOXES] = {0};                         // (1.9.1) when the box first held enough to be shown (1.5x the divisor, or its own peak if under): its test counts from then
    int lpoc = -1; int shown = 0;
    int big = -1;                                         // (1.9.0) the biggest zone box (most peak lots, >= one big order; a tie = nearer the origin): always shown
    double cover = 0;                                     // share of the window's OPEN-market minutes with the order feed alive (0..1)
    double boxLo(int i) const { const double a = org + dir * i * bs, b = org + dir * (i + 1) * bs; return std::min(a, b); }
    double boxHi(int i) const { const double a = org + dir * i * bs, b = org + dir * (i + 1) * bs; return std::max(a, b); }
};
// the window end: now, or the END of the first candle after w0 that CLOSED past the origin (that pullback failed: frozen there)
// (1.15.0, Rassul 2026-12-17 05:41-06:04 CT "it can have a low below the origin but has to close above it", "so a low is allowed but not a close",
// "go" - Price Wave 2.3.0's Tor): a wick past the origin no longer ends the pullback (was: a candle trading through it)
inline long long windowEnd(const std::vector<Bar>& B, long long w0, double org, int dir, long long now, bool& frozen) {
    frozen = false;
    for (const Bar& b : B) { if (b.t <= w0) continue; if (b.t > now) break;
        if ((dir > 0 && b.c < org) || (dir < 0 && b.c > org)) { frozen = true; return b.t; } }
    return now;
}
inline int boxOf(double px, double org, int dir, double bs) {
    if (!(bs > 0)) return -1;
    const double d = (px - org) * dir;
    if (d < 0) return -1;
    int i = (int)std::floor(d / bs + 1e-9); return i >= BOXES ? -1 : i;
}
// p1 / t1 = point 1 (origin), p2 / t2 = point 2 (Rly high / Cob low); `heart` = minutes (t / 60) with the feed alive. The segments must be
// sorted by t1 (Tracker::sortSegs): the pieces that ended before the window are skipped by a binary search (review #6).
inline Profile build(const Tracker& T, double p1, long long t1, double p2, long long t2, const std::vector<Bar>& B, long long now,
                     const std::set<long long>& heart, bool best = false) {   // (1.6.0 review) best = also each box's busiest price (only the published wave)
    Profile P; if (!std::isfinite(p1) || !std::isfinite(p2) || p1 == p2 || t2 <= 0) return P;
    P.dir = p2 > p1 ? 1 : -1; P.org = p1; P.ext = p2; P.bs = std::fabs(p2 - p1) / BOXES;
    const int side = P.dir > 0 ? 1 : 0;
    P.w0 = std::max(t1, t2); if (now <= P.w0) return P;   // (review #12) after both points, even if point 2 was dragged left of point 1
    P.w1 = windowEnd(B, P.w0, p1, P.dir, now, P.frozen); if (P.w1 <= P.w0) return P;
    std::map<long long, std::pair<double, PeakAcc> > byPx;   // (1.6.0) lower-half prices: key = the price in 1e-8 steps -> (price, its peak lots)
    PeakAcc acc[ZONE_TOP + 1];
    const double half = 0.5 * std::fabs(p2 - p1);
    auto add = [&](long long a, long long b, long long since, double px, long long size) {
        const long long x0 = std::max(std::max(a, since + T.restFor(since)), P.w0), x1 = std::min(b, P.w1); if (x1 <= x0) return;
        const int i = boxOf(px, P.org, P.dir, P.bs); if (i < 0 || i > ZONE_TOP) return;
        acc[i].add(x0, x1, size);
        if (best && (px - P.org) * P.dir <= half + 1e-9 * std::fabs(P.org)) { std::pair<double, PeakAcc>& e = byPx[std::llround(px * 1e8)]; e.first = px; e.second.add(x0, x1, size); } };
    auto from = std::lower_bound(T.segs.begin(), T.segs.end(), P.w0, [](const Seg& s, long long w) { return s.t1 < w; });
    for (auto it = from; it != T.segs.end(); ++it) { const Seg& s = *it; if (s.t0 >= P.w1) continue; if (s.side == side) add(s.t0, s.t1, s.since, s.px, s.size); }
    for (const auto& kv : T.live) { const Open& o = kv.second; if (o.side == side && o.conf && !o.remnant) add(o.t0, now, o.since, o.px, o.size); }   // (1.4.0) not a reloaded order never heard of, not a followed remainder
    for (int i = 0; i <= ZONE_TOP; ++i) P.lots[i] = (double)acc[i].peak();
    for (const Fill& f : T.fills) { if (f.side != side || f.t < P.w0 || f.t > P.w1) continue; const int i = boxOf(f.px, P.org, P.dir, P.bs); if (i >= 0 && i <= ZONE_TOP) P.filled[i] += f.lots; }
    for (auto& kv : byPx) { const int i = boxOf(kv.second.first, P.org, P.dir, P.bs);   // (1.6.0) ties keep the price nearer the origin
        if (i < 0 || i > ZONE_TOP) continue;
        const double pk = (double)kv.second.second.peak();
        const bool nearer = P.dir > 0 ? kv.second.first < P.bestPx[i] : kv.second.first > P.bestPx[i];
        if (pk > P.bestLots[i] || (pk == P.bestLots[i] && P.bestLots[i] > 0 && nearer)) { P.bestLots[i] = pk; P.bestPx[i] = kv.second.first; } }
    double sum = 0; for (int i = 0; i <= ZONE_TOP; ++i) sum += P.lots[i];
    P.norm = T.normAt(P.w0, false); P.denom = std::max(sum / (ZONE_TOP + 1), P.norm); const double avg = P.denom;   // (1.9.0) the bigger of the zone average and the normal box
    for (int i = 0; i <= ZONE_TOP; ++i) if (P.lots[i] > 0) P.first[i] = acc[i].reachAt(std::min(P.lots[i], SHOW_X * avg));   // (1.9.1) an earlier small order does not start it
    const double bmin = T.boxMinOver(P.w0, P.w1);
    for (int i = 0; i <= ZONE_TOP; ++i) { P.ratio[i] = avg > 0 && P.lots[i] > 0 && P.lots[i] >= bmin ? std::max(0.1, std::floor(P.lots[i] / avg * 10 + 0.5) / 10) : 0;   // (1.4.0) real size first; (1.9.0 review M6) real size never reads 0.0x
        if (P.ratio[i] >= SHOW_X) { ++P.shown; if (P.lpoc < 0) P.lpoc = i; }
        if (P.ratio[i] > 0 && (P.big < 0 || P.lots[i] > P.lots[P.big])) P.big = i; }
    long long mins = 0, alive = 0; for (long long m = P.w0 / 60; m <= (P.w1 - 1) / 60; ++m) { if (marketShut(m)) continue; ++mins; if (heart.count(m)) ++alive; }
    P.cover = mins > 0 ? (double)alive / (double)mins : 1;
    P.ok = true; return P;
}
inline std::string ratioText(double r) { char b[24]; std::snprintf(b, sizeof b, "%.1fx", r); return b; }

// ---- the per-market params file (the nightly's): VERSION|1, MARKET|ES, BIG_LOTS|25, MIN_REST_S|30 ------------------------------------
inline bool parseParams(const std::string& txt, const std::string& mkt, long long& big, long long& minRest, std::string& why,
                        long long* bigAsia = nullptr, long long* bigLon = nullptr) {   // (1.5.0) + BIG_LOTS_ASIA / BIG_LOTS_LON (0 = not in the file)
    bool ver = false, mk = false; long long b = -1, r = -1, ba = -1, bl = -1; size_t i = 0;
    while (i < txt.size()) { size_t e = txt.find('\n', i); if (e == std::string::npos) e = txt.size(); std::string l = txt.substr(i, e - i); i = e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        const size_t bar = l.find('|'); if (bar == std::string::npos) continue;
        const std::string k = l.substr(0, bar), v = l.substr(bar + 1); char* q = nullptr; const long long n = std::strtoll(v.c_str(), &q, 10); const bool num = q && q != v.c_str() && !*q;
        if (k == "VERSION") ver = num && n == 1; else if (k == "MARKET") mk = v == mkt;
        else if (k == "BIG_LOTS" && num && n >= 1 && n <= 5000) b = n; else if (k == "MIN_REST_S" && num && n >= 1 && n <= 3600) r = n;
        else if (k == "BIG_LOTS_ASIA" && num && n >= 1 && n <= 5000) ba = n; else if (k == "BIG_LOTS_LON" && num && n >= 1 && n <= 5000) bl = n; }
    if (!ver) { why = "params: no VERSION|1"; return false; }
    if (!mk) { why = "params: wrong MARKET"; return false; }
    if (b > 0) big = b;
    if (r > 0) minRest = r;
    if (bigAsia) *bigAsia = ba > 0 ? ba : 0;
    if (bigLon) *bigLon = bl > 0 ? bl : 0;
    why = "params loaded"; return true;
}

// event time (review #4 / #5): IRT's own stamp (the bars' clock) when it is within 5 s of the estimated chart time, else that estimate;
// never earlier than the last event (IRT re-sends some resting orders with their old times after a re-subscription - MboRecord 1.2.0)
inline long long eventTime(long long stamp, long long chartNow, long long last) {
    // (1.4.0 review M2) a stamp in the past (a hidden chart's queued events) keeps its own time if not before the last one and under 6 h old
    long long t = (stamp > 0 && stamp <= chartNow + 5 && (stamp >= chartNow - 5 || (stamp >= last && stamp >= chartNow - 6 * 3600))) ? stamp : chartNow;
    return t < last ? last : t;
}


// ---- (1.1.0) the TARGET boxes beyond point 2 ------------------------------------------------------------------------------------------
// Boxes of the same height (the wave / 12) from point 2 outward: box i spans the extension 1 + i/12 .. 1 + (i+1)/12 of the wave measured
// from the origin, TGT_BOXES of them (to 1.667, the 1.68 extension). The big orders resting on the TARGET side - offers
// above a Rly high, bids below a Cob low - from point 2's candle on, lots x seconds per box like the pullback boxes; frozen when a candle
// closes back past the origin (1.15.0; was: trades through it - the wave failed, as the pullback boxes) or trades past the last box (the targets are used up).
static const int TGT_BOXES = 8;
struct Targets {
    bool ok = false; int dir = 0; double base = 0, bs = 0;
    long long w0 = 0, w1 = 0; bool frozen = false;
    double lots[TGT_BOXES] = {0}; double ratio[TGT_BOXES] = {0}; long long filled[TGT_BOXES] = {0};   // (1.9.0) lots = PEAK lots
    double norm = 0, denom = 0;                           // (1.9.0) the normal target box in force; the ratio's divisor
    long long first[TGT_BOXES] = {0};                     // (1.9.1) when the box first held enough to be shown (as Profile::first)
    int top = -1, shown = 0;                              // top = the biggest box at SHOW_X+ (outlined gold)
    int big = -1;                                         // (1.9.0) the biggest target box (most peak lots, >= one big order; a tie = nearer the extreme): always shown
    double boxLo(int i) const { const double a = base + dir * i * bs, b = base + dir * (i + 1) * bs; return std::min(a, b); }
    double boxHi(int i) const { const double a = base + dir * i * bs, b = base + dir * (i + 1) * bs; return std::max(a, b); }
    static double extOf(int i) { return 1.0 + (i + 0.5) / BOXES; }
    int boxOf(double px) const { if (!(bs > 0)) return -1; const double d = (px - base) * dir; if (d < 0) return -1; const int i = (int)std::floor(d / bs + 1e-9); return i < TGT_BOXES ? i : -1; }   // (review 2) the same box rule as the orders, both directions
};
inline Targets buildTargets(const Tracker& T, double p1, long long t1, double p2, long long t2, const std::vector<Bar>& B, long long now, bool withFills = true) {   // (1.8.0 review) withFills false = no fills scan (tgPocAt's history does not use them)
    Targets P; if (!std::isfinite(p1) || !std::isfinite(p2) || p1 == p2 || t2 <= 0) return P;
    P.dir = p2 > p1 ? 1 : -1; P.base = p2; P.bs = std::fabs(p2 - p1) / BOXES;
    const int side = P.dir > 0 ? 0 : 1;                  // a Rly: the offers above; a Cob: the bids below (side 1 = bids, as build())
    P.w0 = std::max(t1, t2); if (now <= P.w0) return P;
    P.w1 = now;
    long long prevEnd = P.w0;
    for (const Bar& b : B) { if (b.t <= P.w0) { prevEnd = std::max(prevEnd, b.t); continue; } if (b.t > now) break;
        if ((P.dir > 0 && (b.c < p1 || b.h > p2)) || (P.dir < 0 && (b.c > p1 || b.l < p2))) { P.frozen = true; P.w1 = prevEnd; break; }   // (1.15.0) a CLOSE past the origin (was: trading through it); past point 2 as before   // (review 2) ends at that candle's START (= the nightly): the orders the run itself lifted do not count
        prevEnd = b.t; }   // (review) the boxes are what was resting when the run past point 2 started (= the nightly score); a trade through the origin ends them too
    if (P.w1 <= P.w0) return P;
    auto boxT = [&](double px) { const double d = (px - P.base) * P.dir; if (d < 0) return -1; const int i = (int)std::floor(d / P.bs + 1e-9); return i >= TGT_BOXES ? -1 : i; };
    PeakAcc acc[TGT_BOXES];
    auto add = [&](long long a, long long b, long long since, double px, long long size) {
        const long long x0 = std::max(std::max(a, since + T.restFor(since)), P.w0), x1 = std::min(b, P.w1); if (x1 <= x0) return;
        const int i = boxT(px); if (i < 0) return; acc[i].add(x0, x1, size); };
    auto from = std::lower_bound(T.segs.begin(), T.segs.end(), P.w0, [](const Seg& s, long long w) { return s.t1 < w; });
    for (auto it = from; it != T.segs.end(); ++it) { const Seg& s = *it; if (s.t0 >= P.w1) continue; if (s.side == side) add(s.t0, s.t1, s.since, s.px, s.size); }
    for (const auto& kv : T.live) { const Open& o = kv.second; if (o.side == side && o.conf && !o.remnant) add(o.t0, now, o.since, o.px, o.size); }   // (1.4.0) not a reloaded order never heard of, not a followed remainder
    if (withFills) for (const Fill& f : T.fills) { if (f.side != side || f.t < P.w0 || f.t > P.w1) continue; const int i = boxT(f.px); if (i >= 0) P.filled[i] += f.lots; }
    double sum = 0; for (int i = 0; i < TGT_BOXES; ++i) { P.lots[i] = (double)acc[i].peak(); sum += P.lots[i]; }
    P.norm = T.normAt(P.w0, true); P.denom = std::max(sum / TGT_BOXES, P.norm); const double avg = P.denom; double best = 0;   // (1.9.0) the bigger of the average and the normal box
    for (int i = 0; i < TGT_BOXES; ++i) if (P.lots[i] > 0) P.first[i] = acc[i].reachAt(std::min(P.lots[i], SHOW_X * avg));   // (1.9.1)
    const double bmin = T.boxMinOver(P.w0, P.w1);
    for (int i = 0; i < TGT_BOXES; ++i) { const double raw = avg > 0 && P.lots[i] > 0 && P.lots[i] >= bmin ? P.lots[i] / avg : 0;   // (1.4.0) real size first
        P.ratio[i] = raw > 0 ? std::max(0.1, std::floor(raw * 10 + 0.5) / 10) : 0;   // (1.9.0 review M6) real size never reads 0.0x
        if (raw >= SHOW_X) { ++P.shown; if (raw > best) { best = raw; P.top = i; } }    // (review) the 1.5x test and the biggest on the unrounded ratio (= the nightly)
        else P.ratio[i] = std::min(P.ratio[i], SHOW_X - 0.1);                          // a 1.46x box is not drawn and never reads "1.5x"
        if (raw > 0 && (P.big < 0 || P.lots[i] > P.lots[P.big])) P.big = i; }          // (1.9.0) the biggest box (always shown)
    P.ok = true; return P;
}
// (1.8.0, Rassul 2026-12-12 17:48 CT "like the Tlpoc, i want to identify target poc too", 17:58 "TgPoc", mockup v1.0 18:13 "it looks
// correct", 18:14 "yes") the TgPoc = the busiest price in the target liquidity: the shown target box (SHOW_X+) with the highest ratio (G.top
// first, then the others by their ratio, the nearer to the extreme on a tie), and in it the single price with the most lots x seconds (the
// boxes' own measure, buildTargets) of the big orders STILL RESTING there at `at` (minRest at that price; review: a pulled order's lots x
// seconds no longer count for its price - an order is its price + its time at that price, `since`); nothing resting in that box = the next box. Frozen with the boxes: once the run past the extreme started, the orders resting when it started. alt = the same
// pick from the FIRST shown box going out from the extreme (the other rule; the nightly scores both). Boxes are half-open as boxOf.
struct TgPick { double px = NAN, alt = NAN; int box = -1, altBox = -1; };
inline TgPick tgPocAt(const Tracker& T, const Targets& G, long long at) {
    TgPick k; if (!G.ok || G.shown <= 0 || !(G.bs > 0) || G.w1 <= G.w0) return k;
    const int side = G.dir > 0 ? 0 : 1; const long long rt = G.frozen ? std::min(at, G.w1) : at;
    std::map<double, PeakAcc> ls[TGT_BOXES]; std::set<std::pair<double, long long> > rest;   // rest = the orders resting at rt: (price, since); (1.9.0) per price its peak lots
    const auto from = std::lower_bound(T.segs.begin(), T.segs.end(), G.w0, [](const Seg& s, long long w) { return s.t1 < w; });
    for (auto it = from; it != T.segs.end(); ++it) { const Seg& s = *it;
        if (s.side == side && s.t0 <= rt && s.t1 > rt && s.since + T.restFor(s.since) <= rt && G.boxOf(s.px) >= 0) rest.insert(std::make_pair(s.px, s.since)); }
    for (const auto& kv : T.live) { const Open& o = kv.second;
        if (o.side == side && o.conf && !o.remnant && o.size > 0 && o.since + T.restFor(o.since) <= rt && G.boxOf(o.px) >= 0) rest.insert(std::make_pair(o.px, o.since)); }
    auto add = [&](long long a, long long b, long long since, double px, long long size) {
        const int i = G.boxOf(px); if (i < 0 || size <= 0 || !rest.count(std::make_pair(px, since))) return;
        const long long x0 = std::max(std::max(a, since + T.restFor(since)), G.w0), x1 = std::min(b, G.w1);
        if (x1 > x0) ls[i][px].add(x0, x1, size); };
    if (rest.empty()) return k;
    for (auto it = from; it != T.segs.end(); ++it) { const Seg& s = *it; if (s.side == side && s.t0 < G.w1) add(s.t0, s.t1, s.since, s.px, s.size); }
    for (const auto& kv : T.live) { const Open& o = kv.second; if (o.side == side && o.conf && !o.remnant) add(o.t0, G.w1, o.since, o.px, o.size); }
    std::map<double, double> peakPx[TGT_BOXES];
    for (int i = 0; i < TGT_BOXES; ++i) for (auto& e : ls[i]) peakPx[i][e.first] = (double)e.second.peak();
    auto busiest = [&](int i) { double best = -1, px = NAN;
        for (const auto& e : peakPx[i]) { if (!(e.second > 0)) continue;
            const bool nearer = std::isfinite(px) && (G.dir > 0 ? e.first < px : e.first > px);
            if (e.second > best || (e.second == best && nearer)) { best = e.second; px = e.first; } }
        return px; };
    std::vector<int> ord; for (int i = 0; i < TGT_BOXES; ++i) if (G.ratio[i] >= SHOW_X) ord.push_back(i);
    std::stable_sort(ord.begin(), ord.end(), [&](int a, int b) { const int ta = a == G.top ? 0 : 1, tb = b == G.top ? 0 : 1;
        return ta < tb || (ta == tb && (G.ratio[a] > G.ratio[b] || (G.ratio[a] == G.ratio[b] && a < b))); });
    for (int i : ord) { const double px = busiest(i); if (std::isfinite(px)) { k.px = px; k.box = i; break; } }
    for (int i = 0; i < TGT_BOXES; ++i) { if (!(G.ratio[i] >= SHOW_X)) continue; const double px = busiest(i); if (std::isfinite(px)) { k.alt = px; k.altBox = i; break; } }
    return k;
}
// (1.1.0) the key PRICE levels inside a box (never gamma / MenthorQ levels): the names of a level line that are key levels, e.g. "PFH/PDH/R1" -> "PFH PDH"
inline std::string keyNames(const std::string& name) {
    static const char* const K[] = { "PDH", "PDL", "PFH", "PFL", "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "AHI", "ALO", "PWH", "PWL", "PhrH", "PhrL" };
    std::string out; size_t a = 0;
    while (a <= name.size()) { size_t b = name.find_first_of("/+ ,", a); if (b == std::string::npos) b = name.size();
        const std::string t = name.substr(a, b - a);
        for (const char* k : K) if (t == k) { if (out.find(t) == std::string::npos) { if (!out.empty()) out += ' '; out += t; } break; }
        a = b + 1; }
    return out;
}

// (1.2.3, Rassul 2026-12-10 09:22 "when it mentions multiple levels, just mention 1, you know the order right?" - his 12-08 order "overnight,
// lon, asia, day, week", key levels before prior-hour ones): the one key level to name out of several
inline int keyRank(const std::string& t) {
    static const char* const R[] = { "ONH", "ONL", "LonHI", "LonLO", "AsiaHI", "AsiaLO", "AHI", "ALO", "PDH", "PDL", "PFH", "PFL", "PWH", "PWL", "PhrH", "PhrL" };
    for (int i = 0; i < (int)(sizeof R / sizeof R[0]); ++i) { if (t == R[i]) return i / 2; }
    return 99;
}
inline std::string bestKey(const std::string& names) {   // names separated by spaces, '/', '+' or ','
    std::string best; int br = 1000; size_t a = 0;
    while (a <= names.size()) { size_t b = names.find_first_of("/+ ,", a); if (b == std::string::npos) b = names.size();
        const std::string t = names.substr(a, b - a); const int r = keyRank(t);
        if (!t.empty() && r < br) { br = r; best = t; }
        a = b + 1; }
    return best;
}

// ---- (1.3.0) the TRACE of a box price has reached --------------------------------------------------------------------------------------
// support = the orders hold price up (bids under price: a Rly's pullback boxes, a Cob's target boxes); else resistance (offers above).
// From the first candle after w0 that reaches the box (support: low <= box top; resistance: high >= box bottom), the first close:
//   back away from the box (support: close > top) = TURNED: A (absorbed) when big-order lots traded there and it turned within TURN_BARS
//   candles of the touch (the touch candle counts as 0), else H (held);
//   through the box (support: close < bottom) = BROKE: B when lots traded there first, P (pulled) when nothing traded (the orders left).
// Not decided yet (touched, no close beyond either edge) = st 0 with touch set. Lots = fills on the box's side inside the box from the
// touch candle's start to the deciding candle's end (or now). Fills are kept in time order (eventTime never goes back).
static const int TURN_BARS = 3;
struct Trace { char st = 0; int touch = -1, bar = -1; long long filled = 0, pulled = 0; double ratio = 0; long long tBar = 0; };   // (1.4.0) tBar = the deciding candle's end   // ratio = the box's ratio when it was decided (the host latches it)
// edge (1.3.3): +1 = [lo, hi), -1 = (lo, hi] - the same half-open box as boxOf() for a wave of that direction, so a fill on the line
// between two boxes counts in one of them only; 0 = both ends
inline long long fillsIn(const std::vector<Fill>& F, int side, double lo, double hi, long long a, long long b, int edge = 0) {
    long long n = 0; if (b < a) return 0;
    auto it = std::lower_bound(F.begin(), F.end(), a, [](const Fill& f, long long t) { return f.t < t; });
    const double eps = (hi - lo) * 1e-6;
    for (; it != F.end() && it->t <= b; ++it) { if (it->side != side || it->t <= a) continue;
        const bool in = edge > 0 ? (it->px >= lo - eps && it->px < hi - eps) : edge < 0 ? (it->px > lo + eps && it->px <= hi + eps) : (it->px >= lo - eps && it->px <= hi + eps);
        if (in) n += it->lots; }
    return n;
}
// (1.4.0, the exchange replay) lots of `side`'s big orders PULLED from the box between a and b - a move to another price inside the same box
// is not a pull
inline long long pullsIn(const std::vector<Fill>& Q, int side, double lo, double hi, long long a, long long b, int edge = 0) {
    long long n = 0; if (b < a) return 0;
    const double eps = (hi - lo) * 1e-6;
    auto in = [&](double px) { return edge > 0 ? (px >= lo - eps && px < hi - eps) : edge < 0 ? (px > lo + eps && px <= hi + eps) : (px >= lo - eps && px <= hi + eps); };
    auto it = std::lower_bound(Q.begin(), Q.end(), a, [](const Fill& f, long long t) { return f.t < t; });
    for (; it != Q.end() && it->t <= b; ++it) { if (it->side != side || it->t <= a || !in(it->px)) continue; if (std::isfinite(it->to) && in(it->to)) continue; n += it->lots; }
    return n;
}
// every minute from a to b had the feed alive (`heart` = minutes t / 60 with an event); an empty set = not known (tests): true
inline bool covered(const std::set<long long>* heart, long long a, long long b) {
    if (!heart || heart->empty() || b <= a) return true;
    for (long long m = a / 60; m <= (b - 1) / 60; ++m) if (!marketShut(m) && !heart->count(m)) return false;
    return true;
}
// the letter of a box price reached (support = bids under price): A absorbed (taken >= pulled, price turned back within TURN_BARS candles), H held,
// B broke and the big orders were TAKEN (filled >= pulled), P broke and they were mostly PULLED; '?' = the feed was dark over the test (no letter
// is made up). (1.4.0) Lots pulled in the box count against the fills: 212 filled with 890 pulled is "P", not "B" (the Dec 8 replay).
inline Trace judge(const std::vector<Bar>& B, double lo, double hi, bool support, long long w0, const std::vector<Fill>& F, long long now, int edge = 0,
                   const std::vector<Fill>* Q = nullptr, const std::set<long long>* heart = nullptr, long long* pulledOut = nullptr) {
    Trace R; if (!(hi >= lo) || !std::isfinite(lo) || !std::isfinite(hi)) return R;
    const int side = support ? 1 : 0; const int n = (int)B.size();
    int j = (int)(std::upper_bound(B.begin(), B.end(), w0, [](long long w, const Bar& b) { return w < b.t; }) - B.begin());
    for (; j < n; ++j) { if (B[(size_t)j].t > now) return R; if (support ? B[(size_t)j].l <= hi : B[(size_t)j].h >= lo) break; }
    if (j >= n) return R;
    R.touch = j; const long long a = j > 0 ? B[(size_t)j - 1].t : B[(size_t)j].t - 60;
    for (int k = j; k < n; ++k) { const Bar& b = B[(size_t)k]; if (b.t > now) break;
        const bool turned = support ? b.c > hi : b.c < lo, broke = support ? b.c < lo : b.c > hi;
        if (!turned && !broke) continue;
        R.bar = k; R.tBar = b.t; R.filled = fillsIn(F, side, lo, hi, a, b.t + JUDGE_GRACE_S, edge);   // + the fills stamped just after its close
        const long long pulled = Q ? pullsIn(*Q, side, lo, hi, a - PULL_PRE_S, b.t + JUDGE_GRACE_S, edge) : 0;
        R.pulled = pulled; if (pulledOut) *pulledOut = pulled;
        if (!covered(heart, a, b.t)) { R.st = '?'; return R; }
        const bool taken = R.filled > 0 && R.filled >= pulled;
        R.st = turned ? (taken && k - j <= TURN_BARS ? 'A' : 'H') : (taken ? 'B' : 'P');
        return R; }
    R.filled = fillsIn(F, side, lo, hi, a, now, edge); return R;
}
inline std::string lotsText(long long n) { char b[24]; if (n >= 10000) std::snprintf(b, sizeof b, "%.0fk", n / 1000.0); else if (n >= 1000) std::snprintf(b, sizeof b, "%.1fk", n / 1000.0); else std::snprintf(b, sizeof b, "%lld", n); return b; }

// ---- (1.4.0) the decided letters (moved here from the host so they can be tested) ------------------------------------------------------
// One latch per box of a tool: st 0 = touched while at 1.5x+ but not decided yet (kept, so a box whose ratio sinks while price sits in it is
// still decided - review M5); A / H / B / P once decided. A letter is decided only when the feed has been read past the deciding candle (+5 s)
// with no backlog (review H3: unread FILLs gave "P"). A held box is re-checked: a later close through it -> B (lots taken from the touch to that
// candle, + 10 s) or P; a P is re-checked for fills read late (to one candle after); an H whose turn candle had fills read late -> A.
struct Latch { double lo = 0, hi = 0, ratio = 0; bool sup = false, tgt = false; char st = 0; long long tBar = 0, filled = 0, pulled = 0, seq = 0, a = 0, tTouch = 0; int edge = 0; };
static const size_t LATCH_CAP = 400;
// the inputs of a decision: the bars, the fills and pulls of big orders, the feed-alive minutes, how far the feed has been read and whether the
// last drain was capped (unread events)
struct LatchIn { const std::vector<Bar>* B = nullptr; const std::vector<Fill>* F = nullptr; const std::vector<Fill>* Q = nullptr; const std::set<long long>* heart = nullptr;
                 long long now = 0, readT = 0, spb = 180; bool capped = false; bool keepTgtBreaks = false; };   // (1.7.0) the column keeps a target the run went through
inline Trace latchOne(std::map<std::string, Latch>& M, long long& seq, const std::string& key, bool tgt, double lo, double hi, double ratio, bool sup,
                      long long w0, int dir, const LatchIn& in, bool force = false) {   // (1.9.0) force = the biggest box: latched under 1.5x too
    const std::vector<Bar>& B = *in.B;
    auto it = M.find(key);
    auto out = [](const Latch& L) { Trace t; t.st = L.st; t.filled = L.filled; t.pulled = L.pulled; t.ratio = L.ratio; t.tBar = L.tBar; return t; };
    if (it != M.end() && it->second.st) return out(it->second);
    const bool pending = it != M.end();
    if (!pending && ratio < SHOW_X && !(force && ratio > 0)) return Trace();
    long long pulled = 0;
    const long long j0 = pending && it->second.a > 0 ? it->second.a : w0;   // (1.9.1 re-check) a pending test keeps its own start (the box's start can move later as lots stack)
    const Trace t = judge(B, lo, hi, sup, j0, *in.F, in.now, dir, in.Q, in.heart, &pulled);
    if (t.touch < 0) return Trace();
    auto keep = [&](char st) -> Latch& {
        if (it == M.end()) {
            if (M.size() >= LATCH_CAP) { auto old = M.begin(); for (auto j = M.begin(); j != M.end(); ++j) if (j->second.seq < old->second.seq) old = j; M.erase(old); }
            Latch L; L.lo = lo; L.hi = hi; L.ratio = ratio; L.sup = sup; L.tgt = tgt; L.edge = dir; L.seq = ++seq;
            L.a = t.touch > 0 ? B[(size_t)t.touch - 1].t : (t.touch == 0 ? B[0].t - 60 : 0); L.tTouch = B[(size_t)t.touch].t;
            it = M.insert(std::make_pair(key, L)).first; }
        it->second.st = st; return it->second; };
    const bool ready = !in.capped && t.st && in.readT >= t.tBar + READ_GRACE_S;
    if (!ready) { if (!pending) keep(0); return Trace(); }                      // touched: decided later, whatever the ratio is by then
    if (tgt && !in.keepTgtBreaks && (t.st == 'B' || t.st == 'P' || t.st == '?')) { if (pending) M.erase(it); return t; }   // (1.3.2) a target the run went through is not kept (1.7.0: the column keeps it)
    Latch& L = keep(t.st); L.filled = t.filled; L.pulled = pulled; L.tBar = t.tBar; L.seq = ++seq;
    return out(L);
}
inline void recheckLatches(std::map<std::string, Latch>& M, const LatchIn& in) {
    if (in.capped) return;
    const std::vector<Bar>& B = *in.B; const long long one = in.spb > 0 ? in.spb : 180;
    for (auto mi = M.begin(); mi != M.end();) { Latch& L = mi->second; const int side = L.sup ? 1 : 0;
        if (!L.st) {   // (1.4.0) touched but undecided when its wave was replaced: decided here, from its own touch candle
            long long pulled = 0; const Trace t = judge(B, L.lo, L.hi, L.sup, L.a, *in.F, in.now, L.edge, in.Q, in.heart, &pulled);
            if (!(t.st && in.readT >= t.tBar + READ_GRACE_S)) { ++mi; continue; }
            if (L.tgt && !in.keepTgtBreaks && (t.st == 'B' || t.st == 'P' || t.st == '?')) { mi = M.erase(mi); continue; }
            L.st = t.st; L.filled = t.filled; L.pulled = pulled; L.tBar = t.tBar; ++mi; continue; }
        if (L.st == '?') { ++mi; continue; }
        ++mi;   // L stays valid (map nodes do not move)
        auto lots = [&](long long b, long long& f, long long& q) { f = fillsIn(*in.F, side, L.lo, L.hi, L.a, b, L.edge); q = in.Q ? pullsIn(*in.Q, side, L.lo, L.hi, L.a - PULL_PRE_S, b, L.edge) : 0; };
        if (L.st == 'P') {   // fills read late (to one candle after the break): taken after all?
            long long f = 0, q = 0; lots(L.tBar + one, f, q); if (f > 0 && f >= q) { L.st = 'B'; L.filled = f; L.pulled = q; } continue; }
        if (L.st == 'H' && L.tBar - L.tTouch <= (long long)TURN_BARS * one) {   // the turn's own fills read late -> absorbed
            long long f = 0, q = 0; lots(L.tBar + JUDGE_GRACE_S, f, q); if (f > 0 && f >= q) { L.st = 'A'; L.filled = f; L.pulled = q; } }
        if (L.st != 'A' && L.st != 'H') continue;
        auto j = std::upper_bound(B.begin(), B.end(), L.tBar, [](long long w, const Bar& b2) { return w < b2.t; });
        for (; j != B.end() && j->t <= in.now; ++j) if (L.sup ? j->c < L.lo : j->c > L.hi) {
            if (in.readT < j->t + READ_GRACE_S) break;                           // its fills may not be read yet: next pass
            long long f = 0, q = 0; lots(j->t + JUDGE_GRACE_S, f, q);
            const long long cs = j != B.begin() ? (j - 1)->t : j->t - one;
            if (!covered(in.heart, cs, j->t)) { L.st = '?'; L.tBar = j->t; break; }   // the feed was dark over the breaking candle: no letter made up
            L.filled = std::max(L.filled, f); L.pulled = q;
            L.st = L.filled > 0 && L.filled >= q ? 'B' : 'P'; L.tBar = j->t; break; } }
}

}  // namespace lqp
