// LiqColumnNodes.h - lsLiquidityColumn 1.2.0: the column's ROWS (pullback, target and level liquidity at their prices), what each row says
// (lots resting now and since when; during a touch the lots filled / pulled so far; after it the letter), the level rows' letters, the LPoc
// history for Price Wave's TLpoc, the column's params file and its event lines for the nightly. SDK-free; tests_liqprofile/t_lqn.cpp.
//
// Rassul 2026-12-11 21:0x-21:32 CT: "it needs to show target liquidity also and levels liquidity", "can you put the amount and time in the node",
// "what happens when price comes to the lpoc or in the node and the limit orders start executing. do during and after it is complete ?",
// "yes", "lets add a test just like tpoc , call it TLpoc and make it purple", add-ons "Feed the Levels Read, Nightly scoring and tuning,
// Letters on target and level nodes" (mockup claude.ai/artifact/NphHm56yUNySHD2fcxszxT v0.3).
//
//   ROWS   pullback = the published Rly / Cob's zone boxes (lsLiqProfile's, 1.5x+ or decided or being tested), purple
//          target   = its 8 boxes past the extreme (lqp::buildTargets, 1.5x+ or decided or being tested), purple, dimmed once the run started
//          level    = the level strip's nodes TIED to a key level (lvq, 1.5x+), green bids / red offers, named after the level; a level node
//                     over a Rly row is not drawn twice (the Rly row names the key level inside it instead)
//   TEXT   live:    "20 � 7:59 PM" = 20 lots of big orders resting in the box now (30 s+ at their price), the oldest since 7:59 PM;
//                   "0 � left 8:40 PM" = nothing rests there now (hollow), the last piece ended 8:40 PM; targets lead with the extension "1.04 � "
//          during:  price is in the box (touched, not decided): "20F 5P � 3 left" = lots filled / pulled since the touch, lots still resting
//          after:   the letter (A absorbed, H held, B broke and taken, P broke and pulled, ? feed dark) before the frozen ratio, and
//                   "20F 5P � 8 new" (big orders that arrived after the touch: a refill) or "� 3 left"
//   LEVEL LETTERS  the same latch as the Rly boxes (lqp::latchOne / recheckLatches), from the time the node was first shown at a level
//   LPOC HISTORY   the LPoc at each closed candle of the published wave (as the column showed it then), for Price Wave's TLpoc (LRA_LPC_)
#pragma once
#include "LiqProfileLogic.h"
#include "LevelLiqLogic.h"
#include "LiqColumnLogic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace lqn {

static const char* const VERSION = "1.12.0";   // 1.12.0 (Rassul 2026-12-30 08:49 CT on the reviewers' four suggestions, mockup liquidity_profile_recommendations.html: "1. ok  but keep it small  3. ok", 08:50 "actually 4. is fine , its just a little strip"): a green strip at the left of a bar of bids, red of offers; the liquidity profile's arrow (orders grown / pulled in the last 15 minutes), a giant bar no longer than twice the next one; was "1.11.0"   // 1.11.0 (Rassul 2026-12-30 07:29 - 07:52 CT "can you show me a liquidty profile that is filtered" ... "the idea is to filter out all the very small retail orders", "ok this looks good"): THE PROFILE (ordersAt, profBars)
// was static const char* const VERSION = "1.10.0";   // 1.10.0 (Rassul 2026-12-29 19:13 CT "i see the vpoc but no lpoc", 19:47 "its still not displayed", 19:49 "go", 19:51 "bascially when you show the vpoc , show the lpoc"): lwBar / lwTail, Lp1.weak. 1.9.0 (Rassul 2026-12-29 13:12-13:16 CT, the LPoc study): an order that walks along with price (re-priced 3+ times in the last 30 minutes, lqp 1.18.0) is no LPoc, T1 or T2 (lpocAt, linesAt); it still counts in the rows and as resting
// was static const char* const VERSION = "1.8.0";   // 1.8.0 (Rassul 2026-12-27 19:28 CT "as part of the overnight process we should sharpen and calibrate and improve", 19:34 "make sure that you get the liquidity right"): LPOC_MIN, the fewest lots at one price an LPoc needs, from the nightly (lra.liq_expert); none = every big order, as before
// was static const char* const VERSION = "1.7.1";   // 1.7.1 (2026-12-27, Rassul "try to back fille the blue and purple lines", "for all markets") LW_MAX 160
// was static const char* const VERSION = "1.7.0";   // 1.7.0 (Rassul 2026-12-26 15:23 CT "i also want to merge the lquidity profile with the options levels profile looking for significant liqudity around levels .  so it would just show the liquidity to the left of the bars that are already there", 15:33 "yes, go", 15:34 "you can put the liquidity ratio in the liquidity bar also"): restingAt / encRest - the big orders resting, by price, for the Levels column (LRA_LQR_)
// was static const char* const VERSION = "1.6.0";   // 1.6.0 (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"): the two TARGETS of every wave (linesAt), see TgPick
// was static const char* const VERSION = "1.5.0";   // 1.5.0 (Rassul 2026-12-26 12:08 - 12:28 CT "i want to change the liqudity rule.  i want it to match the poc rule", "there was a breakdown wave , a vpoc line , and a lpoc line", "yes and cbo waves too", "yes like that", "look for lpocs 50% to origin", "so 95% is in range and vald"; mockup lpoc_line_fit): the LPoc = the price with the most big orders RESTING at that close, deeper than the 50% retracement up to the origin (lpocAt); its history for every wave Price Wave profiles (LpWaves, LRA_LWV_ -> LRA_LWL_)
// was static const char* const VERSION = "1.4.0";   // 1.4.0 (Rassul 2026-12-18 08:17 CT "i want to make the liquidy profile filtered more so it is more actionable, it should only display pullback target (1.68)  and level liqudiity , but this looks noisy", 08:24 "the broken lqiudity and pulled liquidity , bascially liquidity that is no longer in play is what is also creating noise"; liquidity-in-play mockup v1.0): inPlay() - the column draws a row only while big orders still rest in it
// was static const char* const VERSION = "1.3.0";   // 1.3.0 (Rassul 2026-12-15 08:19-08:59 CT "i want to see other liquidity levels , perhaps in a lighter shade", "build out the htf liquidity on the ltf which should be blue", "show mockup", "Yes build"; liquidity-layers-mockup v1.0): two more layers - REGULAR rows (every other big-order cluster: regularRows) and the 3-HOUR column's rows on the 3-minute column (H3Row, encH3 / decH3 / h3Of, LRA_HTR_)
// was static const char* const VERSION = "1.2.2";   // 1.2.2 (2026-12-15, lsLiquidityColumn 1.5.0, review): restIn on the 3-hour chart counts an order as resting after the box rest (Tracker::restAllBox, 5 min), as its boxes; the 3-minute chart unchanged
// was static const char* const VERSION = "1.2.1";   // 1.2.1 (Rassul 2026-12-13 21:15 CT "how come no liquidity" - HG read "8 gone 8:59 PM": 8:59 PM was the IRT
//   restart, not the order leaving): an order reloaded after a restart (not yet heard of again, lqp::Open::conf false) counts as RESTING in the row
//   text until it is heard of or dropped (lqp UNCONF_S, 10 min); then its real end (lqp::Gone): "47 pulled 9:15 PM", "47 gone 9:16 PM" (traded
//   through) or "47 unseen since 8:59 PM" (never heard of again). leftFrom: the look-back reaches the wave's window start (at most 12 h); the
//   latest piece end is found walking back from `now` (review: was a forward scan of the whole look-back)
// was static const char* const VERSION = "1.2.0";   // 1.2.0 (Rassul 2026-12-13 19:26 CT "also look at the nq target lqiudiity .. i dont see the amount of lots", 19:39 "go"): a row whose big
//   orders all left keeps their lots and says how they left - "40 pulled 7:21 PM", "15 filled 7:23 PM", "10F 5P \xB7 7:23 PM" (both), "15 gone 7:23 PM"
//   (traded through with no fill / cancel heard) - instead of "0 \xB7 left 7:21 PM"; Rest::leftLots / leftF / leftP; 20:42 "explain the empty node that
//   says 8.0": a tested box whose lots left BEFORE price got there says how ("0F 0P \xB7 30 pulled 8:12 PM", was "0F 0P \xB7 0 left")
// was static const char* const VERSION = "1.1.0";   // 1.1.0 (2026-12-12 18:14 CT Rassul "yes" on the TgPoc mockup v1.0): the TgPoc history (LRA_TGC_, the LPoc record's format) and its event line (TG)
enum Kind { PB = 0, TG = 1, LV = 2, RG = 3 };   // (1.3.0) RG = a regular row (never in the event lines)
static const size_t LP_MAX = 240;           // LPoc history entries published (changes only)
static const int LP_STEP_MAX = 80;          // candles of LPoc history computed per pass (a restart back-fills in a few passes)
static const double TLPOC_ATR_DEF = 0.15;   // Price Wave's Tpoc allowance (swc::TPOC_ATR); the nightly may tune it per market (LRA-LiqColumn-<MKT>.csv)

// a price in a box: edge +1 = [lo, hi), -1 = (lo, hi], 0 = both ends (lqp::fillsIn's rule)
inline bool inBox(double px, double lo, double hi, int edge) {
    const double eps = (hi - lo) * 1e-6;
    return edge > 0 ? (px >= lo - eps && px < hi - eps) : edge < 0 ? (px > lo + eps && px <= hi + eps) : (px >= lo - eps && px <= hi + eps);
}

struct Rest { long long lots = 0, oldest = 0, fresh = 0, leftAt = 0;
               long long leftLots = 0, leftF = 0, leftP = 0; bool unseen = false; };   // (1.2.1) unseen = not heard of since a restart (leftAt = its last known time)   // (1.2.0) the lots of the pieces that ended at leftAt, and of them the lots filled / pulled
// the big orders of `side` resting in the box NOW (rested minRest at their price, as everything the column counts): their lots, the oldest one's
// arrival, the lots that arrived at / after `after` (> 0); nothing resting = leftAt, when the last counted piece there ended (pieces since `from`);
// (1.2.0) then leftLots = the lots of the orders whose last piece ended at that second (each order's biggest size over its chain of pieces at that
// price), leftF = of them filled in the box from when they began to shrink (tA) to lqp::ENDED_S after leftAt (a big order cut under big by a fill is
// followed for the rest), leftP = pulled there from tA to leftAt (cancelled / moved out / cut); neither = traded through with no fill / cancel heard
// (lqp's rule: nothing booked)
// (1.2.1) where restIn looks back for lots that left: the last hour, or back to the wave's window start when that is earlier (at most
// 12 h) - a box whose order left 2 h ago kept "30 pulled 8:12 PM" only for an hour, then read "0 left" (ES 12-13 21:12)
inline long long leftFrom(long long now, long long w0) {
    long long f = now - 3600;
    if (w0 > 0) f = std::min(f, std::max(w0, now - 12 * 3600));
    return f;
}
inline Rest restIn(const lqp::Tracker& T, int side, double lo, double hi, int edge, long long now, long long after, long long from) {
    Rest r;
    for (const auto& kv : T.live) { const lqp::Open& o = kv.second;
        if (o.side != side || o.remnant || o.size <= 0 || !inBox(o.px, lo, hi, edge) || o.since + (T.restAllBox ? T.restFor(o.since) : T.minRest) > now) continue;   // (1.2.1) a reloaded order (conf false) counts; (1.10.0 review) the 3-hour chart: its box rest
        r.lots += o.size; if (!r.oldest || o.since < r.oldest) r.oldest = o.since; if (after > 0 && o.since >= after) r.fresh += o.size; }
    if (r.lots == 0) {
        {   // (1.2.1 review) the latest piece end in the box: segs are in t1 order, so walk back from `now` and stop at the first match
            auto it = std::upper_bound(T.segs.begin(), T.segs.end(), now, [](long long w, const lqp::Seg& s) { return w < s.t1; });
            while (it != T.segs.begin()) { --it; if (it->t1 < from) break; if (it->side == side && inBox(it->px, lo, hi, edge)) { r.leftAt = it->t1; break; } } }
        // (1.2.1) a reloaded order's end (lqp::Gone) at / after the last piece is the real one: when it was filled / pulled / traded through,
        // or "unseen" since its last known time (never heard of again after the restart)
        long long gAt = 0, gLots = 0; bool gUnseen = true;
        for (const lqp::Gone& g : T.gones) { if (g.side != side || g.t < from || g.t > now || !inBox(g.px, lo, hi, edge)) continue;
            if (g.t > gAt) { gAt = g.t; gLots = 0; gUnseen = true; }
            if (g.t == gAt) { gLots += g.size; gUnseen = gUnseen && g.unseen; } }
        if (gAt > 0 && gAt >= r.leftAt) {
            r.leftAt = gAt; r.leftLots = gLots; r.unseen = gUnseen;
            if (!gUnseen) {
                r.leftF = std::min(r.leftLots, lqp::fillsIn(T.fills, side, lo, hi, gAt - 1, std::min(now, gAt + lqp::ENDED_S), edge));
                r.leftP = std::min(r.leftLots - r.leftF, lqp::pullsIn(T.pulls, side, lo, hi, gAt - 1, gAt, edge)); }
            return r; }
        if (r.leftAt > 0) {   // each order that ended at leftAt: its chain of pieces back (same price, same `since`, end to start); its lots = the
            // biggest piece of the chain, and it began leaving when a piece first ended with a smaller one after it (a fill / cut) - tA
            long long tA = r.leftAt;
            auto j = std::lower_bound(T.segs.begin(), T.segs.end(), r.leftAt, [](const lqp::Seg& s, long long w) { return s.t1 < w; });
            for (; j != T.segs.end() && j->t1 == r.leftAt; ++j) {   // segs in t1 order (Tracker::sortSegs, as above)
                if (j->side != side || !inBox(j->px, lo, hi, edge)) continue;
                long long mx = j->size, t0 = j->t0, nextSize = 0, start = r.leftAt; const double px = j->px; const long long since = j->since;
                for (int guard = 0; guard < 4096; ++guard) {   // the piece before it: ends where this one starts
                    auto k = std::lower_bound(T.segs.begin(), T.segs.end(), t0, [](const lqp::Seg& s, long long w) { return s.t1 < w; });
                    const lqp::Seg* prev = nullptr;
                    for (; k != T.segs.end() && k->t1 == t0; ++k) if (k->side == side && k->px == px && k->since == since) { prev = &*k; break; }
                    if (!prev) break;
                    nextSize = guard == 0 ? j->size : nextSize;
                    if (prev->size > nextSize) start = prev->t1;   // it shrank here
                    mx = std::max(mx, prev->size); nextSize = prev->size; t0 = prev->t0; }
                r.leftLots += mx; tA = std::min(tA, start); }
            const long long b = std::min(now, r.leftAt + lqp::ENDED_S);
            r.leftF = std::min(r.leftLots, lqp::fillsIn(T.fills, side, lo, hi, tA - 1, b, edge));
            r.leftP = std::min(r.leftLots - r.leftF, lqp::pullsIn(T.pulls, side, lo, hi, tA - 1, r.leftAt, edge)); } }
    return r;
}

struct Row {
    int kind = PB, side = 1, edge = 1; long long box = -1;   // box: the zone / target index, or the level box (price / box size)
    double lo = 0, hi = 0, ratio = 0, ext = 0;
    char st = 0;                 // decided letter (0 = live / during)
    bool during = false;         // touched, not decided yet: price is in it
    bool dim = false;            // a target window that stopped (the run past the extreme started) - the boxes are what rested before
    long long filled = 0, pulled = 0, tTouch = 0, tBar = 0;   // tBar = the deciding candle's end (the event line)
    Rest rest;
    std::string tag;             // the key level inside (Rly rows) or the level it is tied to (level rows)
};

inline std::string lots(long long n) { return lqp::lotsText(n < 0 ? 0 : n); }
// the text inside the row (the nightly and the mockup read it the same way)
// (1.2.0) how a box's lots left: "40 pulled 7:21 PM", "15 filled 7:23 PM", "10F 5P \xB7 7:23 PM", "15 gone 7:23 PM" (traded through, nothing heard); "" = none known
inline std::string leftText(const Rest& x) {
    if (x.leftAt <= 0) return std::string();
    const std::string at = lqc::hm12(x.leftAt);
    if (x.leftF > 0 && x.leftP > 0) return lots(x.leftF) + "F " + lots(x.leftP) + "P \xB7 " + at;
    if (x.leftF > 0) return lots(x.leftF) + " filled " + at;
    if (x.leftP > 0) return lots(x.leftP) + " pulled " + at;
    if (x.unseen && x.leftLots > 0) return lots(x.leftLots) + " unseen since " + at;   // (1.2.1) not heard of since a restart
    if (x.leftLots > 0) return lots(x.leftLots) + " gone " + at;   // (review) traded through, no fill / cancel heard ("left" = still resting)
    return std::string();
}
inline std::string inside(const Row& r) {
    std::string o;
    if (r.kind == TG && r.ext > 0) { char b[16]; std::snprintf(b, sizeof b, "%.2f \xB7 ", r.ext); o = b; }
    if (r.st == '?') return o + "no MBO";
    if (r.st || r.during) {
        o += lots(r.filled) + "F " + lots(r.pulled) + "P \xB7 ";
        if (r.st && r.rest.fresh > 0) return o + lots(r.rest.fresh) + " new";
        if (r.rest.lots == 0 && r.rest.leftAt > 0 && r.tTouch > 0 && r.rest.leftAt < r.tTouch) {   // (1.2.0, Rassul 20:42 "explain the empty node that says 8.0")
            const std::string lt = leftText(r.rest); if (!lt.empty()) return o + lt; }               // gone BEFORE price got there: say how
        return o + lots(r.rest.lots) + " left";
    }
    if (r.rest.lots > 0) return o + lots(r.rest.lots) + " \xB7 " + lqc::hm12(r.rest.oldest);
    if (r.rest.leftAt > 0) { const std::string lt = leftText(r.rest); return o + (lt.empty() ? "0 \xB7 left " + lqc::hm12(r.rest.leftAt) : lt); }   // (1.2.0) the lots that left and how
    return o + "0";
}
// the label left of the row: "A PDL 4.4x"
inline std::string label(const Row& r) {
    std::string o; if (r.st) { o += r.st; o += ' '; }
    if (!r.tag.empty()) o += r.tag + " ";
    return o + lqp::ratioText(r.ratio);
}
// (1.4.0) a row still IN PLAY: big orders rest in it now (live, being tested with lots left, or held - A / H - with orders still there).
// Not in play: B (broke), P (pulled), ? (no feed), or every order gone ("0 left", "pulled", "filled", "gone"). Only the DRAWING uses it:
// the rows, the event lines, the nightly and the LRA_LQB_ post keep every row.
inline bool inPlay(const Row& r) {
    if (r.st == 'B' || r.st == 'P' || r.st == '?') return false;
    return r.rest.lots > 0;
}
// the support side of a row: bids hold price up (lqp::judge's `support`)
inline bool support(const Row& r) { return r.side == 1; }

// the one key level whose price lies inside [lo, hi] (the most important by lqp::keyRank), short name; "" = none
inline std::string levelInside(const std::vector<pfb::Level>& L, double lo, double hi) {
    std::string best; int br = 1000;
    for (const pfb::Level& x : L) { if (!std::isfinite(x.px) || x.px < lo - 1e-9 * std::fabs(lo) || x.px > hi + 1e-9 * std::fabs(hi)) continue;
        const std::string k = lqp::bestKey(x.name); const std::string nm = k.empty() ? x.name.substr(0, x.name.find_first_of("/+ ,")) : k;
        const int rk = lqp::keyRank(nm); if (best.empty() || rk < br) { br = rk; best = nm; } }
    return best.empty() ? best : lvq::shortName(best);
}
inline bool overlaps(const Row& a, double lo, double hi) { const double e = (a.hi - a.lo) * 1e-6; return a.lo < hi - e && lo < a.hi - e; }

// (review) one row per box: the one being tested, then a live one, then a trace; the bigger ratio first (a trace kept from an earlier node, or
// a box tied to two level names, never sits on another row)
inline std::vector<Row> oneRowPerBox(std::vector<Row> out) {
    std::stable_sort(out.begin(), out.end(), [](const Row& a, const Row& b) {
        const int ra = a.during ? 0 : !a.st ? 1 : 2, rb = b.during ? 0 : !b.st ? 1 : 2; return ra < rb || (ra == rb && a.ratio > b.ratio); });
    std::vector<Row> one;
    for (const Row& r : out) { bool clash = false; for (const Row& q : one) if (overlaps(q, r.lo, r.hi)) { clash = true; break; } if (!clash) one.push_back(r); }
    return one;
}

// ---- level rows ----------------------------------------------------------------------------------------------------------------------
struct LvMem { long long session = -1; std::map<std::pair<int, long long>, long long> first; void reset(long long s) { session = s; first.clear(); } };
inline std::string levelKey(int side, long long box, const std::string& name) { return "L|" + std::to_string(side) + "|" + std::to_string(box) + "|" + name; }
inline bool parseLevelKey(const std::string& k, int& side, long long& box, std::string& name) {
    if (k.size() < 6 || k.compare(0, 2, "L|") != 0) return false;
    const size_t a = k.find('|', 2); if (a == std::string::npos) return false;
    const size_t b = k.find('|', a + 1); if (b == std::string::npos) return false;
    long long sd = -1, bx = 0; if (!lqc::numL(k.substr(2, a - 2), sd) || (sd != 0 && sd != 1) || !lqc::numL(k.substr(a + 1, b - a - 1), bx)) return false;
    side = (int)sd; box = bx; name = k.substr(b + 1); return !name.empty();
}
// the lots filled / pulled in a box since a touch (the latch's own window, lqp::judge's rules)
inline void touchLots(const lqp::LatchIn& in, int side, double lo, double hi, long long a, int edge, long long& f, long long& q) {
    f = in.F ? lqp::fillsIn(*in.F, side, lo, hi, a, in.now + lqp::JUDGE_GRACE_S, edge) : 0;
    q = in.Q ? lqp::pullsIn(*in.Q, side, lo, hi, a - lqp::PULL_PRE_S, in.now + lqp::JUDGE_GRACE_S, edge) : 0;
}
// the level strip's shown nodes tied to a key level -> rows; each gets a latch (from the time it was first shown); the decided / pending
// level latches of the session whose node is no longer shown stay as rows (their trace)
inline std::vector<Row> levelRows(const lvq::Result& R, LvMem& M, long long session, std::map<std::string, lqp::Latch>& latch, long long& seq,
                                  const lqp::LatchIn& in, const lqp::Tracker& T) {
    std::vector<Row> out; if (M.session != session) M.reset(session);
    std::map<std::string, bool> seen;
    for (const lvq::Node& x : R.nodes) {
        if (x.lvl < 0 || (size_t)x.lvl >= R.levels.size() || x.st == lvq::BROKEN || !(x.hi > x.lo)) continue;
        const std::string nm = lvq::shortName(R.levels[(size_t)x.lvl].name); if (nm.empty()) continue;
        const std::pair<int, long long> id(x.side, x.box);
        auto f = M.first.find(id); if (f == M.first.end()) f = M.first.insert(std::make_pair(id, in.now)).first;
        const std::string key = levelKey(x.side, x.box, nm); seen[key] = true;
        Row r; r.kind = LV; r.side = x.side; r.box = x.box; r.edge = 1; r.lo = x.lo; r.hi = x.hi; r.ratio = lqc::round1(x.ratio); r.tag = nm;
        const lqp::Trace t = lqp::latchOne(latch, seq, key, false, x.lo, x.hi, r.ratio, x.side == 1, f->second, 1, in);
        if (t.st) { r.st = t.st; r.ratio = t.ratio; r.filled = t.filled; r.pulled = t.pulled; r.tBar = t.tBar; }
        out.push_back(r);
    }
    for (const auto& kv : latch) {
        if (seen.count(kv.first)) continue;
        int sd = 0; long long bx = 0; std::string nm;
        if (!parseLevelKey(kv.first, sd, bx, nm)) continue;
        const lqp::Latch& L = kv.second;
        Row r; r.kind = LV; r.side = sd; r.box = bx; r.edge = 1; r.lo = L.lo; r.hi = L.hi; r.ratio = L.ratio; r.tag = nm; r.st = L.st;
        r.filled = L.filled; r.pulled = L.pulled; r.tTouch = L.tTouch; r.tBar = L.tBar; out.push_back(r); }
    // the rows being tested now (a pending latch) and the lots of every row
    for (Row& r : out) {
        auto it = latch.find(levelKey(r.side, r.box, r.tag));
        if (it != latch.end()) { r.tTouch = it->second.tTouch;
            if (!it->second.st) { r.during = true; r.ratio = it->second.ratio; touchLots(in, r.side, r.lo, r.hi, it->second.a, r.edge, r.filled, r.pulled); } }
        r.rest = restIn(T, r.side, r.lo, r.hi, r.edge, in.now, r.st || r.during ? (it != latch.end() ? it->second.a : 0) : 0, in.now - 3600);
    }
    return oneRowPerBox(std::move(out));
}
// one row per price: a level row over a Rly row is dropped (the Rly row carries the level's name); neighbouring level rows of one side, level
// and state merge (one label, the biggest ratio, the lots summed)
inline std::vector<Row> mergeLevels(std::vector<Row> lv, const std::vector<Row>& rly) {
    std::vector<Row> keep;
    for (const Row& r : lv) { bool over = false; for (const Row& q : rly) if (overlaps(q, r.lo, r.hi)) { over = true; break; } if (!over) keep.push_back(r); }
    std::sort(keep.begin(), keep.end(), [](const Row& a, const Row& b) { return a.lo > b.lo || (a.lo == b.lo && a.side < b.side); });
    std::vector<Row> out;
    for (const Row& r : keep) {
        if (!out.empty()) { Row& g = out.back();
            if (g.side == r.side && g.tag == r.tag && g.st == r.st && g.during == r.during && std::fabs(g.lo - r.hi) < (r.hi - r.lo) * 0.01) {
                g.lo = r.lo; g.ratio = std::max(g.ratio, r.ratio); g.filled += r.filled; g.pulled += r.pulled; g.tBar = std::max(g.tBar, r.tBar);
                if (r.tTouch && (!g.tTouch || r.tTouch < g.tTouch)) g.tTouch = r.tTouch;
                g.rest.lots += r.rest.lots; g.rest.fresh += r.rest.fresh;
                if (r.rest.oldest && (!g.rest.oldest || r.rest.oldest < g.rest.oldest)) g.rest.oldest = r.rest.oldest;
                if (g.rest.lots > 0) { g.rest.leftAt = 0; g.rest.leftLots = g.rest.leftF = g.rest.leftP = 0; }
                else if (r.rest.leftAt > g.rest.leftAt) { g.rest.leftAt = r.rest.leftAt; g.rest.leftLots = r.rest.leftLots; g.rest.leftF = r.rest.leftF; g.rest.leftP = r.rest.leftP; }
                else if (r.rest.leftAt == g.rest.leftAt && r.rest.leftAt > 0) { g.rest.leftLots += r.rest.leftLots; g.rest.leftF += r.rest.leftF; g.rest.leftP += r.rest.leftP; }
                continue; } }
        out.push_back(r); }
    return out;
}

// ---- the LPoc history (LRA_LPC_) -----------------------------------------------------------------------------------------------------
// "<ms>|<dir>|<origin>|<extreme>|<allowance x ATR>|<candle end>:<LPoc>;..." - the LPoc the column showed at each closed candle's end (changes
// only; 0 = none); Price Wave tests its pullbacks against the LPoc of the candle before the pivot (swc::markTLpoc)
struct LpHist { int dir = 0; double org = 0, ext = 0; long long t1 = 0, t2 = 0, upto = 0; std::vector<std::pair<long long, double> > h; };
inline bool sameWave(const LpHist& a, int dir, double org, double ext, long long t1, long long t2) { return a.dir == dir && a.org == org && a.ext == ext && a.t1 == t1 && a.t2 == t2; }
inline void lpAdd(LpHist& H, long long t, double px) {
    if (!std::isfinite(px) || px < 0) px = 0;
    if (!H.h.empty() && H.h.back().second == px) { H.upto = t; return; }
    H.h.push_back(std::make_pair(t, px)); if (H.h.size() > LP_MAX) H.h.erase(H.h.begin());
    H.upto = t;
}
inline std::string encLp(long long ms, const LpHist& H, double tolAtr) {
    std::string o = std::to_string(ms) + "|" + std::to_string(H.dir) + "|" + lqc::num(H.org) + "|" + lqc::num(H.ext) + "|" + lqc::num(tolAtr) + "|";
    for (size_t i = 0; i < H.h.size(); ++i) { if (i) o += ';'; o += std::to_string(H.h[i].first) + ":" + lqc::num(H.h[i].second); }
    return o;
}

// ---- (1.5.0) THE LPOC RULE AND THE LPOC OF EVERY WAVE ----------------------------------------------------------------------------------
// The LPoc at time t of a wave (origin -> extreme): among the big orders resting at t on the pullback side (an up wave's bids, a down wave's
// offers) that rested their minimum at their price, the PRICE with the most lots, deeper than the 50% retracement (exactly the 50% does not
// count, as the volume POC) up to and with the origin (100%) - no 80% limit; equal lots = nearer the 50%. An order that left before t does not
// count (12-12 "hide liquidity whose orders left before price arrived").
struct Lp1 { double px = 0; long long lots = 0; bool weak = false; };   // px 0 = none; (1.10.0) weak = no big order there, the most smaller ones
struct LpPick {   // sums the lots per price, then picks
    int dir; double org, ext, tick; std::map<long long, long long> at;
    LpPick(int d, double o, double e, double tk) : dir(d), org(o), ext(e), tick(tk) {}
    double ret(double px) const { return (ext - px) / (ext - org); }   // 0 at the extreme, 1 at the origin
    bool in(double px) const { if (!(tick > 0) || ext == org || !std::isfinite(px)) return false; const long long q = std::llround(px / tick), E = std::llround(ext / tick), O = std::llround(org / tick), back = E > O ? E - q : q - E, all = E > O ? E - O : O - E;   // in ticks: the feed's prices are floats (80.9999982 is 81.00)
        return 2 * back > all && back <= all; }
    void add(double px, long long size) { if (size > 0 && in(px)) at[std::llround(px / tick)] += size; }
    Lp1 pick(long long least = 0) const { Lp1 b; double br = 0; for (const auto& q : at) { if (q.second < least) continue; const double px = (double)q.first * tick, r = ret(px); if (q.second > b.lots || (q.second == b.lots && b.lots > 0 && r < br)) { b.lots = q.second; b.px = px; br = r; } } return b; }
};
// segs = closed pieces sorted by t1; live = the orders open now (may be null: a history only)
inline Lp1 lpocAt(const std::vector<lqp::Seg>& segs, const std::unordered_map<long long, lqp::Open>* live, const lqp::Tracker& T, int dir, double org, double ext, double tick, long long t) {
    LpPick P(dir, org, ext, tick); const int side = dir > 0 ? 1 : 0;
    const auto rest = [&T](long long since) { return T.restAllBox ? T.restFor(since) : T.minRest; };
    for (auto it = std::upper_bound(segs.begin(), segs.end(), t, [](long long w, const lqp::Seg& s) { return w < s.t1; }); it != segs.end(); ++it)
        if (it->side == side && it->t0 <= t && it->walk <= t && it->since + rest(it->since) <= t) P.add(it->px, it->size);
    if (live) for (const auto& kv : *live) { const lqp::Open& o = kv.second; if (o.side == side && o.conf && !o.remnant && o.t0 <= t && o.walk() <= t && o.since + rest(o.since) <= t) P.add(o.px, o.size); }
    return P.pick(T.lpMin);
}
// (1.6.0) THE TARGETS (Rassul 2026-12-26 14:52 CT "now lets also add the target liquidity also", 14:59 "two target liquidity 1 should be nearby and the other shoudl be up to 1.68", 15:02 "make the tgt liquidity blue and on the left , where the lie nsarts it can say T1  and for the second trarget it can say T2"): among the big
// orders resting at t PAST the wave's extreme (an up wave's offers above it, a down wave's bids below it; rested their minimum), the price with the most
// lots - T1 up to the 1.27 extension of the wave, T2 past that up to the 1.68 (so never the same price); equal lots = nearer the extreme; none = no target
static const double TG_NEAR = 1.27, TG_FAR = 1.68;
struct TgPick2 {
    long long E, O, span, s; double tick; std::map<long long, long long> at[2];
    TgPick2(double o, double e, double tk) : E(tk > 0 ? std::llround(e / tk) : 0), O(tk > 0 ? std::llround(o / tk) : 0), span(0), s(1), tick(tk) { s = E > O ? 1 : -1; span = (E - O) * s; }
    void add(double px, long long size) { if (!(tick > 0) || span <= 0 || !std::isfinite(px) || size <= 0) return; const long long q = std::llround(px / tick), all = (q - O) * s; if (all <= span) return;
        if ((double)all <= TG_NEAR * (double)span + 1e-9) at[0][q] += size; else if ((double)all <= TG_FAR * (double)span + 1e-9) at[1][q] += size; }
    Lp1 pick(int k) const { Lp1 b; long long bd = 0; for (const auto& q : at[k]) { const long long d = (q.first - E) * s; if (q.second > b.lots || (q.second == b.lots && b.lots > 0 && d < bd)) { b.lots = q.second; b.px = (double)q.first * tick; bd = d; } } return b; }
};
struct Lp3 { Lp1 v[3]; };   // the LPoc, T1, T2
inline Lp3 linesAt(const std::vector<lqp::Seg>& segs, const std::unordered_map<long long, lqp::Open>* live, const lqp::Tracker& T, int dir, double org, double ext, double tick, long long t) {
    LpPick P(dir, org, ext, tick); TgPick2 G(org, ext, tick); const int side = dir > 0 ? 1 : 0;   // one pass: the pullback side's orders and the target side's
    const auto rest = [&T](long long since) { return T.restAllBox ? T.restFor(since) : T.minRest; };
    for (auto it = std::upper_bound(segs.begin(), segs.end(), t, [](long long w, const lqp::Seg& s) { return w < s.t1; }); it != segs.end(); ++it)
        if (it->t0 <= t && it->walk <= t && it->since + rest(it->since) <= t) { if (it->side == side) P.add(it->px, it->size); else G.add(it->px, it->size); }
    if (live) for (const auto& kv : *live) { const lqp::Open& o = kv.second; if (o.conf && !o.remnant && o.t0 <= t && o.walk() <= t && o.since + rest(o.since) <= t) { if (o.side == side) P.add(o.px, o.size); else G.add(o.px, o.size); } }
    Lp3 r; r.v[0] = P.pick(T.lpMin); r.v[1] = G.pick(0); r.v[2] = G.pick(1); return r;
}
// (1.7.0) every big order resting at t (rested its minimum), both sides: price (in ticks), since when at that price (the orders of one price and minute together), lots
struct RestO { long long q = 0, since = 0, lots = 0; };
inline std::vector<RestO> restingAt(const std::vector<lqp::Seg>& segs, const std::unordered_map<long long, lqp::Open>* live, const lqp::Tracker& T, double tick, long long t) {
    std::vector<RestO> out; if (!(tick > 0)) return out; std::map<std::pair<long long, long long>, RestO> at;
    const auto rest = [&T](long long since) { return T.restAllBox ? T.restFor(since) : T.minRest; };
    const auto add = [&](double px, long long since, long long size) { if (!std::isfinite(px) || !(px / tick < 1e12) || !(px / tick > -1e12) || size <= 0) return; const long long q = std::llround(px / tick); RestO& r = at[std::make_pair(q, since / 60)]; if (r.lots == 0 || since < r.since) r.since = since; r.q = q; r.lots += size; };
    for (auto it = std::upper_bound(segs.begin(), segs.end(), t, [](long long w, const lqp::Seg& s) { return w < s.t1; }); it != segs.end(); ++it)
        if (it->t0 <= t && it->since + rest(it->since) <= t) add(it->px, it->since, it->size);
    if (live) for (const auto& kv : *live) { const lqp::Open& o = kv.second; if (o.conf && !o.remnant && o.t0 <= t && o.since + rest(o.since) <= t) add(o.px, o.since, o.size); }
    for (const auto& kv : at) out.push_back(kv.second);
    return out;
}
// LRA_LQR_ "<ms>|<as of, local seconds>|<the smallest big order, lots>|<ATR(13)>|<price>=<lots>@<since>,..." - at most 400 entries, the nearest to `last` first (lvp::decRest reads it)
inline std::string encRest(long long ms, long long asof, long long big, double atr, std::vector<RestO> v, double tick, double last) {
    char b[96]; std::snprintf(b, sizeof b, "%lld|%lld|%lld|%.6g|", ms, asof, big, std::isfinite(atr) && atr > 0 ? atr : 0.0); std::string o = b;
    const long long c = tick > 0 && std::isfinite(last) ? std::llround(last / tick) : 0;
    std::stable_sort(v.begin(), v.end(), [c](const RestO& x, const RestO& y) { return std::llabs(x.q - c) < std::llabs(y.q - c); });
    for (size_t i = 0; i < v.size() && i < 400; ++i) { std::snprintf(b, sizeof b, "%s%.10g=%lld@%lld", i ? "," : "", (double)v[i].q * tick, v[i].lots, v[i].since); o += b; }
    return o; }
// the waves Price Wave draws a profile for (LRA_LWV_ "<ms>|<origin candle end>,<extreme candle end>,<dir>,<origin>,<extreme>;...", swc::encLw)
struct LpPt { long long t = 0; double px = 0; long long lots = 0; bool weak = false; };   // the LPoc from the candle ending at t on (px 0 = none / not recorded)
struct LpWave { long long ts = 0, te = 0, upto = 0; int dir = 0; double org = 0, ext = 0; bool done = false; std::vector<LpPt> h, g[2];   // (1.6.0) g = T1, T2
                bool over[3] = { false, false, false }, wk = false, wkNow = false; std::vector<LpPt> tail[3];
                long long fEnd = 0, fT = 0; double fPx = 0; size_t fN[2] = { 0, 0 }; std::vector<LpPt> fHit; };   // (review) the forming candle (its end): the fills looked at so far, the hits found - each fill is looked at once; wk: the line of the smaller orders has ended (kept: big ones only from then on), wkNow: in the forming candle
                //   // (1.10.0) over: that line has ended for sure (LPoc, T1, T2), nothing more is kept; tail: what the forming candle adds now (never kept)
static const size_t LW_MAX = 160, LW_PTS = 60;   /* (1.7.1, 2026-12-27) was 60: Price Wave 2.35.0 sends the waves of 5 sessions */ static const long long LW_LOOK_S = 3600 + 600;   // waves kept, changes a wave, how long after the extreme (the POC line ends within 1 hour)
inline bool decWaves(const std::string& s, long long nowMs, long long maxAgeMs, std::vector<LpWave>& out) {
    out.clear(); if (s.empty() || s.size() > 20000) return false;
    const auto inum = [](const std::string& x, long long& v) { if (x.empty() || x.size() > 20) return false; char* e = nullptr; v = std::strtoll(x.c_str(), &e, 10); return e && *e == '\0'; };
    const auto num = [](const std::string& x, double& v) { if (x.empty() || x.size() > 32) return false; char* e = nullptr; v = std::strtod(x.c_str(), &e); return e && *e == '\0' && std::isfinite(v); };
    const size_t bar = s.find('|'); long long ms = -1; if (bar == std::string::npos || !inum(s.substr(0, bar), ms) || ms < 0 || nowMs < ms || nowMs - ms > maxAgeMs) return false;
    size_t a = bar + 1; while (a < s.size()) { size_t e = s.find(';', a); if (e == std::string::npos) e = s.size(); const std::string it = s.substr(a, e - a); a = e + 1; if (it.empty()) continue;
        std::vector<std::string> f; size_t b = 0; for (;;) { const size_t c = it.find(',', b); f.push_back(it.substr(b, c == std::string::npos ? std::string::npos : c - b)); if (c == std::string::npos || f.size() > 5) break; b = c + 1; }
        LpWave w; long long d = 0; if (f.size() != 5 || !inum(f[0], w.ts) || !inum(f[1], w.te) || !inum(f[2], d) || (d != 1 && d != -1) || !num(f[3], w.org) || !num(f[4], w.ext) || w.ts <= 0 || w.te <= w.ts || !(w.org > 0) || !(w.ext > 0) || (d > 0 ? !(w.ext > w.org) : !(w.ext < w.org))) { out.clear(); return false; }
        w.dir = (int)d; w.upto = 0; out.push_back(w); if (out.size() >= LW_MAX) break; }
    return true;
}
inline bool sameLw(const LpWave& a, const LpWave& b) { return a.ts == b.ts && a.te == b.te && a.dir == b.dir && a.org == b.org && a.ext == b.ext; }
// the new list, the known waves keep what they have
inline void mergeWaves(std::vector<LpWave>& have, const std::vector<LpWave>& now) { std::vector<LpWave> o = now; for (LpWave& w : o) for (const LpWave& q : have) if (sameLw(w, q)) { w = q; break; } have.swap(o); }
inline void lwPut(std::vector<LpPt>& h, long long t, Lp1 v) {
    if (!(v.px > 0)) { v.px = 0; v.lots = 0; }   // none, or no order record of that candle
    if (!(v.px > 0)) v.weak = false;
    if (h.empty() ? !(v.px > 0) : h.back().px == v.px && h.back().lots == v.lots && h.back().weak == v.weak) return;
    if (h.size() >= LW_PTS) h.erase(h.begin());
    LpPt q; q.t = t; q.px = v.px; q.lots = v.lots; q.weak = v.weak; h.push_back(q); }
inline void lwAdd(LpWave& w, long long t, const Lp1& v) { lwPut(w.h, t, v); w.upto = t; }
inline void lwAdd(LpWave& w, long long t, const Lp3& v) { Lp1 a = v.v[0]; if (a.weak && w.wk) a = Lp1(); if (!w.over[0]) lwPut(w.h, t, a); for (int k = 0; k < 2; ++k) if (!w.over[k + 1]) lwPut(w.g[k], t, v.v[k + 1]); w.upto = t; }
// (1.10.0, Rassul 2026-12-29 19:13 - 19:51 CT "i see the vpoc but no lpoc", "its still not displayed", "go", "bascially when you show the vpoc , show the lpoc") THE LINES LIVE. One candle (from, to] after the wave's extreme candle, lo / hi =
// its range so far. 1) A line whose price of the candle before was traded has ended: nothing more is kept (Price Wave's own test is wider, so it never needs more). 2) The LPoc hit INSIDE the candle: `hit(from, to, wk, H)` = the first fill of
// an order at the LPoc of the second before; its price is kept with a time inside the candle (from < t < to), so Price Wave ends the line there - before, an order that came and was hit between two closes was never seen. 3) Past the origin = over.
// `keep` true = the candle has closed (kept in h / g); false = the forming candle: written to `tail` only
// 4) The smaller orders' LPoc (weak) hit = only ITS line has ended: a big order that comes later still gets the wave's line (Price Wave looks at the big ones first), so from then on only big ones are kept
template <class F> void lwBar(LpWave& w, long long from, long long to, double lo, double hi, bool keep, F hit) {
    const bool up = w.dir > 0; bool ov[3] = { w.over[0], w.over[1], w.over[2] }, wk = w.wk; const auto last = [](const std::vector<LpPt>& h) { return h.empty() ? 0.0 : h.back().px; };
    if (!ov[0]) { const double L = last(w.h); if (L > 0 && (up ? lo <= L : hi >= L)) (w.h.back().weak ? wk : ov[0]) = true;
        for (int n = 0; n < 2 && !ov[0]; ++n) { LpPt q; if (!hit(from, to, wk, q) || !(q.px > 0) || (q.weak && wk)) break;   // twice: a big one after a smaller one, both in this candle
            const std::vector<LpPt>& T = keep ? w.h : w.tail[0]; if (!T.empty() && T.back().t > from) q.t = std::max(q.t, T.back().t + 1); q.t = std::max(q.t, from + 1); if (q.t >= to) break;
            if (keep) { if (w.h.size() >= LW_PTS) w.h.erase(w.h.begin()); w.h.push_back(q); } else w.tail[0].push_back(q); (q.weak ? wk : ov[0]) = true; }
        const double e = 1e-7 * std::max(1.0, std::fabs(w.org)); if (up ? lo < w.org - e : hi > w.org + e) ov[0] = true; }   // (review) the origin came as text: a candle exactly at it is not past it
    for (int k = 0; k < 2; ++k) if (!ov[k + 1]) { const double G = last(w.g[k]); if (G > 0 && (up ? hi >= G : lo <= G)) ov[k + 1] = true; }
    w.wkNow = wk; if (keep) { w.wk = wk; for (int k = 0; k < 3; ++k) w.over[k] = ov[k]; return; }
    for (int k = 0; k < 3; ++k) if (ov[k]) { LpPt z; w.tail[k].push_back(z); } }   // the forming candle ended it: a mark (t 0) = no live value
inline void lwTail(LpWave& w, long long t, const Lp3& v) { for (int k = 0; k < 3; ++k) { std::vector<LpPt>& q = w.tail[k]; if (w.over[k]) { q.clear(); continue; } if (!q.empty() && q.back().t == 0) { q.pop_back(); continue; }
        const std::vector<LpPt>& h = k == 0 ? w.h : w.g[k - 1]; Lp1 a = v.v[k]; if (!(a.px > 0) || (a.weak && w.wkNow)) a = Lp1(); LpPt z; z.t = t; z.px = a.px; z.lots = a.lots; z.weak = a.weak; const LpPt* const b = !q.empty() ? &q.back() : h.empty() ? nullptr : &h.back();
        if (b ? b->px == z.px && b->lots == z.lots && b->weak == z.weak : !(z.px > 0)) continue; q.push_back(z); } }
// "<ms>|<origin candle end>,<extreme candle end>:<candle end>=<LPoc>x<lots>/...;..." (a wave without any LPoc is left out)
inline std::string encLines(long long ms, const std::vector<LpWave>& W, int which = 0) {   // (1.6.0) which: 0 the LPoc, 1 T1, 2 T2
    std::string o = std::to_string(ms) + "|"; bool first = true;
    for (size_t i = 0; i < W.size(); ++i) { const LpWave& w = W[i]; const std::vector<LpPt>& h = which == 0 ? w.h : w.g[which == 1 ? 0 : 1]; const std::vector<LpPt>& u = w.tail[which]; if (h.empty() && u.empty()) continue; std::string x = std::to_string(w.ts) + "," + std::to_string(w.te) + ":";
        bool none = true; for (size_t j = 0; j < h.size() + u.size(); ++j) { const LpPt& q = j < h.size() ? h[j] : u[j - h.size()]; if (j >= h.size() && !h.empty() && q.t <= h.back().t) continue; if (!none) x += '/'; none = false; char pb[32]; std::snprintf(pb, sizeof pb, "%.10g", q.px); x += std::to_string(q.t) + "=" + pb + "x" + std::to_string(q.lots) + (q.weak ? "w" : ""); }   // (1.10.0) + the forming candle's; "w" = smaller orders
        if (o.size() + x.size() + 1 > 28000) break;   // the newest first: the oldest waves go when it is full
        if (!first) o += ';';
        o += x; first = false; }
    return o; }

// (1.10.0) THE RECORD OF THE LINES (LiqProfile\\<root>-<contract>-180-lines.txt, the whole file at most once a minute): what each wave's LPoc was at its closed candles - after a restart the smaller orders of before are not known any more
// "L|<ts>|<te>|<dir>|<origin>|<extreme>|<upto>|<t>=<px>x<lots>[w]/..."
inline std::string recLine(const LpWave& w) { char b[200]; std::snprintf(b, sizeof b, "L|%lld|%lld|%d|%.10g|%.10g|%lld|", w.ts, w.te, w.dir, w.org, w.ext, w.upto); std::string o = b;
    for (size_t j = 0; j < w.h.size(); ++j) { std::snprintf(b, sizeof b, "%s%lld=%.10gx%lld%s", j ? "/" : "", w.h[j].t, w.h[j].px, w.h[j].lots, w.h[j].weak ? "w" : ""); o += b; } return o; }
inline bool parseRec(const std::string& l, LpWave& w) {
    w = LpWave(); int n = 0; if (l.size() < 12 || l.size() > 6000 || std::sscanf(l.c_str(), "L|%lld|%lld|%d|%lf|%lf|%lld|%n", &w.ts, &w.te, &w.dir, &w.org, &w.ext, &w.upto, &n) != 6 || n <= 0) return false;
    if (w.ts <= 0 || w.te <= w.ts || (w.dir != 1 && w.dir != -1) || !std::isfinite(w.org) || !std::isfinite(w.ext) || !(w.org > 0) || !(w.ext > 0) || (w.dir > 0 ? !(w.ext > w.org) : !(w.ext < w.org)) || w.upto < w.te || w.upto > w.te + 86400) return false;
    const char* c = l.c_str() + n; while (*c) { LpPt q; char* e = nullptr; q.t = std::strtoll(c, &e, 10); if (e == c || *e != '=') return false; c = e + 1; const char* const x = std::strchr(c, 'x'); if (!x || x == c || x - c > 30) return false; const std::string pt(c, (size_t)(x - c)); q.px = std::strtod(pt.c_str(), &e); if (!e || *e) return false; c = x + 1;   /* by itself: strtod reads "0x0" as one number */  q.lots = std::strtoll(c, &e, 10); if (e == c) return false; c = e;
        if (*c == 'w') { q.weak = true; ++c; } if (*c == '/') { ++c; if (!*c) return false; } else if (*c) return false;
        if (!std::isfinite(q.px) || q.px < 0 || q.lots < 0 || q.t < w.te || q.t > w.upto || (!w.h.empty() && q.t <= w.h.back().t) || w.h.size() >= LW_PTS) return false; w.h.push_back(q); }
    return true; }
inline LpPt recAt(const LpWave& w, long long t) { LpPt v; for (const LpPt& q : w.h) { if (q.t > t) break; v = q; } return v; }

// ---- the column's params (LRA-LiqColumn-<MKT>.csv from the nightly): VERSION|1, MARKET|<m>, TLPOC_ATR|0.15 (0.05..0.50) ----------------
// (1.2.0) the NORMAL box (peak lots) per session, pullback and target: NORM_PB / NORM_PB_ASIA / NORM_PB_LON / NORM_TG / NORM_TG_ASIA /
// NORM_TG_LON (1..100000 lots), and the rest an order needs to count in a box: MIN_BOX_S / _ASIA / _LON (5..600 s) - all lra.liqcol_score's;
// a bad value is left out, never the whole file; 0 = not in the file
struct Norms { double pb = 0, pbAsia = 0, pbLon = 0, tg = 0, tgAsia = 0, tgLon = 0; int n = 0;
               long long lpMin = 0;   // (1.8.0) LPOC_MIN (2..5000 lots; 0 = not in the file)
               long long boxS = 0, boxSAsia = 0, boxSLon = 0; };   // + MIN_BOX_S / MIN_BOX_S_ASIA / MIN_BOX_S_LON (5..600 s; 0 = not in the file: 30 s)
inline bool parseParams(const std::string& txt, const std::string& mkt, double& tolAtr, std::string& why, Norms* norms = nullptr) {
    tolAtr = TLPOC_ATR_DEF; why.clear(); bool ver = false, m = false; double t = TLPOC_ATR_DEF; int n = 0; Norms N;
    static const char* const NK[] = { "NORM_PB", "NORM_PB_ASIA", "NORM_PB_LON", "NORM_TG", "NORM_TG_ASIA", "NORM_TG_LON" };
    size_t a = 0;
    while (a < txt.size()) { size_t b = txt.find('\n', a); if (b == std::string::npos) b = txt.size();
        std::string l = txt.substr(a, b - a); a = b + 1; if (++n > 64) { why = "too many lines"; return false; }
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
        if (l.empty() || l[0] == '#') continue;
        const size_t p = l.find('|'); if (p == std::string::npos) { why = "line without '|'"; return false; }
        const std::string k = l.substr(0, p), v = l.substr(p + 1);
        if (k == "VERSION") { if (v != "1") { why = "version " + v; return false; } ver = true; }
        else if (k == "MARKET") { if (v != mkt) { why = "market " + v; return false; } m = true; }
        else if (k == "TLPOC_ATR") { double x = 0; if (!lqc::numD(v, x) || x < 0.05 || x > 0.50) { why = "TLPOC_ATR " + v; return false; } t = x; }
        else if (k == "MIN_BOX_S" || k == "MIN_BOX_S_ASIA" || k == "MIN_BOX_S_LON") { long long x = 0;
            if (lqc::numL(v, x) && x >= 5 && x <= 600) (k == "MIN_BOX_S" ? N.boxS : k == "MIN_BOX_S_ASIA" ? N.boxSAsia : N.boxSLon) = x; }
        else if (k == "LPOC_MIN") { long long x = 0; if (lqc::numL(v, x) && x >= 2 && x <= 5000) N.lpMin = x; }
        else for (int j = 0; j < 6; ++j) if (k == NK[j]) { double x = 0; if (lqc::numD(v, x) && x >= 1 && x <= 100000) {
            double* d[6] = { &N.pb, &N.pbAsia, &N.pbLon, &N.tg, &N.tgAsia, &N.tgLon }; *d[j] = x; ++N.n; } break; }
    }
    if (!ver || !m) { why = !ver ? "no VERSION" : "no MARKET"; return false; }
    tolAtr = t; why = "nightly file"; if (norms) *norms = N; return true;
}

// ---- the event lines for the nightly (LiquidityColumn\<root>-<contract>-<spb>-<yyyymmdd>-events.csv) ------------------------------------
// LP,<candle end>,<LPoc>,<dir>,<origin>,<extreme>           the LPoc history (each change)
// TG,<candle end>,<TgPoc>,<alt>,<dir>,<origin>,<extreme>   (1.1.0) the TgPoc history (each change of either price)
// TR,<kind P/T/L>,<side 1 bids / 0 offers>,<lo>,<hi>,<ratio>,<letter>,<filled>,<pulled>,<touch candle end>,<deciding candle end>,<tag>,<dir>,<origin>,<extreme>
inline std::string trLine(const Row& r, long long tBar, int dir, double org, double ext) {
    const char kc = r.kind == PB ? 'P' : r.kind == TG ? 'T' : 'L';
    return std::string("TR,") + kc + "," + std::to_string(r.side) + "," + lqc::num(r.lo) + "," + lqc::num(r.hi) + "," + lqc::num(r.ratio) + "," + std::string(1, r.st) + ","
           + std::to_string(r.filled) + "," + std::to_string(r.pulled) + "," + std::to_string(r.tTouch) + "," + std::to_string(tBar) + "," + r.tag + ","
           + std::to_string(dir) + "," + lqc::num(org) + "," + lqc::num(ext) + "\n";
}
// (1.1.0) TG,<candle end>,<TgPoc>,<alt: the first-shown-box pick>,<dir>,<origin>,<extreme>   the TgPoc history (each change; 0 = none)
inline std::string tgLine(long long t, double px, double alt, int dir, double org, double ext) {
    if (!std::isfinite(px) || px < 0) px = 0;
    if (!std::isfinite(alt) || alt < 0) alt = 0;
    return "TG," + std::to_string(t) + "," + lqc::num(px) + "," + lqc::num(alt) + "," + std::to_string(dir) + "," + lqc::num(org) + "," + lqc::num(ext) + "\n";
}
inline std::string lpLine(long long t, double px, int dir, double org, double ext) {
    return "LP," + std::to_string(t) + "," + lqc::num(px) + "," + std::to_string(dir) + "," + lqc::num(org) + "," + lqc::num(ext) + "\n";
}

// ---- (1.3.0) THE REGULAR LAYER ------------------------------------------------------------------------------------------------------------
// Rassul 08:19 "i want to see other liquidity levels , perhaps in a lighter shade just to know the liquidity at various levels": every other
// cluster of big orders resting now (the column's big orders: rested their minimum at their price), in the level strip's boxes (ES 1 pt, NQ 5,
// CL 5 c, GC $1, HG 0.005, NG 0.005, 6E 0.0002), within `span` boxes of the last price, not over a pullback / target / level row; biggest first,
// RG_KEEP kept (the column draws the RG_SHOW biggest on the pane, faint, "lots - since" only, no ratio)
static const size_t RG_KEEP = 40;
static const int RG_SHOW = 8;
inline std::vector<Row> regularRows(const lqp::Tracker& T, double bs, double last, long long now, int span, const std::vector<Row>& taken) {
    std::vector<Row> out; if (!(bs > 0) || !std::isfinite(bs) || !std::isfinite(last) || !(last > 0) || span < 1) return out;
    const double lb = std::floor(last / bs + 1e-9); if (!(std::fabs(lb) < 1e15)) return out;
    const long long lastBox = (long long)lb;
    std::map<std::pair<int, long long>, Row> M;
    for (const auto& kv : T.live) { const lqp::Open& o = kv.second;
        if (o.remnant || !o.conf || o.size <= 0 || !std::isfinite(o.px) || !(o.px > 0) || (o.side != 0 && o.side != 1) || o.since + (T.restAllBox ? T.restFor(o.since) : T.minRest) > now) continue;   // (review S3) a reloaded order not heard of again: not on this faint layer
        const double bd = std::floor(o.px / bs + 1e-9); if (!(bd >= (double)(lastBox - span)) || !(bd <= (double)(lastBox + span))) continue;   // (review L8) range-checked before the cast
        const long long b = (long long)bd;
        Row& r = M[std::make_pair(o.side, b)];
        if (!(r.hi > r.lo)) { r.kind = RG; r.side = o.side; r.edge = 0; r.box = b; r.lo = (double)b * bs; r.hi = r.lo + bs; }
        r.rest.lots += o.size; if (!r.rest.oldest || o.since < r.rest.oldest) r.rest.oldest = o.since; }
    for (const auto& kv : M) { const Row& r = kv.second; bool clash = false;
        for (const Row& q : taken) if (overlaps(q, r.lo, r.hi)) { clash = true; break; }
        if (!clash) out.push_back(r); }
    std::stable_sort(out.begin(), out.end(), [](const Row& a, const Row& b) { return a.rest.lots > b.rest.lots || (a.rest.lots == b.rest.lots && a.lo < b.lo); });
    if (out.size() > RG_KEEP) out.resize(RG_KEEP);
    return out;
}

// ---- (1.3.0) THE 3-HOUR LAYER ------------------------------------------------------------------------------------------------------------
// Rassul 08:19 "finally i want you to build out the htf liquidity on the ltf which should be blue": the 3-hour column (lsLiquidityColumn on a
// 3-hour chart) posts its pullback and target rows for the 3-minute column of the same contract - LRA_HTR_ keyed by the SYMBOL only (as Price
// Wave's LRA_HTL_): "<ms>|<dir>|<origin>|<extreme>|<n>|<row>;<row>..." with a row = "<kind 0 pullback / 1 target>,<side 1 bids / 0 offers>,<lo>,
// <hi>,<ratio>,<lots resting now>,<letter code, 0 = none>,<1 = the LPoc's box>,<1 = being tested>"; the 3-minute column draws them in blue
// behind its own rows ("3H 1.7x", "3H LPoc 2.0x", "3H T 2.9x", the lots inside), a row off the pane as an arrow row at the column's top / bottom
struct H3Row { int kind = PB, side = 1; double lo = 0, hi = 0, ratio = 0; long long lots = 0; char st = 0; bool lpoc = false, during = false; };
struct H3 { bool ok = false; int dir = 0; double org = 0, ext = 0; long long ms = -1; std::vector<H3Row> r; };
static const size_t H3_MAX = 24;
static const size_t H3_LEN = 3000;
inline std::vector<H3Row> h3Of(const std::vector<Row>& rows, double lpoc, long long lbox = -1) {   // (review L2) lbox = the LPoc's zone box (-1 = by its price)
    std::vector<H3Row> o;
    for (const Row& r : rows) { if (r.kind != PB && r.kind != TG) continue; if (!(r.hi > r.lo) || !std::isfinite(r.lo) || !std::isfinite(r.hi) || !(r.lo > 0)) continue;
        H3Row h; h.kind = r.kind; h.side = r.side ? 1 : 0; h.lo = r.lo; h.hi = r.hi; h.ratio = std::isfinite(r.ratio) && r.ratio > 0 ? std::min(r.ratio, 1e5) : 0;
        h.lots = r.rest.lots > 0 ? std::min(r.rest.lots, 100000000LL) : 0;   // (review L4) the decoder's cap
        h.st = lqc::letterOk((int)(unsigned char)r.st) ? r.st : 0; h.during = r.during;
        h.lpoc = r.kind == PB && (lbox >= 0 ? r.box == lbox : (std::isfinite(lpoc) && lpoc >= r.lo - 1e-9 * std::fabs(r.lo) && lpoc <= r.hi + 1e-9 * std::fabs(r.hi)));
        o.push_back(h); if (o.size() >= H3_MAX) break; }
    return o;
}
inline std::string encH3(long long ms, int dir, double org, double ext, const std::vector<H3Row>& R) {
    std::string o = std::to_string(ms) + "|" + std::to_string(dir > 0 ? 1 : -1) + "|" + lqc::num(org) + "|" + lqc::num(ext) + "|" + std::to_string(std::min(R.size(), H3_MAX)) + "|";
    for (size_t i = 0; i < R.size() && i < H3_MAX; ++i) { const H3Row& h = R[i];
        if (i) o += ";";
        o += std::to_string(h.kind) + "," + std::to_string(h.side) + "," + lqc::num(h.lo) + "," + lqc::num(h.hi) + "," + lqc::num(h.ratio) + "," + std::to_string(h.lots) + ","
           + std::to_string((int)(unsigned char)h.st) + "," + (h.lpoc ? "1" : "0") + "," + (h.during ? "1" : "0"); }
    return o;
}
inline bool decH3(const std::string& s, long long nowMs, long long maxAgeMs, H3& out, std::string& why) {
    out = H3(); why.clear();
    if (s.empty()) { why = "no 3-hour wave posted"; return false; }
    if (s.size() > H3_LEN) { why = "too long"; return false; }
    const std::vector<std::string> f = lqc::split(s, '|', 7);
    if (f.size() != 6) { why = "fields"; return false; }
    H3 h; long long ms = -1, d = 0, n = -1;
    if (!lqc::numL(f[0], ms) || ms < 0) { why = "stamp"; return false; }
    if (nowMs >= 0 && (nowMs < ms || nowMs - ms > maxAgeMs)) { why = "stale (the 3-hour column stopped posting)"; return false; }
    if (!lqc::numL(f[1], d) || (d != 1 && d != -1)) { why = "direction"; return false; }
    if (!lqc::numD(f[2], h.org) || !lqc::numD(f[3], h.ext) || !(h.org > 0) || !(h.ext > 0) || (d > 0 ? !(h.ext > h.org) : !(h.ext < h.org))) { why = "prices"; return false; }
    if (!lqc::numL(f[4], n) || n < 0 || n > (long long)H3_MAX) { why = "row count"; return false; }
    const std::vector<std::string> rows = f[5].empty() ? std::vector<std::string>() : lqc::split(f[5], ';', H3_MAX + 1);
    if ((long long)rows.size() != n) { why = "rows"; return false; }
    for (const std::string& t : rows) { const std::vector<std::string> c = lqc::split(t, ',', 10);
        if (c.size() != 9) { why = "row fields"; return false; }
        H3Row r; long long k = 0, sd = 0, lots = 0, st = 0, lp = 0, du = 0;
        if (!lqc::numL(c[0], k) || (k != PB && k != TG) || !lqc::numL(c[1], sd) || (sd != 0 && sd != 1)) { why = "row kind"; return false; }
        if (!lqc::numD(c[2], r.lo) || !lqc::numD(c[3], r.hi) || !lqc::numD(c[4], r.ratio) || !(r.lo > 0) || !(r.hi > r.lo) || r.ratio < 0 || r.ratio > 1e6) { why = "row prices"; return false; }
        if (!lqc::numL(c[5], lots) || lots < 0 || lots > 100000000LL || !lqc::numL(c[6], st) || st < 0 || st > 255 || !lqc::letterOk((int)st) || !lqc::numL(c[7], lp) || (lp != 0 && lp != 1) || !lqc::numL(c[8], du) || (du != 0 && du != 1)) { why = "row values"; return false; }
        r.kind = (int)k; r.side = (int)sd; r.lots = lots; r.st = (char)st; r.lpoc = lp == 1; r.during = du == 1; h.r.push_back(r); }
    h.dir = (int)d; h.ms = ms; h.ok = true; out = h; return true;
}
// "3H 1.7x", "3H LPoc 2.0x", "3H T 2.9x", "3H A 1.8x" (decided)
inline std::string h3Label(const H3Row& r) {
    std::string o = "3H ";
    if (r.st) { o += r.st; o += ' '; }
    if (r.lpoc) o += "LPoc ";
    if (r.kind == TG) o += "T ";
    return o + lqp::ratioText(r.ratio);
}
// an arrow row for a 3-hour row off the pane: "^ 3H LPoc 2.0x \xB7 547 \xB7 3771.8" - (review S1) the edge nearest price only (the low of a row
// above the pane, the high of one below it): the full range did not fit the column in any market
inline std::string h3Arrow(const H3Row& r, bool up, int dec) {
    return std::string(up ? "^ " : "v ") + h3Label(r) + " \xB7 " + lots(r.lots) + " \xB7 " + lqc::priceText(up ? r.lo : r.hi, dec);
}
// ---- (1.11.0) THE LIQUIDITY PROFILE of the 3-minute chart ------------------------------------------------------------------------------------
// Rassul 2026-12-30 07:29 CT "can you show me a liquidty profile that is filtered", 07:42 "i want to filter out the very small orders", 07:44 "the liquidity would be the session minimum or more. also add the shaded that
// shows the largest single order", 07:45 "the idea is to filter out all the very small retail orders", 07:46 "only show the ratio on the outside and the amount inside", 07:48 "if there is a level near it add it to right
// justify", 07:49 "color the levels tesxt", "left justify the amounts", "the levels should be on the inside of the bar", 07:50 "the lqiudiity doenst have to be exactly at the level , it can be around the level", 07:51
// "color the liquidity cyan that is the lpoc of the lqiufiidy profile", 07:52 "ok this looks good" (mockup liquidity_profile_session_minimum.html).
//   ORDERS  every single order resting now of the session's minimum size or more (Tracker::big: ES 10 lots in Asia and London, 25 in the day), rested its minimum (30 s) at its price; not the opening book's sums per price
//           (they are many small orders), not an order the exchange has not confirmed since a restart or a gap, not one that walks along with the price (as the LPoc line). Prices of one side up to PF_JOIN ATR apart are one bar, at most PF_SPAN ATR high; bars that would touch on the screen are joined up to PF_SPAN2 ATR, else the bigger one stays.
//   BAR     length = its lots against the biggest bar on the screen, never shorter than its text; solid = the largest single order, shaded = the others; the lots inside at the left, outside left the ratio to the normal box.
//   LEVEL   the nearest key level, volume level, PS or CR up to 1 ATR (13) above or below the bar: its name in its own colour inside at the right; a level names one bar, its nearest.
//   STRIP   (1.12.0) 3 px at the bar's left end: green = bids (buyers), red = offers (sellers).
//   ARROW   (1.12.0) small, after the lots: up = the zone's big orders are 1.2x or more what they were 15 minutes ago (or new), down = 0.8x or less. Not a signal: the study found no difference between pulled and kept orders.
//   LETTER  (1.12.0) H held, R refilled, F filled, P pulled when price came (class Touches above), in the arrow's place; F and P = an empty grey outline with the lots that were there, 15 minutes.
//   CAP     (1.12.0) the longest bar is drawn at most twice as long as the second (its left end pointed); its lots and ratio stay the real ones.
//   LPOC    the bar with the most lots = cyan (equal: the one with the larger single order, then the one nearer to price); every other bar purple.
struct OneO { long long q = 0, since = 0, lots = 0; int side = 0; };
inline std::vector<OneO> ordersAt(const std::vector<lqp::Seg>& segs, const std::unordered_map<long long, lqp::Open>* live, const lqp::Tracker& T, double tick, long long t, long long least = 0, long long walkT = 0) {   // segs sorted by their end (sortSegs), as restingAt; least: this smallest size, not the session's at t; walkT: a look back - an open order walks or not as seen then
    std::vector<OneO> out; if (!(tick > 0)) return out; const long long big = std::max(1LL, least > 0 ? least : (long long)T.bigAt(t));
    const auto add = [&](double px, long long since, long long lots, int side) { if (!std::isfinite(px) || !(std::fabs(px / tick) < 1e12) || lots < big || since <= 0 || t - since < T.minRest || (side != 0 && side != 1)) return;
        OneO o; o.q = std::llround(px / tick); o.since = since; o.lots = std::min(lots, 100000000LL); o.side = side; out.push_back(o); };
    for (auto it = std::upper_bound(segs.begin(), segs.end(), t, [](long long w, const lqp::Seg& s) { return w < s.t1; }); it != segs.end(); ++it) if (it->t0 <= t && it->walk <= t && !it->stack) add(it->px, it->since, it->size, it->side);
    if (live) for (const auto& kv : *live) { const lqp::Open& o = kv.second; if (o.conf && !o.stack && !o.remnant && o.t0 <= t && o.walk() <= (walkT ? walkT : t)) add(o.px, o.since, o.size, o.side); }
    return out; }
// (1.12.0) WHAT BECAME OF A BIG ORDER WHEN PRICE CAME (Rassul 2026-12-30 08:54 CT "hold refill or filled - how to handle these scenarios", mockup held_refilled_filled_pulled.html, 08:59 "ok.  lets do this but we need time
// limits . for example if the lqiuidity was pulled or filled", 09:02 "F and P , keep for 15 min"). A touch = the big orders of one side at one price from the moment price trades there (or they are pulled with price up to
// TC_NEAR ATR away): every lot of them is followed by its order number, and every new order of any size placed at that price after it.
//   H held      half or more of the lots were not traded and not cancelled (or as many rest there again without having been traded)
//   R refilled  half or more were traded, but with the new orders at that price 80% or more rest there, and price has not traded past it
//   F filled    half or more were traded and not replaced            P pulled   half or more were cancelled or moved away, not traded, not replaced
// The letter is live while price is within TC_AT ATR of the price, then it is kept. TIME: F and P 15 minutes from when they were gone; H and R 3 candles (9 minutes) from when price left. A new big order at an F / P price takes its place.
static const double TC_AT = 0.25, TC_NEAR = 0.25; static const long long TC_GONE_S = 900, TC_HOLD_S = 540; static const size_t TC_MAX = 48;
struct Touch { int side = 0; long long q = 0, lots0 = 0, fill = 0, pull = 0, t0 = 0, last = 0, end = 0; char let = 'H'; bool hit = false, left = false, thru = false; std::map<long long, long long> own, add;   // hit = price really traded there; left = price has left it: the letter stands; thru = price traded past it with half of its lots gone (no R any more)
    long long rest() const { long long n = 0; for (const auto& k : own) n += k.second; for (const auto& k : add) n += k.second; return n; } long long rest0() const { long long n = 0; for (const auto& k : own) n += k.second; return n; }
    bool gone() const { return let == 'F' || let == 'P'; } };
class Touches {
public:
    std::vector<Touch> v; long long made = 0, least = 0;   // least = the profile's smallest order (0 = the tracker's)
    void clear() { v.clear(); lastQ_ = 0; }
    // every order event, BEFORE the tracker takes it (it still knows the order as it was). price = the last trade, atr = ATR(13)
    void onEvent(const lqp::Ev& e, const lqp::Tracker& T, double tick, double price, double atr) {
        if (!(tick > 0) || e.id == 0 || !std::isfinite(e.px) || e.action < lqp::NEW || e.action > lqp::FILL || e.size < 0 || e.size > 10000000) return; const long long q = std::llround(e.px / tick); const auto it = T.live.find(e.id); const lqp::Open* o = it != T.live.end() ? &it->second : nullptr;
        if (o && counts(*o, T, e.t, e.action == lqp::FILL)) { const long long oq = std::llround(o->px / tick); const bool moved = e.action == lqp::MOD && q != oq, cut = e.action == lqp::MOD && !moved && e.size < o->size;
            if (e.action == lqp::FILL || ((e.action == lqp::DEL || moved || cut) && std::isfinite(price) && atr > 0 && std::fabs(price - o->px) <= TC_NEAR * atr + 1e-9)) { if (Touch* t = open(o->side, oq, T, tick, e.t, e.action == lqp::FILL ? e.id : 0)) { t->hit = t->hit || e.action == lqp::FILL; if (t->left) { t->left = false; t->last = e.t; } } } }   // price is back at it: a sweep through a held level counts
        for (Touch& t : v) {
            auto w = t.own.find(e.id); if (w != t.own.end()) { if (e.action == lqp::FILL) { const long long n = std::min(w->second, e.size); t.fill += n; w->second -= n; t.hit = true; } else if (e.action == lqp::DEL) { t.pull += w->second; w->second = 0; }
                    else if (e.action == lqp::MOD) { if (q != t.q) { if (t.fill == 0 && atr > 0 && (double)std::llabs(q - t.q) * tick <= TC_AT * atr + 1e-9) t.lots0 -= w->second; else t.pull += w->second; w->second = 0; }   // a step of a tick or two: it still rests beside it, not pulled
                    else if (e.size < w->second) { t.pull += w->second - e.size; w->second = std::max(0LL, e.size); } else w->second = e.size; } if (w->second <= 0) t.own.erase(w); continue; }
            auto a = t.add.find(e.id); if (a != t.add.end()) { if (e.action == lqp::FILL) a->second -= std::min(a->second, e.size); else if (e.action == lqp::DEL || (e.action == lqp::MOD && q != t.q)) a->second = 0; else a->second = e.size; if (a->second <= 0) t.add.erase(a); continue; }
            if (!t.left && (e.action == lqp::NEW || e.action == lqp::MOD) && e.side == t.side && q == t.q && e.size > 0 && t.add.size() < 5000) t.add[e.id] = e.size; }
        if (e.action == lqp::MOD) v.erase(std::remove_if(v.begin(), v.end(), [](const Touch& t) { return t.lots0 <= 0; }), v.end()); }
    // once a pass: price = the last trade, lo .. hi = where it traded since the last pass
    void step(const lqp::Tracker& T, double tick, double price, double lo, double hi, double atr, long long now) {
        if (!(tick > 0) || !std::isfinite(price) || !(atr > 0)) return; const long long P = std::llround(price / tick), L = std::llround(std::min(lo, price) / tick), H = std::llround(std::max(hi, price) / tick); const long long at = std::max(1LL, (long long)std::floor(TC_AT * atr / tick + 1e-9));
        std::set<std::pair<int, long long> > seen; for (const auto& kv : T.live) { const lqp::Open& o = kv.second; if (!counts(o, T, now)) continue; const long long q = std::llround(o.px / tick); if (o.side == 1 ? L <= q : H >= q) seen.insert(std::make_pair(o.side, q)); }   // price traded at a resting order
        for (const auto& k : seen) if (Touch* t = open(k.first, k.second, T, tick, now)) t->hit = true;
        for (Touch& t : v) { if (2 * (t.fill + t.pull) >= t.lots0 && (t.side == 1 ? L < t.q && P < t.q : H > t.q && P > t.q)) t.thru = true; const bool past = t.thru; const long long d = std::llabs(P - t.q), r = t.rest();
            if (!t.left) { char c = 'H'; const bool full = 10 * r >= (t.let == 'R' ? 6 : 8) * t.lots0; if (2 * t.fill >= t.lots0) c = full && !past ? 'R' : 'F'; else if (2 * t.pull >= t.lots0) c = full && !past ? 'H' : 'P'; else if (2 * (t.fill + t.pull) >= t.lots0 && !full) c = t.fill >= t.pull ? 'F' : 'P';
                if (c != t.let) { t.let = c; t.end = 0; } if (t.gone() && t.end == 0) t.end = now; if (d <= at) t.last = now; else t.left = true; }
            else if (d <= at && !t.gone()) { t.left = false; t.last = now; } }   // price is back at an order that still rests
        v.erase(std::remove_if(v.begin(), v.end(), [&](const Touch& t) { if (now < t.t0 - 60) return true; if (!t.hit && t.let == 'H') return t.left; if (t.gone()) return now - t.end > TC_GONE_S; return now - t.last > TC_HOLD_S || (t.left && t.rest() == 0); }), v.end()); }
private:
    long long lastQ_ = 0;
    bool counts(const lqp::Open& o, const lqp::Tracker& T, long long t, bool traded = false) const { return (o.conf || traded) && !o.stack && !o.remnant && o.size >= std::max((long long)T.big, least) && t - o.since >= T.minRest && o.walk() <= t && (o.side == 0 || o.side == 1); }
    Touch* open(int side, long long q, const lqp::Tracker& T, double tick, long long now, long long traded = 0) {   // the touch of that price, a new one with the big orders resting there now
        for (Touch& t : v) if (t.side == side && t.q == q && !(t.gone() && t.left)) { bool known = true; if (t.left) for (const auto& kv : T.live) if (kv.second.side == side && std::llround(kv.second.px / tick) == q && counts(kv.second, T, now, kv.first == traded) && !t.own.count(kv.first)) known = false; if (known) return &t; }
        Touch n; n.side = side; n.q = q; n.t0 = n.last = now; for (const auto& kv : T.live) { const lqp::Open& o = kv.second; if (o.side == side && std::llround(o.px / tick) == q && counts(o, T, now, kv.first == traded)) { n.own[kv.first] = o.size; n.lots0 += o.size; } }
        if (n.lots0 <= 0) return nullptr; v.erase(std::remove_if(v.begin(), v.end(), [&](const Touch& t) { return t.side == side && t.q == q; }), v.end()); if (v.size() >= TC_MAX) v.erase(v.begin()); v.push_back(std::move(n)); ++made; return &v.back(); }
};
// the smallest single order the liquidity profile shows at time t: the session's big order (LRA-LiqProfile-<MKT>.csv) or this table, the larger. Rassul 2026-12-30 09:06 CT "no , this is too low for NQ" (5 / 3 / 3), 09:08 "ok.. update
// the rest of the markets too", 09:13 "ok.. ". Counted in the order recordings of Dec 29 / 30: how many single orders rest within 6 ATR of price - each size leaves about 3 - 10: ES 25 / 10 / 10 (the file's), Nasdaq 10 / 5 / 5 (was 18 orders
// in the day), copper 8 / 3 / 3 (was 15), the euro 40 / 30 / 25 (was 35: machines place 32 - 39 lots over and over there), crude and gold the file's. The LPoc / T1 / T2 lines and the Levels column keep the file's sizes.
inline long long profLeast(const std::string& mkt, const lqp::Tracker& T, long long t) {
    const long long b = std::max(1LL, (long long)T.bigAt(t)), mn = (((t % 86400) + 86400) % 86400) / 60; const int s = mn >= 17 * 60 || mn < 2 * 60 ? 1 : mn < T.openMin ? 2 : 0;   // day, Asia, London
    static const struct { const char* m; long long v[3]; } K[] = { { "NQ", { 10, 5, 5 } }, { "HG", { 8, 3, 3 } }, { "EU", { 40, 30, 25 } } }; for (const auto& k : K) if (mkt == k.m) return std::max(b, k.v[s]); return b; }
static const double PF_GROW = 1.2, PF_PULL = 0.8, PF_CAP = 2.0; static const long long PF_BACK_S = 900; static const int PF_ARROW = 14, PF_STRIP = 4;   // (1.12.0) the arrow's limits, how far it looks back, its room in px
static const double PF_JOIN = 0.7, PF_SPAN = 1.0, PF_SPAN2 = 2.0, PF_NEAR = 1.0;
static const int PF_WANT_MORE = 76;   // px over the Levels column's usual right margin that show the lots, the ratio and the level names (about 120 px of room)
static const int PF_MIN_ROOM = 56, PF_MAX_W = 190, PF_PAD = 6, PF_HALF = 8;   // px: the room it needs, the longest bar + ratio, the text's margins, half a bar's height
struct PfLv { std::string name; double px = 0; };
struct PfBar { long long lo = 0, hi = 0, lots = 0, one = 0; int side = 0; double ratio = 0; int x0 = 0, xs = 0, x1 = 0, y0 = 0, y1 = 0; bool poc = false, cap = false, ghost = false; int grow = 0; char let = 0; std::string amt, rat, name; };   // ghost = the empty outline of filled / pulled orders, let = its letter (0 = none)
struct TouchV { int side = 0; long long q = 0, lots0 = 0, soft = 0; char let = 'H'; };   // soft = R: the lots resting there that are not in the orders of the profile (the smaller ones that refilled it), up to the lots that were there before
// what the profile shows of the touches: the letter of each; an R only while half of its lots or more still rest there
inline std::vector<TouchV> touchView(const Touches& T, const std::vector<OneO>& o) { std::vector<TouchV> r; for (const Touch& t : T.v) { if ((!t.hit && !t.gone()) || t.lots0 < T.least) continue; TouchV v; v.side = t.side; v.q = t.q; v.lots0 = t.lots0; v.let = t.let; long long big = 0; for (const OneO& x : o) if (x.side == t.side && x.q == t.q) big += x.lots;
        if (t.gone() && big > 0) continue; if (t.let == 'R') { v.soft = std::max(0LL, std::min(t.rest(), t.lots0) - big); if (2 * (v.soft + big) < t.lots0) continue; } else if (!t.gone() && (big <= 0 || (t.left && 2 * t.rest() < t.lots0))) continue; r.push_back(v); } return r; }
struct PfIn { std::vector<OneO> o, was; std::vector<TouchV> tc; bool back = false; long long cmp = 0; int wdir = 0; double org = 0, ext = 0;   // (1.12.0) was = the orders 15 minutes ago (back = known, cmp = the smallest size compared, in lots); the wave being pulled back in (wdir 0 = none)
              std::vector<PfLv> lv; double tick = 0, atr = 0, norm = 0, last = 0; int L = 0, R = 0, top = 0, bot = 0; };
struct PfOut { std::vector<PfBar> b; int orders = 0, off = 0, hidden = 0, named = 0, nameCut = 0, amtCut = 0, up = 0, dn = 0, ghosts = 0, letters = 0; bool wave = false; std::string why; };
inline std::string pfRatio(double r) { char b[24]; std::snprintf(b, sizeof b, r < 9.95 ? "%.1fx" : "%.0fx", std::min(r, 999.0)); return b; }
// Y(price) = its pixel row (down = bigger), W(text) = its width in pixels, bold
template <class FY, class FW> PfOut profBars(const PfIn& in, FY Y, FW W) {
    PfOut O; const int room = std::min(in.R - in.L, PF_MAX_W); if (room < PF_MIN_ROOM || !(in.tick > 0) || in.bot - in.top < 4 * PF_HALF) { O.why = "no room (" + std::to_string(in.R - in.L) + " px)"; return O; }
    std::map<std::pair<int, long long>, PfBar> at;   // a side's price
    for (const OneO& x : in.o) { const int y = Y((double)x.q * in.tick); if (y < in.top + PF_HALF || y > in.bot - PF_HALF) { ++O.off; continue; }
        PfBar& b = at[std::make_pair(x.side, x.q)]; b.lo = b.hi = x.q; b.side = x.side; b.lots = std::min(b.lots + x.lots, 1000000000LL); b.one = std::max(b.one, x.lots); ++O.orders; }
    for (const TouchV& x : in.tc) { if (x.let != 'R' || x.soft <= 0) continue; const int y = Y((double)x.q * in.tick); if (y < in.top + PF_HALF || y > in.bot - PF_HALF) continue; PfBar& b = at[std::make_pair(x.side, x.q)]; b.lo = b.hi = x.q; b.side = x.side; b.lots = std::min(b.lots + x.soft, 1000000000LL); }   // refilled: what rests there now
    bool out = false; for (const TouchV& x : in.tc) if (x.let == 'F' || x.let == 'P') { const int y = Y((double)x.q * in.tick); if (y >= in.top + PF_HALF && y <= in.bot - PF_HALF) out = true; }
    if (at.empty() && !out) { O.why = O.off ? "none on the screen" : "none"; return O; }
    std::vector<PfBar> v; v.reserve(at.size()); for (const auto& kv : at) v.push_back(kv.second);
    std::sort(v.begin(), v.end(), [](const PfBar& a, const PfBar& b) { return a.side != b.side ? a.side < b.side : a.hi > b.hi; });   // each side on its own, the highest price first
    const double A = in.atr > 0 && std::isfinite(in.atr) ? in.atr / in.tick : 0; const auto join = [](PfBar& a, const PfBar& b) { a.lo = std::min(a.lo, b.lo); a.hi = std::max(a.hi, b.hi); a.lots = std::min(a.lots + b.lots, 1000000000LL); a.one = std::max(a.one, b.one); };
    std::vector<PfBar>& B = O.b;
    for (const PfBar& q : v) { if (!B.empty() && B.back().side == q.side && (double)(B.back().lo - q.hi) <= PF_JOIN * A && (double)(B.back().hi - q.lo) <= PF_SPAN * A) join(B.back(), q); else B.push_back(q); }
    std::stable_sort(B.begin(), B.end(), [](const PfBar& a, const PfBar& b) { return a.hi > b.hi; });
    const auto place = [&](PfBar& b) { b.y0 = Y((double)b.hi * in.tick) - PF_HALF; b.y1 = Y((double)b.lo * in.tick) + PF_HALF; if (b.y1 < b.y0) std::swap(b.y0, b.y1); };
    for (PfBar& b : B) place(b);
    for (size_t i = 1; i < B.size();) {   // touching on the screen: joined when they are close in price, else the bigger one stays
        if (B[i].y0 > B[i - 1].y1 + 1) { ++i; continue; }
        if (B[i].side == B[i - 1].side && (double)(B[i - 1].hi - B[i].lo) <= PF_SPAN2 * A) { join(B[i - 1], B[i]); place(B[i - 1]); B.erase(B.begin() + (long)i); }
        else { ++O.hidden; const bool up = B[i - 1].lots > B[i].lots || (B[i - 1].lots == B[i].lots && B[i - 1].one >= B[i].one); B.erase(B.begin() + (long)(up ? i : i - 1)); }
        if (i > 1) --i; }
    size_t poc = 0; long long mx = 0; const double lastQ = in.last / in.tick; const auto dist = [&](const PfBar& b) { return lastQ > (double)b.hi ? lastQ - (double)b.hi : lastQ < (double)b.lo ? (double)b.lo - lastQ : 0.0; };
    for (size_t i = 0; i < B.size(); ++i) { const PfBar &a = B[i], &b = B[poc]; mx = std::max(mx, a.lots); if (i && (a.lots != b.lots ? a.lots > b.lots : a.one != b.one ? a.one > b.one : dist(a) < dist(b))) poc = i; }
    if (in.wdir != 0 && in.org > 0 && in.ext > 0 && std::isfinite(in.org) && std::isfinite(in.ext)) {   // (1.12.0) the most lots on the pullback's side inside the wave (an up wave's bids, a down wave's offers), as the LPoc line; none there: the biggest of the screen
        const double a = std::min(in.org, in.ext) / in.tick - 1e-6, b = std::max(in.org, in.ext) / in.tick + 1e-6; const int sd = in.wdir > 0 ? 1 : 0; size_t k = B.size();
        for (size_t i = 0; i < B.size(); ++i) { if (B[i].side != sd || (double)B[i].hi < a || (double)B[i].lo > b) continue; if (k == B.size() || (B[i].lots != B[k].lots ? B[i].lots > B[k].lots : B[i].one != B[k].one ? B[i].one > B[k].one : dist(B[i]) < dist(B[k]))) k = i; }
        if (k < B.size()) { poc = k; O.wave = true; } }
    if (!B.empty()) B[poc].poc = true;
    if (in.back) {   // (1.12.0) every order, then and now, belongs to its nearest bar of its side, at most a third of an ATR away (it may have stood just beside it)
        const long long m = (long long)std::floor(PF_JOIN * A / 2); std::vector<long long> nw(B.size(), 0), ol(B.size(), 0);
        const auto give = [&](const std::vector<OneO>& V, std::vector<long long>& to) { for (const OneO& x : V) { if (x.lots < in.cmp) continue; size_t k = B.size(); long long d = m + 1;
            for (size_t i = 0; i < B.size(); ++i) { if (B[i].side != x.side) continue; const long long e = x.q > B[i].hi ? x.q - B[i].hi : x.q < B[i].lo ? B[i].lo - x.q : 0; if (e < d || (e == d && k < B.size() && B[i].lots > B[k].lots)) { d = e; k = i; } }
            if (k < B.size()) to[k] = std::min(to[k] + x.lots, 1000000000LL); } };
        give(in.o, nw); give(in.was, ol);
        for (size_t i = 0; i < B.size(); ++i) { if (nw[i] + ol[i] == 0) continue; B[i].grow = (double)nw[i] >= PF_GROW * (double)ol[i] ? 1 : (double)nw[i] <= PF_PULL * (double)ol[i] ? -1 : 0; if (B[i].grow > 0) ++O.up; else if (B[i].grow < 0) ++O.dn; } }
    if (A > 0) { std::vector<double> nd(B.size(), 1e300);   // each level to its nearest bar (equal: the bigger), each bar the nearest of its levels (equal: the one first in the list)
        for (const PfLv& l : in.lv) { if (l.name.empty() || !std::isfinite(l.px) || !(l.px > 0)) continue; const double q = l.px / in.tick; size_t k = B.size(); double d = PF_NEAR * A + 1e-6;
            for (size_t i = 0; i < B.size(); ++i) { const double e = q > (double)B[i].hi ? q - (double)B[i].hi : q < (double)B[i].lo ? (double)B[i].lo - q : 0.0; if (e < d - 1e-9 || (k < B.size() && std::fabs(e - d) <= 1e-9 && B[i].lots > B[k].lots) || (k == B.size() && e <= d)) { d = e; k = i; } }
            if (k < B.size() && d < nd[k] - 1e-9) { nd[k] = d; B[k].name = l.name; } } }
    for (PfBar& b : B) { long long m = 0; for (const TouchV& x : in.tc) if ((x.let == 'H' || x.let == 'R') && x.side == b.side && x.q >= b.lo && x.q <= b.hi && (x.lots0 > m || (x.lots0 == m && x.let == 'R'))) { m = x.lots0; b.let = x.let; } if (b.let) { b.grow = 0; ++O.letters; } }   // the letter of the most lots takes the arrow's place
    {   std::vector<TouchV> g; for (const TouchV& x : in.tc) if (x.let == 'F' || x.let == 'P') g.push_back(x); std::sort(g.begin(), g.end(), [](const TouchV& a, const TouchV& b) { return a.side != b.side ? a.side < b.side : a.let != b.let ? a.let < b.let : a.q > b.q; });   // the empty outlines: one side, one letter, prices as close as a bar's
        std::vector<PfBar> G; for (const TouchV& x : g) { const int y = Y((double)x.q * in.tick); if (y < in.top + PF_HALF || y > in.bot - PF_HALF) continue; PfBar b; b.ghost = true; b.side = x.side; b.let = x.let; b.lo = b.hi = x.q; b.lots = b.one = x.lots0; if (!G.empty() && G.back().side == b.side && G.back().let == b.let && (double)(G.back().lo - b.hi) <= PF_JOIN * A && (double)(G.back().hi - b.lo) <= PF_SPAN * A) join(G.back(), b); else G.push_back(b); }
        for (PfBar& b : G) place(b); std::stable_sort(G.begin(), G.end(), [](const PfBar& a, const PfBar& b) { return a.lots > b.lots; });   // the biggest first; never on a bar of resting orders or on a bigger outline
        for (const PfBar& b : G) { bool free = true; for (const PfBar& z : B) if (b.y0 <= z.y1 + 1 && z.y0 <= b.y1 + 1) free = false; if (free) { B.push_back(b); ++O.ghosts; } else ++O.hidden; }
        std::stable_sort(B.begin(), B.end(), [](const PfBar& a, const PfBar& b) { return a.y0 < b.y0; }); if (B.empty()) { O.why = O.off ? "none on the screen" : "none"; return O; } if (mx <= 0) for (const PfBar& b : B) mx = std::max(mx, b.lots); }
    int rw = 0; const double nrm = in.norm > 0 && std::isfinite(in.norm) ? in.norm : 0;
    for (PfBar& b : B) { b.amt = std::to_string(b.lots); if (nrm > 0 && !b.ghost) { b.ratio = (double)b.lots / nrm; b.rat = pfRatio(b.ratio); rw = std::max(rw, W(b.rat) + PF_PAD); } }
    int wm = 0; for (const PfBar& b : B) wm = std::max(wm, W(b.amt)); if (room - rw < wm + 2 * PF_PAD + PF_STRIP) { for (PfBar& b : B) b.rat.clear(); rw = 0; }   // tight: the ratio goes before the lots
    double len = (double)mx; bool cap = false; if (B.size() > 1) { long long m2 = 0; for (size_t i = 0, seen = 0; i < B.size(); ++i) { if (B[i].ghost) continue; if (!seen && B[i].lots == mx) { seen = 1; continue; } m2 = std::max(m2, B[i].lots); } if (m2 > 0 && room - rw > 60 && (double)mx > PF_CAP * (double)m2) { len = PF_CAP * (double)m2; cap = true; } }   // (1.12.0) one giant bar never shrinks the others to nothing
    const int bw = room - rw - (cap ? PF_PAD : 0);
    for (PfBar& b : B) { const int wa = W(b.amt), wn = b.name.empty() ? 0 : W(b.name); int need = wa + 2 * PF_PAD + PF_STRIP + (wn ? wn + PF_PAD : 0) + (b.grow ? PF_ARROW : 0); const int wl = b.let ? W(std::string(1, b.let)) + PF_PAD : 0; need += wl;
        if (need > bw && b.grow) { b.grow = 0; need -= PF_ARROW; }   // tight: the arrow goes first
        if (need > bw && wn) { b.name.clear(); ++O.nameCut; need = wa + 2 * PF_PAD + PF_STRIP + wl; }
        if (need > bw && wl) { b.let = 0; need -= wl; }
        if (need > bw) { b.amt.clear(); ++O.amtCut; need = 4; }
        if (!b.name.empty()) ++O.named;
        const int w = std::max(need, (int)std::lround(std::min(1.0, (double)b.lots / len) * bw)); b.cap = cap && !b.ghost && (double)b.lots > len; b.x1 = in.R; b.x0 = in.R - w; b.xs = b.one >= b.lots ? b.x0 : in.R - std::max(2, (int)std::lround((double)b.one / (double)b.lots * w)); }
    O.why = "drawn"; return O; }

}   // namespace lqn
